#!/usr/bin/env python3
"""Profile every compute variant and write an HTML report.

    python3 tools/profile.py v0_naive v0_O3   (or: make profile)

For each variant it
  1. runs bin/viewer_<v> --demo: times every stage of a frame
     (compute, colouring, texture upload, draw, present),
  2. runs bin/profile_<v>: samples the program counter inside the
     compute code and writes per-pixel cost maps,
  3. maps the samples to source lines and instructions with objdump,
and writes results/profile/report.html (self-contained, open in a browser).
The first variant is the reference for speed-ups.

    python3 tools/profile.py --report-only v0_naive v0_O3
rebuilds the report from the CSV files already in results/profile
(no new measurements, e.g. when the Mac runs on battery).
"""
import base64
import csv
import datetime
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
VARIANT_NOTES = {
    "v0_naive": "baseline, -O0",
    "v0_O3": "-O3 -mcpu=apple-m4",
    "v2_O1": "-O1",
    "v2_O2": "-O2",
    "v2_Os": "-Os",
    "v2_O3_generic": "-O3 (generic arm64)",
    "v2_fastmath": "-O3 -mcpu=apple-m4 -ffast-math",
    "v2_unroll": "-O3 -mcpu=apple-m4 -funroll-loops",
    "v2_pgo": "-O3 -mcpu=apple-m4 + profile-guided",
    "v3_ilp2": "-O3, 2 pixels interleaved, plain C",
    "v3_ilp4": "-O3, 4 pixels interleaved, plain C",
    "v3_ilp8": "-O3, 8 pixels interleaved, plain C",
    "v3_neon2": "-O3, NEON, 1 vector = 2 pixels",
    "v3_neon4": "-O3, NEON, 2 vectors = 4 pixels",
    "v3_neon8": "-O3, NEON, 4 vectors = 8 pixels",
    "v4_blocks": "v3_neon8 on all cores, fixed blocks of rows",
    "v4_interleaved": "v3_neon8 on all cores, rows dealt round-robin",
    "v4_dynamic": "v3_neon8 on all cores, rows handed out on demand",
    "v5_cpu_f32": "v4_dynamic in single precision (float)",
    "v5_gpu_f32": "GPU (Metal), single precision",
    "v5_gpu_df": "GPU (Metal), two floats per value (~48 bits), safe math",
    "v5_gpu_df_sloppy": "GPU, two floats per value, cheaper addition",
    "v5_gpu_df_fastmath": "GPU, two floats per value, fast math (broken)",
    "v6_rust_O0": "baseline in Rust, opt-level 0",
    "v6_rust_O3": "baseline in Rust, opt-level 3",
    "v6_rust_fma_O0": "baseline in Rust with mul_add, opt-level 0",
    "v6_rust_fma_O3": "baseline in Rust with mul_add, opt-level 3",
    "v6_c_nofma_O0": "C baseline, -O0 -ffp-contract=off",
    "v6_c_nofma_O3": "C baseline, -O3 -ffp-contract=off",
}


def picture_diffs():
    """results/pictures.csv from tools/compare_pictures.py, if present."""
    path = os.path.join(ROOT, "results", "pictures.csv")
    if not os.path.exists(path):
        return {}
    return {(r["variant"], r["view"]): r for r in read_csv(path)}


def run(cmd):
    print("+", " ".join(cmd), flush=True)
    return subprocess.run(cmd, cwd=ROOT, check=True, capture_output=True, text=True).stdout


def read_csv(path):
    with open(path) as f:
        return list(csv.DictReader(f))


def variant_sources():
    """SRC_<variant> from the Makefile."""
    src = {}
    for ln in open(os.path.join(ROOT, "Makefile")):
        m = re.match(r"SRC_(\w+)\s*=\s*(\S+)", ln)
        if m:
            src[m.group(1)] = m.group(2)
    return src


def line_categories(lines):
    """Map 1-based line number -> category, from the source text."""
    cat = {}

    def block(start):                    # from a line with '{' to its matching '}'
        depth, i = 0, start
        while i < len(lines):
            depth += lines[i].count("{") - lines[i].count("}")
            if depth <= 0 and i > start:
                return i
            if depth == 0 and "{" in lines[i] and "}" in lines[i]:
                return i
            i += 1
        return len(lines) - 1

    for i, ln in enumerate(lines):
        if re.search(r"\bwhile \(", ln) and (i + 1) not in cat:
            end = block(i)
            for k in range(i, end + 1):
                cat.setdefault(k + 1, "loop")
        elif re.search(r"\blog2?\(", ln):
            cat[i + 1] = "smooth"
        elif "view_re" in ln or "view_im" in ln:
            cat[i + 1] = "pixel"
    return cat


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
            text = re.sub(r"<_\w+\+0x[0-9a-f]+>", "<library call>", text)
            insns.append((addr - base, cur[0], cur[1], text))
    return insns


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


def main(variants, measure=True):
    os.makedirs(OUT, exist_ok=True)
    srcmap = variant_sources()
    data = {}
    for v in variants:
        src_file = os.path.basename(srcmap.get(v, "src/compute_v0_naive.c"))
        src_lines = open(os.path.join(ROOT, "src", src_file)).read().splitlines()
        lcat = line_categories(src_lines)
        first = {c: min([l for l, k in lcat.items() if k == c] or [0]) for c in ("smooth", "pixel")}

        if measure:
            run([f"bin/viewer_{v}", "--demo", f"results/profile/frames_{v}.csv"])
            run([f"bin/profile_{v}", "--out", "results/profile/p", "--runs", "5"])
        frames = read_csv(os.path.join(OUT, f"frames_{v}.csv"))
        views = read_csv(os.path.join(OUT, f"p_{v}_views.csv"))
        pcs = read_csv(os.path.join(OUT, f"p_{v}_pcs.csv"))
        insns = disassemble(v)
        where = {off: (src, line) for off, src, line, _ in insns}

        per_insn = defaultdict(int)                       # offset -> samples
        per_line = defaultdict(int)                       # source line -> samples
        per_cat = defaultdict(lambda: defaultdict(int))   # view -> cat -> samples
        for r in pcs:
            n, sym, off = int(r["count"]), r["symbol"], int(r["offset"])
            if sym == "mandel_compute":
                src, line = where.get(off, (None, 0))
                per_insn[off] += n
                if src == src_file:
                    cat = lcat.get(line, "book")
                    per_line[line] += n
                elif src == "mandel.h":
                    cat = "pixel"
                    per_line[first["pixel"]] += n
                else:
                    cat = "book"
            elif sym in ("log", "log2") or "DYLD-STUB" in sym:
                cat = "smooth"
                per_line[first["smooth"]] += n
            elif sym in ("view_re", "view_im"):
                cat = "pixel"
                per_line[first["pixel"]] += n
            else:
                cat = "other"
            per_cat[r["view"]][cat] += n
            per_cat["all"][cat] += n
        data[v] = dict(frames=frames, views={r["view"]: r for r in views}, insns=insns,
                       per_insn=per_insn, per_line=per_line, per_cat=per_cat,
                       src_file=src_file, src_lines=src_lines, lcat=lcat)
    write_report(variants, data, measure)


def img_tag(path, alt):
    with open(path, "rb") as f:
        b = base64.b64encode(f.read()).decode()
    return f'<img alt="{html.escape(alt)}" src="data:image/png;base64,{b}">'


CSS = """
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
td.num,th.num{text-align:right;font-variant-numeric:tabular-nums;white-space:nowrap}
tr.sep td{border-top:1px solid #efeee9}
svg.bar{width:100%;height:20px;display:block;border-radius:3px;background:#efeee9}
.legend{display:flex;flex-wrap:wrap;gap:4px 16px;font-size:12px;color:#454c5e;margin:6px 0}
.legend i{display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:5px;vertical-align:-1px}
code{font:12px/1.45 ui-monospace,SFMono-Regular,Menlo,monospace}
.src td{padding:1px 8px}.src td.code{white-space:pre;font:12px/1.45 ui-monospace,Menlo,monospace}
.heat{display:inline-block;height:10px;background:#d1495b;border-radius:2px;vertical-align:middle}
.maps{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:12px}
.maps img{width:100%;border-radius:6px;display:block}
.scroll{overflow-x:auto}
details>summary{cursor:pointer;font-weight:600;color:#454c5e;font-size:14px}
.good{color:#2a7d4f;font-weight:600}.bad{color:#b23a48;font-weight:600}
"""


def legend(items):
    return '<div class="legend">' + "".join(
        f'<span><i style="background:{c}"></i>{html.escape(n)}</span>' for _, n, c in items) + "</div>"


def git_version():
    try:
        return run(["git", "describe", "--tags", "--always", "--dirty"]).strip()
    except Exception:
        return "unknown"


def write_report(variants, data, measure=True):
    ref = variants[0]
    views = list(data[ref]["views"].keys())
    S = [f"""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Mandelbrot profile</title><style>{CSS}</style></head><body><main>
<h1>Where the Mandelbrot time goes</h1>
<p class="lead">Apple M4, 800×600, generated {datetime.date.today().isoformat()} from
<code>{html.escape(git_version())}</code>{"" if measure else " using measurements saved by an earlier run"}. Setup code and waiting for user input are left out:
every number is from rendering frames. Variants:
{", ".join(f"<b>{v}</b> ({VARIANT_NOTES.get(v, '')})" for v in variants)}.</p>"""]

    ms = {(v, vw): float(data[v]["views"][vw]["compute_ms"]) for v in variants for vw in views}
    it = {(v, vw): float(data[v]["views"][vw]["total_iter"]) for v in variants for vw in views}
    cyc = {k: ms[k] * 1e-3 * CPU_GHZ * 1e9 / it[k] for k in ms}

    # ---- headline numbers -------------------------------------------------
    comp_share = min(pct(float(r["compute_ms"]), sum(float(r[k]) for k, _, _ in STAGES))
                     for v in variants for r in data[v]["frames"])
    S.append('<div class="kpis">')
    S.append(f'<div class="card kpi"><b>≥ {comp_share:.1f}%</b><span>of every frame is spent '
             'computing the set, in every variant. Colouring, upload and display take a fixed 2–3 ms, '
             'which starts to matter once compute gets fast.</span></div>')
    best = min(variants, key=lambda v: ms[(v, "deep")])
    if best != ref:
        S.append(f'<div class="card kpi"><b>{ms[(ref, "deep")] / ms[(best, "deep")]:.1f}× faster</b>'
                 f'<span>deep view, {best} vs {ref}: {ms[(ref, "deep")]:.0f} → {ms[(best, "deep")]:.0f} ms.'
                 '</span></div>')
    v = best
    S.append(f'<div class="card kpi"><b>{cyc[(v, "deep")]:.1f}</b><span>CPU cycles per iteration in '
             f'{v} (deep view, at {CPU_GHZ} GHz). The core could finish several iterations per cycle.'
             '</span></div>')
    S.append("</div>")

    # ---- 1. compute time per variant -------------------------------------------
    S.append("<h2>1. Compute time per variant</h2>")
    S.append('<p class="muted">Milliseconds per frame (average of 5 runs) and speed-up against '
             f'<b>{ref}</b>. Only the compute step is timed. The last column says whether the '
             f'pictures match {ref} pixel for pixel (from <code>tools/compare_pictures.py</code>).</p>'
             '<div class="card scroll"><table><tr><th>variant</th>'
             + "".join(f'<th class="num">{vw}</th>' for vw in views)
             + "".join(f'<th class="num">vs {ref}, {vw}</th>' for vw in views)
             + "<th>pictures</th></tr>")
    pdiff = picture_diffs()
    for v in variants:
        row = "".join(f'<td class="num">{ms[(v, vw)]:.1f} ms</td>' for vw in views)
        row += "".join(f'<td class="num">{ms[(ref, vw)] / ms[(v, vw)]:.2f}×</td>' for vw in views)
        if v == ref:
            pic = "reference"
        elif all((v, vw) in pdiff for vw in views):
            bad = [(vw, 100 * int(pdiff[(v, vw)]["colour_diff"]) / int(pdiff[(v, vw)]["pixels"]))
                   for vw in views if int(pdiff[(v, vw)]["value_diff"])]
            pic = ('<span class="good">identical</span>' if not bad else
                   '<span class="bad">differ</span> ' + ", ".join(
                       f"{vw}: {p:.1f}% of colours" for vw, p in bad))
        else:
            pic = "not checked"
        S.append(f'<tr><td><b>{v}</b> <span class="muted">{VARIANT_NOTES.get(v, "")}</span></td>'
                 f'{row}<td>{pic}</td></tr>')
    S.append("</table></div>")
    for vw in views:
        mx = max(ms[(v, vw)] for v in variants)
        S.append(f'<h3>{vw}</h3><div class="card"><table>')
        for v in variants:
            S.append(f'<tr><td style="width:130px">{v}</td><td>'
                     f'{hbar([(ms[(v, vw)], "#d1495b", f"{ms[(v, vw)]:.1f} ms")], mx)}</td>'
                     f'<td class="num" style="width:90px">{ms[(v, vw)]:.1f} ms</td></tr>')
        S.append("</table></div>")

    # ---- 2. frame stages ----------------------------------------------------
    S.append("<h2>2. A frame, stage by stage</h2>")
    S.append('<p class="muted">Measured inside the viewer (<code>viewer --demo</code>), which steps '
             'through five fixed views with no user input. Present includes waiting for the display.</p>')
    S.append(legend(STAGES))
    S.append('<div class="card"><table><tr><th>variant</th><th>view</th><th class="num">maxiter</th>'
             '<th style="width:40%">share of frame time</th><th class="num">compute</th>'
             '<th class="num">everything else</th></tr>')
    for v in variants:
        for i, r in enumerate(data[v]["frames"]):
            vals = [float(r[k]) for k, _, _ in STAGES]
            tot = sum(vals)
            parts = [(val, c, f"{n}: {val:.2f} ms") for val, (_, n, c) in zip(vals, STAGES)]
            S.append(f'<tr class="{"sep" if i == 0 else ""}"><td>{v if i == 0 else ""}</td>'
                     f'<td>{DEMO_VIEWS[i] if i < len(DEMO_VIEWS) else i}</td>'
                     f'<td class="num">{r["maxiter"]}</td><td>{hbar(parts, tot)}</td>'
                     f'<td class="num">{vals[0]:.1f} ms</td><td class="num">{tot - vals[0]:.2f} ms</td></tr>')
    S.append("</table></div>")

    # ---- 3. inside compute -------------------------------------------------
    S.append("<h2>3. Inside the compute function</h2>")
    S.append('<p class="muted">A profiling timer interrupts the program a few hundred times per '
             'second and records which instruction is running. Samples are grouped by the source '
             'line the compiler generated the instruction from.</p>')
    S.append(legend(CATS))
    S.append('<div class="card"><table><tr><th>variant</th><th>view</th>'
             '<th style="width:45%">share of compute time</th><th class="num">loop</th>'
             '<th class="num">log/log2</th><th class="num">samples</th></tr>')
    for v in variants:
        for i, vw in enumerate(views + ["all"]):
            c = data[v]["per_cat"][vw]
            tot = sum(c.values())
            parts = [(c[k], col, f"{n}: {pct(c[k], tot):.1f}%") for k, n, col in CATS]
            S.append(f'<tr class="{"sep" if i == 0 else ""}"><td>{v if i == 0 else ""}</td>'
                     f'<td>{"all views" if vw == "all" else vw}</td><td>{hbar(parts, tot)}</td>'
                     f'<td class="num">{pct(c["loop"], tot):.1f}%</td>'
                     f'<td class="num">{pct(c["smooth"], tot):.1f}%</td><td class="num">{tot}</td></tr>')
    S.append("</table></div>")

    # source listings, one per source file
    S.append("<h3>Source lines (all views)</h3>")
    by_src = defaultdict(list)
    for v in variants:
        by_src[data[v]["src_file"]].append(v)
    for src_file, vs in by_src.items():
        lines = data[vs[0]]["src_lines"]
        lcat = data[vs[0]]["lcat"]
        lo = next(i for i, l in enumerate(lines) if "void mandel_compute" in l)
        tots = {v: sum(data[v]["per_line"].values()) for v in vs}
        S.append(f'<div class="card scroll"><h3>{src_file}</h3><table class="src"><tr><th>line</th>'
                 + "".join(f'<th class="num">{v}</th><th></th>' for v in vs) + "<th></th></tr>")
        for ln in range(lo + 1, len(lines) + 1):
            cells = ""
            for v in vs:
                p = pct(data[v]["per_line"].get(ln, 0), tots[v])
                cells += (f'<td class="num">{p:.1f}%</td>' if p >= 0.05 else "<td></td>")
                cells += f'<td style="width:80px"><span class="heat" style="width:{p * 0.8:.1f}px"></span></td>'
            col = dict((k, c) for k, _, c in CATS).get(lcat.get(ln), "transparent")
            S.append(f'<tr><td class="num muted" style="border-left:3px solid {col}">{ln}</td>{cells}'
                     f'<td class="code">{html.escape(lines[ln - 1])}</td></tr>')
        S.append("</table><p class='muted'>Time inside the library's log/log2 and the coordinate "
                 "helpers is counted on the line that calls them.</p></div>")

    # hot loop disassembly
    S.append("<h3>The iteration loop, instruction by instruction</h3>")
    S.append('<p class="muted">Share of all samples per machine instruction of the loop. A sample '
             'usually lands on the instruction that is <em>waiting</em>, i.e. just after the slow one '
             'it depends on.</p>')
    for v in variants:
        d = data[v]
        tot = sum(d["per_insn"].values())
        rows = []
        for off, src, line, text in d["insns"]:
            if src != d["src_file"] or d["lcat"].get(line) != "loop":
                continue
            p = pct(d["per_insn"].get(off, 0), tot)
            rows.append(f'<tr><td class="num">{p:.1f}%</td><td style="width:110px"><span class="heat" '
                        f'style="width:{p * 1.1:.1f}px"></span></td><td class="num muted">{line}</td>'
                        f'<td class="code">{html.escape(text)}</td></tr>')
        S.append(f'<details class="card scroll"><summary>{v}: {len(rows)} instructions</summary>'
                 '<table class="src"><tr><th class="num">share</th><th></th><th>line</th>'
                 f'<th>instruction</th></tr>{"".join(rows)}</table></details>')

    # ---- 4. where in the picture ------------------------------------------
    S.append("<h2>4. Where in the picture the work is</h2>")
    S.append('<p class="muted">Every iteration costs the same, so the iterations per pixel are a map '
             'of the cost (log scale: dark = cheap, bright yellow = all maxiter iterations).</p>')
    show = [ref]
    for vw in views:
        S.append(f'<h3>{vw} · maxiter {data[ref]["views"][vw]["maxiter"]}</h3><div class="maps">')
        for v in show:
            r = data[v]["views"][vw]
            px = int(r["width"]) * int(r["height"])
            S.append(f'<div class="card">{img_tag(os.path.join(OUT, f"p_{v}_cost_{vw}.png"), vw)}'
                     f'<h3>{v}</h3><p class="muted" style="margin:0">'
                     f'{pct(int(r["inside_pixels"]), px):.1f}% of pixels are black. '
                     f'{float(r["total_iter"]) / 1e6:.0f} M iterations, '
                     f'{100 * float(r["inside_iter_share"]):.1f}% of them on black pixels.</p></div>')
        S.append("</div>")

    # ---- 5. speed table ----------------------------------------------------
    S.append("<h2>5. Loop speed</h2><div class='card'><table><tr><th>variant</th><th>view</th>"
             "<th class='num'>ms per frame</th><th class='num'>iterations</th>"
             "<th class='num'>Giter/s</th><th class='num'>cycles / iteration</th></tr>")
    for v in variants:
        for i, vw in enumerate(views):
            S.append(f"<tr class='{'sep' if i == 0 else ''}'><td>{v if i == 0 else ''}</td><td>{vw}</td>"
                     f"<td class='num'>{ms[(v, vw)]:.1f}</td><td class='num'>{it[(v, vw)] / 1e6:.1f} M</td>"
                     f"<td class='num'>{it[(v, vw)] / ms[(v, vw)] / 1e6:.3f}</td>"
                     f"<td class='num'>{cyc[(v, vw)]:.1f}</td></tr>")
    S.append(f"</table><p class='muted'>Cycles assume a {CPU_GHZ} GHz clock. For the multithreaded v4 variants they are wall-clock cycles of the whole chip (all cores together).</p></div>")

    # ---- 6. findings -----------------------------------------------------------
    S.append("""<h2>6. What this means</h2><div class="card"><ol>
<li><b>Only the iteration loop matters.</b> Colouring, upload and display take a fixed 2–3 ms per frame.</li>
<li><b>-O0 keeps x and y in memory</b>, so every iteration waits on stack loads and stores. -O3 keeps them in
registers.</li>
<li><b>-O3 is limited by the chain of dependent floating-point operations</b>: each iteration needs the
previous result, so the core idles between steps. Generic fixes: iterate several pixels at once (in separate
registers, NEON SIMD lanes), use all cores, or move the work to the GPU.</li>
<li><b>Compiler switches beyond -O1 change nothing.</b> -O1, -O2, -O3, -Os, -mcpu=apple-m4, -funroll-loops and
profile-guided optimization all produce the same 12-instruction loop (6 floating-point operations, compare,
counter, branches), about 7.5 cycles per iteration. The loop is not vectorized: its trip count depends on
the data, and each iteration needs the previous one. -funroll-loops does not unroll it for the same reason.</li>
<li><b>-ffast-math is slower and changes the picture.</b> It reorders the arithmetic (it reuses the squares
from the escape test), which rounds differently. The iteration is chaotic, so tiny rounding differences grow:
0.9% of the pixels change colour in the seahorse view and 34% in the deep zoom, where double precision is nearly
exhausted.</li>
<li><b>Step 3: several pixels at once on one core.</b> Each lane is an independent pixel, so the out-of-order
core overlaps their dependency chains. z is iterated without a condition inside a block of 8 iterations; the
escape test only decides whether the counter goes up and whether the new z is kept as the result, so it is not
on the critical path. Every 8 iterations finished lanes write their pixel and take the next one. The pictures
stay bit-identical to the baseline.</li>
<li><b>2 lanes halve the time</b> (about 4 cycles per iteration instead of 7.5): two 7-cycle chains run side by
side, still latency-bound. <b>4 and more lanes hit the floating-point units</b>: the M4 core has 4 FP/SIMD pipes.
Scalar 4 lanes need about 9 FP instructions per pixel-iteration, so about 2.7 cycles. NEON does two pixels per
instruction: 8 lanes (4 vectors) need about 8 vector instructions per pixel-iteration including the masks,
about 2 cycles, 4x faster than -O3. clang vectorizes the plain-C 8-lane loop with NEON by itself (2.4 cycles).
12 or 16 lanes are not faster: the 32 vector registers run out and values spill to the stack.</li>
<li><b>Step 4: all cores.</b> Each thread runs the v3_neon8 kernel; only the division of the rows differs.
Fixed blocks give each thread one band of rows; interleaved deals rows round-robin; dynamic hands out one row
at a time from a shared atomic counter to whichever thread is free. Pictures stay bit-identical.</li>
<li><b>Dynamic wins.</b> Rows differ a lot in cost (rows through the set take maxiter iterations), and the
M4 has 4 performance and 6 efficiency cores of different speed. A fixed split has to wait for the slowest
thread; the dynamic one keeps every core busy until the end. With 10 threads: deep 86 ms, 6.4x faster than one
core and 25x faster than -O3.</li>
<li><b>What limits it now:</b> up to 4 threads the time scales almost perfectly (3.9x). The 6 efficiency cores
add about 0.4 of a performance core each, so 10 threads reach about 6.4 performance-core equivalents. Each core
is still bound by its floating-point pipes; the remaining generic step is the GPU.</li>
<li><b>Step 5: the GPU.</b> A Metal compute shader runs one thread per pixel. The GPU has no double precision.
In single precision (v5_gpu_f32) the full view takes 1.6 ms, 4x faster than all CPU cores in double and 2.5x
faster than all CPU cores in float (v5_cpu_f32, 3.9 ms). But float has a 24-bit mantissa: 13% of the seahorse
pixels change by more than one iteration, and in the deep zoom every pixel gets the same c, so the picture is one
flat colour.</li>
<li><b>Two floats per value</b> (v5_gpu_df: hi + lo, about 48 bits, error-free two-sum and fma two-product) bring
the deep zoom back. It differs from double about as much as double with -ffast-math does, because the deep view
is at the limit of double precision itself. Each double-float operation costs 7 to 20 float instructions, so the
GPU is only slightly faster than the CPU in double (deep 74 ms against 86 ms); a cheaper addition (sloppy) gives
51 ms with nearly the same pictures. Fast math reorders the error terms away and breaks the emulation: the deep
view comes out entirely black.</li>
<li><b>What limits the GPU:</b> the double-float kernel runs near the GPU's arithmetic peak (about 1.5 of roughly
2 trillion float operations per second). The float kernel is limited by SIMD groups of 32 pixels that all wait
for their slowest pixel (only 39% of the work is useful in the seahorse view) and by about 0.3–0.5 ms per
picture for submitting and waiting. Setup costs once: 33 ms for the device, 28 ms to compile the shader (0.5 ms
when Metal's shader cache has it), 0.4 ms for the pipeline.</li>
</ol></div>
<p class="muted">Generated by tools/profile.py (<code>make profile</code>).</p>
</main></body></html>""")
    path = os.path.join(OUT, "report.html")
    with open(path, "w") as f:
        f.write("\n".join(S))
    print("wrote", path)


if __name__ == "__main__":
    args = sys.argv[1:]
    only = "--report-only" in args
    args = [a for a in args if a != "--report-only"]
    main(args or ["v0_naive", "v0_O3"], measure=not only)
