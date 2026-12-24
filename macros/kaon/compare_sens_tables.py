#!/usr/bin/env python3
"""compare_sens_tables.py: are two kaon_sensitivity.C printouts the same? Compares the selection line ("selected ...")
and every bin row (x_K bin, Q2 bin, MC S, B, expected S, precision, ...), e.g. electron mode "reco12" against "reco"
(make_results.sh section 17, 2026-12-25).

Usage
  python3 macros/kaon/compare_sens_tables.py <out.txt> <a.txt> <b.txt>
Output: <out.txt> (also printed): the number of identical bin rows, whether the selection lines agree, and the rows
that differ.
"""
import re
import sys

ROW = re.compile(r"^\s*[\d.]+-[\d.]+\s+[\d.]+-[\d.]+\s+\|")


# ===== Reading =====
def read(fn):
    """The selection line and the bin rows of a printout."""
    selected = ""
    rows = []
    for line in open(fn):
        if line.startswith("selected "):
            selected = line.strip()
        elif ROW.match(line):
            rows.append(line.rstrip())
    return selected, rows


# ===== Main =====
def main():
    out, a, b = sys.argv[1:4]
    sel_a, rows_a = read(a)
    sel_b, rows_b = read(b)
    same = sum(1 for x, y in zip(rows_a, rows_b) if x == y)
    lines = [f"# {a}", f"#   vs {b}",
             f"bin rows: {same} of {max(len(rows_a), len(rows_b))} identical ({len(rows_a)} vs {len(rows_b)} rows); "
             f"selection line {'identical' if sel_a == sel_b else 'different'}"]
    if sel_a != sel_b:
        lines += ["  a: " + sel_a, "  b: " + sel_b]
    for x, y in zip(rows_a, rows_b):
        if x != y:
            lines += ["  a: " + x, "  b: " + y]
    open(out, "w").write("\n".join(lines) + "\n")
    print("\n".join(lines))


main()
