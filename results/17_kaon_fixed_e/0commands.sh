#!/bin/bash
# results/17_kaon_fixed_e/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 17  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-25, commit 98db338.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 17 The fixed reconstructed electron =====
# The scattered electron found without truth, with the electron candidates' cluster taken as EICrecon's if the track has
# one, else the largest barrel ScFi cluster of its MC particle (the "fixed reco e", kaon_sensitivity.C electron modes
# fixNN, 2026-12-24; E/p window chosen in section 16): in two steps, first the new cluster association with EICrecon's
# window (fix12: E/p 0.9-1.2), then the wider window (fix16: 0.9-1.6). The sample and normalization of section 15
# (111k + second + third production) except batch 3 old s2288 (no calorimeter collections; its generated events are
# taken out of nGen). Per geometry and mode the sensitivity fill and plot (default bins and the band's x_K bins); the
# x_K u_v^K band per mode; then the band and S of true e, reco e (section 15) and the two fixed modes side by side.
# The same with the slide-like x_K bins (0.1 wide above 0.2; 2026-12-24, user), there for all four electrons on this
# sample (true and reco e included, so that the four use the same events): fills, band per electron, comparison.
# Since 2026-12-25 (user) also reco16, the reco rule with E/p 0.9-1.6 and EICrecon's clusters only (the window without
# the ScFi clusters), in all three binnings, and reco12 (the same with 0.9-1.2) with the slide-like bins, compared row
# by row with reco (check_reco12_vs_reco_9x130_<g>.txt).

# (make_results.sh first compiles macros/kaon/kaon_sensitivity.C once, so that the parallel runs do not compile them at the same time)

ls /eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root /eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root /eos/user/g/gninio/eic/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_old_s*.eicreconnightly1127.edm4eic.root | grep -v _xl55_3_ab_old_s2288. > /tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt
# creates: /tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt

# normalization (old B0): second production 704948 events (1410 of 1410 files), third 692874 events (1387 of 1387 files, minus 500 of s2288), nGen 1509454, sigma_eff 0.809006774796321 nb, L_MC 1865.8113220127566 pb^-1
# (computed by make_results.sh; written to results/17_kaon_fixed_e/normalization_9x130_old.txt)

# ===== kaon_sensitivity.C: sens_msfall3_9x130_old_eme_fix12 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix12","electron")' > results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12.root","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12")' >> results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix12.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall3_9x130_old_eme_fix12 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix12","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.root","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12")' >> results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.txt)

# ===== kaon_sensitivity.C: sens_msfall3_9x130_old_eme_fix16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix16","electron")' > results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16.root","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16")' >> results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_fix16.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall3_9x130_old_eme_fix16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix16","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.root","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16")' >> results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.txt)

# ===== kaon_sensitivity.C: sens_msfall3_9x130_old_eme_reco16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco16","electron")' > results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16.root","results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16")' >> results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_msfall3_9x130_old_eme_reco16.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall3_9x130_old_eme_reco16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco16","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.root","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16")' >> results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_old_eme_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_old_eme_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_old_eme_fix12 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix12","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_old_eme_fix16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix16","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_old_eme_reco16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco16","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_old_eme_reco12 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_old.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco12","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.txt)

ls /eos/user/g/gninio/eic/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root /eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root /eos/user/g/gninio/eic/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_new_s*.eicreconnightly1127.edm4eic.root | grep -v _xl55_3_ab_old_s2288. > /tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt
# creates: /tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt

# normalization (new B0): second production 704948 events (1410 of 1410 files), third 692874 events (1386 of 1387 files, minus 0 of s2288), nGen 1509454, sigma_eff 0.809006774796321 nb, L_MC 1865.8113220127566 pb^-1
# (computed by make_results.sh; written to results/17_kaon_fixed_e/normalization_9x130_new.txt)

# ===== kaon_sensitivity.C: sens_msfall3_9x130_new_eme_fix12 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix12","electron")' > results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12.root","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12")' >> results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix12.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall3_9x130_new_eme_fix12 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix12","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.root","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12")' >> results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.txt)

# ===== kaon_sensitivity.C: sens_msfall3_9x130_new_eme_fix16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix16","electron")' > results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16.root","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16")' >> results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_fix16.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall3_9x130_new_eme_fix16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix16","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.root","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16")' >> results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.txt)

# ===== kaon_sensitivity.C: sens_msfall3_9x130_new_eme_reco16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco16","electron")' > results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16.root","results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16")' >> results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16.png  <- stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin
#          results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_msfall3_9x130_new_eme_reco16.txt)

# ===== kaon_sensitivity.C: sens_pdfbins_msfall3_9x130_new_eme_reco16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco16","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.root","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16")' >> results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.png  <- stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_new_eme_truth (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"truth","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_new_eme_reco (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_new_eme_fix12 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix12","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_new_eme_fix16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"fix16","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_new_eme_reco16 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco16","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt)

# ===== kaon_sensitivity.C: sens_pdfbinslide_msfall3_9x130_new_eme_reco12 (fill, then plot) =====
# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","@/tmp/gninio/eic_work/fix_lists/msfall3_9x130_new.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12",1509454,0.809006774796321,1,0.6,0.05,0.95,0.05,0.010,2.5,"reco12","electron","0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1","1,500")' > results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.root

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.root","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12")' >> results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.txt
# creates: results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.png  <- stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.pdf  (same figure)
#          (appends its printout to results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.txt)

python3 'macros/kaon/compare_sens_tables.py' 'results/17_kaon_fixed_e/check_reco12_vs_reco_9x130_old.txt' 'results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.txt' 'results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt' > /dev/null
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt
# creates: results/17_kaon_fixed_e/check_reco12_vs_reco_9x130_old.txt

python3 'macros/kaon/compare_sens_tables.py' 'results/17_kaon_fixed_e/check_reco12_vs_reco_9x130_new.txt' 'results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.txt' 'results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt' > /dev/null
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt
# creates: results/17_kaon_fixed_e/check_reco12_vs_reco_9x130_new.txt

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.txt","results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12","fixed reco scattered e^{-} (E/p 0.9-1.2)")'
# reads:   results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12.txt
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12_old.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12_new.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.txt","results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16","fixed reco scattered e^{-} (E/p 0.9-1.6)")'
# reads:   results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16.txt
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16_old.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16_new.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.txt","results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.txt","results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16","reco scattered e^{-} (E/p 0.9-1.6)")'
# reads:   results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_old_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbins_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16.txt
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16_old.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16_new.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0
#          results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16_both.pdf  (same figure)

python3 'macros/kaon/band_compare.py' 'results/17_kaon_fixed_e/band_compare_msfall3_9x130' 'true e=results/15_kaon_sullivan_combined3/pdfband_msfall3_9x130_eme_truth.txt' 'reco e=results/15_kaon_sullivan_combined3/pdfband_msfall3_9x130_eme_reco.txt' 'fixed reco e, E/p 0.9-1.2=results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix12.txt' 'fixed reco e, E/p 0.9-1.6=results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_fix16.txt' 'reco e, E/p 0.9-1.6=results/17_kaon_fixed_e/pdfband_msfall3_9x130_eme_reco16.txt' > /dev/null
# reads:   results/15_kaon_sullivan_combined3/pdfband_msfall3_9x130_eme_truth.txt
#          results/15_kaon_sullivan_combined3/pdfband_msfall3_9x130_eme_reco.txt
# creates: results/17_kaon_fixed_e/band_compare_msfall3_9x130.txt
#          results/17_kaon_fixed_e/band_compare_msfall3_9x130.png  <- projected x_K u_v^K band per way of finding the scattered e (true, reco, fixed reco with E/p 0.9-1.2 and 0.9-1.6, reco with 0.9-1.6): band width vs x_K (top), S relative to the true e (bottom), old / new B0
#          results/17_kaon_fixed_e/band_compare_msfall3_9x130.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth","true scattered e^{-}")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_old.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_new.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco","reconstructed scattered e^{-}")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_old.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_new.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12","fixed reco scattered e^{-} (E/p 0.9-1.2)")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_old.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_new.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16","fixed reco scattered e^{-} (E/p 0.9-1.6)")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_old.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_new.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_both.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band.C+("results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt","results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16","reco scattered e^{-} (E/p 0.9-1.6)")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_old.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_old.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_new.png   <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_new.pdf   (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_both.png  <- x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_both.pdf  (same figure)

python3 'macros/kaon/band_compare.py' 'results/17_kaon_fixed_e/band_compare_slide_msfall3_9x130' 'true e=results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth.txt' 'reco e=results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco.txt' 'fixed reco e, E/p 0.9-1.2=results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12.txt' 'fixed reco e, E/p 0.9-1.6=results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16.txt' 'reco e, E/p 0.9-1.6=results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16.txt' > /dev/null
# reads:   results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16.txt
# creates: results/17_kaon_fixed_e/band_compare_slide_msfall3_9x130.txt
#          results/17_kaon_fixed_e/band_compare_slide_msfall3_9x130.png  <- projected x_K u_v^K band per way of finding the scattered e (true, reco, fixed reco with E/p 0.9-1.2 and 0.9-1.6, reco with 0.9-1.6), slide-like x_K bins, same events: band width vs x_K (top), S relative to the true e (bottom), old / new B0
#          results/17_kaon_fixed_e/band_compare_slide_msfall3_9x130.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_multi.C+("#geq 3 MC events/bin|3|590|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt;#geq 10 MC events/bin|10|593|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_minmc","true e^{-}, minMC 10 vs 3")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_minmc.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_minmc_uv.png    <- x_K u_v^K band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_minmc_uv.pdf    (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_minmc_glue.png  <- x_K g^K (10 x_K)^2 band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_truth_minmc_glue.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_multi.C+("#geq 3 MC events/bin|3|590|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt;#geq 10 MC events/bin|10|593|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_minmc","reco e^{-}, minMC 10 vs 3")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_minmc.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_minmc_uv.png    <- x_K u_v^K band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_minmc_uv.pdf    (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_minmc_glue.png  <- x_K g^K (10 x_K)^2 band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco_minmc_glue.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_multi.C+("#geq 3 MC events/bin|3|590|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt;#geq 10 MC events/bin|10|593|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_minmc","fixed reco e^{-} (E/p 0.9-1.2), minMC 10 vs 3")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_minmc.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_minmc_uv.png    <- x_K u_v^K band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_minmc_uv.pdf    (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_minmc_glue.png  <- x_K g^K (10 x_K)^2 band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix12_minmc_glue.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_multi.C+("#geq 3 MC events/bin|3|590|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt;#geq 10 MC events/bin|10|593|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_minmc","fixed reco e^{-} (E/p 0.9-1.6), minMC 10 vs 3")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_minmc.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_minmc_uv.png    <- x_K u_v^K band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_minmc_uv.pdf    (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_minmc_glue.png  <- x_K g^K (10 x_K)^2 band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_fix16_minmc_glue.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_multi.C+("#geq 3 MC events/bin|3|590|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt;#geq 10 MC events/bin|10|593|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_minmc","reco e^{-} (E/p 0.9-1.6), minMC 10 vs 3")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_minmc.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_minmc_uv.png    <- x_K u_v^K band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_minmc_uv.pdf    (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_minmc_glue.png  <- x_K g^K (10 x_K)^2 band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_reco16_minmc_glue.pdf  (same figure)

root -l -b -q 'macros/kaon/kaon_pdf_band_multi.C+("reco e^{-}|3|801|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt;fixed, E/p 0.9-1.2|3|862|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt;reco, E/p 0.9-1.6|3|881|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt;fixed, E/p 0.9-1.6|3|418|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt;true e^{-}|3|922|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt|results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt","results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_5e","scattered e^{-}: true, reco, fixed reco")'
# reads:   results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix12.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_reco16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_fix16.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_old_eme_truth.txt
#          results/17_kaon_fixed_e/sens_pdfbinslide_msfall3_9x130_new_eme_truth.txt
# creates: results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_5e.txt
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_5e_uv.png    <- x_K u_v^K band, slide-like x_K bins, minMC 3: true, reco, reco with E/p 0.9-1.6 and fixed reco e (E/p 0.9-1.2, 0.9-1.6) overlaid, same events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_5e_uv.pdf    (same figure)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_5e_glue.png  <- x_K g^K (10 x_K)^2 band, slide-like x_K bins, minMC 3: true, reco, reco with E/p 0.9-1.6 and fixed reco e (E/p 0.9-1.2, 0.9-1.6) overlaid, same events (left old B0, right new B0)
#          results/17_kaon_fixed_e/pdfbandslide_msfall3_9x130_eme_5e_glue.pdf  (same figure)

