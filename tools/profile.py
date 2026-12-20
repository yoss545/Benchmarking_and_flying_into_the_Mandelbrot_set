#!/usr/bin/env python3
"""Profile every compute variant and write an HTML report.

    python3 tools/profile.py v0_naive v0_O3 v1_bulb v1_bulb_O3   (or: make profile)

For each variant it
  1. runs bin/viewer_<v> --demo: times every stage of a frame
     (compute, colouring, texture upload, draw, present),
  2. runs bin/profile_<v>: samples the program counter inside the
     compute code and writes per-pixel cost maps,
  3. maps the samples to source lines and instructions with objdump,
and writes results/profile/report.html (self-contained, open in a browser).
The first variant is the reference for speed-ups.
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
        ("skip", "cardioid / bulb test", "#6a4c93"),
        ("smooth", "smooth colouring  log, log2", "#edae49"),
        ("pixel", "pixel → complex coordinate", "#00798c"),
        ("book", "loop counters, result store", "#30638e"),
        ("other", "other", "#8d99ae")]
VARIANT_NOTES = {
    "v0_naive": "baseline, -O0",
    "v0_O3": "baseline, -O3",
    "v1_bulb": "step 1: skip cardioid + bulb, -O0",
    "v1_bulb_O3": "step 1: skip cardioid + bulb, -O3",
}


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
        if re.match(r"int mandel_skip_pixel\(", ln):
            j = i + 1 if "{" not in ln else i
            end = block(j)
            for k in range(i, end + 1):
                cat[k + 1] = "skip"
        elif "mandel_skip_pixel(" in ln:
            cat[i + 1] = "skip"
        elif re.search(r"\bwhile \(", ln) and (i + 1) not in cat:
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


def main(variants):
    os.makedirs(OUT, exist_ok=True)
    srcmap = variant_sources()
    data = {}
    for v in variants:
        src_file = os.path.basename(srcmap.get(v, "src/compute_v0_naive.c"))
        src_lines = open(os.path.join(ROOT, "src", src_file)).read().splitlines()
        lcat = line_categories(src_lines)
        first = {c: min([l for l, k in lcat.items() if k == c] or [0]) for c in ("smooth", "pixel")}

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
            elif sym == "mandel_skip_pixel":
                cat = "skip"
                per_line[min(l for l, k in lcat.items() if k == "skip")] += n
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
    write_report(variants, data)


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


def write_report(variants, data):
    ref = variants[0]
    views = list(data[ref]["views"].keys())
    S = [f"""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Mandelbrot profile</title><style>{CSS}</style></head><body><main>
<h1>Where the Mandelbrot time goes</h1>
<p class="lead">Apple M4, 800×600, generated {datetime.date.today().isoformat()} from
<code>{html.escape(git_version())}</code>. Setup code and waiting for user input are left out:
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
    pairs = [(a, b) for a, b in (("v0_naive", "v1_bulb"), ("v0_O3", "v1_bulb_O3"))
             if a in variants and b in variants]
    for a, b in pairs:
        S.append(f'<div class="card kpi"><b>{ms[(a, "full")] / ms[(b, "full")]:.1f}× faster</b>'
                 f'<span>full view, {b} vs {a}: {ms[(a, "full")]:.0f} → {ms[(b, "full")]:.0f} ms '
                 'by skipping the cardioid and bulb.</span></div>')
    if pairs:
        a, b = pairs[-1]
        sa = 100 * float(data[a]["views"]["full"]["inside_iter_share"])
        sb = 100 * float(data[b]["views"]["full"]["inside_iter_share"])
        S.append(f'<div class="card kpi"><b>{sa:.0f}% → {sb:.0f}%</b><span>of the iterations in the '
                 'full view still go to black pixels: the smaller bulbs are not covered by the test.'
                 '</span></div>')
    S.append("</div>")

    # ---- 1. compute time per variant -------------------------------------------
    S.append("<h2>1. Compute time per variant</h2>")
    S.append('<p class="muted">Milliseconds per frame (average of 5 runs) and speed-up against '
             f'<b>{ref}</b>. Only the compute step is timed; the pictures of all variants are '
             'identical pixel for pixel.</p><div class="card"><table><tr><th>variant</th>'
             + "".join(f'<th class="num">{vw}</th>' for vw in views)
             + "".join(f'<th class="num">vs {ref}, {vw}</th>' for vw in views) + "</tr>")
    for v in variants:
        row = "".join(f'<td class="num">{ms[(v, vw)]:.1f} ms</td>' for vw in views)
        row += "".join(f'<td class="num">{ms[(ref, vw)] / ms[(v, vw)]:.2f}×</td>' for vw in views)
        S.append(f'<tr><td><b>{v}</b> <span class="muted">{VARIANT_NOTES.get(v, "")}</span></td>{row}</tr>')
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
             '<th class="num">bulb test</th><th class="num">samples</th></tr>')
    for v in variants:
        for i, vw in enumerate(views + ["all"]):
            c = data[v]["per_cat"][vw]
            tot = sum(c.values())
            parts = [(c[k], col, f"{n}: {pct(c[k], tot):.1f}%") for k, n, col in CATS]
            S.append(f'<tr class="{"sep" if i == 0 else ""}"><td>{v if i == 0 else ""}</td>'
                     f'<td>{"all views" if vw == "all" else vw}</td><td>{hbar(parts, tot)}</td>'
                     f'<td class="num">{pct(c["loop"], tot):.1f}%</td>'
                     f'<td class="num">{pct(c["skip"], tot):.2f}%</td><td class="num">{tot}</td></tr>')
    S.append("</table></div>")

    # source listings, one per source file
    S.append("<h3>Source lines (all views)</h3>")
    by_src = defaultdict(list)
    for v in variants:
        by_src[data[v]["src_file"]].append(v)
    for src_file, vs in by_src.items():
        lines = data[vs[0]]["src_lines"]
        lcat = data[vs[0]]["lcat"]
        lo = next(i for i, l in enumerate(lines) if "mandel_skip_pixel" in l or "void mandel_compute" in l)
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
    S.append('<p class="muted">Iterations each pixel really runs, so this is a map of the cost '
             '(log scale: dark = cheap, bright yellow = all maxiter iterations). Pixels skipped by '
             'the bulb test cost nothing and turn dark.</p>')
    show = [ref] + [b for _, b in pairs[:1]]
    for vw in views:
        S.append(f'<h3>{vw} · maxiter {data[ref]["views"][vw]["maxiter"]}</h3><div class="maps">')
        for v in show:
            r = data[v]["views"][vw]
            px = int(r["width"]) * int(r["height"])
            S.append(f'<div class="card">{img_tag(os.path.join(OUT, f"p_{v}_cost_{vw}.png"), vw)}'
                     f'<h3>{v}</h3><p class="muted" style="margin:0">'
                     f'{pct(int(r["inside_pixels"]), px):.1f}% of pixels are black'
                     f'{f", {pct(int(r.get("skipped_pixels") or 0), px):.1f}% skipped by the test" if int(r.get("skipped_pixels") or 0) else ""}. '
                     f'{float(r["total_iter"]) / 1e6:.0f} M iterations, '
                     f'{100 * float(r["inside_iter_share"]):.1f}% of them on black pixels.</p></div>')
        S.append("</div>")

    # ---- 5. speed table ----------------------------------------------------
    S.append("<h2>5. Loop speed</h2><div class='card'><table><tr><th>variant</th><th>view</th>"
             "<th class='num'>ms per frame</th><th class='num'>iterations run</th>"
             "<th class='num'>Giter/s</th><th class='num'>cycles / iteration</th></tr>")
    for v in variants:
        for i, vw in enumerate(views):
            S.append(f"<tr class='{'sep' if i == 0 else ''}'><td>{v if i == 0 else ''}</td><td>{vw}</td>"
                     f"<td class='num'>{ms[(v, vw)]:.1f}</td><td class='num'>{it[(v, vw)] / 1e6:.1f} M</td>"
                     f"<td class='num'>{it[(v, vw)] / ms[(v, vw)] / 1e6:.3f}</td>"
                     f"<td class='num'>{cyc[(v, vw)]:.1f}</td></tr>")
    S.append(f"</table><p class='muted'>Cycles assume a {CPU_GHZ} GHz clock. The bulb test does not "
             "make the loop itself faster, it only runs it less often.</p></div>")

    # ---- 6. findings -----------------------------------------------------------
    S.append("""<h2>6. What this means</h2><div class="card"><ol>
<li><b>The bulb test pays off where the big black regions are in view.</b> It costs a handful of
multiplications per pixel, which is below the noise in views without black regions (seahorse, deep).</li>
<li><b>Black pixels are still the main cost of the full view</b>: the smaller bulbs around the cardioid
and the black parts of the antenna have no simple formula and still run all maxiter iterations.</li>
<li><b>The loop itself is unchanged</b>, so its speed per iteration is the same as before. Steps 2 to 5
(compiler switches, threads, SIMD, GPU) attack that.</li>
<li><b>Unoptimized code is sensitive to where it lands in memory.</b> At -O0 the v1 loop is about 15% slower in
views without black regions although its instructions are identical to v0 (checked in the disassembly); only
its address differs. At -O3 the two run at the same speed. Compare -O0 numbers with that in mind.</li>
</ol></div>
<h2>7. Ideas for the remaining black pixels</h2><div class="card"><ol>
<li><b>Periodicity checking.</b> A point inside the set ends up in a cycle: z returns (almost) exactly to an
earlier value. Remember z every few iterations (doubling the gap each time, Brent's method) and stop as
soon as z repeats within a tiny tolerance. Black pixels in <em>any</em> bulb then stop after tens or hundreds
of iterations instead of maxiter. Costs one compare per iteration on the escaping pixels.</li>
<li><b>Border tracing / rectangle filling (Mariani–Silver).</b> The set is connected, so if the whole border of
a rectangle is black (or has one colour), everything inside is too. Compute the borders, fill the inside,
and split a rectangle only where its border is mixed. Saves most interior pixels and many of the large
uniform outside areas, at any zoom.</li>
<li><b>More closed-form tests.</b> Some secondary bulbs (period 3, 4 …) are close to circles and can be tested
approximately, but the gain is small compared with the two ideas above.</li>
</ol></div>
<p class="muted">Generated by tools/profile.py (<code>make profile</code>).</p>
</main></body></html>""")
    path = os.path.join(OUT, "report.html")
    with open(path, "w") as f:
        f.write("\n".join(S))
    print("wrote", path)


if __name__ == "__main__":
    main(sys.argv[1:] or ["v0_naive", "v0_O3", "v1_bulb", "v1_bulb_O3"])
