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
