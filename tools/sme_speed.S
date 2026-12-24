// sme_speed.S - step 9 side test: speed of the M4's matrix unit (SME).
// Each function runs x0 iterations of a loop that repeats a body of
// instructions 4 times, inside one smstart/smstop. Chains (each
// instruction needs the result of the one before) give the latency,
// independent instructions give the throughput. tools/sme_speed.c divides
// by the clock measured with the integer add chain.
// Build: -march=armv9-a+sme2+sme-f64f64.  "%%" separates instructions.
        .text
// d8-d15 are callee-saved, and they are the low halves of z8-z15, which
// smstart and smstop clear, so every function saves them.
.macro BENCH name, body
        .globl  _\name
        .p2align 4
_\name:
        stp     d8, d9, [sp, #-64]!
        stp     d10, d11, [sp, #16]
        stp     d12, d13, [sp, #32]
        stp     d14, d15, [sp, #48]
        sub     sp, sp, #4096
        smstart
        ptrue   p0.d
        ptrue   pn8.d
        fdup    z0.d, #1.0
        fdup    z1.d, #1.0
        fdup    z2.d, #0.5
        mov     z3.d, z2.d
        mov     z4.d, z1.d
        mov     z5.d, z1.d
        mov     z6.d, z1.d
        mov     z7.d, z1.d
        mov     w8, #0
        mov     w9, #8
        mov     w10, #16
        mov     w11, #24
        mov     x1, sp
        add     x2, sp, #2048
        mov     w12, #0
1:
        .rept 4
        \body
        .endr
        subs    x0, x0, #1
        b.ne    1b
        smstop
        add     sp, sp, #4096
        ldp     d10, d11, [sp, #16]
        ldp     d12, d13, [sp, #32]
        ldp     d14, d15, [sp, #48]
        ldp     d8, d9, [sp], #64
        mov     x0, #0
        ret
.endm

        .globl  _sme_add
        .p2align 4
_sme_add:                       // the clock: 1-cycle integer add chain
        mov     x1, #1
1:      .rept 32
        add     x1, x1, x1
        .endr
        subs    x0, x0, #1
        b.ne    1b
        mov     x0, x1
        ret

// --- streaming SVE vector instructions on Z registers (8 doubles each)
        BENCH lat_sv_fmla, "fmla z0.d, p0/m, z1.d, z2.d"
        BENCH tp_sv_fmla, "fmla z16.d, p0/m, z1.d, z2.d %% fmla z17.d, p0/m, z1.d, z2.d %% fmla z18.d, p0/m, z1.d, z2.d %% fmla z19.d, p0/m, z1.d, z2.d %% fmla z20.d, p0/m, z1.d, z2.d %% fmla z21.d, p0/m, z1.d, z2.d %% fmla z22.d, p0/m, z1.d, z2.d %% fmla z23.d, p0/m, z1.d, z2.d"
        BENCH lat_sv_fmul, "fmul z0.d, z0.d, z1.d"
        BENCH tp_sv_fmul, "fmul z16.d, z1.d, z2.d %% fmul z17.d, z1.d, z2.d %% fmul z18.d, z1.d, z2.d %% fmul z19.d, z1.d, z2.d %% fmul z20.d, z1.d, z2.d %% fmul z21.d, z1.d, z2.d %% fmul z22.d, z1.d, z2.d %% fmul z23.d, z1.d, z2.d"
        BENCH lat_sv_fadd, "fadd z0.d, z0.d, z2.d"
        BENCH tp_sv_fadd, "fadd z16.d, z1.d, z2.d %% fadd z17.d, z1.d, z2.d %% fadd z18.d, z1.d, z2.d %% fadd z19.d, z1.d, z2.d %% fadd z20.d, z1.d, z2.d %% fadd z21.d, z1.d, z2.d %% fadd z22.d, z1.d, z2.d %% fadd z23.d, z1.d, z2.d"

// --- SME2 multi-vector multiply-add into the ZA array: 4 vectors = 32 doubles
        BENCH lat_za_fmla4, "fmla za.d[w8, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d}"
        BENCH tp_za_fmla4, "fmla za.d[w8, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% fmla za.d[w8, 1, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% fmla za.d[w8, 2, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% fmla za.d[w8, 3, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% fmla za.d[w8, 4, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% fmla za.d[w8, 5, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% fmla za.d[w8, 6, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% fmla za.d[w8, 7, vgx4], {z0.d-z3.d}, {z4.d-z7.d}"
        BENCH tp_za_fmla2, "fmla za.d[w8, 0, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% fmla za.d[w8, 1, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% fmla za.d[w8, 2, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% fmla za.d[w8, 3, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% fmla za.d[w8, 4, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% fmla za.d[w8, 5, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% fmla za.d[w8, 6, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% fmla za.d[w8, 7, vgx2], {z0.d-z1.d}, {z4.d-z5.d}"
        BENCH tp_za_fadd4, "fadd za.d[w8, 0, vgx4], {z0.d-z3.d} %% fadd za.d[w8, 1, vgx4], {z0.d-z3.d} %% fadd za.d[w8, 2, vgx4], {z0.d-z3.d} %% fadd za.d[w8, 3, vgx4], {z0.d-z3.d} %% fadd za.d[w8, 4, vgx4], {z0.d-z3.d} %% fadd za.d[w8, 5, vgx4], {z0.d-z3.d} %% fadd za.d[w8, 6, vgx4], {z0.d-z3.d} %% fadd za.d[w8, 7, vgx4], {z0.d-z3.d}"
// --- moving 4 vectors between ZA and Z registers
        BENCH tp_mova_out4, "mova {z16.d-z19.d}, za.d[w8, 0, vgx4] %% mova {z20.d-z23.d}, za.d[w8, 1, vgx4] %% mova {z24.d-z27.d}, za.d[w8, 2, vgx4] %% mova {z28.d-z31.d}, za.d[w8, 3, vgx4]"
        BENCH tp_mova_in4, "mova za.d[w8, 0, vgx4], {z0.d-z3.d} %% mova za.d[w8, 1, vgx4], {z0.d-z3.d} %% mova za.d[w8, 2, vgx4], {z0.d-z3.d} %% mova za.d[w8, 3, vgx4], {z0.d-z3.d}"
// round trip: multiply-add into ZA, read it back, use it as a factor
        BENCH lat_za_roundtrip, "fmla za.d[w8, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% mova {z0.d-z3.d}, za.d[w8, 0, vgx4]"
// --- the outer product (the real matrix instruction): 8x8 = 64 multiply-adds
        BENCH lat_fmopa, "fmopa za0.d, p0/m, p0/m, z1.d, z2.d"
        BENCH tp_fmopa, "fmopa za0.d, p0/m, p0/m, z1.d, z2.d %% fmopa za1.d, p0/m, p0/m, z1.d, z2.d %% fmopa za2.d, p0/m, p0/m, z1.d, z2.d %% fmopa za3.d, p0/m, p0/m, z1.d, z2.d %% fmopa za4.d, p0/m, p0/m, z1.d, z2.d %% fmopa za5.d, p0/m, p0/m, z1.d, z2.d %% fmopa za6.d, p0/m, p0/m, z1.d, z2.d %% fmopa za7.d, p0/m, p0/m, z1.d, z2.d"
// --- entering and leaving streaming mode (with ZA)
        BENCH smstop_smstart, "smstop %% smstart"

// --- one Mandelbrot iteration done in ZA, as a throughput test. Lanes in
// groups of 2 vectors (16 doubles). Per group: u = -x, y, w = 2y in Z
// registers; slots A (y'), B (-x'), C (2y') in ZA. Constants shared.
// z24-z25 = y0, z26-z27 = x0, z28-z29 = 0.
.macro ITER2 u0,u1,y0r,y1r,w0,w1,wa,A,wb,B,wc,C
        mova za.d[\wa, \A, vgx2], {z24.d-z25.d}
        fmls za.d[\wa, \A, vgx2], {\u0\().d-\u1\().d}, {\w0\().d-\w1\().d}
        mova za.d[\wb, \B, vgx2], {z28.d-z29.d}
        fmla za.d[\wb, \B, vgx2], {\y0r\().d-\y1r\().d}, {\y0r\().d-\y1r\().d}
        fmls za.d[\wb, \B, vgx2], {\u0\().d-\u1\().d}, {\u0\().d-\u1\().d}
        fsub za.d[\wb, \B, vgx2], {z26.d-z27.d}
        mova {\y0r\().d-\y1r\().d}, za.d[\wa, \A, vgx2]
        mova {\u0\().d-\u1\().d}, za.d[\wb, \B, vgx2]
        mova za.d[\wc, \C, vgx2], {\y0r\().d-\y1r\().d}
        fadd za.d[\wc, \C, vgx2], {\y0r\().d-\y1r\().d}
        mova {\w0\().d-\w1\().d}, za.d[\wc, \C, vgx2]
.endm
.macro BODY_g1
        ITER2 z0,z1,z2,z3,z4,z5,w8,0,w8,1,w8,2
.endm
        BENCH it_g1, "BODY_g1"
.macro BODY_g2
        ITER2 z0,z1,z2,z3,z4,z5,w8,0,w8,1,w8,2
        ITER2 z6,z7,z8,z9,z10,z11,w8,3,w8,4,w8,5
.endm
        BENCH it_g2, "BODY_g2"
.macro BODY_g3
        ITER2 z0,z1,z2,z3,z4,z5,w8,0,w8,1,w8,2
        ITER2 z6,z7,z8,z9,z10,z11,w8,3,w8,4,w8,5
        ITER2 z12,z13,z14,z15,z16,z17,w8,6,w8,7,w9,0
.endm
        BENCH it_g3, "BODY_g3"
.macro BODY_g4
        ITER2 z0,z1,z2,z3,z4,z5,w8,0,w8,1,w8,2
        ITER2 z6,z7,z8,z9,z10,z11,w8,3,w8,4,w8,5
        ITER2 z12,z13,z14,z15,z16,z17,w8,6,w8,7,w9,0
        ITER2 z18,z19,z20,z21,z22,z23,w9,1,w9,2,w9,3
.endm
        BENCH it_g4, "BODY_g4"
// mova out 2 vectors, and single vector
        BENCH tp_mova_out2, "mova {z16.d-z17.d}, za.d[w8, 0, vgx2] %% mova {z18.d-z19.d}, za.d[w8, 1, vgx2] %% mova {z20.d-z21.d}, za.d[w8, 2, vgx2] %% mova {z22.d-z23.d}, za.d[w8, 3, vgx2]"
        BENCH tp_mova_out1, "mova z16.d, p0/m, za0h.d[w12, 0] %% mova z17.d, p0/m, za1h.d[w12, 0] %% mova z18.d, p0/m, za2h.d[w12, 0] %% mova z19.d, p0/m, za3h.d[w12, 0]"
// do multiply-adds and moves out of ZA overlap? (4 + 4 independent)
        BENCH mix_fmla_out, "fmla za.d[w8, 0, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% mova {z16.d-z17.d}, za.d[w9, 0, vgx2] %% fmla za.d[w8, 1, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% mova {z18.d-z19.d}, za.d[w9, 1, vgx2] %% fmla za.d[w8, 2, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% mova {z20.d-z21.d}, za.d[w9, 2, vgx2] %% fmla za.d[w8, 3, vgx2], {z0.d-z1.d}, {z4.d-z5.d} %% mova {z22.d-z23.d}, za.d[w9, 3, vgx2]"
        BENCH mix_in_out, "mova za.d[w8, 0, vgx2], {z0.d-z1.d} %% mova {z16.d-z17.d}, za.d[w9, 0, vgx2] %% mova za.d[w8, 1, vgx2], {z0.d-z1.d} %% mova {z18.d-z19.d}, za.d[w9, 1, vgx2] %% mova za.d[w8, 2, vgx2], {z0.d-z1.d} %% mova {z20.d-z21.d}, za.d[w9, 2, vgx2] %% mova za.d[w8, 3, vgx2], {z0.d-z1.d} %% mova {z22.d-z23.d}, za.d[w9, 3, vgx2]"
        BENCH tp_mova_in2, "mova za.d[w8, 0, vgx2], {z0.d-z1.d} %% mova za.d[w8, 1, vgx2], {z0.d-z1.d} %% mova za.d[w8, 2, vgx2], {z0.d-z1.d} %% mova za.d[w8, 3, vgx2], {z0.d-z1.d}"
        BENCH tp_fadd2, "fadd za.d[w8, 0, vgx2], {z0.d-z1.d} %% fadd za.d[w8, 1, vgx2], {z0.d-z1.d} %% fadd za.d[w8, 2, vgx2], {z0.d-z1.d} %% fadd za.d[w8, 3, vgx2], {z0.d-z1.d}"
        BENCH tp_zero, "zero {za0.d} %% zero {za1.d} %% zero {za2.d} %% zero {za3.d}"
// loads in streaming mode from the stack (stays in cache): 2 vectors into Z, one ZA row
        BENCH tp_ld1d2, "ld1d {z16.d-z17.d}, pn8/z, [sp] %% ld1d {z18.d-z19.d}, pn8/z, [sp] %% ld1d {z20.d-z21.d}, pn8/z, [sp] %% ld1d {z22.d-z23.d}, pn8/z, [sp]"
        BENCH tp_ldr_za, "ldr za[w12, 0], [sp] %% ldr za[w12, 1], [sp, #1, mul vl] %% ldr za[w12, 2], [sp, #2, mul vl] %% ldr za[w12, 3], [sp, #3, mul vl]"
// do loads overlap with moves out of ZA?
        BENCH mix_ld_out, "ld1d {z24.d-z25.d}, pn8/z, [sp] %% mova {z16.d-z17.d}, za.d[w9, 0, vgx2] %% ld1d {z26.d-z27.d}, pn8/z, [sp] %% mova {z18.d-z19.d}, za.d[w9, 1, vgx2] %% ld1d {z28.d-z29.d}, pn8/z, [sp] %% mova {z20.d-z21.d}, za.d[w9, 2, vgx2] %% ld1d {z30.d-z31.d}, pn8/z, [sp] %% mova {z22.d-z23.d}, za.d[w9, 3, vgx2]"
        BENCH mix_ldr_out, "ldr za[w12, 0], [sp] %% mova {z16.d-z17.d}, za.d[w9, 0, vgx2] %% ldr za[w12, 1], [sp, #1, mul vl] %% mova {z18.d-z19.d}, za.d[w9, 1, vgx2] %% ldr za[w12, 2], [sp, #2, mul vl] %% mova {z20.d-z21.d}, za.d[w9, 2, vgx2] %% ldr za[w12, 3], [sp, #3, mul vl] %% mova {z22.d-z23.d}, za.d[w9, 3, vgx2]"
        BENCH tp_ld1d4, "ld1d {z16.d-z19.d}, pn8/z, [sp] %% ld1d {z20.d-z23.d}, pn8/z, [sp] %% ld1d {z24.d-z27.d}, pn8/z, [sp] %% ld1d {z28.d-z31.d}, pn8/z, [sp]"
        BENCH tp_ld1d1, "ld1d {z16.d}, p0/z, [sp] %% ld1d {z17.d}, p0/z, [sp, #1, mul vl] %% ld1d {z18.d}, p0/z, [sp, #2, mul vl] %% ld1d {z19.d}, p0/z, [sp, #3, mul vl]"
#include "sme_speed_gen.inc"
#include "sme_speed_gen2.inc"
#include "sme_speed_gen3.inc"
// the end-of-block test: compares into predicates, predicate logic, max
        BENCH lat_cmp_and, "fcmle p1.d, p0/z, z16.d, z2.d %% and p3.b, p0/z, p3.b, p1.b"
        BENCH tp_fcmle, "fcmle p1.d, p0/z, z16.d, z2.d %% fcmle p2.d, p0/z, z17.d, z2.d %% fcmle p4.d, p0/z, z18.d, z2.d %% fcmle p5.d, p0/z, z19.d, z2.d"
        BENCH lat_pand, "and p3.b, p0/z, p3.b, p1.b"
        BENCH lat_fmax, "fmax z16.d, p0/m, z16.d, z2.d"
        BENCH tp_fmax, "fmax z16.d, p0/m, z16.d, z2.d %% fmax z17.d, p0/m, z17.d, z2.d %% fmax z18.d, p0/m, z18.d, z2.d %% fmax z19.d, p0/m, z19.d, z2.d %% fmax z20.d, p0/m, z20.d, z2.d %% fmax z21.d, p0/m, z21.d, z2.d %% fmax z22.d, p0/m, z22.d, z2.d %% fmax z23.d, p0/m, z23.d, z2.d"
        BENCH lat_flags, "fcmle p1.d, p0/z, z16.d, z2.d %% nots p1.b, p0/z, p1.b %% b.ne 2f %% 2:"
        BENCH lat_st_ld, "st1d {z16.d-z19.d}, pn8, [sp] %% ld1d {z16.d-z19.d}, pn8/z, [sp]"
        BENCH lat_movaout_cmp, "fmla za.d[w8, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d} %% mova {z16.d-z19.d}, za.d[w8, 0, vgx4] %% fcmle p1.d, p0/z, z16.d, z2.d %% nots p1.b, p0/z, p1.b %% b.ne 2f %% 2:"
