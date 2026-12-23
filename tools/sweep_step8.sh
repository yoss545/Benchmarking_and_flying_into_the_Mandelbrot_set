#!/bin/bash
# sweep_step8.sh - step 8 side test: block length K and number of NEON
# vectors VECS for src/compute_v8_block.c (one core). For each setting it
# builds bench and render binaries in build/sweep8/, checks that the three
# views are bit-identical to v0_naive and times them.
#
#   tools/sweep_step8.sh [runs] > results/sweep_step8.csv
set -e
cd "$(dirname "$0")/.."
RUNS=${1:-3}
D=build/sweep8
mkdir -p $D
make -s bin/render_v0_naive build/bench.o build/render.o build/palette.o build/png_save.o
LIBS="-framework CoreFoundation -framework CoreGraphics -framework ImageIO -lm"
VIEWS="full:-0.75,0.0:3.5:1000 seahorse:-0.743643887037151,0.131825904205330:0.01:2000 deep:-0.7436438870371587,0.1318259042053120:2e-11:6000"

for v in $VIEWS; do
    IFS=: read name c w it <<< "$v"
    [ -f $D/ref_$name.f32 ] || bin/render_v0_naive --center $c --width $w --iter $it \
        --out $D/ref_$name.png --raw $D/ref_$name > /dev/null
done

echo "variant,test,vecs,K,identical,full_ms,seahorse_ms,deep_ms"
for spec in ${SPECS:-"c:0" "c:1" "asm:0"}; do
    IFS=: read kind test <<< "$spec"
    for vecs in ${VECS_LIST:-2 4 6 8}; do
        for k in ${K_LIST:-4 8 16 32}; do
            n=${kind}_t${test}_v${vecs}_k$k
            extra=""; obj=""
            case $kind in   # c: all C; asm: bare blocks in assembler;
                            # nobare, nobare_asm: step 3's scheme only (C /
                            # careful block in assembler); asm2: both blocks
                            # in assembler
                asm)        extra="-DASM_BARE"; obj=$D/blk_v$vecs.o ;;
                nobare)     extra="-DNOBARE" ;;
                nobare_asm) extra="-DNOBARE -DASM_CAREFUL"; obj=$D/car.o ;;
                asm2)       extra="-DASM_BARE -DASM_CAREFUL"; obj="$D/blk_v$vecs.o $D/car.o" ;;
            esac
            case $kind in asm|asm2) [ $vecs -gt 7 ] && continue
                clang -DVECS=$vecs -c src/mandel_block_v8.S -o $D/blk_v$vecs.o ;; esac
            case $kind in nobare_asm|asm2) [ $vecs != 4 ] && continue
                clang -c src/mandel_careful_v8.S -o $D/car.o ;; esac
            clang -std=c17 -O3 -I src -DVECS=$vecs -DK=$k -DTEST=$test $extra \
                -DVARIANT_NAME="\"$n\"" -c src/compute_v8_block.c -o $D/$n.o
            clang build/bench.o $D/$n.o $obj build/palette.o build/png_save.o -o $D/bench_$n $LIBS
            clang build/render.o $D/$n.o $obj build/palette.o build/png_save.o -o $D/render_$n $LIBS
            same=yes
            for v in $VIEWS; do
                IFS=: read name c w it <<< "$v"
                $D/render_$n --center $c --width $w --iter $it --out $D/t.png --raw $D/t > /dev/null
                cmp -s $D/t.f32 $D/ref_$name.f32 || same=no
            done
            $D/bench_$n --runs $RUNS --csv $D/t.csv > /dev/null
            echo "$n,$test,$vecs,$k,$same,$(python3 -c "
import csv
r=list(csv.DictReader(open('$D/t.csv')))
print(','.join(x['median_ms'] for x in r))")"
            rm -f $D/t.csv
        done
    done
done
