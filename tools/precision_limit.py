#!/usr/bin/env python3
"""Performance baseline: where do double and the GPU's two floats visibly
break down?

Zooms into the deep view's centre in factors of 2, with the viewer's
automatic iteration limit, and compares with a double-double reference
(bin/render_ref_dd, about 106 bits):
  - double: step 8 on all cores (bin/render_v8_threads, identical to the
    baseline),
  - two floats: the GPU kernel the hybrid uses (bin/render_v16_gpu_df_sloppy_block),
  - as the yardstick for "invisible": the reference itself moved by 1/256
    of a pixel.
margin_bits = log2(pixel spacing / double's spacing at the largest
coordinate of the view), the number the viewer's checks use.
Side-by-side crops (reference | double | two floats, 3x magnified) go to
build/precision_limit/mag_NN.png.

    python3 tools/precision_limit.py [levels] [size] [first level]
        -> results/precision_limit.csv (or precision_limit_<size>.csv)
"""
import array, csv, math, os, struct, subprocess, sys, zlib
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CX, CY, W0 = -0.7436438870371587, 0.1318259042053120, 2e-9
OUT = os.path.join(ROOT, "build", "precision_limit")

def auto_maxiter(width, w):           # palette.c auto_maxiter
    zoom = max((3.5 / w) / (width / w), 1.0)
    z = math.log10(zoom)
    return min(int(256 + 200 * z + 40 * z * z), 100000)

def margin_bits(width, W, H, bits=53):
    scale = width / W
    m = max(abs(CX) + 0.5 * W * scale, abs(CY) + 0.5 * H * scale)
    return math.log2(scale / 2.0 ** (math.frexp(m)[1] - bits))

def render(variant, width, it, size, pre, env=None):
    e = dict(os.environ); e.update(env or {})
    subprocess.run([f"bin/render_{variant}", "--size", size, "--center", f"{CX!r},{CY!r}",
                    "--width", repr(width), "--iter", str(it), "--out", pre + ".png",
                    "--raw", pre, "--repeat", "2"], cwd=ROOT, check=True, capture_output=True, env=e)
    return open(pre + ".rgb", "rb").read()

def cmp(a, b, n):
    d = sum(1 for i in range(n) if a[3*i:3*i+3] != b[3*i:3*i+3])
    return 100.0 * d / n, sum(abs(x - y) for x, y in zip(a, b)) / (3 * n)

def magnify(path, pics, W, S=3, cw=110, ch=90):
    x0, y0 = W // 2 - cw // 2, len(pics[0]) // (3 * W) // 2 - ch // 2
    rows = []
    for y in range(ch * S):
        yy = y0 + y // S
        r = bytearray()
        for k, p in enumerate(pics):
            for x in range(cw * S):
                i = (yy * W + x0 + x // S) * 3
                r += p[i:i + 3]
            if k < len(pics) - 1: r += bytes([255] * 24)
        rows.append(bytes(r))
    w = len(rows[0]) // 3
    raw = b"".join(b"\0" + r for r in rows)
    c = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    with open(path, "wb") as fh:
        fh.write(b"\x89PNG\r\n\x1a\n" + c(b"IHDR", struct.pack(">IIBBBBB", w, len(rows), 8, 2, 0, 0, 0))
                 + c(b"IDAT", zlib.compress(raw, 6)) + c(b"IEND", b""))

def main(levels, size, first=0):
    W, H = map(int, size.split("x"))
    n = W * H
    os.makedirs(OUT, exist_ok=True)
    out = []
    for k in range(first, levels):
        width = W0 / 2 ** k
        it = auto_maxiter(width, W)
        p = lambda v: os.path.join(OUT, f"{size}_{k:02d}_{v}")
        ref = render("ref_dd", width, it, size, p("ref"))
        sh = render("ref_dd", width, it, size, p("shift"), {"MANDEL_REF_SHIFT": str(1 / 256)})
        dbl = render("v8_threads", width, it, size, p("double"))
        df = render("v16_gpu_df_sloppy_block", width, it, size, p("df"))
        magnify(os.path.join(OUT, f"mag_{size}_{k:02d}.png"), [ref, dbl, df], W)
        s, d, f = cmp(ref, sh, n), cmp(ref, dbl, n), cmp(ref, df, n)
        row = dict(size=size, level=k, width=f"{width:.4g}", maxiter=it,
                   margin_bits=f"{margin_bits(width, W, H):.2f}",
                   shift_differ_pct=f"{s[0]:.2f}", shift_mean_rgb=f"{s[1]:.2f}",
                   double_differ_pct=f"{d[0]:.2f}", double_mean_rgb=f"{d[1]:.2f}",
                   twofloat_differ_pct=f"{f[0]:.2f}", twofloat_mean_rgb=f"{f[1]:.2f}")
        out.append(row); print(row, flush=True)
    name = "precision_limit.csv" if size == "800x600" else f"precision_limit_{size}.csv"
    with open(os.path.join(ROOT, "results", name), "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=list(out[0].keys())); w.writeheader(); w.writerows(out)

if __name__ == "__main__":
    main(int(sys.argv[1]) if len(sys.argv) > 1 else 18, sys.argv[2] if len(sys.argv) > 2 else "800x600",
         int(sys.argv[3]) if len(sys.argv) > 3 else 0)
