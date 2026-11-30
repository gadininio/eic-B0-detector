#!/usr/bin/env python3
"""Wrap a Markdown file into a self-rendering HTML page (marked + MathJax) for Chrome print-to-PDF.
Usage: build.py in.md out.html"""
import json, sys
md = open(sys.argv[1], encoding="utf-8").read()
html = """<!doctype html><html><head><meta charset="utf-8"><title>Kaon SF workflow</title>
<style>
@page { size: A4; margin: 16mm 15mm; }
body { font-family: "Charter", "Georgia", serif; font-size: 10.2pt; line-height: 1.42; color: #1a1a1a; }
h1 { font-size: 19pt; margin: 0 0 4pt; color: #12355b; }
h2 { font-size: 14pt; margin: 18pt 0 6pt; color: #12355b; border-bottom: 1.5px solid #12355b; padding-bottom: 2pt; break-after: avoid; }
h3 { font-size: 11.5pt; margin: 12pt 0 4pt; color: #24507a; break-after: avoid; }
p, li { orphans: 3; widows: 3; }
table { border-collapse: collapse; width: 100%; margin: 6pt 0 10pt; font-size: 8.9pt; break-inside: auto; }
tr { break-inside: avoid; }
th, td { border: 1px solid #c9d2dc; padding: 3pt 5pt; vertical-align: top; text-align: left; }
th { background: #eaf0f6; }
code { font-family: "Menlo", monospace; font-size: 8.3pt; background: #f3f4f6; padding: 0 2px; border-radius: 2px; word-break: break-word; }
pre { background: #f3f4f6; padding: 6pt 8pt; border-radius: 4px; font-size: 8pt; white-space: pre-wrap; break-inside: avoid; }
pre code { background: none; padding: 0; }
img { display: block; max-width: 100%; margin: 8pt auto 4pt; break-inside: avoid; }
p:has(> img) { break-inside: avoid; break-after: avoid; margin: 0; }
h2#contents-h, .toc-h { }
ul.toc { list-style: none; padding-left: 0; columns: 2; column-gap: 24pt; font-size: 9.6pt; }
ul.toc > li { margin: 3pt 0 1pt; font-weight: bold; break-inside: avoid-column; }
ul.toc ul { list-style: none; padding-left: 14pt; font-weight: normal; margin: 1pt 0 3pt; }
ul.toc a { color: #12355b; text-decoration: none; }
hr { border: none; border-top: 1px solid #ddd; margin: 12pt 0; }
mjx-container[display="true"] { margin: 6pt 0 !important; }
</style>
<script src="https://cdn.jsdelivr.net/npm/marked@12.0.2/marked.min.js"></script>
<script>
window.MathJax = { tex: { inlineMath: [['\\\\(','\\\\)']], displayMath: [['\\\\[','\\\\]']] },
  svg: { fontCache: 'global' }, startup: { typeset: false } };
</script>
<script src="https://cdn.jsdelivr.net/npm/mathjax@3.2.2/es5/tex-svg.js"></script>
</head><body><div id="c"></div>
<script>
const md = __MD__;
// protect math from Markdown: $$...$$ then $...$ (not inside code)
const store = [];
let src = md.replace(/(```[\\s\\S]*?```|`[^`\\n]*`)/g, m => { store.push(m); return '@@C' + (store.length-1) + '@@'; });
const math = [];
src = src.replace(/\\$\\$([\\s\\S]+?)\\$\\$/g, (m, t) => { math.push('\\\\[' + t + '\\\\]'); return '@@M' + (math.length-1) + '@@'; });
src = src.replace(/\\$([^$\\n]+?)\\$/g, (m, t) => { math.push('\\\\(' + t + '\\\\)'); return '@@M' + (math.length-1) + '@@'; });
src = src.replace(/@@C(\\d+)@@/g, (m, i) => store[+i]);
let out = marked.parse(src);
out = out.replace(/@@M(\\d+)@@/g, (m, i) => math[+i].replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;'));
document.getElementById('c').innerHTML = out;
// style the table of contents: the list right after the "Contents" heading
for (const h of document.querySelectorAll('h2')) { if (h.textContent.trim() === 'Contents') {
  const ul = h.nextElementSibling; if (ul && ul.tagName === 'UL') { ul.classList.add('toc'); ul.style.breakAfter = 'page'; } } }
MathJax.startup.promise.then(() => MathJax.typesetPromise()).then(() => { document.title = 'READY'; });
</script></body></html>"""
open(sys.argv[2], "w", encoding="utf-8").write(html.replace("__MD__", json.dumps(md)))
