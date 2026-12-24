# Mandelbrot

Mandelbrot renderer in C for Apple Silicon, built to compare optimizations.
Window and input use SDL3 (Homebrew). PNG export uses macOS ImageIO.

## Build and run

```bash
make            # builds bin/viewer_*, bin/bench_*, bin/render_* for every variant
make run        # interactive viewer, unoptimized baseline
make run V=v0_O3
make bench      # benchmark every variant, appends to results/bench.csv
```

### Viewer controls

| Input | Action |
|---|---|
| click-hold and drag on the picture | draw a zoom box (always 4:3) |
| drag inside the box | move it |
| drag a corner or edge handle | resize it, aspect ratio kept |
| Return / Space / double-click in box | zoom into the box |
| Esc / right click | remove the box |
| pinch / two-finger scroll | zoom around the pointer |
| right click / Backspace (no box) | previous view |
| C / Shift+C | next / previous colour scheme |
| `[` `]` | narrower / wider colour bands |
| O | shift the colours |
| `+` / `-` | more / fewer iterations (A toggles auto) |
| R | reset   S save PNG   H help   Q quit (Esc too, when no box) |

The window title shows the compute time of the last frame. The terminal prints
the centre and scale of every view so you can re-render it at high resolution:

```bash
./bin/render_v0_O3 --size 3840x2160 --center -0.7453,0.1127 --width 0.0065 \
    --palette 2 --out pictures/ocean_4k.png
```

Palettes: 0 Ultra Fractal, 1 Fire, 2 Ocean, 3 Twilight, 4 Electric, 5 Greyscale.

## Layout

- `src/mandel.h` shared interface (`mandel_compute` is what each variant implements)
- `src/compute_<variant>.c` one file per optimization
- `src/viewer.c`, `src/bench.c`, `src/render.c` front ends, linked with each variant
- `src/palette.c` colour schemes and smooth colouring, `src/png_save.c` PNG export

## Variants

| Variant | What changes |
|---|---|
| `v0_naive` | escape-time loop, double, 1 thread, `-O0` (baseline) |
| `v0_O3` | same source, `-O3 -mcpu=apple-m4` |
| `v2_O1`, `v2_O2`, `v2_Os` | same source, `-O1`, `-O2`, `-Os` |
| `v2_O3_generic` | same source, `-O3` without `-mcpu=apple-m4` |
| `v2_fastmath` | `-O3 -mcpu=apple-m4 -ffast-math` (changes the pictures) |
| `v2_unroll` | `-O3 -mcpu=apple-m4 -funroll-loops` |
| `v2_pgo` | `-O3 -mcpu=apple-m4` with profile-guided optimization, trained on views other than the benchmark views |
| `v3_ilp2`, `v3_ilp4`, `v3_ilp8` | `-O3`, 2/4/8 pixels interleaved in plain C (`src/compute_v3_ilp.c`, `-DLANES=N`) |
| `v3_neon2`, `v3_neon4`, `v3_neon8` | `-O3`, NEON SIMD, 1/2/4 vectors of 2 doubles (`src/compute_v3_neon.c`, `-DVECS=N`) |
| `v4_blocks`, `v4_interleaved`, `v4_dynamic` | `-O3`, v3_neon8 kernel on all cores (`src/compute_v4_threads.c`, `-DSPLIT=0/1/2`): fixed bands of rows, rows dealt round-robin, or one row at a time on demand. `MANDEL_THREADS=n` sets the thread count |
| `v5_gpu_f32` | GPU, Metal compute shader, one thread per pixel, single precision (`src/compute_v5_metal.m`) |
| `v5_gpu_df` | GPU, every value is two floats (hi + lo, about 48 bits), shader compiled with safe math |
| `v5_gpu_df_sloppy`, `v5_gpu_df_fastmath` | side tests: cheaper double-float addition; the same kernel with fast math (breaks the emulation) |
| `v5_cpu_f32` | `v4_dynamic` in single precision (`src/compute_v5_cpu_f32.c`), to separate the GPU's gain from the gain of lower precision |
| `v6_rust_O0`, `v6_rust_O3` | the baseline translated to Rust (`rust/compute_v6_rust.rs`), opt-level 0 (with debug assertions, like `cargo build`) and opt-level 3 (like `cargo build --release`), linked into the same front ends |
| `v6_rust_fma_O0`, `v6_rust_fma_O3` | the same with `mul_add` wherever clang fuses multiply and add (`--cfg fma`) |
| `v6_c_nofma_O0`, `v6_c_nofma_O3` | the C baseline with `-ffp-contract=off` (no fused multiply-add) |
| `v7_asm1`, `v7_asm2`, `v7_asm3` | the baseline with its iteration loop in ARM64 assembler (`src/mandel_loop_v7.S`, called from `src/compute_v7_asm.c` at `-O3`): straight translation; hand-tuned carrying 2x and 2y; hand-tuned carrying 2y (fastest) |
| `v8_block`, `v8_asm`, `v8_threads`, `v8_neon8_asm` | test less often: blocks of 8 iterations without escape test, repeated with step 3's loop if a pixel finished (`src/compute_v8_block.c`); C with NEON; the bare block in assembler (`src/mandel_block_v8.S`); on all cores; side variant: step 3's loop alone in assembler (`src/mandel_careful_v8.S`) |

Only generic optimizations are allowed: nothing that exploits the shape of the
Mandelbrot set. `make pictures` checks that every variant draws the same pixels
as `v0_naive` (`results/pictures.csv`).

## Profiling

```bash
make profile    # -> results/profile/report.html
```

`tools/profile.py` runs, for every variant, `viewer --demo` (times each stage of a
frame on fixed views, no user input) and `profile` (a built-in sampling profiler that
records which instruction of `mandel_compute` is running, plus per-pixel cost maps),
maps the samples to source lines and instructions with `objdump`, and writes a
self-contained HTML report.

## Benchmark

`bench` times only `mandel_compute` (median of `--runs`) on three fixed views:
`full` (maxiter 1000), `seahorse` (2000) and `deep` (width 2e-11, 6000).
Options: `--sizes 800x600,1920x1080 --runs 5 --views full,deep --label text`.
Giter/s (total iterations per second) is the fairest number across views.

Step 2, compiler switches (Apple clang 21.0.0, Apple M4 on mains power, 800x600,
median of 5 runs, all measured in one session, data in `results/bench_step2.csv`):

| variant | flags | full ms | seahorse ms | deep ms | Giter/s (deep) | vs -O0 (deep) |
|---|---|---|---|---|---|---|
| v0_naive | `-O0` | 391 | 450 | 5728 | 0.214 | 1.00x |
| v2_O1 | `-O1` | 150 | 166 | 2220 | 0.552 | 2.58x |
| v2_O2 | `-O2` | 151 | 173 | 2251 | 0.544 | 2.54x |
| v2_Os | `-Os` | 139 | 169 | 2147 | 0.570 | 2.67x |
| v2_O3_generic | `-O3` | 140 | 164 | 2185 | 0.560 | 2.62x |
| v0_O3 | `-O3 -mcpu=apple-m4` | 141 | 166 | 2230 | 0.549 | 2.57x |
| v2_unroll | `-O3 -mcpu=apple-m4 -funroll-loops` | 142 | 171 | 2185 | 0.561 | 2.62x |
| v2_pgo | `-O3 -mcpu=apple-m4 -fprofile-instr-use` | 140 | 163 | 2140 | 0.572 | 2.68x |
| v2_fastmath | `-O3 -mcpu=apple-m4 -ffast-math` | 148 | 173 | 2275 | 0.538 | 2.52x |

Everything from `-O1` up compiles the loop to the same 12 instructions, about
7.5 cycles per iteration, limited by the chain of dependent floating-point
operations. The differences above are measurement noise (about ±3%).
`-ffast-math` reorders the arithmetic, is slightly slower and changes 0.9% of the
pixels in the seahorse view and 34% in the deep zoom.

Step 3, several pixels at once on one core (same machine, mains power, all `-O3`,
median of 5 runs in one session, data in `results/bench_step3.csv`; best and
median differ by less than 1.5%, a repeat of three variants by less than 0.6%):

| variant | full ms | seahorse ms | deep ms | Giter/s (deep) | cycles/iteration | vs -O3 (deep) |
|---|---|---|---|---|---|---|
| v0_naive (`-O0`) | 378 | 440 | 5637 | 0.217 | 20 | 0.38x |
| v2_O3_generic | 140 | 164 | 2160 | 0.567 | 7.8 | 1.00x |
| v3_ilp2 | 82 | 93 | 1145 | 1.069 | 4.1 | 1.89x |
| v3_ilp4 | 53 | 65 | 750 | 1.633 | 2.7 | 2.88x |
| v3_ilp8 | 49 | 61 | 681 | 1.799 | 2.4 | 3.17x |
| v3_neon2 | 78 | 92 | 1124 | 1.090 | 4.0 | 1.92x |
| v3_neon4 | 51 | 62 | 705 | 1.736 | 2.5 | 3.06x |
| v3_neon8 | 40 | 51 | 543 | 2.258 | 1.9 | 3.98x |

Cycles assume 4.4 GHz. Each lane is an independent pixel. Inside a block of 8
iterations z is updated without a condition; the escape test only decides
whether the counter goes up and whether the new z is kept as the result, so it
is off the critical path, and the pictures stay bit-identical to `v0_naive`.
Two lanes hide half of the 7-cycle dependency chain; from four lanes on the
core's 4 floating-point pipes are the limit, and NEON (two doubles per
instruction) moves that limit to about 2 cycles. clang vectorizes the plain-C
8-lane loop with NEON by itself. 12 or 16 lanes were not faster (registers run out).

Step 4, all cores (Apple M4: 4 performance + 6 efficiency cores; mains power,
`-O3`, median of 5 runs in one session, data in `results/bench_step4.csv`, two
rounds within 3%; thread scaling in `results/scaling_step4.csv`):

| variant | full ms | seahorse ms | deep ms | vs -O3 (deep) | vs v3_neon8 (deep) |
|---|---|---|---|---|---|
| v0_naive (`-O0`) | 403 | 467 | 5956 | 0.36x | |
| v2_O3_generic | 141 | 166 | 2155 | 1.00x | |
| v3_neon8 (1 core) | 40.1 | 51.3 | 545 | 3.95x | 1.00x |
| v4_blocks (10 threads) | 10.5 | 12.5 | 95.0 | 22.7x | 5.7x |
| v4_interleaved (10 threads) | 8.0 | 9.8 | 93.5 | 23.0x | 5.8x |
| v4_dynamic (10 threads) | 6.4 | 8.0 | 85.8 | 25.1x | 6.4x |

Deep view (ms) by number of threads:

| threads | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| blocks | 546 | 280 | 194 | 144 | 131 | 125 | 115 | 107 | 100 | 95 |
| interleaved | 549 | 280 | 189 | 142 | 131 | 120 | 110 | 103 | 97 | 93 |
| dynamic | 546 | 278 | 188 | 141 | 127 | 115 | 106 | 98 | 92 | 86 |

Up to 4 threads (the performance cores) the time scales almost perfectly. Each
efficiency core adds about 0.4 of a performance core. Rows differ a lot in
cost, so a fixed split waits for its slowest thread (blocks: 29 ms for 3
threads on the full view against 14 ms dynamic). Handing out one row at a time
keeps every core busy; larger chunks (16 or 60 rows) were slower.


Step 5, the GPU (Metal, Apple M4 10-core GPU; mains power; median of 3 rounds of
5 runs in one session, data in `results/bench_step5.csv`):

| variant | precision | full ms | seahorse ms | deep ms | deep picture |
|---|---|---|---|---|---|
| v0_naive (`-O0`) | double | 387 | 444 | 5745 | reference |
| v2_O3_generic | double | 139 | 165 | 2165 | identical |
| v3_neon8 (1 core) | double | 39.9 | 51.2 | 545 | identical |
| v4_dynamic (10 cores) | double | 6.41 | 8.06 | 86.1 | identical |
| v5_cpu_f32 (10 cores) | float | 3.93 | 5.41 | 50.6 | one flat colour |
| v5_gpu_f32 | float | 1.57 | 2.85 | 3.44 | one flat colour |
| v5_gpu_df | 2 floats | 5.23 | 11.65 | 73.8 | close to double |
| v5_gpu_df_sloppy | 2 floats | 4.39 | 8.16 | 51.2 | close to double |
| v5_gpu_df_fastmath | 2 floats, fast math | 2.58 | 3.81 | 39.8 | all black (broken) |

The time per picture includes encoding, submitting, waiting for the GPU and
copying the result for the CPU. One-time setup (`results/gpu_timing_step5.csv`,
`python3 tools/gpu_timing.py`): device and queue 33 ms, shader compile 28 ms
(0.5 ms when Metal's shader cache has it), pipeline 0.4 ms; the first picture
after setup is 2-3x slower than the later ones. Pictures and difference maps
(`python3 tools/diff_map.py`) are in `results/pictures_step5/`, the pixel counts
in `results/pictures.csv`.

Single precision is fast but has a 24-bit mantissa: in the deep zoom all pixels
get the same c. Two floats per value restore the deep view; the remaining
differences are of the same kind as double with `-ffast-math` (step 2), because
the deep view is at the limit of double precision itself. The emulation costs
7-20 float instructions per operation, so the GPU only just beats all CPU cores
in double. Fast math lets the compiler reorder the error terms away.

Step 6, the baseline in Rust (rustc 1.100.1 with LLVM 23.1.5 against Apple clang
21.0.0; same benchmark program, mains power, median of 3 rounds of 5 runs in one
session, data in `results/bench_step6.csv`):

| variant | fused multiply-add | full ms | seahorse ms | deep ms | deep vs C |
|---|---|---|---|---|---|
| v0_naive (C `-O0`) | yes | 387 | 450 | 5772 | 1.00x |
| v6_rust_O0 | no | 419 | 488 | 6083 | 1.05x slower |
| v6_rust_fma_O0 | yes (`mul_add`) | 535 | 622 | 7715 | 1.34x slower |
| v6_c_nofma_O0 | no | 444 | 504 | 6316 | 1.09x slower |
| v2_O3_generic (C `-O3`) | yes | 140 | 164 | 2159 | 1.00x |
| v6_rust_O3 | no | 159 | 186 | 2416 | 1.12x slower |
| v6_rust_fma_O3 | yes (`mul_add`) | 140 | 165 | 2160 | 1.00x |
| v6_c_nofma_O3 | no | 160 | 185 | 2452 | 1.14x slower |

Optimized, the language makes no difference: Rust and C compile to the same
loop instruction for instruction (`results/machine_code_step6.csv`). The only
difference is that clang fuses multiply and add by default and Rust does not;
the fused loop is 12 instead of 14 instructions with a shorter dependency
chain, 12% faster. Rust without `mul_add` draws exactly the pictures of C with
`-ffp-contract=off` (`results/pictures_nofma_step6.csv`); with `mul_add` it
draws exactly the C baseline. Unoptimized, Rust does not inline its small
functions (`mul_add`, the helper for x*x+y*y), so `mul_add` costs a call each.


Step 7, the iteration loop in hand-written assembler (one pixel, one core,
double, bit-identical pictures; mains power, median of 5 rounds of 5 runs,
alternating, data in `results/bench_step7.csv`):

| variant | instructions / iteration | full ms | seahorse ms | deep ms | deep vs -O3 |
|---|---|---|---|---|---|
| v0_naive (C `-O0`) | 45 | 407 | 474 | 6035 | +173% |
| v2_O3_generic (C `-O3`) | 12 | 142 | 168 | 2211 | 0 |
| v7_asm1 (straight translation) | 13 | 165 | 194 | 2500 | +13.1% |
| v7_asm2 (carries 2x and 2y) | 14 | 142 | 166 | 2128 | -3.2% |
| v7_asm3 (carries 2y) | 11 | 134 | 155 | 2004 | -9.6% |

The loop is limited by its dependency chain, not by the number of
instructions. Measured latencies on the M4 (`results/latency_step7.csv`,
`make bin/latency`): fadd 2 cycles, fmul and fused multiply-add 3, a register
move between floating-point registers 2 (it is not free). The straight
translation copies x with an extra `fmov` and loses 13%. The compiler's chain
over two iterations is 2x (fadd) -> y (fmadd) -> y*y (fmul) -> x*x - y*y
(fnmsub) -> + x0 (fadd). `v7_asm3` computes y' = x * (2y) + y0 instead of
(2x) * y + y0: the exact product is the same, so the result is bit-identical,
but the doubling moves to y, where it is not on the chain. Measured without any
per-pixel work (`results/loopspeed_step7.csv`, `make bin/loopspeed`): 7.5 cycles
per iteration for the compiler's loop, 7.0 for `v7_asm3`; the chain alone would
allow 5.5, the rest is lost in the core's scheduling. Rotating the loop to one
branch per iteration (v4 in the side test) does not help.

Step 8, test less often (bit-identical pictures; mains power, median of 5
rounds of 5 runs, alternating, data in `results/bench_step8.csv`):

| variant | full ms | seahorse ms | deep ms | deep vs v3_neon8 |
|---|---|---|---|---|
| v3_neon8 (step 3, one core) | 40.1 | 51.4 | 549 | 0 |
| v8_neon8_asm (step 3's loop in assembler) | 40.0 | 51.6 | 544 | -0.6% |
| v8_block (C, 12 pixels, blocks of 8) | 24.3 | 43.9 | 287 | -47.8% |
| v8_asm (bare block in assembler) | 23.2 | 43.0 | 270 | -50.6% |
| v4_dynamic (step 4, all cores) | 6.5 | 8.2 | 88.9 | |
| v8_threads (v8_asm on all cores) | 3.8 | 6.8 | 44.2 | -49.8% vs v4_dynamic |

Step 3's loop spends 12 vector instructions per pair of pixels and
iteration, 7 of them on the escape test and the counting. The bare block
needs 5 (plus a register move, which the M4 does for free). A block of 8
iterations is run for 12 pixels without tests; one test at its end (which
also fails for inf and NaN) decides whether all of them go on. Once
|z|^2 > 65536, |z| keeps growing (for |z| > 256 and |c| <= |z|), so a pixel
that escaped inside the block cannot pass the test at its end. If a pixel
finished, the block is repeated from the saved z with step 3's loop.
Loop alone (`results/blockspeed_step8.csv`): 0.81 cycles per pixel-iteration
for the bare block, 1.67 for step 3's loop. Block length and pixel count
sweep: `results/sweep_step8.csv` (`tools/sweep_step8.sh`).

Step 9, the M4's matrix unit (SME2, double precision; bit-identical pictures;
mains power, median of 5 rounds of 5 runs, alternating, data in
`results/bench_step9.csv`, `tools/bench_step9.sh`):

| variant | full ms | seahorse ms | deep ms | deep vs step 8 |
|---|---|---|---|---|
| v8_asm (step 8, one core) | 23.1 | 42.9 | 269 | 0 |
| v9_sme (one thread, 128 pixels, blocks of 16) | 40.7 | 51.4 | 265 | -1.4% |
| v9_sme_threads, 2 threads | 26.8 | 32.7 | 168 | |
| v9_sme_threads, 4 threads | 18.7 | 20.5 | 111 | |
| v9_sme_threads, 10 threads | 13.7 | 14.0 | 94.3 | +127% vs v8_threads |
| v8_threads (step 8, all cores) | 3.8 | 6.8 | 41.5 | 0 |
| v9_mix, 1 SME thread on an E core + 9 NEON | 3.8 | 6.6 | 40.2 | -3.1% |
| v9_mix, 1 SME + 9 NEON (any core) | 4.3 | 7.5 | 42.0 | +1.2% |

The iteration runs in the ZA array (`tools/gen_sme_v9.py` writes
`src/mandel_sme_v9.S` and explains it): multiply-adds into ZA on groups of
4 vectors (32 doubles), with x negated so that every result has the
baseline's rounding. Results must be moved back from ZA to registers to be
used again, and these moves are the limit. The loop alone runs at 0.56
cycles per pixel-iteration (step 8's NEON loop: 0.81), but the C code
around it (escaped pixels, new pixels, careful repeats) costs more than on
NEON. Getting any result from the matrix unit back to the core takes about
100 cycles, so the SME loop runs 16 blocks without looking at results, and
C then finds the pixels that escaped. There is only one matrix unit for the
whole chip (`results/sme_units_step9.csv`); more threads help only because
one thread cannot keep it busy. Instruction speeds:
`results/sme_speed_step9.csv` (`make bin/sme_speed`); settings sweep:
`results/sweep_step9.csv` (`tools/sweep_step9.sh`).
