#!/bin/bash
# results/08_momentum/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 08  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-21, commit 8ecd204.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 08 Momentum =====
# Acceptance and efficiency vs Lambda momentum, 50-100 GeV (lambda_1000ev) + 100-275 GeV (lambda_100to275), both
# reconstructed with EICrecon#3116 (truth and hit seeding).

root -l -b -q 'macros/efficiency/lambda_vs_momentum.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_old_s10?.eicreconpr3116.edm4eic.root,/eos/user/g/gninio/eic/lambda_100to275/lambda_old_s20?.eicreconpr3116.edm4eic.root","results/08_momentum/vs_momentum_old")' > results/08_momentum/vs_momentum_old.txt
# creates: results/08_momentum/vs_momentum_old.txt
#          results/08_momentum/vs_momentum_old.png  <- decay before the B0, acceptance and tracking efficiency vs Lambda momentum (truth / hit seeding)
#          results/08_momentum/vs_momentum_old.pdf  (same figure)

root -l -b -q 'macros/efficiency/lambda_vs_momentum.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconpr3116.edm4eic.root,/eos/user/g/gninio/eic/lambda_100to275/lambda_new_s20?.eicreconpr3116.edm4eic.root","results/08_momentum/vs_momentum_new")' > results/08_momentum/vs_momentum_new.txt
# creates: results/08_momentum/vs_momentum_new.txt
#          results/08_momentum/vs_momentum_new.png  <- decay before the B0, acceptance and tracking efficiency vs Lambda momentum (truth / hit seeding)
#          results/08_momentum/vs_momentum_new.pdf  (same figure)

