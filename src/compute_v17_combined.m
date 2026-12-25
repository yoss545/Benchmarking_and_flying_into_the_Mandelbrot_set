/* compute_v17_combined.m - step 17: the best results combined into one
 * program, timed from the start of the calculation to the RGB picture.
 *
 *   MODE=0 "final":   always step 8 on all cores in double (assembler bare
 *                     blocks, single rows on demand), then the colouring
 *                     on all cores. Pictures identical to the baseline.
 *   MODE=1 "preview": if float is precise enough for the view (see
 *                     float_ok below), step 13's GPU float kernel with
 *                     fewer tests and the colouring on the GPU in the same
 *                     command buffer (-DGPU_COLOR=0: colouring on all CPU
 *                     cores instead); otherwise as MODE=0.
 *   MODE=2 "hybrid":  like MODE=1, but views that need more than float are
 *                     shared: the GPU (two floats per value, step 16's
 *                     cheaper addition, fewer tests) takes chunks of rows
 *                     and the CPU cores (step 8, double) single rows, from
 *                     one shared counter; one core is left to the thread
 *                     that feeds the GPU. Experiment: the GPU's rows are
 *                     not exact, and which rows they are changes from run
 *                     to run.
 *
 * The precision criterion is generic: float has a 24-bit significand, so
 * at the largest coordinate |c| of the view neighbouring floats are
 * ulp = 2^(exponent(|c|) - 23) apart. Float is used only if the pixel
 * spacing is at least 2^bits such steps, so every pixel's c still has
 * that many bits below the pixel spacing. The hybrid mode asks for
 * FLOAT_BITS (8); the preview, which is followed by the exact final
 * picture, for PREVIEW_BITS (7, see tools/float_limit.py).
 *
 *   MODE=3 "performance baseline" (viewer): mandel_render() is MODE 0's
 *                     exact picture; mandel_render_fast(), for a view
 *                     that is still moving, takes GPU float while its
 *                     margin is >= PREVIEW_BITS, then the hybrid while
 *                     double's margin is >= HYBRID_LIMIT_BITS (two floats
 *                     have fewer bits than double), then the exact path.
 *
 * MANDEL_ROWMAP=file (hybrid) writes one byte per row: 1 = GPU, 0 = CPU.
 */
#include <math.h>
#include <stdatomic.h>

#ifndef MODE
#define MODE 0
#endif
#ifndef GPU_COLOR
#define GPU_COLOR 1
#endif
#ifndef PREVIEW_BITS
#define PREVIEW_BITS 7          /* MODE 1: the looser limit of the preview */
#endif
#ifndef HYBRID_LIMIT_BITS
#define HYBRID_LIMIT_BITS 6.0   /* MODE 3: double margin the hybrid needs:
                                   its two floats show blocks from about
                                   1.5-2 bits on (tools/precision_limit.py) */
#endif
#ifndef FLOAT_BITS
#define FLOAT_BITS 8
#endif
#ifndef GPU_ROWS
#define GPU_ROWS 32             /* rows per GPU chunk in the hybrid mode */
#endif

/* step 8: NEON, assembler bare blocks, all cores, rows on demand */
#define mandel_variant v8_variant_name
#define mandel_compute v8_mandel_compute
#define THREADS 1
#define VECS 6
#define K 8
#define ASM_BARE 1
#include "compute_v8_block.c"
#undef mandel_variant
#undef mandel_compute
#undef K

/* step 5/13/16's Metal shader source and helpers (its own setup and
 * mandel_compute are not used) */
#define mandel_variant v5_variant_name
#define mandel_compute v5_mandel_compute
#define KB 4
#include "compute_v5_metal.m"
#undef mandel_variant
#undef mandel_compute
const char *mandel_variant = VARIANT_NAME;

static id<MTLComputePipelineState> p_f32, p_df, p_col;
static id<MTLBuffer> itbuf, rgbbuf, lutbuf;
static size_t itcap;
static int lut_pal = -1;

static void setup17(void)
{
    dev = MTLCreateSystemDefaultDevice();
    queue = [dev newCommandQueue];
    MTLCompileOptions *opt = [MTLCompileOptions new];
    opt.mathMode = MTLMathModeSafe;
    opt.preprocessorMacros = @{ @"DF_ADD" : @"df_add_sloppy", @"KB" : @(KB) };
    NSError *err = nil;
    id<MTLLibrary> lib = [dev newLibraryWithSource:[NSString stringWithUTF8String:shader_src]
                                           options:opt error:&err];
    if (!lib) { fprintf(stderr, "shader: %s\n", err.localizedDescription.UTF8String); exit(1); }
    p_f32 = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"mandel_f32_block"] error:&err];
    p_df  = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"mandel_df_block"] error:&err];
    p_col = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"colorize_gpu"] error:&err];
    if (!p_f32 || !p_df || !p_col) { fprintf(stderr, "pipeline failed\n"); exit(1); }
}

static void ensure_buffers(const View *v)
{
    if (!dev) setup17();
    size_t n = (size_t)v->w * v->h;
    if (n > itcap) {
        itbuf = [dev newBufferWithLength:n * sizeof(float) options:MTLResourceStorageModeShared];
        rgbbuf = [dev newBufferWithLength:n * 3 options:MTLResourceStorageModeShared];
        itcap = n;
    }
}

static Params params(const View *v, int row0)
{
    Params p = { v->w, v->h, v->maxiter, row0, 0, 0, 0, 0, 0, 0, (float)MANDEL_BAILOUT_SQ, 0 };
    split(v->cx, &p.cx_hi, &p.cx_lo);
    split(v->cy, &p.cy_hi, &p.cy_lo);
    split(v->scale, &p.sc_hi, &p.sc_lo);
    return p;
}

static void dispatch_rows(id<MTLCommandBuffer> cb, id<MTLComputePipelineState> pipe,
                          const View *v, int row0, int rows)
{
    Params p = params(v, row0);
    id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
    [enc setComputePipelineState:pipe];
    [enc setBytes:&p length:sizeof p atIndex:0];
    [enc setBuffer:itbuf offset:0 atIndex:1];
    NSUInteger tw = pipe.threadExecutionWidth;
    NSUInteger th = pipe.maxTotalThreadsPerThreadgroup / tw;
    if (th > 8) th = 8;
    [enc dispatchThreads:MTLSizeMake(v->w, rows, 1) threadsPerThreadgroup:MTLSizeMake(tw, th, 1)];
    [enc endEncoding];
}

/* ---- the precision criterion --------------------------------------- */
static int float_ok(const View *v, int bits)
{
    double mx = fabs(v->cx) + 0.5 * v->w * v->scale;
    double my = fabs(v->cy) + 0.5 * v->h * v->scale;
    double m = mx > my ? mx : my;
    int e;
    frexp(m, &e);                               /* m = f * 2^e, 0.5 <= f < 1 */
    double ulp = ldexp(1.0, e - 1 - 23);        /* float spacing at m        */
    return v->scale >= ldexp(ulp, bits);
}

/* ---- paths ---------------------------------------------------------- */
static void gpu_float(const View *v, float *out, uint8_t *rgb, int palette,
                      double period, double offset)
{
    @autoreleasepool {
        ensure_buffers(v);
        int n = v->w * v->h;
        id<MTLCommandBuffer> cb = [queue commandBuffer];
        dispatch_rows(cb, p_f32, v, 0, v->h);
        if (rgb && GPU_COLOR) {
            if (palette != lut_pal) {
                lutbuf = [dev newBufferWithBytes:palette_lut(palette) length:3 * PALETTE_LUT_N
                                         options:MTLResourceStorageModeShared];
                lut_pal = palette;
            }
            struct { int n, lut_n; float k, off; } c =
                { n, PALETTE_LUT_N, (float)(PALETTE_LUT_N / period), (float)(offset * PALETTE_LUT_N) };
            id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
            [enc setComputePipelineState:p_col];
            [enc setBytes:&c length:sizeof c atIndex:0];
            [enc setBuffer:itbuf offset:0 atIndex:1];
            [enc setBuffer:lutbuf offset:0 atIndex:2];
            [enc setBuffer:rgbbuf offset:0 atIndex:3];
            [enc dispatchThreads:MTLSizeMake(n, 1, 1)
           threadsPerThreadgroup:MTLSizeMake(p_col.maxTotalThreadsPerThreadgroup, 1, 1)];
            [enc endEncoding];
        }
        [cb commit];
        [cb waitUntilCompleted];
        memcpy(out, itbuf.contents, (size_t)n * sizeof(float));
        if (rgb) {
            if (GPU_COLOR) memcpy(rgb, rgbbuf.contents, (size_t)n * 3);
            else colorize_parallel(out, rgb, n, palette, period, offset);
        }
    }
}

/* hybrid: the GPU takes chunks of GPU_ROWS rows from the shared pixel
 * counter (two command buffers in flight), the CPU threads single rows */
static void *cpu_worker(void *arg) { run(arg); return NULL; }

static void hybrid(const View *v, float *out)
{
    @autoreleasepool {
        ensure_buffers(v);
        Job job = { .v = v, .out = out };
        atomic_init(&job.next_px, 0);
        /* one core less for the CPU rows: the thread that feeds the GPU
         * needs a core of its own to submit the next chunk in time (with
         * all cores busy it got 90-160 of 600 deep rows, with one core
         * free 230-250, and the picture took 27-29 instead of 32-37 ms) */
        int T = thread_count() - 1;
        if (T < 1) T = 1;
        Src src[MAX_THREADS];
        pthread_t th[MAX_THREADS];
        for (int t = 0; t < T; t++) {
            src[t] = (Src){ .v = v, .out = out, .next = 0, .end = 0, .job = &job, .t = t };
            pthread_create(&th[t], NULL, cpu_worker, &src[t]);
        }
        const long W = v->w, total = W * v->h;
        uint8_t *rowmap = getenv("MANDEL_ROWMAP") ? calloc(v->h, 1) : NULL;
        id<MTLCommandBuffer> fly[2] = { nil, nil };
        int frow[2] = { 0, 0 }, frows[2] = { 0, 0 };
        for (int k = 0; ; k ^= 1) {
            if (fly[k]) {                              /* collect older chunk */
                [fly[k] waitUntilCompleted];
                memcpy(out + frow[k] * W, (float *)itbuf.contents + frow[k] * W,
                       (size_t)frows[k] * W * sizeof(float));
                fly[k] = nil;
            }
            long left = (total - atomic_load(&job.next_px)) / W;
            long want = left / (T + 2) < GPU_ROWS ? left / (T + 2) : GPU_ROWS;
            if (want < 1) want = 1;                    /* smaller near the end */
            long p = atomic_fetch_add(&job.next_px, want * W);
            if (p >= total) {                          /* drain the other one */
                int o = k ^ 1;
                if (fly[o]) {
                    [fly[o] waitUntilCompleted];
                    memcpy(out + frow[o] * W, (float *)itbuf.contents + frow[o] * W,
                           (size_t)frows[o] * W * sizeof(float));
                }
                break;
            }
            int r0 = (int)(p / W), rows = (int)((p + want * W < total ? want * W : total - p) / W);
            if (rowmap) memset(rowmap + r0, 1, rows);
            fly[k] = [queue commandBuffer];
            dispatch_rows(fly[k], p_df, v, r0, rows);
            [fly[k] commit];
            frow[k] = r0; frows[k] = rows;
        }
        for (int t = 0; t < T; t++) pthread_join(th[t], NULL);
        if (rowmap) {
            FILE *f = fopen(getenv("MANDEL_ROWMAP"), "wb");
            if (f) { fwrite(rowmap, 1, v->h, f); fclose(f); }
            free(rowmap);
        }
    }
}

void mandel_render(const View *v, float *out, uint8_t *rgb, int palette,
                   double period, double offset)
{
    int n = v->w * v->h;
    if ((MODE == 1 || MODE == 2) && float_ok(v, MODE == 1 ? PREVIEW_BITS : FLOAT_BITS)) {
        gpu_float(v, out, rgb, palette, period, offset);
        return;
    }
    if (MODE == 2) hybrid(v, out);
    else v8_mandel_compute(v, out);
    if (rgb) colorize_parallel(out, rgb, n, palette, period, offset);
}

void mandel_compute(const View *v, float *out)
{
    mandel_render(v, out, NULL, 0, 6.0, 0.0);
}

#if MODE == 3
int mandel_render_fast(const View *v, float *out, uint8_t *rgb, int palette,
                       double period, double offset, const char **how)
{
    const char *dummy;
    if (!how) how = &dummy;
    if (view_margin_bits(v, 24) >= PREVIEW_BITS) {
        gpu_float(v, out, rgb, palette, period, offset);
        *how = "GPU float";
        return 0;
    }
    if (view_margin_bits(v, 53) >= HYBRID_LIMIT_BITS) {
        hybrid(v, out);
        if (rgb) colorize_parallel(out, rgb, v->w * v->h, palette, period, offset);
        *how = "GPU+CPU";
        return 0;
    }
    mandel_render(v, out, rgb, palette, period, offset);
    *how = "exact";
    return 1;
}
#endif
