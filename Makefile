# Mandelbrot: one viewer / bench / render binary per compute variant.
#
#   make                 build everything into bin/
#   make run             open the viewer (baseline variant)
#   make run V=v0_O3     open the viewer for another variant
#   make bench           benchmark every variant -> results/bench.csv
#   make profile         profile every variant -> results/profile/
#
# Add a variant: put src/compute_<x>.c in place, then add a line
#   VARIANTS += name
#   SRC_name   = src/compute_<x>.c
#   FLAGS_name = <compiler flags for the compute file>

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

# v1_bulb : step 1, skip the main cardioid and period-2 bulb (still -O0)
VARIANTS   += v1_bulb
SRC_v1_bulb    = src/compute_v1_bulb.c
FLAGS_v1_bulb  = -O0

# v1_bulb_O3 : step 1 with the existing -O3 build, for comparison with v0_O3
VARIANTS   += v1_bulb_O3
SRC_v1_bulb_O3   = src/compute_v1_bulb.c
FLAGS_v1_bulb_O3 = -O3 -mcpu=apple-m4

# ------------------------------------------------------------------------
COMMON_OBJ := build/palette.o build/png_save.o
V ?= v0_naive

all: $(foreach v,$(VARIANTS),bin/viewer_$(v) bin/bench_$(v) bin/render_$(v) bin/profile_$(v))

build bin results:
	mkdir -p $@

build/%.o: src/%.c src/mandel.h | build
	$(CC) $(CFLAGS) $(FRONT_OPT) -c $< -o $@

define VARIANT_RULES
build/compute_$(1).o: $$(SRC_$(1)) src/mandel.h | build
	$$(CC) $$(CFLAGS) $$(FLAGS_$(1)) -DVARIANT_NAME='"$(1)"' -c $$< -o $$@
bin/viewer_$(1): build/viewer.o build/compute_$(1).o $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(SDL_LIBS) $$(IMG_LIBS) $$(LDLIBS)
bin/bench_$(1): build/bench.o build/compute_$(1).o $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(IMG_LIBS) $$(LDLIBS)
bin/render_$(1): build/render.o build/compute_$(1).o $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(IMG_LIBS) $$(LDLIBS)
bin/profile_$(1): build/profile.o build/compute_$(1).o $$(COMMON_OBJ) | bin
	$$(CC) $$^ -o $$@ $$(IMG_LIBS) $$(LDLIBS)
	dsymutil $$@
endef
$(foreach v,$(VARIANTS),$(eval $(call VARIANT_RULES,$(v))))

run: bin/viewer_$(V)
	./bin/viewer_$(V)

bench: all | results
	@for v in $(VARIANTS); do ./bin/bench_$$v $(BENCH_ARGS); echo; done

profile: all | results
	python3 tools/profile.py $(VARIANTS)

clean:
	rm -rf build bin

.PHONY: all run bench profile clean
