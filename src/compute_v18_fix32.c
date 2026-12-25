/* compute_v18_fix32.c - step 18: the inner loop in 32-bit integers
 * (fixed point) instead of floating point.
 *
 * Every value is an int32 that stands for value * 2^28 ("Q3.28": sign,
 * 3 integer bits, 28 fraction bits, range -8 .. 8). One NEON register
 * holds 4 of them, as many as with float. The products come from
 * SQRDMULH, the NEON instruction for fixed-point multiplication: the high
 * half of 2*a*b, rounded. For two Q3.28 numbers that is the product in
 * Q6.25, so the result is shifted left by 3 (by 4 for 2xy) to get back
 * to Q3.28. One iteration of z = z^2 + c:
 *
 *   s = x + y, d = x - y, m = sqrdmulh(s, d)      x^2 - y^2 = (x+y)(x-y)
 *   x' = cx + (m << 3)
 *   p = sqrdmulh(x, y), y' = cy + (p << 4)
 *
 * 8 operations against 5 in float (step 12): the price of the fixed
 * scale is one shift per new value.
 *
 * Range. Integers do not overflow to inf like floats, they wrap around,
 * so step 8's argument (an escaped orbit grows to inf and fails the test
 * at the end of the block) does not hold. Two changes:
 *   - The integer loop only runs while |z| <= 2 and hands the pixel over
 *     at that radius. The first z beyond it is at most |z|^2 + |c| =
 *     4 + 2.9 < 8, so it is still exact in Q3.28. The last few iterations
 *     up to the usual bailout of 256 run in double (finish()).
 *   - All additions and shifts saturate (SQADD, SQSUB, SQSHL) instead of
 *     wrapping, at no extra cost. Saturation sets the processor's sticky
 *     flag QC (in FPSR). A bare block of K iterations is accepted only if
 *     QC is still clear at its end and every lane still has |z| <= 2 (a
 *     lane that left radius 2 without saturating keeps growing, because
 *     |z'| >= |z|^2 - |c| > |z| once |z| > 2 and |z| >= |c|). Otherwise
 *     the block is repeated carefully from the saved values, as in step 8.
 *     The flag costs one read per block, no work per iteration.
 * Both are generic: know the range of your values, and let the hardware
 * report overflow instead of testing every value.
 *
 * Pixel coordinates: c = centre + (2*px - w + 1) * (scale/2), computed in
 * double and rounded to fixed point once.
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
#define VW 4                        /* int32 per vector               */
#define LANES (VW * VECS)
#define FB 28                       /* fraction bits                  */
#define PB (2 * FB - 31)            /* fraction bits of a product     */
#define R2_LIM (4 << PB)            /* |z|^2 <= 4, in product units   */
#ifndef VARIANT_NAME
#define VARIANT_NAME "v18_fix32"
#endif
const char *mandel_variant = VARIANT_NAME;

#if THREADS
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#define MAX_THREADS 64
#endif

/* ---- the sticky saturation flag QC (bit 27 of FPSR) ---------------- */
static inline uint64_t qc_read(void)
{
    uint64_t f;
    __asm__ volatile("mrs %0, fpsr" : "=r"(f));
    return f & (1u << 27);
}
static inline void qc_clear(void)
{
    uint64_t f;
    __asm__ volatile("mrs %0, fpsr\n\tbic %0, %0, #(1 << 27)\n\tmsr fpsr, %0" : "=&r"(f));
}
/* Keep the compiler from moving vector work across the flag accesses:
 * "these values are needed here" / "these values may have changed here". */
#define PIN_IN(v)  __asm__ volatile("" : "+w"(v))
#define PIN_OUT(v) __asm__ volatile("" :: "w"(v))

typedef struct {
    int32_t x[LANES], y[LANES], cx[LANES], cy[LANES];
    int32_t zx[LANES], zy[LANES];
    int32_t n[LANES];
    uint32_t live[LANES];           /* still counting after a careful block */
} Lanes;

/* From the first z beyond radius 2 (or maxiter) to the smooth count:
 * the remaining iterations up to the bailout of 256 in double, then the
 * baseline's formula. */
static float finish(int32_t zx, int32_t zy, double cx, double cy, int n, int maxiter)
{
    double x = ldexp(zx, -FB), y = ldexp(zy, -FB);
    while (x * x + y * y <= MANDEL_BAILOUT_SQ && n < maxiter) {
        double xt = x * x - y * y + cx;
        y = 2.0 * x * y + cy;
        x = xt;
        n++;
    }
    if (n >= maxiter) return -1.0f;
    double log_zn = log(x * x + y * y) * 0.5;
    double nu = n + 1.0 - log2(log_zn);
    return (float)(nu < 0.0 ? 0.0 : nu);
}

#define STEP(X, Y, CX, CY) do {                                              \
        int32x4_t s_ = vqaddq_s32(X, Y), d_ = vqsubq_s32(X, Y);              \
        int32x4_t m_ = vqrdmulhq_s32(s_, d_), p_ = vqrdmulhq_s32(X, Y);      \
        X = vqaddq_s32(CX, vqshlq_n_s32(m_, FB - PB));                       \
        Y = vqaddq_s32(CY, vqshlq_n_s32(p_, FB - PB + 1));                   \
    } while (0)

/* Up to maxblocks blocks of K bare iterations while every lane passes
 * the test at the end of each block. Returns the blocks that passed;
 * s->x, s->y hold z at the start of the first block that failed. */
static inline int bare_run(Lanes *s, int maxblocks)
{
    int32x4_t X[VECS], Y[VECS], CX[VECS], CY[VECS];
    const int32x4_t lim = vdupq_n_s32(R2_LIM);
    for (int j = 0; j < VECS; j++) {
        X[j] = vld1q_s32(&s->x[VW * j]);   Y[j] = vld1q_s32(&s->y[VW * j]);
        CX[j] = vld1q_s32(&s->cx[VW * j]); CY[j] = vld1q_s32(&s->cy[VW * j]);
    }
    int b;
    for (b = 0; b < maxblocks; b++) {
        for (int j = 0; j < VECS; j++) {                    /* block start    */
            vst1q_s32(&s->x[VW * j], X[j]);
            vst1q_s32(&s->y[VW * j], Y[j]);
            PIN_IN(X[j]); PIN_IN(Y[j]);
        }
        for (int k = 0; k < K; k++)
            for (int j = 0; j < VECS; j++)
                STEP(X[j], Y[j], CX[j], CY[j]);
        uint32x4_t ok = vdupq_n_u32(~0u);
        for (int j = 0; j < VECS; j++) {
            int32x4_t r2 = vqaddq_s32(vqrdmulhq_s32(X[j], X[j]), vqrdmulhq_s32(Y[j], Y[j]));
            ok = vandq_u32(ok, vcleq_s32(r2, lim));
            PIN_OUT(X[j]); PIN_OUT(Y[j]); PIN_OUT(r2);
        }
        if (qc_read() || vminvq_u32(ok) == 0)
            return b;
    }
    for (int j = 0; j < VECS; j++) {
        vst1q_s32(&s->x[VW * j], X[j]);
        vst1q_s32(&s->y[VW * j], Y[j]);
    }
    return b;
}

/* K careful iterations: the same arithmetic, plus the test of every lane
 * in every iteration; a lane counts while |z| <= 2 and n < maxiter, and
 * (zx, zy) keeps the first z beyond radius 2. */
static inline void careful_block(Lanes *s, int maxiter)
{
    const int32x4_t lim = vdupq_n_s32(R2_LIM);
    const int32x4_t maxv = vdupq_n_s32(maxiter);
    int32x4_t X[VECS], Y[VECS], CX[VECS], CY[VECS], ZX[VECS], ZY[VECS], N[VECS];
    uint32x4_t live[VECS];
    for (int j = 0; j < VECS; j++) {
        X[j] = vld1q_s32(&s->x[VW * j]);   Y[j] = vld1q_s32(&s->y[VW * j]);
        CX[j] = vld1q_s32(&s->cx[VW * j]); CY[j] = vld1q_s32(&s->cy[VW * j]);
        ZX[j] = X[j]; ZY[j] = Y[j];
        N[j] = vld1q_s32(&s->n[VW * j]);
        live[j] = vdupq_n_u32(~0u);
    }
    for (int b = 0; b < K; b++) {
        for (int j = 0; j < VECS; j++) {
            int32x4_t r2 = vqaddq_s32(vqrdmulhq_s32(X[j], X[j]), vqrdmulhq_s32(Y[j], Y[j]));
            /* sticky: once out, a lane stays out (saturated values could
             * otherwise come back inside) */
            live[j] = vandq_u32(live[j], vandq_u32(vcleq_s32(r2, lim), vcltq_s32(N[j], maxv)));
            STEP(X[j], Y[j], CX[j], CY[j]);
            ZX[j] = vbslq_s32(live[j], X[j], ZX[j]);
            ZY[j] = vbslq_s32(live[j], Y[j], ZY[j]);
            N[j] = vsubq_s32(N[j], vreinterpretq_s32_u32(live[j]));
        }
    }
    for (int j = 0; j < VECS; j++) {
        vst1q_s32(&s->x[VW * j], X[j]);   vst1q_s32(&s->y[VW * j], Y[j]);
        vst1q_s32(&s->zx[VW * j], ZX[j]); vst1q_s32(&s->zy[VW * j], ZY[j]);
        vst1q_s32(&s->n[VW * j], N[j]);
        vst1q_u32(&s->live[VW * j], live[j]);
    }
    qc_clear();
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

static inline int32_t sat32(int64_t a)
{
    return a > INT32_MAX ? INT32_MAX : a < INT32_MIN ? INT32_MIN : (int32_t)a;
}

/* c in fixed point: centre + (2*p - size + 1) * (scale / 2) */
static void start_lane(Lanes *s, int k, long p, const View *v)
{
    const int64_t c0x = llround(ldexp(v->cx, FB)), c0y = llround(ldexp(v->cy, FB));
    long px = p % v->w, py = p / v->w;
    s->cx[k] = sat32(c0x + llround(ldexp((2 * px - v->w + 1) * v->scale, FB - 1)));
    s->cy[k] = sat32(c0y - llround(ldexp((2 * py - v->h + 1) * v->scale, FB - 1)));
    s->x[k] = s->y[k] = s->zx[k] = s->zy[k] = 0;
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

    qc_clear();
    for (int k = 0; k < LANES; k++) {
        s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = s.cx[k] = s.cy[k] = 0;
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
            if (s.live[k]) {
                live = 1;
                continue;
            }
            out[id[k]] = finish(s.zx[k], s.zy[k], ldexp(s.cx[k], -FB),
                                ldexp(s.cy[k], -FB), s.n[k], maxiter);
            id[k] = take_pixel(src);
            if (id[k] >= 0) { start_lane(&s, k, id[k], v); live = 1; }
            else { s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = 0; s.n[k] = maxiter; }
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
