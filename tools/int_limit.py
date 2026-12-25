#!/usr/bin/env python3
"""Step 18: how deep can each integer size zoom before the picture breaks
down, against the floating-point type of the same size?

Zooms into the deep view's centre in factors of 2, with the viewer's
automatic iteration limit, and compares with the double-double reference
(bin/render_ref_dd, about 106 bits), as tools/precision_limit.py does:
  - 32 bit: float (step 12 on all cores, v12_f32_block_threads) against
    fixed point Q3.28 (v18_fix32_threads), widths 0.01 / 2^k,
  - 64 bit: double (step 8 on all cores, v8_threads) against fixed point
    Q3.60 (v18_fix64_threads), widths 2e-9 / 2^k,
  - as the yardstick for "invisible": the reference moved by 1/256 pixel.
float_bits / double_bits: log2(pixel spacing / the type's spacing at the
largest coordinate of the view); fixed_bits: log2(pixel spacing / 2^-F),
F = 28 or 60 fraction bits. Side-by-side crops (reference | floating
point | fixed point, 3x) go to build/int_limit/.

    python3 tools/int_limit.py [32|64|both] [levels, default 16 / 26]
        -> results/int_limit.csv
"""
import csv, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from precision_limit import ROOT, CX, CY, auto_maxiter, margin_bits, render, cmp, magnify

OUT = os.path.join(ROOT, "build", "int_limit")
SIZE = "800x600"
SETS = {"32": ("v12_f32_block_threads", "v18_fix32_threads", 24, 28, 0.01, 16),
        "64": ("v8_threads", "v18_fix64_threads", 53, 60, 2e-9, 26)}

def main(which, levels):
    W, H = map(int, SIZE.split("x"))
    n = W * H
    os.makedirs(OUT, exist_ok=True)
    out = []
    for bits in (["32", "64"] if which == "both" else [which]):
        flt, fix, fbits, fracbits, w0, lv = SETS[bits]
        for k in range(levels or lv):
            width = w0 / 2 ** k
            it = auto_maxiter(width, W)
            p = lambda v: os.path.join(OUT, f"{bits}_{k:02d}_{v}")
            ref = render("ref_dd", width, it, SIZE, p("ref"))
            sh = render("ref_dd", width, it, SIZE, p("shift"), {"MANDEL_REF_SHIFT": str(1 / 256)})
            a = render(flt, width, it, SIZE, p("float"))
            b = render(fix, width, it, SIZE, p("fixed"))
            magnify(os.path.join(OUT, f"mag_{bits}_{k:02d}.png"), [ref, a, b], W)
            s, d, f = cmp(ref, sh, n), cmp(ref, a, n), cmp(ref, b, n)
            row = dict(bits=bits, level=k, width=f"{width:.4g}", maxiter=it,
                       float_bits=f"{margin_bits(width, W, H, fbits):.2f}",
                       fixed_bits=f"{math.log2(width / W) + fracbits:.2f}",
                       shift_differ_pct=f"{s[0]:.2f}", shift_mean_rgb=f"{s[1]:.2f}",
                       float_differ_pct=f"{d[0]:.2f}", float_mean_rgb=f"{d[1]:.2f}",
                       fixed_differ_pct=f"{f[0]:.2f}", fixed_mean_rgb=f"{f[1]:.2f}")
            out.append(row); print(row, flush=True)
    with open(os.path.join(ROOT, "results", "int_limit.csv"), "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=list(out[0].keys())); w.writeheader(); w.writerows(out)

if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "both", int(sys.argv[2]) if len(sys.argv) > 2 else 0)
