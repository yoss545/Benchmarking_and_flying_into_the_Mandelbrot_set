#!/usr/bin/env python3
"""Profile every compute variant and write an HTML report.

    python3 tools/profile.py v0_naive v0_O3      (or: make profile)

For each variant it
  1. runs bin/viewer_<v> --demo: times every stage of a frame
     (compute, colouring, texture upload, draw, present),
  2. runs bin/profile_<v>: samples the program counter inside the
     compute code and writes per-pixel cost maps,
  3. maps the samples to source lines and instructions with objdump,
and writes results/profile/report.html (self-contained, open in a browser).
"""
import base64
import csv
import html
import os
import re
import subprocess
import sys
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "results", "profile")
CPU_GHZ = 4.4   # M4 performance-core clock, used only for cycles/iteration

DEMO_VIEWS = ["full set", "seahorse", "ocean spiral", "twilight bulb", "deep zoom"]
STAGES = [("compute_ms", "compute", "#d1495b"), ("color_ms", "colouring", "#edae49"),
          ("upload_ms", "texture upload", "#00798c"), ("draw_ms", "draw", "#30638e"),
          ("present_ms", "present", "#8d99ae")]
CATS = [("loop", "iteration loop  z = z² + c, escape test", "#d1495b"),
        ("smooth", "smooth colouring  log, log2", "#edae49"),
        ("pixel", "pixel → complex coordinate", "#00798c"),
        ("book", "loop counters, result store", "#30638e"),
        ("other", "other", "#8d99ae")]


def run(cmd):
    print("+", " ".join(cmd), flush=True)
    return subprocess.run(cmd, cwd=ROOT, check=True, capture_output=True, text=True).stdout


def read_csv(path):
    with open(path) as f:
        return list(csv.DictReader(f))


def disassemble(variant):
    """[(offset, source_file, line, text)] for mandel_compute."""
    txt = run(["objdump", "-d", "-l", "--no-show-raw-insn",
               "--disassemble-symbols=_mandel_compute", f"bin/profile_{variant}"])
    insns, base, cur = [], None, (None, 0)
    for ln in txt.splitlines():
        m = re.match(r"; (\S+):(\d+)$", ln)
        if m:
            cur = (os.path.basename(m.group(1)), int(m.group(2)))
            continue
        m = re.match(r"\s*([0-9a-f]+):\s+(.*)$", ln)
        if m:
            addr = int(m.group(1), 16)
            base = addr if base is None else base
            text = re.sub(r"\s+", " ", m.group(2)).strip()
            text = re.sub(r"<_strstr\+0x[0-9a-f]+>", "<libm call>", text)
            insns.append((addr - base, cur[0], cur[1], text))
    return insns


def category(symbol, src, line):
    if symbol in ("log", "log2") or "DYLD-STUB" in symbol:
        return "smooth"
    if symbol in ("view_re", "view_im"):
        return "pixel"
    if symbol != "mandel_compute":
        return "other"
    if src == "mandel.h":
        return "pixel"
    if 24 <= line <= 28:
        return "loop"
    if 37 <= line <= 39:
        return "smooth"
    if 19 <= line <= 22:
        return "pixel"
    return "book"


def hbar(parts, total, width=560, height=22):
    """Stacked horizontal bar as inline SVG. parts = [(value, colour, label)]."""
    x, out = 0.0, []
    for v, col, lab in parts:
        w = width * v / total if total else 0
        if w <= 0:
            continue
        out.append(f'<rect x="{x:.2f}" y="0" width="{max(w, 0.8):.2f}" height="{height}" '
                   f'fill="{col}"><title>{html.escape(lab)}</title></rect>')
        x += w
    return (f'<svg class="bar" viewBox="0 0 {width} {height}" preserveAspectRatio="none">'
            + "".join(out) + "</svg>")


def pct(a, b):
    return 100.0 * a / b if b else 0.0


def main(variants):
    os.makedirs(OUT, exist_ok=True)
    data = {}
    for v in variants:
        run([f"bin/viewer_{v}", "--demo", f"results/profile/frames_{v}.csv"])
        run([f"bin/profile_{v}", "--out", "results/profile/p", "--runs", "5"])
        frames = read_csv(os.path.join(OUT, f"frames_{v}.csv"))
        views = read_csv(os.path.join(OUT, f"p_{v}_views.csv"))
        pcs = read_csv(os.path.join(OUT, f"p_{v}_pcs.csv"))
        insns = disassemble(v)
        where = {off: (src, line) for off, src, line, _ in insns}

        per_insn = defaultdict(int)                 # offset -> samples (all views)
        per_line = defaultdict(int)                 # source line -> samples
        per_cat = defaultdict(lambda: defaultdict(int))   # view -> cat -> samples
        for r in pcs:
            n, sym, off = int(r["count"]), r["symbol"], int(r["offset"])
            src, line = where.get(off, (None, 0)) if sym == "mandel_compute" else (None, 0)
            cat = category(sym, src, line)
            per_cat[r["view"]][cat] += n
            per_cat["all"][cat] += n
            if sym == "mandel_compute":
                per_insn[off] += n
                if src == "compute_v0_naive.c":
                    per_line[line] += n
                elif src == "mandel.h":
                    per_line[19] += n           # inlined view_re/view_im
            elif cat == "smooth":
                per_line[37] += n               # time inside libm log/log2
            elif cat == "pixel":
                per_line[19] += n
        data[v] = dict(frames=frames, views=views, insns=insns, per_insn=per_insn,
                       per_line=per_line, per_cat=per_cat)
    write_report(variants, data)


def img_tag(path, alt):
    with open(path, "rb") as f:
        b = base64.b64encode(f.read()).decode()
    return f'<img alt="{html.escape(alt)}" src="data:image/png;base64,{b}">'


def write_report(variants, data):
    src_lines = open(os.path.join(ROOT, "src", "compute_v0_naive.c")).read().splitlines()
    S = []
    S.append("""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Mandelbrot profile</title><style>
body{font:15px/1.5 -apple-system,system-ui,sans-serif;color:#1d2230;background:#f6f5f1;margin:0}
main{max-width:1040px;margin:0 auto;padding:32px 20px 60px}
h1{font-size:28px;margin:0 0 4px}h2{font-size:20px;margin:40px 0 8px}
h3{font-size:15px;margin:18px 0 6px;color:#454c5e}
p.lead{color:#555d70;margin:0 0 20px}.muted{color:#6b7285;font-size:13px}
.card{background:#fff;border:1px solid #e3e1da;border-radius:10px;padding:18px 20px;margin:12px 0}
.kpis{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:12px}
.kpi b{display:block;font-size:30px;line-height:1.1;color:#d1495b}
.kpi span{font-size:13px;color:#555d70}
table{border-collapse:collapse;width:100%;font-size:13px}
td,th{padding:4px 8px;text-align:left;vertical-align:middle}
th{font-weight:600;color:#454c5e;border-bottom:1px solid #e3e1da}
td.num{text-align:right;font-variant-numeric:tabular-nums;white-space:nowrap}
svg.bar{width:100%;height:20px;display:block;border-radius:3px;background:#efeee9}
.legend{display:flex;flex-wrap:wrap;gap:4px 16px;font-size:12px;color:#454c5e;margin:6px 0}
.legend i{display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:5px;vertical-align:-1px}
pre,code{font:12px/1.45 ui-monospace,SFMono-Regular,Menlo,monospace}
.src td{padding:1px 8px}.src td.code{white-space:pre;font:12px/1.45 ui-monospace,Menlo,monospace}
.heat{display:inline-block;height:10px;background:#d1495b;border-radius:2px;vertical-align:middle}
.maps{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:12px}
.maps img{width:100%;border-radius:6px;display:block}
.scroll{overflow-x:auto}
</style></head><body><main>
<h1>Where the Mandelbrot time goes</h1>
<p class="lead">Profile of the unoptimized baseline on an Apple M4, 800×600. Setup code and
waiting for user input are left out: every number below is from rendering frames.</p>""")

    # ---- headline numbers -------------------------------------------------
    base = variants[0]
    fr = data[base]["frames"]
    comp_share = min(pct(float(r["compute_ms"]),
                         sum(float(r[k]) for k, _, _ in STAGES)) for r in fr)
    loop_shares = [pct(c["loop"], sum(c.values())) for v in variants
                   for k, c in data[v]["per_cat"].items() if k != "all"]
    full = next(r for r in data[base]["views"] if r["view"] == "full")
    inside_full = 100 * float(full["inside_iter_share"])
    cyc = {}
    for v in variants:
        for r in data[v]["views"]:
            cyc[(v, r["view"])] = float(r["compute_ms"]) * 1e-3 * CPU_GHZ * 1e9 / float(r["total_iter"])
    S.append('<div class="kpis">')
    S.append(f'<div class="card kpi"><b>≥ {comp_share:.1f}%</b><span>of every frame is spent '
             f'computing the set. Colouring, upload and display together are about 2–3 ms.</span></div>')
    S.append(f'<div class="card kpi"><b>{min(loop_shares):.0f}–{max(loop_shares):.0f}%</b><span>of the '
             f'compute time is the 5-line iteration loop, depending on view and variant.</span></div>')
    S.append(f'<div class="card kpi"><b>{inside_full:.0f}%</b><span>of all iterations in the full '
             f'view are spent on black pixels inside the set, which never escape.</span></div>')
    if len(variants) > 1:
        v2 = variants[-1]
        S.append(f'<div class="card kpi"><b>{cyc[(base, "deep")]:.1f} → {cyc[(v2, "deep")]:.1f}</b>'
                 f'<span>CPU cycles per iteration, {base} → {v2} (deep view, at {CPU_GHZ} GHz). '
                 f'The core could do several iterations per cycle.</span></div>')
    S.append("</div>")

    # ---- 1. frame stages ----------------------------------------------------
    S.append("<h2>1. A frame, stage by stage</h2>")
    S.append('<p class="muted">Measured inside the viewer (<code>viewer --demo</code>), which steps '
             'through five fixed views with no user input. Present includes waiting for the display.</p>')
    S.append('<div class="legend">' + "".join(
        f'<span><i style="background:{c}"></i>{n}</span>' for _, n, c in STAGES) + "</div>")
    for v in variants:
        S.append(f'<div class="card"><h3>{v}</h3><table><tr><th>view</th><th>maxiter</th>'
                 '<th style="width:45%">share of frame time</th><th class="num">compute</th>'
                 '<th class="num">everything else</th></tr>')
        for i, r in enumerate(data[v]["frames"]):
            vals = [float(r[k]) for k, _, _ in STAGES]
            tot = sum(vals)
            parts = [(val, c, f"{n}: {val:.2f} ms") for val, (_, n, c) in zip(vals, STAGES)]
            S.append(f'<tr><td>{DEMO_VIEWS[i] if i < len(DEMO_VIEWS) else i}</td>'
                     f'<td class="num">{r["maxiter"]}</td><td>{hbar(parts, tot)}</td>'
                     f'<td class="num">{vals[0]:.1f} ms</td><td class="num">{tot - vals[0]:.2f} ms</td></tr>')
        S.append("</table></div>")

    # ---- 2. inside compute -------------------------------------------------
    S.append("<h2>2. Inside the compute function</h2>")
    S.append('<p class="muted">A profiling timer interrupts the program a few hundred times per '
             'second and records which instruction is running. Samples are grouped by the source '
             'line the compiler generated the instruction from.</p>')
    S.append('<div class="legend">' + "".join(
        f'<span><i style="background:{c}"></i>{n}</span>' for _, n, c in CATS) + "</div>")
    for v in variants:
        S.append(f'<div class="card"><h3>{v}</h3><table><tr><th>view</th>'
                 '<th style="width:50%">share of compute time</th><th class="num">loop</th>'
                 '<th class="num">log/log2</th><th class="num">samples</th></tr>')
        for vw in [r["view"] for r in data[v]["views"]] + ["all"]:
            c = data[v]["per_cat"][vw]
            tot = sum(c.values())
            parts = [(c[k], col, f"{n}: {pct(c[k], tot):.1f}%") for k, n, col in CATS]
            S.append(f'<tr><td>{"all views" if vw == "all" else vw}</td><td>{hbar(parts, tot)}</td>'
                     f'<td class="num">{pct(c["loop"], tot):.1f}%</td>'
                     f'<td class="num">{pct(c["smooth"], tot):.1f}%</td><td class="num">{tot}</td></tr>')
        S.append("</table></div>")

    # source listing with heat per variant
    S.append("<h3>Source lines (all views)</h3>")
    S.append('<div class="card scroll"><table class="src"><tr><th>line</th>'
             + "".join(f'<th class="num">{v}</th><th></th>' for v in variants)
             + "<th>compute_v0_naive.c</th></tr>")
    tots = {v: sum(data[v]["per_line"].values()) for v in variants}
    for ln in range(15, 45):
        cells = ""
        for v in variants:
            p = pct(data[v]["per_line"].get(ln, 0), tots[v])
            cells += (f'<td class="num">{p:.1f}%</td>' if p >= 0.05 else '<td></td>')
            cells += f'<td style="width:90px"><span class="heat" style="width:{p * 0.9:.1f}px"></span></td>'
        S.append(f'<tr><td class="num muted">{ln}</td>{cells}'
                 f'<td class="code">{html.escape(src_lines[ln - 1])}</td></tr>')
    S.append("</table><p class='muted'>Line 19 includes the coordinate helpers in mandel.h; "
             "line 37 includes the time inside the math library's log and log2.</p></div>")

    # hot loop disassembly
    S.append("<h3>The iteration loop, instruction by instruction</h3>")
    S.append('<p class="muted">Share of all samples per machine instruction of lines 24–28. '
             'A sample usually lands on the instruction that is <em>waiting</em>, i.e. just after '
             'the slow one it depends on.</p>')
    for v in variants:
        d = data[v]
        tot = sum(d["per_insn"].values())
        S.append(f'<div class="card scroll"><h3>{v}</h3><table class="src">'
                 '<tr><th class="num">share</th><th></th><th>line</th><th>instruction</th></tr>')
        for off, src, line, text in d["insns"]:
            if src != "compute_v0_naive.c" or not 24 <= line <= 28:
                continue
            p = pct(d["per_insn"].get(off, 0), tot)
            S.append(f'<tr><td class="num">{p:.1f}%</td><td style="width:110px"><span class="heat" '
                     f'style="width:{p * 1.1:.1f}px"></span></td><td class="num muted">{line}</td>'
                     f'<td class="code">{html.escape(text)}</td></tr>')
        S.append("</table></div>")

    # ---- 3. where in the picture ------------------------------------------
    S.append("<h2>3. Where in the picture the work is</h2>")
    S.append('<p class="muted">Every iteration costs the same, so the iteration count per pixel is '
             'a map of the cost (log scale: dark = cheap, bright yellow = all maxiter iterations).</p>')
    S.append('<div class="maps">')
    for r in data[base]["views"]:
        vw = r["view"]
        S.append(f'<div class="card">{img_tag(os.path.join(OUT, f"p_{base}_cost_{vw}.png"), vw)}'
                 f'<h3>{vw} · maxiter {r["maxiter"]}</h3><p class="muted" style="margin:0">'
                 f'{pct(int(r["inside_pixels"]), int(r["width"]) * int(r["height"])):.1f}% of pixels are inside '
                 f'the set and take {100 * float(r["inside_iter_share"]):.1f}% of the '
                 f'{float(r["total_iter"]) / 1e6:.0f} M iterations.</p></div>')
    S.append("</div>")

    # ---- speed table ------------------------------------------------------
    S.append("<h2>4. Speed per variant</h2><div class='card'><table><tr><th>variant</th><th>view</th>"
             "<th class='num'>ms per frame</th><th class='num'>iterations</th>"
             "<th class='num'>Giter/s</th><th class='num'>cycles / iteration</th></tr>")
    for v in variants:
        for r in data[v]["views"]:
            ms, it = float(r["compute_ms"]), float(r["total_iter"])
            S.append(f"<tr><td>{v}</td><td>{r['view']}</td><td class='num'>{ms:.1f}</td>"
                     f"<td class='num'>{it / 1e6:.1f} M</td><td class='num'>{it / ms / 1e6:.3f}</td>"
                     f"<td class='num'>{cyc[(v, r['view'])]:.1f}</td></tr>")
    S.append(f"</table><p class='muted'>Cycles assume a {CPU_GHZ} GHz clock.</p></div>")

    # ---- findings -----------------------------------------------------------
    S.append("""<h2>5. What this means for the next optimizations</h2><div class="card"><ol>
<li><b>Only the iteration loop matters.</b> Colouring, upload and display are 2–3 ms per frame and
the smooth-colouring logarithms are a few percent. Optimizing anything but the loop gains almost nothing.</li>
<li><b>Skip the inside of the set.</b> In the full view most of the iterations are spent on black pixels in
the main cardioid and the period-2 bulb. A closed-form test (a few multiplications per pixel) removes them. It does not help deep zooms,
where almost no pixel is inside but every pixel needs thousands of iterations.</li>
<li><b>-O0 keeps x and y in memory.</b> Every iteration loads and stores them on the stack, so the
loop waits on memory round trips. -O3 keeps them in registers.</li>
<li><b>-O3 is limited by the chain of dependent floating-point operations</b>, not by how many the core can
issue: each iteration needs the previous one's result, so the core idles between steps. Iterating several
pixels at once (in separate registers, NEON SIMD lanes and on all 10 cores) fills those gaps.</li>
</ol></div>
<p class="muted">Generated by tools/profile.py (<code>make profile</code>).</p>
</main></body></html>""")
    path = os.path.join(OUT, "report.html")
    with open(path, "w") as f:
        f.write("\n".join(S))
    print("wrote", path)


if __name__ == "__main__":
    main(sys.argv[1:] or ["v0_naive", "v0_O3"])
