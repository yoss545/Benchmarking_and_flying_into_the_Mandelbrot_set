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
