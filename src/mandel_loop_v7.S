// mandel_loop_v7.S - step 7: the iteration loop of the baseline in ARM64
// assembler. Everything else (pixel loop, colouring) stays in C
// (compute_v7_asm.c).
//
//   int mandel_iter_v1(double x0, double y0, int maxiter, double xy[2]);
//   int mandel_iter_v2(double x0, double y0, int maxiter, double xy[2]);
//
// Returns n, the number of iterations, and stores the final x, y in xy[]
// for the smooth colouring. Arguments (AAPCS64): d0 = x0, d1 = y0,
// w0 = maxiter, x1 = xy. Only scratch registers are used (d2-d7, d16-d31,
// w2-w3, x3), so nothing has to be saved.
//
// Both versions compute exactly what the C baseline computes, with the
// same fused multiply-adds that clang uses (clang fuses by default):
//   yy = y*y                    (rounded)
//   r2 = x*x + yy               (fused)       escape test r2 > 256^2
//   xt = (x*x - yy) + x0        (fused, then rounded add)
//   y  = (2x)*y + y0            (fused)
// so the pictures are bit-identical to v0_naive.

        .text

// ---------------------------------------------------------------------
// v1: straightforward translation of the C loop, in the order of the
// source: test, then the two updates.
// ---------------------------------------------------------------------
        .globl  _mandel_iter_v1
        .p2align 4
_mandel_iter_v1:
        movi    d2, #0                  // x = 0
        movi    d3, #0                  // y = 0
        mov     w2, #0                  // n = 0
        mov     x3, #0x40f0000000000000 // 65536.0 = 256^2
        fmov    d16, x3                 // bailout
1:                                      // while (
        fmul    d4, d3, d3              //   yy = y*y
        fmadd   d5, d2, d2, d4          //   r2 = x*x + yy
        fcmp    d5, d16                 //   r2 <= bailout
        b.hi    2f                      //   (greater or NaN: leave)
        cmp     w2, w0                  //   && n < maxiter
        b.ge    2f                      // ) {
        fnmsub  d6, d2, d2, d4          //   t  = x*x - yy
        fadd    d6, d6, d0              //   xt = t + x0
        fadd    d7, d2, d2              //   2x
        fmadd   d3, d7, d3, d1          //   y  = 2x*y + y0
        fmov    d2, d6                  //   x  = xt
        add     w2, w2, #1              //   n++
        b       1b                      // }
2:      stp     d2, d3, [x1]            // xy[0] = x, xy[1] = y
        mov     w0, w2                  // return n
        ret

// ---------------------------------------------------------------------
// v1b (side test): v1 without the fmov. 2x is computed before x is
// overwritten, so xt can go straight into x's register.
// ---------------------------------------------------------------------
        .globl  _mandel_iter_v1b
        .p2align 4
_mandel_iter_v1b:
        movi    d2, #0
        movi    d3, #0
        mov     w2, #0
        mov     x3, #0x40f0000000000000
        fmov    d16, x3
1:
        fmul    d4, d3, d3              // yy = y*y
        fmadd   d5, d2, d2, d4          // r2 = x*x + yy
        fcmp    d5, d16
        b.hi    2f
        cmp     w2, w0
        b.ge    2f
        fnmsub  d6, d2, d2, d4          // t  = x*x - yy
        fadd    d7, d2, d2              // 2x
        fadd    d2, d6, d0              // x  = t + x0
        fmadd   d3, d7, d3, d1          // y  = 2x*y + y0
        add     w2, w2, #1
        b       1b
2:      stp     d2, d3, [x1]
        mov     w0, w2
        ret

// ---------------------------------------------------------------------
// v2: hand-tuned. The loop is limited by its dependency chain, not by
// the number of instructions. In the compiler's loop (and in v1) the
// chain through two iterations is
//     x -> 2x (fadd) -> y' (fmadd) -> y'*y' (fmul) -> x'' (fnmsub, fadd)
// v2 removes the fadd for 2x from the chain: it carries X2 = 2x and
// Y2 = 2y along, computed from the doubled inputs. Multiplying by 2 is
// exact in binary floating point, so every doubled value is exactly
// twice the normal one (no overflow is possible below the bailout; only
// subnormal intermediates could break this, which these views never reach):
//     2yy  = y * Y2                    = 2 * round(y*y)
//     2t   = X2*x - 2yy  (fused)       = 2 * round(x*x - yy)
//     X2'  = 2t + 2x0                  = 2 * round(t + x0)  = 2 * x'
//     y'   = X2*y + y0   (fused)       = round(2x*y + y0)   (as before)
//     Y2'  = X2*Y2 + 2y0 (fused)       = 2 * y'
// Chain through two iterations: x/X2 -> y' (fmadd) -> yy' (fmul) ->
// x'' (fnmsub, fadd): one fadd less. The extra work (fmul, fnmsub, fadd,
// fmadd) runs in parallel on the other floating-point pipes.
// The counter counts down, so one compare-and-branch tests it.
// ---------------------------------------------------------------------
        .globl  _mandel_iter_v2
        .p2align 4
_mandel_iter_v2:
        movi    d2, #0                  // x  = 0
        movi    d3, #0                  // y  = 0
        movi    d4, #0                  // X2 = 2x = 0
        movi    d5, #0                  // Y2 = 2y = 0
        fadd    d6, d0, d0              // 2x0
        fadd    d7, d1, d1              // 2y0
        mov     x3, #0x40f0000000000000
        fmov    d16, x3                 // bailout 65536.0
        cmp     w0, #0
        csel    w0, w0, wzr, gt         // maxiter < 0 behaves like 0
        mov     w2, w0                  // left = maxiter - n
1:
        fmul    d17, d3, d3             // yy  = y*y
        fmul    d18, d3, d5             // 2yy = y*Y2          (parallel)
        fmadd   d19, d2, d2, d17        // r2  = x*x + yy
        fcmp    d19, d16
        b.hi    2f                      // escaped
        cbz     w2, 2f                  // n == maxiter
        fnmsub  d20, d2, d2, d17        // t   = x*x - yy
        fnmsub  d21, d4, d2, d18        // 2t  = X2*x - 2yy    (parallel)
        fmadd   d5, d4, d5, d7          // Y2' = X2*Y2 + 2y0   (parallel)
        fmadd   d3, d4, d3, d1          // y'  = X2*y + y0
        fadd    d2, d20, d0             // x'  = t + x0
        fadd    d4, d21, d6             // X2' = 2t + 2x0      (parallel)
        sub     w2, w2, #1              // n++ (counted down)
        b       1b
2:      stp     d2, d3, [x1]            // xy[0] = x, xy[1] = y
        sub     w0, w0, w2              // return n = maxiter - left
        ret

// ---------------------------------------------------------------------
// v3: hand-tuned, simpler. Instead of carrying 2x, carry Y2 = 2y and
// compute y' = x * Y2 + y0. The exact product x*(2y) equals (2x)*y, and
// fmadd rounds only once, so y' is bit-identical. The doubling now sits
// on the y side (Y2' = y' + y'), where the chain has slack, and x feeds
// the fmadd for y' directly. Same 6 floating-point instructions per
// iteration as the compiler's loop.
//   chain over two iterations: x -> y' (fmadd) -> yy' (fmul) ->
//   x'' (fnmsub, fadd); the fadd for Y2' runs beside the fmul.
// ---------------------------------------------------------------------
        .globl  _mandel_iter_v3
        .p2align 4
_mandel_iter_v3:
        movi    d2, #0                  // x  = 0
        movi    d3, #0                  // y  = 0
        movi    d5, #0                  // Y2 = 2y = 0
        mov     x3, #0x40f0000000000000
        fmov    d16, x3                 // bailout 65536.0
        cmp     w0, #0
        csel    w0, w0, wzr, gt         // maxiter < 0 behaves like 0
        mov     w2, w0                  // left = maxiter - n
1:
        fmul    d17, d3, d3             // yy  = y*y
        fmadd   d19, d2, d2, d17        // r2  = x*x + yy
        fcmp    d19, d16
        b.hi    2f                      // escaped
        cbz     w2, 2f                  // n == maxiter
        fnmsub  d20, d2, d2, d17        // t   = x*x - yy
        fmadd   d3, d2, d5, d1          // y'  = x*Y2 + y0  (= 2x*y + y0)
        fadd    d2, d20, d0             // x'  = t + x0
        fadd    d5, d3, d3              // Y2' = 2y'
        sub     w2, w2, #1              // n++ (counted down)
        b       1b
2:      stp     d2, d3, [x1]            // xy[0] = x, xy[1] = y
        sub     w0, w0, w2              // return n = maxiter - left
        ret

// ---------------------------------------------------------------------
// v4: v3 with the loop rotated: the update comes first and the escape
// test of the new z at the bottom, both conditions folded into one
// branch with ccmp. 10 instructions and one branch per iteration.
// ---------------------------------------------------------------------
        .globl  _mandel_iter_v4
        .p2align 4
_mandel_iter_v4:
        movi    d2, #0                  // x  = 0
        movi    d3, #0                  // y  = 0
        movi    d5, #0                  // Y2 = 2y = 0
        movi    d17, #0                 // yy = y*y = 0
        mov     x3, #0x40f0000000000000
        fmov    d16, x3                 // bailout 65536.0
        cmp     w0, #0
        csel    w0, w0, wzr, gt         // maxiter < 0 behaves like 0
        mov     w2, w0                  // left = maxiter - n
        cbz     w2, 2f                  // maxiter == 0: no iteration
1:                                      // z = 0 passes the escape test
        fnmsub  d20, d2, d2, d17        // t   = x*x - yy
        fmadd   d3, d2, d5, d1          // y'  = x*Y2 + y0
        fadd    d2, d20, d0             // x'  = t + x0
        fadd    d5, d3, d3              // Y2' = 2y'
        sub     w2, w2, #1              // n++ (counted down)
        fmul    d17, d3, d3             // yy' = y'*y'
        fmadd   d19, d2, d2, d17        // r2' = x'*x' + yy'
        fcmp    d19, d16                // r2' <= bailout ?
        ccmp    w2, #0, #4, ls          //   then compare left with 0, else Z=1
        b.ne    1b                      // continue if r2' <= bailout && left != 0
2:      stp     d2, d3, [x1]
        sub     w0, w0, w2
        ret
