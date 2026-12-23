#!/usr/bin/env python3
"""Check whether variants draw exactly the same pictures as a reference.

    python3 tools/compare_pictures.py v0_naive v0_O3 v2_fastmath ...

Renders the three benchmark views (800x600, same maxiter as bench) with
bin/render_<variant> --raw and compares every pixel with the first
variant: the smooth iteration value (float32) and the 24-bit colour.
Writes results/pictures.csv and prints a table.
"""
import array
import csv
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VIEWS = [("full", "-0.75,0.0", "3.5", "1000"),
         ("seahorse", "-0.743643887037151,0.131825904205330", "0.01", "2000"),
         ("deep", "-0.7436438870371587,0.1318259042053120", "2e-11", "6000")]


def render(variant, view, tmp):
    name, center, width, it = view
    prefix = os.path.join(tmp, f"{variant}_{name}")
    subprocess.run([f"bin/render_{variant}", "--center", center, "--width", width,
                    "--iter", it, "--out", prefix + ".png", "--raw", prefix],
                   cwd=ROOT, check=True, capture_output=True)
    f = array.array("f")
    with open(prefix + ".f32", "rb") as fh:
        f.frombytes(fh.read())
    with open(prefix + ".rgb", "rb") as fh:
        rgb = fh.read()
    return f, rgb


def main(variants):
    ref = variants[0]
    rows = []
    with tempfile.TemporaryDirectory() as tmp:
        for view in VIEWS:
            rf, rrgb = render(ref, view, tmp)
            n = len(rf)
            for v in variants[1:]:
                f, rgb = render(v, view, tmp)
                diff_val = sum(1 for a, b in zip(rf, f) if a != b)
                diff_inside = sum(1 for a, b in zip(rf, f) if (a < 0) != (b < 0))
                max_d = max((abs(a - b) for a, b in zip(rf, f) if a >= 0 and b >= 0), default=0.0)
                diff_rgb = sum(1 for i in range(n) if rrgb[3 * i:3 * i + 3] != rgb[3 * i:3 * i + 3])
                rows.append(dict(variant=v, reference=ref, view=view[0], pixels=n,
                                 value_diff=diff_val, inside_outside_diff=diff_inside,
                                 max_value_diff=f"{max_d:.3g}", colour_diff=diff_rgb))
                print(f"{v:16s} {view[0]:9s} values differ: {diff_val:7d}  inside/outside: "
                      f"{diff_inside:5d}  max diff {max_d:.3g}  colours differ: {diff_rgb:7d}")
    out = os.path.join(ROOT, "results", "pictures.csv")
    with open(out, "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)
    print("wrote", out)


if __name__ == "__main__":
    main(sys.argv[1:])
