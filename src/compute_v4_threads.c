/* compute_v4_threads.c - step 4: all cores.
 *
 * Each thread runs the step 3 kernel (NEON, 4 vectors = 8 pixels in
 * flight, see compute_v3_neon.c). The threads only differ in which rows
 * they get. Three ways to divide the picture (build with -DSPLIT=N):
 *
 *   SPLIT=0  fixed blocks:      thread t gets rows [t*h/T, (t+1)*h/T)
 *   SPLIT=1  fixed interleaved: thread t gets rows t, t+T, t+2T, ...
 *   SPLIT=2  dynamic:           a shared counter hands out CHUNK rows
 *                               to whichever thread asks next
 *                               (-DCHUNK_PX=n: n pixels instead, which
 *                               may be less than a row; side test)
 *
 * The kernel asks for more rows through next_pixels() whenever a lane is
 * free, so lanes keep running across row boundaries. The number of
 * threads is the number of cores, or MANDEL_THREADS if set.
 *
 * Nothing here is Mandelbrot-specific: it is the generic "parallel
 * loop with a static or dynamic schedule". Each pixel is computed
 * exactly as in step 3, so the pictures are bit-identical.
 */
#include <arm_neon.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#include "mandel.h"

#ifndef SPLIT
#define SPLIT 2
#endif
#ifndef CHUNK
#define CHUNK 1                     /* rows per hand-out (dynamic)      */
#endif
#ifndef CHUNK_PX
#define CHUNK_PX 0                  /* >0: pixels per hand-out instead  */
#endif
#define VECS 4
#define BLOCK 8
#define LANES (2 * VECS)
#define MAX_THREADS 64
#ifndef VARIANT_NAME
#define VARIANT_NAME "v4_threads"
#endif
const char *mandel_variant = VARIANT_NAME;

typedef struct {
    const View *v;
    float *out;
    int nthreads;
    atomic_long next_px;            /* dynamic: next pixel to hand out  */
} Job;

typedef struct {
    Job *job;
    int t;                          /* thread number                    */
    int calls;                      /* how often next_pixels() was called */
    pthread_t th;
} Worker;

/* Give the worker its next range of pixels [*p0, *p1); 0 if none left. */
static int next_pixels(Worker *w, long *p0, long *p1)
{
    const int h = w->job->v->h, W = w->job->v->w, T = w->job->nthreads, t = w->t;
    const long total = (long)W * h;
    int c = w->calls++;
#if SPLIT == 0
    if (c > 0) return 0;
    *p0 = (long)h * t / T * W;
    *p1 = (long)h * (t + 1) / T * W;
#elif SPLIT == 1
    *p0 = (long)(t + c * T) * W;
    *p1 = *p0 + W;
#else
    (void)t; (void)T; (void)c;
    const long chunk = CHUNK_PX > 0 ? CHUNK_PX : (long)CHUNK * W;
    *p0 = atomic_fetch_add_explicit(&w->job->next_px, chunk, memory_order_relaxed);
    *p1 = *p0 + chunk;
#endif
    if (*p1 > total) *p1 = total;
    return *p0 < *p1;
}

static inline float finish(double x, double y, int n, int maxiter)
{
    if (n >= maxiter) return -1.0f;
    double log_zn = log(x * x + y * y) * 0.5;
    double nu = n + 1.0 - log2(log_zn);
    return (float)(nu < 0.0 ? 0.0 : nu);
}

/* The step 3 kernel; only the pixel source changed: pixels come from
 * pixel ranges handed out by next_pixels() instead of 0 .. w*h-1. */
static void *worker(void *arg)
{
    Worker *wk = arg;
    const View *v = wk->job->v;
    float *out = wk->job->out;
    const int maxiter = v->maxiter;
    long next = 0, end = 0;         /* pixels still to hand to lanes    */
    long p0, p1;

    double x[LANES], y[LANES], cx[LANES], cy[LANES];
    double zx[LANES], zy[LANES];
    int64_t n[LANES];
    long id[LANES];

    for (int k = 0; k < LANES; k++) {
        x[k] = y[k] = cx[k] = cy[k] = zx[k] = zy[k] = 0.0;
        id[k] = -1; n[k] = maxiter;
    }

    const float64x2_t bail = vdupq_n_f64(MANDEL_BAILOUT_SQ);
    const int64x2_t maxv = vdupq_n_s64(maxiter);

    int live = 1;
    while (live) {
        /* finished or idle lanes: write the pixel, take the next one */
        live = 0;
        for (int k = 0; k < LANES; k++) {
            if (id[k] >= 0) {
                if (zx[k] * zx[k] + zy[k] * zy[k] <= MANDEL_BAILOUT_SQ && n[k] < maxiter) {
                    live = 1;
                    continue;
                }
                out[id[k]] = finish(zx[k], zy[k], (int)n[k], maxiter);
                id[k] = -1; n[k] = maxiter;
            }
            if (next == end && next_pixels(wk, &p0, &p1)) {
                next = p0;
                end = p1;
            }
            if (next < end) {
                id[k] = next;
                cx[k] = view_re(v, next % v->w);
                cy[k] = view_im(v, next / v->w);
                x[k] = y[k] = zx[k] = zy[k] = 0.0;
                n[k] = 0;
                next++;
                live = 1;
            }
        }
        if (!live) break;

        float64x2_t X[VECS], Y[VECS], CX[VECS], CY[VECS], ZX[VECS], ZY[VECS];
        int64x2_t N[VECS];
        for (int j = 0; j < VECS; j++) {
            X[j] = vld1q_f64(&x[2 * j]);   Y[j] = vld1q_f64(&y[2 * j]);
            CX[j] = vld1q_f64(&cx[2 * j]); CY[j] = vld1q_f64(&cy[2 * j]);
            ZX[j] = vld1q_f64(&zx[2 * j]); ZY[j] = vld1q_f64(&zy[2 * j]);
            N[j] = vld1q_s64(&n[2 * j]);
        }
        for (int b = 0; b < BLOCK; b++) {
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
            vst1q_f64(&x[2 * j], X[j]); vst1q_f64(&y[2 * j], Y[j]);
            vst1q_f64(&zx[2 * j], ZX[j]); vst1q_f64(&zy[2 * j], ZY[j]);
            vst1q_s64(&n[2 * j], N[j]);
        }
    }
    return NULL;
}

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

void mandel_compute(const View *v, float *out)
{
    Job job = { .v = v, .out = out, .nthreads = thread_count() };
    atomic_init(&job.next_px, 0);
    Worker w[MAX_THREADS];
    for (int t = 0; t < job.nthreads; t++)
        w[t] = (Worker){ .job = &job, .t = t, .calls = 0 };
    for (int t = 1; t < job.nthreads; t++)           /* thread 0 is us */
        pthread_create(&w[t].th, NULL, worker, &w[t]);
    worker(&w[0]);
    for (int t = 1; t < job.nthreads; t++)
        pthread_join(w[t].th, NULL);
}
