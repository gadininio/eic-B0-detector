#!/bin/bash
# results/16_kaon_ep_windows/0commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 16  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-27, commit 4db2b7e.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 16 E/p windows of the scattered-electron candidates =====
# Which E/p window for the scattered-electron candidates (kaon_ep_windows.C, 2026-12-24): with the band selection
# (true e), the E/p of the truth-matched track per kind of cluster (EICrecon; barrel ScFi "fix" for the tracks without
# an EICrecon cluster; inclusive; ScFi cluster for every track; EcalEndcapN + ScFi) and eta region, and the electron
# pick vs the upper edge of the E/p window (ScFi-fix window, EICrecon window without the fix, one common window, the
# common window with the ScFi cluster in the transition and barrel or with EcalEndcapN + ScFi in the transition).
# Since 2026-12-27 also the fate of the truth-matched track with EICrecon's reco e (the electron-identification figure
# of section 13 on the large sample, tracks without an EICrecon cluster split by whether a ScFi cluster exists) and the
# E/p of the three kinds of cluster overlaid; association names "ScFi cluster only" and "fixed e"; no grid in the scans.
# Batches 2 and 3 (msf_9x130_xl55_{2,3}_ab, with the
# calorimeter collections since their re-simulation of 2026-12-23; batch 3 old s2288 was not re-simulated and is left
# out). One fill per geometry and batch (the four in parallel; file lists in $EIC_WORK), the two batches added with
# hadd, then the plot step. The Sullivan sample has no hadronic final state: the cost of a wider window (wrong picks)
# cannot be measured with it.

# (make_results.sh first compiles macros/kaon/kaon_ep_windows.C once, so that the parallel runs do not compile them at the same time)

ls /eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_old_s*.eicreconnightly1127.edm4eic.root | grep -v _old_s2288. > /tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_2_ab_old.txt
# creates: /tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_2_ab_old.txt

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_ep_windows.C+("fill","@/tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_2_ab_old.txt","results/16_kaon_ep_windows/ep_msf23_9x130_old_b2")' > results/16_kaon_ep_windows/ep_msf23_9x130_old_b2.txt
# creates: results/16_kaon_ep_windows/ep_msf23_9x130_old_b2.txt
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_b2.root

ls /eos/user/g/gninio/eic/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_old_s*.eicreconnightly1127.edm4eic.root | grep -v _old_s2288. > /tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_3_ab_old.txt
# creates: /tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_3_ab_old.txt

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_ep_windows.C+("fill","@/tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_3_ab_old.txt","results/16_kaon_ep_windows/ep_msf23_9x130_old_b3")' > results/16_kaon_ep_windows/ep_msf23_9x130_old_b3.txt
# creates: results/16_kaon_ep_windows/ep_msf23_9x130_old_b3.txt
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_b3.root

ls /eos/user/g/gninio/eic/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_new_s*.eicreconnightly1127.edm4eic.root | grep -v _old_s2288. > /tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_2_ab_new.txt
# creates: /tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_2_ab_new.txt

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_ep_windows.C+("fill","@/tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_2_ab_new.txt","results/16_kaon_ep_windows/ep_msf23_9x130_new_b2")' > results/16_kaon_ep_windows/ep_msf23_9x130_new_b2.txt
# creates: results/16_kaon_ep_windows/ep_msf23_9x130_new_b2.txt
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_b2.root

ls /eos/user/g/gninio/eic/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_new_s*.eicreconnightly1127.edm4eic.root | grep -v _old_s2288. > /tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_3_ab_new.txt
# creates: /tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_3_ab_new.txt

# (in parallel with the neighbouring commands in make_results.sh)
root -l -b -q 'macros/kaon/kaon_ep_windows.C+("fill","@/tmp/gninio/eic_work/ep_lists/msf_9x130_xl55_3_ab_new.txt","results/16_kaon_ep_windows/ep_msf23_9x130_new_b3")' > results/16_kaon_ep_windows/ep_msf23_9x130_new_b3.txt
# creates: results/16_kaon_ep_windows/ep_msf23_9x130_new_b3.txt
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_b3.root

hadd -f results/16_kaon_ep_windows/ep_msf23_9x130_old.root results/16_kaon_ep_windows/ep_msf23_9x130_old_b2.root results/16_kaon_ep_windows/ep_msf23_9x130_old_b3.root
# creates: results/16_kaon_ep_windows/ep_msf23_9x130_old.root

root -l -b -q 'macros/kaon/kaon_ep_windows.C+("plot","results/16_kaon_ep_windows/ep_msf23_9x130_old.root","results/16_kaon_ep_windows/ep_msf23_9x130_old")' > results/16_kaon_ep_windows/ep_msf23_9x130_old.txt
# creates: results/16_kaon_ep_windows/ep_msf23_9x130_old.txt
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_ep.png           <- E/p windows: E/p of the truth-matched e track and of the other negative tracks, per kind of cluster (EICrecon, ScFi cluster only, fixed e, ScFi for all tracks, EcalEndcapN + ScFi) and eta region; mean E/p in each panel
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_ep.pdf           (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scan.png         <- E/p windows: electron picked / nothing picked / wrong track picked vs the upper edge of the ScFi-fix E/p window (EICrecon clusters keep 0.9-1.2), per true-e eta region; dotted: no fix (EICrecon reco e)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scan.pdf         (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scaneic.png      <- E/p windows: the same as _scan for the EICrecon-cluster E/p window (no ScFi fix)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scaneic.pdf      (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scanboth.png     <- E/p windows: the same as _scan for one common E/p window of the EICrecon and the ScFi-fix clusters
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scanboth.pdf     (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scanscfiall.png  <- E/p windows: the same as _scanboth, but transition and barrel tracks use their ScFi cluster even where EICrecon attached one (else the inclusive cluster)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scanscfiall.pdf  (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scansum.png      <- E/p windows: the same as _scanboth, but transition tracks use the EcalEndcapN + ScFi cluster energy and barrel tracks their ScFi cluster (else the inclusive cluster)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_scansum.pdf      (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_epkinds.png      <- E/p windows: E/p of the truth-matched e track, EICrecon cluster / ScFi cluster only / fixed e overlaid (means in the legend), per eta region
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_epkinds.pdf      (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_fate.png         <- E/p windows: fate of the truth-matched e track with EICrecon's reco e (picked, E/p in window not picked, E/p out of window, ScFi cluster only, no cluster) vs true eta, true Q2, reco x_K
#          results/16_kaon_ep_windows/ep_msf23_9x130_old_fate.pdf         (same figure)

hadd -f results/16_kaon_ep_windows/ep_msf23_9x130_new.root results/16_kaon_ep_windows/ep_msf23_9x130_new_b2.root results/16_kaon_ep_windows/ep_msf23_9x130_new_b3.root
# creates: results/16_kaon_ep_windows/ep_msf23_9x130_new.root

root -l -b -q 'macros/kaon/kaon_ep_windows.C+("plot","results/16_kaon_ep_windows/ep_msf23_9x130_new.root","results/16_kaon_ep_windows/ep_msf23_9x130_new")' > results/16_kaon_ep_windows/ep_msf23_9x130_new.txt
# creates: results/16_kaon_ep_windows/ep_msf23_9x130_new.txt
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_ep.png           <- E/p windows: E/p of the truth-matched e track and of the other negative tracks, per kind of cluster (EICrecon, ScFi cluster only, fixed e, ScFi for all tracks, EcalEndcapN + ScFi) and eta region; mean E/p in each panel
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_ep.pdf           (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scan.png         <- E/p windows: electron picked / nothing picked / wrong track picked vs the upper edge of the ScFi-fix E/p window (EICrecon clusters keep 0.9-1.2), per true-e eta region; dotted: no fix (EICrecon reco e)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scan.pdf         (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scaneic.png      <- E/p windows: the same as _scan for the EICrecon-cluster E/p window (no ScFi fix)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scaneic.pdf      (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scanboth.png     <- E/p windows: the same as _scan for one common E/p window of the EICrecon and the ScFi-fix clusters
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scanboth.pdf     (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scanscfiall.png  <- E/p windows: the same as _scanboth, but transition and barrel tracks use their ScFi cluster even where EICrecon attached one (else the inclusive cluster)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scanscfiall.pdf  (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scansum.png      <- E/p windows: the same as _scanboth, but transition tracks use the EcalEndcapN + ScFi cluster energy and barrel tracks their ScFi cluster (else the inclusive cluster)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_scansum.pdf      (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_epkinds.png      <- E/p windows: E/p of the truth-matched e track, EICrecon cluster / ScFi cluster only / fixed e overlaid (means in the legend), per eta region
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_epkinds.pdf      (same figure)
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_fate.png         <- E/p windows: fate of the truth-matched e track with EICrecon's reco e (picked, E/p in window not picked, E/p out of window, ScFi cluster only, no cluster) vs true eta, true Q2, reco x_K
#          results/16_kaon_ep_windows/ep_msf23_9x130_new_fate.pdf         (same figure)

