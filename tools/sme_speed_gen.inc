.macro BODY_it_shared_g1
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
.endm
        BENCH it_shared_g1, "BODY_it_shared_g1"
.macro BODY_it_order2_g1
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
.endm
        BENCH it_order2_g1, "BODY_it_order2_g1"
.macro BODY_it_shared_g2
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
.endm
        BENCH it_shared_g2, "BODY_it_shared_g2"
.macro BODY_it_order2_g2
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
.endm
        BENCH it_order2_g2, "BODY_it_order2_g2"
.macro BODY_it_shared_g3
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w9, 3, vgx2]
        mova {z26.d-z27.d}, za.d[w9, 4, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 2, vgx2], {z10.d-z11.d}
        fmls za.d[w9, 2, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w9, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 3, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w9, 3, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w9, 3, vgx2], {z8.d-z9.d}
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 4, vgx2], {z28.d-z29.d}
        fadd za.d[w9, 4, vgx2], {z28.d-z29.d}
.endm
        BENCH it_shared_g3, "BODY_it_shared_g3"
.macro BODY_it_order2_g3
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z24.d-z25.d}, za.d[w9, 3, vgx2]
        mova {z26.d-z27.d}, za.d[w9, 4, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 2, vgx2], {z10.d-z11.d}
        fmls za.d[w9, 2, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w9, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 3, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w9, 3, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w9, 3, vgx2], {z8.d-z9.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 4, vgx2], {z28.d-z29.d}
        fadd za.d[w9, 4, vgx2], {z28.d-z29.d}
.endm
        BENCH it_order2_g3, "BODY_it_order2_g3"
.macro BODY_it_shared_g4
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w9, 3, vgx2]
        mova {z26.d-z27.d}, za.d[w9, 4, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 2, vgx2], {z10.d-z11.d}
        fmls za.d[w9, 2, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w9, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 3, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w9, 3, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w9, 3, vgx2], {z8.d-z9.d}
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 4, vgx2], {z28.d-z29.d}
        fadd za.d[w9, 4, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w10, 0, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 1, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w9, 7, vgx2], {z14.d-z15.d}
        fmls za.d[w9, 7, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 0, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 0, vgx2], {z12.d-z13.d}
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 1, vgx2], {z28.d-z29.d}
.endm
        BENCH it_shared_g4, "BODY_it_shared_g4"
.macro BODY_it_order2_g4
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z24.d-z25.d}, za.d[w9, 3, vgx2]
        mova {z26.d-z27.d}, za.d[w9, 4, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 2, vgx2], {z10.d-z11.d}
        fmls za.d[w9, 2, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w9, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 3, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w9, 3, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w9, 3, vgx2], {z8.d-z9.d}
        mova {z24.d-z25.d}, za.d[w10, 0, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 1, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w9, 7, vgx2], {z14.d-z15.d}
        fmls za.d[w9, 7, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 0, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 0, vgx2], {z12.d-z13.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 4, vgx2], {z28.d-z29.d}
        fadd za.d[w9, 4, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 1, vgx2], {z28.d-z29.d}
.endm
        BENCH it_order2_g4, "BODY_it_order2_g4"
.macro BODY_it_shared_g5
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w9, 3, vgx2]
        mova {z26.d-z27.d}, za.d[w9, 4, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 2, vgx2], {z10.d-z11.d}
        fmls za.d[w9, 2, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w9, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 3, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w9, 3, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w9, 3, vgx2], {z8.d-z9.d}
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 4, vgx2], {z28.d-z29.d}
        fadd za.d[w9, 4, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w10, 0, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 1, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w9, 7, vgx2], {z14.d-z15.d}
        fmls za.d[w9, 7, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 0, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 0, vgx2], {z12.d-z13.d}
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 1, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w10, 5, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 6, vgx2]
        mova {z28.d-z29.d}, za.d[w10, 4, vgx2]
        mova za.d[w10, 4, vgx2], {z18.d-z19.d}
        fmls za.d[w10, 4, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 5, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 5, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 5, vgx2], {z16.d-z17.d}
        mova {z28.d-z29.d}, za.d[w10, 4, vgx2]
        mova za.d[w10, 6, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 6, vgx2], {z28.d-z29.d}
.endm
        BENCH it_shared_g5, "BODY_it_shared_g5"
.macro BODY_it_order2_g5
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z24.d-z25.d}, za.d[w9, 3, vgx2]
        mova {z26.d-z27.d}, za.d[w9, 4, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 2, vgx2], {z10.d-z11.d}
        fmls za.d[w9, 2, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w9, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 3, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w9, 3, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w9, 3, vgx2], {z8.d-z9.d}
        mova {z24.d-z25.d}, za.d[w10, 0, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 1, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w9, 7, vgx2], {z14.d-z15.d}
        fmls za.d[w9, 7, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 0, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 0, vgx2], {z12.d-z13.d}
        mova {z24.d-z25.d}, za.d[w10, 5, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 6, vgx2]
        mova {z28.d-z29.d}, za.d[w10, 4, vgx2]
        mova za.d[w10, 4, vgx2], {z18.d-z19.d}
        fmls za.d[w10, 4, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 5, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 5, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 5, vgx2], {z16.d-z17.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 4, vgx2], {z28.d-z29.d}
        fadd za.d[w9, 4, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 1, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w10, 4, vgx2]
        mova za.d[w10, 6, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 6, vgx2], {z28.d-z29.d}
.endm
        BENCH it_order2_g5, "BODY_it_order2_g5"
.macro BODY_it_shared_g6
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w9, 3, vgx2]
        mova {z26.d-z27.d}, za.d[w9, 4, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 2, vgx2], {z10.d-z11.d}
        fmls za.d[w9, 2, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w9, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 3, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w9, 3, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w9, 3, vgx2], {z8.d-z9.d}
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 4, vgx2], {z28.d-z29.d}
        fadd za.d[w9, 4, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w10, 0, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 1, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w9, 7, vgx2], {z14.d-z15.d}
        fmls za.d[w9, 7, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 0, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 0, vgx2], {z12.d-z13.d}
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 1, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w10, 5, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 6, vgx2]
        mova {z28.d-z29.d}, za.d[w10, 4, vgx2]
        mova za.d[w10, 4, vgx2], {z18.d-z19.d}
        fmls za.d[w10, 4, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 5, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 5, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 5, vgx2], {z16.d-z17.d}
        mova {z28.d-z29.d}, za.d[w10, 4, vgx2]
        mova za.d[w10, 6, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 6, vgx2], {z28.d-z29.d}
        mova {z24.d-z25.d}, za.d[w11, 2, vgx2]
        mova {z26.d-z27.d}, za.d[w11, 3, vgx2]
        mova {z28.d-z29.d}, za.d[w11, 1, vgx2]
        mova za.d[w11, 1, vgx2], {z22.d-z23.d}
        fmls za.d[w11, 1, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w11, 2, vgx2], {z30.d-z31.d}
        fmla za.d[w11, 2, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w11, 2, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w11, 2, vgx2], {z20.d-z21.d}
        mova {z28.d-z29.d}, za.d[w11, 1, vgx2]
        mova za.d[w11, 3, vgx2], {z28.d-z29.d}
        fadd za.d[w11, 3, vgx2], {z28.d-z29.d}
.endm
        BENCH it_shared_g6, "BODY_it_shared_g6"
.macro BODY_it_order2_g6
        mova {z24.d-z25.d}, za.d[w8, 1, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 2, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 0, vgx2], {z2.d-z3.d}
        fmls za.d[w8, 0, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 1, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 1, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 1, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 1, vgx2], {z0.d-z1.d}
        mova {z24.d-z25.d}, za.d[w8, 6, vgx2]
        mova {z26.d-z27.d}, za.d[w8, 7, vgx2]
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 5, vgx2], {z6.d-z7.d}
        fmls za.d[w8, 5, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w8, 6, vgx2], {z30.d-z31.d}
        fmla za.d[w8, 6, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w8, 6, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w8, 6, vgx2], {z4.d-z5.d}
        mova {z24.d-z25.d}, za.d[w9, 3, vgx2]
        mova {z26.d-z27.d}, za.d[w9, 4, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 2, vgx2], {z10.d-z11.d}
        fmls za.d[w9, 2, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w9, 3, vgx2], {z30.d-z31.d}
        fmla za.d[w9, 3, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w9, 3, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w9, 3, vgx2], {z8.d-z9.d}
        mova {z24.d-z25.d}, za.d[w10, 0, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 1, vgx2]
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w9, 7, vgx2], {z14.d-z15.d}
        fmls za.d[w9, 7, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 0, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 0, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 0, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 0, vgx2], {z12.d-z13.d}
        mova {z24.d-z25.d}, za.d[w10, 5, vgx2]
        mova {z26.d-z27.d}, za.d[w10, 6, vgx2]
        mova {z28.d-z29.d}, za.d[w10, 4, vgx2]
        mova za.d[w10, 4, vgx2], {z18.d-z19.d}
        fmls za.d[w10, 4, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w10, 5, vgx2], {z30.d-z31.d}
        fmla za.d[w10, 5, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w10, 5, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w10, 5, vgx2], {z16.d-z17.d}
        mova {z24.d-z25.d}, za.d[w11, 2, vgx2]
        mova {z26.d-z27.d}, za.d[w11, 3, vgx2]
        mova {z28.d-z29.d}, za.d[w11, 1, vgx2]
        mova za.d[w11, 1, vgx2], {z22.d-z23.d}
        fmls za.d[w11, 1, vgx2], {z24.d-z25.d}, {z26.d-z27.d}
        mova za.d[w11, 2, vgx2], {z30.d-z31.d}
        fmla za.d[w11, 2, vgx2], {z28.d-z29.d}, {z28.d-z29.d}
        fmls za.d[w11, 2, vgx2], {z24.d-z25.d}, {z24.d-z25.d}
        fsub za.d[w11, 2, vgx2], {z20.d-z21.d}
        mova {z28.d-z29.d}, za.d[w8, 0, vgx2]
        mova za.d[w8, 2, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 2, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w8, 5, vgx2]
        mova za.d[w8, 7, vgx2], {z28.d-z29.d}
        fadd za.d[w8, 7, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w9, 2, vgx2]
        mova za.d[w9, 4, vgx2], {z28.d-z29.d}
        fadd za.d[w9, 4, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w9, 7, vgx2]
        mova za.d[w10, 1, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 1, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w10, 4, vgx2]
        mova za.d[w10, 6, vgx2], {z28.d-z29.d}
        fadd za.d[w10, 6, vgx2], {z28.d-z29.d}
        mova {z28.d-z29.d}, za.d[w11, 1, vgx2]
        mova za.d[w11, 3, vgx2], {z28.d-z29.d}
        fadd za.d[w11, 3, vgx2], {z28.d-z29.d}
.endm
        BENCH it_order2_g6, "BODY_it_order2_g6"
