/* compute_v15_chain.c - open point 6: step 7's shorter calculation chain
 * (mandel_iter_v3 in src/mandel_loop_v7.S) in plain C.
 *
 * The baseline (compute_v0_naive.c) computes y' = 2.0 * x * y + y0. The
 * chain from one x to the next then runs through four operations:
 *     x -> 2x (add) -> y' (fused multiply-add) -> y'*y' (multiply)
 *       -> x'' (fused multiply-subtract, add)
 * Here 2y is carried along instead (y2 = y + y, computed next to the
 * multiply y*y, off the chain), and y' = x * y2 + y0. The exact product
 * x * (2y) equals (2x) * y, and the fused multiply-add rounds once, so
 * every value is the baseline's: the pictures are bit-identical.
 * One pixel at a time, one thread, double, plain -O3: only the order of
 * the operations changes, nothing else.
 */
#include <math.h>
#include "mandel.h"

#ifndef VARIANT_NAME
#define VARIANT_NAME "v15_chain"
#endif
const char *mandel_variant = VARIANT_NAME;

void mandel_compute(const View *v, float *out)
{
    for (int py = 0; py < v->h; py++) {
        for (int px = 0; px < v->w; px++) {
            double x0 = view_re(v, px);
            double y0 = view_im(v, py);
            double x = 0.0, y = 0.0, y2 = 0.0;      /* y2 = 2y, exact     */
            int n = 0;

            while (x * x + y * y <= MANDEL_BAILOUT_SQ && n < v->maxiter) {
                double xt = x * x - y * y + x0;
                y = x * y2 + y0;                    /* = 2xy + y0 exactly */
                y2 = y + y;
                x = xt;
                n++;
            }

            float result;
            if (n >= v->maxiter) {
                result = -1.0f;                       /* inside the set */
            } else {
                double log_zn = log(x * x + y * y) * 0.5;
                double nu = n + 1.0 - log2(log_zn);
                result = (float)(nu < 0.0 ? 0.0 : nu);
            }
            out[py * v->w + px] = result;
        }
    }
}
