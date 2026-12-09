#!/usr/bin/env python3
"""hepmc_split.py: split a HepMC3 ASCII file into files of NPER events, renumbering the events from 0 in each file.

   python3 scripts/gen/hepmc_split.py <in.hepmc> <prefix> [nper=500] [first=501]
   -> <prefix>_s<first>.hepmc, <prefix>_s<first+1>.hepmc, ... in the current folder (the last one may be shorter).
Used by scripts/gen/msf_sullivan.sh (Sullivan sample, 20 x 500 events = msf_9x130_s501..520).
"""
import sys

def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    inp, prefix = sys.argv[1], sys.argv[2]
    nper = int(sys.argv[3]) if len(sys.argv) > 3 else 500
    first = int(sys.argv[4]) if len(sys.argv) > 4 else 501
    events, cur = [], None
    with open(inp) as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("E "):
                cur = [line]
                events.append(cur)
            elif line.startswith("HepMC::"):
                continue
            elif cur is not None:
                cur.append(line)
    nfiles = (len(events) + nper - 1) // nper
    for j in range(nfiles):
        with open(f"{prefix}_s{first + j}.hepmc", "w") as out:
            out.write("HepMC::Version 3.02.02\nHepMC::Asciiv3-START_EVENT_LISTING\n")
            for i, ev in enumerate(events[nper * j:nper * (j + 1)]):
                p = ev[0].split()
                out.write(f"E {i} {p[2]} {p[3]}\n" + "".join(l + "\n" for l in ev[1:]))
            out.write("HepMC::Asciiv3-END_EVENT_LISTING\n")
    print(f"{len(events)} events -> {nfiles} files {prefix}_s{first}..{first + nfiles - 1}.hepmc ({nper} per file)")

if __name__ == "__main__":
    main()
