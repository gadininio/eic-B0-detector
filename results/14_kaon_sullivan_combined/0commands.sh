#!/bin/bash
# results/14_kaon_sullivan_combined/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 14  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-23, commit b49077c.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 14 Kaon structure function: the combined Sullivan sample =====
# The 111k sample (msf_9x130_xl55_ab, 2026-12-09) plus the second production (msf_9x130_xl55_2_ab, 2026-12-13: same
# generator filter and the same fixed wmax = 1, so all events are equivalent and simply add up; slimmed output). Uses the
# reconstruction files that exist when it runs: the normalization is computed from them, per geometry,
#   L = 111,632 / sigma_F(111k) + N_new / sigma_F(new),  nGen = 111,632 + N_new,  sigma_eff = nGen / L,
# with N_new = generated events in the new files present (all 1410 present: nKept of the _gen.txt summary, else counted
# in their HepMC files) and sigma_F from the _gen.txt summaries.
# Same macros and arguments as section 13 (1 fb^-1), plus the plots of section 13 for the talk (angle and mass, slide
# version of the precision plot, true Lambda angle and momentum). The runs of one geometry go in parallel (reading the
# 111k files, ~140 GB per run, takes ~25-35 min).

# (make_results.sh first compiles macros/dis/lambda_dis.C macros/kaon/kaon_kinematics.C macros/kaon/kaon_sensitivity.C macros/kaon/b0_angle_mass.C macros/kaon/lambda_true_kin.C macros/kaon/sens_slide_plot.C once, so that the parallel runs do not compile them at the same time)

# normalization (old B0): new events 704948 (1410 of 1410 files), nGen 816580, sigma_eff 0.8088725680933783 nb, L_MC 1009.5286108228262 pb^-1
# (computed by make_results.sh; written to results/14_kaon_sullivan_combined/normalization_9x130_old.txt)

# ===== lambda_dis.C: dis_msfall_9x130_old_xl06 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06",3,2.5,0.6)' > results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06.txt
# creates: results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06.txt
#          results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06.root","results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06")' >> results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06.txt
# creates: results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06.png       <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06.pdf       (same figure)
#          results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06_xl_t.png  <- x_L and |t| of the Lambdas, and their resolutions
#          results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06_xl_t.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/dis_msfall_9x130_old_xl06.txt)

# ===== kaon_kinematics.C: kin_msfall_9x130_old_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth",0.6,2.5,0.010,0.05,0.01,"truth")' > results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth.txt
# creates: results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth.txt
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth.root","results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth")' >> results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth.txt
# creates: results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth.pdf     (same figure)
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth_xK.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/kin_msfall_9x130_old_truth.txt)

# ===== kaon_sensitivity.C: sens_msfall_9x130_old_eme_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth.root","results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth")' >> results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall_9x130_old_eme_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.root","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth")' >> results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall_9x130_old_eme_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.root","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth")' >> results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt)

# ===== kaon_kinematics.C: kin_msfall_9x130_old_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco",0.6,2.5,0.010,0.05,0.01,"reco")' > results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco.txt
# creates: results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco.txt
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco.root","results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco")' >> results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco.txt
# creates: results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco.pdf     (same figure)
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco_xK.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/kin_msfall_9x130_old_reco.txt)

# ===== kaon_sensitivity.C: sens_msfall_9x130_old_eme_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.root","results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco")' >> results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall_9x130_old_eme_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.root","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco")' >> results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall_9x130_old_eme_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.root","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco")' >> results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt)

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/b0_angle_mass.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_old","old B0")' > results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_old_fill.txt
# creates: results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_old_fill.txt
#          results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_old.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/lambda_true_kin.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130_fill","")' > results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130_fill.txt
# creates: results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130_fill.txt
#          results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130_fill.root

# normalization (new B0): new events 704948 (1410 of 1410 files), nGen 816580, sigma_eff 0.8088725680933783 nb, L_MC 1009.5286108228262 pb^-1
# (computed by make_results.sh; written to results/14_kaon_sullivan_combined/normalization_9x130_new.txt)

# ===== lambda_dis.C: dis_msfall_9x130_new_xl06 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06",3,2.5,0.6)' > results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06.txt
# creates: results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06.txt
#          results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06.root","results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06")' >> results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06.txt
# creates: results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06.png       <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06.pdf       (same figure)
#          results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06_xl_t.png  <- x_L and |t| of the Lambdas, and their resolutions
#          results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06_xl_t.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/dis_msfall_9x130_new_xl06.txt)

# ===== kaon_kinematics.C: kin_msfall_9x130_new_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth",0.6,2.5,0.010,0.05,0.01,"truth")' > results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth.txt
# creates: results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth.txt
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth.root","results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth")' >> results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth.txt
# creates: results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth.pdf     (same figure)
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth_xK.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/kin_msfall_9x130_new_truth.txt)

# ===== kaon_sensitivity.C: sens_msfall_9x130_new_eme_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth.root","results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth")' >> results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall_9x130_new_eme_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.root","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth")' >> results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall_9x130_new_eme_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.root","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth")' >> results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt)

# ===== kaon_kinematics.C: kin_msfall_9x130_new_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco",0.6,2.5,0.010,0.05,0.01,"reco")' > results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco.txt
# creates: results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco.txt
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco.root","results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco")' >> results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco.txt
# creates: results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco.pdf     (same figure)
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco_xK.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/kin_msfall_9x130_new_reco.txt)

# ===== kaon_sensitivity.C: sens_msfall_9x130_new_eme_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.root","results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco")' >> results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall_9x130_new_eme_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.root","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco")' >> results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall_9x130_new_eme_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco",816580,0.8088725680933783,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.root","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco")' >> results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt)

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/b0_angle_mass.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root","results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_new","new B0")' > results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_new_fill.txt
# creates: results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_new_fill.txt
#          results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_new.root

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.txt","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.txt","results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_truth","true scattered e^{-}")'
# reads:   results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_truth.txt
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_truth_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_truth_old.pdf   (same figure)
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_truth_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_truth_new.pdf   (same figure)
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_truth_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_truth_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.txt","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.txt","results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_reco","reconstructed scattered e^{-}")'
# reads:   results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_reco.txt
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_reco_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_reco_old.pdf   (same figure)
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_reco_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_reco_new.pdf   (same figure)
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_reco_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_reco_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_ecomp.C+("results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.txt","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.txt","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.txt","results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.txt","results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_ecomp")'
# reads:   results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_old_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbins_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_ecomp.txt
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_ecomp_uv.png    <- x_K u_v^K with DSE-SCI / DSE-CSM: projected band with the true vs the reconstructed scattered e (left old B0, right new B0)
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_ecomp_uv.pdf    (same figure)
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_ecomp_glue.png  <- x_K g^K (10 x_K)^2 with DSE-SCI / DSE-CSM: projected band with the true vs the reconstructed scattered e (left old B0, right new B0)
#          results/14_kaon_sullivan_combined/pdfband_msfall_9x130_eme_ecomp_glue.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt","results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_truth","true scattered e^{-}")'
# reads:   results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt
# creates: results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_truth.txt
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_truth_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_truth_old.pdf   (same figure)
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_truth_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_truth_new.pdf   (same figure)
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_truth_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_truth_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt","results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_reco","reconstructed scattered e^{-}")'
# reads:   results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_reco.txt
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_reco_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_reco_old.pdf   (same figure)
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_reco_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_reco_new.pdf   (same figure)
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_reco_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_reco_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_ecomp.C+("results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt","results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp")'
# reads:   results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp.txt
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_uv.png    <- x_K u_v^K band with the slide-like x_K bins: true vs reconstructed scattered e (left old B0, right new B0)
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_uv.pdf    (same figure)
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_glue.png  <- x_K g^K (10 x_K)^2 band with the slide-like x_K bins: true vs reconstructed scattered e (left old B0, right new B0)
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_glue.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_ecomp.C+("results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt","results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt","results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_nominal",0.025,3,true)'
# reads:   results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_old_eme_reco.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_truth.txt
#          results/14_kaon_sullivan_combined/sens_pdfbinslide_msfall_9x130_new_eme_reco.txt
# creates: results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_nominal.txt
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_nominal_uv.png    <- x_K u_v^K band with the slide-like x_K bins, true vs reconstructed e (left old B0, right new B0), dotted: band centre (SCI+CSM)/2 at the bin centres
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_nominal_uv.pdf    (same figure)
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_nominal_glue.png  <- x_K g^K (10 x_K)^2 band with the slide-like x_K bins, true vs reconstructed e (left old B0, right new B0), dotted: band centre (SCI+CSM)/2 at the bin centres
#          results/14_kaon_sullivan_combined/pdfbandslide_msfall_9x130_eme_ecomp_nominal_glue.pdf  (same figure)

root -l -b -q 'macros/kaon/b0_angle_mass.C+("plot","results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_old.root,results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_new.root","results/14_kaon_sullivan_combined/angle_mass_msfall_9x130","Sullivan combined (816,580 events), 9#times130, afterburner")' > results/14_kaon_sullivan_combined/angle_mass_msfall_9x130.txt
# creates: results/14_kaon_sullivan_combined/angle_mass_msfall_9x130.txt
#          results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_angle.png  <- Lambda angle to the proton beam: distribution, and old / new B0 acceptance vs angle
#          results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_angle.pdf  (same figure)
#          results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_mass.png   <- M(p pi-) of the signal pairs, old vs new B0, unit area, with Gaussian sigma
#          results/14_kaon_sullivan_combined/angle_mass_msfall_9x130_mass.pdf   (same figure)

root -l -b -q 'macros/kaon/sens_slide_plot.C+("results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco","results/14_kaon_sullivan_combined/sens_slide_msfall_9x130_old_eme_reco","old B0, reco e^{-}, 1 fb^{-1}")'
# reads:   results/14_kaon_sullivan_combined/sens_msfall_9x130_old_eme_reco.root
# creates: results/14_kaon_sullivan_combined/sens_slide_msfall_9x130_old_eme_reco.png  <- slide version: precision per bin at 1 fb^-1, open markers = bins with < 20 MC events
#          results/14_kaon_sullivan_combined/sens_slide_msfall_9x130_old_eme_reco.pdf  (same figure)

root -l -b -q 'macros/kaon/sens_slide_plot.C+("results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco","results/14_kaon_sullivan_combined/sens_slide_msfall_9x130_new_eme_reco","new B0, reco e^{-}, 1 fb^{-1}")'
# reads:   results/14_kaon_sullivan_combined/sens_msfall_9x130_new_eme_reco.root
# creates: results/14_kaon_sullivan_combined/sens_slide_msfall_9x130_new_eme_reco.png  <- slide version: precision per bin at 1 fb^-1, open markers = bins with < 20 MC events
#          results/14_kaon_sullivan_combined/sens_slide_msfall_9x130_new_eme_reco.pdf  (same figure)

root -l -b -q 'macros/kaon/lambda_true_kin.C+("plot","results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130_fill.root","results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130","Sullivan 9#times130 (816,580 events)")' > results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130.txt
# creates: results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130.txt
#          results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130.png  <- true Lambda angle and momentum vs the Lambda-gun ranges
#          results/14_kaon_sullivan_combined/lambda_true_kin_msfall_9x130.pdf  (same figure)

