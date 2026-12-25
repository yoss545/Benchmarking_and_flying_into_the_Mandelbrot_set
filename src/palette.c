/* palette.c - colour schemes and shared helpers.
 *
 * Each palette is a cyclic gradient given by control points. The
 * gradient is baked into a 4096-entry lookup table once, then every
 * pixel is a table lookup with linear interpolation.
 */
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#include <time.h>
#include "mandel.h"

typedef struct { double pos; uint8_t r, g, b; } Stop;
typedef struct { const char *name; int nstops; Stop stops[8]; } Palette;

static const Palette palettes[] = {
    { "Ultra Fractal", 5, {
        { 0.0000,   0,   7, 100 },
        { 0.1600,  32, 107, 203 },
        { 0.4200, 237, 255, 255 },
        { 0.6425, 255, 170,   0 },
        { 0.8575,   0,   2,   0 } } },
    { "Fire", 5, {
        { 0.00,   0,   0,   0 },
        { 0.25, 128,   0,   0 },
        { 0.50, 255,  96,   0 },
        { 0.70, 255, 220,  40 },
        { 0.85, 255, 255, 220 } } },
    { "Ocean", 5, {
        { 0.00,   2,   8,  32 },
        { 0.30,   0,  80, 130 },
        { 0.55,  40, 190, 180 },
        { 0.75, 200, 255, 230 },
        { 0.90,  20,  60, 110 } } },
    { "Twilight", 5, {
        { 0.00,  20,   4,  40 },
        { 0.25, 110,  20, 120 },
        { 0.50, 230,  80, 110 },
        { 0.70, 255, 190, 140 },
        { 0.85,  60,  20,  90 } } },
    { "Electric", 6, {
        { 0.00,   0,   0,  20 },
        { 0.20,   0, 120, 255 },
        { 0.40,   0, 255, 200 },
        { 0.55, 255, 255, 255 },
        { 0.70, 255,   0, 180 },
        { 0.85,  40,   0,  80 } } },
    { "Greyscale", 2, {
        { 0.00,  10,  10,  10 },
        { 0.50, 245, 245, 245 } } },
};
#define NPAL ((int)(sizeof palettes / sizeof palettes[0]))
#define LUT_N PALETTE_LUT_N

static uint8_t lut[NPAL][LUT_N][3];
static int lut_ready = 0;

/* smoothstep blend between neighbouring stops gives softer bands */
static double smooth(double t) { return t * t * (3.0 - 2.0 * t); }

static void build_luts(void)
{
    for (int p = 0; p < NPAL; p++) {
        const Palette *pal = &palettes[p];
        for (int i = 0; i < LUT_N; i++) {
            double t = (double)i / LUT_N;
            /* find the stop segment containing t (cyclic) */
            int a = pal->nstops - 1, b = 0;
            for (int s = 0; s < pal->nstops; s++)
                if (pal->stops[s].pos <= t) { a = s; b = (s + 1) % pal->nstops; }
            double pa = pal->stops[a].pos, pb = pal->stops[b].pos;
            if (pb <= pa) pb += 1.0;
            double tt = t < pa ? t + 1.0 : t;
            double f = smooth((tt - pa) / (pb - pa));
            const Stop *A = &pal->stops[a], *B = &pal->stops[b];
            lut[p][i][0] = (uint8_t)lrint(A->r + (B->r - A->r) * f);
            lut[p][i][1] = (uint8_t)lrint(A->g + (B->g - A->g) * f);
            lut[p][i][2] = (uint8_t)lrint(A->b + (B->b - A->b) * f);
        }
    }
    lut_ready = 1;
}

int palette_count(void) { return NPAL; }
const char *palette_name(int p) { return palettes[((p % NPAL) + NPAL) % NPAL].name; }

void colorize(const float *iters, uint8_t *rgb, int n, int palette,
              double period, double offset)
{
    if (!lut_ready) build_luts();
    int p = ((palette % NPAL) + NPAL) % NPAL;
    double k = LUT_N / period;
    for (int i = 0; i < n; i++) {
        float it = iters[i];
        uint8_t *o = rgb + 3 * i;
        if (it < 0.0f) { o[0] = o[1] = o[2] = 0; continue; }
        /* sqrt compresses the huge range of counts in deep zooms so the
         * colour bands stay a pleasant width                          */
        double t = sqrt((double)it) * k + offset * LUT_N;
        double fl = floor(t);
        double f = t - fl;
        long i0 = ((long)fl % LUT_N + LUT_N) % LUT_N;
        long i1 = (i0 + 1) % LUT_N;
        for (int c = 0; c < 3; c++)
            o[c] = (uint8_t)(lut[p][i0][c] + (lut[p][i1][c] - lut[p][i0][c]) * f);
    }
}

/* The baked table of palette p: LUT_N entries of r, g, b (for the GPU). */
const uint8_t *palette_lut(int palette)
{
    if (!lut_ready) build_luts();
    return &lut[((palette % NPAL) + NPAL) % NPAL][0][0];
}

/* colorize() on all cores: every thread colours one contiguous slice.
 * Each pixel is coloured exactly as by colorize(), so the RGB output is
 * the same. Generic "parallel for" over independent elements. */
typedef struct {
    const float *iters; uint8_t *rgb; int n, palette; double period, offset;
    pthread_t th;
} Slice;
static void *color_slice(void *arg)
{
    Slice *s = arg;
    colorize(s->iters, s->rgb, s->n, s->palette, s->period, s->offset);
    return NULL;
}
void colorize_parallel(const float *iters, uint8_t *rgb, int n, int palette,
                       double period, double offset)
{
    if (!lut_ready) build_luts();             /* once, before the threads */
    int T = 0;
    size_t len = sizeof T;
    const char *e = getenv("MANDEL_THREADS");
    if (e) T = atoi(e);
    if (T <= 0 && (sysctlbyname("hw.ncpu", &T, &len, NULL, 0) != 0 || T <= 0)) T = 1;
    if (T > 64) T = 64;
    Slice s[64];
    for (int t = 0; t < T; t++) {
        int a = (int)((long)n * t / T), b = (int)((long)n * (t + 1) / T);
        s[t] = (Slice){ iters + a, rgb + 3 * (size_t)a, b - a, palette, period, offset, 0 };
    }
    for (int t = 1; t < T; t++) pthread_create(&s[t].th, NULL, color_slice, &s[t]);
    color_slice(&s[0]);
    for (int t = 1; t < T; t++) pthread_join(s[t].th, NULL);
}

/* From the start of the calculation to the finished RGB picture. This
 * default (calculation, then colorize() on one core) is used by every
 * variant that does not define its own mandel_render (step 17 does). */
__attribute__((weak))
void mandel_render(const View *v, float *iters, uint8_t *rgb, int palette,
                   double period, double offset)
{
    mandel_compute(v, iters);
    colorize(iters, rgb, v->w * v->h, palette, period, offset);
}

__attribute__((weak))
int mandel_render_fast(const View *v, float *iters, uint8_t *rgb, int palette,
                       double period, double offset, const char **how)
{
    mandel_render(v, iters, rgb, palette, period, offset);
    if (how) *how = "exact";
    return 1;
}

double view_margin_bits(const View *v, int bits)
{
    double mx = fabs(v->cx) + 0.5 * v->w * v->scale;
    double my = fabs(v->cy) + 0.5 * v->h * v->scale;
    int e;
    frexp(mx > my ? mx : my, &e);           /* largest |coordinate| < 2^e */
    return log2(v->scale) - (e - bits);     /* spacing there: 2^(e-bits)  */
}

void view_default(View *v, int w, int h)
{
    v->w = w; v->h = h;
    v->cx = -0.75; v->cy = 0.0;
    /* fit x in [-2.5, 1.0] and y in [-1.25, 1.25] */
    double sx = 3.5 / w, sy = 2.5 / h;
    v->scale = sx > sy ? sx : sy;
    v->maxiter = auto_maxiter(v);
}

int auto_maxiter(const View *v)
{
    /* zoom relative to the full view; add iterations per decade */
    double zoom = (3.5 / v->w) / v->scale;
    if (zoom < 1.0) zoom = 1.0;
    double z = log10(zoom);
    int m = (int)(256.0 + 200.0 * z + 40.0 * z * z);
    return m > 100000 ? 100000 : m;
}

double now_sec(void)
{
    return (double)clock_gettime_nsec_np(CLOCK_UPTIME_RAW) * 1e-9;
}
