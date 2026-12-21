#!/bin/bash
# results/05_acceptance_x_efficiency/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 05  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-21, commit f521053.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 04 Tracking efficiency, 05 acceptance x efficiency, 06 mass (10 keV and 5 keV B0 threshold) =====

root -l -b -q 'macros/efficiency/lambda_acceptance_x_efficiency.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_old_s10?.eicreconmain.edm4eic.root","results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_10keV")' > results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_10keV.txt
# creates: results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_10keV.txt
#          results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_10keV.png  <- acceptance x efficiency of the daughters vs Lambda theta, phi, (theta_x, theta_y), decay z
#          results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_10keV.pdf  (same figure)

root -l -b -q 'macros/efficiency/lambda_acceptance_x_efficiency.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconmain.edm4eic.root","results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_10keV")' > results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_10keV.txt
# creates: results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_10keV.txt
#          results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_10keV.png  <- acceptance x efficiency of the daughters vs Lambda theta, phi, (theta_x, theta_y), decay z
#          results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_10keV.pdf  (same figure)

root -l -b -q 'macros/efficiency/lambda_acceptance_x_efficiency.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_old_s10?.eicreconmain_5keV.edm4eic.root","results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_5keV")' > results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_5keV.txt
# creates: results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_5keV.txt
#          results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_5keV.png  <- acceptance x efficiency of the daughters vs Lambda theta, phi, (theta_x, theta_y), decay z
#          results/05_acceptance_x_efficiency/acceptance_x_efficiency_old_5keV.pdf  (same figure)

root -l -b -q 'macros/efficiency/lambda_acceptance_x_efficiency.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconmain_5keV.edm4eic.root","results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_5keV")' > results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_5keV.txt
# creates: results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_5keV.txt
#          results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_5keV.png  <- acceptance x efficiency of the daughters vs Lambda theta, phi, (theta_x, theta_y), decay z
#          results/05_acceptance_x_efficiency/acceptance_x_efficiency_new_5keV.pdf  (same figure)

