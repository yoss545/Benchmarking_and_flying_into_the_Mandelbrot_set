#!/bin/bash
# bench_f32_block.sh - open point 3: step 8's method in float against
# step 8 in double and step 5's float CPU version, one core and all
# cores. All builds alternate, round by round, 5 runs each, appended to
# results/bench_f32_block.csv.
#   tools/bench_f32_block.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_f32_block.csv
for b in v8_asm v8_threads v5_cpu_f32 v12_f32_block v12_f32_block_threads; do make -s bin/bench_$b; done
RUNS=(  # "binary|environment|label suffix"
  "v8_asm||1core"
  "v5_cpu_f32|MANDEL_THREADS=1|1core"
  "v12_f32_block||1core"
  "v8_threads||allcores"
  "v5_cpu_f32||allcores"
  "v12_f32_block_threads||allcores"
)
for r in $(seq 1 $ROUNDS); do
    for spec in "${RUNS[@]}"; do
        IFS='|' read b envs suffix <<< "$spec"
        env $envs bin/bench_$b --runs 5 --csv $CSV --label "f32block round$r $suffix" > /dev/null
    done
    echo "round $r done" >&2
done
