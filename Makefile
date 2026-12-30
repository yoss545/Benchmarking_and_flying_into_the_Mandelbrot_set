# Mandelbrot: one viewer / bench / render binary per compute variant.
#
#   make                 build everything into bin/
#   make run             open the viewer (baseline variant)
#   make run V=v0_O3     open the viewer for another variant
#   make bench           benchmark every variant -> results/bench.csv
#   make profile         profile every variant -> results/profile/
#   make pictures        check every variant draws the same pixels -> results/pictures.csv
#
# Add a variant: put src/compute_<x>.c in place, then add a line
#   VARIANTS += name
#   SRC_name   = src/compute_<x>.c
#   FLAGS_name = <compiler flags for the compute file>

.DEFAULT_GOAL := all
CC      := clang
BREW    := $(shell brew --prefix 2>/dev/null || echo /opt/homebrew)
CFLAGS  := -std=c17 -g -Wall -Wextra -I src -I $(BREW)/include
FRONT_OPT := -O2
LDLIBS  := -lm
SDL_LIBS := -L$(BREW)/lib -Wl,-rpath,$(BREW)/lib -lSDL3
IMG_LIBS := -framework CoreFoundation -framework CoreGraphics -framework ImageIO

# ---- compute variants ---------------------------------------------------
# v0_naive : the unoptimized baseline, compiled without optimization
VARIANTS   += v0_naive
SRC_v0_naive   = src/compute_v0_naive.c
FLAGS_v0_naive = -O0

# v0_O3 : same source, only the compiler is allowed to optimize
VARIANTS   += v0_O3
SRC_v0_O3      = src/compute_v0_naive.c
FLAGS_v0_O3    = -O3 -mcpu=apple-m4

# ---- step 2: compiler switches (all compile src/compute_v0_naive.c) ------
# optimization levels
VARIANTS   += v2_O1 v2_O2 v2_Os v2_O3_generic
SRC_v2_O1         = src/compute_v0_naive.c
FLAGS_v2_O1       = -O1
SRC_v2_O2         = src/compute_v0_naive.c
FLAGS_v2_O2       = -O2
SRC_v2_Os         = src/compute_v0_naive.c
FLAGS_v2_Os       = -Os
# -O3 for a generic arm64 CPU, i.e. v0_O3 without -mcpu=apple-m4
SRC_v2_O3_generic   = src/compute_v0_naive.c
FLAGS_v2_O3_generic = -O3

# on top of -O3 -mcpu=apple-m4
VARIANTS   += v2_fastmath v2_unroll v2_pgo
SRC_v2_fastmath   = src/compute_v0_naive.c
FLAGS_v2_fastmath = -O3 -mcpu=apple-m4 -ffast-math
SRC_v2_unroll     = src/compute_v0_naive.c
FLAGS_v2_unroll   = -O3 -mcpu=apple-m4 -funroll-loops
# profile-guided optimization: build an instrumented copy, train it on
# views that are NOT the benchmark views, then rebuild with the profile
SRC_v2_pgo        = src/compute_v0_naive.c
FLAGS_v2_pgo      = -O3 -mcpu=apple-m4 -fprofile-instr-use=build/pgo.profdata
PGO_TRAIN := "-0.7453,0.1127 0.0065" "-0.16070135,1.0375665 0.012" "-1.25066,0.02012 0.0003"

# ---- step 3: several pixels at once on one core, all -O3 -------------------
# plain C, LANES pixels interleaved
VARIANTS   += v3_ilp2 v3_ilp4 v3_ilp8
SRC_v3_ilp2       = src/compute_v3_ilp.c
FLAGS_v3_ilp2     = -O3 -DLANES=2
SRC_v3_ilp4       = src/compute_v3_ilp.c
FLAGS_v3_ilp4     = -O3 -DLANES=4
SRC_v3_ilp8       = src/compute_v3_ilp.c
FLAGS_v3_ilp8     = -O3 -DLANES=8
# NEON SIMD, 2 pixels per vector, VECS vectors interleaved
VARIANTS   += v3_neon2 v3_neon4 v3_neon8
SRC_v3_neon2      = src/compute_v3_neon.c
FLAGS_v3_neon2    = -O3 -DVECS=1
SRC_v3_neon4      = src/compute_v3_neon.c
FLAGS_v3_neon4    = -O3 -DVECS=2
SRC_v3_neon8      = src/compute_v3_neon.c
FLAGS_v3_neon8    = -O3 -DVECS=4

# v4_* : step 4, all cores. Each thread runs the v3_neon8 kernel; the
# variants differ only in how rows are divided (MANDEL_THREADS=n sets
# the thread count, default: all cores)
VARIANTS   += v4_blocks v4_interleaved v4_dynamic
SRC_v4_blocks       = src/compute_v4_threads.c
FLAGS_v4_blocks     = -O3 -DSPLIT=0
SRC_v4_interleaved  = src/compute_v4_threads.c
FLAGS_v4_interleaved = -O3 -DSPLIT=1
SRC_v4_dynamic      = src/compute_v4_threads.c
FLAGS_v4_dynamic    = -O3 -DSPLIT=2

# v5_* : step 5, the GPU (Metal compute shader, src/compute_v5_metal.m).
# gpu_f32: single precision; gpu_df: two floats per value (about 48 bits),
# shader compiled with safe math; gpu_df_fastmath: the same with fast math
# (side test); gpu_df_sloppy: cheaper, less exact double-float addition
# (side test). cpu_f32: v4_dynamic in single precision, for comparison.
METAL_LIBS := -framework Metal -framework Foundation
VARIANTS   += v5_gpu_f32 v5_gpu_df v5_gpu_df_sloppy v5_gpu_df_fastmath v5_cpu_f32
SRC_v5_gpu_f32      = src/compute_v5_metal.m
FLAGS_v5_gpu_f32    = -O2 -fobjc-arc -DPREC=1
LIBS_v5_gpu_f32     = $(METAL_LIBS)
SRC_v5_gpu_df       = src/compute_v5_metal.m
FLAGS_v5_gpu_df     = -O2 -fobjc-arc -DPREC=2
LIBS_v5_gpu_df      = $(METAL_LIBS)
SRC_v5_gpu_df_fastmath   = src/compute_v5_metal.m
FLAGS_v5_gpu_df_fastmath = -O2 -fobjc-arc -DPREC=2 -DMATH_FAST
LIBS_v5_gpu_df_fastmath  = $(METAL_LIBS)
SRC_v5_gpu_df_sloppy     = src/compute_v5_metal.m
FLAGS_v5_gpu_df_sloppy   = -O2 -fobjc-arc -DPREC=2 -DDF_SLOPPY
LIBS_v5_gpu_df_sloppy    = $(METAL_LIBS)
SRC_v5_cpu_f32      = src/compute_v5_cpu_f32.c
FLAGS_v5_cpu_f32    = -O3 -DSPLIT=2

# v6_* : the baseline in Rust (rust/compute_v6_rust.rs), built as a static
# library with the same C interface and linked into the same front ends.
# rust_O0 = cargo's debug settings (opt-level 0, debug assertions), rust_O3 =
# release (opt-level 3). *_fma: mul_add wherever clang fuses. Side tests in
# C: the baseline with -ffp-contract=off (no fused multiply-add).
RUSTC := rustc
VARIANTS   += v6_rust_O0 v6_rust_O3 v6_rust_fma_O0 v6_rust_fma_O3 v6_c_nofma_O0 v6_c_nofma_O3
SRC_v6_rust_O0       = rust/compute_v6_rust.rs
RUST_v6_rust_O0      = -C opt-level=0 -C debug-assertions=on
SRC_v6_rust_O3       = rust/compute_v6_rust.rs
RUST_v6_rust_O3      = -C opt-level=3
SRC_v6_rust_fma_O0   = rust/compute_v6_rust.rs
RUST_v6_rust_fma_O0  = -C opt-level=0 -C debug-assertions=on --cfg fma
SRC_v6_rust_fma_O3   = rust/compute_v6_rust.rs
RUST_v6_rust_fma_O3  = -C opt-level=3 --cfg fma
SRC_v6_c_nofma_O0    = src/compute_v0_naive.c
FLAGS_v6_c_nofma_O0  = -O0 -ffp-contract=off
SRC_v6_c_nofma_O3    = src/compute_v0_naive.c
FLAGS_v6_c_nofma_O3  = -O3 -ffp-contract=off

# v19_* : step 19, the baseline in Blood (blood/compute_v19_blood.blood),
# built as a static library; src/compute_v19_blood.c connects it to mandel.h.
# blood = release build, blood_dev = --dev; *_fma: std.f64.fma wherever
# clang fuses (Blood never fuses on its own). Optional: without Blood
# (looked up on PATH, then in ~/.blood/bin) these variants are left out.
BLOOD := $(shell command -v blood 2>/dev/null || ls $(HOME)/.blood/bin/blood 2>/dev/null)
ifneq ($(BLOOD),)
VARIANTS   += v19_blood v19_blood_fma v19_blood_dev v19_blood_fma_dev
SRC_v19_blood           = src/compute_v19_blood.c
FLAGS_v19_blood         = -O3 -DFMA=0
EXTRA_v19_blood         = build/blood_release.a
SRC_v19_blood_fma       = src/compute_v19_blood.c
FLAGS_v19_blood_fma     = -O3 -DFMA=1
EXTRA_v19_blood_fma     = build/blood_release.a
SRC_v19_blood_dev       = src/compute_v19_blood.c
FLAGS_v19_blood_dev     = -O3 -DFMA=0
EXTRA_v19_blood_dev     = build/blood_dev.a
SRC_v19_blood_fma_dev   = src/compute_v19_blood.c
FLAGS_v19_blood_fma_dev = -O3 -DFMA=1
EXTRA_v19_blood_fma_dev = build/blood_dev.a
endif

# v7_* : step 7, the baseline's iteration loop in hand-written ARM64
# assembler (src/mandel_loop_v7.S); the rest is C at -O3.
# asm1: straight translation; asm2, asm3: hand-tuned (shorter dependency
# chain; asm2 carries 2x and 2y, asm3 only 2y).
VARIANTS   += v7_asm1 v7_asm2 v7_asm3
SRC_v7_asm1     = src/compute_v7_asm.c
FLAGS_v7_asm1   = -O3 -DASM=1
EXTRA_v7_asm1   = build/mandel_loop_v7.o
SRC_v7_asm2     = src/compute_v7_asm.c
FLAGS_v7_asm2   = -O3 -DASM=2
EXTRA_v7_asm2   = build/mandel_loop_v7.o
SRC_v7_asm3     = src/compute_v7_asm.c
FLAGS_v7_asm3   = -O3 -DASM=3
EXTRA_v7_asm3   = build/mandel_loop_v7.o

build/mandel_loop_v7.o: src/mandel_loop_v7.S | build
	$(CC) -c $< -o $@

# v8_* : step 8, test less often whether pixels are finished. Blocks of K
# iterations without escape test ("bare"), one test at the end; if a lane
# finished, the block is repeated with step 3's loop ("careful").
#   v8_block     C with NEON, one core
#   v8_asm       the bare block in hand-written assembler, one core
#   v8_neon8_asm side variant: step 3's loop (v3_neon8) in assembler,
#                without the new method
#   v8_threads   v8_asm on all cores, rows handed out on demand
VARIANTS   += v8_block v8_asm v8_neon8_asm v8_threads
V8_BEST    := -DVECS=6 -DK=8
SRC_v8_block        = src/compute_v8_block.c
FLAGS_v8_block      = -O3 $(V8_BEST)
SRC_v8_asm          = src/compute_v8_block.c
FLAGS_v8_asm        = -O3 $(V8_BEST) -DASM_BARE
EXTRA_v8_asm        = build/mandel_block_v8.o
SRC_v8_neon8_asm    = src/compute_v8_block.c
FLAGS_v8_neon8_asm  = -O3 -DVECS=4 -DK=8 -DNOBARE -DASM_CAREFUL
EXTRA_v8_neon8_asm  = build/mandel_careful_v8.o
SRC_v8_threads      = src/compute_v8_block.c
FLAGS_v8_threads    = -O3 $(V8_BEST) -DASM_BARE -DTHREADS=1
EXTRA_v8_threads    = build/mandel_block_v8.o

# v10_* : open point 2, what paid off in C ported to Rust
# (rust/compute_v10_rust.rs), each with its C counterpart in NEON C:
#   v10_rust_neon8          step 3, 8 pixels with NEON       (C: v3_neon8)
#   v10_rust_neon8_threads  the same on all cores, rows on demand (C: v4_dynamic)
#   v10_rust_block          step 8, fewer tests, 12 pixels   (C: v8_block)
#   v10_rust_block_threads  the same on all cores            (C: v8_block_threads)
VARIANTS   += v10_rust_neon8 v10_rust_neon8_threads v10_rust_block v10_rust_block_threads v8_block_threads
RUST_V10   := -C opt-level=3 --check-cfg 'cfg(block,threads)'
SRC_v10_rust_neon8           = rust/compute_v10_rust.rs
RUST_v10_rust_neon8          = $(RUST_V10)
SRC_v10_rust_neon8_threads   = rust/compute_v10_rust.rs
RUST_v10_rust_neon8_threads  = $(RUST_V10) --cfg threads
SRC_v10_rust_block           = rust/compute_v10_rust.rs
RUST_v10_rust_block          = $(RUST_V10) --cfg block
SRC_v10_rust_block_threads   = rust/compute_v10_rust.rs
RUST_v10_rust_block_threads  = $(RUST_V10) --cfg block --cfg threads
SRC_v8_block_threads         = src/compute_v8_block.c
FLAGS_v8_block_threads       = -O3 $(V8_BEST) -DTHREADS=1

# v12_* : open point 3, step 8's method (fewer tests) in single precision
# on the CPU (src/compute_v12_f32_block.c); same pictures as v5_cpu_f32
#   v12_f32_block          one core, 4 vectors = 16 pixels, blocks of 8
#   v12_f32_block_threads  all cores, rows on demand
VARIANTS   += v12_f32_block v12_f32_block_threads
V12_BEST   := -DVECS=4 -DK=8
SRC_v12_f32_block          = src/compute_v12_f32_block.c
FLAGS_v12_f32_block        = -O3 $(V12_BEST)
SRC_v12_f32_block_threads  = src/compute_v12_f32_block.c
FLAGS_v12_f32_block_threads = -O3 $(V12_BEST) -DTHREADS=1

# v13_* : open point 4, step 8's method on the GPU (src/compute_v5_metal.m
# -DKB=n): bare blocks of n iterations, one test per block; same pictures
# as v5_gpu_f32 / v5_gpu_df
VARIANTS   += v13_gpu_f32_block v13_gpu_df_block
SRC_v13_gpu_f32_block    = src/compute_v5_metal.m
FLAGS_v13_gpu_f32_block  = -O2 -fobjc-arc -DPREC=1 -DKB=4
LIBS_v13_gpu_f32_block   = $(METAL_LIBS)
SRC_v13_gpu_df_block     = src/compute_v5_metal.m
FLAGS_v13_gpu_df_block   = -O2 -fobjc-arc -DPREC=2 -DKB=4
LIBS_v13_gpu_df_block    = $(METAL_LIBS)

# v14_* : open point 5, step 9's method (matrix unit) in single precision
# (src/compute_v14_sme_f32.c, src/mandel_sme_v14.S from gen_sme_v9.py --f32);
# same pictures as v12_f32_block and v5_cpu_f32
#   v14_sme_f32          one thread
#   v14_sme_f32_threads  SME on all threads, rows on demand
#   v14_mix              1 thread on SME, the others step 12's NEON float loop
VARIANTS   += v14_sme_f32 v14_sme_f32_threads v14_mix
V14_BEST   := -DGROUPS=4 -DKB=8 -DMAXB=16
V14_OBJ    := build/mandel_sme_v14.o
SRC_v14_sme_f32           = src/compute_v14_sme_f32.c
FLAGS_v14_sme_f32         = -O3 $(V14_BEST)
EXTRA_v14_sme_f32         = $(V14_OBJ)
SRC_v14_sme_f32_threads   = src/compute_v14_sme_f32.c
FLAGS_v14_sme_f32_threads = -O3 $(V14_BEST) -DTHREADS=1
EXTRA_v14_sme_f32_threads = $(V14_OBJ)
SRC_v14_mix               = src/compute_v14_sme_f32.c
FLAGS_v14_mix             = -O3 $(V14_BEST) -DTHREADS=1 -DSME_DEFAULT=1
EXTRA_v14_mix             = $(V14_OBJ)

src/mandel_sme_v14.S: tools/gen_sme_v9.py
	python3 $< --f32 $@
build/mandel_sme_v14.o: src/mandel_sme_v14.S build/flags_sme_v9 | build
	$(CC) $(SME_ARCH) -c $< -o $@

# v15_* : open point 6, step 7's shorter chain (carry 2y) in plain C
#   v15_chain             the baseline with y' = x * (2y) + y0, plain -O3
#   v8_block_longchain    step 8 (C, NEON, one core) without the shorter chain
VARIANTS   += v15_chain v8_block_longchain
SRC_v15_chain            = src/compute_v15_chain.c
FLAGS_v15_chain          = -O3
SRC_v8_block_longchain   = src/compute_v8_block.c
FLAGS_v8_block_longchain = -O3 $(V8_BEST) -DLONGCHAIN

# v16_* : open point 7, the cheaper double-float addition (df_add_sloppy,
# side test of step 5) with fewer tests (bare blocks of 4, as in step 13);
# same pictures as v5_gpu_df_sloppy
VARIANTS   += v16_gpu_df_sloppy_block
SRC_v16_gpu_df_sloppy_block   = src/compute_v5_metal.m
FLAGS_v16_gpu_df_sloppy_block = -O2 -fobjc-arc -DPREC=2 -DDF_SLOPPY -DKB=4
LIBS_v16_gpu_df_sloppy_block  = $(METAL_LIBS)

# v17_* : step 17, the combination (src/compute_v17_combined.m), timed
# from the start of the calculation to the RGB picture (bin/total_<v>)
#   v17_final            step 8 on all cores (double) + colouring on all cores
#   v17_preview          GPU float + GPU colouring where float is precise
#                        enough for the view, otherwise as v17_final
#   v17_preview8         v17_preview with the strict limit of the hybrid
#   v17_preview_cpucol   the same with the colouring on all CPU cores
#   v17_hybrid           as v17_preview, but views that need more than float
#                        are shared by the GPU (two floats) and the CPU cores
VARIANTS   += v17_final v17_preview v17_preview8 v17_preview_cpucol v17_hybrid
V17_FLAGS  := -O3 -fobjc-arc
SRC_v17_final            = src/compute_v17_combined.m
FLAGS_v17_final          = $(V17_FLAGS) -DMODE=0
EXTRA_v17_final          = build/mandel_block_v8.o
LIBS_v17_final           = $(METAL_LIBS)
SRC_v17_preview          = src/compute_v17_combined.m
FLAGS_v17_preview        = $(V17_FLAGS) -DMODE=1
EXTRA_v17_preview        = build/mandel_block_v8.o
LIBS_v17_preview         = $(METAL_LIBS)
SRC_v17_preview8         = src/compute_v17_combined.m
FLAGS_v17_preview8       = $(V17_FLAGS) -DMODE=1 -DPREVIEW_BITS=8
EXTRA_v17_preview8       = build/mandel_block_v8.o
LIBS_v17_preview8        = $(METAL_LIBS)
SRC_v17_preview_cpucol   = src/compute_v17_combined.m
FLAGS_v17_preview_cpucol = $(V17_FLAGS) -DMODE=1 -DGPU_COLOR=0
EXTRA_v17_preview_cpucol = build/mandel_block_v8.o
LIBS_v17_preview_cpucol  = $(METAL_LIBS)
SRC_v17_hybrid           = src/compute_v17_combined.m
FLAGS_v17_hybrid         = $(V17_FLAGS) -DMODE=2
EXTRA_v17_hybrid         = build/mandel_block_v8.o
LIBS_v17_hybrid          = $(METAL_LIBS)

# perf_baseline : the performance baseline, the program to use (tag
# performance-baseline). Step 17's combination in the viewer: the quick
# picture while the view moves (GPU float, then GPU+CPU hybrid deeper
# down), the exact picture (step 8 + colouring on all cores, identical to
# the baseline) as soon as the view stands still. See "make help".
VARIANTS  += perf_baseline
SRC_perf_baseline   = src/compute_v17_combined.m
FLAGS_perf_baseline = $(V17_FLAGS) -DMODE=3
EXTRA_perf_baseline = build/mandel_block_v8.o
LIBS_perf_baseline  = $(METAL_LIBS)

# ref_dd : not an optimization, the reference for precision checks:
# the baseline with every value as a double-double (about 106 bits)
VARIANTS  += ref_dd
SRC_ref_dd   = src/compute_ref_dd.c
FLAGS_ref_dd = -O3 -ffp-contract=off

# v18_* : step 18, the inner loop in integers (fixed point) instead of
# floating point (src/compute_v18_fix32.c, src/compute_v18_fix64.c)
#   v18_fix32          32-bit, Q3.28, NEON (4 per vector), step 8's blocks
#   v18_fix32_threads  the same on all cores, rows on demand
#   v18_fix64          64-bit, Q3.60, integer units, LANES pixels interleaved
#   v18_fix64_threads  the same on all cores, rows on demand
VARIANTS   += v18_fix32 v18_fix32_threads v18_fix64 v18_fix64_threads
V18_32_BEST := -DVECS=4 -DK=8
V18_64_BEST := -DLANES=4 -DBLOCK=8
SRC_v18_fix32          = src/compute_v18_fix32.c
FLAGS_v18_fix32        = -O3 $(V18_32_BEST)
SRC_v18_fix32_threads  = src/compute_v18_fix32.c
FLAGS_v18_fix32_threads = -O3 $(V18_32_BEST) -DTHREADS=1
SRC_v18_fix64          = src/compute_v18_fix64.c
FLAGS_v18_fix64        = -O3 $(V18_64_BEST)
SRC_v18_fix64_threads  = src/compute_v18_fix64.c
FLAGS_v18_fix64_threads = -O3 $(V18_64_BEST) -DTHREADS=1

# v9_* : step 9, step 8's bare blocks on the M4's matrix unit (SME2, doubles)
#   v9_sme          one thread, 128 lanes (4 groups of 32), blocks of 16
#   v9_sme_threads  SME on all threads (MANDEL_THREADS), rows on demand
#   v9_mix          1 thread on SME, the others step 8's NEON loop
#                   (MANDEL_SME_THREADS changes the number)
VARIANTS   += v9_sme v9_sme_threads v9_mix
V9_BEST    := -DGROUPS=4 -DKB=16
V9_OBJ     := build/mandel_sme_v9.o build/mandel_block_v8.o
SRC_v9_sme          = src/compute_v9_sme.c
FLAGS_v9_sme        = -O3 $(V9_BEST)
EXTRA_v9_sme        = $(V9_OBJ)
SRC_v9_sme_threads  = src/compute_v9_sme.c
FLAGS_v9_sme_threads = -O3 $(V9_BEST) -DTHREADS=1
EXTRA_v9_sme_threads = $(V9_OBJ)
SRC_v9_mix          = src/compute_v9_sme.c
FLAGS_v9_mix        = -O3 $(V9_BEST) -DTHREADS=1 -DSME_DEFAULT=1
EXTRA_v9_mix        = $(V9_OBJ)
SME_ARCH   := -march=armv9-a+sme2+sme-f64f64

src/mandel_sme_v9.S: tools/gen_sme_v9.py
	python3 $< $@
build/mandel_sme_v9.o: src/mandel_sme_v9.S build/flags_sme_v9 | build
	$(CC) $(SME_ARCH) -c $< -o $@
build/flags_sme_v9: FORCE | build
	$(call STAMP,$@,$(CC) $(SME_ARCH))

build/mandel_block_v8.o: src/mandel_block_v8.S build/flags_block_v8 | build
	$(CC) $(V8_BEST) -c $< -o $@
build/flags_block_v8: FORCE | build
	$(call STAMP,$@,$(CC) $(V8_BEST))
build/mandel_careful_v8.o: src/mandel_careful_v8.S | build
	$(CC) -c $< -o $@

# step 19: the Blood library, release and dev build
build/blood_%.a: blood/compute_v19_blood.blood blood/package.blood | build
	cd blood && $(BLOOD) build mandel --$* --emit staticlib -o $(CURDIR)/$@

# step 7 side tests: instruction latencies and cycles per loop iteration
bin/latency: tools/latency.c tools/latency.S build/palette.o build/png_save.o | bin
	$(CC) $(CFLAGS) -O2 $^ -o $@ $(IMG_LIBS) $(LDLIBS)
# step 9 side test: speed of single SME instructions and of whole iterations
bin/sme_speed: tools/sme_speed.c tools/sme_speed.S tools/sme_speed_gen.inc tools/sme_speed_gen2.inc tools/sme_speed_gen3.inc | bin
	$(CC) -O2 $(SME_ARCH) -Itools tools/sme_speed.c tools/sme_speed.S -o $@
bin/loopspeed: tools/loopspeed.c tools/latency.S build/mandel_loop_v7.o build/palette.o build/png_save.o | bin
	$(CC) $(CFLAGS) -O3 $^ -o $@ $(IMG_LIBS) $(LDLIBS)

# ------------------------------------------------------------------------
COMMON_OBJ := build/palette.o build/png_save.o
V ?= v0_naive

all: $(foreach v,$(VARIANTS),bin/viewer_$(v) bin/bench_$(v) bin/render_$(v) bin/profile_$(v))
ifeq ($(BLOOD),)
	@echo "Note: Blood is not installed, so the v19_blood variants were skipped (https://blood-lang.org)."
endif

build bin results:
	mkdir -p $@

build/%.o: src/%.c src/mandel.h | build
	$(CC) $(CFLAGS) $(FRONT_OPT) -c $< -o $@

# Rebuild when the flags change, not only the sources: every object has a
# stamp file with its compile command, rewritten only when that changes.
# C objects also list the files they include (-MMD, build/*.d).
.PHONY: FORCE
FORCE:
STAMP = @echo "$(2)" > $(1).new; cmp -s $(1).new $(1) || cp $(1).new $(1)
-include build/*.d

define VARIANT_RULES
build/flags_$(1): FORCE | build
	$$(call STAMP,$$@,$$(CC) $$(CFLAGS) $$(FLAGS_$(1)) $$(RUSTC) $$(RUST_$(1)))
build/compute_$(1).o: $$(SRC_$(1)) src/mandel.h build/flags_$(1) | build
	$$(if $$(RUST_$(1)),VARIANT_NAME=$(1) $$(RUSTC) --edition 2021 --crate-type=staticlib -g $$(RUST_$(1)) $$< -o $$@,$$(CC) $$(CFLAGS) $$(FLAGS_$(1)) -MMD -MF build/compute_$(1).d -DVARIANT_NAME='"$(1)"' -c $$< -o $$@)
bin/viewer_$(1): build/viewer.o build/compute_$(1).o $$(EXTRA_$(1)) $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(SDL_LIBS) $$(IMG_LIBS) $$(LIBS_$(1)) $$(LDLIBS)
bin/bench_$(1): build/bench.o build/compute_$(1).o $$(EXTRA_$(1)) $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(IMG_LIBS) $$(LIBS_$(1)) $$(LDLIBS)
bin/render_$(1): build/render.o build/compute_$(1).o $$(EXTRA_$(1)) $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(IMG_LIBS) $$(LIBS_$(1)) $$(LDLIBS)
bin/total_$(1): build/bench_total.o build/compute_$(1).o $$(EXTRA_$(1)) $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(IMG_LIBS) $$(LIBS_$(1)) $$(LDLIBS)
bin/profile_$(1): build/profile.o build/compute_$(1).o $$(EXTRA_$(1)) $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(IMG_LIBS) $$(LIBS_$(1)) $$(LDLIBS)
	dsymutil $$@
endef
$(foreach v,$(VARIANTS),$(eval $(call VARIANT_RULES,$(v))))

# PGO training (see v2_pgo above)
build/compute_pgo_gen.o: src/compute_v0_naive.c src/mandel.h | build
	$(CC) $(CFLAGS) -O3 -mcpu=apple-m4 -fprofile-instr-generate -DVARIANT_NAME='"pgo_gen"' -c $< -o $@
build/train_pgo: build/render.o build/compute_pgo_gen.o $(COMMON_OBJ)
	$(CC) -fprofile-instr-generate $^ -o $@ $(IMG_LIBS) $(LDLIBS)
build/pgo.profdata: build/train_pgo
	rm -f build/pgo-*.profraw
	for v in $(PGO_TRAIN); do set -- $$v; LLVM_PROFILE_FILE=build/pgo-%p.profraw \
	    ./build/train_pgo --center $$1 --width $$2 --out build/pgo_train.png; done
	xcrun llvm-profdata merge -o $@ build/pgo-*.profraw
build/compute_v2_pgo.o: build/pgo.profdata

run: bin/viewer_$(V)
	./bin/viewer_$(V)

# ---- the performance baseline at the usual 4:3 sizes -------------------
#   make view        800 x 600      make view-1280   1280 x 960
#   make view-1024   1024 x 768     make view-1600   1600 x 1200
#                                   make view-2048   2048 x 1536
# always the exact picture; with the prefix q- (make q-view, q-view-1024,
# ...) a quick picture while the view moves, the exact one when it stands.
SIZES := 800x600 1024x768 1280x960 1600x1200 2048x1536
view: view-800
q-view: q-view-800
$(foreach s,$(SIZES),$(eval view-$(firstword $(subst x, ,$(s))): bin/viewer_perf_baseline ; ./bin/viewer_perf_baseline --size $(s)))
$(foreach s,$(SIZES),$(eval q-view-$(firstword $(subst x, ,$(s))): bin/viewer_perf_baseline ; ./bin/viewer_perf_baseline --quick --size $(s)))
total-sizes: $(foreach v,v0_naive v8_threads perf_baseline,bin/total_$(v)) | results
	tools/bench_sizes.sh

help:
	@echo "Mandelbrot - the performance baseline (tag performance-baseline)"
	@echo ""
	@echo "  make view         open the viewer,  800 x 600"
	@echo "  make view-1024    open the viewer, 1024 x 768"
	@echo "  make view-1280    open the viewer, 1280 x 960"
	@echo "  make view-1600    open the viewer, 1600 x 1200"
	@echo "  make view-2048    open the viewer, 2048 x 1536"
	@echo "  make q-view, q-view-1024, ... q-view-2048"
	@echo "                    the same with a quick picture while you zoom and"
	@echo "                    move, and the exact one once the view stands still"
	@echo "                    (or: bin/viewer_perf_baseline [--quick] --size WxH,"
	@echo "                    any size; --center X,Y --width D starts there)"
	@echo ""
	@echo "  Without q- every picture is the exact one (identical to the baseline)."
	@echo "  Beyond the resolution of double a red warning appears at the top."
	@echo "  Keys: press H in the viewer."
	@echo ""
	@echo "  make all          build every variant (bin/viewer_<v>, bench_<v>, ...)"
	@echo "  make run V=<v>    open the viewer of one variant (default v0_naive)"
	@echo "  make bench        benchmark every variant (calculation only)"
	@echo "  make total-sizes  time the whole picture at every size (results/bench_sizes.csv)"
	@echo "  make pictures     compare every variant's pictures with the baseline"
	@echo "  make clean        remove build/ and bin/"

bench: all | results
	@for v in $(VARIANTS); do ./bin/bench_$$v $(BENCH_ARGS); echo; done

profile: all | results
	python3 tools/profile.py $(VARIANTS)

pictures: all | results
	python3 tools/compare_pictures.py $(VARIANTS)

clean:
	rm -rf build bin

.PHONY: all run bench profile pictures clean view q-view help total-sizes $(foreach s,$(SIZES),view-$(firstword $(subst x, ,$(s))) q-view-$(firstword $(subst x, ,$(s))))
