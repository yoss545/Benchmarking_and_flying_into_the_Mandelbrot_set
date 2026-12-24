#!/usr/bin/env python3
"""Open point 4: fewer tests on the GPU, timed per call and on the GPU.

    python3 tools/bench_gpu_block.py [rounds] -> results/bench_gpu_block.csv

Wall-clock times of a GPU call include the dispatch and the wait, and the
GPU starts each view at a low clock (bench computes an untimed reference
count between views). So each build runs 15 calls per view with
MANDEL_TIMING=1, and the median of both the wall time and the GPU's own
execution time (command buffer start to end) is recorded. Builds
alternate, round by round. The CPU versions only have wall times.
"""
import csv, os, re, statistics as st, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VIEWS = ["full", "seahorse", "deep"]
RUNS = 15
G = "build/sweepG/bench_"
BUILDS = [("v5_gpu_f32", "bin/bench_v5_gpu_f32"),
          ("gpu_f32_kb2", G + "gpu_f32_kb2"), ("gpu_f32_kb4", G + "gpu_f32_kb4"), ("gpu_f32_kb8", G + "gpu_f32_kb8"),
          ("gpu_f32_kb16", G + "gpu_f32_kb16"), ("gpu_f32_kb32", G + "gpu_f32_kb32"),
          ("v5_gpu_df", "bin/bench_v5_gpu_df"),
          ("gpu_df_kb2", G + "gpu_df_kb2"), ("gpu_df_kb4", G + "gpu_df_kb4"), ("gpu_df_kb8", G + "gpu_df_kb8"),
          ("gpu_df_kb16", G + "gpu_df_kb16"),
          ("v8_threads", "bin/bench_v8_threads"),
          ("v12_f32_block_threads", "bin/bench_v12_f32_block_threads")]


def run(path):
    env = dict(os.environ, MANDEL_TIMING="1")
    p = subprocess.run([path, "--runs", str(RUNS), "--csv", os.devnull],
                       cwd=ROOT, env=env, capture_output=True, text=True, check=True)
    gpu = [float(m) for m in re.findall(r"gpu ([0-9.]+) copy", p.stderr)]
    wall = {}
    for line in p.stdout.splitlines():
        f = line.split()
        if f and f[0] in VIEWS:
            wall[f[0]] = float(f[4])
    out = {}
    for i, v in enumerate(VIEWS):
        g = gpu[i * RUNS:(i + 1) * RUNS]
        out[v] = (wall[v], st.median(g) if g else "")
    return out


def main(rounds, builds=BUILDS, csvname="bench_gpu_block.csv"):
    path = os.path.join(ROOT, "results", csvname)
    new = not os.path.exists(path)
    with open(path, "a", newline="") as fh:
        w = csv.writer(fh)
        if new:
            w.writerow(["variant", "round", "view", "runs", "wall_median_ms", "gpu_median_ms"])
        for r in range(1, rounds + 1):
            for name, exe in builds:
                for v, (wall, gpu) in run(exe).items():
                    w.writerow([name, r, v, RUNS, wall, gpu if gpu == "" else f"{gpu:.3f}"])
            fh.flush()
            print("round", r, "done", file=sys.stderr)


# open point 7: the cheaper double-float addition (DF_SLOPPY), with and
# without fewer tests:  python3 tools/bench_gpu_block.py 5 --sloppy
SLOPPY = [("v5_gpu_df", "bin/bench_v5_gpu_df"),
          ("v13_gpu_df_block", "bin/bench_v13_gpu_df_block"),
          ("v5_gpu_df_sloppy", "bin/bench_v5_gpu_df_sloppy"),
          ("gpu_dfs_kb4", G + "gpu_dfs_kb4"), ("gpu_dfs_kb8", G + "gpu_dfs_kb8"),
          ("gpu_dfs_kb16", G + "gpu_dfs_kb16"),
          ("v8_threads", "bin/bench_v8_threads")]

if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if a != "--sloppy"]
    rounds = int(args[0]) if args else 5
    if "--sloppy" in sys.argv:
        main(rounds, SLOPPY, "bench_gpu_sloppy.csv")
    else:
        main(rounds)
