#!/bin/bash
# bench_total.sh - step 17: wall time from the start of the calculation to
# the finished RGB picture (bin/total_<variant>, src/bench_total.c), for the
# baseline, the previous best versions (with the colouring on one core, as
# it was) and the combinations of step 17. All builds alternate, round by
# round, 5 runs each, appended to results/bench_total.csv.
#   tools/bench_total.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_total.csv
B="v0_naive v8_threads v12_f32_block_threads v13_gpu_f32_block v16_gpu_df_sloppy_block v17_final v17_preview v17_preview8 v17_preview_cpucol v17_hybrid"
for b in $B; do make -s bin/total_$b; done
for r in $(seq 1 $ROUNDS); do
    for b in $B; do bin/total_$b --runs 5 --csv $CSV --label "total round$r" > /dev/null; done
    echo "round $r done" >&2
done
