#!/bin/bash
# results/03_daughter_acceptance/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 03  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-22, commit e0c4cf3.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 03 Daughter acceptance =====

root -l -b -q 'macros/acceptance/lambda_daughter_acceptance.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_old_s10?.edm4hep.root","results/03_daughter_acceptance/daughter_acceptance_old")' > results/03_daughter_acceptance/daughter_acceptance_old.txt
# creates: results/03_daughter_acceptance/daughter_acceptance_old.txt
#          results/03_daughter_acceptance/daughter_acceptance_old.png  <- acceptance of the Lambda -> p pi- daughters (>= 3 B0 layers) vs Lambda theta, phi, (theta_x, theta_y), decay z
#          results/03_daughter_acceptance/daughter_acceptance_old.pdf  (same figure)

root -l -b -q 'macros/acceptance/lambda_daughter_acceptance.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.edm4hep.root","results/03_daughter_acceptance/daughter_acceptance_new")' > results/03_daughter_acceptance/daughter_acceptance_new.txt
# creates: results/03_daughter_acceptance/daughter_acceptance_new.txt
#          results/03_daughter_acceptance/daughter_acceptance_new.png  <- acceptance of the Lambda -> p pi- daughters (>= 3 B0 layers) vs Lambda theta, phi, (theta_x, theta_y), decay z
#          results/03_daughter_acceptance/daughter_acceptance_new.pdf  (same figure)

