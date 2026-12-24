//! compute_v10_rust.rs - open point 2: what paid off in C, in Rust.
//!
//! The same kernels as the C versions, with the same NEON intrinsics
//! (core::arch::aarch64 has the same names as arm_neon.h) and the same
//! fused operations, so every pixel rounds exactly like the baseline.
//! Built with --cfg switches into four variants:
//!
//!   (none)              step 3: 4 vectors = 8 pixels in flight, every
//!                       iteration tested (C: v3_neon8)
//!   --cfg threads       the same on all cores, one row at a time from a
//!                       shared counter (C: v4_dynamic)
//!   --cfg block         step 8: blocks of K iterations run bare, tested
//!                       once at the end, repeated carefully if a lane
//!                       finished in them; 6 vectors (C: v8_block)
//!   --cfg block --cfg threads
//!                       step 8 on all cores (C: v8_block_threads)
//!
//! Exports the C interface (mandel_compute, mandel_variant) like step 6.
#![allow(non_upper_case_globals)]

use core::arch::aarch64::*;
use std::os::raw::{c_char, c_int};

#[repr(C)]
pub struct View {
    w: c_int,
    h: c_int,
    cx: f64,
    cy: f64,
    scale: f64,
    maxiter: c_int,
}

const BAILOUT_SQ: f64 = 256.0 * 256.0;

#[repr(transparent)]
pub struct Name(*const c_char);
unsafe impl Sync for Name {}

#[no_mangle]
pub static mandel_variant: Name =
    Name(concat!(env!("VARIANT_NAME"), "\0").as_ptr() as *const c_char);

#[cfg(not(block))]
const VECS: usize = 4; // step 3 / step 4: 8 pixels
#[cfg(block)]
const VECS: usize = 6; // step 8's best: 12 pixels
const LANES: usize = 2 * VECS;
const K: usize = 8; // iterations per block (both schemes)

// ---- pixel coordinates and colouring, rounded like clang's C ----------
#[inline(always)]
fn view_re(v: &View, px: f64) -> f64 {
    let t = (-(v.w as f64)).mul_add(0.5, px) + 0.5;
    t.mul_add(v.scale, v.cx)
}
#[inline(always)]
fn view_im(v: &View, py: f64) -> f64 {
    let t = (-(v.h as f64)).mul_add(0.5, py) + 0.5;
    (-t).mul_add(v.scale, v.cy)
}
#[inline(always)]
fn r2(x: f64, y: f64) -> f64 {
    x.mul_add(x, y * y)
}
fn finish(x: f64, y: f64, n: i64, maxiter: i64) -> f32 {
    if n >= maxiter {
        return -1.0;
    }
    let log_zn = r2(x, y).ln() * 0.5;
    let nu = n as f64 + 1.0 - log_zn.log2();
    (if nu < 0.0 { 0.0 } else { nu }) as f32
}

// ---- where pixels come from: all of them, or rows on demand -----------
struct Src<'a> {
    v: &'a View,
    next: i64,
    end: i64,
    #[cfg(threads)]
    row: &'a std::sync::atomic::AtomicI64,
}

impl Src<'_> {
    #[inline]
    fn take(&mut self) -> Option<i64> {
        if self.next == self.end {
            #[cfg(threads)]
            {
                use std::sync::atomic::Ordering::Relaxed;
                let r = self.row.fetch_add(1, Relaxed);
                if r >= self.v.h as i64 {
                    return None;
                }
                self.next = r * self.v.w as i64;
                self.end = self.next + self.v.w as i64;
            }
            #[cfg(not(threads))]
            return None;
        }
        self.next += 1;
        Some(self.next - 1)
    }
}

/// The output buffer, shared by the threads; each pixel is written once.
#[derive(Clone, Copy)]
struct Out(*mut f32);
unsafe impl Send for Out {}
unsafe impl Sync for Out {}

/// Lane state as plain arrays (like the C code), loaded into vectors
/// for each block.
#[repr(C, align(16))]
struct Lanes {
    x: [f64; LANES],
    y: [f64; LANES],
    cx: [f64; LANES],
    cy: [f64; LANES],
    zx: [f64; LANES],
    zy: [f64; LANES],
    n: [i64; LANES],
}

#[inline(always)]
unsafe fn ld(a: &[f64; LANES], j: usize) -> float64x2_t {
    vld1q_f64(a.as_ptr().add(2 * j))
}
#[inline(always)]
unsafe fn st(a: &mut [f64; LANES], j: usize, v: float64x2_t) {
    vst1q_f64(a.as_mut_ptr().add(2 * j), v)
}

/// K careful iterations: every iteration tests every lane, the result is
/// frozen once a lane escapes or reaches maxiter (step 3's block).
#[inline(always)]
unsafe fn careful_block(s: &mut Lanes, maxiter: i64) {
    let bail = vdupq_n_f64(BAILOUT_SQ);
    let maxv = vdupq_n_s64(maxiter);
    let z = vdupq_n_f64(0.0);
    let (mut x, mut y, mut cx, mut cy, mut zx, mut zy) = ([z; VECS], [z; VECS], [z; VECS], [z; VECS], [z; VECS], [z; VECS]);
    let mut n = [vdupq_n_s64(0); VECS];
    for j in 0..VECS {
        x[j] = ld(&s.x, j);
        y[j] = ld(&s.y, j);
        cx[j] = ld(&s.cx, j);
        cy[j] = ld(&s.cy, j);
        #[cfg(block)]
        {
            zx[j] = x[j];
            zy[j] = y[j];
        }
        #[cfg(not(block))]
        {
            zx[j] = ld(&s.zx, j);
            zy[j] = ld(&s.zy, j);
        }
        n[j] = vld1q_s64(s.n.as_ptr().add(2 * j));
    }
    for _ in 0..K {
        for j in 0..VECS {
            let yy = vmulq_f64(y[j], y[j]);
            let r2 = vfmaq_f64(yy, x[j], x[j]);
            let act = vandq_u64(vcleq_f64(r2, bail), vcltq_s64(n[j], maxv));
            let xt = vsubq_f64(cx[j], vfmsq_f64(yy, x[j], x[j])); // cx - (yy - x*x)
            let yt = vfmaq_f64(cy[j], vaddq_f64(x[j], x[j]), y[j]); // (2x)*y + cy
            x[j] = xt;
            y[j] = yt;
            zx[j] = vbslq_f64(act, xt, zx[j]);
            zy[j] = vbslq_f64(act, yt, zy[j]);
            n[j] = vsubq_s64(n[j], vreinterpretq_s64_u64(act));
        }
    }
    for j in 0..VECS {
        st(&mut s.x, j, x[j]);
        st(&mut s.y, j, y[j]);
        st(&mut s.zx, j, zx[j]);
        st(&mut s.zy, j, zy[j]);
        vst1q_s64(s.n.as_mut_ptr().add(2 * j), n[j]);
    }
}

/// Up to maxblocks blocks of K bare iterations (only z = z^2 + c), as
/// long as every lane passes the single test at the end of each block.
/// The values at the start of each block are stored, so a failed block
/// can be repeated carefully. Returns the number of blocks that passed.
#[cfg(block)]
#[inline(always)]
unsafe fn bare_run(s: &mut Lanes, maxblocks: i64) -> i64 {
    let bail = vdupq_n_f64(BAILOUT_SQ);
    let z = vdupq_n_f64(0.0);
    let (mut x, mut y, mut y2, mut cx, mut cy) = ([z; VECS], [z; VECS], [z; VECS], [z; VECS], [z; VECS]);
    for j in 0..VECS {
        x[j] = ld(&s.x, j);
        y[j] = ld(&s.y, j);
        cx[j] = ld(&s.cx, j);
        cy[j] = ld(&s.cy, j);
        y2[j] = vaddq_f64(y[j], y[j]); // 2y, exact
    }
    let mut b = 0;
    while b < maxblocks {
        for j in 0..VECS {
            st(&mut s.x, j, x[j]);
            st(&mut s.y, j, y[j]);
        }
        for _ in 0..K {
            for j in 0..VECS {
                let yy = vmulq_f64(y[j], y[j]);
                let xt = vsubq_f64(cx[j], vfmsq_f64(yy, x[j], x[j]));
                y[j] = vfmaq_f64(cy[j], x[j], y2[j]); // x*(2y) + cy
                x[j] = xt;
                y2[j] = vaddq_f64(y[j], y[j]);
            }
        }
        let mut ok = vdupq_n_u64(!0);
        for j in 0..VECS {
            let r2 = vfmaq_f64(vmulq_f64(y[j], y[j]), x[j], x[j]);
            ok = vandq_u64(ok, vcleq_f64(r2, bail)); // false for NaN too
        }
        if vgetq_lane_u64::<0>(ok) & vgetq_lane_u64::<1>(ok) == 0 {
            return b; // s.x, s.y: start of this block
        }
        b += 1;
    }
    for j in 0..VECS {
        st(&mut s.x, j, x[j]);
        st(&mut s.y, j, y[j]);
    }
    b
}

/// One thread's work: keep LANES pixels in flight until the source is empty.
fn run(src: &mut Src, out: Out) {
    let v = src.v;
    let w = v.w as i64;
    let maxiter = v.maxiter as i64;
    let mut s = Lanes {
        x: [0.0; LANES],
        y: [0.0; LANES],
        cx: [0.0; LANES],
        cy: [0.0; LANES],
        zx: [0.0; LANES],
        zy: [0.0; LANES],
        n: [maxiter; LANES],
    };
    let mut id = [-1i64; LANES];
    let mut live = false;
    for k in 0..LANES {
        if let Some(p) = src.take() {
            id[k] = p;
            s.cx[k] = view_re(v, (p % w) as f64);
            s.cy[k] = view_im(v, (p / w) as f64);
            s.n[k] = 0;
            live = true;
        }
    }
    while live {
        #[cfg(block)]
        {
            // bare blocks while no lane can reach maxiter or escape
            let mut budget = maxiter;
            for k in 0..LANES {
                if id[k] >= 0 && maxiter - s.n[k] < budget {
                    budget = maxiter - s.n[k];
                }
            }
            let nb = unsafe { bare_run(&mut s, budget / K as i64) };
            for k in 0..LANES {
                if id[k] >= 0 {
                    s.n[k] += nb * K as i64;
                }
            }
        }
        unsafe { careful_block(&mut s, maxiter) };

        // finished lanes: write the pixel, take the next one
        live = false;
        for k in 0..LANES {
            if id[k] < 0 {
                continue;
            }
            if r2(s.zx[k], s.zy[k]) <= BAILOUT_SQ && s.n[k] < maxiter {
                live = true;
                continue;
            }
            unsafe { *out.0.add(id[k] as usize) = finish(s.zx[k], s.zy[k], s.n[k], maxiter) };
            s.x[k] = 0.0;
            s.y[k] = 0.0;
            s.zx[k] = 0.0;
            s.zy[k] = 0.0;
            match src.take() {
                Some(p) => {
                    id[k] = p;
                    s.cx[k] = view_re(v, (p % w) as f64);
                    s.cy[k] = view_im(v, (p / w) as f64);
                    s.n[k] = 0;
                    live = true;
                }
                None => {
                    id[k] = -1;
                    s.n[k] = maxiter;
                }
            }
        }
    }
}

#[cfg(threads)]
fn thread_count() -> usize {
    std::env::var("MANDEL_THREADS")
        .ok()
        .and_then(|s| s.parse::<usize>().ok())
        .filter(|&n| n > 0)
        .unwrap_or_else(|| std::thread::available_parallelism().map_or(1, |n| n.get()))
        .min(64)
}

#[no_mangle]
pub unsafe extern "C" fn mandel_compute(v: *const View, out: *mut f32) {
    let v = &*v;
    let out = Out(out);
    #[cfg(not(threads))]
    {
        let mut src = Src { v, next: 0, end: v.w as i64 * v.h as i64 };
        run(&mut src, out);
    }
    #[cfg(threads)]
    {
        let row = std::sync::atomic::AtomicI64::new(0);
        let t = thread_count();
        std::thread::scope(|sc| {
            for _ in 1..t {
                let row = &row;
                sc.spawn(move || run(&mut Src { v, next: 0, end: 0, row }, out));
            }
            run(&mut Src { v, next: 0, end: 0, row: &row }, out);
        });
    }
}
