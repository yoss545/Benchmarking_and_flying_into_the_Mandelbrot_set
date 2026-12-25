/* compute_ref_dd.c - reference for precision checks (not an optimization).
 *
 * The baseline's escape-time algorithm and smooth count, but every value
 * (the pixel's c included) carried as a double-double: an unevaluated sum
 * hi + lo of two doubles, about 106 significand bits instead of 53. Exact
 * products come from fma. Used to see where plain double (and the GPU's
 * two floats) visibly break down when zooming deeper (tools/precision_limit.py).
 * All cores, rows on demand. Compile with -ffp-contract=off.
 * MANDEL_REF_SHIFT=d moves every pixel by d pixels to the right (exactly,
 * also below double's resolution), as a reference for "invisible".
 */
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#include "mandel.h"

#ifndef VARIANT_NAME
#define VARIANT_NAME "ref_dd"
#endif
const char *mandel_variant = VARIANT_NAME;

typedef struct { double hi, lo; } dd;

static inline dd two_sum(double a, double b)
{
    double s = a + b, bb = s - a;
    return (dd){ s, (a - (s - bb)) + (b - bb) };
}
static inline dd quick(double a, double b)        /* |a| >= |b| */
{
    double s = a + b;
    return (dd){ s, b - (s - a) };
}
static inline dd dd_add(dd a, dd b)
{
    dd s = two_sum(a.hi, b.hi), t = two_sum(a.lo, b.lo);
    s.lo += t.hi;
    s = quick(s.hi, s.lo);
    s.lo += t.lo;
    return quick(s.hi, s.lo);
}
static inline dd dd_neg(dd a) { return (dd){ -a.hi, -a.lo }; }
static inline dd dd_mul(dd a, dd b)
{
    double p = a.hi * b.hi, e = fma(a.hi, b.hi, -p);
    e += a.hi * b.lo + a.lo * b.hi;
    return quick(p, e);
}
static inline dd dd_mul_d(dd a, double b)
{
    double p = a.hi * b, e = fma(a.hi, b, -p);
    e += a.lo * b;
    return quick(p, e);
}

typedef struct { const View *v; float *out; atomic_int row; } Job;
static double shift;

static void row(const View *v, float *out, int py)
{
    /* c = centre + (pixel - size/2 + 1/2) * scale, the offset is exact */
    dd cy = dd_add((dd){ v->cy, 0 }, dd_mul_d((dd){ v->scale, 0 }, -(py - v->h * 0.5 + 0.5)));
    for (int px = 0; px < v->w; px++) {
        dd cx = dd_add((dd){ v->cx, 0 }, dd_mul_d((dd){ v->scale, 0 }, px - v->w * 0.5 + 0.5));
        if (shift != 0) cx = dd_add(cx, dd_mul_d((dd){ v->scale, 0 }, shift));
        dd x = { 0, 0 }, y = { 0, 0 };
        int n = 0;
        double r2 = 0;
        while (n < v->maxiter) {
            dd x2 = dd_mul(x, x), y2 = dd_mul(y, y);
            r2 = x2.hi + y2.hi;
            if (r2 > MANDEL_BAILOUT_SQ) break;
            dd xy = dd_mul(x, y);
            x = dd_add(dd_add(x2, dd_neg(y2)), cx);
            y = dd_add((dd){ 2 * xy.hi, 2 * xy.lo }, cy);
            n++;
        }
        float result;
        if (n >= v->maxiter) result = -1.0f;
        else {
            double log_zn = log(r2) * 0.5;
            double nu = n + 1.0 - log2(log_zn);
            result = (float)(nu < 0.0 ? 0.0 : nu);
        }
        out[py * v->w + px] = result;
    }
}

static void *worker(void *arg)
{
    Job *j = arg;
    for (int py; (py = atomic_fetch_add(&j->row, 1)) < j->v->h;) row(j->v, j->out, py);
    return NULL;
}

void mandel_compute(const View *v, float *out)
{
    Job j = { v, out, 0 };
    const char *e = getenv("MANDEL_REF_SHIFT");
    shift = e ? atof(e) : 0.0;
    int T = 0;
    size_t len = sizeof T;
    if (sysctlbyname("hw.ncpu", &T, &len, NULL, 0) != 0 || T < 1) T = 1;
    if (T > 64) T = 64;
    pthread_t th[64];
    for (int t = 1; t < T; t++) pthread_create(&th[t], NULL, worker, &j);
    worker(&j);
    for (int t = 1; t < T; t++) pthread_join(th[t], NULL);
}
