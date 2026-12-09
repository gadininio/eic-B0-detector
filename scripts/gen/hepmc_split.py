#!/usr/bin/env python3
"""hepmc_split.py: split a HepMC3 ASCII file into files of NPER events, renumbering the events from 0 in each file.

   python3 scripts/gen/hepmc_split.py <in.hepmc> <prefix> [nper=500] [first=501]
   -> <prefix>_s<first>.hepmc, <prefix>_s<first+1>.hepmc, ... in the current folder (the last one may be shorter).
Used by scripts/gen/msf_sullivan.sh (Sullivan sample, 20 x 500 events = msf_9x130_s501..520).
"""
# Each output file gets a fresh HepMC3 header and footer; the "E" line of every event is rewritten as
# "E <number in the file> <vertices> <particles>", all other event lines are copied unchanged.
import sys

HEADER = "HepMC::Version 3.02.02\nHepMC::Asciiv3-START_EVENT_LISTING\n"
FOOTER = "HepMC::Asciiv3-END_EVENT_LISTING\n"


def read_events(path):
    """All events of a HepMC3 file, each a list of its lines (without newline), starting with its "E" line.
    The HepMC:: header/footer lines and anything before the first event are dropped."""
    events = []
    current = None
    with open(path) as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("E "):
                current = [line]
                events.append(current)
            elif line.startswith("HepMC::"):
                continue
            elif current is not None:
                current.append(line)
    return events


def write_file(path, events):
    """Write events to a HepMC3 file, renumbered from 0."""
    with open(path, "w") as out:
        out.write(HEADER)
        for number, event in enumerate(events):
            fields = event[0].split()
            out.write(f"E {number} {fields[2]} {fields[3]}\n" + "".join(line + "\n" for line in event[1:]))
        out.write(FOOTER)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    inp = sys.argv[1]
    prefix = sys.argv[2]
    nper = int(sys.argv[3]) if len(sys.argv) > 3 else 500
    first = int(sys.argv[4]) if len(sys.argv) > 4 else 501

    events = read_events(inp)
    nfiles = (len(events) + nper - 1) // nper
    for j in range(nfiles):
        write_file(f"{prefix}_s{first + j}.hepmc", events[nper * j:nper * (j + 1)])
    print(f"{len(events)} events -> {nfiles} files {prefix}_s{first}..{first + nfiles - 1}.hepmc ({nper} per file)")


if __name__ == "__main__":
    main()
