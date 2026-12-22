#!/bin/bash
# results/01_first_look/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 01  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-22, commit 08eb733.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 01 First look =====

root -l -b -q 'macros/exploration/b0_hit_origins.C+("/eos/user/g/gninio/eic/lambda_100ev/lambda_old_s42.edm4hep.root")' > results/01_first_look/b0_hit_origins_old.txt
# creates: results/01_first_look/b0_hit_origins_old.txt

root -l -b -q 'macros/exploration/b0_hit_origins.C+("/eos/user/g/gninio/eic/lambda_100ev/lambda_new_s42.edm4hep.root")' > results/01_first_look/b0_hit_origins_new.txt
# creates: results/01_first_look/b0_hit_origins_new.txt

root -l -b -q 'macros/exploration/compare_tracks.C+("/eos/user/g/gninio/eic/lambda_100ev/lambda_old_s42.containerreco.edm4eic.root","/eos/user/g/gninio/eic/lambda_100ev/lambda_new_s42.containerreco.edm4eic.root","TrackerTruthSeeds","TrackerTruthSeeds")' > results/01_first_look/tracks_containerreco_old_vs_new.txt
# creates: results/01_first_look/tracks_containerreco_old_vs_new.txt

root -l -b -q 'macros/exploration/compare_tracks.C+("/eos/user/g/gninio/eic/lambda_100ev/lambda_old_s42.containerreco.edm4eic.root","/eos/user/g/gninio/eic/lambda_100ev/lambda_old_s42.eicreconmain.edm4eic.root","TrackerTruthSeeds","B0TrackerTruthSeeds")' > results/01_first_look/tracks_old_containerreco_vs_eicreconmain.txt
# creates: results/01_first_look/tracks_old_containerreco_vs_eicreconmain.txt

root -l -b -q 'macros/exploration/compare_tracks.C+("/eos/user/g/gninio/eic/lambda_100ev/lambda_new_s42.containerreco.edm4eic.root","/eos/user/g/gninio/eic/lambda_100ev/lambda_new_s42.eicreconmain.edm4eic.root","TrackerTruthSeeds","B0TrackerTruthSeeds")' > results/01_first_look/tracks_new_containerreco_vs_eicreconmain.txt
# creates: results/01_first_look/tracks_new_containerreco_vs_eicreconmain.txt

