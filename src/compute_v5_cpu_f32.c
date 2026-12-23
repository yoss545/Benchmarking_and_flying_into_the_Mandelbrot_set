/* compute_v5_cpu_f32.c - step 5 reference: v4_dynamic in single precision.
 *
 * Same as compute_v4_threads.c (all cores, rows on demand), but every
 * value is a float instead of a double, as on the GPU. One NEON register
 * then holds 4 pixels instead of 2, so 4 vectors keep 16 pixels in
 * flight. This separates the gain of lower precision from the gain of
 * the GPU. The pictures differ from the double-precision baseline.
 *
 * The rows are divided as in step 4 (build with -DSPLIT=N):
 *
 *   SPLIT=0  fixed blocks:      thread t gets rows [t*h/T, (t+1)*h/T)
 *   SPLIT=1  fixed interleaved: thread t gets rows t, t+T, t+2T, ...
 *   SPLIT=2  dynamic:           a shared counter hands out CHUNK rows
 *                               to whichever thread asks next
 *
 * The kernel asks for more rows through next_rows() whenever a lane is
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
#define VECS 4
#define VW 4                        /* floats per vector              */
#define BLOCK 8
#define LANES (VW * VECS)
#define MAX_THREADS 64
#ifndef VARIANT_NAME
#define VARIANT_NAME "v5_cpu_f32"
#endif
const char *mandel_variant = VARIANT_NAME;

typedef struct {
    const View *v;
    float *out;
    int nthreads;
    atomic_int next_row;            /* dynamic: next row to hand out    */
} Job;

typedef struct {
    Job *job;
    int t;                          /* thread number                    */
    int calls;                      /* how often next_rows() was called */
    pthread_t th;
} Worker;

/* Give the worker its next range of rows [*r0, *r1); 0 if none left. */
static int next_rows(Worker *w, int *r0, int *r1)
{
    const int h = w->job->v->h, T = w->job->nthreads, t = w->t;
    int c = w->calls++;
#if SPLIT == 0
    if (c > 0) return 0;
    *r0 = (int)((long)h * t / T);
    *r1 = (int)((long)h * (t + 1) / T);
#elif SPLIT == 1
    *r0 = t + c * T;
    *r1 = *r0 + 1;
#else
    (void)t; (void)T; (void)c;
    *r0 = atomic_fetch_add_explicit(&w->job->next_row, CHUNK, memory_order_relaxed);
    *r1 = *r0 + CHUNK < h ? *r0 + CHUNK : h;
#endif
    return *r0 < h && *r0 < *r1;
}

static inline float finish(float x, float y, int n, int maxiter)
{
    if (n >= maxiter) return -1.0f;
    float log_zn = logf(x * x + y * y) * 0.5f;
    float nu = n + 1.0f - log2f(log_zn);
    return nu < 0.0f ? 0.0f : nu;
}

/* The step 3 kernel; only the pixel source changed: pixels come from
 * row ranges handed out by next_rows() instead of 0 .. w*h-1. */
static void *worker(void *arg)
{
    Worker *wk = arg;
    const View *v = wk->job->v;
    float *out = wk->job->out;
    const int maxiter = v->maxiter;
    long next = 0, end = 0;         /* pixels still to hand to lanes    */
    int r0, r1;

    float x[LANES], y[LANES], cx[LANES], cy[LANES];
    float zx[LANES], zy[LANES];
    int32_t n[LANES];
    const float vcx = (float)v->cx, vcy = (float)v->cy, vsc = (float)v->scale;
    long id[LANES];

    for (int k = 0; k < LANES; k++) {
        x[k] = y[k] = cx[k] = cy[k] = zx[k] = zy[k] = 0.0f;
        id[k] = -1; n[k] = maxiter;
    }

    const float32x4_t bail = vdupq_n_f32((float)MANDEL_BAILOUT_SQ);
    const int32x4_t maxv = vdupq_n_s32(maxiter);

    int live = 1;
    while (live) {
        /* finished or idle lanes: write the pixel, take the next one */
        live = 0;
        for (int k = 0; k < LANES; k++) {
            if (id[k] >= 0) {
                if (zx[k] * zx[k] + zy[k] * zy[k] <= (float)MANDEL_BAILOUT_SQ && n[k] < maxiter) {
                    live = 1;
                    continue;
                }
                out[id[k]] = finish(zx[k], zy[k], (int)n[k], maxiter);
                id[k] = -1; n[k] = maxiter;
            }
            if (next == end && next_rows(wk, &r0, &r1)) {
                next = (long)r0 * v->w;
                end = (long)r1 * v->w;
            }
            if (next < end) {
                id[k] = next;
                cx[k] = vcx + ((float)(next % v->w) - v->w * 0.5f + 0.5f) * vsc;
                cy[k] = vcy - ((float)(next / v->w) - v->h * 0.5f + 0.5f) * vsc;
                x[k] = y[k] = zx[k] = zy[k] = 0.0f;
                n[k] = 0;
                next++;
                live = 1;
            }
        }
        if (!live) break;

        float32x4_t X[VECS], Y[VECS], CX[VECS], CY[VECS], ZX[VECS], ZY[VECS];
        int32x4_t N[VECS];
        for (int j = 0; j < VECS; j++) {
            X[j] = vld1q_f32(&x[VW * j]);   Y[j] = vld1q_f32(&y[VW * j]);
            CX[j] = vld1q_f32(&cx[VW * j]); CY[j] = vld1q_f32(&cy[VW * j]);
            ZX[j] = vld1q_f32(&zx[VW * j]); ZY[j] = vld1q_f32(&zy[VW * j]);
            N[j] = vld1q_s32(&n[VW * j]);
        }
        for (int b = 0; b < BLOCK; b++) {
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
            vst1q_f32(&x[VW * j], X[j]); vst1q_f32(&y[VW * j], Y[j]);
            vst1q_f32(&zx[VW * j], ZX[j]); vst1q_f32(&zy[VW * j], ZY[j]);
            vst1q_s32(&n[VW * j], N[j]);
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
    atomic_init(&job.next_row, 0);
    Worker w[MAX_THREADS];
    for (int t = 0; t < job.nthreads; t++)
        w[t] = (Worker){ .job = &job, .t = t, .calls = 0 };
    for (int t = 1; t < job.nthreads; t++)           /* thread 0 is us */
        pthread_create(&w[t].th, NULL, worker, &w[t]);
    worker(&w[0]);
    for (int t = 1; t < job.nthreads; t++)
        pthread_join(w[t].th, NULL);
}
