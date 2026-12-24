/* sme_speed.c - step 9 side test: latency and throughput of the M4's
 * matrix unit (SME), see tools/sme_speed.S.
 *
 *   bin/sme_speed            single core: one CSV line per instruction
 *   bin/sme_speed threads    the same throughput tests on 1..10 threads at
 *                            once, to see how many matrix units there are
 * Cycles are relative to the 1-cycle integer add chain (median of rounds).
 */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/qos.h>
#include <time.h>
#include <unistd.h>

typedef uint64_t (*fn)(uint64_t);
uint64_t sme_add(uint64_t);
#define D(n) uint64_t n(uint64_t);
D(lat_sv_fmla) D(tp_sv_fmla) D(lat_sv_fmul) D(tp_sv_fmul) D(lat_sv_fadd)
D(tp_sv_fadd) D(lat_za_fmla4) D(tp_za_fmla4) D(tp_za_fmla2) D(tp_za_fadd4)
D(tp_mova_out4) D(tp_mova_in4) D(lat_za_roundtrip) D(lat_fmopa) D(tp_fmopa)
D(smstop_smstart) D(it_g1) D(it_g2) D(it_g3) D(it_g4) D(tp_mova_out2) D(tp_mova_out1) D(mix_fmla_out) D(mix_in_out) D(tp_mova_in2) D(tp_fadd2) D(tp_zero) D(tp_ld1d2) D(tp_ldr_za) D(mix_ld_out) D(mix_ldr_out) D(tp_ld1d4) D(tp_ld1d1) D(lat_cmp_and) D(tp_fcmle) D(lat_pand) D(lat_fmax) D(tp_fmax) D(lat_flags) D(lat_st_ld) D(lat_movaout_cmp) D(it4_keep_g3) D(it4_keep_g4) D(it4_out4_g3) D(it4_out4_g4) D(it4_out4_g5) D(it_load3_g4) D(it_load3_g6) D(it_load3_g7) D(it_load3_g8) D(it_load3_g9) D(it_load3_g10) D(it_shared_g1) D(it_order2_g1) D(it_shared_g2) D(it_order2_g2) D(it_shared_g3) D(it_order2_g3) D(it_shared_g4) D(it_order2_g4) D(it_shared_g5) D(it_order2_g5) D(it_shared_g6) D(it_order2_g6)

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}
static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}
/* ns per instruction; per = instructions per loop iteration */
static double ns_per(fn f, uint64_t n, int per, int rounds)
{
    double t[32];
    volatile uint64_t sink = 0;
    for (int r = 0; r < rounds; r++) {
        double t0 = now();
        sink += f(n);
        t[r] = (now() - t0) * 1e9 / ((double)n * per);
    }
    (void)sink;
    qsort(t, rounds, sizeof t[0], cmp);
    return t[rounds / 2];
}

struct test { const char *name; fn f; int per; int doubles; const char *kind; };
static const struct test tests[] = {
    /* name, function, instructions per loop iteration, doubles per insn */
    {"sv fmla z (8 doubles)", lat_sv_fmla, 4, 8, "latency"},
    {"sv fmla z (8 doubles)", tp_sv_fmla, 32, 8, "throughput"},
    {"sv fmul z", lat_sv_fmul, 4, 8, "latency"},
    {"sv fmul z", tp_sv_fmul, 32, 8, "throughput"},
    {"sv fadd z", lat_sv_fadd, 4, 8, "latency"},
    {"sv fadd z", tp_sv_fadd, 32, 8, "throughput"},
    {"za fmla vgx4 (32 doubles)", lat_za_fmla4, 4, 32, "latency"},
    {"za fmla vgx4 (32 doubles)", tp_za_fmla4, 32, 32, "throughput"},
    {"za fmla vgx2 (16 doubles)", tp_za_fmla2, 32, 16, "throughput"},
    {"za fadd vgx4 (32 doubles)", tp_za_fadd4, 32, 32, "throughput"},
    {"mova za->z vgx4", tp_mova_out4, 16, 32, "throughput"},
    {"mova z->za vgx4", tp_mova_in4, 16, 32, "throughput"},
    {"za fmla + mova back (per pair)", lat_za_roundtrip, 4, 32, "latency"},
    {"fmopa 8x8 (64 multiply-adds)", lat_fmopa, 4, 64, "latency"},
    {"fmopa 8x8 (64 multiply-adds)", tp_fmopa, 32, 64, "throughput"},
    {"smstop + smstart (pair)", smstop_smstart, 4, 0, "latency"},
    {"mova za->z vgx2", tp_mova_out2, 16, 16, "throughput"},
    {"mova za->z one tile slice", tp_mova_out1, 16, 8, "throughput"},
    /* one Mandelbrot iteration (11 instructions) on 16 lanes per group;
       "doubles" = pixel-iterations per iteration of the test loop body */
    {"mova z->za vgx2", tp_mova_in2, 16, 16, "throughput"},
    {"za fadd vgx2", tp_fadd2, 16, 16, "throughput"},
    {"zero one ZA tile (8 rows)", tp_zero, 16, 64, "throughput"},
    {"fmla vgx2 + mova out vgx2 (per pair)", mix_fmla_out, 16, 16, "throughput"},
    {"mova in vgx2 + mova out vgx2 (per pair)", mix_in_out, 16, 16, "throughput"},
    {"ld1d 2 vectors (cache)", tp_ld1d2, 16, 16, "throughput"},
    {"ldr one ZA row (cache)", tp_ldr_za, 16, 8, "throughput"},
    {"ld1d 2 vectors + mova out vgx2 (per pair)", mix_ld_out, 16, 16, "throughput"},
    {"ldr ZA row + mova out vgx2 (per pair)", mix_ldr_out, 16, 16, "throughput"},
    {"ld1d 4 vectors (cache)", tp_ld1d4, 16, 32, "throughput"},
    {"ld1d 1 vector (cache)", tp_ld1d1, 16, 8, "throughput"},
    {"iteration; shared registers; 1 groups", it_shared_g1, 4, 16, "per iteration"},
    {"iteration; order2 registers; 1 groups", it_order2_g1, 4, 16, "per iteration"},
    {"iteration; shared registers; 2 groups", it_shared_g2, 4, 32, "per iteration"},
    {"iteration; order2 registers; 2 groups", it_order2_g2, 4, 32, "per iteration"},
    {"iteration; shared registers; 3 groups", it_shared_g3, 4, 48, "per iteration"},
    {"iteration; order2 registers; 3 groups", it_order2_g3, 4, 48, "per iteration"},
    {"iteration; shared registers; 4 groups", it_shared_g4, 4, 64, "per iteration"},
    {"iteration; order2 registers; 4 groups", it_order2_g4, 4, 64, "per iteration"},
    {"iteration; shared registers; 5 groups", it_shared_g5, 4, 80, "per iteration"},
    {"iteration; order2 registers; 5 groups", it_order2_g5, 4, 80, "per iteration"},
    {"iteration; shared registers; 6 groups", it_shared_g6, 4, 96, "per iteration"},
    {"iteration; order2 registers; 6 groups", it_order2_g6, 4, 96, "per iteration"},
    {"iteration; constants loaded; y kept; 4 groups", it_load3_g4, 4, 64, "per iteration"},
    {"iteration; constants loaded; y kept; 6 groups", it_load3_g6, 4, 96, "per iteration"},
    {"iteration; constants loaded; y kept; 7 groups", it_load3_g7, 4, 112, "per iteration"},
    {"iteration; constants loaded; y kept; 8 groups", it_load3_g8, 4, 128, "per iteration"},
    {"iteration; constants loaded; y kept; 9 groups", it_load3_g9, 4, 144, "per iteration"},
    {"iteration; constants loaded; y kept; 10 groups", it_load3_g10, 4, 160, "per iteration"},
    {"iteration vgx4; it4_keep_g3; 96 lanes", it4_keep_g3, 4, 96, "per iteration"},
    {"iteration vgx4; it4_keep_g4; 128 lanes", it4_keep_g4, 4, 128, "per iteration"},
    {"iteration vgx4; it4_out4_g3; 96 lanes", it4_out4_g3, 4, 96, "per iteration"},
    {"iteration vgx4; it4_out4_g4; 128 lanes", it4_out4_g4, 4, 128, "per iteration"},
    {"iteration vgx4; it4_out4_g5; 160 lanes", it4_out4_g5, 4, 160, "per iteration"},
    {"fcmle + predicate and (chain; per pair)", lat_cmp_and, 4, 8, "latency"},
    {"fcmle into predicate", tp_fcmle, 16, 8, "throughput"},
    {"predicate and", lat_pand, 4, 0, "latency"},
    {"sv fmax z", lat_fmax, 4, 8, "latency"},
    {"sv fmax z", tp_fmax, 32, 8, "throughput"},
    {"fcmle + nots + branch on flags (per round)", lat_flags, 4, 8, "throughput"},
    {"st1d 4 vectors then ld1d them (round trip)", lat_st_ld, 4, 32, "latency"},
    {"fmla + mova out + fcmle + nots + branch (round trip)", lat_movaout_cmp, 4, 32, "latency"},
    {"iteration in ZA; 1 group of 16 lanes", it_g1, 4, 16, "per iteration"},
    {"iteration in ZA; 2 groups", it_g2, 4, 32, "per iteration"},
    {"iteration in ZA; 3 groups", it_g3, 4, 48, "per iteration"},
    {"iteration in ZA; 4 groups", it_g4, 4, 64, "per iteration"},
};

static fn tfn; static uint64_t tn; static int tqos;
static double tt[16];
static void *worker(void *arg)
{
    int i = (int)(intptr_t)arg;
    pthread_set_qos_class_self_np(tqos ? QOS_CLASS_BACKGROUND : QOS_CLASS_USER_INTERACTIVE, 0);
    double t0 = now();
    tfn(tn);
    tt[i] = now() - t0;
    return NULL;
}

int main(int argc, char **argv)
{
    ns_per(sme_add, 3000000, 32, 3);
    double clk = ns_per(sme_add, 3000000, 32, 7);    /* ns per cycle */
    if (argc > 2 && !strcmp(argv[1], "mixed")) {
        /* bin/sme_speed mixed PPEE: one fmopa thread per letter, P = user
         * interactive QoS (performance cores), E = background QoS
         * (efficiency cores only); total fmopa per ns of all threads */
        int nt = (int)strlen(argv[2]);
        pthread_t th[16];
        static int q[16];
        tfn = tp_fmopa; tn = 4000000;
        double t0 = now();
        for (int i = 0; i < nt; i++) {
            q[i] = argv[2][i] == 'E';
            tqos = q[i];
            pthread_create(&th[i], 0, worker, (void *)(intptr_t)i);
            usleep(1000);
        }
        for (int i = 0; i < nt; i++) pthread_join(th[i], 0);
        double wall = now() - t0;
        printf("fmopa,%s,%.3f\n", argv[2], (double)nt * tn * 32 / (wall * 1e9));
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "threads")) {
        /* aggregate instructions per ns, all threads together */
        struct { const char *name; fn f; int per; } tp[] = {
            {"za fmla vgx4", tp_za_fmla4, 32}, {"fmopa", tp_fmopa, 32},
            {"sv fmla z", tp_sv_fmla, 32}};
        printf("test,qos,threads,insn_per_ns_total,insn_per_cycle_total,per_thread\n");
        for (int q = 0; q < 2; q++)
            for (unsigned k = 0; k < 3; k++)
                for (int nt = 1; nt <= 10; nt++) {
                    if (q == 1 && nt > 6) break;
                    pthread_t th[16];
                    tfn = tp[k].f; tn = 2000000; tqos = q;
                    double t0 = now();
                    for (int i = 0; i < nt; i++) pthread_create(&th[i], 0, worker, (void *)(intptr_t)i);
                    for (int i = 0; i < nt; i++) pthread_join(th[i], 0);
                    double wall = now() - t0;
                    double ins = (double)nt * tn * tp[k].per / (wall * 1e9);
                    printf("%s,%s,%d,%.3f,%.3f,%.3f\n", tp[k].name,
                           q ? "background(E)" : "interactive(P)", nt, ins, ins * clk, ins * clk / nt);
                    fflush(stdout);
                }
        return 0;
    }
    printf("instruction,kind,ns,cycles_per_insn,insn_per_cycle,doubles_per_cycle\n");
    for (unsigned i = 0; i < sizeof tests / sizeof tests[0]; i++) {
        uint64_t n = tests[i].f == smstop_smstart ? 200000 : 2000000;
        double ns = ns_per(tests[i].f, n, tests[i].per, 7);
        double cyc = ns / clk;
        printf("%s,%s,%.4f,%.2f,%.3f,%.2f\n", tests[i].name, tests[i].kind, ns, cyc,
               1 / cyc, tests[i].doubles / cyc);
    }
    printf("clock_GHz,,%.3f,,,\n", 1 / clk);
    return 0;
}
