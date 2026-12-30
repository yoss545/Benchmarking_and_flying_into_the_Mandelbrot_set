/* compute_v19_blood.c - connects the Blood baseline to mandel.h.
 *
 * The calculation itself is blood/compute_v19_blood.blood, built as a
 * static library. Blood passes a slice as pointer plus length, so its
 * function needs the number of pixels as well. -DFMA=1 picks the version
 * with std.f64.fma.
 */
#include <stdio.h>
#include <stdlib.h>
#include "mandel.h"

const char *mandel_variant = VARIANT_NAME;

extern void blood_mandel_plain(const View *v, float *out, size_t len);
extern void blood_mandel_fma(const View *v, float *out, size_t len);
extern int32_t     blood_last_trap_code(void);
extern const char *blood_last_trap_msg(void);

void mandel_compute(const View *v, float *out)
{
    size_t len = (size_t)v->w * v->h;
#if FMA
    blood_mandel_fma(v, out, len);
#else
    blood_mandel_plain(v, out, len);
#endif
    if (blood_last_trap_code()) {           /* e.g. bounds check, overflow */
        fprintf(stderr, "blood trap: %s\n", blood_last_trap_msg());
        exit(1);
    }
}
