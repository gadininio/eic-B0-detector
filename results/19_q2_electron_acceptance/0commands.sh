#!/bin/bash
# results/19_q2_electron_acceptance/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 19  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-31, commit b8b28e0 + uncommitted changes.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 19 Q2 distribution with the ePIC electron acceptance =====
# q2_eacc.C, q2_reco.C (2026-12-31, user: the Q2 distribution from ~0.1 GeV^2 with a geometric cut on the electron that
# follows the ePIC geometry, for the true and the reconstructed electron). Pythia8 9x130 samples of
# scripts/gen/q2_samples.sh: photoproduction (true Q2 0.05-1 GeV^2; real-photon cross section, too high near 1 GeV^2) and
# NC DIS (Q2 > 1 GeV^2, mHatMin = 0, pTHatMinDiverge = 0.5), joined at Q2 = 1, W > 5 GeV. Electron cuts (epic ec774d8
# compact files): A |eta_e| < 3.5 (tracker + ECal), B -3.5 < eta_e < 1.3 (backward + barrel ECal).
#   q2_eacc_9x130: generator level, true electron (1,000,000 DIS + 1,000,000 photoproduction events)
#   q2_reco_9x130: simulated (new B0 geometry epic-26.11.0, EICrecon of the eic_xl nightly 2026-11-27, afterburner, slimmed
#     with the calorimeter collections), Q2 from the reconstructed electron (matched track, EICrecon e, fixed e with
#     E/p 0.9-1.6 as in section 17) against the true one; cross sections from the generator trees of the simulated events

# (make_results.sh first compiles macros/dis/q2_eacc.C macros/dis/q2_reco.C once, so that the parallel runs do not compile them at the same time)

# ===== q2_eacc.C: q2_eacc_9x130 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/dis/q2_eacc.C+("fill","/eos/user/g/gninio/eic/q2_9x130/gen/q2_dis_9x130_s501.root,/eos/user/g/gninio/eic/q2_9x130/gen/q2_photo_9x130_s60?.root","results/19_q2_electron_acceptance/q2_eacc_9x130")' > results/19_q2_electron_acceptance/q2_eacc_9x130.txt
# creates: results/19_q2_electron_acceptance/q2_eacc_9x130.txt
#          results/19_q2_electron_acceptance/q2_eacc_9x130.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/dis/q2_eacc.C+("plot","results/19_q2_electron_acceptance/q2_eacc_9x130.root","results/19_q2_electron_acceptance/q2_eacc_9x130")' >> results/19_q2_electron_acceptance/q2_eacc_9x130.txt
# creates: results/19_q2_electron_acceptance/q2_eacc_9x130.png  <- Q2 with the true electron: dsigma/dQ2 for all, |eta_e| < 3.5 and -3.5 < eta_e < 1.3; accepted fraction (also per y range); eta_e, x, y vs Q2
#          results/19_q2_electron_acceptance/q2_eacc_9x130.pdf  (same figure)
#          (appends its printout to results/19_q2_electron_acceptance/q2_eacc_9x130.txt)

# ===== q2_reco.C: q2_reco_9x130 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/dis/q2_reco.C+("fill","/eos/user/g/gninio/eic/q2dis_9x130_ab/q2dis_9x130_ab_new_s*.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/q2photo_9x130_ab/q2photo_9x130_ab_new_s*.eicreconnightly1127.edm4eic.root","results/19_q2_electron_acceptance/q2_reco_9x130","/eos/user/g/gninio/eic/q2_9x130/hepmc/q2*.root",1.6,5)' > results/19_q2_electron_acceptance/q2_reco_9x130.txt
# creates: results/19_q2_electron_acceptance/q2_reco_9x130.txt
#          results/19_q2_electron_acceptance/q2_reco_9x130.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/dis/q2_reco.C+("plot","results/19_q2_electron_acceptance/q2_reco_9x130.root","results/19_q2_electron_acceptance/q2_reco_9x130")' >> results/19_q2_electron_acceptance/q2_reco_9x130.txt
# creates: results/19_q2_electron_acceptance/q2_reco_9x130.png  <- Q2 with the reconstructed electron: dsigma/dQ2 true vs reco; efficiency vs true Q2; purity vs reco Q2; Q2 resolution; reco vs true Q2; reco eta_e
#          results/19_q2_electron_acceptance/q2_reco_9x130.pdf  (same figure)
#          (appends its printout to results/19_q2_electron_acceptance/q2_reco_9x130.txt)

