#!/usr/bin/env python3
"""make_feynman.py: writes feynman.svg (three panels: inclusive DIS, Sullivan process, Pythia remnant fragmentation).
Hand-drawn SVG; only the wavy photon lines are computed here.  Usage: python3 make_feynman.py [out.svg]"""
import math, sys

def wavy(x1, y1, x2, y2, amp=5, wl=11):
    L = math.hypot(x2 - x1, y2 - y1); ux, uy = (x2 - x1) / L, (y2 - y1) / L; nx, ny = -uy, ux
    n = max(int(L / wl * 2) * 8, 16); pts = []
    for i in range(n + 1):
        s = L * i / n; a = amp * math.sin(2 * math.pi * s / wl)
        pts.append(f"{x1 + ux * s + nx * a:.1f},{y1 + uy * s + ny * a:.1f}")
    return f'<polyline points="{" ".join(pts)}" fill="none" stroke="#1b9e77" stroke-width="2"/>'

def fermion(x1, y1, x2, y2, col="#222", w=2):  # line with an arrow at its middle
    mx, my = (x1 + x2) / 2, (y1 + y2) / 2
    return (f'<line x1="{x1}" y1="{y1}" x2="{mx:.1f}" y2="{my:.1f}" stroke="{col}" stroke-width="{w}" marker-end="url(#a)"/>'
            f'<line x1="{mx:.1f}" y1="{my:.1f}" x2="{x2}" y2="{y2}" stroke="{col}" stroke-width="{w}"/>')

def text(x, y, s, size=13, col="#222", anchor="start", bold=False, italic=False):
    extra = (' font-weight="bold"' if bold else '') + (' font-style="italic"' if italic else '')
    return f'<text x="{x}" y="{y}" font-size="{size}" fill="{col}" text-anchor="{anchor}"{extra}>{sub(s)}</text>'

def sub(t):  # x_K -> x with subscript K (SVG tspan)
    import re
    return re.sub(r"([A-Za-z])_([A-Za-zΛ0-9])", r'\1<tspan baseline-shift="sub" font-size="75%">\2</tspan>', t)

def blob(cx, cy, rx, ry, fill, stroke):
    return f'<ellipse cx="{cx}" cy="{cy}" rx="{rx}" ry="{ry}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"/>'

def outlines(x0, y0, angles, L=55, col="#888"):
    return "".join(f'<line x1="{x0}" y1="{y0}" x2="{x0 + L * math.cos(math.radians(a)):.1f}" '
                   f'y2="{y0 - L * math.sin(math.radians(a)):.1f}" stroke="{col}" stroke-width="1.6"/>' for a in angles)

W, H = 1000, 400
o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" font-family="Helvetica, Arial, sans-serif">',
     f'<rect width="{W}" height="{H}" fill="#fff"/>',
     '<defs><marker id="a" viewBox="0 0 10 10" refX="5" refY="5" markerWidth="7" markerHeight="7" orient="auto">'
     '<path d="M0,0 L10,5 L0,10 z" fill="context-stroke"/></marker></defs>']

# ---------------- (a) inclusive DIS -----------------------------------------------------------------
X = 0
o.append(text(X + 160, 26, "(a) inclusive DIS: e p → e′ X", 15, "#12355b", "middle", True))
o.append(fermion(X + 30, 70, X + 140, 110)); o.append(text(X + 22, 64, "e", 15))
o.append(fermion(X + 140, 110, X + 270, 60)); o.append(text(X + 276, 60, "e′", 15))
o.append(wavy(X + 140, 110, X + 160, 245)); o.append(text(X + 162, 180, "γ* (q)", 14, "#1b9e77"))
o.append(text(X + 168, 197, "Q² = −q²", 12, "#1b9e77"))
o.append(fermion(X + 30, 300, X + 128, 288, "#d95f02", 3)); o.append(text(X + 18, 318, "p (P)", 15, "#d95f02"))
o.append(blob(X + 160, 280, 40, 30, "#fde3cf", "#d95f02")); o.append(text(X + 160, 285, "F₂ᵖ(x, Q²)", 12, "#a64400", "middle"))
o.append(outlines(X + 198, 282, [25, 8, -8, -25], 70)); o.append(text(X + 278, 288, "X", 15, "#555"))
o.append(text(X + 160, 360, "photon hits a quark of the proton", 12, "#444", "middle"))
o.append(text(X + 160, 376, "(probability ∝ proton structure F₂ᵖ)", 12, "#444", "middle"))

# ---------------- (b) Sullivan process ---------------------------------------------------------------
X = 335
o.append(text(X + 165, 26, "(b) Sullivan process: e p → e′ Λ X", 15, "#12355b", "middle", True))
o.append(fermion(X + 30, 60, X + 140, 95)); o.append(text(X + 22, 54, "e", 15))
o.append(fermion(X + 140, 95, X + 270, 50)); o.append(text(X + 276, 50, "e′", 15))
o.append(wavy(X + 140, 95, X + 150, 175)); o.append(text(X + 156, 142, "γ*", 14, "#1b9e77"))
o.append(blob(X + 150, 198, 34, 24, "#e6e2f3", "#7570b3")); o.append(text(X + 150, 203, "F₂ᴷ(x_K, Q²)", 11, "#4a3f8a", "middle"))
o.append(outlines(X + 182, 196, [30, 12, -5], 70)); o.append(text(X + 258, 175, "X", 15, "#555"))
o.append(f'<line x1="{X + 135}" y1="{X * 0 + 305}" x2="{X + 148}" y2="222" stroke="#7570b3" stroke-width="2.5" stroke-dasharray="7,4"/>')
o.append(text(X + 40, 250, "K⁺ (virtual)", 13, "#7570b3")); o.append(text(X + 30, 268, "t = (P − P_Λ)²", 12, "#7570b3"))
o.append(fermion(X + 30, 320, X + 135, 305, "#d95f02", 3)); o.append(text(X + 18, 340, "p (P)", 15, "#d95f02"))
o.append(fermion(X + 135, 305, X + 300, 320, "#c2185b", 3)); o.append(text(X + 262, 342, "Λ (tag)", 15, "#c2185b", "middle", True))
o.append(f'<circle cx="{X + 135}" cy="305" r="5" fill="#7570b3"/>')
o.append(text(X + 150, 300, "f_K(x_L, t)", 12, "#7570b3"))
o.append(text(X + 175, 360, "the photon hits a kaon emitted by the proton;", 12, "#444", "middle"))
o.append(text(X + 175, 376, "σ ∝ flux f_K × kaon structure F₂ᴷ;  x_K = x / (1 − x_L)", 12, "#444", "middle"))

# ---------------- (c) Pythia: remnant fragmentation ---------------------------------------------------
X = 680
o.append(text(X + 160, 26, "(c) Pythia: forward Λ from the remnant", 15, "#12355b", "middle", True))
o.append(fermion(X + 30, 60, X + 140, 95)); o.append(text(X + 22, 54, "e", 15))
o.append(fermion(X + 140, 95, X + 270, 50)); o.append(text(X + 276, 50, "e′", 15))
o.append(wavy(X + 140, 95, X + 135, 195)); o.append(text(X + 146, 148, "γ*", 14, "#1b9e77"))
o.append(fermion(X + 105, 262, X + 135, 195, "#222", 2)); o.append(text(X + 98, 232, "q", 14, "#222", "end"))
o.append(fermion(X + 135, 195, X + 280, 160, "#222", 2)); o.append(text(X + 286, 160, "jet", 13, "#555"))
o.append(fermion(X + 30, 300, X + 100, 284, "#d95f02", 3)); o.append(text(X + 18, 322, "p", 15, "#d95f02"))
o.append(blob(X + 112, 280, 22, 18, "#fde3cf", "#d95f02"))
# remnant (diquark) as a double line into a string / fragmentation box
o.append(f'<line x1="{X + 132}" y1="285" x2="{X + 200}" y2="298" stroke="#d95f02" stroke-width="2"/>'
         f'<line x1="{X + 132}" y1="291" x2="{X + 200}" y2="304" stroke="#d95f02" stroke-width="2"/>')
o.append(text(X + 150, 334, "remnant (ud)", 12, "#a64400"))
o.append(f'<rect x="{X + 200}" y="284" width="46" height="30" rx="6" fill="#f5f5f5" stroke="#888"/>')
o.append(text(X + 223, 303, "string", 11, "#555", "middle"))
o.append(fermion(X + 246, 300, X + 315, 312, "#c2185b", 3)); o.append(text(X + 300, 332, "Λ", 15, "#c2185b", "middle", True))
o.append(outlines(X + 246, 292, [30, 15], 45))
o.append(text(X + 160, 360, "photon hits a proton quark; the Λ comes from", 12, "#444", "middle"))
o.append(text(X + 160, 376, "fragmentation of the remnant: no kaon, no F₂ᴷ", 12, "#444", "middle"))

o.append('</svg>')
open(sys.argv[1] if len(sys.argv) > 1 else "feynman.svg", "w").write("\n".join(o))
