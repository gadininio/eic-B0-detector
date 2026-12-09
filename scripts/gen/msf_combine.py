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
import glob, os, re, sys


def summary(txt):
    for line in open(txt):
        if line.startswith("MSF_SUMMARY"):
            f = line.split()[1:]
            return {f[i]: float(f[i + 1]) for i in range(0, len(f) - 1, 2)}
    sys.exit(f"no MSF_SUMMARY in {txt}")


def events(path):
    cur = None
    for line in open(path):
        if line.startswith("HepMC::"):
            continue
        if line.startswith("E "):
            if cur:
                yield cur
            cur = [line]
        elif cur is not None:
            cur.append(line)
    if cur:
        yield cur


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    cdir, odir, prefix = sys.argv[1:4]
    nper = int(sys.argv[4]) if len(sys.argv) > 4 else 500
    first = int(sys.argv[5]) if len(sys.argv) > 5 else 601
    txts = sorted(glob.glob(os.path.join(cdir, "*_gen.txt")), key=lambda p: [int(t) if t.isdigit() else t for t in re.split(r"(\d+)", p)])
    if not txts:
        sys.exit(f"no *_gen.txt in {cdir}")
    S = [(t, summary(t)) for t in txts]
    wm = {s["wmax"] for _, s in S}
    if len(wm) != 1:
        sys.exit(f"chunks have different wmax {sorted(wm)}: not combinable")
    nT = sum(s["nTrials"] for _, s in S)
    sigF = sum(s["sigmaF_nb"] * s["nTrials"] for _, s in S) / nT
    sig = sum(s["sigma_nb"] * s["nTrials"] for _, s in S) / nT
    nK = int(sum(s["nKept"] for _, s in S))
    exc = max(s.get("excessFrac", 0) for _, s in S)
    os.makedirs(odir, exist_ok=True)
    nfile, nin, out = 0, 0, None
    for t, _ in S:
        for ev in events(t[: -len("_gen.txt")] + ".hepmc"):
            if nin % nper == 0:
                if out:
                    out.write("HepMC::Asciiv3-END_EVENT_LISTING\n"); out.close()
                out = open(os.path.join(odir, f"{prefix}_s{first + nfile}.hepmc"), "w")
                out.write("HepMC::Version 3.02.02\nHepMC::Asciiv3-START_EVENT_LISTING\n")
                nfile += 1
            p = ev[0].split()
            out.write(f"E {nin % nper} {p[2]} {p[3]}\n" + "".join(ev[1:]))
            nin += 1
    if out:
        out.write("HepMC::Asciiv3-END_EVENT_LISTING\n"); out.close()
    if nin != nK:
        sys.exit(f"read {nin} events but the summaries say {nK}")
    lines = [f"# python3 scripts/gen/msf_combine.py {' '.join(sys.argv[1:])}",
             f"chunks {len(S)}, nTrials {nT:.0f}, wmax {wm.pop():g}, largest excess above wmax {100 * exc:.3g} %",
             f"sigma (generated phase space) {sig:.6g} nb, sigma_F (filtered = the kept events) {sigF:.6g} nb",
             f"kept {nK} events = {nK / (sigF * 1e3):.6g} pb^-1 -> {nfile} files {prefix}_s{first}..{first + nfile - 1}.hepmc ({nper} per file)",
             "# per chunk: file, nTrials, sigma_F [nb], kept"]
    lines += [f"{os.path.basename(t)} {s['nTrials']:.0f} {s['sigmaF_nb']:.6g} {s['nKept']:.0f}" for t, s in S]
    lines.append(f"MSF_COMBINED sigmaF_nb {sigF:.6g} nKept {nK} lumi_pb {nK / (sigF * 1e3):.6g} files {nfile} first {first}")
    open(os.path.join(odir, f"{prefix}_gen.txt"), "w").write("\n".join(lines) + "\n")
    print("\n".join(lines[:4]))


if __name__ == "__main__":
    main()
