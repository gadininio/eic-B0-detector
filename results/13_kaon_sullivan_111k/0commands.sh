#!/bin/bash
# results/13_kaon_sullivan_111k/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 13  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-24, commit 454be7b.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 13 Kaon structure function: the 111k Sullivan sample =====
# Step 9 (2026-12-09): 111 632 Sullivan events, generator filter 5-21 mrad and x_L > 0.55, sigma_F = 0.808447 nb
# (138.1 pb^-1), through the afterburner (msf_9x130_xl55_ab, reconstruction files only). Lambda side, kinematics,
# expected precision at 1 fb^-1 (the expected 9x130 luminosity; electron method, true and reconstructed electron),
# and a normalization check: in the region common
# to both filters (5.5-20 mrad, x_L > 0.6) the cross section must agree with the 10k afterburner sample (msf_9x130_ab).

# ===== lambda_dis.C: dis_msf111k_9x130_old_xl06 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06",3,2.5,0.6)' > results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06.txt
# creates: results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06.txt
#          results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06.root","results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06")' >> results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06.txt
# creates: results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06.png       <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06.pdf       (same figure)
#          results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06_xl_t.png  <- x_L and |t| of the Lambdas, and their resolutions
#          results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06_xl_t.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/dis_msf111k_9x130_old_xl06.txt)

# ===== kaon_kinematics.C: kin_msf111k_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/kin_msf111k_9x130_old")' > results/13_kaon_sullivan_111k/kin_msf111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/kin_msf111k_9x130_old.txt
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_old.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/13_kaon_sullivan_111k/kin_msf111k_9x130_old.root","results/13_kaon_sullivan_111k/kin_msf111k_9x130_old")' >> results/13_kaon_sullivan_111k/kin_msf111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/kin_msf111k_9x130_old.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_old.pdf     (same figure)
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_xK.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/kin_msf111k_9x130_old.txt)

# ===== kaon_sensitivity.C: sens_msf111k_9x130_old_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth.root","results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth")' >> results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msf111k_9x130_old_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth")' >> results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msf111k_9x130_old_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.root","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth")' >> results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_msf111k_9x130_old_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.root","results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco")' >> results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msf111k_9x130_old_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco")' >> results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msf111k_9x130_old_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.root","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco")' >> results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.txt)

# ===== kaon_kinematics.C: kin_msf111k_9x130_old_recoe (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe",0.6,2.5,0.010,0.05,0.01,"reco")' > results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe.txt
# creates: results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe.txt
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe.root","results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe")' >> results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe.txt
# creates: results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe.pdf     (same figure)
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe_xK.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/kin_msf111k_9x130_old_recoe.txt)

# ===== electron_id.C: electron_id_msf111k_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/electron_id.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s601.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s602.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s603.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s604.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s605.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s606.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s607.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s608.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s609.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s610.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s611.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s612.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s613.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s614.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s615.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s616.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s617.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s618.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s619.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s620.eicreconnightly1127.edm4eic.root,","results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old")' > results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old.txt
#          results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old.root

root -l -b -q 'macros/kaon/electron_id.C+("plot","results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old.root","results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old")' >> results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old.png  <- event E - pz for the events with an electron candidate (and with the true electron chosen)
#          results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_old.txt)

# ===== kaon_band_diagnostics.C: diag_msf111k_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_band_diagnostics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/diag_msf111k_9x130_old")' > results/13_kaon_sullivan_111k/diag_msf111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/diag_msf111k_9x130_old.txt
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_old.root

root -l -b -q 'macros/kaon/kaon_band_diagnostics.C+("plot","results/13_kaon_sullivan_111k/diag_msf111k_9x130_old.root","results/13_kaon_sullivan_111k/diag_msf111k_9x130_old")' >> results/13_kaon_sullivan_111k/diag_msf111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/diag_msf111k_9x130_old_eid.png  <- band diagnostics: electron identification of the true scattered e (no track / no cluster / E/p / chosen) vs eta, Q2, x_K; E/p per eta slice
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_old_eid.pdf  (same figure)
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_old_mig.png  <- band diagnostics: x_K migration matrices (true vs reco e), x(reco)/x(true) and (1-x_L) factors per true x_K, x_L resolution
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_old_mig.pdf  (same figure)
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_old_y.png    <- band diagnostics: y_e vs true y, x(reco)/x(true) vs true y, Q2 reco vs true, fraction at true y < 0.05 per true x_K, stability with tighter y_e cuts
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_old_y.pdf    (same figure)
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_old_fix.png  <- band diagnostics: events kept with reco e and with the fixed reco e (true e track without a cluster gets its largest barrel ScFi cluster; E/p windows 0.9-1.2, 0.9-1.2 x the barrel ScFi peak, 0.9-2) vs reconstructed x_K and true-e eta; ScFi E/p; bottom row: the ScFi cluster matched by position to the track projection (no truth)
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_old_fix.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/diag_msf111k_9x130_old.txt)

# (the next command runs only with REAL_E=1: the realistic electron, off by default since 2026-12-24)

# ===== kaon_electron_id.C: eid_msf111k_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_electron_id.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/eid_msf111k_9x130_old")' > results/13_kaon_sullivan_111k/eid_msf111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/eid_msf111k_9x130_old.txt
#          results/13_kaon_sullivan_111k/eid_msf111k_9x130_old.root

root -l -b -q 'macros/kaon/kaon_electron_id.C+("plot","results/13_kaon_sullivan_111k/eid_msf111k_9x130_old.root","results/13_kaon_sullivan_111k/eid_msf111k_9x130_old")' >> results/13_kaon_sullivan_111k/eid_msf111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/eid_msf111k_9x130_old_ep.png   <- electron ID: E/p by cluster scheme (EICrecon truth / position match, barrel ScFi, imaging) per eta slice, for the true e track, the reco e and realistic e picks, other negative tracks
#          results/13_kaon_sullivan_111k/eid_msf111k_9x130_old_ep.pdf   (same figure)
#          results/13_kaon_sullivan_111k/eid_msf111k_9x130_old_eff.png  <- electron ID: true / reco / realistic electron efficiency and wrong picks vs true eta, Q2, x_K; fraction of true e tracks with a cluster per scheme
#          results/13_kaon_sullivan_111k/eid_msf111k_9x130_old_eff.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/eid_msf111k_9x130_old.txt)

# (the next command runs only with REAL_E=1: the realistic electron, off by default since 2026-12-24)

# ===== kaon_sensitivity.C: sens_pdfbins_msf111k_9x130_old_eme_real (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"real","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real")' >> results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.txt)

# ===== compare_acc.C: compare_acc_10k_111k_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/compare_acc.C+("fill","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_old_s5??.eicreconnightly1127.edm4eic.root","Sullivan 10k, afterburner","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","Sullivan 111k, afterburner","results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old","9#times130, old B0",0.6,130,4.185,138.082)' > results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old.txt
#          results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old.root

root -l -b -q 'macros/kaon/compare_acc.C+("plot","results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old.root","","","","results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old")' >> results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old.txt
# creates: results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old.png       <- two samples: Lambda angle, |t|, p, decay z shapes; acceptance and A x eff vs each
#          results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old.pdf       (same figure)
#          results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old_xsec.png  <- the same variables as d sigma / dX: all Lambda -> p pi- and both daughters reconstructed
#          results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old_xsec.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_old.txt)

# ===== lambda_dis.C: dis_msf111k_9x130_new_xl06 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06",3,2.5,0.6)' > results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06.txt
# creates: results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06.txt
#          results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06.root","results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06")' >> results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06.txt
# creates: results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06.png       <- Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding
#          results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06.pdf       (same figure)
#          results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06_xl_t.png  <- x_L and |t| of the Lambdas, and their resolutions
#          results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06_xl_t.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/dis_msf111k_9x130_new_xl06.txt)

# ===== kaon_kinematics.C: kin_msf111k_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/kin_msf111k_9x130_new")' > results/13_kaon_sullivan_111k/kin_msf111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/kin_msf111k_9x130_new.txt
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_new.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/13_kaon_sullivan_111k/kin_msf111k_9x130_new.root","results/13_kaon_sullivan_111k/kin_msf111k_9x130_new")' >> results/13_kaon_sullivan_111k/kin_msf111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/kin_msf111k_9x130_new.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_new.pdf     (same figure)
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_xK.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/kin_msf111k_9x130_new.txt)

# ===== kaon_sensitivity.C: sens_msf111k_9x130_new_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron")' > results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth.root","results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth")' >> results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msf111k_9x130_new_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth")' >> results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msf111k_9x130_new_eme_truth (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.root","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth")' >> results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_msf111k_9x130_new_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron")' > results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.root","results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco")' >> results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msf111k_9x130_new_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco")' >> results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msf111k_9x130_new_eme_reco (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.root","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco")' >> results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.txt)

# ===== kaon_kinematics.C: kin_msf111k_9x130_new_recoe (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe",0.6,2.5,0.010,0.05,0.01,"reco")' > results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe.txt
# creates: results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe.txt
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe.root","results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe")' >> results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe.txt
# creates: results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe.png     <- DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe.pdf     (same figure)
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe_xK.png  <- x_K: distributions, reco vs true, resolution per method, x_K vs Q2
#          results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe_xK.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/kin_msf111k_9x130_new_recoe.txt)

# ===== electron_id.C: electron_id_msf111k_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/electron_id.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s601.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s602.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s603.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s604.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s605.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s606.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s607.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s608.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s609.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s610.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s611.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s612.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s613.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s614.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s615.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s616.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s617.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s618.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s619.eicreconnightly1127.edm4eic.root,/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s620.eicreconnightly1127.edm4eic.root,","results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new")' > results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new.txt
#          results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new.root

root -l -b -q 'macros/kaon/electron_id.C+("plot","results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new.root","results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new")' >> results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new.png  <- event E - pz for the events with an electron candidate (and with the true electron chosen)
#          results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/electron_id_msf111k_9x130_new.txt)

# ===== kaon_band_diagnostics.C: diag_msf111k_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_band_diagnostics.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/diag_msf111k_9x130_new")' > results/13_kaon_sullivan_111k/diag_msf111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/diag_msf111k_9x130_new.txt
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_new.root

root -l -b -q 'macros/kaon/kaon_band_diagnostics.C+("plot","results/13_kaon_sullivan_111k/diag_msf111k_9x130_new.root","results/13_kaon_sullivan_111k/diag_msf111k_9x130_new")' >> results/13_kaon_sullivan_111k/diag_msf111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/diag_msf111k_9x130_new_eid.png  <- band diagnostics: electron identification of the true scattered e (no track / no cluster / E/p / chosen) vs eta, Q2, x_K; E/p per eta slice
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_new_eid.pdf  (same figure)
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_new_mig.png  <- band diagnostics: x_K migration matrices (true vs reco e), x(reco)/x(true) and (1-x_L) factors per true x_K, x_L resolution
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_new_mig.pdf  (same figure)
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_new_y.png    <- band diagnostics: y_e vs true y, x(reco)/x(true) vs true y, Q2 reco vs true, fraction at true y < 0.05 per true x_K, stability with tighter y_e cuts
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_new_y.pdf    (same figure)
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_new_fix.png  <- band diagnostics: events kept with reco e and with the fixed reco e (true e track without a cluster gets its largest barrel ScFi cluster; E/p windows 0.9-1.2, 0.9-1.2 x the barrel ScFi peak, 0.9-2) vs reconstructed x_K and true-e eta; ScFi E/p; bottom row: the ScFi cluster matched by position to the track projection (no truth)
#          results/13_kaon_sullivan_111k/diag_msf111k_9x130_new_fix.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/diag_msf111k_9x130_new.txt)

# (the next command runs only with REAL_E=1: the realistic electron, off by default since 2026-12-24)

# ===== kaon_electron_id.C: eid_msf111k_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_electron_id.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/eid_msf111k_9x130_new")' > results/13_kaon_sullivan_111k/eid_msf111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/eid_msf111k_9x130_new.txt
#          results/13_kaon_sullivan_111k/eid_msf111k_9x130_new.root

root -l -b -q 'macros/kaon/kaon_electron_id.C+("plot","results/13_kaon_sullivan_111k/eid_msf111k_9x130_new.root","results/13_kaon_sullivan_111k/eid_msf111k_9x130_new")' >> results/13_kaon_sullivan_111k/eid_msf111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/eid_msf111k_9x130_new_ep.png   <- electron ID: E/p by cluster scheme (EICrecon truth / position match, barrel ScFi, imaging) per eta slice, for the true e track, the reco e and realistic e picks, other negative tracks
#          results/13_kaon_sullivan_111k/eid_msf111k_9x130_new_ep.pdf   (same figure)
#          results/13_kaon_sullivan_111k/eid_msf111k_9x130_new_eff.png  <- electron ID: true / reco / realistic electron efficiency and wrong picks vs true eta, Q2, x_K; fraction of true e tracks with a cluster per scheme
#          results/13_kaon_sullivan_111k/eid_msf111k_9x130_new_eff.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/eid_msf111k_9x130_new.txt)

# (the next command runs only with REAL_E=1: the realistic electron, off by default since 2026-12-24)

# ===== kaon_sensitivity.C: sens_pdfbins_msf111k_9x130_new_eme_real (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real",111632,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,"real","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.root","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real")' >> results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.txt
# creates: results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.txt)

# ===== compare_acc.C: compare_acc_10k_111k_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/compare_acc.C+("fill","/eos/user/g/gninio/eic/msf_9x130_ab/msf_9x130_ab_new_s5??.eicreconnightly1127.edm4eic.root","Sullivan 10k, afterburner","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","Sullivan 111k, afterburner","results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new","9#times130, new B0",0.6,130,4.185,138.082)' > results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new.txt
#          results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new.root

root -l -b -q 'macros/kaon/compare_acc.C+("plot","results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new.root","","","","results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new")' >> results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new.txt
# creates: results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new.png       <- two samples: Lambda angle, |t|, p, decay z shapes; acceptance and A x eff vs each
#          results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new.pdf       (same figure)
#          results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new_xsec.png  <- the same variables as d sigma / dX: all Lambda -> p pi- and both daughters reconstructed
#          results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new_xsec.pdf  (same figure)
#          (appends its printout to results/13_kaon_sullivan_111k/compare_acc_10k_111k_9x130_new.txt)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.txt","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.txt","results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_truth","true scattered e^{-}")'
# reads:   results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_truth.txt
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_truth_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_truth_old.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_truth_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_truth_new.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_truth_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_truth_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.txt","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.txt","results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_reco","reconstructed scattered e^{-}")'
# reads:   results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_reco.txt
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_reco_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_reco_old.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_reco_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_reco_new.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_reco_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_reco_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_ecomp.C+("results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.txt","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.txt","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.txt","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.txt","results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_ecomp")'
# reads:   results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_ecomp.txt
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_ecomp_uv.png    <- x_K u_v^K with DSE-SCI / DSE-CSM: projected band with the true vs the reconstructed scattered e (left old B0, right new B0)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_ecomp_uv.pdf    (same figure)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_ecomp_glue.png  <- x_K g^K (10 x_K)^2 with DSE-SCI / DSE-CSM: projected band with the true vs the reconstructed scattered e (left old B0, right new B0)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_ecomp_glue.pdf  (same figure)

# (the next command runs only with REAL_E=1: the realistic electron, off by default since 2026-12-24)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.txt","results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.txt","results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_real","realistic scattered e^{-} (position-matched cluster)")'
# reads:   results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_old_eme_real.txt
#          results/13_kaon_sullivan_111k/sens_pdfbins_msf111k_9x130_new_eme_real.txt
# creates: results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_real.txt
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_real_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_real_old.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_real_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_real_new.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_real_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0
#          results/13_kaon_sullivan_111k/pdfband_msf111k_9x130_eme_real_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.txt","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.txt","results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_truth","true scattered e^{-}")'
# reads:   results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.txt
# creates: results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_truth.txt
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_truth_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_truth_old.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_truth_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_truth_new.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_truth_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_truth_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.txt","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.txt","results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_reco","reconstructed scattered e^{-}")'
# reads:   results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_reco.txt
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_reco_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_reco_old.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_reco_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_reco_new.pdf   (same figure)
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_reco_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_reco_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_ecomp.C+("results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.txt","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.txt","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.txt","results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.txt","results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_ecomp")'
# reads:   results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_old_eme_reco.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_truth.txt
#          results/13_kaon_sullivan_111k/sens_pdfbinslide_msf111k_9x130_new_eme_reco.txt
# creates: results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_ecomp.txt
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_ecomp_uv.png    <- x_K u_v^K band with the slide-like x_K bins: true vs reconstructed scattered e (left old B0, right new B0)
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_ecomp_uv.pdf    (same figure)
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_ecomp_glue.png  <- x_K g^K (10 x_K)^2 band with the slide-like x_K bins: true vs reconstructed scattered e (left old B0, right new B0)
#          results/13_kaon_sullivan_111k/pdfbandslide_msf111k_9x130_eme_ecomp_glue.pdf  (same figure)

# (make_results.sh first compiles macros/kaon/b0_angle_mass.C macros/kaon/sens_slide_plot.C macros/kaon/lambda_true_kin.C once, so that the parallel runs do not compile them at the same time)

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/b0_angle_mass.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_old","old B0")' > results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_old_fill.txt
# creates: results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_old_fill.txt
#          results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_old.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/b0_angle_mass.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_new","new B0")' > results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_new_fill.txt
# creates: results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_new_fill.txt
#          results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_new.root

root -l -b -q 'macros/kaon/b0_angle_mass.C+("plot","results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_old.root,results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_new.root","results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130","Sullivan 111k, 9#times130, afterburner")' > results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130.txt
# creates: results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130.txt
#          results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_angle.png  <- Lambda angle to the proton beam: distribution, and old / new B0 acceptance vs angle
#          results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_angle.pdf  (same figure)
#          results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_mass.png   <- M(p pi-) of the signal pairs, old vs new B0, unit area, with Gaussian sigma
#          results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_mass.pdf   (same figure)

root -l -b -q 'macros/kaon/sens_slide_plot.C+("results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco","results/13_kaon_sullivan_111k/sens_slide_msf111k_9x130_old_eme_reco","old B0, reco e^{-}, 1 fb^{-1}")'
# reads:   results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.root
# creates: results/13_kaon_sullivan_111k/sens_slide_msf111k_9x130_old_eme_reco.png  <- slide version: precision per bin at 1 fb^-1, open markers = bins with < 20 MC events
#          results/13_kaon_sullivan_111k/sens_slide_msf111k_9x130_old_eme_reco.pdf  (same figure)

root -l -b -q 'macros/kaon/sens_slide_plot.C+("results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco","results/13_kaon_sullivan_111k/sens_slide_msf111k_9x130_new_eme_reco","new B0, reco e^{-}, 1 fb^{-1}")'
# reads:   results/13_kaon_sullivan_111k/sens_msf111k_9x130_new_eme_reco.root
# creates: results/13_kaon_sullivan_111k/sens_slide_msf111k_9x130_new_eme_reco.png  <- slide version: precision per bin at 1 fb^-1, open markers = bins with < 20 MC events
#          results/13_kaon_sullivan_111k/sens_slide_msf111k_9x130_new_eme_reco.pdf  (same figure)

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/lambda_true_kin.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part0","",0.6,130,0,4)' > results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part0.txt
# creates: results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part0.txt
#          results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part0.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/lambda_true_kin.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part1","",0.6,130,1,4)' > results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part1.txt
# creates: results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part1.txt
#          results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part1.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/lambda_true_kin.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part2","",0.6,130,2,4)' > results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part2.txt
# creates: results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part2.txt
#          results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part2.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/lambda_true_kin.C+("fill","/eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root","results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part3","",0.6,130,3,4)' > results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part3.txt
# creates: results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part3.txt
#          results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part3.root

root -l -b -q 'macros/kaon/lambda_true_kin.C+("plot","results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part0.root,results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part1.root,results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part2.root,results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130_part3.root","results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130","Sullivan 9#times130 (111,632 events)")' > results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130.txt
# creates: results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130.txt
#          results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130.png  <- true Lambda angle and momentum vs the Lambda-gun ranges
#          results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130.pdf  (same figure)

