#!/usr/bin/env python3
"""Step 17 experiment: rows of the GPU (two floats) and of the CPU (double)
in one picture. Renders the hybrid build several times (each time the
fifth of 5 calls, as in the benchmark) with MANDEL_ROWMAP
(which rows the GPU computed) and compares with the baseline:

  - share of rows done by the GPU;
  - differing colours in GPU rows and in CPU rows (CPU rows must be 0);
  - seams: mean absolute RGB difference between neighbouring rows, at
    boundaries between a GPU and a CPU row against inside one kind, in the
    hybrid picture and, as a reference, at the same row pairs of the
    baseline picture. A visible seam would make the boundary value of the
    hybrid picture clearly larger than the baseline's.

    python3 tools/seams.py [repeats] -> results/seams_step17.csv
"""
import array, csv, os, subprocess, sys, tempfile
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VIEWS = [("seahorse", "-0.743643887037151,0.131825904205330", "0.01", "2000"),
         ("deep", "-0.7436438870371587,0.1318259042053120", "2e-11", "6000")]
W, H = 800, 600

def render(variant, view, tmp, rowmap=None):
    name, c, w, it = view
    pre = os.path.join(tmp, variant + name)
    env = dict(os.environ)
    if rowmap: env["MANDEL_ROWMAP"] = rowmap
    subprocess.run([f"bin/render_{variant}", "--center", c, "--width", w, "--iter", it,
                    "--out", pre + ".png", "--raw", pre, "--repeat", "5"], cwd=ROOT, env=env, check=True,
                   capture_output=True)
    return open(pre + ".rgb", "rb").read()

def rowdiff(rgb, y):        # mean |RGB difference| between rows y and y+1
    a, b = rgb[3 * W * y:3 * W * (y + 1)], rgb[3 * W * (y + 1):3 * W * (y + 2)]
    return sum(abs(p - q) for p, q in zip(a, b)) / len(a)

def main(reps):
    out = []
    with tempfile.TemporaryDirectory() as tmp:
        for view in VIEWS:
            base = render("v0_naive", view, tmp)
            bd = [rowdiff(base, y) for y in range(H - 1)]
            for rep in range(reps):
                rm = os.path.join(tmp, "rowmap")
                hy = render("v17_hybrid", view, tmp, rm)
                gpu = open(rm, "rb").read()
                hd = [rowdiff(hy, y) for y in range(H - 1)]
                diff_g = diff_c = 0
                for y in range(H):
                    d = sum(1 for x in range(W) if hy[3*(y*W+x):3*(y*W+x)+3] != base[3*(y*W+x):3*(y*W+x)+3])
                    if gpu[y]: diff_g += d
                    else: diff_c += d
                bnd = [y for y in range(H - 1) if gpu[y] != gpu[y + 1]]
                ins = [y for y in range(H - 1) if gpu[y] == gpu[y + 1]]
                m = lambda v, idx: sum(v[i] for i in idx) / len(idx) if idx else 0.0
                row = dict(view=view[0], repeat=rep + 1, gpu_rows=sum(gpu), cpu_rows=H - sum(gpu),
                           boundaries=len(bnd), colours_differ_gpu_rows=diff_g,
                           colours_differ_cpu_rows=diff_c,
                           hybrid_rowdiff_at_boundaries=f"{m(hd, bnd):.3f}",
                           hybrid_rowdiff_inside=f"{m(hd, ins):.3f}",
                           baseline_rowdiff_at_same_boundaries=f"{m(bd, bnd):.3f}",
                           baseline_rowdiff_inside=f"{m(bd, ins):.3f}")
                out.append(row)
                print(row)
    with open(os.path.join(ROOT, "results", "seams_step17.csv"), "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=list(out[0].keys()))
        w.writeheader(); w.writerows(out)

if __name__ == "__main__":
    main(int(sys.argv[1]) if len(sys.argv) > 1 else 3)
