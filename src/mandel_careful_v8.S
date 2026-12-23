// mandel_careful_v8.S - step 8, side variant: the careful block of
// src/compute_v8_block.c, which is step 3's NEON loop (v3_neon8: 4
// vectors = 8 pixels, escape test and counting in every iteration), in
// hand-written ARM64 assembler. Used without the bare blocks (-DNOBARE)
// it shows what hand-tuning alone brings, without the new method.
//
//   void v8_careful_asm(Lanes *s, int k, int64 maxiter)
//        x0 = s, w1 = k, x2 = maxiter; k iterations of all 8 lanes
//
// Same results as the C loop and the baseline (same fused operations).
// Differences from what the compiler makes of the C loop:
//  - everything stays in registers (the compiler reloads the maxiter
//    vector from the stack in every iteration: it runs out of registers);
//    cx and cy are loaded from memory instead, which uses the load units
//  - 2y is carried (exact), so y' = cy + x*2y: the doubling is no longer
//    on the critical path (the same rearrangement as step 7's v7_asm3)
//
// per lane pair and iteration (12 floating-point/vector instructions):
//   yy  = y*y            r2  = yy + x*x       act = r2 <= 65536
//   act &= n < maxiter   t   = yy - x*x       y   = cy + x*2y
//   x   = cx - t         2y  = y + y          zx  = act ? x : zx
//   zy  = act ? y : zy   n  -= act (act is -1 where true)

#define L      8
#define OFF_X  0
#define OFF_Y  (8 * L)
#define OFF_CX (16 * L)
#define OFF_CY (24 * L)
#define OFF_ZX (32 * L)
#define OFF_ZY (40 * L)
#define OFF_N  (48 * L)

// vector j: x = v(j), y = v(4+j), 2y = v(8+j), zx = v(12+j), zy = v(16+j),
// n = v(20+j); v24 = 65536.0, v25 = maxiter; v26..v30 temporaries
        .macro  LOADC j, x, y, y2, zx, zy, n
        ldr     q\x, [x0, #(OFF_X + 16 * \j)]
        ldr     q\y, [x0, #(OFF_Y + 16 * \j)]
        mov     v\zx\().16b, v\x\().16b             // z kept while counting
        mov     v\zy\().16b, v\y\().16b
        ldr     q\n, [x0, #(OFF_N + 16 * \j)]
        fadd    v\y2\().2d, v\y\().2d, v\y\().2d    // 2y (exact)
        .endm

        .macro  STEPC j, x, y, y2, zx, zy, n
        fmul    v26.2d, v\y\().2d, v\y\().2d        // yy  = y*y
        mov     v27.16b, v26.16b                    // (a move costs nothing)
        fmla    v27.2d, v\x\().2d, v\x\().2d        // r2  = yy + x*x
        fcmge   v28.2d, v24.2d, v27.2d              // act = r2 <= 65536
        cmgt    v29.2d, v25.2d, v\n\().2d           //       n < maxiter
        and     v28.16b, v28.16b, v29.16b
        fmls    v26.2d, v\x\().2d, v\x\().2d        // t   = yy - x*x
        ldr     q\y, [x0, #(OFF_CY + 16 * \j)]      // y   = cy
        fmla    v\y\().2d, v\x\().2d, v\y2\().2d    // y   = cy + x*2y
        ldr     q30, [x0, #(OFF_CX + 16 * \j)]
        fsub    v\x\().2d, v30.2d, v26.2d           // x   = cx - t
        fadd    v\y2\().2d, v\y\().2d, v\y\().2d    // 2y  = y + y
        bit     v\zx\().16b, v\x\().16b, v28.16b    // zx  = act ? x : zx
        bit     v\zy\().16b, v\y\().16b, v28.16b    // zy  = act ? y : zy
        sub     v\n\().2d, v\n\().2d, v28.2d        // n  += 1 where act
        .endm

        .macro  STOREC j, x, y, y2, zx, zy, n
        str     q\x, [x0, #(OFF_X + 16 * \j)]
        str     q\y, [x0, #(OFF_Y + 16 * \j)]
        str     q\zx, [x0, #(OFF_ZX + 16 * \j)]
        str     q\zy, [x0, #(OFF_ZY + 16 * \j)]
        str     q\n, [x0, #(OFF_N + 16 * \j)]
        .endm

#define FOR_V(M) M 0, 0, 4, 8, 12, 16, 20 %% M 1, 1, 5, 9, 13, 17, 21 %% \
                 M 2, 2, 6, 10, 14, 18, 22 %% M 3, 3, 7, 11, 15, 19, 23

        .text
        .globl  _v8_careful_asm
        .p2align 4
_v8_careful_asm:
        stp     d8, d9, [sp, #-64]!             // d8..d15 are callee-saved
        stp     d10, d11, [sp, #16]
        stp     d12, d13, [sp, #32]
        stp     d14, d15, [sp, #48]
        FOR_V(LOADC)
        mov     x3, #0x40f0000000000000         // 65536.0
        dup     v24.2d, x3
        dup     v25.2d, x2                      // maxiter
        cbz     w1, 2f
        .p2align 4
1:      FOR_V(STEPC)
        subs    w1, w1, #1
        b.ne    1b
2:      FOR_V(STOREC)
        ldp     d14, d15, [sp, #48]
        ldp     d12, d13, [sp, #32]
        ldp     d10, d11, [sp, #16]
        ldp     d8, d9, [sp], #64
        ret
