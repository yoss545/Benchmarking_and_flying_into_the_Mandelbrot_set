/* compute_v7_asm.c - step 7: the baseline with its iteration loop in
 * hand-written ARM64 assembler (src/mandel_loop_v7.S).
 *
 * Same as compute_v0_naive.c: one pixel at a time, one thread, double.
 * Only the while loop is replaced by a call to the assembler function;
 * build with -DASM=1 (straight translation), -DASM=2 (hand-tuned,
 * carries 2x and 2y) or -DASM=3 (hand-tuned, carries 2y; the fastest).
 * The rest is plain C, compiled with -O3.
 */
#include <math.h>
#include "mandel.h"

#ifndef ASM
#define ASM 1
#endif
#ifndef VARIANT_NAME
#define VARIANT_NAME "v7_asm"
#endif
const char *mandel_variant = VARIANT_NAME;

int mandel_iter_v1(double x0, double y0, int maxiter, double xy[2]);
int mandel_iter_v2(double x0, double y0, int maxiter, double xy[2]);
int mandel_iter_v3(double x0, double y0, int maxiter, double xy[2]);
#if ASM == 3
#define mandel_iter mandel_iter_v3
#elif ASM == 2
#define mandel_iter mandel_iter_v2
#else
#define mandel_iter mandel_iter_v1
#endif

void mandel_compute(const View *v, float *out)
{
    for (int py = 0; py < v->h; py++) {
        for (int px = 0; px < v->w; px++) {
            double x0 = view_re(v, px);
            double y0 = view_im(v, py);
            double xy[2];

            int n = mandel_iter(x0, y0, v->maxiter, xy);   /* assembler */
            double x = xy[0], y = xy[1];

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
