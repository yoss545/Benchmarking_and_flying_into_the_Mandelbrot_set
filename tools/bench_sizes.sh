#!/bin/bash
# bench_sizes.sh - performance baseline: whole time per picture (start of
# the calculation to the finished RGB picture) at every 4:3 size, for the
# exact picture and the viewer's quick one, against step 8 with colouring
# on one core and (at 800x600 only, it takes minutes) the baseline. The
# builds alternate round by round; 5 runs each, appended to
# results/bench_sizes.csv (label: "<mode> round<r>").
#   tools/bench_sizes.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_sizes.csv
SIZES="800x600 1024x768 1280x960 1600x1200 2048x1536"
for b in v0_naive v8_threads perf_baseline; do make -s bin/total_$b; done
for r in $(seq 1 $ROUNDS); do
    for s in $SIZES; do
        bin/total_v8_threads    --size $s --runs 5 --csv $CSV --label "exact round$r" > /dev/null
        bin/total_perf_baseline --size $s --runs 5 --csv $CSV --label "exact round$r" > /dev/null
        bin/total_perf_baseline --size $s --runs 5 --csv $CSV --label "fast round$r" --fast > /dev/null
    done
    echo "round $r done" >&2
done
bin/total_v0_naive --size 800x600 --runs 3 --csv $CSV --label "exact" > /dev/null
