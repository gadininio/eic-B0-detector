#!/bin/bash
# results/06_mass/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 06  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-22, commit 1bff5cf.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 04 Tracking efficiency, 05 acceptance x efficiency, 06 mass (10 keV and 5 keV B0 threshold) =====

root -l -b -q 'macros/mass/lambda_mass_reco.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_old_s10?.eicreconmain.edm4eic.root","results/06_mass/mass_reco_old_10keV")' > results/06_mass/mass_reco_old_10keV.txt
# creates: results/06_mass/mass_reco_old_10keV.txt
#          results/06_mass/mass_reco_old_10keV.png  <- M(p pi-) of the truth-matched reconstructed daughters, of all (+,-) pairs, and daughter dp/p
#          results/06_mass/mass_reco_old_10keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_notruth.C+("results/06_mass/mass_reco_old_10keV.pdf","results/06_mass/mass_notruth_old_10keV")' > results/06_mass/mass_notruth_old_10keV.txt
# creates: results/06_mass/mass_notruth_old_10keV.txt
#          results/06_mass/mass_notruth_old_10keV.png  <- M(p pi-) of (+,-) pairs without truth, before / after the p(+)/p(-) cut; signal and background
#          results/06_mass/mass_notruth_old_10keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_ratio_truth.C+("results/06_mass/mass_notruth_old_10keV.pdf","results/06_mass/ratio_old_10keV")' > results/06_mass/ratio_old_10keV.txt
# creates: results/06_mass/ratio_old_10keV.txt
#          results/06_mass/ratio_old_10keV.png  <- true and reconstructed p(p)/p(pi-) of the Lambda decays vs the expectation (check of the 2.5 cut)
#          results/06_mass/ratio_old_10keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_reco.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconmain.edm4eic.root","results/06_mass/mass_reco_new_10keV")' > results/06_mass/mass_reco_new_10keV.txt
# creates: results/06_mass/mass_reco_new_10keV.txt
#          results/06_mass/mass_reco_new_10keV.png  <- M(p pi-) of the truth-matched reconstructed daughters, of all (+,-) pairs, and daughter dp/p
#          results/06_mass/mass_reco_new_10keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_notruth.C+("results/06_mass/mass_reco_new_10keV.pdf","results/06_mass/mass_notruth_new_10keV")' > results/06_mass/mass_notruth_new_10keV.txt
# creates: results/06_mass/mass_notruth_new_10keV.txt
#          results/06_mass/mass_notruth_new_10keV.png  <- M(p pi-) of (+,-) pairs without truth, before / after the p(+)/p(-) cut; signal and background
#          results/06_mass/mass_notruth_new_10keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_ratio_truth.C+("results/06_mass/mass_notruth_new_10keV.pdf","results/06_mass/ratio_new_10keV")' > results/06_mass/ratio_new_10keV.txt
# creates: results/06_mass/ratio_new_10keV.txt
#          results/06_mass/ratio_new_10keV.png  <- true and reconstructed p(p)/p(pi-) of the Lambda decays vs the expectation (check of the 2.5 cut)
#          results/06_mass/ratio_new_10keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_reco.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_old_s10?.eicreconmain_5keV.edm4eic.root","results/06_mass/mass_reco_old_5keV")' > results/06_mass/mass_reco_old_5keV.txt
# creates: results/06_mass/mass_reco_old_5keV.txt
#          results/06_mass/mass_reco_old_5keV.png  <- M(p pi-) of the truth-matched reconstructed daughters, of all (+,-) pairs, and daughter dp/p
#          results/06_mass/mass_reco_old_5keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_notruth.C+("results/06_mass/mass_reco_old_5keV.pdf","results/06_mass/mass_notruth_old_5keV")' > results/06_mass/mass_notruth_old_5keV.txt
# creates: results/06_mass/mass_notruth_old_5keV.txt
#          results/06_mass/mass_notruth_old_5keV.png  <- M(p pi-) of (+,-) pairs without truth, before / after the p(+)/p(-) cut; signal and background
#          results/06_mass/mass_notruth_old_5keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_ratio_truth.C+("results/06_mass/mass_notruth_old_5keV.pdf","results/06_mass/ratio_old_5keV")' > results/06_mass/ratio_old_5keV.txt
# creates: results/06_mass/ratio_old_5keV.txt
#          results/06_mass/ratio_old_5keV.png  <- true and reconstructed p(p)/p(pi-) of the Lambda decays vs the expectation (check of the 2.5 cut)
#          results/06_mass/ratio_old_5keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_reco.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconmain_5keV.edm4eic.root","results/06_mass/mass_reco_new_5keV")' > results/06_mass/mass_reco_new_5keV.txt
# creates: results/06_mass/mass_reco_new_5keV.txt
#          results/06_mass/mass_reco_new_5keV.png  <- M(p pi-) of the truth-matched reconstructed daughters, of all (+,-) pairs, and daughter dp/p
#          results/06_mass/mass_reco_new_5keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_notruth.C+("results/06_mass/mass_reco_new_5keV.pdf","results/06_mass/mass_notruth_new_5keV")' > results/06_mass/mass_notruth_new_5keV.txt
# creates: results/06_mass/mass_notruth_new_5keV.txt
#          results/06_mass/mass_notruth_new_5keV.png  <- M(p pi-) of (+,-) pairs without truth, before / after the p(+)/p(-) cut; signal and background
#          results/06_mass/mass_notruth_new_5keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_ratio_truth.C+("results/06_mass/mass_notruth_new_5keV.pdf","results/06_mass/ratio_new_5keV")' > results/06_mass/ratio_new_5keV.txt
# creates: results/06_mass/ratio_new_5keV.txt
#          results/06_mass/ratio_new_5keV.png  <- true and reconstructed p(p)/p(pi-) of the Lambda decays vs the expectation (check of the 2.5 cut)
#          results/06_mass/ratio_new_5keV.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_truth.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_old_s10?.edm4hep.root","results/06_mass/mass_truth_old")' > results/06_mass/mass_truth_old.txt
# creates: results/06_mass/mass_truth_old.txt
#          results/06_mass/mass_truth_old.png  <- M(p pi-) from the true daughter momenta (check of the sample)
#          results/06_mass/mass_truth_old.pdf  (same figure)

root -l -b -q 'macros/mass/lambda_mass_truth.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.edm4hep.root","results/06_mass/mass_truth_new")' > results/06_mass/mass_truth_new.txt
# creates: results/06_mass/mass_truth_new.txt
#          results/06_mass/mass_truth_new.png  <- M(p pi-) from the true daughter momenta (check of the sample)
#          results/06_mass/mass_truth_new.pdf  (same figure)

