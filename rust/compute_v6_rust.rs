//! compute_v6_rust.rs - the baseline (src/compute_v0_naive.c) in Rust.
//!
//! A direct translation: one pixel at a time, one thread, f64, the same
//! loop and the same smooth colouring. Built as a static library that
//! exports the same C interface (mandel_compute, mandel_variant), so it
//! links into the same bench / render / viewer front ends as the C code.
//!
//! Rust does not fuse a * b + c into one fused multiply-add instruction
//! on its own (C with clang does by default). With --cfg fma every place
//! where clang fuses (pixel coordinates, escape test, both updates) is
//! written with mul_add, so it rounds exactly like the C code.
#![allow(non_upper_case_globals)]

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

const MANDEL_BAILOUT_SQ: f64 = 256.0 * 256.0;

#[repr(transparent)]
pub struct Name(*const c_char);
unsafe impl Sync for Name {}

// set by the Makefile: VARIANT_NAME=v6_rust_O3 rustc ...
#[no_mangle]
pub static mandel_variant: Name =
    Name(concat!(env!("VARIANT_NAME"), "\0").as_ptr() as *const c_char);

#[cfg(not(fma))]
fn view_re(v: &View, px: f64) -> f64 {
    v.cx + (px - v.w as f64 * 0.5 + 0.5) * v.scale
}
#[cfg(not(fma))]
fn view_im(v: &View, py: f64) -> f64 {
    v.cy - (py - v.h as f64 * 0.5 + 0.5) * v.scale
}
#[cfg(not(fma))]
fn r2(x: f64, y: f64) -> f64 {
    x * x + y * y
}

#[cfg(fma)]
fn view_re(v: &View, px: f64) -> f64 {
    let t = (-(v.w as f64)).mul_add(0.5, px) + 0.5; // clang: fmsub, fadd
    t.mul_add(v.scale, v.cx) //                        clang: fmadd
}
#[cfg(fma)]
fn view_im(v: &View, py: f64) -> f64 {
    let t = (-(v.h as f64)).mul_add(0.5, py) + 0.5;
    (-t).mul_add(v.scale, v.cy) //                     clang: fmsub
}
#[cfg(fma)]
fn r2(x: f64, y: f64) -> f64 {
    x.mul_add(x, y * y) //                             clang: fmadd
}

#[no_mangle]
pub unsafe extern "C" fn mandel_compute(v: *const View, out: *mut f32) {
    let v = &*v;
    let out = std::slice::from_raw_parts_mut(out, (v.w * v.h) as usize);
    for py in 0..v.h {
        for px in 0..v.w {
            let x0 = view_re(v, px as f64);
            let y0 = view_im(v, py as f64);
            let mut x = 0.0f64;
            let mut y = 0.0f64;
            let mut n = 0;

            while r2(x, y) <= MANDEL_BAILOUT_SQ && n < v.maxiter {
                #[cfg(not(fma))]
                let xt = x * x - y * y + x0;
                #[cfg(not(fma))]
                {
                    y = 2.0 * x * y + y0;
                }
                #[cfg(fma)]
                let xt = x.mul_add(x, -(y * y)) + x0; // like clang: fnmsub + fadd
                #[cfg(fma)]
                {
                    y = (2.0 * x).mul_add(y, y0); // like clang: fmadd
                }
                x = xt;
                n += 1;
            }

            let result = if n >= v.maxiter {
                -1.0f32 // inside the set
            } else {
                // continuous iteration count: nu = n + 1 - log2(log|z|)
                let log_zn = r2(x, y).ln() * 0.5;
                let nu = n as f64 + 1.0 - log_zn.log2();
                (if nu < 0.0 { 0.0 } else { nu }) as f32
            };
            out[(py * v.w + px) as usize] = result;
        }
    }
}
