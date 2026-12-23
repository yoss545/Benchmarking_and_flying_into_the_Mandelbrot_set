/* compute_v3_neon.c - step 3b: several pixels at once with NEON SIMD.
 *
 * Same scheme as compute_v3_ilp.c (lanes, z iterated unconditionally,
 * result copied while counting, refilling every BLOCK iterations), but
 * the arithmetic uses NEON
 * vector instructions: one float64x2_t register holds the values of
 * two pixels, and one instruction works on both. VECS vectors are
 * iterated side by side, so 2 * VECS pixels are in flight:
 *   VECS = 1: SIMD only (still waits on its own dependency chain)
 *   VECS = 4: SIMD and interleaving combined
 *
 * The operations are written to round exactly like the scalar code
 * (same fused multiply-adds), so the pictures are bit-identical.
 */
#include <arm_neon.h>
#include <math.h>
#include "mandel.h"

#ifndef VECS
#define VECS 4
#endif
#ifndef BLOCK
#define BLOCK 8
#endif
#define LANES (2 * VECS)
#ifndef VARIANT_NAME
#define VARIANT_NAME "v3_neon"
#endif
const char *mandel_variant = VARIANT_NAME;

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
    long next = 0;

    /* lane state as plain arrays; loaded into vectors for each block */
    double x[LANES], y[LANES], cx[LANES], cy[LANES];
    double zx[LANES], zy[LANES];
    int64_t n[LANES];
    long id[LANES];

    for (int k = 0; k < LANES; k++) {
        x[k] = y[k] = cx[k] = cy[k] = zx[k] = zy[k] = 0.0;
        if (next < total) {
            id[k] = next;
            cx[k] = view_re(v, next % v->w);
            cy[k] = view_im(v, next / v->w);
            n[k] = 0;
            next++;
        } else {
            id[k] = -1; n[k] = maxiter;
        }
    }

    const float64x2_t bail = vdupq_n_f64(MANDEL_BAILOUT_SQ);
    const int64x2_t maxv = vdupq_n_s64(maxiter);

    int live = 1;
    while (live) {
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
                float64x2_t yy = vmulq_f64(Y[j], Y[j]);                  /* y*y          */
                float64x2_t r2 = vfmaq_f64(yy, X[j], X[j]);              /* x*x + y*y    */
                uint64x2_t act = vandq_u64(vcleq_f64(r2, bail),          /* not escaped  */
                                           vcltq_s64(N[j], maxv));       /* and n < max  */
                /* x*x - y*y + cx, rounded like the scalar fnmsub + fadd:
                 * cx - (y*y - x*x) with the inner part fused           */
                float64x2_t xt = vsubq_f64(CX[j], vfmsq_f64(yy, X[j], X[j]));
                float64x2_t yt = vfmaq_f64(CY[j], vaddq_f64(X[j], X[j]), Y[j]);
                X[j] = xt;                                               /* always       */
                Y[j] = yt;                                               /* iterate      */
                ZX[j] = vbslq_f64(act, xt, ZX[j]);                       /* result while */
                ZY[j] = vbslq_f64(act, yt, ZY[j]);                       /* counting     */
                N[j] = vsubq_s64(N[j], vreinterpretq_s64_u64(act));      /* n += act     */
            }
        }
        for (int j = 0; j < VECS; j++) {
            vst1q_f64(&x[2 * j], X[j]); vst1q_f64(&y[2 * j], Y[j]);
            vst1q_f64(&zx[2 * j], ZX[j]); vst1q_f64(&zy[2 * j], ZY[j]);
            vst1q_s64(&n[2 * j], N[j]);
        }
        /* finished lanes: write the pixel, take the next one (scalar) */
        live = 0;
        for (int k = 0; k < LANES; k++) {
            if (id[k] < 0) continue;
            if (zx[k] * zx[k] + zy[k] * zy[k] <= MANDEL_BAILOUT_SQ && n[k] < maxiter) {
                live = 1;
                continue;
            }
            out[id[k]] = finish(zx[k], zy[k], (int)n[k], maxiter);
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
