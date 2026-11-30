#!/usr/bin/env python3
"""make_toc.py: add explicit anchors to the numbered headings of a Markdown file and (re)write a clickable table of
contents between <!-- toc --> and <!-- /toc -->. Idempotent: rerun after every edit.

  python3 make_toc.py kaon_sf_workflow.md

Anchors: "## 1. Physics" -> sec-1, "### 1.2 ..." -> sec-1-2, "## Appendix A. ..." -> app-a, "### A.3 ..." -> app-a-3.
They are written as <a id="..."></a> on the line before the heading, which works on GitHub and in the HTML/PDF render.
The TOC lists ## and ### headings; it is inserted after the first paragraph block if no markers exist yet."""
import re, sys

path = sys.argv[1]
lines = open(path, encoding="utf-8").read().split("\n")

def anchor(title):
    m = re.match(r"Appendix ([A-Z])\.", title)
    if m: return "app-" + m.group(1).lower()
    m = re.match(r"([A-Z])\.(\d+)\s", title)
    if m: return f"app-{m.group(1).lower()}-{m.group(2)}"
    m = re.match(r"(\d+(?:\.\d+)*)\.?\s", title)
    if m: return "sec-" + m.group(1).replace(".", "-")
    return None

# drop old anchors and old TOC
out, skip, fence = [], False, False
for l in lines:
    if l.strip() == "<!-- toc -->": skip = True; continue
    if l.strip() == "<!-- /toc -->": skip = False; continue
    if skip: continue
    if re.fullmatch(r'<a id="(sec|app)-[a-z0-9-]+"></a>', l.strip()): continue
    out.append(l)
lines = out

# add anchors, collect entries
out, toc, fence = [], [], False
for l in lines:
    if l.startswith("```"): fence = not fence
    m = None if fence else re.match(r"(#{2,3}) (.+)$", l)
    if m:
        a = anchor(m.group(2))
        if a:
            out.append(f'<a id="{a}"></a>')
            toc.append((len(m.group(1)), m.group(2), a))
    out.append(l)
lines = out

block = ["<!-- toc -->", "## Contents", ""]
for level, title, a in toc:
    block.append(("" if level == 2 else "    ") + f"- [{title}](#{a})")
block += ["", "<!-- /toc -->"]

# insert before the first "---" separator (after the title and introduction)
i = lines.index("---")
lines = lines[:i] + block + [""] + lines[i:]
open(path, "w", encoding="utf-8").write("\n".join(lines))
print(f"{len(toc)} headings in the table of contents")
