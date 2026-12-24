#!/bin/bash
# bench_sme_f32.sh - open point 5: the matrix unit in float (v14) against
# step 9 in double and step 12's float NEON version, on one thread, on all
# threads and as a mix (1 SME thread, the others NEON). All builds
# alternate, round by round, 5 runs each, wall times, appended to
# results/bench_sme_f32.csv.
#   tools/bench_sme_f32.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_sme_f32.csv
B="v9_sme v12_f32_block v14_sme_f32 v9_sme_threads v12_f32_block_threads v14_sme_f32_threads v9_mix v14_mix"
for b in $B; do make -s bin/bench_$b; done
for r in $(seq 1 $ROUNDS); do
    for b in $B; do bin/bench_$b --runs 5 --csv $CSV --label "smef32 round$r" > /dev/null; done
    echo "round $r done" >&2
done
