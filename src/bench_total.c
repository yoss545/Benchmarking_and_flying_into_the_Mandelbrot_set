/* bench_total.c - step 17: wall time from the start of the calculation to
 * the finished RGB picture (mandel_render: calculation plus colouring).
 *
 *   bench_total [--runs 5] [--views full,seahorse,deep]
 *               [--csv results/bench_total.csv] [--label text]
 *               [--size WxH] [--fast]
 *
 * --size: other picture sizes, same view widths (default 800x600).
 * --fast: time mandel_render_fast() (the viewer's quick picture while the
 *         view moves) instead of the exact mandel_render().
 *
 * Same views and size (800x600) as bench.c, palette 0, period 6. For a
 * variant without its own mandel_render the time is mandel_compute() plus
 * colorize() on one core (the default in palette.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mandel.h"

typedef struct { const char *name; double cx, cy, width; int maxiter; } BenchView;
static const BenchView views[] = {
    { "full",     -0.75,               0.0,               3.5,    1000 },
    { "seahorse", -0.743643887037151,  0.131825904205330, 0.01,   2000 },
    { "deep",     -0.7436438870371587, 0.1318259042053120, 2e-11, 6000 },
};
#define NVIEWS ((int)(sizeof views / sizeof views[0]))

static int cmp_d(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y;
}

static int contains(const char *list, const char *name)
{
    if (!list) return 1;
    size_t n = strlen(name);
    for (const char *p = list; (p = strstr(p, name)); p += n)
        if ((p == list || p[-1] == ',') && (p[n] == ',' || p[n] == 0)) return 1;
    return 0;
}

int main(int argc, char **argv)
{
    const char *view_list = NULL, *csv = "results/bench_total.csv", *label = "";
    int runs = 5, w = 800, h = 600, fast = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--runs") && i + 1 < argc) runs = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--views") && i + 1 < argc) view_list = argv[++i];
        else if (!strcmp(argv[i], "--csv") && i + 1 < argc) csv = argv[++i];
        else if (!strcmp(argv[i], "--label") && i + 1 < argc) label = argv[++i];
        else if (!strcmp(argv[i], "--size") && i + 1 < argc) sscanf(argv[++i], "%dx%d", &w, &h);
        else if (!strcmp(argv[i], "--fast")) fast = 1;
        else { fprintf(stderr, "unknown option %s\n", argv[i]); return 1; }
    }
    if (runs < 1) runs = 1;
    FILE *out = fopen(csv, "a");
    if (out && ftell(out) == 0)
        fprintf(out, "variant,label,view,width,height,maxiter,runs,best_ms,median_ms\n");
    float *it = malloc(sizeof(float) * w * h);
    uint8_t *rgb = malloc((size_t)w * h * 3);
    double *t = malloc(sizeof(double) * runs);
    printf("variant %s %s\n", mandel_variant, label);
    for (int vi = 0; vi < NVIEWS; vi++) {
        if (!contains(view_list, views[vi].name)) continue;
        View v = { w, h, views[vi].cx, views[vi].cy, views[vi].width / w, views[vi].maxiter };
        const char *how = "exact";
        for (int r = 0; r < runs; r++) {
            double t0 = now_sec();
            if (fast) mandel_render_fast(&v, it, rgb, 0, 6.0, 0.0, &how);
            else mandel_render(&v, it, rgb, 0, 6.0, 0.0);
            t[r] = now_sec() - t0;
        }
        qsort(t, runs, sizeof(double), cmp_d);
        printf("%-9s best %8.2f ms  median %8.2f ms  (%s)\n", views[vi].name, t[0] * 1e3,
               t[runs / 2] * 1e3, how);
        if (out)
            fprintf(out, "%s,%s,%s,%d,%d,%d,%d,%.3f,%.3f\n", mandel_variant, label,
                    views[vi].name, w, h, v.maxiter, runs, t[0] * 1e3, t[runs / 2] * 1e3);
    }
    if (out) fclose(out);
    free(it); free(rgb); free(t);
    return 0;
}
