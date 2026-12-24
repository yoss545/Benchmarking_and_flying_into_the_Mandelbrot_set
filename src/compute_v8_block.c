/* compute_v8_block.c - step 8: test less often whether pixels are done.
 *
 * Builds on step 3's NEON kernel (compute_v3_neon.c). There, about half
 * of the arithmetic in every iteration only serves the escape test and
 * the counting (|z|^2, two compares, and, two selects, counter). Here a
 * block of K iterations is first run "bare", with only the arithmetic of
 * z = z^2 + c, and tested once at the end:
 *
 *   - all lanes still inside the bailout and below maxiter: the block
 *     counts as K iterations for every lane (the common case);
 *   - otherwise: go back to the values saved before the block and run
 *     it again "carefully", exactly like step 3 (masks, frozen results),
 *     which gives the exact count and the exact final z.
 *
 * The bare block uses the same fused operations as the baseline, so it
 * produces exactly the same z values; the pictures stay bit-identical.
 *
 * Why one test at the end is enough (TEST=0): once |z| > 256 the orbit
 * grows: |z'| >= |z|^2 - |c| > |z|, because |c| <= 256 for every orbit
 * that did not escape at its first step (z1 = c), and an orbit that
 * escaped at once has |z| = |c| > 256 already. Growth continues to
 * infinity, and inf - inf gives NaN; the test "r2 <= bailout" is false
 * for both inf and NaN. So a lane that escaped anywhere inside the block
 * fails the test at its end. TEST=1 does not rely on this argument: it
 * keeps the maximum of |z|^2 over the block (one fmax per iteration),
 * which is a fully generic check.
 *
 * Build: -DVECS=n (vectors of 2 pixels), -DK=n (block length),
 *        -DTEST=0|1, -DTHREADS=1 for all cores with rows on demand,
 *        -DASM_BARE: the bare blocks in assembler (src/mandel_block_v8.S),
 *        -DASM_CAREFUL: the careful blocks in assembler
 *        (src/mandel_careful_v8.S, VECS=4), -DNOBARE: careful blocks only,
 *        which is step 3's scheme (side variant), -DLONGCHAIN: the bare
 *        block computes y' = (x + x) * y + cy like step 3 instead of
 *        carrying 2y (step 7's shorter chain); side variant for open
 *        point 6.
 */
#include <arm_neon.h>
#include <math.h>
#include <stdint.h>
#include "mandel.h"

#ifndef VECS
#define VECS 4
#endif
#ifndef K
#define K 16
#endif
#ifndef TEST
#define TEST 0
#endif
#ifndef THREADS
#define THREADS 0
#endif
#define LANES (2 * VECS)
#ifndef VARIANT_NAME
#define VARIANT_NAME "v8_block"
#endif
const char *mandel_variant = VARIANT_NAME;

#if THREADS
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#define MAX_THREADS 64
#endif

/* lane state; the assembler blocks use this layout (VECS = 4) */
typedef struct {
    double x[LANES], y[LANES], cx[LANES], cy[LANES];
    double zx[LANES], zy[LANES];
    int64_t n[LANES];
} Lanes;

#ifdef ASM_BARE
int  v8_bare_asm(Lanes *s, int k, int maxblocks);   /* blocks done */
#endif
#ifdef ASM_CAREFUL
void v8_careful_asm(Lanes *s, int k, int64_t maxiter);
#endif

static inline float finish(double x, double y, int n, int maxiter)
{
    if (n >= maxiter) return -1.0f;
    double log_zn = log(x * x + y * y) * 0.5;
    double nu = n + 1.0 - log2(log_zn);
    return (float)(nu < 0.0 ? 0.0 : nu);
}

/* Up to maxblocks blocks of K bare iterations, as long as every lane
 * passes the test at the end of each block. z stays in registers from
 * block to block; the value at the start of each block is stored, so a
 * failed block can be repeated carefully from there. Returns the number
 * of blocks that passed; s->x, s->y hold z after them. */
__attribute__((unused)) static inline int bare_run(Lanes *s, int maxblocks)
{
#ifdef ASM_BARE
    return v8_bare_asm(s, K, maxblocks);
#else
    float64x2_t X[VECS], Y[VECS], Y2[VECS], CX[VECS], CY[VECS];
    const float64x2_t bail = vdupq_n_f64(MANDEL_BAILOUT_SQ);
    for (int j = 0; j < VECS; j++) {
        X[j] = vld1q_f64(&s->x[2 * j]);   Y[j] = vld1q_f64(&s->y[2 * j]);
        CX[j] = vld1q_f64(&s->cx[2 * j]); CY[j] = vld1q_f64(&s->cy[2 * j]);
        Y2[j] = vaddq_f64(Y[j], Y[j]);                      /* 2y, exact      */
    }
    int b;
    for (b = 0; b < maxblocks; b++) {
        for (int j = 0; j < VECS; j++) {                    /* block start    */
            vst1q_f64(&s->x[2 * j], X[j]);
            vst1q_f64(&s->y[2 * j], Y[j]);
        }
#if TEST == 1
        float64x2_t M[VECS];
        for (int j = 0; j < VECS; j++) M[j] = vdupq_n_f64(0.0);
#endif
        for (int k = 0; k < K; k++) {
            for (int j = 0; j < VECS; j++) {
                float64x2_t yy = vmulq_f64(Y[j], Y[j]);             /* y*y           */
#if TEST == 1
                M[j] = vmaxq_f64(M[j], vfmaq_f64(yy, X[j], X[j]));  /* max |z|^2     */
#endif
                float64x2_t xt = vsubq_f64(CX[j], vfmsq_f64(yy, X[j], X[j])); /* x*x-yy+cx */
#ifdef LONGCHAIN
                Y[j] = vfmaq_f64(CY[j], vaddq_f64(X[j], X[j]), Y[j]); /* (2x)*y + cy */
#else
                Y[j] = vfmaq_f64(CY[j], X[j], Y2[j]);               /* x*(2y) + cy   */
#endif
                X[j] = xt;
                Y2[j] = vaddq_f64(Y[j], Y[j]);                      /* 2y'           */
            }
        }
        uint64x2_t ok = vdupq_n_u64(~0ull);
        for (int j = 0; j < VECS; j++) {
#if TEST == 1
            ok = vandq_u64(ok, vcleq_f64(M[j], bail));      /* false for NaN too */
#endif
            float64x2_t r2 = vfmaq_f64(vmulq_f64(Y[j], Y[j]), X[j], X[j]);
            ok = vandq_u64(ok, vcleq_f64(r2, bail));        /* false for NaN too */
        }
        if ((vgetq_lane_u64(ok, 0) & vgetq_lane_u64(ok, 1)) == 0)
            return b;                       /* s->x, s->y: start of this block */
    }
    for (int j = 0; j < VECS; j++) {
        vst1q_f64(&s->x[2 * j], X[j]);
        vst1q_f64(&s->y[2 * j], Y[j]);
    }
    return b;
#endif
}

/* K careful iterations: exactly step 3's block (masks, frozen result). */
static inline void careful_block(Lanes *s, int maxiter)
{
#ifdef ASM_CAREFUL
    v8_careful_asm(s, K, maxiter);
#else
    const float64x2_t bail = vdupq_n_f64(MANDEL_BAILOUT_SQ);
    const int64x2_t maxv = vdupq_n_s64(maxiter);
    float64x2_t X[VECS], Y[VECS], CX[VECS], CY[VECS], ZX[VECS], ZY[VECS];
    int64x2_t N[VECS];
    for (int j = 0; j < VECS; j++) {
        X[j] = vld1q_f64(&s->x[2 * j]);   Y[j] = vld1q_f64(&s->y[2 * j]);
        CX[j] = vld1q_f64(&s->cx[2 * j]); CY[j] = vld1q_f64(&s->cy[2 * j]);
        ZX[j] = X[j]; ZY[j] = Y[j];
        N[j] = vld1q_s64(&s->n[2 * j]);
    }
    for (int b = 0; b < K; b++) {
        for (int j = 0; j < VECS; j++) {
            float64x2_t yy = vmulq_f64(Y[j], Y[j]);
            float64x2_t r2 = vfmaq_f64(yy, X[j], X[j]);
            uint64x2_t act = vandq_u64(vcleq_f64(r2, bail), vcltq_s64(N[j], maxv));
            float64x2_t xt = vsubq_f64(CX[j], vfmsq_f64(yy, X[j], X[j]));
            float64x2_t yt = vfmaq_f64(CY[j], vaddq_f64(X[j], X[j]), Y[j]);
            X[j] = xt;
            Y[j] = yt;
            ZX[j] = vbslq_f64(act, xt, ZX[j]);
            ZY[j] = vbslq_f64(act, yt, ZY[j]);
            N[j] = vsubq_s64(N[j], vreinterpretq_s64_u64(act));
        }
    }
    for (int j = 0; j < VECS; j++) {
        vst1q_f64(&s->x[2 * j], X[j]);   vst1q_f64(&s->y[2 * j], Y[j]);
        vst1q_f64(&s->zx[2 * j], ZX[j]); vst1q_f64(&s->zy[2 * j], ZY[j]);
        vst1q_s64(&s->n[2 * j], N[j]);
    }
#endif
}

/* ---- where pixels come from --------------------------------------- */
typedef struct {
    const View *v;
    float *out;
    long next, end;                 /* pixels still to hand out        */
#if THREADS
    struct Job *job;
    int t, calls;
#endif
} Src;

#if THREADS
typedef struct Job {
    const View *v;
    float *out;
    atomic_long next_px;
} Job;

#ifndef CHUNK
#define CHUNK 1                     /* rows per hand-out                */
#endif
#ifndef CHUNK_PX
#define CHUNK_PX 0                  /* >0: pixels per hand-out instead  */
#endif

static int take_rows(Src *s)        /* dynamic: CHUNK rows at a time */
{
    const long total = (long)s->v->w * s->v->h;
    const long chunk = CHUNK_PX > 0 ? CHUNK_PX : (long)CHUNK * s->v->w;
    long p = atomic_fetch_add_explicit(&s->job->next_px, chunk, memory_order_relaxed);
    if (p >= total) return 0;
    s->next = p;
    s->end = p + chunk < total ? p + chunk : total;
    return 1;
}
#endif

static inline long take_pixel(Src *s)
{
    if (s->next == s->end) {
#if THREADS
        if (!take_rows(s)) return -1;
#else
        return -1;
#endif
    }
    return s->next++;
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
        s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = s.cx[k] = s.cy[k] = 0.0;
        long p = take_pixel(src);
        id[k] = p;
        if (p >= 0) {
            s.cx[k] = view_re(v, p % v->w);
            s.cy[k] = view_im(v, p / v->w);
            s.n[k] = 0;
            live = 1;
        } else {
            s.n[k] = maxiter;                          /* idle lane      */
        }
    }

    while (live) {
        /* bare blocks while no lane can reach maxiter or escape */
        long budget = maxiter;
        for (int k = 0; k < LANES; k++)
            if (id[k] >= 0 && maxiter - s.n[k] < budget) budget = maxiter - s.n[k];
#ifdef NOBARE
        int nb = 0;                     /* side variant: step 3's scheme only */
        (void)budget;
#else
        int nb = bare_run(&s, (int)(budget / K));
#endif
        for (int k = 0; k < LANES; k++)
            if (id[k] >= 0) s.n[k] += (int64_t)nb * K;
        /* then K careful iterations from there: some lane finishes in them
         * (it escaped in the failed block, or it is within K of maxiter) */
        careful_block(&s, maxiter);

        /* finished lanes: write the pixel, take the next one */
        live = 0;
        for (int k = 0; k < LANES; k++) {
            if (id[k] < 0) continue;
            if (s.zx[k] * s.zx[k] + s.zy[k] * s.zy[k] <= MANDEL_BAILOUT_SQ && s.n[k] < maxiter) {
                live = 1;
                continue;
            }
            out[id[k]] = finish(s.zx[k], s.zy[k], (int)s.n[k], maxiter);
            long p = take_pixel(src);
            id[k] = p;
            if (p >= 0) {
                s.cx[k] = view_re(v, p % v->w);
                s.cy[k] = view_im(v, p / v->w);
                s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = 0.0;
                s.n[k] = 0;
                live = 1;
            } else {
                s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = 0.0;
                s.n[k] = maxiter;
            }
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
    Job job = { .v = v, .out = out };
    atomic_init(&job.next_px, 0);
    int T = thread_count();
    Src src[MAX_THREADS];
    pthread_t th[MAX_THREADS];
    for (int t = 0; t < T; t++)
        src[t] = (Src){ .v = v, .out = out, .next = 0, .end = 0, .job = &job, .t = t };
    for (int t = 1; t < T; t++) pthread_create(&th[t], NULL, worker, &src[t]);
    run(&src[0]);
    for (int t = 1; t < T; t++) pthread_join(th[t], NULL);
#else
    Src src = { .v = v, .out = out, .next = 0, .end = (long)v->w * v->h };
    run(&src);
#endif
}

#ifdef BLOCKSPEED
/* side test (tools/blockspeed.c): bare blocks only, all lanes on one
 * point inside the set; returns the iterations per lane */
long v8_bare_only(int blocks)
{
    Lanes s;
    for (int k = 0; k < LANES; k++) {
        s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = 0.0;
        s.cx[k] = -0.1; s.cy[k] = 0.1; s.n[k] = 0;
    }
    return (long)bare_run(&s, blocks) * K;
}
/* the same with careful blocks only (the step 3 loop) */
long v8_careful_only(int blocks)
{
    Lanes s;
    for (int k = 0; k < LANES; k++) {
        s.x[k] = s.y[k] = s.zx[k] = s.zy[k] = 0.0;
        s.cx[k] = -0.1; s.cy[k] = 0.1; s.n[k] = 0;
    }
    for (int b = 0; b < blocks; b++) careful_block(&s, 0x7fffffff);
    double sum = 0.0;                   /* keep every result alive */
    for (int k = 0; k < LANES; k++) sum += s.x[k] + s.y[k] + s.zx[k] + s.zy[k] + s.n[k];
    volatile double sink = sum;
    (void)sink;
    return (long)blocks * K;
}
#endif
