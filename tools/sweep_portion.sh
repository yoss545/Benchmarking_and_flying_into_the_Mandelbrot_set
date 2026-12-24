#!/bin/bash
# sweep_portion.sh - open point 1: best portion size for all cores.
# Rows are handed out on demand from a shared counter (v4_dynamic, step
# 2.4, and v8_threads, step 8). This builds both with several portion
# sizes: whole rows (CHUNK) and pieces of a row (CHUNK_PX pixels), checks
# that every build gives the baseline picture in all three views, then
# times all builds alternating, round by round, 5 runs each.
#
#   SIZES="r1 r2 p400" tools/sweep_portion.sh [rounds] [csv]
#   rN = N rows per portion, pN = N pixels per portion
set -e
cd "$(dirname "$0")/.."
ROUNDS=${1:-5}
CSV=${2:-results/sweep_portion.csv}
SIZES=${SIZES:-"r1 r2 r4 r8 r16 r32 r64 p400 p200 p100"}
D=build/sweepP
mkdir -p $D
make -s bin/render_v0_naive build/bench.o build/render.o build/palette.o \
        build/png_save.o build/mandel_block_v8.o
LIBS="-framework CoreFoundation -framework CoreGraphics -framework ImageIO -lm"
VIEWS="full:-0.75,0.0:3.5:1000 seahorse:-0.743643887037151,0.131825904205330:0.01:2000 deep:-0.7436438870371587,0.1318259042053120:2e-11:6000"
for v in $VIEWS; do
    IFS=: read name c w it <<< "$v"
    [ -f $D/ref_$name.f32 ] || bin/render_v0_naive --center $c --width $w --iter $it \
        --out $D/ref_$name.png --raw $D/ref_$name > /dev/null
done

BUILDS=()
for kind in v4 v8; do
    for s in $SIZES; do
        case $s in r*) f="-DCHUNK=${s#r}" ;; p*) f="-DCHUNK_PX=${s#p}" ;; esac
        n=${kind}_$s
        case $kind in
            v4) src=src/compute_v4_threads.c; flags="-O3 -DSPLIT=2"; obj="" ;;
            v8) src=src/compute_v8_block.c; flags="-O3 -DVECS=6 -DK=8 -DASM_BARE -DTHREADS=1"
                obj=build/mandel_block_v8.o ;;
        esac
        clang -std=c17 -I src $flags $f -DVARIANT_NAME="\"$n\"" -c $src -o $D/$n.o
        clang build/bench.o $D/$n.o $obj build/palette.o build/png_save.o -o $D/bench_$n $LIBS
        clang build/render.o $D/$n.o $obj build/palette.o build/png_save.o -o $D/render_$n $LIBS
        for v in $VIEWS; do
            IFS=: read name c w it <<< "$v"
            $D/render_$n --center $c --width $w --iter $it --out $D/t.png --raw $D/t > /dev/null
            cmp -s $D/t.f32 $D/ref_$name.f32 || { echo "$n $name NOT identical"; exit 1; }
        done
        BUILDS+=($n)
    done
done
echo "all ${#BUILDS[@]} builds identical to v0_naive in all views" >&2

for r in $(seq 1 $ROUNDS); do
    for n in "${BUILDS[@]}"; do
        $D/bench_$n --runs 5 --csv $CSV --label "portion round$r" > /dev/null
    done
    echo "round $r done" >&2
done
