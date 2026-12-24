#!/bin/bash
# bench_rust2.sh - open point 2: the Rust ports against their C
# counterparts (NEON in C). All builds alternate, round by round, 5 runs
# each, appended to results/bench_rust2.csv.
#   tools/bench_rust2.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_rust2.csv
B="v3_neon8 v10_rust_neon8 v8_block v10_rust_block v4_dynamic v10_rust_neon8_threads v8_block_threads v10_rust_block_threads"
for b in $B; do make -s bin/bench_$b; done
for r in $(seq 1 $ROUNDS); do
    for b in $B; do bin/bench_$b --runs 5 --csv $CSV --label "rust2 round$r" > /dev/null; done
    echo "round $r done" >&2
done
