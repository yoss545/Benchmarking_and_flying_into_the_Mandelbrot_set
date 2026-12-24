/* compute_v12_f32_block.c - open point 3: step 8's method in single
 * precision on the CPU.
 *
 * Step 8 (compute_v8_block.c) with float instead of double: one NEON
 * register holds 4 pixels instead of 2. Blocks of K iterations run
 * "bare" (only z = z^2 + c) and are tested once at the end; if a lane
 * finished inside the block, the block is repeated "carefully" from the
 * values saved before it, exactly like step 5's float kernel
 * (compute_v5_cpu_f32.c). The bare block uses the same fused operations
 * as the careful one, so the pictures are bit-identical to v5_cpu_f32
 * (and differ from the double-precision baseline exactly as it does).
 *
 * The single test at the end works in float for the same reason as in
 * double: once |z| > 256 the orbit grows, overflows to inf, and inf or
 * NaN fails "r2 <= bailout".
 *
 * Pixel coordinates and the smooth colouring are computed in float, as
 * in v5_cpu_f32.
 *
 * Build: -DVECS=n (vectors of 4 pixels), -DK=n (block length),
 *        -DTHREADS=1 for all cores with rows handed out on demand.
 */
#include <arm_neon.h>
#include <math.h>
#include <stdint.h>
#include "mandel.h"

#ifndef VECS
#define VECS 4
#endif
#ifndef K
#define K 8
#endif
#ifndef THREADS
#define THREADS 0
#endif
#define VW 4                        /* floats per vector              */
#define LANES (VW * VECS)
#ifndef VARIANT_NAME
#define VARIANT_NAME "v12_f32_block"
#endif
const char *mandel_variant = VARIANT_NAME;

#if THREADS
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#define MAX_THREADS 64
#endif

typedef struct {
    float x[LANES], y[LANES], cx[LANES], cy[LANES];
    float zx[LANES], zy[LANES];
    int32_t n[LANES];
} Lanes;

static inline float finish(float x, float y, int n, int maxiter)
{
    if (n >= maxiter) return -1.0f;
    float log_zn = logf(x * x + y * y) * 0.5f;
    float nu = n + 1.0f - log2f(log_zn);
    return nu < 0.0f ? 0.0f : nu;
}

/* Up to maxblocks blocks of K bare iterations while every lane passes
 * the test at the end of each block. Returns the blocks that passed;
 * s->x, s->y hold z at the start of the first block that failed. */
static inline int bare_run(Lanes *s, int maxblocks)
{
    float32x4_t X[VECS], Y[VECS], Y2[VECS], CX[VECS], CY[VECS];
    const float32x4_t bail = vdupq_n_f32((float)MANDEL_BAILOUT_SQ);
    for (int j = 0; j < VECS; j++) {
        X[j] = vld1q_f32(&s->x[VW * j]);   Y[j] = vld1q_f32(&s->y[VW * j]);
        CX[j] = vld1q_f32(&s->cx[VW * j]); CY[j] = vld1q_f32(&s->cy[VW * j]);
        Y2[j] = vaddq_f32(Y[j], Y[j]);                      /* 2y, exact      */
    }
    int b;
    for (b = 0; b < maxblocks; b++) {
        for (int j = 0; j < VECS; j++) {                    /* block start    */
            vst1q_f32(&s->x[VW * j], X[j]);
            vst1q_f32(&s->y[VW * j], Y[j]);
        }
        for (int k = 0; k < K; k++) {
            for (int j = 0; j < VECS; j++) {
                float32x4_t yy = vmulq_f32(Y[j], Y[j]);
                float32x4_t xt = vsubq_f32(CX[j], vfmsq_f32(yy, X[j], X[j]));
                Y[j] = vfmaq_f32(CY[j], X[j], Y2[j]);       /* x*(2y) + cy    */
                X[j] = xt;
                Y2[j] = vaddq_f32(Y[j], Y[j]);
            }
        }
        uint32x4_t ok = vdupq_n_u32(~0u);
        for (int j = 0; j < VECS; j++) {
            float32x4_t r2 = vfmaq_f32(vmulq_f32(Y[j], Y[j]), X[j], X[j]);
            ok = vandq_u32(ok, vcleq_f32(r2, bail));        /* false for NaN  */
        }
        if (vminvq_u32(ok) == 0)
            return b;
    }
    for (int j = 0; j < VECS; j++) {
        vst1q_f32(&s->x[VW * j], X[j]);
        vst1q_f32(&s->y[VW * j], Y[j]);
    }
    return b;
}

/* K careful iterations: exactly step 5's float block. */
static inline void careful_block(Lanes *s, int maxiter)
{
    const float32x4_t bail = vdupq_n_f32((float)MANDEL_BAILOUT_SQ);
    const int32x4_t maxv = vdupq_n_s32(maxiter);
    float32x4_t X[VECS], Y[VECS], CX[VECS], CY[VECS], ZX[VECS], ZY[VECS];
    int32x4_t N[VECS];
    for (int j = 0; j < VECS; j++) {
        X[j] = vld1q_f32(&s->x[VW * j]);   Y[j] = vld1q_f32(&s->y[VW * j]);
        CX[j] = vld1q_f32(&s->cx[VW * j]); CY[j] = vld1q_f32(&s->cy[VW * j]);
        ZX[j] = X[j]; ZY[j] = Y[j];
        N[j] = vld1q_s32(&s->n[VW * j]);
    }
    for (int b = 0; b < K; b++) {
        for (int j = 0; j < VECS; j++) {
            float32x4_t yy = vmulq_f32(Y[j], Y[j]);
            float32x4_t r2 = vfmaq_f32(yy, X[j], X[j]);
            uint32x4_t act = vandq_u32(vcleq_f32(r2, bail), vcltq_s32(N[j], maxv));
            float32x4_t xt = vsubq_f32(CX[j], vfmsq_f32(yy, X[j], X[j]));
            float32x4_t yt = vfmaq_f32(CY[j], vaddq_f32(X[j], X[j]), Y[j]);
            X[j] = xt;
            Y[j] = yt;
            ZX[j] = vbslq_f32(act, xt, ZX[j]);
            ZY[j] = vbslq_f32(act, yt, ZY[j]);
            N[j] = vsubq_s32(N[j], vreinterpretq_s32_u32(act));
        }
    }
    for (int j = 0; j < VECS; j++) {
        vst1q_f32(&s->x[VW * j], X[j]);   vst1q_f32(&s->y[VW * j], Y[j]);
        vst1q_f32(&s->zx[VW * j], ZX[j]); vst1q_f32(&s->zy[VW * j], ZY[j]);
        vst1q_s32(&s->n[VW * j], N[j]);
    }
}

/* ---- where pixels come from: all of them, or rows on demand -------- */
typedef struct {
    const View *v;
    float *out;
    long next, end;
#if THREADS
    atomic_int *row;
#endif
} Src;

static inline long take_pixel(Src *s)
{
    if (s->next == s->end) {
#if THREADS
        int r = atomic_fetch_add_explicit(s->row, 1, memory_order_relaxed);
        if (r >= s->v->h) return -1;
        s->next = (long)r * s->v->w;
        s->end = s->next + s->v->w;
#else
        return -1;
#endif
    }
    return s->next++;
}

static void start_lane(Lanes *s, int k, long p, const View *v)
{
    const float vcx = (float)v->cx, vcy = (float)v->cy, vsc = (float)v->scale;
    s->cx[k] = vcx + ((float)(p % v->w) - v->w * 0.5f + 0.5f) * vsc;
    s->cy[k] = vcy - ((float)(p / v->w) - v->h * 0.5f + 0.5f) * vsc;
    s->x[k] = s->y[k] = s->zx[k] = s->zy[k] = 0.0f;
    s->n[k] = 0;
}

static void run(Src *src)
{
    const View *v = src->v;
    float *out = src->out;
    const int maxiter = v->maxiter;
    Lanes s;
    long id[LANES];
    int live = 0;

    for (int k = 0; k < LANES; k++) {
        s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = s.cx[k] = s.cy[k] = 0.0f;
        s.n[k] = maxiter;                                   /* idle lane   */
        id[k] = take_pixel(src);
        if (id[k] >= 0) { start_lane(&s, k, id[k], v); live = 1; }
    }

    while (live) {
        int budget = maxiter;
        for (int k = 0; k < LANES; k++)
            if (id[k] >= 0 && maxiter - s.n[k] < budget) budget = maxiter - s.n[k];
        int nb = bare_run(&s, budget / K);
        for (int k = 0; k < LANES; k++)
            if (id[k] >= 0) s.n[k] += nb * K;
        careful_block(&s, maxiter);

        live = 0;
        for (int k = 0; k < LANES; k++) {
            if (id[k] < 0) continue;
            if (s.zx[k] * s.zx[k] + s.zy[k] * s.zy[k] <= (float)MANDEL_BAILOUT_SQ
                && s.n[k] < maxiter) {
                live = 1;
                continue;
            }
            out[id[k]] = finish(s.zx[k], s.zy[k], s.n[k], maxiter);
            id[k] = take_pixel(src);
            if (id[k] >= 0) { start_lane(&s, k, id[k], v); live = 1; }
            else { s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = 0.0f; s.n[k] = maxiter; }
        }
    }
}

#if THREADS
static void *worker(void *arg) { run(arg); return NULL; }

static int thread_count(void)
{
    const char *e = getenv("MANDEL_THREADS");
    int n = e ? atoi(e) : 0;
    if (n <= 0) {
        size_t len = sizeof n;
        if (sysctlbyname("hw.ncpu", &n, &len, NULL, 0) != 0 || n <= 0) n = 1;
    }
    return n > MAX_THREADS ? MAX_THREADS : n;
}
#endif

void mandel_compute(const View *v, float *out)
{
#if THREADS
    atomic_int row;
    atomic_init(&row, 0);
    int T = thread_count();
    Src src[MAX_THREADS];
    pthread_t th[MAX_THREADS];
    for (int t = 0; t < T; t++)
        src[t] = (Src){ .v = v, .out = out, .next = 0, .end = 0, .row = &row };
    for (int t = 1; t < T; t++) pthread_create(&th[t], NULL, worker, &src[t]);
    run(&src[0]);
    for (int t = 1; t < T; t++) pthread_join(th[t], NULL);
#else
    Src src = { .v = v, .out = out, .next = 0, .end = (long)v->w * v->h };
    run(&src);
#endif
}
