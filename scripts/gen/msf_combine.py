#!/usr/bin/env python3
"""msf_combine.py: combine the chunks of a Sullivan sample (scripts/condor/msf_gen.sub) and split them into files.

   python3 scripts/gen/msf_combine.py <chunk dir> <out dir> <prefix> [nper=500] [first=601]

Reads every <chunk>_gen.txt in <chunk dir> (line MSF_SUMMARY of scripts/gen/msf_reweight.C) and its <chunk>.hepmc.
All chunks must have been unweighted with the same fixed wmax (WMAX); then every kept event has the same weight and
  sigma_F(combined) = sum_i sigma_F,i * nTrials_i / sum_i nTrials_i      (the same phase-space volume in every chunk),
  luminosity = N_kept / sigma_F.
Writes <out dir>/<prefix>_s<first>.hepmc, ... (nper events each, renumbered from 0) and <out dir>/<prefix>_gen.txt
(the combined numbers and one line per chunk).
"""
# Steps: 1. read the MSF_SUMMARY line of every chunk (in natural order of the file names: c2 before c10) and check
# that all have the same wmax; 2. combine the cross sections, weighting each chunk by its nTrials; 3. copy the events
# of all chunks, in that order, into files of nper events; 4. write <prefix>_gen.txt (last line MSF_COMBINED) and
# print its first four lines.
import glob
import os
import re
import sys

HEADER = "HepMC::Version 3.02.02\nHepMC::Asciiv3-START_EVENT_LISTING\n"
FOOTER = "HepMC::Asciiv3-END_EVENT_LISTING\n"


# ===== Reading the chunks =====
def summary(txt):
    """The MSF_SUMMARY line of a chunk's _gen.txt as a dict {name: value}."""
    with open(txt) as f:
        for line in f:
            if line.startswith("MSF_SUMMARY"):
                fields = line.split()[1:]
                return {fields[i]: float(fields[i + 1]) for i in range(0, len(fields) - 1, 2)}
    sys.exit(f"no MSF_SUMMARY in {txt}")


def events(path):
    """The events of a HepMC3 file one by one, each a list of its lines (with newline), starting with its "E" line."""
    current = None
    with open(path) as f:
        for line in f:
            if line.startswith("HepMC::"):
                continue
            if line.startswith("E "):
                if current:
                    yield current
                current = [line]
            elif current is not None:
                current.append(line)
    if current:
        yield current


def natural_key(path):
    """Sort key with the numbers in the path compared as numbers (chunk c2 before c10)."""
    return [int(part) if part.isdigit() else part for part in re.split(r"(\d+)", path)]


# ===== Writing the split files =====
class SplitWriter:
    """Writes events into <out dir>/<prefix>_s<first>.hepmc, _s<first+1>, ... with nper events each,
    renumbered from 0 in each file."""

    def __init__(self, odir, prefix, nper, first):
        self.odir = odir
        self.prefix = prefix
        self.nper = nper
        self.first = first
        self.nfiles = 0
        self.nevents = 0
        self.out = None

    def add(self, event):
        if self.nevents % self.nper == 0:
            self.close()
            path = os.path.join(self.odir, f"{self.prefix}_s{self.first + self.nfiles}.hepmc")
            self.out = open(path, "w")
            self.out.write(HEADER)
            self.nfiles += 1
        fields = event[0].split()
        self.out.write(f"E {self.nevents % self.nper} {fields[2]} {fields[3]}\n" + "".join(event[1:]))
        self.nevents += 1

    def close(self):
        if self.out:
            self.out.write(FOOTER)
            self.out.close()
            self.out = None


# ===== Main =====
def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    cdir, odir, prefix = sys.argv[1:4]
    nper = int(sys.argv[4]) if len(sys.argv) > 4 else 500
    first = int(sys.argv[5]) if len(sys.argv) > 5 else 601

    # --- 1. Chunk summaries
    txts = sorted(glob.glob(os.path.join(cdir, "*_gen.txt")), key=natural_key)
    if not txts:
        sys.exit(f"no *_gen.txt in {cdir}")
    chunks = [(txt, summary(txt)) for txt in txts]
    wmax_values = {s["wmax"] for _, s in chunks}
    if len(wmax_values) != 1:
        sys.exit(f"chunks have different wmax {sorted(wmax_values)}: not combinable")

    # --- 2. Combined cross sections (weighted by nTrials)
    n_trials = sum(s["nTrials"] for _, s in chunks)
    sigma_f = sum(s["sigmaF_nb"] * s["nTrials"] for _, s in chunks) / n_trials
    sigma = sum(s["sigma_nb"] * s["nTrials"] for _, s in chunks) / n_trials
    n_kept = int(sum(s["nKept"] for _, s in chunks))
    excess = max(s.get("excessFrac", 0) for _, s in chunks)

    # --- 3. Events of all chunks into the split files
    os.makedirs(odir, exist_ok=True)
    writer = SplitWriter(odir, prefix, nper, first)
    for txt, _ in chunks:
        for event in events(txt[: -len("_gen.txt")] + ".hepmc"):
            writer.add(event)
    writer.close()
    nfile = writer.nfiles
    if writer.nevents != n_kept:
        sys.exit(f"read {writer.nevents} events but the summaries say {n_kept}")

    # --- 4. Summary file
    lumi_pb = n_kept / (sigma_f * 1e3)
    lines = [
        f"# python3 scripts/gen/msf_combine.py {' '.join(sys.argv[1:])}",
        f"chunks {len(chunks)}, nTrials {n_trials:.0f}, wmax {wmax_values.pop():g}, "
        f"largest excess above wmax {100 * excess:.3g} %",
        f"sigma (generated phase space) {sigma:.6g} nb, sigma_F (filtered = the kept events) {sigma_f:.6g} nb",
        f"kept {n_kept} events = {lumi_pb:.6g} pb^-1 -> {nfile} files {prefix}_s{first}..{first + nfile - 1}.hepmc "
        f"({nper} per file)",
        "# per chunk: file, nTrials, sigma_F [nb], kept",
    ]
    for txt, s in chunks:
        lines.append(f"{os.path.basename(txt)} {s['nTrials']:.0f} {s['sigmaF_nb']:.6g} {s['nKept']:.0f}")
    lines.append(f"MSF_COMBINED sigmaF_nb {sigma_f:.6g} nKept {n_kept} lumi_pb {lumi_pb:.6g} files {nfile} first {first}")
    with open(os.path.join(odir, f"{prefix}_gen.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines[:4]))


if __name__ == "__main__":
    main()
