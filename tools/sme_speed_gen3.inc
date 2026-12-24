.macro BODY_it4_keep_g3
        mova {z12.d-z15.d}, za.d[w8, 1, vgx4]
        mova {z16.d-z19.d}, za.d[w8, 2, vgx4]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 0, vgx4], {z24.d-z27.d}
        fmls za.d[w8, 0, vgx4], {z12.d-z15.d}, {z16.d-z19.d}
        mova za.d[w8, 1, vgx4], {z28.d-z31.d}
        ld1d {z20.d-z23.d}, pn8/z, [x1, #0, mul vl]
        fmla za.d[w8, 1, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fmls za.d[w8, 1, vgx4], {z12.d-z15.d}, {z12.d-z15.d}
        fsub za.d[w8, 1, vgx4], {z20.d-z23.d}
        mova {z12.d-z15.d}, za.d[w8, 4, vgx4]
        mova {z16.d-z19.d}, za.d[w8, 5, vgx4]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w8, 3, vgx4], {z24.d-z27.d}
        fmls za.d[w8, 3, vgx4], {z12.d-z15.d}, {z16.d-z19.d}
        mova za.d[w8, 4, vgx4], {z28.d-z31.d}
        ld1d {z20.d-z23.d}, pn8/z, [x1, #8, mul vl]
        fmla za.d[w8, 4, vgx4], {z4.d-z7.d}, {z4.d-z7.d}
        fmls za.d[w8, 4, vgx4], {z12.d-z15.d}, {z12.d-z15.d}
        fsub za.d[w8, 4, vgx4], {z20.d-z23.d}
        mova {z12.d-z15.d}, za.d[w8, 7, vgx4]
        mova {z16.d-z19.d}, za.d[w9, 0, vgx4]
        ld1d {z24.d-z27.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w8, 6, vgx4], {z24.d-z27.d}
        fmls za.d[w8, 6, vgx4], {z12.d-z15.d}, {z16.d-z19.d}
        mova za.d[w8, 7, vgx4], {z28.d-z31.d}
        ld1d {z20.d-z23.d}, pn8/z, [x1, #16, mul vl]
        fmla za.d[w8, 7, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w8, 7, vgx4], {z12.d-z15.d}, {z12.d-z15.d}
        fsub za.d[w8, 7, vgx4], {z20.d-z23.d}
        mova {z0.d-z3.d}, za.d[w8, 0, vgx4]
        mova za.d[w8, 2, vgx4], {z0.d-z3.d}
        fadd za.d[w8, 2, vgx4], {z0.d-z3.d}
        mova {z4.d-z7.d}, za.d[w8, 3, vgx4]
        mova za.d[w8, 5, vgx4], {z4.d-z7.d}
        fadd za.d[w8, 5, vgx4], {z4.d-z7.d}
        mova {z8.d-z11.d}, za.d[w8, 6, vgx4]
        mova za.d[w9, 0, vgx4], {z8.d-z11.d}
        fadd za.d[w9, 0, vgx4], {z8.d-z11.d}
.endm
        BENCH it4_keep_g3, "BODY_it4_keep_g3"
.macro BODY_it4_keep_g4
        zero {za1.d, za2.d}
        mova {z16.d-z19.d}, za.d[w8, 1, vgx4]
        mova {z20.d-z23.d}, za.d[w8, 4, vgx4]
        ld1d {z28.d-z31.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 0, vgx4], {z28.d-z31.d}
        fmls za.d[w8, 0, vgx4], {z16.d-z19.d}, {z20.d-z23.d}
        ld1d {z24.d-z27.d}, pn8/z, [x1, #0, mul vl]
        fmla za.d[w8, 1, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fmls za.d[w8, 1, vgx4], {z16.d-z19.d}, {z16.d-z19.d}
        fsub za.d[w8, 1, vgx4], {z24.d-z27.d}
        mova {z16.d-z19.d}, za.d[w9, 1, vgx4]
        mova {z20.d-z23.d}, za.d[w9, 4, vgx4]
        ld1d {z28.d-z31.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 0, vgx4], {z28.d-z31.d}
        fmls za.d[w9, 0, vgx4], {z16.d-z19.d}, {z20.d-z23.d}
        ld1d {z24.d-z27.d}, pn8/z, [x1, #8, mul vl]
        fmla za.d[w9, 1, vgx4], {z4.d-z7.d}, {z4.d-z7.d}
        fmls za.d[w9, 1, vgx4], {z16.d-z19.d}, {z16.d-z19.d}
        fsub za.d[w9, 1, vgx4], {z24.d-z27.d}
        mova {z16.d-z19.d}, za.d[w8, 2, vgx4]
        mova {z20.d-z23.d}, za.d[w8, 5, vgx4]
        ld1d {z28.d-z31.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w8, 3, vgx4], {z28.d-z31.d}
        fmls za.d[w8, 3, vgx4], {z16.d-z19.d}, {z20.d-z23.d}
        ld1d {z24.d-z27.d}, pn8/z, [x1, #16, mul vl]
        fmla za.d[w8, 2, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w8, 2, vgx4], {z16.d-z19.d}, {z16.d-z19.d}
        fsub za.d[w8, 2, vgx4], {z24.d-z27.d}
        mova {z16.d-z19.d}, za.d[w9, 2, vgx4]
        mova {z20.d-z23.d}, za.d[w9, 5, vgx4]
        ld1d {z28.d-z31.d}, pn8/z, [x1, #28, mul vl]
        mova za.d[w9, 3, vgx4], {z28.d-z31.d}
        fmls za.d[w9, 3, vgx4], {z16.d-z19.d}, {z20.d-z23.d}
        ld1d {z24.d-z27.d}, pn8/z, [x1, #24, mul vl]
        fmla za.d[w9, 2, vgx4], {z12.d-z15.d}, {z12.d-z15.d}
        fmls za.d[w9, 2, vgx4], {z16.d-z19.d}, {z16.d-z19.d}
        fsub za.d[w9, 2, vgx4], {z24.d-z27.d}
        mova {z0.d-z3.d}, za.d[w8, 0, vgx4]
        mova za.d[w8, 4, vgx4], {z0.d-z3.d}
        fadd za.d[w8, 4, vgx4], {z0.d-z3.d}
        mova {z4.d-z7.d}, za.d[w9, 0, vgx4]
        mova za.d[w9, 4, vgx4], {z4.d-z7.d}
        fadd za.d[w9, 4, vgx4], {z4.d-z7.d}
        mova {z8.d-z11.d}, za.d[w8, 3, vgx4]
        mova za.d[w8, 5, vgx4], {z8.d-z11.d}
        fadd za.d[w8, 5, vgx4], {z8.d-z11.d}
        mova {z12.d-z15.d}, za.d[w9, 3, vgx4]
        mova za.d[w9, 5, vgx4], {z12.d-z15.d}
        fadd za.d[w9, 5, vgx4], {z12.d-z15.d}
.endm
        BENCH it4_keep_g4, "BODY_it4_keep_g4"
.macro BODY_it4_out4_g3
        zero {za1.d, za2.d}
        mova {z0.d-z3.d}, za.d[w8, 1, vgx4]
        mova {z4.d-z7.d}, za.d[w8, 4, vgx4]
        mova {z8.d-z11.d}, za.d[w8, 0, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 0, vgx4], {z12.d-z15.d}
        fmls za.d[w8, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #0, mul vl]
        fmla za.d[w8, 1, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w8, 1, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w8, 1, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w9, 1, vgx4]
        mova {z4.d-z7.d}, za.d[w9, 4, vgx4]
        mova {z8.d-z11.d}, za.d[w9, 0, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 0, vgx4], {z12.d-z15.d}
        fmls za.d[w9, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #8, mul vl]
        fmla za.d[w9, 1, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w9, 1, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w9, 1, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w8, 2, vgx4]
        mova {z4.d-z7.d}, za.d[w8, 5, vgx4]
        mova {z8.d-z11.d}, za.d[w8, 3, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w8, 3, vgx4], {z12.d-z15.d}
        fmls za.d[w8, 3, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #16, mul vl]
        fmla za.d[w8, 2, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w8, 2, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w8, 2, vgx4], {z16.d-z19.d}
        mova {z20.d-z23.d}, za.d[w8, 0, vgx4]
        mova za.d[w8, 4, vgx4], {z20.d-z23.d}
        fadd za.d[w8, 4, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w9, 0, vgx4]
        mova za.d[w9, 4, vgx4], {z20.d-z23.d}
        fadd za.d[w9, 4, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w8, 3, vgx4]
        mova za.d[w8, 5, vgx4], {z20.d-z23.d}
        fadd za.d[w8, 5, vgx4], {z20.d-z23.d}
.endm
        BENCH it4_out4_g3, "BODY_it4_out4_g3"
.macro BODY_it4_out4_g4
        zero {za1.d, za2.d}
        mova {z0.d-z3.d}, za.d[w8, 1, vgx4]
        mova {z4.d-z7.d}, za.d[w8, 4, vgx4]
        mova {z8.d-z11.d}, za.d[w8, 0, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 0, vgx4], {z12.d-z15.d}
        fmls za.d[w8, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #0, mul vl]
        fmla za.d[w8, 1, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w8, 1, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w8, 1, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w9, 1, vgx4]
        mova {z4.d-z7.d}, za.d[w9, 4, vgx4]
        mova {z8.d-z11.d}, za.d[w9, 0, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 0, vgx4], {z12.d-z15.d}
        fmls za.d[w9, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #8, mul vl]
        fmla za.d[w9, 1, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w9, 1, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w9, 1, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w8, 2, vgx4]
        mova {z4.d-z7.d}, za.d[w8, 5, vgx4]
        mova {z8.d-z11.d}, za.d[w8, 3, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w8, 3, vgx4], {z12.d-z15.d}
        fmls za.d[w8, 3, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #16, mul vl]
        fmla za.d[w8, 2, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w8, 2, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w8, 2, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w9, 2, vgx4]
        mova {z4.d-z7.d}, za.d[w9, 5, vgx4]
        mova {z8.d-z11.d}, za.d[w9, 3, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #28, mul vl]
        mova za.d[w9, 3, vgx4], {z12.d-z15.d}
        fmls za.d[w9, 3, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #24, mul vl]
        fmla za.d[w9, 2, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w9, 2, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w9, 2, vgx4], {z16.d-z19.d}
        mova {z20.d-z23.d}, za.d[w8, 0, vgx4]
        mova za.d[w8, 4, vgx4], {z20.d-z23.d}
        fadd za.d[w8, 4, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w9, 0, vgx4]
        mova za.d[w9, 4, vgx4], {z20.d-z23.d}
        fadd za.d[w9, 4, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w8, 3, vgx4]
        mova za.d[w8, 5, vgx4], {z20.d-z23.d}
        fadd za.d[w8, 5, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w9, 3, vgx4]
        mova za.d[w9, 5, vgx4], {z20.d-z23.d}
        fadd za.d[w9, 5, vgx4], {z20.d-z23.d}
.endm
        BENCH it4_out4_g4, "BODY_it4_out4_g4"
.macro BODY_it4_out4_g5
        zero {za1.d, za2.d, za6.d}
        mova {z0.d-z3.d}, za.d[w8, 1, vgx4]
        mova {z4.d-z7.d}, za.d[w8, 4, vgx4]
        mova {z8.d-z11.d}, za.d[w8, 0, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 0, vgx4], {z12.d-z15.d}
        fmls za.d[w8, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #0, mul vl]
        fmla za.d[w8, 1, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w8, 1, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w8, 1, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w9, 1, vgx4]
        mova {z4.d-z7.d}, za.d[w9, 4, vgx4]
        mova {z8.d-z11.d}, za.d[w9, 0, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #12, mul vl]
        mova za.d[w9, 0, vgx4], {z12.d-z15.d}
        fmls za.d[w9, 0, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #8, mul vl]
        fmla za.d[w9, 1, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w9, 1, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w9, 1, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w8, 2, vgx4]
        mova {z4.d-z7.d}, za.d[w8, 5, vgx4]
        mova {z8.d-z11.d}, za.d[w8, 3, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #20, mul vl]
        mova za.d[w8, 3, vgx4], {z12.d-z15.d}
        fmls za.d[w8, 3, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #16, mul vl]
        fmla za.d[w8, 2, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w8, 2, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w8, 2, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w9, 2, vgx4]
        mova {z4.d-z7.d}, za.d[w9, 5, vgx4]
        mova {z8.d-z11.d}, za.d[w9, 3, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #28, mul vl]
        mova za.d[w9, 3, vgx4], {z12.d-z15.d}
        fmls za.d[w9, 3, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #24, mul vl]
        fmla za.d[w9, 2, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w9, 2, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w9, 2, vgx4], {z16.d-z19.d}
        mova {z0.d-z3.d}, za.d[w9, 6, vgx4]
        mova {z4.d-z7.d}, za.d[w8, 7, vgx4]
        mova {z8.d-z11.d}, za.d[w8, 6, vgx4]
        ld1d {z12.d-z15.d}, pn8/z, [x1, #4, mul vl]
        mova za.d[w8, 6, vgx4], {z12.d-z15.d}
        fmls za.d[w8, 6, vgx4], {z0.d-z3.d}, {z4.d-z7.d}
        ld1d {z16.d-z19.d}, pn8/z, [x1, #0, mul vl]
        fmla za.d[w9, 6, vgx4], {z8.d-z11.d}, {z8.d-z11.d}
        fmls za.d[w9, 6, vgx4], {z0.d-z3.d}, {z0.d-z3.d}
        fsub za.d[w9, 6, vgx4], {z16.d-z19.d}
        mova {z20.d-z23.d}, za.d[w8, 0, vgx4]
        mova za.d[w8, 4, vgx4], {z20.d-z23.d}
        fadd za.d[w8, 4, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w9, 0, vgx4]
        mova za.d[w9, 4, vgx4], {z20.d-z23.d}
        fadd za.d[w9, 4, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w8, 3, vgx4]
        mova za.d[w8, 5, vgx4], {z20.d-z23.d}
        fadd za.d[w8, 5, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w9, 3, vgx4]
        mova za.d[w9, 5, vgx4], {z20.d-z23.d}
        fadd za.d[w9, 5, vgx4], {z20.d-z23.d}
        mova {z20.d-z23.d}, za.d[w8, 6, vgx4]
        mova za.d[w8, 7, vgx4], {z20.d-z23.d}
        fadd za.d[w8, 7, vgx4], {z20.d-z23.d}
.endm
        BENCH it4_out4_g5, "BODY_it4_out4_g5"
