#!/bin/bash
# sweep_step9.sh - step 9 side test: number of 32-lane groups (GROUPS),
# block length (KB) and blocks per call of the SME loop (MAXB) for
# src/compute_v9_sme.c, one thread. For each setting it builds bench and
# render binaries in build/sweep9/, checks that the three views are
# bit-identical to v0_naive and times them; then it measures the bare
# loop alone (tools/blockspeed9.c, cycles per pixel-iteration).
#
#   tools/sweep_step9.sh [runs] > results/sweep_step9.csv
#   (G_LIST, K_LIST, M_LIST choose the settings)
set -e
cd "$(dirname "$0")/.."
RUNS=${1:-3}
D=build/sweep9
mkdir -p $D
make -s bin/render_v0_naive build/bench.o build/render.o build/palette.o build/png_save.o \
     build/mandel_sme_v9.o build/mandel_block_v8.o
LIBS="-framework CoreFoundation -framework CoreGraphics -framework ImageIO -lm"
OBJ="build/mandel_sme_v9.o build/mandel_block_v8.o build/palette.o build/png_save.o"
VIEWS="full:-0.75,0.0:3.5:1000 seahorse:-0.743643887037151,0.131825904205330:0.01:2000 deep:-0.7436438870371587,0.1318259042053120:2e-11:6000"

for v in $VIEWS; do
    IFS=: read name c w it <<< "$v"
    [ -f $D/ref_$name.f32 ] || bin/render_v0_naive --center $c --width $w --iter $it \
        --out $D/ref_$name.png --raw $D/ref_$name > /dev/null
done

echo "groups,lanes,KB,MAXB,identical,full_ms,seahorse_ms,deep_ms,bare_cycles_per_iter"
for g in ${G_LIST:-1 2 3 4}; do
    for k in ${K_LIST:-8 16 32}; do
        for m in ${M_LIST:-4 8 16 32}; do
            n=g${g}_k${k}_m$m
            F="-std=c17 -O3 -I src -DGROUPS=$g -DKB=$k -DMAXB=$m"
            clang $F -DVARIANT_NAME="\"v9_$n\"" -c src/compute_v9_sme.c -o $D/$n.o
            clang $F -DBLOCKSPEED -c src/compute_v9_sme.c -o $D/bs_$n.o
            clang build/bench.o $D/$n.o $OBJ -o $D/bench_$n $LIBS
            clang build/render.o $D/$n.o $OBJ -o $D/render_$n $LIBS
            clang -O2 -I src tools/blockspeed9.c tools/latency.S $D/bs_$n.o $OBJ -o $D/bs9_$n $LIBS
            same=yes
            for v in $VIEWS; do
                IFS=: read name c w it <<< "$v"
                $D/render_$n --center $c --width $w --iter $it --out $D/t.png --raw $D/t > /dev/null
                cmp -s $D/t.f32 $D/ref_$name.f32 || same=no
            done
            $D/bench_$n --runs $RUNS --csv $D/t.csv > /dev/null
            echo "$g,$((32 * g)),$k,$m,$same,$(python3 -c "
import csv
r=list(csv.DictReader(open('$D/t.csv')))
print(','.join(x['median_ms'] for x in r))"),$($D/bs9_$n $((32 * g)) $k)"
            rm -f $D/t.csv
        done
    done
done
