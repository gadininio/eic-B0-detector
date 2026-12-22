#!/bin/bash
# results/12_kaon_sullivan/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 12  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-22, commit d405644.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 12 Sullivan signal model =====
# (2026-11-30) eic_mesonsf_generator v1.0.0 + Sullivan reweighting (scripts/gen/msf_reweight.C), 10 000 events at
# 9x130 = 2.38941 nb (msf_9x130_s501..520, nightly 2026-11-27, RECO=container, RTAG=nightly1127).
# Lambda side, kinematics, expected precision with the electron method (no hadronic final state in this sample), the
# same for the Pythia 20k, S = Sullivan / B = Pythia (sens_combine.py), and the acceptance comparison (compare_acc.C).

# ===== lambda_dis.C: dis_msf_9x130_old_xl06 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_old_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/dis_msf_9x130_old_xl06",3,2.5,0.6)' > results/12_kaon_sullivan/dis_msf_9x130_old_xl06.txt
# creates: results/12_kaon_sullivan/dis_msf_9x130_old_xl06.txt
#          results/12_kaon_sullivan/dis_msf_9x130_old_xl06.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/12_kaon_sullivan/dis_msf_9x130_old_xl06.root","results/12_kaon_sullivan/dis_msf_9x130_old_xl06")' >> results/12_kaon_sullivan/dis_msf_9x130_old_xl06.txt
# creates: results/12_kaon_sullivan/dis_msf_9x130_old_xl06.png       <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/12_kaon_sullivan/dis_msf_9x130_old_xl06.pdf       (same figure)
#          results/12_kaon_sullivan/dis_msf_9x130_old_xl06_xl_t.png  <- x_L and |t| of the Lambdas, and their resolutions
#          results/12_kaon_sullivan/dis_msf_9x130_old_xl06_xl_t.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/dis_msf_9x130_old_xl06.txt)

# ===== kaon_kinematics.C: kin_msf_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_old_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/kin_msf_9x130_old")' > results/12_kaon_sullivan/kin_msf_9x130_old.txt
# creates: results/12_kaon_sullivan/kin_msf_9x130_old.txt
#          results/12_kaon_sullivan/kin_msf_9x130_old.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/12_kaon_sullivan/kin_msf_9x130_old.root","results/12_kaon_sullivan/kin_msf_9x130_old")' >> results/12_kaon_sullivan/kin_msf_9x130_old.txt
# creates: results/12_kaon_sullivan/kin_msf_9x130_old.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/12_kaon_sullivan/kin_msf_9x130_old.pdf     (same figure)
#          results/12_kaon_sullivan/kin_msf_9x130_old_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/12_kaon_sullivan/kin_msf_9x130_old_xK.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/kin_msf_9x130_old.txt)

# ===== kaon_sensitivity.C: sens_msf_9x130_old_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_old_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth",10000,2.38941,10,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.txt
#          results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.root","results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth")' >> results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pythia_9x130_old_20k_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root","results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth",307297,482.8,10,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.txt
#          results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.root","results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth")' >> results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.txt)

python3 'macros/kaon/sens_combine.py' 'results/12_kaon_sullivan/sens_msf_9x130_old_eme_truth.txt' 'results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_truth.txt' 'results/12_kaon_sullivan/combine_9x130_old_eme_truth' '(old B0, truth e$^-$, electron method)' > /dev/null
# creates: results/12_kaon_sullivan/combine_9x130_old_eme_truth.txt
#          results/12_kaon_sullivan/combine_9x130_old_eme_truth.png  <- precision per bin with S = Sullivan and B = Pythia Lambdas
#          results/12_kaon_sullivan/combine_9x130_old_eme_truth.pdf  (same figure)

# ===== kaon_sensitivity.C: sens_msf_9x130_old_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_old_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco",10000,2.38941,10,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.txt
#          results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.root","results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco")' >> results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pythia_9x130_old_20k_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root","results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco",307297,482.8,10,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.txt
#          results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.root","results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco")' >> results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.txt)

python3 'macros/kaon/sens_combine.py' 'results/12_kaon_sullivan/sens_msf_9x130_old_eme_reco.txt' 'results/12_kaon_sullivan/sens_pythia_9x130_old_20k_eme_reco.txt' 'results/12_kaon_sullivan/combine_9x130_old_eme_reco' '(old B0, reco e$^-$, electron method)' > /dev/null
# creates: results/12_kaon_sullivan/combine_9x130_old_eme_reco.txt
#          results/12_kaon_sullivan/combine_9x130_old_eme_reco.png  <- precision per bin with S = Sullivan and B = Pythia Lambdas
#          results/12_kaon_sullivan/combine_9x130_old_eme_reco.pdf  (same figure)

# ===== compare_acc.C: compare_acc_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/compare_acc.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root","Pythia DIS (20k)","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_old_s5??.eicreconnightly1127.edm4eic.root","Sullivan (10k)","results/12_kaon_sullivan/compare_acc_9x130_old","9#times130, old B0",0.6,130,0.6365,4.185)' > results/12_kaon_sullivan/compare_acc_9x130_old.txt
# creates: results/12_kaon_sullivan/compare_acc_9x130_old.txt
#          results/12_kaon_sullivan/compare_acc_9x130_old.root

root -l -b -q 'macros/kaon/compare_acc.C+("plot","results/12_kaon_sullivan/compare_acc_9x130_old.root","","","","results/12_kaon_sullivan/compare_acc_9x130_old")' >> results/12_kaon_sullivan/compare_acc_9x130_old.txt
# creates: results/12_kaon_sullivan/compare_acc_9x130_old.png       <- two samples: Lambda angle, |t|, p, decay z shapes; acceptance and A x eff vs each
#          results/12_kaon_sullivan/compare_acc_9x130_old.pdf       (same figure)
#          results/12_kaon_sullivan/compare_acc_9x130_old_xsec.png  <- the same variables as d sigma / dX: all Lambda -> p pi- and both daughters reconstructed
#          results/12_kaon_sullivan/compare_acc_9x130_old_xsec.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/compare_acc_9x130_old.txt)

# ===== lambda_dis.C: dis_msfab_9x130_old_xl06 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_old_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/dis_msfab_9x130_old_xl06",3,2.5,0.6)' > results/12_kaon_sullivan/dis_msfab_9x130_old_xl06.txt
# creates: results/12_kaon_sullivan/dis_msfab_9x130_old_xl06.txt
#          results/12_kaon_sullivan/dis_msfab_9x130_old_xl06.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/12_kaon_sullivan/dis_msfab_9x130_old_xl06.root","results/12_kaon_sullivan/dis_msfab_9x130_old_xl06")' >> results/12_kaon_sullivan/dis_msfab_9x130_old_xl06.txt
# creates: results/12_kaon_sullivan/dis_msfab_9x130_old_xl06.png       <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/12_kaon_sullivan/dis_msfab_9x130_old_xl06.pdf       (same figure)
#          results/12_kaon_sullivan/dis_msfab_9x130_old_xl06_xl_t.png  <- x_L and |t| of the Lambdas, and their resolutions
#          results/12_kaon_sullivan/dis_msfab_9x130_old_xl06_xl_t.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/dis_msfab_9x130_old_xl06.txt)

# ===== compare_ab.C: compare_ab_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/compare_ab.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_old_s5??.eicreconnightly1127.edm4eic.root","Sullivan, no afterburner","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_old_s5??.eicreconnightly1127.edm4eic.root","Sullivan, afterburner","results/12_kaon_sullivan/compare_ab_9x130_old","9#times130, old B0")' > results/12_kaon_sullivan/compare_ab_9x130_old.txt
# creates: results/12_kaon_sullivan/compare_ab_9x130_old.txt
#          results/12_kaon_sullivan/compare_ab_9x130_old.root

root -l -b -q 'macros/kaon/compare_ab.C+("plot","results/12_kaon_sullivan/compare_ab_9x130_old.root","","","","results/12_kaon_sullivan/compare_ab_9x130_old")' >> results/12_kaon_sullivan/compare_ab_9x130_old.txt
# creates: results/12_kaon_sullivan/compare_ab_9x130_old.png  <- with vs without afterburner: resolutions of |t| (total, beam, detector), x_L, Q2, x, x_K
#          results/12_kaon_sullivan/compare_ab_9x130_old.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/compare_ab_9x130_old.txt)

# ===== compare_acc.C: compare_acc_ab_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/compare_acc.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_old_s5??.eicreconnightly1127.edm4eic.root","Sullivan, no afterburner","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_old_s5??.eicreconnightly1127.edm4eic.root","Sullivan, afterburner","results/12_kaon_sullivan/compare_acc_ab_9x130_old","9#times130, old B0",0.6,130,4.185,4.185)' > results/12_kaon_sullivan/compare_acc_ab_9x130_old.txt
# creates: results/12_kaon_sullivan/compare_acc_ab_9x130_old.txt
#          results/12_kaon_sullivan/compare_acc_ab_9x130_old.root

root -l -b -q 'macros/kaon/compare_acc.C+("plot","results/12_kaon_sullivan/compare_acc_ab_9x130_old.root","","","","results/12_kaon_sullivan/compare_acc_ab_9x130_old")' >> results/12_kaon_sullivan/compare_acc_ab_9x130_old.txt
# creates: results/12_kaon_sullivan/compare_acc_ab_9x130_old.png       <- two samples: Lambda angle, |t|, p, decay z shapes; acceptance and A x eff vs each
#          results/12_kaon_sullivan/compare_acc_ab_9x130_old.pdf       (same figure)
#          results/12_kaon_sullivan/compare_acc_ab_9x130_old_xsec.png  <- the same variables as d sigma / dX: all Lambda -> p pi- and both daughters reconstructed
#          results/12_kaon_sullivan/compare_acc_ab_9x130_old_xsec.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/compare_acc_ab_9x130_old.txt)

# ===== kaon_sensitivity.C: sens_msfab_9x130_old_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_old_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth",10000,2.38941,10,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth.txt
#          results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth.root","results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth")' >> results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_msfab_9x130_old_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_msfab_9x130_old_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_old_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco",10000,2.38941,10,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco.txt
#          results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco.root","results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco")' >> results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_msfab_9x130_old_eme_reco.txt)

# ===== lambda_dis.C: dis_msf_9x130_new_xl06 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_new_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/dis_msf_9x130_new_xl06",3,2.5,0.6)' > results/12_kaon_sullivan/dis_msf_9x130_new_xl06.txt
# creates: results/12_kaon_sullivan/dis_msf_9x130_new_xl06.txt
#          results/12_kaon_sullivan/dis_msf_9x130_new_xl06.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/12_kaon_sullivan/dis_msf_9x130_new_xl06.root","results/12_kaon_sullivan/dis_msf_9x130_new_xl06")' >> results/12_kaon_sullivan/dis_msf_9x130_new_xl06.txt
# creates: results/12_kaon_sullivan/dis_msf_9x130_new_xl06.png       <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/12_kaon_sullivan/dis_msf_9x130_new_xl06.pdf       (same figure)
#          results/12_kaon_sullivan/dis_msf_9x130_new_xl06_xl_t.png  <- x_L and |t| of the Lambdas, and their resolutions
#          results/12_kaon_sullivan/dis_msf_9x130_new_xl06_xl_t.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/dis_msf_9x130_new_xl06.txt)

# ===== kaon_kinematics.C: kin_msf_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_new_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/kin_msf_9x130_new")' > results/12_kaon_sullivan/kin_msf_9x130_new.txt
# creates: results/12_kaon_sullivan/kin_msf_9x130_new.txt
#          results/12_kaon_sullivan/kin_msf_9x130_new.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/12_kaon_sullivan/kin_msf_9x130_new.root","results/12_kaon_sullivan/kin_msf_9x130_new")' >> results/12_kaon_sullivan/kin_msf_9x130_new.txt
# creates: results/12_kaon_sullivan/kin_msf_9x130_new.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/12_kaon_sullivan/kin_msf_9x130_new.pdf     (same figure)
#          results/12_kaon_sullivan/kin_msf_9x130_new_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/12_kaon_sullivan/kin_msf_9x130_new_xK.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/kin_msf_9x130_new.txt)

# ===== kaon_sensitivity.C: sens_msf_9x130_new_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_new_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth",10000,2.38941,10,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.txt
#          results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.root","results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth")' >> results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pythia_9x130_new_20k_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s4??.eicreconmain1125.edm4eic.root","results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth",307297,482.8,10,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.txt
#          results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.root","results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth")' >> results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.txt)

python3 'macros/kaon/sens_combine.py' 'results/12_kaon_sullivan/sens_msf_9x130_new_eme_truth.txt' 'results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_truth.txt' 'results/12_kaon_sullivan/combine_9x130_new_eme_truth' '(new B0, truth e$^-$, electron method)' > /dev/null
# creates: results/12_kaon_sullivan/combine_9x130_new_eme_truth.txt
#          results/12_kaon_sullivan/combine_9x130_new_eme_truth.png  <- precision per bin with S = Sullivan and B = Pythia Lambdas
#          results/12_kaon_sullivan/combine_9x130_new_eme_truth.pdf  (same figure)

# ===== kaon_sensitivity.C: sens_msf_9x130_new_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_new_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco",10000,2.38941,10,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.txt
#          results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.root","results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco")' >> results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pythia_9x130_new_20k_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s4??.eicreconmain1125.edm4eic.root","results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco",307297,482.8,10,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.txt
#          results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.root","results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco")' >> results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.txt)

python3 'macros/kaon/sens_combine.py' 'results/12_kaon_sullivan/sens_msf_9x130_new_eme_reco.txt' 'results/12_kaon_sullivan/sens_pythia_9x130_new_20k_eme_reco.txt' 'results/12_kaon_sullivan/combine_9x130_new_eme_reco' '(new B0, reco e$^-$, electron method)' > /dev/null
# creates: results/12_kaon_sullivan/combine_9x130_new_eme_reco.txt
#          results/12_kaon_sullivan/combine_9x130_new_eme_reco.png  <- precision per bin with S = Sullivan and B = Pythia Lambdas
#          results/12_kaon_sullivan/combine_9x130_new_eme_reco.pdf  (same figure)

# ===== compare_acc.C: compare_acc_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/compare_acc.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s4??.eicreconmain1125.edm4eic.root","Pythia DIS (20k)","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_new_s5??.eicreconnightly1127.edm4eic.root","Sullivan (10k)","results/12_kaon_sullivan/compare_acc_9x130_new","9#times130, new B0",0.6,130,0.6365,4.185)' > results/12_kaon_sullivan/compare_acc_9x130_new.txt
# creates: results/12_kaon_sullivan/compare_acc_9x130_new.txt
#          results/12_kaon_sullivan/compare_acc_9x130_new.root

root -l -b -q 'macros/kaon/compare_acc.C+("plot","results/12_kaon_sullivan/compare_acc_9x130_new.root","","","","results/12_kaon_sullivan/compare_acc_9x130_new")' >> results/12_kaon_sullivan/compare_acc_9x130_new.txt
# creates: results/12_kaon_sullivan/compare_acc_9x130_new.png       <- two samples: Lambda angle, |t|, p, decay z shapes; acceptance and A x eff vs each
#          results/12_kaon_sullivan/compare_acc_9x130_new.pdf       (same figure)
#          results/12_kaon_sullivan/compare_acc_9x130_new_xsec.png  <- the same variables as d sigma / dX: all Lambda -> p pi- and both daughters reconstructed
#          results/12_kaon_sullivan/compare_acc_9x130_new_xsec.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/compare_acc_9x130_new.txt)

# ===== lambda_dis.C: dis_msfab_9x130_new_xl06 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_new_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/dis_msfab_9x130_new_xl06",3,2.5,0.6)' > results/12_kaon_sullivan/dis_msfab_9x130_new_xl06.txt
# creates: results/12_kaon_sullivan/dis_msfab_9x130_new_xl06.txt
#          results/12_kaon_sullivan/dis_msfab_9x130_new_xl06.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/12_kaon_sullivan/dis_msfab_9x130_new_xl06.root","results/12_kaon_sullivan/dis_msfab_9x130_new_xl06")' >> results/12_kaon_sullivan/dis_msfab_9x130_new_xl06.txt
# creates: results/12_kaon_sullivan/dis_msfab_9x130_new_xl06.png       <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/12_kaon_sullivan/dis_msfab_9x130_new_xl06.pdf       (same figure)
#          results/12_kaon_sullivan/dis_msfab_9x130_new_xl06_xl_t.png  <- x_L and |t| of the Lambdas, and their resolutions
#          results/12_kaon_sullivan/dis_msfab_9x130_new_xl06_xl_t.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/dis_msfab_9x130_new_xl06.txt)

# ===== compare_ab.C: compare_ab_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/compare_ab.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_new_s5??.eicreconnightly1127.edm4eic.root","Sullivan, no afterburner","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_new_s5??.eicreconnightly1127.edm4eic.root","Sullivan, afterburner","results/12_kaon_sullivan/compare_ab_9x130_new","9#times130, new B0")' > results/12_kaon_sullivan/compare_ab_9x130_new.txt
# creates: results/12_kaon_sullivan/compare_ab_9x130_new.txt
#          results/12_kaon_sullivan/compare_ab_9x130_new.root

root -l -b -q 'macros/kaon/compare_ab.C+("plot","results/12_kaon_sullivan/compare_ab_9x130_new.root","","","","results/12_kaon_sullivan/compare_ab_9x130_new")' >> results/12_kaon_sullivan/compare_ab_9x130_new.txt
# creates: results/12_kaon_sullivan/compare_ab_9x130_new.png  <- with vs without afterburner: resolutions of |t| (total, beam, detector), x_L, Q2, x, x_K
#          results/12_kaon_sullivan/compare_ab_9x130_new.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/compare_ab_9x130_new.txt)

# ===== compare_acc.C: compare_acc_ab_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/compare_acc.C+("fill","/eos/user/g/gninio/eic/msf_9x130/msf_9x130_new_s5??.eicreconnightly1127.edm4eic.root","Sullivan, no afterburner","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_new_s5??.eicreconnightly1127.edm4eic.root","Sullivan, afterburner","results/12_kaon_sullivan/compare_acc_ab_9x130_new","9#times130, new B0",0.6,130,4.185,4.185)' > results/12_kaon_sullivan/compare_acc_ab_9x130_new.txt
# creates: results/12_kaon_sullivan/compare_acc_ab_9x130_new.txt
#          results/12_kaon_sullivan/compare_acc_ab_9x130_new.root

root -l -b -q 'macros/kaon/compare_acc.C+("plot","results/12_kaon_sullivan/compare_acc_ab_9x130_new.root","","","","results/12_kaon_sullivan/compare_acc_ab_9x130_new")' >> results/12_kaon_sullivan/compare_acc_ab_9x130_new.txt
# creates: results/12_kaon_sullivan/compare_acc_ab_9x130_new.png       <- two samples: Lambda angle, |t|, p, decay z shapes; acceptance and A x eff vs each
#          results/12_kaon_sullivan/compare_acc_ab_9x130_new.pdf       (same figure)
#          results/12_kaon_sullivan/compare_acc_ab_9x130_new_xsec.png  <- the same variables as d sigma / dX: all Lambda -> p pi- and both daughters reconstructed
#          results/12_kaon_sullivan/compare_acc_ab_9x130_new_xsec.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/compare_acc_ab_9x130_new.txt)

# ===== kaon_sensitivity.C: sens_msfab_9x130_new_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_new_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth",10000,2.38941,10,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth.txt
#          results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth.root","results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth")' >> results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth.txt
# creates: results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_msfab_9x130_new_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_msfab_9x130_new_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_new_s5??.eicreconnightly1127.edm4eic.root","results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco",10000,2.38941,10,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco.txt
#          results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco.root","results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco")' >> results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco.txt
# creates: results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/12_kaon_sullivan/sens_msfab_9x130_new_eme_reco.txt)

