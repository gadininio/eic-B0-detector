#!/usr/bin/env python3
"""band_compare.py: the projected x_K u_v^K band of several ways of finding the scattered electron, side by side: per
B0 geometry and x_K bin, the expected selected signal S (at the printouts' luminosity) and the band width (data
statistics with the 2.5 % point-to-point term, as drawn by kaon_pdf_band.C), from kaon_pdf_band.C printouts.

Usage
  python3 macros/kaon/band_compare.py <outbase> <label>=<pdfband.txt> [<label>=<pdfband.txt> ...]
  Normally run through scripts/make_results.sh (section 17, 2026-12-24).
Arguments
  outbase          output name without extension
  label=file       a kaon_pdf_band.C printout (<prefix>_<tag>_eme_<electron>.txt: old and new B0 blocks, same x_K
                   bins in every file) and its name in the table and legend; the first one is the reference of the
                   ratios (e.g. true e)

Output: <outbase>.txt (also printed), <outbase>.png and <outbase>.pdf (top: band width vs x_K; bottom: S relative to
the first electron; left old B0, right new B0). Bins with fewer than 3 simulated signal events (marked * in the
printouts, not drawn by kaon_pdf_band.C) are drawn with open markers. A printout lists only the bins with simulated
signal: bins are matched by their x_K edges, and a bin missing from a printout is shown as "-" (no point).
"""
import re
import sys

GEOMETRIES = ["old B0", "new B0"]
ROW = re.compile(r"^([ *])\s*([\d.]+)-([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.eE+]+)\s+\|\s*([\d.]+)\s+([\d.]+)\s+\|"
                 r"\s*([\d.]+)\s+([\d.]+)\s+\|")


# ===== Reading a kaon_pdf_band.C printout =====
def read(fn):
    """Return {geometry: [row, ...]}, row = dict(lo, hi, xc, smc, sexp, band, bandmc, drawn)."""
    blocks = {}
    current = None
    for line in open(fn):
        m = re.match(r"^# (old B0|new B0):", line)
        if m:
            current = m.group(1)
            blocks[current] = []
            continue
        m = ROW.match(line)
        if not m or current is None:
            continue
        row = {
            "lo": float(m.group(2)),
            "hi": float(m.group(3)),
            "xc": float(m.group(4)),
            "smc": float(m.group(5)),
            "sexp": float(m.group(6)),
            "band": float(m.group(9)),
            "bandmc": float(m.group(10)),
            "drawn": m.group(1) != "*",
        }
        blocks[current].append(row)
    return blocks


# ===== Bins =====
def edges(data, g):
    """The x_K bins (lower, upper) of geometry g present in any printout, in x_K order."""
    found = set()
    for d in data:
        for r in d.get(g, []):
            found.add((r["lo"], r["hi"]))
    return sorted(found)


def find(d, g, edge):
    """The row of bin edge in printout d, geometry g, or None."""
    for r in d.get(g, []):
        if (r["lo"], r["hi"]) == edge:
            return r
    return None


# ===== Table =====
def table(labels, data):
    """Lines of the comparison table: per geometry and x_K bin, S and band width of each electron."""
    lines = []
    lines.append("# projected x_K u_v^K band: expected selected signal S and band width (data stat. with 2.5 %; "
                 "* = fewer than 3 simulated signal events, not drawn)")
    for g in GEOMETRIES:
        bins = edges(data, g)
        if not bins:
            continue
        lines.append(f"# {g}")
        head = f"#  {'x_K bin':<12}"
        for label in labels:
            head += f" | {label + ' S':>14} {'band%':>7}"
        lines.append(head)
        for edge in bins:
            text = f"   {edge[0]:.3f}-{edge[1]:.3f}"
            for d in data:
                r = find(d, g, edge)
                if r is None:
                    text += f" | {'-':>13}  {'-':>7}"
                    continue
                mark = " " if r["drawn"] else "*"
                text += f" | {r['sexp']:>13.4g}{mark} {r['band']:>7.2f}"
            lines.append(text)
    return lines


# ===== Plot =====
def plot(labels, data, out):
    """Band width vs x_K (top) and S relative to the first electron (bottom), old B0 left, new B0 right."""
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    colors = ["black", "tab:orange", "tab:blue", "tab:cyan", "tab:purple", "tab:red"]   # 4th tab:green until 2026-12-27
    markers = ["o", "s", "^", "v", "D", "P"]
    fig, axes = plt.subplots(2, 2, figsize=(12, 8), sharex=True, gridspec_kw={"height_ratios": [3, 2]})
    for col, g in enumerate(GEOMETRIES):
        top = axes[0][col]
        bottom = axes[1][col]
        for j, (label, d) in enumerate(zip(labels, data)):
            offset = 1.06 ** (j - (len(labels) - 1) / 2)   # small x offset per electron
            for r in d.get(g, []):
                r0 = find(data[0], g, (r["lo"], r["hi"]))
                face = colors[j] if r["drawn"] else "none"
                x = r["xc"] * offset
                top.plot([x], [r["band"]], markers[j], color=colors[j], mfc=face, ms=7)
                if r0 is not None and r0["sexp"] > 0:
                    bottom.plot([x], [r["sexp"] / r0["sexp"]], markers[j], color=colors[j], mfc=face, ms=7)
            top.plot([], [], markers[j], color=colors[j], ms=7, label=label)
        top.set_xscale("log")
        top.set_yscale("log")
        top.grid(True, which="both", alpha=0.3)
        top.set_title(g)
        top.set_ylabel("band width [%] (data stat. with 2.5 %)")
        top.legend(fontsize=9, loc="upper left")
        bottom.axhline(1, color="gray", lw=1, ls=":")
        bottom.grid(True, which="both", alpha=0.3)
        bottom.set_xlabel("$x_K$ (bin centre)")
        bottom.set_ylabel(f"S / S({labels[0]})")
    fig.suptitle("Projected $x_K u_v^K$ band, 1 fb$^{-1}$: ways of finding the scattered electron "
                 "(open: fewer than 3 simulated signal events)", fontsize=11)
    fig.tight_layout()
    fig.savefig(out + ".png", dpi=130)
    fig.savefig(out + ".pdf")


# ===== Main =====
def main():
    out = sys.argv[1]
    labels = []
    data = []
    for arg in sys.argv[2:]:
        label, fn = arg.split("=", 1)
        labels.append(label)
        data.append(read(fn))
    lines = table(labels, data)
    open(out + ".txt", "w").write("\n".join(lines) + "\n")
    print("\n".join(lines))
    plot(labels, data, out)


main()
