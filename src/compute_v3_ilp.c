/* compute_v3_ilp.c - step 3a: several pixels at once, plain C.
 *
 * In the baseline each iteration waits for the previous one (x and y
 * depend on their last values), so the CPU idles most of the time.
 * Here LANES pixels are iterated side by side. Their calculations are
 * independent, so the out-of-order core overlaps them.
 *
 * Each lane keeps its own z, c and counter. Inside a block of BLOCK
 * iterations z is updated unconditionally, so the escape test is not
 * on the critical path. The test only decides whether the counter n
 * goes up and whether the new z is copied into (zx, zy), the value
 * the baseline would end with. A lane stops counting for good once it
 * has escaped or reached maxiter, so the result is exactly the
 * baseline's. Every BLOCK iterations finished lanes write their pixel
 * and take the next one from the queue, so all lanes stay busy.
 *
 * Build with -DLANES=2, 4 or 8. Nothing here is Mandelbrot-specific:
 * it is the generic "interleave independent work items" technique.
 */
#include <math.h>
#include "mandel.h"

#ifndef LANES
#define LANES 4
#endif
#ifndef BLOCK
#define BLOCK 8          /* iterations between checks for finished lanes */
#endif
#ifndef VARIANT_NAME
#define VARIANT_NAME "v3_ilp"
#endif
const char *mandel_variant = VARIANT_NAME;

/* Same smooth value as the baseline. */
static inline float finish(double x, double y, int n, int maxiter)
{
    if (n >= maxiter) return -1.0f;
    double log_zn = log(x * x + y * y) * 0.5;
    double nu = n + 1.0 - log2(log_zn);
    return (float)(nu < 0.0 ? 0.0 : nu);
}

void mandel_compute(const View *v, float *out)
{
    const long total = (long)v->w * v->h;
    const int maxiter = v->maxiter;
    long next = 0;                          /* next pixel to hand out  */

    double x[LANES], y[LANES], cx[LANES], cy[LANES];
    double zx[LANES], zy[LANES];            /* z where the lane stopped */
    int n[LANES];
    long id[LANES];                         /* pixel index, -1 = idle  */

    for (int k = 0; k < LANES; k++) {
        x[k] = y[k] = cx[k] = cy[k] = zx[k] = zy[k] = 0.0;
        if (next < total) {
            id[k] = next;
            cx[k] = view_re(v, next % v->w);
            cy[k] = view_im(v, next / v->w);
            n[k] = 0;
            next++;
        } else {
            id[k] = -1; n[k] = maxiter;     /* idle lanes never move   */
        }
    }

    int live = 1;
    while (live) {
        /* BLOCK iterations of all lanes, without branches */
        for (int b = 0; b < BLOCK; b++) {
            for (int k = 0; k < LANES; k++) {
                int act = (x[k] * x[k] + y[k] * y[k] <= MANDEL_BAILOUT_SQ) & (n[k] < maxiter);
                double xt = x[k] * x[k] - y[k] * y[k] + cx[k];
                double yt = 2.0 * x[k] * y[k] + cy[k];
                x[k] = xt;                          /* always iterate       */
                y[k] = yt;
                zx[k] = act ? xt : zx[k];           /* remember the result  */
                zy[k] = act ? yt : zy[k];           /* while still counting */
                n[k] += act;
            }
        }
        /* finished lanes: write the pixel, take the next one */
        live = 0;
        for (int k = 0; k < LANES; k++) {
            if (id[k] < 0) continue;
            if (zx[k] * zx[k] + zy[k] * zy[k] <= MANDEL_BAILOUT_SQ && n[k] < maxiter) {
                live = 1;                           /* still running        */
                continue;
            }
            out[id[k]] = finish(zx[k], zy[k], n[k], maxiter);
            if (next < total) {
                id[k] = next;
                cx[k] = view_re(v, next % v->w);
                cy[k] = view_im(v, next / v->w);
                x[k] = y[k] = zx[k] = zy[k] = 0.0;
                n[k] = 0;
                next++;
                live = 1;
            } else {
                id[k] = -1; n[k] = maxiter;
            }
        }
    }
}
