#!/usr/bin/env python3
"""sens_combine.py: expected precision of F2K with the Sullivan sample as signal and the Pythia Lambda-tagged DIS as
background, bin by bin, from two kaon_sensitivity.C printouts made with the same bins and the same selection.

Usage
  python3 macros/kaon/sens_combine.py <sullivan.txt> <pythia.txt> <outbase> [label]
  Normally run through scripts/make_results.sh (section 12).
Arguments
  sullivan.txt, pythia.txt   kaon_sensitivity.C printouts (same bins, same selection, same luminosity)
  outbase                    output name without extension
  label                      appended to the plot title

Per (x_K, Q2) bin: S = Sullivan expected events (signal), B = Pythia expected events (all its true Lambdas plus its
combinatorial background) + Sullivan combinatorial background, at the luminosity of the printouts (10 fb^-1).
Precision with background sqrt(S + B) / S; without background 1 / sqrt(S). Note: Pythia's high-x_L Lambdas come from
remnant fragmentation and partly describe the same physics as the Sullivan model, so B is a conservative bound.

Output: <outbase>.txt (also printed), <outbase>.png and <outbase>.pdf.
"""
import re, sys, math


# ===== Reading a kaon_sensitivity.C printout =====
def read(fn):
    """Return (lumi [fb^-1], scale = expected events per MC event, {(x_lo, x_hi, Q2_lo, Q2_hi): (S_MC, B_MC)})."""
    scale, lumi, rows = None, None, {}
    for line in open(fn):
        # "... projection to 10 fb^-1 (x 160933)"
        m = re.search(r"projection to ([\d.]+) fb\^-1 \(x ([\d.]+)\)", line)
        if m:
            lumi, scale = float(m.group(1)), float(m.group(2))
        # bin row: "  0.010-0.020      2-5      |    1   0 | ..."
        m = re.match(r"\s+([\d.]+)-([\d.]+)\s+([\d.]+)-([\d.]+)\s+\|\s+(\d+)\s+(\d+)\s+\|", line)
        if m:
            key = (float(m.group(1)), float(m.group(2)), float(m.group(3)), float(m.group(4)))
            rows[key] = (int(m.group(5)), int(m.group(6)))
    return lumi, scale, rows


# ===== Combination per bin =====
def combine(fs, fp, ls_, ss, rs, sp, rp):
    """Table lines and plot points (x_K centre, Q2 low edge, 1/sqrt(S) [%], sqrt(S+B)/S [%])."""
    lines = [f"# S = Sullivan ({fs}), B = Pythia ({fp}), {ls_:.0f} fb^-1",
             "# x_K bin      Q2 bin    | S_MC  S_exp      B_exp     | 1/sqrt(S) | sqrt(S+B)/S | B/S"]
    pts = []
    totS = totB = 0
    for key in sorted(set(rs) | set(rp)):
        sS, sB = rs.get(key, (0, 0))   # Sullivan MC signal, background
        pS, pB = rp.get(key, (0, 0))   # Pythia MC signal, background
        S = sS * ss
        B = sB * ss + (pS + pB) * sp
        totS += S
        totB += B
        if sS == 0:
            lines.append(f"  {key[0]:.3f}-{key[1]:.3f}  {key[2]:4.0f}-{key[3]:<4.0f}| {sS:4d}  {S:9.3g}  {B:9.3g} |    -      |     -       | no Sullivan MC events")
            continue
        p0, p1 = 1 / math.sqrt(S), math.sqrt(S + B) / S
        lines.append(f"  {key[0]:.3f}-{key[1]:.3f}  {key[2]:4.0f}-{key[3]:<4.0f}| {sS:4d}  {S:9.3g}  {B:9.3g} | {100*p0:7.3f} % | {100*p1:8.3f} %  | {B/S:5.1f}")
        pts.append((math.sqrt(key[0] * key[1]), key[2], 100 * p0, 100 * p1))
    lines.append(f"# total in bins: S {totS:.3g}, B {totB:.3g}, B/S {totB/max(totS,1):.1f}; integrated 1/sqrt(S) {100/math.sqrt(totS):.3f} %, sqrt(S+B)/S {100*math.sqrt(totS+totB)/totS:.3f} %")
    return lines, pts


# ===== Plot =====
def plot(pts, ls_, label, out):
    """Precision vs x_K per Q2 bin: filled with background, open without."""
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, ax = plt.subplots(figsize=(8, 5.5))
    cols = {1: "tab:blue", 2: "tab:red", 5: "tab:green", 20: "tab:purple"}
    mk = {1: "o", 2: "s", 5: "^", 20: "v"}
    for q in sorted(cols):
        sel = [p for p in pts if p[1] == q]
        if not sel:
            continue
        off = 1.08 ** ([1, 2, 5, 20].index(q) - 1.5)   # small x offset per Q2 bin
        ax.plot([p[0] * off for p in sel], [p[3] for p in sel], mk[q], color=cols[q], ms=8, label=f"$Q^2$ bin from {q} GeV$^2$: $\\sqrt{{S+B}}/S$")
        ax.plot([p[0] * off for p in sel], [p[2] for p in sel], mk[q], color=cols[q], ms=8, mfc="none", label=f"   $1/\\sqrt{{S}}$")
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.grid(True, which="both", alpha=0.3)
    ax.set_xlabel("$x_K$ (reconstructed)")
    ax.set_ylabel(r"$\delta F_2^K / F_2^K$ (stat.) [%]")
    ax.set_title(f"Expected precision, {ls_:.0f} fb$^{{-1}}$: S = Sullivan, B = Pythia $\\Lambda$s {label}", fontsize=10)
    ax.legend(fontsize=7, ncol=2, loc="lower right")
    fig.tight_layout()
    fig.savefig(out + ".png", dpi=130)
    fig.savefig(out + ".pdf")
    print("wrote", out + ".png")


# ===== Main =====
fs, fp, out = sys.argv[1], sys.argv[2], sys.argv[3]
label = sys.argv[4] if len(sys.argv) > 4 else ""
ls_, ss, rs = read(fs)
lp, sp, rp = read(fp)
assert ls_ == lp, "different luminosity"
lines, pts = combine(fs, fp, ls_, ss, rs, sp, rp)
open(out + ".txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
plot(pts, ls_, label, out)
