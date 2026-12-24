/* compute_v14_sme_f32.c - open point 5: step 9 (bare blocks on the M4's
 * matrix unit) in single precision.
 *
 * The scheme of compute_v9_sme.c, with float instead of double: one
 * vector of the matrix unit holds 16 floats instead of 8 doubles, so a
 * group of 4 vectors keeps 64 lanes and GROUPS groups 64 * GROUPS lanes.
 * The kernel (src/mandel_sme_v14.S, from tools/gen_sme_v9.py --f32) runs
 * MAXB blocks of KB iterations without looking at any result; C then finds
 * the lanes that escaped and repeats the first block they failed in, one
 * lane at a time, with the operations of step 12's float kernel
 * (compute_v12_f32_block.c). So the pictures are the same as step 12's and
 * step 5's float CPU versions.
 *
 * Build: -DGROUPS=1..4 (64 lanes each), -DKB=n (even block length),
 *        -DMAXB=n (blocks per call, <= 64), -DTHREADS=1: all cores, rows
 *        on demand; of the MANDEL_THREADS (default: all) threads,
 *        MANDEL_SME_THREADS (default: all, or -DSME_DEFAULT=n) run the SME
 *        loop, the others step 12's NEON float loop.
 */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include "mandel.h"

#ifndef GROUPS
#define GROUPS 4
#endif
#ifndef KB
#define KB 16
#endif
#ifndef MAXB
#define MAXB 16
#endif
#ifdef THREADS
#define V14_THREADS THREADS
#else
#define V14_THREADS 0
#endif
#define SL (64 * GROUPS)
#ifndef VARIANT_NAME
#define VARIANT_NAME "v14_sme_f32"
#endif

/* Step 12 (NEON float, 4 vectors, blocks of 8) for the threads that do not
 * use SME; its Src and take_pixel() hand out the rows for both kinds. */
#define mandel_variant v12_variant_name
#define mandel_compute v12_mandel_compute
#undef THREADS
#define THREADS 1
#include "compute_v12_f32_block.c"
#undef mandel_variant
#undef mandel_compute
const char *mandel_variant = VARIANT_NAME;

/* the layout src/mandel_sme_v14.S expects (same bytes as step 9's) */
typedef struct {
    float cx[256], cy[256];         /* c                                  */
    float u[256], y[256];           /* z, with u = -x                     */
    float su[64][256], sy[64][256]; /* z at the start of block b          */
    float r2[64][256];              /* |z|^2 at the end of block b        */
} SmeLanes;

void v14_sme_run_g1(SmeLanes *, long, long), v14_sme_run_g2(SmeLanes *, long, long),
     v14_sme_run_g3(SmeLanes *, long, long), v14_sme_run_g4(SmeLanes *, long, long);
#define CAT(a, b) a##b
#define XCAT(a, b) CAT(a, b)
#define SME_RUN XCAT(v14_sme_run_g, GROUPS)

/* Up to `limit` careful iterations of one lane with step 12's operations:
 * r2 = fma(x, x, yy), x' = cx - (yy - x*x) (inner part fused),
 * y' = fma(2x, y, cy). Returns 1 if the lane is finished. */
static int careful_lane(SmeLanes *s, int k, int *n, int limit, int maxiter)
{
    float x = -s->u[k], y = s->y[k], cx = s->cx[k], cy = s->cy[k];
    int done = 0;
    for (int i = 0; ; i++) {
        if (*n >= maxiter) { done = 1; break; }
        float yy = y * y;
        float r2 = fmaf(x, x, yy);
        if (!(r2 <= (float)MANDEL_BAILOUT_SQ)) { done = 1; break; }
        if (i == limit) break;
        float xt = cx - fmaf(-x, x, yy);
        y = fmaf(x + x, y, cy);
        x = xt;
        (*n)++;
    }
    s->u[k] = -x;
    s->y[k] = y;
    return done;
}

static void run_sme(Src *src)
{
    const View *v = src->v;
    float *out = src->out;
    const int maxiter = v->maxiter;
    const float vcx = (float)v->cx, vcy = (float)v->cy, vsc = (float)v->scale;
    SmeLanes *s = aligned_alloc(64, sizeof *s);
    long id[SL];
    int64_t base[SL];               /* iterations of lane k: t - base[k]  */
    int64_t t = 0;

    for (int k = 0; k < SL; k++) {
        s->u[k] = s->y[k] = s->cx[k] = s->cy[k] = 0.0f;
        id[k] = -1;
        base[k] = 0;
    }
    int more = 1;
    for (;;) {
        int64_t minbase = INT64_MAX;
        for (int k = 0; k < SL; k++) {
            for (;;) {
                if (id[k] < 0) {
                    long p = more ? take_pixel(src) : -1;
                    if (p < 0) { more = 0; break; }
                    id[k] = p;                      /* as in step 12      */
                    s->cx[k] = vcx + ((float)(p % v->w) - v->w * 0.5f + 0.5f) * vsc;
                    s->cy[k] = vcy - ((float)(p / v->w) - v->h * 0.5f + 0.5f) * vsc;
                    s->u[k] = s->y[k] = 0.0f;
                    base[k] = t;
                }
                int n = (int)(t - base[k]);
                if (maxiter - n >= KB) break;
                careful_lane(s, k, &n, KB, maxiter);        /* finishes it */
                out[id[k]] = finish(-s->u[k], s->y[k], n, maxiter);
                id[k] = -1;
                s->u[k] = s->y[k] = s->cx[k] = s->cy[k] = 0.0f;
            }
            if (id[k] >= 0 && base[k] < minbase) minbase = base[k];
        }
        if (minbase == INT64_MAX) break;

        long budget = maxiter - (t - minbase);
        long nb = budget / KB < MAXB ? budget / KB : MAXB;
        SME_RUN(s, KB, nb);
        int64_t t0 = t;
        t += nb * KB;

        for (int k = 0; k < SL; k++) {
            if (id[k] < 0 || s->r2[nb - 1][k] <= (float)MANDEL_BAILOUT_SQ) continue;
            int j = 0;
            while (s->r2[j][k] <= (float)MANDEL_BAILOUT_SQ) j++;
            int n = (int)(t0 + j * KB - base[k]);
            s->u[k] = s->su[j][k];
            s->y[k] = s->sy[j][k];
            if (careful_lane(s, k, &n, KB, maxiter)) {
                out[id[k]] = finish(-s->u[k], s->y[k], n, maxiter);
                id[k] = -1;
                s->u[k] = s->y[k] = s->cx[k] = s->cy[k] = 0.0f;
            } else {
                base[k] = t - n;
            }
        }
    }
    free(s);
}

#if V14_THREADS
typedef struct { Src *src; int sme; } Worker;
static void *worker14(void *arg)
{
    Worker *w = arg;
    if (w->sme) run_sme(w->src); else run(w->src);
    return NULL;
}
#endif

void mandel_compute(const View *v, float *out)
{
    atomic_int row;
    atomic_init(&row, 0);
#if V14_THREADS
    int T = thread_count();
    const char *e = getenv("MANDEL_SME_THREADS");
#ifdef SME_DEFAULT
    int S = e ? atoi(e) : SME_DEFAULT;
#else
    int S = e ? atoi(e) : T;
#endif
    Src src[MAX_THREADS];
    Worker wk[MAX_THREADS];
    pthread_t th[MAX_THREADS];
    for (int t = 0; t < T; t++) {
        src[t] = (Src){ .v = v, .out = out, .next = 0, .end = 0, .row = &row };
        wk[t] = (Worker){ &src[t], t < S };
    }
    for (int t = 1; t < T; t++) pthread_create(&th[t], NULL, worker14, &wk[t]);
    worker14(&wk[0]);
    for (int t = 1; t < T; t++) pthread_join(th[t], NULL);
#else
    Src src = { .v = v, .out = out, .next = 0, .end = 0, .row = &row };
    run_sme(&src);
#endif
}
