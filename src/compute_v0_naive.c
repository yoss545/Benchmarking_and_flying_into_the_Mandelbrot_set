/* compute_v0_naive.c - the unoptimized baseline.
 *
 * Straightforward escape-time algorithm, one pixel at a time, one
 * thread, doubles, no tricks. Everything later is measured against
 * this file.
 */
#include <math.h>
#include "mandel.h"

#ifndef VARIANT_NAME
#define VARIANT_NAME "v0_naive"
#endif
const char *mandel_variant = VARIANT_NAME;

void mandel_compute(const View *v, float *out)
{
    for (int py = 0; py < v->h; py++) {
        for (int px = 0; px < v->w; px++) {
            double x0 = view_re(v, px);
            double y0 = view_im(v, py);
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
                result = -1.0f;                       /* inside the set */
            } else {
                /* continuous iteration count:
                 * nu = n + 1 - log2(log|z|)                            */
                double log_zn = log(x * x + y * y) * 0.5;
                double nu = n + 1.0 - log2(log_zn);
                result = (float)(nu < 0.0 ? 0.0 : nu);
            }
            out[py * v->w + px] = result;
        }
    }
}
