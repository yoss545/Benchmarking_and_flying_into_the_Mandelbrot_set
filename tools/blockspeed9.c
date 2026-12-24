/* blockspeed9.c - step 9 side test: cycles per pixel-iteration of the SME
 * bare blocks (src/mandel_sme_v9.S), all lanes on one point inside the
 * set, no per-pixel work. Clock from the 1-cycle add chain.
 * Built by tools/sweep_step9.sh with compute_v9_sme.c (-DBLOCKSPEED).
 *   blockspeed9 lanes K   -> prints cycles per pixel-iteration
 */
#include <pthread/qos.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "mandel.h"

uint64_t lat_add(uint64_t);
long v9_bare_only(int blocks);

static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv)
{
    int lanes = argc > 1 ? atoi(argv[1]) : 128;
    int k = argc > 2 ? atoi(argv[2]) : 16;
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
    int blocks = 4000000 / k;
    double c[9];
    for (int r = 0; r < 9; r++) {
        double t0 = now_sec();
        lat_add(10000000);
        double add = (now_sec() - t0) / (10000000.0 * 8);
        t0 = now_sec();
        long it = v9_bare_only(blocks);
        c[r] = (now_sec() - t0) / add / ((double)it * lanes);
    }
    qsort(c, 9, sizeof c[0], cmp);
    printf("%.3f\n", c[4]);
    return 0;
}
