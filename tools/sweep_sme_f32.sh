#!/bin/bash
# sweep_sme_f32.sh - open point 5: number of 64-lane groups (GROUPS), block
# length (KB) and blocks per call (MAXB) for src/compute_v14_sme_f32.c, one
# thread. Checks that every setting draws exactly step 12's float pictures
# (v12_f32_block) and times it.
#   tools/sweep_sme_f32.sh [runs] > results/sweep_sme_f32.csv
set -e
cd "$(dirname "$0")/.."
RUNS=${1:-5}
D=build/sweep14
mkdir -p $D
make -s bin/render_v12_f32_block build/bench.o build/render.o build/palette.o build/png_save.o \
     build/mandel_sme_v14.o
LIBS="-framework CoreFoundation -framework CoreGraphics -framework ImageIO -lm"
OBJ="build/mandel_sme_v14.o build/palette.o build/png_save.o"
VIEWS="full:-0.75,0.0:3.5:1000 seahorse:-0.743643887037151,0.131825904205330:0.01:2000 deep:-0.7436438870371587,0.1318259042053120:2e-11:6000"
for v in $VIEWS; do
    IFS=: read name c w it <<< "$v"
    bin/render_v12_f32_block --center $c --width $w --iter $it --out $D/ref_$name.png --raw $D/ref_$name > /dev/null
done
echo "groups,lanes,KB,MAXB,identical_to_v12_f32_block,full_ms,seahorse_ms,deep_ms"
for g in ${G_LIST:-1 2 3 4}; do
    for k in ${K_LIST:-8 16 32}; do
        for m in ${M_LIST:-4 8 16 32}; do
            n=g${g}_k${k}_m$m
            clang -std=c17 -O3 -I src -DGROUPS=$g -DKB=$k -DMAXB=$m -DVARIANT_NAME="\"v14_$n\"" \
                -c src/compute_v14_sme_f32.c -o $D/$n.o
            clang build/bench.o $D/$n.o $OBJ -o $D/bench_$n $LIBS
            clang build/render.o $D/$n.o $OBJ -o $D/render_$n $LIBS
            same=yes
            for v in $VIEWS; do
                IFS=: read name c w it <<< "$v"
                $D/render_$n --center $c --width $w --iter $it --out $D/t.png --raw $D/t > /dev/null
                cmp -s $D/t.f32 $D/ref_$name.f32 || same=no
            done
            $D/bench_$n --runs $RUNS --csv $D/t.csv > /dev/null
            echo "$g,$((64 * g)),$k,$m,$same,$(python3 -c "
import csv
r=list(csv.DictReader(open('$D/t.csv')))
print(','.join(x['median_ms'] for x in r))")"
            rm -f $D/t.csv
        done
    done
done
