#!/bin/bash
# results/02_geometric_acceptance/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 02  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-22, commit e0c4cf3.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 02 Geometric acceptance =====

root -l -b -q 'macros/acceptance/b0_geometric_acceptance.C+("/eos/user/g/gninio/eic/geantino/geantino_old_5000.edm4hep.root","results/02_geometric_acceptance/geometric_acceptance_old")' > results/02_geometric_acceptance/geometric_acceptance_old.txt
# creates: results/02_geometric_acceptance/geometric_acceptance_old.txt
#          results/02_geometric_acceptance/geometric_acceptance_old.png  <- geantino straight lines at the Lambda-gun angles crossing >= 1 / >= 3 / 4 B0 layers
#          results/02_geometric_acceptance/geometric_acceptance_old.pdf  (same figure)

root -l -b -q 'macros/acceptance/b0_geometric_acceptance.C+("/eos/user/g/gninio/eic/geantino/geantino_new_5000.edm4hep.root","results/02_geometric_acceptance/geometric_acceptance_new")' > results/02_geometric_acceptance/geometric_acceptance_new.txt
# creates: results/02_geometric_acceptance/geometric_acceptance_new.txt
#          results/02_geometric_acceptance/geometric_acceptance_new.png  <- geantino straight lines at the Lambda-gun angles crossing >= 1 / >= 3 / 4 B0 layers
#          results/02_geometric_acceptance/geometric_acceptance_new.pdf  (same figure)

