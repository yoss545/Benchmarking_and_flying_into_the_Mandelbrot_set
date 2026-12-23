#!/bin/bash
# blockspeed_step8.sh - step 8 side test: cycles per pixel-iteration of
# the loops alone (tools/blockspeed.c: all lanes iterate one point inside
# the set, no per-pixel work), for the bare block (C and assembler) and
# the careful block = step 3's loop (C and assembler), K = 8.
#
#   tools/blockspeed_step8.sh > results/blockspeed_step8.csv
set -e
cd "$(dirname "$0")/.."
D=build/sweep8
mkdir -p $D
make -s build/palette.o
echo "loop,vecs,pixels_at_once,cycles_per_pixel_iteration,cycles_per_vector_iteration"
run() {   # name vecs extra-flags extra-objects
    clang -std=c17 -O3 -I src -DVECS=$2 -DK=8 -DBLOCKSPEED $3 -c src/compute_v8_block.c -o $D/bs.o
    clang -O2 -I src tools/blockspeed.c tools/latency.S $D/bs.o $4 build/palette.o -o $D/blockspeed -lm
    r=$($D/blockspeed $((2 * $2)) 8)
    c=${r%,*}; [ "$1" = "${1#careful}" ] || c=${r#*,}
    echo "$1,$2,$((2 * $2)),$c,$(echo "$c * 2" | bc -l | sed 's/^\./0./; s/\(\.[0-9][0-9][0-9]\).*/\1/')"
}
for v in 1 2 3 4 5 6 7 8; do run "bare C" $v "" ""; done
for v in 2 3 4 5 6 7; do
    clang -DVECS=$v -c src/mandel_block_v8.S -o $D/blk.o
    run "bare assembler" $v "-DASM_BARE" $D/blk.o
done
clang -c src/mandel_careful_v8.S -o $D/car.o
run "careful C (step 3 loop)" 4 "" ""
run "careful assembler (step 3 loop)" 4 "-DASM_CAREFUL" $D/car.o
