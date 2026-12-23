#!/usr/bin/env python3
"""Draw where a variant's picture differs from a reference.

    python3 tools/diff_map.py REF VARIANT VIEW OUT.png

Renders VIEW (full, seahorse, deep) with both variants, then writes a
PNG: the reference picture dimmed to grey, with every pixel in red where
the smooth iteration value differs by more than one iteration or where
one picture says inside and the other outside.
"""
import array
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from compare_pictures import VIEWS, render  # noqa: E402


def main(ref, var, view_name, out):
    view = next(v for v in VIEWS if v[0] == view_name)
    with tempfile.TemporaryDirectory() as tmp:
        rf, rrgb = render(ref, view, tmp)
        f, _ = render(var, view, tmp)
        w, h = 800, 600
        img = bytearray(w * h * 3)
        bad = 0
        for i in range(w * h):
            a, b = rf[i], f[i]
            differ = (a < 0) != (b < 0) or (a >= 0 and abs(a - b) > 1.0)
            if differ:
                img[3 * i:3 * i + 3] = b"\xff\x20\x20"
                bad += 1
            else:
                g = (rrgb[3 * i] + rrgb[3 * i + 1] + rrgb[3 * i + 2]) // 9
                img[3 * i:3 * i + 3] = bytes((g, g, g))
        ppm = os.path.join(tmp, "d.ppm")
        with open(ppm, "wb") as fh:
            fh.write(b"P6 %d %d 255\n" % (w, h) + bytes(img))
        subprocess.run(["sips", "-s", "format", "png", ppm, "--out", out],
                       check=True, capture_output=True)
    print(f"{var} vs {ref} {view_name}: {bad} pixels differ by more than 1 iteration -> {out}")


if __name__ == "__main__":
    main(*sys.argv[1:5])
