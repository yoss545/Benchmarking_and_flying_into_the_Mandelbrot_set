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
| `v1_bulb` | step 1: skip pixels in the main cardioid and period-2 bulb, `-O0` |
| `v1_bulb_O3` | step 1 with `-O3 -mcpu=apple-m4` |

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

First results, Apple M4, 800x600:

| variant | full ms | seahorse ms | deep ms | Giter/s |
|---|---|---|---|---|
| v0_naive | 379 | 442 | 5640 | 0.22 |
| v0_O3 | 140 | 165 | 2169 | 0.58 |
| v1_bulb | 57 | 503 | 6748 | (fewer iterations) |
| v1_bulb_O3 | 18 | 165 | 2185 | (fewer iterations) |

Step 1 makes the full view 7.7x faster at -O3 and leaves views without big black
regions unchanged. At -O0 the v1 loop is ~15% slower there although its
instructions are identical (code placement); at -O3 there is no difference.
