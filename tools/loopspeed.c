/* loopspeed.c - step 7 side test: cycles per iteration of each loop
 * version, measured on one point inside the set (c = -0.1 + 0.1i, so
 * the loop runs the full maxiter without escaping and without any
 * per-pixel work). The clock comes from a 1-cycle integer add chain
 * (tools/latency.S), measured right before each loop run, so a change of
 * clock between runs cancels out. The thread asks for the highest
 * quality of service, so macOS keeps it on a performance core.
 *
 *   bin/loopspeed [rounds]   -> CSV on stdout
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread/qos.h>
#include "mandel.h"

int mandel_iter_v1(double x0, double y0, int maxiter, double xy[2]);
int mandel_iter_v2(double x0, double y0, int maxiter, double xy[2]);
int mandel_iter_v1b(double x0, double y0, int maxiter, double xy[2]);
int mandel_iter_v3(double x0, double y0, int maxiter, double xy[2]);
int mandel_iter_v4(double x0, double y0, int maxiter, double xy[2]);
uint64_t lat_add(uint64_t);

/* the C baseline loop, compiled with the same flags as v2_O3_generic */
__attribute__((noinline))
static int iter_c(double x0, double y0, int maxiter, double xy[2])
{
    double x = 0.0, y = 0.0;
    int n = 0;
    while (x * x + y * y <= MANDEL_BAILOUT_SQ && n < maxiter) {
        double xt = x * x - y * y + x0;
        y = 2.0 * x * y + y0;
        x = xt;
        n++;
    }
    xy[0] = x; xy[1] = y;
    return n;
}

static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

/* cycles per iteration: loop time / time of one 1-cycle add, per round */
static double median_cycles(int (*f)(double, double, int, double *), int rounds,
                            double *ns_out)
{
    const int N = 100000000;
    double c[64], ns[64], xy[2];
    for (int r = 0; r < rounds; r++) {
        double t0 = now_sec();
        lat_add(25000000);
        double add = (now_sec() - t0) * 1e9 / (25000000.0 * 8);
        t0 = now_sec();
        int n = f(-0.1, 0.1, N, xy);
        ns[r] = (now_sec() - t0) * 1e9 / n;
        c[r] = ns[r] / add;
    }
    qsort(c, rounds, sizeof c[0], cmp);
    qsort(ns, rounds, sizeof ns[0], cmp);
    *ns_out = ns[rounds / 2];
    return c[rounds / 2];
}

int main(int argc, char **argv)
{
    int rounds = argc > 1 ? atoi(argv[1]) : 7;
    if (rounds > 64) rounds = 64;
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
    struct { const char *name; int (*f)(double, double, int, double *); } t[] = {
        {"C -O3 (compiler loop)", iter_c},
        {"asm v1 (straight translation)", mandel_iter_v1},
        {"asm v1b (v1 without the fmov)", mandel_iter_v1b},
        {"asm v2 (hand-tuned: carries 2x and 2y)", mandel_iter_v2},
        {"asm v3 (hand-tuned: carries 2y; y' = x*2y + y0)", mandel_iter_v3},
        {"asm v4 (v3 rotated: test at the bottom, one branch)", mandel_iter_v4},
    };
    printf("loop,ns_per_iteration,cycles_per_iteration\n");
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) {
        double ns, c = median_cycles(t[i].f, rounds, &ns);
        printf("%s,%.4f,%.2f\n", t[i].name, ns, c);
    }
    return 0;
}
