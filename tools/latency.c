/* latency.c - step 7 side test: measures instruction latencies with
 * tools/latency.S and prints a CSV line per instruction.
 *
 *   make bin/latency && bin/latency [rounds] >> results/latency_step7.csv
 *
 * The 1-cycle integer add chain gives the core clock; every other chain
 * is reported in cycles relative to it. Median of several rounds.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "mandel.h"

uint64_t lat_add(uint64_t), lat_fadd(uint64_t), lat_fmul(uint64_t),
         lat_fmadd(uint64_t), lat_fnmsub(uint64_t), lat_fmov(uint64_t),
         lat_fmovpair(uint64_t), lat_fmadd_addend(uint64_t),
         lat_fnmsub_addend(uint64_t), lat_chain_c(uint64_t), lat_chain_v2(uint64_t);

static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static double ns_per_insn(uint64_t (*f)(uint64_t), int per_iter, int rounds)
{
    const uint64_t N = 20000000;
    double t[64];
    volatile uint64_t sink = 0;
    for (int r = 0; r < rounds; r++) {
        double t0 = now_sec();
        sink += f(N);
        t[r] = (now_sec() - t0) * 1e9 / (N * 8.0 * per_iter);
    }
    (void)sink;
    qsort(t, rounds, sizeof t[0], cmp);
    return t[rounds / 2];
}

int main(int argc, char **argv)
{
    int rounds = argc > 1 ? atoi(argv[1]) : 7;
    if (rounds > 64) rounds = 64;
    ns_per_insn(lat_add, 1, 3);                      /* warm up the core */
    double add = ns_per_insn(lat_add, 1, rounds);
    struct { const char *name; uint64_t (*f)(uint64_t); int per; } t[] = {
        {"fadd", lat_fadd, 1}, {"fmul", lat_fmul, 1}, {"fmadd", lat_fmadd, 1},
        {"fnmsub", lat_fnmsub, 1}, {"fmov d0,d0", lat_fmov, 1},
        {"fmov d3,d0 + fmov d0,d3 (per move)", lat_fmovpair, 2},
        {"fmadd via addend", lat_fmadd_addend, 1},
        {"fnmsub via addend", lat_fnmsub_addend, 1},
        {"chain of compiler loop (5 insns; per insn)", lat_chain_c, 5},
        {"chain of v2 loop (4 insns; per insn)", lat_chain_v2, 4},
    };
    printf("instruction,ns,cycles\n");
    printf("add (integer),%.4f,1.00\n", add);
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) {
        double ns = ns_per_insn(t[i].f, t[i].per, rounds);
        printf("%s,%.4f,%.2f\n", t[i].name, ns, ns / add);
    }
    printf("clock_GHz,%.3f,\n", 1.0 / add);
    return 0;
}
