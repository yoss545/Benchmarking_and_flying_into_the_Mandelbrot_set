.macro BODY_it_load3_g4
        mova {z20.d-z21.d}, za.d[w8, 1, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 2, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #0, mul vl]
        mova za.d[w8, 0, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 0, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z0.d-z1.d}, {z0.d-z1.d}
        fmls za.d[w8, 1, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 1, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 4, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 5, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 3, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 3, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 4, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 4, vgx2], {z2.d-z3.d}, {z2.d-z3.d}
        fmls za.d[w8, 4, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 4, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 7, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 0, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #8, mul vl]
        mova za.d[w8, 6, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 6, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 7, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 7, vgx2], {z4.d-z5.d}, {z4.d-z5.d}
        fmls za.d[w8, 7, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 7, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 2, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 3, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 1, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 1, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 2, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 2, vgx2], {z6.d-z7.d}, {z6.d-z7.d}
        fmls za.d[w9, 2, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 2, vgx2], {z24.d-z25.d}
        mova {z0.d-z1.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z0.d-z1.d}
        fadd za.d[w8, 2, vgx2], {z0.d-z1.d}
        mova {z2.d-z3.d}, za.d[w8, 3, vgx2]
        mova za.d[w8, 5, vgx2], {z2.d-z3.d}
        fadd za.d[w8, 5, vgx2], {z2.d-z3.d}
        mova {z4.d-z5.d}, za.d[w8, 6, vgx2]
        mova za.d[w9, 0, vgx2], {z4.d-z5.d}
        fadd za.d[w9, 0, vgx2], {z4.d-z5.d}
        mova {z6.d-z7.d}, za.d[w9, 1, vgx2]
        mova za.d[w9, 3, vgx2], {z6.d-z7.d}
        fadd za.d[w9, 3, vgx2], {z6.d-z7.d}
.endm
        BENCH it_load3_g4, "BODY_it_load3_g4"
.macro BODY_it_load3_g6
        mova {z20.d-z21.d}, za.d[w8, 1, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 2, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #0, mul vl]
        mova za.d[w8, 0, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 0, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z0.d-z1.d}, {z0.d-z1.d}
        fmls za.d[w8, 1, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 1, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 4, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 5, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 3, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 3, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 4, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 4, vgx2], {z2.d-z3.d}, {z2.d-z3.d}
        fmls za.d[w8, 4, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 4, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 7, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 0, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #8, mul vl]
        mova za.d[w8, 6, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 6, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 7, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 7, vgx2], {z4.d-z5.d}, {z4.d-z5.d}
        fmls za.d[w8, 7, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 7, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 2, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 3, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 1, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 1, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 2, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 2, vgx2], {z6.d-z7.d}, {z6.d-z7.d}
        fmls za.d[w9, 2, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 2, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 5, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 6, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #16, mul vl]
        mova za.d[w9, 4, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 4, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 5, vgx2], {z8.d-z9.d}, {z8.d-z9.d}
        fmls za.d[w9, 5, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 5, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 0, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 1, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w9, 7, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 7, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z10.d-z11.d}, {z10.d-z11.d}
        fmls za.d[w10, 0, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 0, vgx2], {z24.d-z25.d}
        mova {z0.d-z1.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z0.d-z1.d}
        fadd za.d[w8, 2, vgx2], {z0.d-z1.d}
        mova {z2.d-z3.d}, za.d[w8, 3, vgx2]
        mova za.d[w8, 5, vgx2], {z2.d-z3.d}
        fadd za.d[w8, 5, vgx2], {z2.d-z3.d}
        mova {z4.d-z5.d}, za.d[w8, 6, vgx2]
        mova za.d[w9, 0, vgx2], {z4.d-z5.d}
        fadd za.d[w9, 0, vgx2], {z4.d-z5.d}
        mova {z6.d-z7.d}, za.d[w9, 1, vgx2]
        mova za.d[w9, 3, vgx2], {z6.d-z7.d}
        fadd za.d[w9, 3, vgx2], {z6.d-z7.d}
        mova {z8.d-z9.d}, za.d[w9, 4, vgx2]
        mova za.d[w9, 6, vgx2], {z8.d-z9.d}
        fadd za.d[w9, 6, vgx2], {z8.d-z9.d}
        mova {z10.d-z11.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z10.d-z11.d}
        fadd za.d[w10, 1, vgx2], {z10.d-z11.d}
.endm
        BENCH it_load3_g6, "BODY_it_load3_g6"
.macro BODY_it_load3_g7
        mova {z20.d-z21.d}, za.d[w8, 1, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 2, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #0, mul vl]
        mova za.d[w8, 0, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 0, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z0.d-z1.d}, {z0.d-z1.d}
        fmls za.d[w8, 1, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 1, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 4, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 5, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 3, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 3, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 4, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 4, vgx2], {z2.d-z3.d}, {z2.d-z3.d}
        fmls za.d[w8, 4, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 4, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 7, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 0, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #8, mul vl]
        mova za.d[w8, 6, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 6, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 7, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 7, vgx2], {z4.d-z5.d}, {z4.d-z5.d}
        fmls za.d[w8, 7, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 7, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 2, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 3, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 1, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 1, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 2, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 2, vgx2], {z6.d-z7.d}, {z6.d-z7.d}
        fmls za.d[w9, 2, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 2, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 5, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 6, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #16, mul vl]
        mova za.d[w9, 4, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 4, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 5, vgx2], {z8.d-z9.d}, {z8.d-z9.d}
        fmls za.d[w9, 5, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 5, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 0, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 1, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w9, 7, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 7, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z10.d-z11.d}, {z10.d-z11.d}
        fmls za.d[w10, 0, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 0, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 3, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 4, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #24, mul vl]
        mova za.d[w10, 2, vgx2], {z26.d-z27.d}
        fmls za.d[w10, 2, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 3, vgx2], {z12.d-z13.d}, {z12.d-z13.d}
        fmls za.d[w10, 3, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 3, vgx2], {z24.d-z25.d}
        mova {z0.d-z1.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z0.d-z1.d}
        fadd za.d[w8, 2, vgx2], {z0.d-z1.d}
        mova {z2.d-z3.d}, za.d[w8, 3, vgx2]
        mova za.d[w8, 5, vgx2], {z2.d-z3.d}
        fadd za.d[w8, 5, vgx2], {z2.d-z3.d}
        mova {z4.d-z5.d}, za.d[w8, 6, vgx2]
        mova za.d[w9, 0, vgx2], {z4.d-z5.d}
        fadd za.d[w9, 0, vgx2], {z4.d-z5.d}
        mova {z6.d-z7.d}, za.d[w9, 1, vgx2]
        mova za.d[w9, 3, vgx2], {z6.d-z7.d}
        fadd za.d[w9, 3, vgx2], {z6.d-z7.d}
        mova {z8.d-z9.d}, za.d[w9, 4, vgx2]
        mova za.d[w9, 6, vgx2], {z8.d-z9.d}
        fadd za.d[w9, 6, vgx2], {z8.d-z9.d}
        mova {z10.d-z11.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z10.d-z11.d}
        fadd za.d[w10, 1, vgx2], {z10.d-z11.d}
        mova {z12.d-z13.d}, za.d[w10, 2, vgx2]
        mova za.d[w10, 4, vgx2], {z12.d-z13.d}
        fadd za.d[w10, 4, vgx2], {z12.d-z13.d}
.endm
        BENCH it_load3_g7, "BODY_it_load3_g7"
.macro BODY_it_load3_g8
        mova {z20.d-z21.d}, za.d[w8, 1, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 2, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #0, mul vl]
        mova za.d[w8, 0, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 0, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z0.d-z1.d}, {z0.d-z1.d}
        fmls za.d[w8, 1, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 1, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 4, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 5, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 3, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 3, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 4, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 4, vgx2], {z2.d-z3.d}, {z2.d-z3.d}
        fmls za.d[w8, 4, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 4, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 7, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 0, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #8, mul vl]
        mova za.d[w8, 6, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 6, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 7, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 7, vgx2], {z4.d-z5.d}, {z4.d-z5.d}
        fmls za.d[w8, 7, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 7, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 2, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 3, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 1, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 1, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 2, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 2, vgx2], {z6.d-z7.d}, {z6.d-z7.d}
        fmls za.d[w9, 2, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 2, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 5, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 6, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #16, mul vl]
        mova za.d[w9, 4, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 4, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 5, vgx2], {z8.d-z9.d}, {z8.d-z9.d}
        fmls za.d[w9, 5, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 5, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 0, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 1, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w9, 7, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 7, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z10.d-z11.d}, {z10.d-z11.d}
        fmls za.d[w10, 0, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 0, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 3, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 4, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #24, mul vl]
        mova za.d[w10, 2, vgx2], {z26.d-z27.d}
        fmls za.d[w10, 2, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 3, vgx2], {z12.d-z13.d}, {z12.d-z13.d}
        fmls za.d[w10, 3, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 3, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 6, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 7, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #28, mul vl]
        mova za.d[w10, 5, vgx2], {z26.d-z27.d}
        fmls za.d[w10, 5, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 6, vgx2], {z14.d-z15.d}, {z14.d-z15.d}
        fmls za.d[w10, 6, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 6, vgx2], {z24.d-z25.d}
        mova {z0.d-z1.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z0.d-z1.d}
        fadd za.d[w8, 2, vgx2], {z0.d-z1.d}
        mova {z2.d-z3.d}, za.d[w8, 3, vgx2]
        mova za.d[w8, 5, vgx2], {z2.d-z3.d}
        fadd za.d[w8, 5, vgx2], {z2.d-z3.d}
        mova {z4.d-z5.d}, za.d[w8, 6, vgx2]
        mova za.d[w9, 0, vgx2], {z4.d-z5.d}
        fadd za.d[w9, 0, vgx2], {z4.d-z5.d}
        mova {z6.d-z7.d}, za.d[w9, 1, vgx2]
        mova za.d[w9, 3, vgx2], {z6.d-z7.d}
        fadd za.d[w9, 3, vgx2], {z6.d-z7.d}
        mova {z8.d-z9.d}, za.d[w9, 4, vgx2]
        mova za.d[w9, 6, vgx2], {z8.d-z9.d}
        fadd za.d[w9, 6, vgx2], {z8.d-z9.d}
        mova {z10.d-z11.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z10.d-z11.d}
        fadd za.d[w10, 1, vgx2], {z10.d-z11.d}
        mova {z12.d-z13.d}, za.d[w10, 2, vgx2]
        mova za.d[w10, 4, vgx2], {z12.d-z13.d}
        fadd za.d[w10, 4, vgx2], {z12.d-z13.d}
        mova {z14.d-z15.d}, za.d[w10, 5, vgx2]
        mova za.d[w10, 7, vgx2], {z14.d-z15.d}
        fadd za.d[w10, 7, vgx2], {z14.d-z15.d}
.endm
        BENCH it_load3_g8, "BODY_it_load3_g8"
.macro BODY_it_load3_g9
        mova {z20.d-z21.d}, za.d[w8, 1, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 2, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #0, mul vl]
        mova za.d[w8, 0, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 0, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z0.d-z1.d}, {z0.d-z1.d}
        fmls za.d[w8, 1, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 1, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 4, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 5, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 3, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 3, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 4, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 4, vgx2], {z2.d-z3.d}, {z2.d-z3.d}
        fmls za.d[w8, 4, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 4, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 7, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 0, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #8, mul vl]
        mova za.d[w8, 6, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 6, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 7, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 7, vgx2], {z4.d-z5.d}, {z4.d-z5.d}
        fmls za.d[w8, 7, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 7, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 2, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 3, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 1, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 1, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 2, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 2, vgx2], {z6.d-z7.d}, {z6.d-z7.d}
        fmls za.d[w9, 2, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 2, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 5, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 6, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #16, mul vl]
        mova za.d[w9, 4, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 4, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 5, vgx2], {z8.d-z9.d}, {z8.d-z9.d}
        fmls za.d[w9, 5, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 5, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 0, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 1, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w9, 7, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 7, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z10.d-z11.d}, {z10.d-z11.d}
        fmls za.d[w10, 0, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 0, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 3, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 4, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #24, mul vl]
        mova za.d[w10, 2, vgx2], {z26.d-z27.d}
        fmls za.d[w10, 2, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 3, vgx2], {z12.d-z13.d}, {z12.d-z13.d}
        fmls za.d[w10, 3, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 3, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 6, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 7, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #28, mul vl]
        mova za.d[w10, 5, vgx2], {z26.d-z27.d}
        fmls za.d[w10, 5, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 6, vgx2], {z14.d-z15.d}, {z14.d-z15.d}
        fmls za.d[w10, 6, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 6, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w11, 1, vgx2]
        mova {z22.d-z23.d}, za.d[w11, 2, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x2, #0, mul vl]
        mova za.d[w11, 0, vgx2], {z26.d-z27.d}
        fmls za.d[w11, 0, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w11, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w11, 1, vgx2], {z16.d-z17.d}, {z16.d-z17.d}
        fmls za.d[w11, 1, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w11, 1, vgx2], {z24.d-z25.d}
        mova {z0.d-z1.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z0.d-z1.d}
        fadd za.d[w8, 2, vgx2], {z0.d-z1.d}
        mova {z2.d-z3.d}, za.d[w8, 3, vgx2]
        mova za.d[w8, 5, vgx2], {z2.d-z3.d}
        fadd za.d[w8, 5, vgx2], {z2.d-z3.d}
        mova {z4.d-z5.d}, za.d[w8, 6, vgx2]
        mova za.d[w9, 0, vgx2], {z4.d-z5.d}
        fadd za.d[w9, 0, vgx2], {z4.d-z5.d}
        mova {z6.d-z7.d}, za.d[w9, 1, vgx2]
        mova za.d[w9, 3, vgx2], {z6.d-z7.d}
        fadd za.d[w9, 3, vgx2], {z6.d-z7.d}
        mova {z8.d-z9.d}, za.d[w9, 4, vgx2]
        mova za.d[w9, 6, vgx2], {z8.d-z9.d}
        fadd za.d[w9, 6, vgx2], {z8.d-z9.d}
        mova {z10.d-z11.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z10.d-z11.d}
        fadd za.d[w10, 1, vgx2], {z10.d-z11.d}
        mova {z12.d-z13.d}, za.d[w10, 2, vgx2]
        mova za.d[w10, 4, vgx2], {z12.d-z13.d}
        fadd za.d[w10, 4, vgx2], {z12.d-z13.d}
        mova {z14.d-z15.d}, za.d[w10, 5, vgx2]
        mova za.d[w10, 7, vgx2], {z14.d-z15.d}
        fadd za.d[w10, 7, vgx2], {z14.d-z15.d}
        mova {z16.d-z17.d}, za.d[w11, 0, vgx2]
        mova za.d[w11, 2, vgx2], {z16.d-z17.d}
        fadd za.d[w11, 2, vgx2], {z16.d-z17.d}
.endm
        BENCH it_load3_g9, "BODY_it_load3_g9"
.macro BODY_it_load3_g10
        mova {z20.d-z21.d}, za.d[w8, 1, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 2, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #0, mul vl]
        mova za.d[w8, 0, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 0, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z0.d-z1.d}, {z0.d-z1.d}
        fmls za.d[w8, 1, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 1, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 4, vgx2]
        mova {z22.d-z23.d}, za.d[w8, 5, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 3, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 3, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 4, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 4, vgx2], {z2.d-z3.d}, {z2.d-z3.d}
        fmls za.d[w8, 4, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 4, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w8, 7, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 0, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #8, mul vl]
        mova za.d[w8, 6, vgx2], {z26.d-z27.d}
        fmls za.d[w8, 6, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w8, 7, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 7, vgx2], {z4.d-z5.d}, {z4.d-z5.d}
        fmls za.d[w8, 7, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w8, 7, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 2, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 3, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 1, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 1, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 2, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 2, vgx2], {z6.d-z7.d}, {z6.d-z7.d}
        fmls za.d[w9, 2, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 2, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w9, 5, vgx2]
        mova {z22.d-z23.d}, za.d[w9, 6, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #16, mul vl]
        mova za.d[w9, 4, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 4, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w9, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 5, vgx2], {z8.d-z9.d}, {z8.d-z9.d}
        fmls za.d[w9, 5, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w9, 5, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 0, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 1, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w9, 7, vgx2], {z26.d-z27.d}
        fmls za.d[w9, 7, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z10.d-z11.d}, {z10.d-z11.d}
        fmls za.d[w10, 0, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 0, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 3, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 4, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #24, mul vl]
        mova za.d[w10, 2, vgx2], {z26.d-z27.d}
        fmls za.d[w10, 2, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 3, vgx2], {z12.d-z13.d}, {z12.d-z13.d}
        fmls za.d[w10, 3, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 3, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w10, 6, vgx2]
        mova {z22.d-z23.d}, za.d[w10, 7, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #28, mul vl]
        mova za.d[w10, 5, vgx2], {z26.d-z27.d}
        fmls za.d[w10, 5, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w10, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 6, vgx2], {z14.d-z15.d}, {z14.d-z15.d}
        fmls za.d[w10, 6, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w10, 6, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w11, 1, vgx2]
        mova {z22.d-z23.d}, za.d[w11, 2, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x2, #0, mul vl]
        mova za.d[w11, 0, vgx2], {z26.d-z27.d}
        fmls za.d[w11, 0, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w11, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w11, 1, vgx2], {z16.d-z17.d}, {z16.d-z17.d}
        fmls za.d[w11, 1, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w11, 1, vgx2], {z24.d-z25.d}
        mova {z20.d-z21.d}, za.d[w11, 4, vgx2]
        mova {z22.d-z23.d}, za.d[w11, 5, vgx2]
        ld1d {z24.d-z27.d}, pn8/z, [x2, #4, mul vl]
        mova za.d[w11, 3, vgx2], {z26.d-z27.d}
        fmls za.d[w11, 3, vgx2], {z20.d-z21.d}, {z22.d-z23.d}
        mova za.d[w11, 4, vgx2], {z30.d-z31.d}
        fmla za.d[w11, 4, vgx2], {z18.d-z19.d}, {z18.d-z19.d}
        fmls za.d[w11, 4, vgx2], {z20.d-z21.d}, {z20.d-z21.d}
        fsub za.d[w11, 4, vgx2], {z24.d-z25.d}
        mova {z0.d-z1.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z0.d-z1.d}
        fadd za.d[w8, 2, vgx2], {z0.d-z1.d}
        mova {z2.d-z3.d}, za.d[w8, 3, vgx2]
        mova za.d[w8, 5, vgx2], {z2.d-z3.d}
        fadd za.d[w8, 5, vgx2], {z2.d-z3.d}
        mova {z4.d-z5.d}, za.d[w8, 6, vgx2]
        mova za.d[w9, 0, vgx2], {z4.d-z5.d}
        fadd za.d[w9, 0, vgx2], {z4.d-z5.d}
        mova {z6.d-z7.d}, za.d[w9, 1, vgx2]
        mova za.d[w9, 3, vgx2], {z6.d-z7.d}
        fadd za.d[w9, 3, vgx2], {z6.d-z7.d}
        mova {z8.d-z9.d}, za.d[w9, 4, vgx2]
        mova za.d[w9, 6, vgx2], {z8.d-z9.d}
        fadd za.d[w9, 6, vgx2], {z8.d-z9.d}
        mova {z10.d-z11.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z10.d-z11.d}
        fadd za.d[w10, 1, vgx2], {z10.d-z11.d}
        mova {z12.d-z13.d}, za.d[w10, 2, vgx2]
        mova za.d[w10, 4, vgx2], {z12.d-z13.d}
        fadd za.d[w10, 4, vgx2], {z12.d-z13.d}
        mova {z14.d-z15.d}, za.d[w10, 5, vgx2]
        mova za.d[w10, 7, vgx2], {z14.d-z15.d}
        fadd za.d[w10, 7, vgx2], {z14.d-z15.d}
        mova {z16.d-z17.d}, za.d[w11, 0, vgx2]
        mova za.d[w11, 2, vgx2], {z16.d-z17.d}
        fadd za.d[w11, 2, vgx2], {z16.d-z17.d}
        mova {z18.d-z19.d}, za.d[w11, 3, vgx2]
        mova za.d[w11, 5, vgx2], {z18.d-z19.d}
        fadd za.d[w11, 5, vgx2], {z18.d-z19.d}
.endm
        BENCH it_load3_g10, "BODY_it_load3_g10"
