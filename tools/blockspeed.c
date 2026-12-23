/* blockspeed.c - step 8 side test: cycles per pixel-iteration of the
 * bare block (no tests inside) and of the careful block (the step 3
 * loop), without any per-pixel work: all lanes iterate one point inside
 * the set. The clock comes from a 1-cycle add chain (tools/latency.S),
 * measured before every run.
 *
 * Built by tools/sweep_step8.sh together with compute_v8_block.c
 * (-DBLOCKSPEED); prints one CSV line: bare and careful cycles.
 */
#include <pthread/qos.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "mandel.h"

uint64_t lat_add(uint64_t);
long v8_bare_only(int blocks), v8_careful_only(int blocks);

static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static double cycles(long (*f)(int), int blocks, int lanes)
{
    double c[9];
    for (int r = 0; r < 9; r++) {
        double t0 = now_sec();
        lat_add(10000000);
        double add = (now_sec() - t0) / (10000000.0 * 8);
        t0 = now_sec();
        long it = f(blocks);
        c[r] = (now_sec() - t0) / add / ((double)it * lanes);
    }
    qsort(c, 9, sizeof c[0], cmp);
    return c[4];
}

int main(int argc, char **argv)
{
    int lanes = argc > 1 ? atoi(argv[1]) : 8;
    int k = argc > 2 ? atoi(argv[2]) : 8;
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
    int blocks = 40000000 / k;
    printf("%.3f,%.3f\n", cycles(v8_bare_only, blocks, lanes),
           cycles(v8_careful_only, blocks / 4, lanes));
    return 0;
}
