#!/bin/bash
# bench_int.sh - step 18: the inner loop in integers (fixed point) against
# float (step 12) and double (step 8, C and assembler), one core and all
# cores. All builds alternate, round by round, 5 runs each, appended to
# results/bench_int.csv. Wall times of every run are in the CSV.
#   tools/bench_int.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_int.csv
for b in v12_f32_block v12_f32_block_threads v8_block v8_asm v8_threads \
         v18_fix32 v18_fix32_threads v18_fix64 v18_fix64_threads; do make -s bin/bench_$b; done
RUNS=(  # "binary|label suffix"
  "v12_f32_block|1core"
  "v18_fix32|1core"
  "v8_block|1core"
  "v8_asm|1core"
  "v18_fix64|1core"
  "v12_f32_block_threads|allcores"
  "v18_fix32_threads|allcores"
  "v8_threads|allcores"
  "v18_fix64_threads|allcores"
)
for r in $(seq 1 $ROUNDS); do
    for spec in "${RUNS[@]}"; do
        IFS='|' read b suffix <<< "$spec"
        bin/bench_$b --runs 5 --csv $CSV --label "int round$r $suffix" > /dev/null
    done
    echo "round $r done" >&2
done
