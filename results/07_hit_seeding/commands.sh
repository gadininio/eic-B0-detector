#!/bin/bash
# results/07_hit_seeding/commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 07  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-21, commit a74b5f7.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 07 Hit seeding =====
# Hit seeding of the B0 tracks (EICrecon#3116, built from its branch at 1ca147bc; 5 keV threshold by default).
# Truth and hit seeding come from the same files, i.e. the same events.

root -l -b -q 'macros/efficiency/lambda_tracking_efficiency.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_old_s10?.eicreconpr3116.edm4eic.root","results/07_hit_seeding/tracking_efficiency_old_truth",3,"truth")' > results/07_hit_seeding/tracking_efficiency_old_truth.txt
# creates: results/07_hit_seeding/tracking_efficiency_old_truth.txt
#          results/07_hit_seeding/tracking_efficiency_old_truth.png
#          results/07_hit_seeding/tracking_efficiency_old_truth.pdf

root -l -b -q 'macros/efficiency/lambda_acceptance_x_efficiency.C+("results/07_hit_seeding/tracking_efficiency_old_truth.pdf","results/07_hit_seeding/acceptance_x_efficiency_old_truth",3,"truth")' > results/07_hit_seeding/acceptance_x_efficiency_old_truth.txt
# creates: results/07_hit_seeding/acceptance_x_efficiency_old_truth.txt
#          results/07_hit_seeding/acceptance_x_efficiency_old_truth.png
#          results/07_hit_seeding/acceptance_x_efficiency_old_truth.pdf

root -l -b -q 'macros/mass/lambda_mass_reco.C+("results/07_hit_seeding/acceptance_x_efficiency_old_truth.pdf","results/07_hit_seeding/mass_reco_old_truth",0,"truth")' > results/07_hit_seeding/mass_reco_old_truth.txt
# creates: results/07_hit_seeding/mass_reco_old_truth.txt
#          results/07_hit_seeding/mass_reco_old_truth.png
#          results/07_hit_seeding/mass_reco_old_truth.pdf

root -l -b -q 'macros/mass/lambda_mass_notruth.C+("results/07_hit_seeding/mass_reco_old_truth.pdf","results/07_hit_seeding/mass_notruth_old_truth",2.5,"truth")' > results/07_hit_seeding/mass_notruth_old_truth.txt
# creates: results/07_hit_seeding/mass_notruth_old_truth.txt
#          results/07_hit_seeding/mass_notruth_old_truth.png
#          results/07_hit_seeding/mass_notruth_old_truth.pdf

root -l -b -q 'macros/efficiency/lambda_tracking_efficiency.C+("results/07_hit_seeding/mass_notruth_old_truth.pdf","results/07_hit_seeding/tracking_efficiency_old_hit",3,"hit")' > results/07_hit_seeding/tracking_efficiency_old_hit.txt
# creates: results/07_hit_seeding/tracking_efficiency_old_hit.txt
#          results/07_hit_seeding/tracking_efficiency_old_hit.png
#          results/07_hit_seeding/tracking_efficiency_old_hit.pdf

root -l -b -q 'macros/efficiency/lambda_acceptance_x_efficiency.C+("results/07_hit_seeding/tracking_efficiency_old_hit.pdf","results/07_hit_seeding/acceptance_x_efficiency_old_hit",3,"hit")' > results/07_hit_seeding/acceptance_x_efficiency_old_hit.txt
# creates: results/07_hit_seeding/acceptance_x_efficiency_old_hit.txt
#          results/07_hit_seeding/acceptance_x_efficiency_old_hit.png
#          results/07_hit_seeding/acceptance_x_efficiency_old_hit.pdf

root -l -b -q 'macros/mass/lambda_mass_reco.C+("results/07_hit_seeding/acceptance_x_efficiency_old_hit.pdf","results/07_hit_seeding/mass_reco_old_hit",0,"hit")' > results/07_hit_seeding/mass_reco_old_hit.txt
# creates: results/07_hit_seeding/mass_reco_old_hit.txt
#          results/07_hit_seeding/mass_reco_old_hit.png
#          results/07_hit_seeding/mass_reco_old_hit.pdf

root -l -b -q 'macros/mass/lambda_mass_notruth.C+("results/07_hit_seeding/mass_reco_old_hit.pdf","results/07_hit_seeding/mass_notruth_old_hit",2.5,"hit")' > results/07_hit_seeding/mass_notruth_old_hit.txt
# creates: results/07_hit_seeding/mass_notruth_old_hit.txt
#          results/07_hit_seeding/mass_notruth_old_hit.png
#          results/07_hit_seeding/mass_notruth_old_hit.pdf

root -l -b -q 'macros/mass/lambda_mass_seeding_compare.C+("results/07_hit_seeding/mass_notruth_old_hit.pdf","results/07_hit_seeding/mass_seeding_compare_old")' > results/07_hit_seeding/mass_seeding_compare_old.txt
# creates: results/07_hit_seeding/mass_seeding_compare_old.txt
#          results/07_hit_seeding/mass_seeding_compare_old.png
#          results/07_hit_seeding/mass_seeding_compare_old.pdf

root -l -b -q 'macros/efficiency/lambda_tracking_efficiency.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconpr3116.edm4eic.root","results/07_hit_seeding/tracking_efficiency_new_truth",3,"truth")' > results/07_hit_seeding/tracking_efficiency_new_truth.txt
# creates: results/07_hit_seeding/tracking_efficiency_new_truth.txt
#          results/07_hit_seeding/tracking_efficiency_new_truth.png
#          results/07_hit_seeding/tracking_efficiency_new_truth.pdf

root -l -b -q 'macros/efficiency/lambda_acceptance_x_efficiency.C+("results/07_hit_seeding/tracking_efficiency_new_truth.pdf","results/07_hit_seeding/acceptance_x_efficiency_new_truth",3,"truth")' > results/07_hit_seeding/acceptance_x_efficiency_new_truth.txt
# creates: results/07_hit_seeding/acceptance_x_efficiency_new_truth.txt
#          results/07_hit_seeding/acceptance_x_efficiency_new_truth.png
#          results/07_hit_seeding/acceptance_x_efficiency_new_truth.pdf

root -l -b -q 'macros/mass/lambda_mass_reco.C+("results/07_hit_seeding/acceptance_x_efficiency_new_truth.pdf","results/07_hit_seeding/mass_reco_new_truth",0,"truth")' > results/07_hit_seeding/mass_reco_new_truth.txt
# creates: results/07_hit_seeding/mass_reco_new_truth.txt
#          results/07_hit_seeding/mass_reco_new_truth.png
#          results/07_hit_seeding/mass_reco_new_truth.pdf

root -l -b -q 'macros/mass/lambda_mass_notruth.C+("results/07_hit_seeding/mass_reco_new_truth.pdf","results/07_hit_seeding/mass_notruth_new_truth",2.5,"truth")' > results/07_hit_seeding/mass_notruth_new_truth.txt
# creates: results/07_hit_seeding/mass_notruth_new_truth.txt
#          results/07_hit_seeding/mass_notruth_new_truth.png
#          results/07_hit_seeding/mass_notruth_new_truth.pdf

root -l -b -q 'macros/efficiency/lambda_tracking_efficiency.C+("results/07_hit_seeding/mass_notruth_new_truth.pdf","results/07_hit_seeding/tracking_efficiency_new_hit",3,"hit")' > results/07_hit_seeding/tracking_efficiency_new_hit.txt
# creates: results/07_hit_seeding/tracking_efficiency_new_hit.txt
#          results/07_hit_seeding/tracking_efficiency_new_hit.png
#          results/07_hit_seeding/tracking_efficiency_new_hit.pdf

root -l -b -q 'macros/efficiency/lambda_acceptance_x_efficiency.C+("results/07_hit_seeding/tracking_efficiency_new_hit.pdf","results/07_hit_seeding/acceptance_x_efficiency_new_hit",3,"hit")' > results/07_hit_seeding/acceptance_x_efficiency_new_hit.txt
# creates: results/07_hit_seeding/acceptance_x_efficiency_new_hit.txt
#          results/07_hit_seeding/acceptance_x_efficiency_new_hit.png
#          results/07_hit_seeding/acceptance_x_efficiency_new_hit.pdf

root -l -b -q 'macros/mass/lambda_mass_reco.C+("results/07_hit_seeding/acceptance_x_efficiency_new_hit.pdf","results/07_hit_seeding/mass_reco_new_hit",0,"hit")' > results/07_hit_seeding/mass_reco_new_hit.txt
# creates: results/07_hit_seeding/mass_reco_new_hit.txt
#          results/07_hit_seeding/mass_reco_new_hit.png
#          results/07_hit_seeding/mass_reco_new_hit.pdf

root -l -b -q 'macros/mass/lambda_mass_notruth.C+("results/07_hit_seeding/mass_reco_new_hit.pdf","results/07_hit_seeding/mass_notruth_new_hit",2.5,"hit")' > results/07_hit_seeding/mass_notruth_new_hit.txt
# creates: results/07_hit_seeding/mass_notruth_new_hit.txt
#          results/07_hit_seeding/mass_notruth_new_hit.png
#          results/07_hit_seeding/mass_notruth_new_hit.pdf

root -l -b -q 'macros/mass/lambda_mass_seeding_compare.C+("results/07_hit_seeding/mass_notruth_new_hit.pdf","results/07_hit_seeding/mass_seeding_compare_new")' > results/07_hit_seeding/mass_seeding_compare_new.txt
# creates: results/07_hit_seeding/mass_seeding_compare_new.txt
#          results/07_hit_seeding/mass_seeding_compare_new.png
#          results/07_hit_seeding/mass_seeding_compare_new.pdf

