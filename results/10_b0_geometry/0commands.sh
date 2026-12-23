#!/bin/bash
# results/10_b0_geometry/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 10  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-23, commit e610c29.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 10 B0 geometry =====
# Old vs new: sensitive area per station and straight-line coverage maps, from the B0 tracker xml of both epic
# commits (downloaded from GitHub into $EIC_TOP/b0geo, see notes/SUMMARY.md, Reproducing);
# writes b0_coverage_maps{,_beamline}.png (the second with the beam pipe, electron quadrupole and B0 magnet bore)

python3 scripts/geometry/b0area.py /afs/cern.ch/user/g/gninio/private/eic/b0geo results/10_b0_geometry/b0_coverage_maps.png > results/10_b0_geometry/b0_coverage_maps.txt
# creates: results/10_b0_geometry/b0_coverage_maps.txt
#          results/10_b0_geometry/b0_coverage_maps.png           <- B0 stations old vs new: sensitive area and straight-line coverage (>= 3 stations) vs theta and phi
#          results/10_b0_geometry/b0_coverage_maps_beamline.png  <- the same maps with the beam pipe, the electron quadrupole and the B0 magnet bore

