#!/bin/bash
# bench_f32_vecs.sh - open point 3 follow-up: 4 against 6 vectors (16 or
# 24 pixels), blocks of 8, for src/compute_v12_f32_block.c on one core
# and all cores. Checks the pictures against v5_cpu_f32, then times all
# four builds alternating, round by round, 5 runs each.
#   tools/bench_f32_vecs.sh [rounds]
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=results/bench_f32_vecs.csv
D=build/f32vecs
mkdir -p $D
make -s bin/render_v5_cpu_f32 build/bench.o build/render.o build/palette.o build/png_save.o
LIBS="-framework CoreFoundation -framework CoreGraphics -framework ImageIO -lm"
VIEWS="full:-0.75,0.0:3.5:1000 seahorse:-0.743643887037151,0.131825904205330:0.01:2000 deep:-0.7436438870371587,0.1318259042053120:2e-11:6000"
for v in $VIEWS; do
    IFS=: read name c w it <<< "$v"
    bin/render_v5_cpu_f32 --center $c --width $w --iter $it --out $D/ref_$name.png --raw $D/ref_$name > /dev/null
done
B=""
for th in 0 1; do for vecs in 4 6; do
    n=f32b_v${vecs}_k8_t$th
    clang -std=c17 -O3 -I src -DVECS=$vecs -DK=8 -DTHREADS=$th -DVARIANT_NAME="\"$n\"" \
        -c src/compute_v12_f32_block.c -o $D/$n.o
    clang build/bench.o $D/$n.o build/palette.o build/png_save.o -o $D/bench_$n $LIBS
    clang build/render.o $D/$n.o build/palette.o build/png_save.o -o $D/render_$n $LIBS
    for v in $VIEWS; do
        IFS=: read name c w it <<< "$v"
        $D/render_$n --center $c --width $w --iter $it --out $D/t.png --raw $D/t > /dev/null
        cmp -s $D/t.f32 $D/ref_$name.f32 || { echo "$n $name NOT identical"; exit 1; }
    done
    B="$B $n"
done; done
echo "all identical to v5_cpu_f32" >&2
for r in $(seq 1 $ROUNDS); do
    for n in $B; do $D/bench_$n --runs 5 --csv $CSV --label "f32vecs round$r" > /dev/null; done
    echo "round $r done" >&2
done
