#!/bin/bash
# bench_step9.sh - step 9 timing session: all builds alternate, round by
# round, 5 runs each, appended to results/bench_step9.csv. The label says
# the round and, for the thread variants, the thread setting.
#   tools/bench_step9.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_step9.csv
make -s bin/bench_v0_naive bin/bench_v2_O3_generic bin/bench_v8_asm bin/bench_v8_threads \
        bin/bench_v9_sme bin/bench_v9_sme_threads bin/bench_v9_mix
# "binary|environment|label suffix"
RUNS=(
  "v0_naive||"
  "v2_O3_generic||"
  "v8_asm||"
  "v8_threads||"
  "v9_sme||"
  "v9_sme_threads|MANDEL_THREADS=1|t1"
  "v9_sme_threads|MANDEL_THREADS=2|t2"
  "v9_sme_threads|MANDEL_THREADS=4|t4"
  "v9_sme_threads||t10"
  "v9_mix||sme1+neon9"
  "v9_mix|MANDEL_SME_THREADS=2|sme2+neon8"
  "v9_mix|MANDEL_SME_QOS=E|sme1E+neon9"
  "v9_mix|MANDEL_THREADS=11|sme1+neon10"
)
for r in $(seq 1 $ROUNDS); do
    for spec in "${RUNS[@]}"; do
        IFS='|' read b envs suffix <<< "$spec"
        env $envs bin/bench_$b --runs 5 --csv $CSV --label "step9 round$r $suffix" | tail -3
    done
done
