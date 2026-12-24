#!/bin/bash
# sweep_gpu_block.sh - open point 4: block length KB of the GPU kernels
# with bare blocks (src/compute_v5_metal.m -DKB=n), float and double-float.
# Checks that every setting draws exactly step 5's GPU pictures, then
# times all settings alternating, round by round, 5 runs each.
#   tools/sweep_gpu_block.sh [rounds] > results/sweep_gpu_block.csv (log)
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-3}
CSV=${CSV:-results/sweep_gpu_block.csv}
D=build/sweepG
mkdir -p $D
make -s bin/render_v5_gpu_f32 bin/render_v5_gpu_df build/bench.o build/render.o build/palette.o build/png_save.o
LIBS="-framework CoreFoundation -framework CoreGraphics -framework ImageIO -framework Metal -framework Foundation -lm"
VIEWS="full:-0.75,0.0:3.5:1000 seahorse:-0.743643887037151,0.131825904205330:0.01:2000 deep:-0.7436438870371587,0.1318259042053120:2e-11:6000"
for p in f32 df; do for v in $VIEWS; do
    IFS=: read name c w it <<< "$v"
    bin/render_v5_gpu_$p --center $c --width $w --iter $it --out $D/ref_${p}_$name.png --raw $D/ref_${p}_$name > /dev/null
done; done
B=""
for p in f32 df; do
    case $p in f32) prec=1 ;; df) prec=2 ;; esac
    for kb in ${KB_LIST:-4 8 16 32 64}; do
        n=gpu_${p}_kb$kb
        clang -std=c17 -O2 -fobjc-arc -I src -DPREC=$prec -DKB=$kb -DVARIANT_NAME="\"$n\"" \
            -c src/compute_v5_metal.m -o $D/$n.o
        clang build/bench.o $D/$n.o build/palette.o build/png_save.o -o $D/bench_$n $LIBS
        clang build/render.o $D/$n.o build/palette.o build/png_save.o -o $D/render_$n $LIBS
        for v in $VIEWS; do
            IFS=: read name c w it <<< "$v"
            $D/render_$n --center $c --width $w --iter $it --out $D/t.png --raw $D/t > /dev/null
            cmp -s $D/t.f32 $D/ref_${p}_$name.f32 || echo "$n $name NOT identical to v5_gpu_$p" >&2
        done
        B="$B $n"
    done
done
for r in $(seq 1 $ROUNDS); do
    for n in $B; do $D/bench_$n --runs 5 --csv $CSV --label "gpublock round$r" > /dev/null; done
    echo "round $r done" >&2
done
