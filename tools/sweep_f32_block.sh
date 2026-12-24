#!/bin/bash
# sweep_f32_block.sh - open point 3: block length K and number of NEON
# vectors VECS for src/compute_v12_f32_block.c (one core). Checks that
# every setting draws exactly v5_cpu_f32's pictures and times it.
#   tools/sweep_f32_block.sh [runs] > results/sweep_f32_block.csv
set -e
cd "$(dirname "$0")/.."
RUNS=${1:-5}
D=build/sweepF
mkdir -p $D
make -s bin/render_v5_cpu_f32 build/bench.o build/render.o build/palette.o build/png_save.o
LIBS="-framework CoreFoundation -framework CoreGraphics -framework ImageIO -lm"
VIEWS="full:-0.75,0.0:3.5:1000 seahorse:-0.743643887037151,0.131825904205330:0.01:2000 deep:-0.7436438870371587,0.1318259042053120:2e-11:6000"
for v in $VIEWS; do
    IFS=: read name c w it <<< "$v"
    bin/render_v5_cpu_f32 --center $c --width $w --iter $it --out $D/ref_$name.png --raw $D/ref_$name > /dev/null
done
echo "variant,vecs,K,identical_to_v5_cpu_f32,full_ms,seahorse_ms,deep_ms"
for vecs in ${VECS_LIST:-2 4 6 8}; do
    for k in ${K_LIST:-4 8 16 32}; do
        n=f32b_v${vecs}_k$k
        clang -std=c17 -O3 -I src -DVECS=$vecs -DK=$k -DVARIANT_NAME="\"$n\"" \
            -c src/compute_v12_f32_block.c -o $D/$n.o
        clang build/bench.o $D/$n.o build/palette.o build/png_save.o -o $D/bench_$n $LIBS
        clang build/render.o $D/$n.o build/palette.o build/png_save.o -o $D/render_$n $LIBS
        same=yes
        for v in $VIEWS; do
            IFS=: read name c w it <<< "$v"
            $D/render_$n --center $c --width $w --iter $it --out $D/t.png --raw $D/t > /dev/null
            cmp -s $D/t.f32 $D/ref_$name.f32 || same=no
        done
        $D/bench_$n --runs $RUNS --csv $D/t.csv > /dev/null
        echo "$n,$vecs,$k,$same,$(python3 -c "
import csv
r=list(csv.DictReader(open('$D/t.csv')))
print(','.join(x['median_ms'] for x in r))")"
        rm -f $D/t.csv
    done
done
