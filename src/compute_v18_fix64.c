/* compute_v18_fix64.c - step 18: the inner loop in 64-bit integers
 * (fixed point) instead of double.
 *
 * Every value is an int64 that stands for value * 2^60 ("Q3.60": sign,
 * 3 integer bits, 60 fraction bits, range -8 .. 8). That is 60 bits
 * after the binary point everywhere, against double's 53 significant
 * bits, i.e. 53 bits after the point for |c| in 0.5 .. 1 (the deep view):
 * 7 more bits, so 2^7 = 128 times deeper zooms before the picture breaks
 * down (to be checked, tools/int_limit.py).
 *
 * NEON has no 64 x 64-bit multiplication, so this runs on the ordinary
 * integer units, one pixel per register, LANES pixels interleaved like
 * step 3a (compute_v3_ilp.c). A product needs three instructions: MUL
 * (low 64 bits), SMULH (high 64 bits) and EXTR (the 64 bits in between,
 * from bit 60 up), so one iteration costs 9 for the three products
 * x*x, y*y, x*(2y) plus additions, test, selects and counter.
 *
 * Range: as in compute_v18_fix32.c the integer loop only runs while
 * |z| <= 2; the first z beyond (at most 4 + |c| < 8) is still exact and
 * the iterations up to the bailout of 256 run in double. Its square
 * (up to 47) does not fit, though, and would wrap around, possibly back
 * below 4. So the test first checks |x| <= 2 and |y| <= 2 (two additions
 * and compares), and only then |z|^2 <= 4. A lane that is out stays out
 * (sticky flag) and its z is frozen.
 *
 * Pixel coordinates: c = centre + (2*px - w + 1) * (scale/2), the offset
 * rounded to fixed point once, so c keeps all 60 bits (in double, c would
 * already be rounded to 53 bits).
 *
 * Build: -DLANES=n (pixels interleaved), -DBLOCK=n (iterations between
 *        checks for finished lanes), -DTHREADS=1 for all cores.
 */
#include <math.h>
#include <stdint.h>
#include "mandel.h"

#ifndef LANES
#define LANES 4
#endif
#ifndef BLOCK
#define BLOCK 8
#endif
#ifndef THREADS
#define THREADS 0
#endif
#define FB 60                       /* fraction bits */
#ifndef VARIANT_NAME
#define VARIANT_NAME "v18_fix64"
#endif
const char *mandel_variant = VARIANT_NAME;

#if THREADS
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#define MAX_THREADS 64
#endif

/* a * b in Q3.60 (sh = FB) or 2 * a * b (sh = FB - 1); wraps on overflow */
static inline int64_t fmul(int64_t a, int64_t b, int sh)
{
    return (int64_t)(uint64_t)(((__int128)a * b) >> sh);
}

static float finish(int64_t zx, int64_t zy, double cx, double cy, int n, int maxiter)
{
    double x = ldexp((double)zx, -FB), y = ldexp((double)zy, -FB);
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

static void run(Src *src)
{
    const View *v = src->v;
    float *out = src->out;
    const int maxiter = v->maxiter;
    const uint64_t lim = (uint64_t)4 << FB;             /* |z|^2 <= 4    */
    const uint64_t two = (uint64_t)2 << FB;
    /* the centre in fixed point; the offset (2*px - w + 1) * scale/2 is
     * computed in double (relative error 2^-53 of the offset, far below
     * a pixel) and then rounded to fixed point */
    const __int128 c0x = (__int128)llround(ldexp(v->cx, FB - 4)) << 4;
    const __int128 c0y = (__int128)llround(ldexp(v->cy, FB - 4)) << 4;

    int64_t x[LANES], y[LANES], cx[LANES], cy[LANES];
    int n[LANES], live[LANES];
    long id[LANES];

#define START(k) do {                                                         \
        long px_ = id[k] % v->w, py_ = id[k] / v->w;                          \
        cx[k] = (int64_t)(c0x + llround(ldexp((2 * px_ - v->w + 1) * v->scale, FB - 1))); \
        cy[k] = (int64_t)(c0y - llround(ldexp((2 * py_ - v->h + 1) * v->scale, FB - 1))); \
        x[k] = y[k] = 0; n[k] = 0; live[k] = 1;                               \
    } while (0)

    int any = 0;
    for (int k = 0; k < LANES; k++) {
        x[k] = y[k] = cx[k] = cy[k] = 0; n[k] = maxiter; live[k] = 0;
        id[k] = take_pixel(src);
        if (id[k] >= 0) { START(k); any = 1; }
    }

    while (any) {
        for (int b = 0; b < BLOCK; b++) {
            for (int k = 0; k < LANES; k++) {
                int64_t xx = fmul(x[k], x[k], FB), yy = fmul(y[k], y[k], FB);
                /* |x| <= 2 and |y| <= 2 first: beyond that the squares
                 * would not fit (8 at most) and r2 could wrap below 4 */
                int box = ((uint64_t)x[k] + two <= 2 * two) & ((uint64_t)y[k] + two <= 2 * two);
                int act = live[k] & box & ((uint64_t)xx + (uint64_t)yy <= lim) & (n[k] < maxiter);
                int64_t xt = (int64_t)((uint64_t)xx - (uint64_t)yy + (uint64_t)cx[k]);
                int64_t yt = (int64_t)((uint64_t)fmul(x[k], y[k], FB - 1) + (uint64_t)cy[k]);
                x[k] = act ? xt : x[k];
                y[k] = act ? yt : y[k];
                n[k] += act;
                live[k] = act;
            }
        }
        any = 0;
        for (int k = 0; k < LANES; k++) {
            if (id[k] < 0) continue;
            if (live[k]) { any = 1; continue; }
            out[id[k]] = finish(x[k], y[k], ldexp((double)cx[k], -FB),
                                ldexp((double)cy[k], -FB), n[k], maxiter);
            id[k] = take_pixel(src);
            if (id[k] >= 0) { START(k); any = 1; }
            else { x[k] = y[k] = 0; n[k] = maxiter; live[k] = 0; }
        }
    }
#undef START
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
