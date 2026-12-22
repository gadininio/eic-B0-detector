#!/bin/bash
# results/09_dis/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 09  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-22, commit d405644.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 09 Lambda-tagged DIS =====
# Own production (Pythia8 NC DIS, Q2 > 1, events with a Lambda at < 25 mrad; scripts/production/dis_lambda_sample.sh)
# at 18x275 and 9x130, EICrecon#3116 (truth and hit seeding); and the ePIC campaign 26.07.3 SIDIS 9x130
# (pythia6-lhapdf ep, x 1e-3..1e-2, campaign reconstruction, campaign geometry; scripts/production/campaign_fetch.sh).

# ===== lambda_dis.C: dis_old (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis/dis_lambda_old_s30?.eicreconpr3116.edm4eic.root","results/09_dis/dis_old")' > results/09_dis/dis_old.txt
# creates: results/09_dis/dis_old.txt
#          results/09_dis/dis_old.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/09_dis/dis_old.root","results/09_dis/dis_old")' >> results/09_dis/dis_old.txt
# creates: results/09_dis/dis_old.png  <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/09_dis/dis_old.pdf  (same figure)
#          (appends its printout to results/09_dis/dis_old.txt)

# ===== lambda_dis.C: dis_9x130_old (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s40?.eicreconpr3116.edm4eic.root","results/09_dis/dis_9x130_old")' > results/09_dis/dis_9x130_old.txt
# creates: results/09_dis/dis_9x130_old.txt
#          results/09_dis/dis_9x130_old.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/09_dis/dis_9x130_old.root","results/09_dis/dis_9x130_old")' >> results/09_dis/dis_9x130_old.txt
# creates: results/09_dis/dis_9x130_old.png  <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/09_dis/dis_9x130_old.pdf  (same figure)
#          (appends its printout to results/09_dis/dis_9x130_old.txt)

# ===== lambda_dis.C: dis_new (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis/dis_lambda_new_s30?.eicreconpr3116.edm4eic.root","results/09_dis/dis_new")' > results/09_dis/dis_new.txt
# creates: results/09_dis/dis_new.txt
#          results/09_dis/dis_new.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/09_dis/dis_new.root","results/09_dis/dis_new")' >> results/09_dis/dis_new.txt
# creates: results/09_dis/dis_new.png  <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/09_dis/dis_new.pdf  (same figure)
#          (appends its printout to results/09_dis/dis_new.txt)

# ===== lambda_dis.C: dis_9x130_new (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s40?.eicreconpr3116.edm4eic.root","results/09_dis/dis_9x130_new")' > results/09_dis/dis_9x130_new.txt
# creates: results/09_dis/dis_9x130_new.txt
#          results/09_dis/dis_9x130_new.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/09_dis/dis_9x130_new.root","results/09_dis/dis_9x130_new")' >> results/09_dis/dis_9x130_new.txt
# creates: results/09_dis/dis_9x130_new.png  <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/09_dis/dis_9x130_new.pdf  (same figure)
#          (appends its printout to results/09_dis/dis_9x130_new.txt)

# ===== lambda_dis.C: campaign_sidis_9x130 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/campaign/sidis_9x130/*.eicrecon.edm4eic.root","results/09_dis/campaign_sidis_9x130")' > results/09_dis/campaign_sidis_9x130.txt
# creates: results/09_dis/campaign_sidis_9x130.txt
#          results/09_dis/campaign_sidis_9x130.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/09_dis/campaign_sidis_9x130.root","results/09_dis/campaign_sidis_9x130")' >> results/09_dis/campaign_sidis_9x130.txt
# creates: results/09_dis/campaign_sidis_9x130.png  <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/09_dis/campaign_sidis_9x130.pdf  (same figure)
#          (appends its printout to results/09_dis/campaign_sidis_9x130.txt)

