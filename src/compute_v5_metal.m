/* compute_v5_metal.m - step 5: the GPU (Metal compute shader).
 *
 * One GPU thread per pixel; the GPU schedules the threads itself. The
 * Apple GPU has no double precision, so there are two kernels:
 *
 *   PREC=1  float (24-bit mantissa). Fast, but in deep zooms
 *           neighbouring pixels get the same c and the picture breaks up.
 *   PREC=2  "double-float": every value is an unevaluated sum hi + lo of
 *           two floats (about 48 bits). The error-free transformations
 *           (two-sum, fma-based two-product) only work if the compiler
 *           does not reorder floating-point operations, so the shader is
 *           compiled with MTLMathModeSafe. Build with -DMATH_FAST to see
 *           what fast math does to it.
 *
 * Setup (device, queue, shader compile, pipeline) happens once, on the
 * first call. Each call then fills the parameters, dispatches, waits for
 * the GPU and copies the result into out[]. With MANDEL_TIMING=1 the
 * setup steps and the parts of each call are printed to stderr.
 *
 * Generic technique: a data-parallel kernel on the GPU, plus extended
 * precision by float-float arithmetic. Nothing Mandelbrot-specific.
 *
 * Open point 4 (-DKB=n, n > 0): step 8's method on the GPU. Each thread
 * first runs blocks of n iterations "bare", with the escape test and
 * the counting left out, and tests once at the end of each block. If the
 * pixel finished inside the block (or within n of maxiter), it goes back
 * to the z saved at the block start and continues with the normal loop,
 * which gives exactly step 5's count and final z. The bare iterations
 * are written with the same expressions as the normal loop, so the
 * pictures stay identical to step 5's (checked, not just intended).
 */
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "mandel.h"

#ifndef PREC
#define PREC 1
#endif
#ifndef KB
#define KB 0                   /* > 0: bare blocks of KB iterations */
#endif
#ifndef VARIANT_NAME
#define VARIANT_NAME "v5_metal"
#endif
const char *mandel_variant = VARIANT_NAME;

typedef struct {               /* must match Params in the shader */
    int w, h, maxiter, row0;   /* row0: first row (block kernels, step 17) */
    float cx_hi, cx_lo, cy_hi, cy_lo;
    float sc_hi, sc_lo, bail, pad2;
} Params;

#define STR(...) #__VA_ARGS__
static const char *shader_src = "#include <metal_stdlib>\nusing namespace metal;\n" STR(
struct Params { int w, h, maxiter, row0; float cx_hi, cx_lo, cy_hi, cy_lo;
                float sc_hi, sc_lo, bail, pad2; };

static float smooth(float r2, int n, int maxiter) {
    if (n >= maxiter) return -1.0f;
    float nu = float(n) + 1.0f - log2(log(r2) * 0.5f);
    return max(nu, 0.0f);
}

/* ---- single precision ------------------------------------------------ */
kernel void mandel_f32(constant Params &p [[buffer(0)]],
                       device float *out [[buffer(1)]],
                       uint2 gid [[thread_position_in_grid]]) {
    if (gid.x >= uint(p.w) || gid.y >= uint(p.h)) return;
    float c_re = p.cx_hi + (float(gid.x) - p.w * 0.5f + 0.5f) * p.sc_hi;
    float c_im = p.cy_hi - (float(gid.y) - p.h * 0.5f + 0.5f) * p.sc_hi;
    float x = 0.0f, y = 0.0f, r2 = 0.0f;
    int n = 0;
    while (n < p.maxiter) {
        float xx = x * x, yy = y * y;
        r2 = xx + yy;
        if (r2 > p.bail) break;
        y = 2.0f * x * y + c_im;
        x = xx - yy + c_re;
        n++;
    }
    out[gid.y * p.w + gid.x] = smooth(x * x + y * y, n, p.maxiter);
}

/* ---- single precision, bare blocks of KB iterations ----------------- */
kernel void mandel_f32_block(constant Params &p [[buffer(0)]],
                             device float *out [[buffer(1)]],
                             uint2 gid [[thread_position_in_grid]]) {
    uint gy = gid.y + uint(p.row0);                /* rows row0 ...      */
    if (gid.x >= uint(p.w) || gy >= uint(p.h)) return;
    float c_re = p.cx_hi + (float(gid.x) - p.w * 0.5f + 0.5f) * p.sc_hi;
    float c_im = p.cy_hi - (float(gy) - p.h * 0.5f + 0.5f) * p.sc_hi;
    float x = 0.0f, y = 0.0f, r2 = 0.0f;
    int n = 0;
    while (n + KB <= p.maxiter) {                   /* bare blocks        */
        float sx = x, sy = y;
        for (int k = 0; k < KB; k++) {
            float xx = x * x, yy = y * y;
            y = 2.0f * x * y + c_im;
            x = xx - yy + c_re;
        }
        float xx = x * x, yy = y * y;
        if (!(xx + yy <= p.bail)) { x = sx; y = sy; break; }  /* NaN too */
        n += KB;
    }
    while (n < p.maxiter) {                         /* step 5's loop      */
        float xx = x * x, yy = y * y;
        r2 = xx + yy;
        if (r2 > p.bail) break;
        y = 2.0f * x * y + c_im;
        x = xx - yy + c_re;
        n++;
    }
    out[gy * p.w + gid.x] = smooth(x * x + y * y, n, p.maxiter);
}

/* ---- double-float: value = hi + lo ----------------------------------- */
static float2 two_sum(float a, float b) {          /* exact a + b        */
    float s = a + b, bb = s - a;
    return float2(s, (a - (s - bb)) + (b - bb));
}
static float2 quick_two_sum(float a, float b) {    /* exact, |a| >= |b|  */
    float s = a + b;
    return float2(s, b - (s - a));
}
static float2 df_add(float2 a, float2 b) {
    float2 s = two_sum(a.x, b.x), t = two_sum(a.y, b.y);
    s.y += t.x;  s = quick_two_sum(s.x, s.y);
    s.y += t.y;  return quick_two_sum(s.x, s.y);
}
static float2 df_add_sloppy(float2 a, float2 b) {  /* cheaper, less exact */
    float2 s = two_sum(a.x, b.x);
    s.y += a.y + b.y;
    return quick_two_sum(s.x, s.y);
}
static float2 df_mul(float2 a, float2 b) {
    float p = a.x * b.x, e = fma(a.x, b.x, -p);     /* exact product      */
    e = fma(a.x, b.y, fma(a.y, b.x, e));
    return quick_two_sum(p, e);
}
static float2 df_mulf(float2 a, float b) {
    float p = a.x * b, e = fma(a.x, b, -p);
    e = fma(a.y, b, e);
    return quick_two_sum(p, e);
}

kernel void mandel_df(constant Params &p [[buffer(0)]],
                      device float *out [[buffer(1)]],
                      uint2 gid [[thread_position_in_grid]]) {
    if (gid.x >= uint(p.w) || gid.y >= uint(p.h)) return;
    float2 sc = float2(p.sc_hi, p.sc_lo);
    float2 c_re = df_add(float2(p.cx_hi, p.cx_lo),
                         df_mulf(sc, float(gid.x) - p.w * 0.5f + 0.5f));
    float2 c_im = df_add(float2(p.cy_hi, p.cy_lo),
                         df_mulf(sc, -(float(gid.y) - p.h * 0.5f + 0.5f)));
    float2 x = float2(0.0f), y = float2(0.0f);
    int n = 0;
    while (n < p.maxiter) {
        float2 xx = df_mul(x, x), yy = df_mul(y, y);
        if (xx.x + yy.x > p.bail) break;
        float2 xy = df_mul(x, y);
        x = DF_ADD(DF_ADD(xx, -yy), c_re);
        y = DF_ADD(xy * 2.0f, c_im);                 /* *2 is exact        */
        n++;
    }
    out[gid.y * p.w + gid.x] = smooth(x.x * x.x + y.x * y.x, n, p.maxiter);
}

/* ---- double-float, bare blocks of KB iterations ---------------------- */
kernel void mandel_df_block(constant Params &p [[buffer(0)]],
                            device float *out [[buffer(1)]],
                            uint2 gid [[thread_position_in_grid]]) {
    uint gy = gid.y + uint(p.row0);                /* rows row0 ...      */
    if (gid.x >= uint(p.w) || gy >= uint(p.h)) return;
    float2 sc = float2(p.sc_hi, p.sc_lo);
    float2 c_re = df_add(float2(p.cx_hi, p.cx_lo),
                         df_mulf(sc, float(gid.x) - p.w * 0.5f + 0.5f));
    float2 c_im = df_add(float2(p.cy_hi, p.cy_lo),
                         df_mulf(sc, -(float(gy) - p.h * 0.5f + 0.5f)));
    float2 x = float2(0.0f), y = float2(0.0f);
    int n = 0;
    while (n + KB <= p.maxiter) {                   /* bare blocks        */
        float2 sx = x, sy = y;
        for (int k = 0; k < KB; k++) {
            float2 xx = df_mul(x, x), yy = df_mul(y, y);
            float2 xy = df_mul(x, y);
            x = DF_ADD(DF_ADD(xx, -yy), c_re);
            y = DF_ADD(xy * 2.0f, c_im);
        }
        float2 xx = df_mul(x, x), yy = df_mul(y, y);
        if (!(xx.x + yy.x <= p.bail)) { x = sx; y = sy; break; }
        n += KB;
    }
    while (n < p.maxiter) {                         /* step 5's loop      */
        float2 xx = df_mul(x, x), yy = df_mul(y, y);
        if (xx.x + yy.x > p.bail) break;
        float2 xy = df_mul(x, y);
        x = DF_ADD(DF_ADD(xx, -yy), c_re);
        y = DF_ADD(xy * 2.0f, c_im);
        n++;
    }
    out[gy * p.w + gid.x] = smooth(x.x * x.x + y.x * y.x, n, p.maxiter);
}

/* ---- colouring (step 17): colorize() of palette.c in float ---------- */
struct CParams { int n, lut_n; float k, off; };
kernel void colorize_gpu(constant CParams &c [[buffer(0)]],
                         device const float *it [[buffer(1)]],
                         device const uchar *lut [[buffer(2)]],
                         device uchar *rgb [[buffer(3)]],
                         uint i [[thread_position_in_grid]]) {
    if (i >= uint(c.n)) return;
    float v = it[i];
    uint o = 3 * i;
    if (v < 0.0f) { rgb[o] = 0; rgb[o + 1] = 0; rgb[o + 2] = 0; return; }
    float t = sqrt(v) * c.k + c.off;
    float fl = floor(t), f = t - fl;
    int i0 = ((int(fl) % c.lut_n) + c.lut_n) % c.lut_n;
    int i1 = (i0 + 1) % c.lut_n;
    for (int ch = 0; ch < 3; ch++) {
        float a = float(lut[3 * i0 + ch]), b = float(lut[3 * i1 + ch]);
        rgb[o + ch] = uchar(a + (b - a) * f);
    }
}
);

static id<MTLDevice> dev;
static id<MTLCommandQueue> queue;
static id<MTLComputePipelineState> kpipe;
static id<MTLBuffer> outbuf;
static size_t outcap;
static int timing = -1;

static void split(double d, float *hi, float *lo)
{
    *hi = (float)d;
    *lo = (float)(d - (double)*hi);
}

static void setup(void)
{
    double t0 = now_sec();
    dev = MTLCreateSystemDefaultDevice();
    queue = [dev newCommandQueue];
    double t1 = now_sec();
    MTLCompileOptions *opt = [MTLCompileOptions new];
#ifdef MATH_FAST
    opt.mathMode = MTLMathModeFast;
#else
    opt.mathMode = MTLMathModeSafe;
#endif
#ifdef DF_SLOPPY
    NSString *dfadd = @"df_add_sloppy";
#else
    NSString *dfadd = @"df_add";
#endif
    opt.preprocessorMacros = @{ @"DF_ADD" : dfadd, @"KB" : @(KB > 0 ? KB : 1) };
    NSError *err = nil;
    NSString *src = [NSString stringWithUTF8String:shader_src];
    if (getenv("MANDEL_COLD"))       /* unique text: bypass the shader cache */
        src = [NSString stringWithFormat:@"/* %d %f */\n%@", getpid(), now_sec(), src];
    id<MTLLibrary> lib = [dev newLibraryWithSource:src
                                           options:opt error:&err];
    if (!lib) { fprintf(stderr, "shader: %s\n", err.localizedDescription.UTF8String); exit(1); }
    double t2 = now_sec();
    NSString *kname = PREC == 2 ? @"mandel_df" : @"mandel_f32";
    if (KB > 0) kname = [kname stringByAppendingString:@"_block"];
    id<MTLFunction> fn = [lib newFunctionWithName:kname];
    kpipe = [dev newComputePipelineStateWithFunction:fn error:&err];
    if (!kpipe) { fprintf(stderr, "pipeline: %s\n", err.localizedDescription.UTF8String); exit(1); }
    double t3 = now_sec();
    if (timing)
        fprintf(stderr, "setup_ms device+queue %.2f compile %.2f pipeline %.2f (%s, simd width %lu)\n",
                (t1 - t0) * 1e3, (t2 - t1) * 1e3, (t3 - t2) * 1e3,
                dev.name.UTF8String, (unsigned long)kpipe.threadExecutionWidth);
}

void mandel_compute(const View *v, float *out)
{
    @autoreleasepool {
        if (timing < 0) timing = getenv("MANDEL_TIMING") != NULL;
        if (!kpipe) setup();
        double t0 = now_sec();
        size_t bytes = (size_t)v->w * v->h * sizeof(float);
        if (bytes > outcap) {
            outbuf = [dev newBufferWithLength:bytes options:MTLResourceStorageModeShared];
            outcap = bytes;
        }
        Params p = { v->w, v->h, v->maxiter, 0, 0, 0, 0, 0, 0, 0,
                     (float)MANDEL_BAILOUT_SQ, 0 };
        split(v->cx, &p.cx_hi, &p.cx_lo);
        split(v->cy, &p.cy_hi, &p.cy_lo);
        split(v->scale, &p.sc_hi, &p.sc_lo);

        id<MTLCommandBuffer> cb = [queue commandBuffer];
        id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
        [enc setComputePipelineState:kpipe];
        [enc setBytes:&p length:sizeof p atIndex:0];
        [enc setBuffer:outbuf offset:0 atIndex:1];
        NSUInteger tw = kpipe.threadExecutionWidth;
        NSUInteger th = kpipe.maxTotalThreadsPerThreadgroup / tw;
        if (th > 8) th = 8;
        [enc dispatchThreads:MTLSizeMake(v->w, v->h, 1)
       threadsPerThreadgroup:MTLSizeMake(tw, th, 1)];
        [enc endEncoding];
        double t1 = now_sec();
        [cb commit];
        [cb waitUntilCompleted];
        double t2 = now_sec();
        memcpy(out, outbuf.contents, bytes);    /* result readable by the CPU */
        double t3 = now_sec();
        if (timing)
            fprintf(stderr, "call_ms encode %.3f submit+gpu+wait %.3f gpu %.3f copy %.3f total %.3f\n",
                    (t1 - t0) * 1e3, (t2 - t1) * 1e3, (cb.GPUEndTime - cb.GPUStartTime) * 1e3,
                    (t3 - t2) * 1e3, (t3 - t0) * 1e3);
    }
}
