/* compute_v1_bulb.c - optimization step 1: skip the main cardioid and
 * the period-2 bulb.
 *
 * The two biggest black regions of the set have exact closed-form
 * shapes. Every point inside them never escapes, so the baseline
 * runs all maxiter iterations there for nothing. A few multiplications
 * per pixel decide whether c lies inside, and then the loop is skipped.
 *
 *   main cardioid:   q = (x - 1/4)^2 + y^2,   inside if q (q + x - 1/4) <= y^2 / 4
 *   period-2 bulb:   circle around -1 with radius 1/4:  (x + 1)^2 + y^2 <= 1/16
 *
 * Everything else is identical to v0_naive, so the pictures are
 * pixel-for-pixel the same.
 */
#include <math.h>
#include "mandel.h"

#ifndef VARIANT_NAME
#define VARIANT_NAME "v1_bulb"
#endif
const char *mandel_variant = VARIANT_NAME;

int mandel_skip_pixel(double x, double y)
{
    double y2 = y * y;
    double xq = x - 0.25;
    double q = xq * xq + y2;
    if (q * (q + xq) <= 0.25 * y2) return 1;           /* main cardioid */
    double xb = x + 1.0;
    if (xb * xb + y2 <= 0.0625) return 1;              /* period-2 bulb */
    return 0;
}

void mandel_compute(const View *v, float *out)
{
    for (int py = 0; py < v->h; py++) {
        for (int px = 0; px < v->w; px++) {
            double x0 = view_re(v, px);
            double y0 = view_im(v, py);

            if (mandel_skip_pixel(x0, y0)) {
                out[py * v->w + px] = -1.0f;              /* inside the set */
                continue;
            }

            double x = 0.0, y = 0.0;
            int n = 0;
            while (x * x + y * y <= MANDEL_BAILOUT_SQ && n < v->maxiter) {
                double xt = x * x - y * y + x0;
                y = 2.0 * x * y + y0;
                x = xt;
                n++;
            }

            float result;
            if (n >= v->maxiter) {
                result = -1.0f;
            } else {
                double log_zn = log(x * x + y * y) * 0.5;
                double nu = n + 1.0 - log2(log_zn);
                result = (float)(nu < 0.0 ? 0.0 : nu);
            }
            out[py * v->w + px] = result;
        }
    }
}
