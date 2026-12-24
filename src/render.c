/* render.c - render one picture straight to PNG (no window).
 *
 *   render --size 3840x2160 --center -0.743643887,0.131825904
 *          --width 0.002 [--iter N] [--palette 0..5] [--period 6]
 *          [--offset 0.0] --out picture.png [--raw prefix] [--repeat n]
 *
 * --raw also writes prefix.f32 (smooth iteration count per pixel, float32)
 * and prefix.rgb (24-bit pixels), to compare variants exactly.
 * --repeat n renders n times and keeps the last picture (warm caches,
 * shader already compiled), as in the benchmarks.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mandel.h"

int main(int argc, char **argv)
{
    int w = 800, h = 600, iter = 0, pal = 0, repeat = 1;
    double cx = -0.75, cy = 0.0, width = 3.5, period = 6.0, offset = 0.0;
    const char *outp = "mandel.png", *raw = NULL;
    for (int i = 1; i < argc; i += 2) {
        const char *a = argv[i], *n = i + 1 < argc ? argv[i + 1] : NULL;
        if (!n) { fprintf(stderr, "missing value for %s\n", a); return 1; }
        if (!strcmp(a, "--size")) sscanf(n, "%dx%d", &w, &h);
        else if (!strcmp(a, "--center")) sscanf(n, "%lf,%lf", &cx, &cy);
        else if (!strcmp(a, "--width")) width = atof(n);
        else if (!strcmp(a, "--iter")) iter = atoi(n);
        else if (!strcmp(a, "--palette")) pal = atoi(n);
        else if (!strcmp(a, "--period")) period = atof(n);
        else if (!strcmp(a, "--offset")) offset = atof(n);
        else if (!strcmp(a, "--out")) outp = n;
        else if (!strcmp(a, "--raw")) raw = n;
        else if (!strcmp(a, "--repeat")) repeat = atoi(n);
        else { fprintf(stderr, "unknown option %s\n", a); return 1; }
    }
    View v = { w, h, cx, cy, width / w, 0 };
    v.maxiter = iter > 0 ? iter : auto_maxiter(&v);

    float *it = malloc(sizeof(float) * w * h);
    uint8_t *rgb = malloc((size_t)w * h * 3);
    for (int r = 1; r < repeat; r++) mandel_render(&v, it, rgb, pal, period, offset);
    double t0 = now_sec();
    mandel_render(&v, it, rgb, pal, period, offset);   /* compute + colour */
    double t1 = now_sec();
    if (save_png(outp, rgb, w, h) != 0) { fprintf(stderr, "save failed\n"); return 1; }
    if (raw) {
        char path[1024];
        snprintf(path, sizeof path, "%s.f32", raw);
        FILE *f = fopen(path, "wb");
        if (f) { fwrite(it, sizeof(float), (size_t)w * h, f); fclose(f); }
        snprintf(path, sizeof path, "%s.rgb", raw);
        f = fopen(path, "wb");
        if (f) { fwrite(rgb, 3, (size_t)w * h, f); fclose(f); }
    }
    printf("%s: %dx%d, %d iter, %s, compute+colour %.1f ms (%s)\n", outp, w, h,
           v.maxiter, palette_name(pal), (t1 - t0) * 1e3, mandel_variant);
    free(it); free(rgb);
    return 0;
}
