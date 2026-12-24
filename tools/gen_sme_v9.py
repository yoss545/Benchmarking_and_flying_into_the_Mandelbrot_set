#!/usr/bin/env python3
"""gen_sme_v9.py - writes src/mandel_sme_v9.S, step 9's bare blocks on the
M4's matrix unit (SME2, 64-bit floating point), one function per number of
groups G = 1..4 (32 lanes per group):

    void v9_sme_run_g<G>(SmeLanes *s, long k, long nblocks)

Runs nblocks blocks of k bare iterations (k even) on all lanes, without
looking at any result: for every block b it stores z at its start in
s->su[b], s->sy[b] and |z|^2 at its end in s->r2[b]; z after the last
block goes to s->u, s->y (u = -x, see below). The C code then finds the
lanes that escaped (r2 > 65536 or NaN in the last block; once a lane has
escaped it fails every later test, see compute_v8_block.c) and the first
block where each of them failed, and repeats that block carefully.
Not looking at the results inside the kernel matters: getting a compare
result from the matrix unit back to the core costs about 100 cycles, and
returning to C at every block that has an escaped lane costs even more.

Why this shape (numbers in results/sme_speed_step9.csv):
- Streaming SVE arithmetic on Z registers is slow on the M4 (8 doubles per
  4.5 cycles). The fast path is the ZA array: multiply-adds "ZA += Zn*Zm",
  adds "ZA += Zn" and moves "ZA <- Zn" on groups of 4 vectors (32 doubles).
- Results have to come back from ZA to Z registers to be used as factors;
  those moves (32 doubles per 4.5 cycles) are the bottleneck, so the loop
  needs only 3 moves out per iteration and keeps y in Z registers.
- One iteration with the baseline's rounding, u = -x, w = 2y:
      A = y0;  A -= u*w                 y' = fma(x, 2y, y0)
      B = 0;   B += y*y                 yy = y*y
               B -= u*u                 yy - x*x   = -(fnmsub(x,x,yy))
               B -= x0                  -(x*x - yy + x0) = -x' = u'
      C = y';  C += y'                  w' = 2y' (exact)
  Negating x makes "x*x - yy" (which ZA cannot form, it can only add or
  subtract products from its contents) into "yy - u*u"; negation is exact,
  so every result is the baseline's, up to the sign of zero.
- B slots alternate between two sets of tiles, so the next set can be
  zeroed with one "zero" instruction while the other is in use.
"""
import sys

# --f32: the same kernel in single precision for open point 5
# (src/mandel_sme_v14.S, functions v14_sme_run_g<G>): the arithmetic works
# on .s elements, 16 floats per vector, 64 lanes per group; moves, loads
# and stores copy bits and stay as they are. Rows, slots and byte layout
# do not change (256 floats take the bytes of 128 doubles).
F32 = '--f32' in sys.argv
if F32:
    sys.argv.remove('--f32')
ET = 's' if F32 else 'd'

A     = [0, 8, 3, 11]          # vgx4 slots: slot s = ZA rows s, s+16, s+32, s+48
BPING = [1, 9, 2, 10]          # on tiles za1.d, za2.d
BPONG = [6, 14, 7, 15]         # on tiles za6.d, za7.d
C     = [4, 12, 5, 13]
TILES = {'ping': 'za1.d, za2.d', 'pong': 'za6.d, za7.d', 'A': 'za0.d, za3.d'}
U, W, CX, CY = 16, 20, 24, 28  # transient Z registers (4 each)

def za(s):  return 'za.d[w%d, %d, vgx4]' % (8 + s // 8, s % 8)
def zr(r):  return '{z%d.d-z%d.d}' % (r, r + 3)
def zaa(s): return za(s).replace('za.d', 'za.' + ET)      # for arithmetic
def zra(r): return zr(r).replace('.d', '.' + ET)
def Y(g):   return 4 * g        # y of group g stays in z(4g)..z(4g+3)
def mem(base, g): return '[%s, #%d, mul vl]' % (base, 4 * g)

def iteration(G, cur, nxt, first):
    cs, ns = (BPING, BPONG) if cur == 'ping' else (BPONG, BPING)
    o = []
    for g in range(G):
        o.append('mova    %s, %s' % (zr(U), za(cs[g])))               # u
        if first:
            o.append('st1d    %s, pn8, %s' % (zr(U), mem('x7', g)))     # block start
        o += ['mova    %s, %s' % (zr(W), za(C[g])),                     # w = 2y
              'ld1d    %s, pn8/z, %s' % (zr(CY), mem('x4', g)),
              'mova    %s, %s' % (za(A[g]), zr(CY)),                    # A = y0
              'fmls    %s, %s, %s' % (zaa(A[g]), zra(U), zra(W)),          # A = y0 - u*w
              'ld1d    %s, pn8/z, %s' % (zr(CX), mem('x3', g)),
              'fmla    %s, %s, %s' % (zaa(ns[g]), zra(Y(g)), zra(Y(g))),   # B = y*y
              'fmls    %s, %s, %s' % (zaa(ns[g]), zra(U), zra(U)),         # B = yy - u*u
              'fsub    %s, %s' % (zaa(ns[g]), zra(CX))]                   # B = u'
    o.append('zero    {%s}' % TILES[cur])                               # free for later
    for g in range(G):
        o += ['mova    %s, %s' % (zr(Y(g)), za(A[g])),                  # y'
              'mova    %s, %s' % (za(C[g]), zr(Y(g))),                  # C = y'
              'fadd    %s, %s' % (zaa(C[g]), zra(Y(g)))]                  # C = 2y'
    return o

def block_end(G):
    # |z|^2 = fma(x, x, y*y) of every lane into s->r2[b]; slots A are free
    o = ['zero    {%s}' % TILES['A']]
    for g in range(G):
        o += ['mova    %s, %s' % (zr(U), za(BPING[g])),
              'fmla    %s, %s, %s' % (zaa(A[g]), zra(Y(g)), zra(Y(g))),    # yy
              'fmla    %s, %s, %s' % (zaa(A[g]), zra(U), zra(U)),          # r2
              'mova    %s, %s' % (zr(W), za(A[g])),
              'st1d    %s, pn8, %s' % (zr(W), mem('x15', g))]
    return o

def function(G):
    name = ('_v14_sme_run_g%d' if F32 else '_v9_sme_run_g%d') % G
    o = ['', '        .globl  %s' % name, '        .p2align 4', '%s:' % name]
    ins = ['stp     d8, d9, [sp, #-64]!', 'stp     d10, d11, [sp, #16]',
           'stp     d12, d13, [sp, #32]', 'stp     d14, d15, [sp, #48]',
           # struct SmeLanes: cx, cy, u, y: 128 doubles each; then su, sy,
           # r2: 64 blocks of 128 doubles each
           'mov     x3, x0', 'add     x4, x0, #1024', 'add     x5, x0, #2048',
           'add     x6, x0, #3072', 'add     x7, x0, #4096',
           'add     x11, x7, #65536', 'add     x15, x11, #65536',
           'smstart', 'ptrue   p0.d', 'ptrue   pn8.d', 'mov     w8, #0', 'mov     w9, #8']
    for g in range(G):                                   # load z
        ins += ['ld1d    %s, pn8/z, %s' % (zr(Y(g)), mem('x6', g)),
                'ld1d    %s, pn8/z, %s' % (zr(U), mem('x5', g)),
                'mova    %s, %s' % (za(BPING[g]), zr(U)),
                'mova    %s, %s' % (za(C[g]), zr(Y(g))),
                'fadd    %s, %s' % (zaa(C[g]), zra(Y(g)))]
    o += ['        ' + i for i in ins]
    o.append('Lblock%d:' % G)
    o += ['        st1d    %s, pn8, %s' % (zr(Y(g)), mem('x11', g)) for g in range(G)]
    o += ['        ' + i for i in iteration(G, 'ping', 'pong', True)]
    o += ['        ' + i for i in iteration(G, 'pong', 'ping', False)]
    o += ['        lsr     x13, x1, #1', '        subs    x13, x13, #1', '        b.eq    Lend%d' % G]
    o.append('Lloop%d:' % G)
    o += ['        ' + i for i in iteration(G, 'ping', 'pong', False)]
    o += ['        ' + i for i in iteration(G, 'pong', 'ping', False)]
    o += ['        subs    x13, x13, #1', '        b.ne    Lloop%d' % G]
    o.append('Lend%d:' % G)
    o += ['        ' + i for i in block_end(G)]
    o += ['        add     x7, x7, #1024', '        add     x11, x11, #1024',
          '        add     x15, x15, #1024',                 # next block's records
          '        subs    x2, x2, #1', '        b.ne    Lblock%d' % G]
    for g in range(G):                                       # store z
        o += ['        mova    %s, %s' % (zr(U), za(BPING[g])),
              '        st1d    %s, pn8, %s' % (zr(U), mem('x5', g)),
              '        st1d    %s, pn8, %s' % (zr(Y(g)), mem('x6', g))]
    o += ['        smstop',
          '        ldp     d10, d11, [sp, #16]', '        ldp     d12, d13, [sp, #32]',
          '        ldp     d14, d15, [sp, #48]', '        ldp     d8, d9, [sp], #64',
          '        ret']
    return o

out = ['// mandel_sme_v%s.S - generated by tools/gen_sme_v9.py%s; see there.'
       % (('14', ' --f32') if F32 else ('9', '')),
       '// Build with -march=armv9-a+sme2+sme-f64f64.', '        .text']
for G in range(1, 5):
    out += function(G)
open(sys.argv[1] if len(sys.argv) > 1 else 'src/mandel_sme_v9.S', 'w').write('\n'.join(out) + '\n')
