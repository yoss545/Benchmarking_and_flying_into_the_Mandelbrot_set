// latency.S - step 7 side test: latency of single instructions.
// Each function runs x0 iterations of a loop with 8 dependent copies of
// one instruction (each needs the result of the previous one), so the
// time per instruction is its latency. The integer add (1 cycle) gives
// the clock.  uint64 lat_<name>(uint64 iterations)
// ("%%" separates instructions on one line; ";" starts a comment on macOS)
        .text
.macro LAT name, insn
        .globl  _lat_\name
        .p2align 4
_lat_\name:
        fmov    d0, #1.0
        fmov    d1, #1.0
        fmov    d2, #0.5
        mov     x1, #1
1:
        .rept 8
        \insn
        .endr
        subs    x0, x0, #1
        b.ne    1b
        fmov    x0, d0
        add     x0, x0, x1
        ret
.endm
        LAT add,    "add x1, x1, x1"
        LAT fadd,   "fadd d0, d0, d2"
        LAT fmul,   "fmul d0, d0, d1"
        LAT fmadd,  "fmadd d0, d0, d1, d2"
        LAT fnmsub, "fnmsub d0, d0, d1, d2"
        LAT fmov,   "fmov d0, d0"
        LAT fmovpair, "fmov d3, d0 %% fmov d0, d3"
        // chains through the addend (the last operand) instead of a factor
        LAT fmadd_addend,  "fmadd d0, d1, d2, d0"
        LAT fnmsub_addend, "fnmsub d0, d1, d2, d0"
        // the dependency chain of two iterations of the compiler's loop:
        // 2x (fadd) -> y' (fmadd) -> y'*y' (fmul) -> x*x - yy (fnmsub, via
        // the addend) -> + x0 (fadd); 5 instructions, run 8 times
        LAT chain_c,  "fadd d0, d0, d0 %% fmadd d0, d0, d1, d2 %% fmul d0, d0, d0 %% fnmsub d0, d1, d1, d0 %% fadd d0, d0, d2"
        // the same for v2: y' (fmadd) -> fmul -> fnmsub -> fadd
        LAT chain_v2, "fmadd d0, d0, d1, d2 %% fmul d0, d0, d0 %% fnmsub d0, d1, d1, d0 %% fadd d0, d0, d2"
