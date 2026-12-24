#!/bin/bash
# bench_chain.sh - open point 6: step 7's shorter chain in plain C. One
# pixel at a time: plain -O3 C, the shorter chain in C, step 7's
# assembler (straight and tuned). Step 8 (C, NEON, one core) with and
# without the shorter chain. All builds alternate, round by round, 5 runs
# each, appended to results/bench_chain.csv.
#   tools/bench_chain.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_chain.csv
B="v2_O3_generic v15_chain v7_asm1 v7_asm3 v8_block_longchain v8_block"
for b in $B; do make -s bin/bench_$b; done
for r in $(seq 1 $ROUNDS); do
    for b in $B; do bin/bench_$b --runs 5 --csv $CSV --label "chain round$r" > /dev/null; done
    echo "round $r done" >&2
done
