#!/usr/bin/env python3
"""Step 17: where does single precision (float) visibly break down?

Zooms from the seahorse view towards the deep view in factors of 2 (same
centre, 800x600, 2000 iterations) and compares the GPU float build
(step 13) with the exact double result (step 8, identical to the baseline):
colours that differ, mean colour difference, pixels whose iteration count
differs by more than one, and the margin of the view in float steps
(pixel spacing / float spacing at the largest coordinate, as log2 -- the
number the precision check of compute_v17_combined.m uses).
As a reference for "invisible", the exact double picture is also compared
with itself moved by 1/256 of a pixel (shift_colours_differ_pct): pixels
near the boundary are chaotic, so even such a shift changes many colours.
Side-by-side crops (3x magnified) are written as build/float_limit/mag_zNN.png.

    python3 tools/float_limit.py [levels] -> results/float_limit_step17.csv
                                             build/float_limit/*.png
"""
import array, csv, math, os, struct, subprocess, sys, zlib
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CX, CY, W0, ITER = -0.7436438870371587, 0.1318259042053120, 0.01, 2000
W, H = 800, 600
OUT = os.path.join(ROOT, "build", "float_limit")

def render(variant, width, pre, dx=0.0):
    subprocess.run([f"bin/render_{variant}", "--center", f"{CX + dx!r},{CY!r}", "--width", repr(width),
                    "--iter", str(ITER), "--out", pre + ".png", "--raw", pre, "--repeat", "2"],
                   cwd=ROOT, check=True, capture_output=True)
    f = array.array("f"); f.frombytes(open(pre + ".f32", "rb").read())
    return f, open(pre + ".rgb", "rb").read()

def magnify(k, a, b, S=3, cw=130, ch=100, x0=335, y0=250):
    """double | float, centre crop, each pixel drawn S x S"""
    out = bytearray()
    for y in range(ch * S):
        yy = y0 + y // S
        for src in (a, b):
            for x in range(cw * S):
                i = (yy * W + x0 + x // S) * 3
                out += src[i:i + 3]
            if src is a: out += bytes([255] * 24)
    w = 2 * cw * S + 8
    raw = b"".join(b"\0" + bytes(out[y * w * 3:(y + 1) * w * 3]) for y in range(ch * S))
    c = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    with open(os.path.join(OUT, f"mag_z{k:02d}.png"), "wb") as fh:
        fh.write(b"\x89PNG\r\n\x1a\n" + c(b"IHDR", struct.pack(">IIBBBBB", w, ch * S, 8, 2, 0, 0, 0))
                 + c(b"IDAT", zlib.compress(raw, 6)) + c(b"IEND", b""))

def margin_bits(width):
    scale = width / W
    m = max(abs(CX) + 0.5 * W * scale, abs(CY) + 0.5 * H * scale)
    ulp = 2.0 ** (math.frexp(m)[1] - 1 - 23)
    return math.log2(scale / ulp)

def main(levels):
    os.makedirs(OUT, exist_ok=True)
    rows = []
    for k in range(levels):
        width = W0 / 2 ** k
        ref, rgb_r = render("v8_threads", width, os.path.join(OUT, f"z{k:02d}_double"))
        flt, rgb_f = render("v13_gpu_f32_block", width, os.path.join(OUT, f"z{k:02d}_float"))
        _, rgb_s = render("v8_threads", width, os.path.join(OUT, f"z{k:02d}_shift"), width / W / 256)
        n = W * H
        sd = sum(1 for i in range(n) if rgb_r[3*i:3*i+3] != rgb_s[3*i:3*i+3])
        magnify(k, rgb_r, rgb_f)
        cd = sum(1 for i in range(n) if rgb_r[3*i:3*i+3] != rgb_f[3*i:3*i+3])
        mean = sum(abs(a - b) for a, b in zip(rgb_r, rgb_f)) / (3 * n)
        big = sum(1 for a, b in zip(ref, flt) if (a < 0) != (b < 0) or abs(a - b) > 1)
        row = dict(zoom=2 ** k, width=f"{width:.4g}", margin_bits=f"{margin_bits(width):.2f}",
                   colours_differ=cd, colours_differ_pct=f"{100 * cd / n:.2f}",
                   mean_rgb_diff=f"{mean:.2f}", iter_diff_gt1=big,
                   shift_colours_differ_pct=f"{100 * sd / n:.2f}")
        rows.append(row); print(row, flush=True)
    with open(os.path.join(ROOT, "results", "float_limit_step17.csv"), "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=list(rows[0].keys())); w.writeheader(); w.writerows(rows)

if __name__ == "__main__":
    main(int(sys.argv[1]) if len(sys.argv) > 1 else 10)
