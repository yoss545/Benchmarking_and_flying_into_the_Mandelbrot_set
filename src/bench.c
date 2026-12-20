/* bench.c - headless benchmark for one compute variant.
 *
 *   bench [--sizes 800x600,1920x1080] [--runs 3] [--views full,seahorse,deep]
 *         [--csv results/bench.csv] [--label text]
 *
 * For each view and size it runs mandel_compute() --runs times and
 * reports the best and median wall time, megapixels/s and
 * gigaiterations/s. Colouring is timed separately because it does not
 * change between compute variants. Rows are appended to the CSV so
 * runs of different variants end up in one table.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/utsname.h>
#include "mandel.h"

typedef struct { const char *name; double cx, cy, width; int maxiter; } BenchView;

static const BenchView views[] = {
    /* whole set: lots of fast-escaping pixels plus a big black interior */
    { "full",     -0.75,               0.0,               3.5,    1000 },
    /* seahorse valley: detailed boundary, high iteration counts        */
    { "seahorse", -0.743643887037151,  0.131825904205330, 0.01,   2000 },
    /* deep zoom near the limit of double precision                     */
    { "deep",     -0.7436438870371587, 0.1318259042053120, 2e-11, 6000 },
};
#define NVIEWS ((int)(sizeof views / sizeof views[0]))

/* Untimed reference count of total iterations, for Giter/s. */
static double count_iterations(const View *v)
{
    double total = 0;
    for (int py = 0; py < v->h; py++)
        for (int px = 0; px < v->w; px++) {
            double x0 = view_re(v, px), y0 = view_im(v, py), x = 0, y = 0;
            int n = 0;
            while (x * x + y * y <= MANDEL_BAILOUT_SQ && n < v->maxiter) {
                double xt = x * x - y * y + x0;
                y = 2 * x * y + y0; x = xt; n++;
            }
            total += n;
        }
    return total;
}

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
    const char *sizes = "800x600";
    const char *view_list = NULL;
    const char *csv = "results/bench.csv";
    const char *label = "";
    int runs = 3;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--sizes") && i + 1 < argc) sizes = argv[++i];
        else if (!strcmp(argv[i], "--runs") && i + 1 < argc) runs = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--views") && i + 1 < argc) view_list = argv[++i];
        else if (!strcmp(argv[i], "--csv") && i + 1 < argc) csv = argv[++i];
        else if (!strcmp(argv[i], "--label") && i + 1 < argc) label = argv[++i];
        else { fprintf(stderr, "unknown option %s\n", argv[i]); return 1; }
    }
    if (runs < 1) runs = 1;

    FILE *out = fopen(csv, "a");
    if (out && ftell(out) == 0)
        fprintf(out, "variant,label,view,width,height,maxiter,runs,"
                     "best_ms,median_ms,mpix_s,giter_s,color_ms\n");

    printf("variant %s %s\n", mandel_variant, label);
    printf("%-9s %10s %7s %10s %10s %9s %9s %9s\n", "view", "size", "maxit",
           "best ms", "median ms", "Mpix/s", "Giter/s", "color ms");

    char buf[256];
    snprintf(buf, sizeof buf, "%s", sizes);
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        int w, h;
        if (sscanf(tok, "%dx%d", &w, &h) != 2) continue;
        float *it = malloc(sizeof(float) * w * h);
        uint8_t *rgb = malloc((size_t)w * h * 3);
        double *t = malloc(sizeof(double) * runs);

        for (int vi = 0; vi < NVIEWS; vi++) {
            if (!contains(view_list, views[vi].name)) continue;
            View v = { w, h, views[vi].cx, views[vi].cy,
                       views[vi].width / w, views[vi].maxiter };
            double iters = count_iterations(&v);
            for (int r = 0; r < runs; r++) {
                double t0 = now_sec();
                mandel_compute(&v, it);
                t[r] = now_sec() - t0;
            }
            qsort(t, runs, sizeof(double), cmp_d);
            double best = t[0], med = t[runs / 2];
            double c0 = now_sec();
            colorize(it, rgb, w * h, 0, 6.0, 0.0);
            double cms = (now_sec() - c0) * 1000.0;

            double mpix = (double)w * h / med / 1e6;
            double giter = iters / med / 1e9;
            printf("%-9s %10s %7d %10.2f %10.2f %9.2f %9.3f %9.2f\n",
                   views[vi].name, tok, v.maxiter, best * 1e3, med * 1e3,
                   mpix, giter, cms);
            fflush(stdout);
            if (out)
                fprintf(out, "%s,%s,%s,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.4f,%.3f\n",
                        mandel_variant, label, views[vi].name, w, h, v.maxiter,
                        runs, best * 1e3, med * 1e3, mpix, giter, cms);
        }
        free(it); free(rgb); free(t);
    }
    if (out) fclose(out);
    return 0;
}
