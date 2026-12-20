/* profile.c - built-in sampling profiler for one compute variant.
 *
 *   profile [--views full,seahorse,deep] [--size 800x600] [--hz 4000] [--runs 5]
 *           [--out results/profile]
 *
 * 1. Instruction level: a SIGPROF timer interrupts the process a few
 *    thousand times per second of CPU time and records the program
 *    counter. Only mandel_compute() runs while the timer is on, so the
 *    histogram shows exactly which instructions of the compute loop
 *    the time goes to. tools/profile.py maps the addresses to
 *    disassembly and source lines.
 * 2. Pixel level: since every iteration costs the same, the iteration
 *    count per pixel is a cost map. It is written as a PNG heat map
 *    plus statistics (how much of the work is spent on pixels inside
 *    the set, i.e. pixels that run all maxiter iterations).
 *
 * Output files: <out>_<variant>_pcs.csv (view,symbol,offset,count), <out>_<variant>_views.csv,
 *               <out>_<variant>_cost_<view>.png
 */
#include <dlfcn.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/ucontext.h>
#include "mandel.h"

#define MAXSAMPLES (1 << 22)
static uintptr_t *samples;
static volatile size_t nsamples;

static void on_prof(int sig, siginfo_t *si, void *ctx)
{
    (void)sig; (void)si;
    ucontext_t *uc = (ucontext_t *)ctx;
    if (nsamples < MAXSAMPLES)
        samples[nsamples++] = (uintptr_t)__darwin_arm_thread_state64_get_pc(uc->uc_mcontext->__ss);
}

static void timer_on(int hz)
{
    struct itimerval it = { { 0, 1000000 / hz }, { 0, 1000000 / hz } };
    setitimer(ITIMER_PROF, &it, NULL);
}
static void timer_off(void)
{
    struct itimerval it = { { 0, 0 }, { 0, 0 } };
    setitimer(ITIMER_PROF, &it, NULL);
}

typedef struct { const char *name; double cx, cy, width; int maxiter; } PView;
static const PView views[] = {      /* same views as bench.c */
    { "full",     -0.75,               0.0,                3.5,   1000 },
    { "seahorse", -0.743643887037151,  0.131825904205330,  0.01,  2000 },
    { "deep",     -0.7436438870371587, 0.1318259042053120, 2e-11, 6000 },
};
#define NV ((int)(sizeof views / sizeof views[0]))

/* Same loop as the baseline, used only to count iterations per pixel. */
static int iterations(double x0, double y0, int maxiter)
{
    double x = 0, y = 0;
    int n = 0;
    while (x * x + y * y <= MANDEL_BAILOUT_SQ && n < maxiter) {
        double xt = x * x - y * y + x0;
        y = 2 * x * y + y0; x = xt; n++;
    }
    return n;
}

/* Variants that skip pixels define a strong mandel_skip_pixel(). */
__attribute__((weak)) int mandel_skip_pixel(double x, double y)
{
    (void)x; (void)y;
    return 0;
}

/* "inferno"-like heat ramp for the cost map */
static void heat(double t, uint8_t *o)
{
    static const double s[][3] = { {0,0,4}, {40,11,84}, {101,21,110},
        {159,42,99}, {212,72,66}, {245,125,21}, {250,193,39}, {252,255,164} };
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    double f = t * 7; int i = (int)f; if (i > 6) i = 6; f -= i;
    for (int c = 0; c < 3; c++) o[c] = (uint8_t)(s[i][c] + (s[i + 1][c] - s[i][c]) * f);
}

static int cmp(const void *a, const void *b)
{
    uintptr_t x = *(const uintptr_t *)a, y = *(const uintptr_t *)b;
    return x < y ? -1 : x > y;
}

int main(int argc, char **argv)
{
    const char *list = NULL, *out = "results/profile";
    int w = 800, h = 600, hz = 4000, runs = 5;
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--views")) list = argv[i + 1];
        else if (!strcmp(argv[i], "--size")) sscanf(argv[i + 1], "%dx%d", &w, &h);
        else if (!strcmp(argv[i], "--hz")) hz = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--runs")) runs = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--out")) out = argv[i + 1];
    }
    samples = malloc(sizeof(uintptr_t) * MAXSAMPLES);
    float *it = malloc(sizeof(float) * w * h);
    uint8_t *rgb = malloc((size_t)w * h * 3);
    int *cnt = malloc(sizeof(int) * w * h);
    /* Touch the output buffer first. Otherwise its first-use page faults
     * enter the kernel, pending profiling signals are delivered there, and
     * the store instruction collects far too many samples.              */
    memset(it, 0, sizeof(float) * w * h);

    struct sigaction sa = {0};
    sa.sa_sigaction = on_prof;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(SIGPROF, &sa, NULL);

    char path[512];
    snprintf(path, sizeof path, "%s_%s_views.csv", out, mandel_variant);
    FILE *fv = fopen(path, "w");
    if (!fv) { perror(path); return 1; }
    fprintf(fv, "variant,view,width,height,maxiter,compute_ms,total_iter,"
                "inside_pixels,inside_iter_share,samples,skipped_pixels\n");

    /* instruction histogram, per view: offset into the symbol that
     * contains each sampled program counter (mostly mandel_compute)  */
    snprintf(path, sizeof path, "%s_%s_pcs.csv", out, mandel_variant);
    FILE *fp = fopen(path, "w");
    if (!fp) { perror(path); return 1; }
    fprintf(fp, "view,symbol,offset,count\n");

    for (int vi = 0; vi < NV; vi++) {
        if (list && !strstr(list, views[vi].name)) continue;
        View v = { w, h, views[vi].cx, views[vi].cy, views[vi].width / w,
                   views[vi].maxiter };
        size_t s0 = nsamples;
        timer_on(hz);
        double t0 = now_sec();
        for (int r = 0; r < runs; r++) mandel_compute(&v, it);
        double ms = (now_sec() - t0) * 1e3 / runs;   /* per frame */
        timer_off();

        /* cost map: iterations this variant really runs per pixel
         * (log scale, normalised to maxiter); skipped pixels cost 0      */
        double total = 0, inside_it = 0; long inside_px = 0, skipped = 0;
        for (int py = 0; py < h; py++)
            for (int px = 0; px < w; px++) {
                double re = view_re(&v, px), im = view_im(&v, py);
                if (mandel_skip_pixel(re, im)) {
                    cnt[py * w + px] = 0; skipped++; inside_px++;
                    continue;
                }
                int n = iterations(re, im, v.maxiter);
                cnt[py * w + px] = n;
                total += n;
                if (n >= v.maxiter) { inside_px++; inside_it += n; }
            }
        for (int i = 0; i < w * h; i++)
            heat(log1p(cnt[i]) / log1p(v.maxiter), rgb + 3 * i);
        snprintf(path, sizeof path, "%s_%s_cost_%s.png", out, mandel_variant, views[vi].name);
        save_png(path, rgb, w, h);

        fprintf(fv, "%s,%s,%d,%d,%d,%.3f,%.0f,%ld,%.4f,%zu,%ld\n", mandel_variant,
                views[vi].name, w, h, v.maxiter, ms, total, inside_px,
                total > 0 ? inside_it / total : 0.0, nsamples - s0, skipped);
        printf("%-9s %8.1f ms  %6zu samples  inside pixels %5.1f%%  take %5.1f%% of iterations\n",
               views[vi].name, ms, nsamples - s0, 100.0 * inside_px / (w * h),
               100.0 * inside_it / total);

        /* sort this view's samples, then run-length encode */
        qsort(samples + s0, nsamples - s0, sizeof(uintptr_t), cmp);
        for (size_t i = s0; i < nsamples;) {
            size_t j = i;
            while (j < nsamples && samples[j] == samples[i]) j++;
            Dl_info di;
            const char *sym = "?"; uintptr_t off = 0;
            if (dladdr((void *)samples[i], &di) && di.dli_sname) {
                sym = di.dli_sname; off = samples[i] - (uintptr_t)di.dli_saddr;
            }
            fprintf(fp, "%s,%s,%lu,%zu\n", views[vi].name, sym,
                    (unsigned long)off, j - i);
            i = j;
        }
    }
    fclose(fv);
    fclose(fp);
    printf("%zu samples in total\n", (size_t)nsamples);
    return 0;
}
