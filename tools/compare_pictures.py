#!/usr/bin/env python3
"""Check whether variants draw exactly the same pictures as a reference.

    python3 tools/compare_pictures.py v0_naive v0_O3 v2_fastmath ...

Renders the three benchmark views (800x600, same maxiter as bench) with
bin/render_<variant> --raw and compares every pixel with the first
variant: the smooth iteration value (float32) and the 24-bit colour.
Writes results/pictures.csv and prints a table.

    --save DIR   also keep the PNGs of the variants given with --keep
    --keep a,b   (default: none) in DIR as <variant>_<view>.png
    --append     keep the rows already in results/pictures.csv and only
                 replace those for the same variant, reference and view
    --repeat n   render the variants (not the reference) n times and keep
                 the last picture (for builds whose first call differs)
    --size WxH   picture size (default 800x600, same view widths); other
                 sizes write results/pictures_<WxH>.csv

For pictures that are not identical it also reports how much the
smooth iteration value differs: median and 99th percentile over the
pixels that are outside the set in both pictures, and how many pixels
differ by more than one iteration (a visible colour step).
"""
import array
import csv
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VIEWS = [("full", "-0.75,0.0", "3.5", "1000"),
         ("seahorse", "-0.743643887037151,0.131825904205330", "0.01", "2000"),
         ("deep", "-0.7436438870371587,0.1318259042053120", "2e-11", "6000")]


REPEAT = 1
SIZE = "800x600"


def render(variant, view, tmp, repeat=1):
    name, center, width, it = view
    prefix = os.path.join(tmp, f"{variant}_{name}")
    subprocess.run([f"bin/render_{variant}", "--size", SIZE, "--center", center, "--width", width,
                    "--iter", it, "--out", prefix + ".png", "--raw", prefix,
                    "--repeat", str(repeat)],
                   cwd=ROOT, check=True, capture_output=True)
    f = array.array("f")
    with open(prefix + ".f32", "rb") as fh:
        f.frombytes(fh.read())
    with open(prefix + ".rgb", "rb") as fh:
        rgb = fh.read()
    return f, rgb


def main(variants, save=None, keep=(), append=False):
    ref = variants[0]
    rows = []
    with tempfile.TemporaryDirectory() as tmp:
        for view in VIEWS:
            rf, rrgb = render(ref, view, tmp)
            n = len(rf)
            if save and ref in keep:
                shutil.copy(os.path.join(tmp, f"{ref}_{view[0]}.png"),
                            os.path.join(save, f"{ref}_{view[0]}.png"))
            for v in variants[1:]:
                f, rgb = render(v, view, tmp, REPEAT)
                if save and v in keep:
                    shutil.copy(os.path.join(tmp, f"{v}_{view[0]}.png"),
                                os.path.join(save, f"{v}_{view[0]}.png"))
                diff_val = sum(1 for a, b in zip(rf, f) if a != b)
                d = sorted(abs(a - b) for a, b in zip(rf, f) if a >= 0 and b >= 0)
                med_d = d[len(d) // 2] if d else 0.0
                p99_d = d[min(len(d) - 1, int(len(d) * 0.99))] if d else 0.0
                over1 = sum(1 for x in d if x > 1.0)
                diff_inside = sum(1 for a, b in zip(rf, f) if (a < 0) != (b < 0))
                max_d = max((abs(a - b) for a, b in zip(rf, f) if a >= 0 and b >= 0), default=0.0)
                diff_rgb = sum(1 for i in range(n) if rrgb[3 * i:3 * i + 3] != rgb[3 * i:3 * i + 3])
                rows.append(dict(variant=v, reference=ref, view=view[0], pixels=n,
                                 value_diff=diff_val, inside_outside_diff=diff_inside,
                                 max_value_diff=f"{max_d:.3g}", colour_diff=diff_rgb,
                                 median_value_diff=f"{med_d:.3g}", p99_value_diff=f"{p99_d:.3g}",
                                 diff_over_1_iter=over1))
                print(f"{v:18s} {view[0]:9s} values differ: {diff_val:7d}  inside/outside: "
                      f"{diff_inside:6d}  max diff {max_d:.3g}  median {med_d:.3g}  p99 {p99_d:.3g}  "
                      f">1 iter: {over1:6d}  colours differ: {diff_rgb:7d}")
    out = os.path.join(ROOT, "results", "pictures.csv" if SIZE == "800x600"
                       else f"pictures_{SIZE}.csv")
    if append and os.path.exists(out):
        new = {(r["variant"], r["reference"], r["view"]) for r in rows}
        with open(out, newline="") as fh:
            old = [r for r in csv.DictReader(fh)
                   if (r["variant"], r["reference"], r["view"]) not in new]
        rows = old + rows
    with open(out, "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)
    print("wrote", out)


if __name__ == "__main__":
    args, save, keep = sys.argv[1:], None, ()
    if "--save" in args:
        i = args.index("--save"); save = args[i + 1]; del args[i:i + 2]
        os.makedirs(save, exist_ok=True)
    if "--keep" in args:
        i = args.index("--keep"); keep = args[i + 1].split(","); del args[i:i + 2]
    if "--size" in args:
        i = args.index("--size"); SIZE = args[i + 1]; del args[i:i + 2]
    if "--repeat" in args:
        i = args.index("--repeat"); REPEAT = int(args[i + 1]); del args[i:i + 2]
    append = "--append" in args
    if append:
        args.remove("--append")
    main(args, save, keep, append)
