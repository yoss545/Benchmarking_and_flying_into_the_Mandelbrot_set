#!/usr/bin/env python3
"""Step 5 side test: GPU setup cost and the parts of each GPU call.

    python3 tools/gpu_timing.py [rounds]  -> results/gpu_timing_step5.csv

For each GPU variant, runs bench with MANDEL_TIMING=1 in a fresh process,
once with the shader cache in use ("warm") and once with MANDEL_COLD=1,
which makes the shader source unique so Metal has to compile it ("cold").
Records the setup steps (device + queue, shader compile, pipeline) and,
per view, the first call and the median of the later calls split into
encode, submit+GPU+wait, GPU execution and the copy of the result.
"""
import csv
import os
import re
import statistics as st
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VARIANTS = ["v5_gpu_f32", "v5_gpu_df", "v5_gpu_df_sloppy"]
VIEWS = ["full", "seahorse", "deep"]
RUNS = 10


def run(variant, cold):
    env = dict(os.environ, MANDEL_TIMING="1")
    if cold:
        env["MANDEL_COLD"] = "1"
    p = subprocess.run([f"bin/bench_{variant}", "--runs", str(RUNS), "--csv", os.devnull],
                       cwd=ROOT, env=env, capture_output=True, text=True, check=True)
    setup, calls = None, []
    for line in p.stderr.splitlines():
        nums = [float(x) for x in re.findall(r"(?<![\w.])(\d+\.\d+)", line)]
        if line.startswith("setup_ms"):
            setup = nums[:3]
        elif line.startswith("call_ms"):
            calls.append(nums[:5])
    return setup, calls


def main(rounds):
    rows = []
    for r in range(rounds):
        for v in VARIANTS:
            for cold in (False, True):
                setup, calls = run(v, cold)
                base = dict(variant=v, round=r + 1, shader_cache="cold" if cold else "warm",
                            device_queue_ms=setup[0], compile_ms=setup[1], pipeline_ms=setup[2])
                for i, view in enumerate(VIEWS):
                    c = calls[i * RUNS:(i + 1) * RUNS]
                    later = c[1:]
                    rows.append(dict(base, view=view,
                                     first_call_ms=c[0][4],
                                     encode_ms=st.median(x[0] for x in later),
                                     submit_gpu_wait_ms=st.median(x[1] for x in later),
                                     gpu_exec_ms=st.median(x[2] for x in later),
                                     copy_ms=st.median(x[3] for x in later),
                                     call_ms=st.median(x[4] for x in later)))
                print(v, "cold" if cold else "warm", "setup", setup)
    out = os.path.join(ROOT, "results", "gpu_timing_step5.csv")
    with open(out, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)
    print("wrote", out)


if __name__ == "__main__":
    main(int(sys.argv[1]) if len(sys.argv) > 1 else 3)
