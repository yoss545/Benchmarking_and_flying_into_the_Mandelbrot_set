/* mandel.h - shared interface for all Mandelbrot compute variants.
 *
 * Every optimization lives in its own src/compute_<variant>.c that
 * implements mandel_compute(). The viewer, the benchmark and the
 * PNG renderer link against exactly one variant, so the same front
 * ends can time and display every implementation.
 */
#ifndef MANDEL_H
#define MANDEL_H

#include <stdint.h>

typedef struct {
    int    w, h;       /* image size in pixels                         */
    double cx, cy;     /* complex coordinate of the image centre       */
    double scale;      /* complex units per pixel (same in x and y)    */
    int    maxiter;    /* iteration limit                              */
} View;

/* Escape radius. A large radius makes the smooth colouring smoother. */
#define MANDEL_BAILOUT_SQ (256.0 * 256.0)

/* Name of the compiled-in variant, e.g. "v0_naive". */
extern const char *mandel_variant;

/* Compute the smooth (continuous) iteration count for every pixel.
 * out[y*w + x] = smooth escape count (>= 0), or -1.0f if the point did
 * not escape within maxiter (treated as inside the set).               */
void mandel_compute(const View *v, float *out);

/* ---- colouring (palette.c) ------------------------------------------ */
int         palette_count(void);
const char *palette_name(int p);
/* Map smooth counts to 24-bit RGB (3 bytes per pixel, row-major).
 * period = iterations per full trip through the palette.              */
void colorize(const float *iters, uint8_t *rgb, int n, int palette,
              double period, double offset);
/* The same on all cores (same RGB output). */
void colorize_parallel(const float *iters, uint8_t *rgb, int n, int palette,
                       double period, double offset);
/* The baked gradient of a palette: PALETTE_LUT_N entries of r, g, b. */
#define PALETTE_LUT_N 4096
const uint8_t *palette_lut(int palette);

/* Calculation plus colouring, from the start to the finished RGB picture.
 * Default (palette.c): mandel_compute(), then colorize() on one core; a
 * variant may define its own (step 17).                                */
void mandel_render(const View *v, float *iters, uint8_t *rgb, int palette,
                   double period, double offset);

/* A quick picture while the view is moving (viewer). Returns 1 if it is
 * exact, i.e. the same as mandel_render(), else 0; *how names the path.
 * Default (palette.c): mandel_render(), exact. The performance baseline
 * defines its own (GPU float, GPU+CPU, or exact).                        */
int mandel_render_fast(const View *v, float *iters, uint8_t *rgb, int palette,
                       double period, double offset, const char **how);

/* ---- precision ------------------------------------------------------- */
/* log2(pixel spacing / spacing of numbers with `bits` significand bits at
 * the largest coordinate of the view): how many bits of each pixel's c
 * lie below the pixel spacing. Double has 53 bits, float 24.            */
double view_margin_bits(const View *v, int bits);
/* The viewer warns below this margin of double. Measured with
 * tools/precision_limit.py against a double-double reference: double's
 * first horizontal streaks show at about 0 to 0.5 bits, so the warning
 * comes one to two zoom doublings before that.                         */
#ifndef DOUBLE_LIMIT_BITS
#define DOUBLE_LIMIT_BITS 2.0
#endif

/* ---- helpers --------------------------------------------------------- */
/* Pixel -> complex plane */
static inline double view_re(const View *v, double px) {
    return v->cx + (px - v->w * 0.5 + 0.5) * v->scale;
}
static inline double view_im(const View *v, double py) {
    return v->cy - (py - v->h * 0.5 + 0.5) * v->scale;
}
/* Default view: the whole set, x from -2.5 to 1.0. */
void view_default(View *v, int w, int h);
/* Iteration limit that grows with zoom depth. */
int  auto_maxiter(const View *v);

/* Write a 24-bit RGB buffer as PNG (png_save.c, uses macOS ImageIO).
 * Returns 0 on success.                                               */
int  save_png(const char *path, const uint8_t *rgb, int w, int h);

/* Monotonic time in seconds. */
double now_sec(void);

#endif
