#!/bin/bash
# Step 19: the baseline in Blood against C and Rust, one core.
#
#   tools/bench_blood.sh [rounds]     -> results/bench_step19.csv
#
# Variants alternate within every round, one program at a time (never in
# parallel, that would spoil the timing). Optimized builds: 3 runs per
# round for full and seahorse, 1 for deep (2 s each). Unoptimized builds:
# round 1 only, 1 run per view.
cd "$(dirname "$0")/.." || exit 1
OUT=results/bench_step19.csv
ROUNDS=${1:-3}
OPT="v2_O3_generic v6_rust_fma_O3 v19_blood_fma v6_c_nofma_O3 v6_rust_O3 v19_blood"
DEV="v0_naive v6_rust_O0 v6_rust_fma_O0 v19_blood_dev v19_blood_fma_dev"
rm -f "$OUT"
for r in $(seq "$ROUNDS"); do
    for v in $OPT; do
        bin/bench_$v --runs 3 --views full,seahorse --csv "$OUT" --label "step19 round$r" >/dev/null
        bin/bench_$v --runs 1 --views deep --csv "$OUT" --label "step19 round$r" >/dev/null
    done
done
for v in $DEV; do
    bin/bench_$v --runs 1 --csv "$OUT" --label "step19 round1" >/dev/null
done
python3 - "$OUT" <<'PY'
import csv, sys, statistics as s
d = {}
for r in csv.DictReader(open(sys.argv[1])):
    d.setdefault(r["variant"], {}).setdefault(r["view"], []).append(float(r["median_ms"]))
print(f"{'variant':20s} {'full':>8s} {'seahorse':>9s} {'deep':>9s}   deep, every round")
for v, m in d.items():
    print(f"{v:20s} {s.median(m['full']):8.1f} {s.median(m['seahorse']):9.1f} "
          f"{s.median(m['deep']):9.1f}   {' '.join(f'{x:.0f}' for x in m['deep'])}")
PY
