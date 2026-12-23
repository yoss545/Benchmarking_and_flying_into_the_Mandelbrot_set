// mandel_block_v8.S - step 8: the bare blocks of src/compute_v8_block.c
// in hand-written ARM64 assembler (NEON, double). Preprocessed by cpp;
// build with -DVECS=n (2..7 vectors of 2 pixels each).
//
//   int v8_bare_asm(Lanes *s, int k, int maxblocks)
//       x0 = s, w1 = k, w2 = maxblocks
//       Up to maxblocks blocks of k bare iterations, as long as every lane
//       passes the escape test at the end of each block. Returns the
//       number of blocks that passed; s->x, s->y then hold z after them
//       (the start of the failed block, if one failed).
//
// Lanes (see the C file): double x[L], y[L], cx[L], cy[L], zx[L], zy[L];
// int64 n[L]; with L = 2 * VECS lanes.
//
// The arithmetic is the same as in the C version and the baseline (same
// fused operations), so the results are bit-identical.
//
// What differs from the compiler: NEON multiply-adds overwrite their
// addend, so y' = cy + x*2y has to start from a copy of cy. The compiler
// keeps cy in a register and copies it with a move in every iteration;
// on the M4 a vector move takes one of the four floating-point pipes.
// Here cy is loaded from memory instead (a load unit), so the pipes only
// see the 5 instructions the calculation needs:
//
//   fmul  t  = y*y
//   fmls  t  = t - x*x        (= -(x*x - y*y), fused like the baseline)
//   ldr   y  = cy             (load unit)
//   fmla  y  = y + x*2y       (= 2x*y + cy, fused like the baseline)
//   fsub  x  = cx - t         (= x*x - y*y + cx)
//   fadd  2y = y + y          (exact; not on the critical path)

#ifndef VECS
#define VECS 6
#endif
#define L      (2 * VECS)
#define OFF_X  0
#define OFF_Y  (8 * L)
#define OFF_CX (16 * L)
#define OFF_CY (24 * L)

// registers of vector j: x = v(j), y = v(7+j), 2y = v(14+j), cx = v(21+j)
// v28, v29: temporaries; v30: test result; v31: bailout 65536.0

        .macro  LOADV j, x, y, y2, cx, t
        ldr     q\x, [x0, #(OFF_X + 16 * \j)]
        ldr     q\y, [x0, #(OFF_Y + 16 * \j)]
        ldr     q\cx, [x0, #(OFF_CX + 16 * \j)]
        fadd    v\y2\().2d, v\y\().2d, v\y\().2d    // 2y (exact)
        .endm

        .macro  STOREV j, x, y, y2, cx, t
        str     q\x, [x0, #(OFF_X + 16 * \j)]
        str     q\y, [x0, #(OFF_Y + 16 * \j)]
        .endm

        .macro  STEP j, x, y, y2, cx, t
        fmul    v\t\().2d, v\y\().2d, v\y\().2d     // t  = y*y
        fmls    v\t\().2d, v\x\().2d, v\x\().2d     // t  = y*y - x*x
        ldr     q\y, [x0, #(OFF_CY + 16 * \j)]      // y  = cy
        fmla    v\y\().2d, v\x\().2d, v\y2\().2d    // y  = cy + x*2y
        fsub    v\x\().2d, v\cx\().2d, v\t\().2d    // x  = cx - t
        fadd    v\y2\().2d, v\y\().2d, v\y\().2d    // 2y = y + y
        .endm

        // r2 = y*y + x*x (fused like the baseline); ok &= (r2 <= 65536),
        // which is false for NaN too
        .macro  TESTV j, x, y, y2, cx, t
        fmul    v\t\().2d, v\y\().2d, v\y\().2d
        fmla    v\t\().2d, v\x\().2d, v\x\().2d
        fcmge   v\t\().2d, v31.2d, v\t\().2d
        and     v30.16b, v30.16b, v\t\().16b
        .endm

        // the same step split into its stages, for STAGED: each stage is
        // done for all vectors before the next one (needs VECS <= 6)
        .macro  S1 j, x, y, y2, cx, t
        fmul    v\t\().2d, v\y\().2d, v\y\().2d
        .endm
        .macro  S2 j, x, y, y2, cx, t
        fmls    v\t\().2d, v\x\().2d, v\x\().2d
        .endm
        .macro  S3 j, x, y, y2, cx, t
        ldr     q\y, [x0, #(OFF_CY + 16 * \j)]
        fmla    v\y\().2d, v\x\().2d, v\y2\().2d
        .endm
        .macro  S4 j, x, y, y2, cx, t
        fsub    v\x\().2d, v\cx\().2d, v\t\().2d
        .endm
        .macro  S5 j, x, y, y2, cx, t
        fadd    v\y2\().2d, v\y\().2d, v\y\().2d
        .endm

// FOR_V(M): M for every vector j < VECS (j, x, y, 2y, cx, temporary)
#ifdef STAGED
#if VECS > 6
#error "STAGED needs VECS <= 6"
#endif
#define V0(M) M 0, 0,  7, 14, 21, 28
#define V1(M) M 1, 1,  8, 15, 22, 29
#define V2(M) M 2, 2,  9, 16, 23, 27
#define V3(M) M 3, 3, 10, 17, 24, 20
#define V4(M) M 4, 4, 11, 18, 25, 13
#define V5(M) M 5, 5, 12, 19, 26, 6
#else
#define V0(M) M 0, 0,  7, 14, 21, 28
#define V1(M) M 1, 1,  8, 15, 22, 29
#define V2(M) M 2, 2,  9, 16, 23, 28
#define V3(M) M 3, 3, 10, 17, 24, 29
#define V4(M) M 4, 4, 11, 18, 25, 28
#define V5(M) M 5, 5, 12, 19, 26, 29
#define V6(M) M 6, 6, 13, 20, 27, 28
#endif
#if VECS == 2
#define FOR_V(M) V0(M) %% V1(M)
#elif VECS == 3
#define FOR_V(M) V0(M) %% V1(M) %% V2(M)
#elif VECS == 4
#define FOR_V(M) V0(M) %% V1(M) %% V2(M) %% V3(M)
#elif VECS == 5
#define FOR_V(M) V0(M) %% V1(M) %% V2(M) %% V3(M) %% V4(M)
#elif VECS == 6
#define FOR_V(M) V0(M) %% V1(M) %% V2(M) %% V3(M) %% V4(M) %% V5(M)
#elif VECS == 7
#define FOR_V(M) V0(M) %% V1(M) %% V2(M) %% V3(M) %% V4(M) %% V5(M) %% V6(M)
#else
#error "VECS must be 2..7"
#endif

        .text
        .globl  _v8_bare_asm
        .p2align 4
_v8_bare_asm:
        stp     d8, d9, [sp, #-64]!             // d8..d15 are callee-saved
        stp     d10, d11, [sp, #16]
        stp     d12, d13, [sp, #32]
        stp     d14, d15, [sp, #48]
        mov     w4, #0                          // blocks that passed
        cbz     w2, 2f
        FOR_V(LOADV)
        mov     x3, #0x40f0000000000000         // 65536.0
        dup     v31.2d, x3
        .p2align 4
3:      FOR_V(STOREV)                           // z at the start of the block
        mov     w5, w1
#ifdef STAGED
1:      FOR_V(S1) %% FOR_V(S2) %% FOR_V(S3) %% FOR_V(S4) %% FOR_V(S5)
#else
1:      FOR_V(STEP)                             // k iterations, no tests
#endif
        subs    w5, w5, #1
        b.ne    1b
        movi    v30.2d, #0xffffffffffffffff     // ok = all lanes
        FOR_V(TESTV)
        uminv   s30, v30.4s                     // 0 if any lane failed
        fmov    w6, s30
        cbz     w6, 2f                          // failed: s->x, s->y = start
        add     w4, w4, #1
        cmp     w4, w2
        b.lo    3b
        FOR_V(STOREV)                           // all blocks passed
2:      mov     w0, w4
        ldp     d14, d15, [sp, #48]
        ldp     d12, d13, [sp, #32]
        ldp     d10, d11, [sp, #16]
        ldp     d8, d9, [sp], #64
        ret
