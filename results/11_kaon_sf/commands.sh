#!/bin/bash
# results/11_kaon_sf/commands.sh
#
# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To
# reproduce the folder use  bash scripts/make_results.sh 11  (the same commands, partly in parallel).
# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, 2026-12-21, commit a74b5f7.
# All commands run from the repository top (~/private/eic/eic-B0-detector) after
#   source scripts/env.sh; source "$EIC_ROOT_SETUP"
# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out).
# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds).
#
# The section in make_results.sh:
# ===== 11 Kaon structure function =====
# Sullivan region: the 9x130 Lambda-tagged DIS samples of 09 with x_L > 0.6 on the B0-direction Lambdas and on the
# forward (+,-) pairs; also <out>_xl_t.png (x_L, |t|, resolutions);
# kin_*: DIS kinematics from the scattered electron and x_K (macros/kaon/kaon_kinematics.C).

# ===== lambda_dis.C: dis_9x130_old_xl06 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s40?.eicreconpr3116.edm4eic.root","results/11_kaon_sf/dis_9x130_old_xl06",3,2.5,0.6)' > results/11_kaon_sf/dis_9x130_old_xl06.txt
# creates: results/11_kaon_sf/dis_9x130_old_xl06.txt
#          results/11_kaon_sf/dis_9x130_old_xl06.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/11_kaon_sf/dis_9x130_old_xl06.root","results/11_kaon_sf/dis_9x130_old_xl06")' >> results/11_kaon_sf/dis_9x130_old_xl06.txt
# creates: results/11_kaon_sf/dis_9x130_old_xl06.png
#          results/11_kaon_sf/dis_9x130_old_xl06.pdf
#          results/11_kaon_sf/dis_9x130_old_xl06_xl_t.png
#          results/11_kaon_sf/dis_9x130_old_xl06_xl_t.pdf
#          (appends its printout to results/11_kaon_sf/dis_9x130_old_xl06.txt)

# ===== kaon_kinematics.C: kin_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s40?.eicreconpr3116.edm4eic.root","results/11_kaon_sf/kin_9x130_old")' > results/11_kaon_sf/kin_9x130_old.txt
# creates: results/11_kaon_sf/kin_9x130_old.txt
#          results/11_kaon_sf/kin_9x130_old.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_old.root","results/11_kaon_sf/kin_9x130_old")' >> results/11_kaon_sf/kin_9x130_old.txt
# creates: results/11_kaon_sf/kin_9x130_old.png
#          results/11_kaon_sf/kin_9x130_old.pdf
#          results/11_kaon_sf/kin_9x130_old_xK.png
#          results/11_kaon_sf/kin_9x130_old_xK.pdf
#          (appends its printout to results/11_kaon_sf/kin_9x130_old.txt)

# ===== lambda_dis.C: dis_9x130_old_xl06_10k (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s403.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s404.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s405.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s406.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s407.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s408.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s409.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s410.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s411.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s412.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s413.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s414.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s415.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s416.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s417.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s418.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s419.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s420.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s421.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s422.eicreconmain1125.edm4eic.root,","results/11_kaon_sf/dis_9x130_old_xl06_10k",3,2.5,0.6)' > results/11_kaon_sf/dis_9x130_old_xl06_10k.txt
# creates: results/11_kaon_sf/dis_9x130_old_xl06_10k.txt
#          results/11_kaon_sf/dis_9x130_old_xl06_10k.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/11_kaon_sf/dis_9x130_old_xl06_10k.root","results/11_kaon_sf/dis_9x130_old_xl06_10k")' >> results/11_kaon_sf/dis_9x130_old_xl06_10k.txt
# creates: results/11_kaon_sf/dis_9x130_old_xl06_10k.png
#          results/11_kaon_sf/dis_9x130_old_xl06_10k.pdf
#          results/11_kaon_sf/dis_9x130_old_xl06_10k_xl_t.png
#          results/11_kaon_sf/dis_9x130_old_xl06_10k_xl_t.pdf
#          (appends its printout to results/11_kaon_sf/dis_9x130_old_xl06_10k.txt)

# ===== kaon_kinematics.C: kin_9x130_old_10k (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s403.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s404.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s405.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s406.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s407.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s408.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s409.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s410.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s411.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s412.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s413.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s414.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s415.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s416.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s417.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s418.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s419.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s420.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s421.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s422.eicreconmain1125.edm4eic.root,","results/11_kaon_sf/kin_9x130_old_10k")' > results/11_kaon_sf/kin_9x130_old_10k.txt
# creates: results/11_kaon_sf/kin_9x130_old_10k.txt
#          results/11_kaon_sf/kin_9x130_old_10k.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_old_10k.root","results/11_kaon_sf/kin_9x130_old_10k")' >> results/11_kaon_sf/kin_9x130_old_10k.txt
# creates: results/11_kaon_sf/kin_9x130_old_10k.png
#          results/11_kaon_sf/kin_9x130_old_10k.pdf
#          results/11_kaon_sf/kin_9x130_old_10k_xK.png
#          results/11_kaon_sf/kin_9x130_old_10k_xK.pdf
#          (appends its printout to results/11_kaon_sf/kin_9x130_old_10k.txt)

# ===== lambda_dis.C: dis_9x130_old_xl06_20k (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/dis_9x130_old_xl06_20k",3,2.5,0.6)' > results/11_kaon_sf/dis_9x130_old_xl06_20k.txt
# creates: results/11_kaon_sf/dis_9x130_old_xl06_20k.txt
#          results/11_kaon_sf/dis_9x130_old_xl06_20k.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/11_kaon_sf/dis_9x130_old_xl06_20k.root","results/11_kaon_sf/dis_9x130_old_xl06_20k")' >> results/11_kaon_sf/dis_9x130_old_xl06_20k.txt
# creates: results/11_kaon_sf/dis_9x130_old_xl06_20k.png
#          results/11_kaon_sf/dis_9x130_old_xl06_20k.pdf
#          results/11_kaon_sf/dis_9x130_old_xl06_20k_xl_t.png
#          results/11_kaon_sf/dis_9x130_old_xl06_20k_xl_t.pdf
#          (appends its printout to results/11_kaon_sf/dis_9x130_old_xl06_20k.txt)

# ===== kaon_kinematics.C: kin_9x130_old_20k (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/kin_9x130_old_20k")' > results/11_kaon_sf/kin_9x130_old_20k.txt
# creates: results/11_kaon_sf/kin_9x130_old_20k.txt
#          results/11_kaon_sf/kin_9x130_old_20k.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_old_20k.root","results/11_kaon_sf/kin_9x130_old_20k")' >> results/11_kaon_sf/kin_9x130_old_20k.txt
# creates: results/11_kaon_sf/kin_9x130_old_20k.png
#          results/11_kaon_sf/kin_9x130_old_20k.pdf
#          results/11_kaon_sf/kin_9x130_old_20k_xK.png
#          results/11_kaon_sf/kin_9x130_old_20k_xK.pdf
#          (appends its printout to results/11_kaon_sf/kin_9x130_old_20k.txt)

# ===== kaon_sensitivity.C: sens_9x130_old_10k (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s403.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s404.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s405.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s406.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s407.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s408.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s409.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s410.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s411.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s412.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s413.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s414.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s415.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s416.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s417.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s418.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s419.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s420.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s421.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s422.eicreconmain1125.edm4eic.root,","results/11_kaon_sf/sens_9x130_old_10k",152781,482.8)' > results/11_kaon_sf/sens_9x130_old_10k.txt
# creates: results/11_kaon_sf/sens_9x130_old_10k.txt
#          results/11_kaon_sf/sens_9x130_old_10k.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/11_kaon_sf/sens_9x130_old_10k.root","results/11_kaon_sf/sens_9x130_old_10k")' >> results/11_kaon_sf/sens_9x130_old_10k.txt
# creates: results/11_kaon_sf/sens_9x130_old_10k.png
#          results/11_kaon_sf/sens_9x130_old_10k.pdf
#          (appends its printout to results/11_kaon_sf/sens_9x130_old_10k.txt)

# ===== kaon_sensitivity.C: sens_9x130_old_20k (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/sens_9x130_old_20k",307297,482.8)' > results/11_kaon_sf/sens_9x130_old_20k.txt
# creates: results/11_kaon_sf/sens_9x130_old_20k.txt
#          results/11_kaon_sf/sens_9x130_old_20k.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/11_kaon_sf/sens_9x130_old_20k.root","results/11_kaon_sf/sens_9x130_old_20k")' >> results/11_kaon_sf/sens_9x130_old_20k.txt
# creates: results/11_kaon_sf/sens_9x130_old_20k.png
#          results/11_kaon_sf/sens_9x130_old_20k.pdf
#          (appends its printout to results/11_kaon_sf/sens_9x130_old_20k.txt)

# ===== kaon_kinematics.C: kin_9x130_old_20k_recoe (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/kin_9x130_old_20k_recoe",0.6,2.5,0.010,0.05,0.01,"reco")' > results/11_kaon_sf/kin_9x130_old_20k_recoe.txt
# creates: results/11_kaon_sf/kin_9x130_old_20k_recoe.txt
#          results/11_kaon_sf/kin_9x130_old_20k_recoe.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_old_20k_recoe.root","results/11_kaon_sf/kin_9x130_old_20k_recoe")' >> results/11_kaon_sf/kin_9x130_old_20k_recoe.txt
# creates: results/11_kaon_sf/kin_9x130_old_20k_recoe.png
#          results/11_kaon_sf/kin_9x130_old_20k_recoe.pdf
#          results/11_kaon_sf/kin_9x130_old_20k_recoe_xK.png
#          results/11_kaon_sf/kin_9x130_old_20k_recoe_xK.pdf
#          (appends its printout to results/11_kaon_sf/kin_9x130_old_20k_recoe.txt)

# ===== kaon_sensitivity.C: sens_9x130_old_20k_recoe (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/sens_9x130_old_20k_recoe",307297,482.8,10,0.6,0.01,0.95,0.05,0.010,2.5,"reco")' > results/11_kaon_sf/sens_9x130_old_20k_recoe.txt
# creates: results/11_kaon_sf/sens_9x130_old_20k_recoe.txt
#          results/11_kaon_sf/sens_9x130_old_20k_recoe.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/11_kaon_sf/sens_9x130_old_20k_recoe.root","results/11_kaon_sf/sens_9x130_old_20k_recoe")' >> results/11_kaon_sf/sens_9x130_old_20k_recoe.txt
# creates: results/11_kaon_sf/sens_9x130_old_20k_recoe.png
#          results/11_kaon_sf/sens_9x130_old_20k_recoe.pdf
#          (appends its printout to results/11_kaon_sf/sens_9x130_old_20k_recoe.txt)

# ===== lambda_dis.C: dis_9x130_new_xl06 (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s40?.eicreconpr3116.edm4eic.root","results/11_kaon_sf/dis_9x130_new_xl06",3,2.5,0.6)' > results/11_kaon_sf/dis_9x130_new_xl06.txt
# creates: results/11_kaon_sf/dis_9x130_new_xl06.txt
#          results/11_kaon_sf/dis_9x130_new_xl06.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/11_kaon_sf/dis_9x130_new_xl06.root","results/11_kaon_sf/dis_9x130_new_xl06")' >> results/11_kaon_sf/dis_9x130_new_xl06.txt
# creates: results/11_kaon_sf/dis_9x130_new_xl06.png
#          results/11_kaon_sf/dis_9x130_new_xl06.pdf
#          results/11_kaon_sf/dis_9x130_new_xl06_xl_t.png
#          results/11_kaon_sf/dis_9x130_new_xl06_xl_t.pdf
#          (appends its printout to results/11_kaon_sf/dis_9x130_new_xl06.txt)

# ===== kaon_kinematics.C: kin_9x130_new (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s40?.eicreconpr3116.edm4eic.root","results/11_kaon_sf/kin_9x130_new")' > results/11_kaon_sf/kin_9x130_new.txt
# creates: results/11_kaon_sf/kin_9x130_new.txt
#          results/11_kaon_sf/kin_9x130_new.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_new.root","results/11_kaon_sf/kin_9x130_new")' >> results/11_kaon_sf/kin_9x130_new.txt
# creates: results/11_kaon_sf/kin_9x130_new.png
#          results/11_kaon_sf/kin_9x130_new.pdf
#          results/11_kaon_sf/kin_9x130_new_xK.png
#          results/11_kaon_sf/kin_9x130_new_xK.pdf
#          (appends its printout to results/11_kaon_sf/kin_9x130_new.txt)

# ===== lambda_dis.C: dis_9x130_new_xl06_10k (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s403.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s404.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s405.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s406.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s407.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s408.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s409.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s410.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s411.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s412.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s413.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s414.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s415.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s416.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s417.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s418.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s419.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s420.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s421.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s422.eicreconmain1125.edm4eic.root,","results/11_kaon_sf/dis_9x130_new_xl06_10k",3,2.5,0.6)' > results/11_kaon_sf/dis_9x130_new_xl06_10k.txt
# creates: results/11_kaon_sf/dis_9x130_new_xl06_10k.txt
#          results/11_kaon_sf/dis_9x130_new_xl06_10k.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/11_kaon_sf/dis_9x130_new_xl06_10k.root","results/11_kaon_sf/dis_9x130_new_xl06_10k")' >> results/11_kaon_sf/dis_9x130_new_xl06_10k.txt
# creates: results/11_kaon_sf/dis_9x130_new_xl06_10k.png
#          results/11_kaon_sf/dis_9x130_new_xl06_10k.pdf
#          results/11_kaon_sf/dis_9x130_new_xl06_10k_xl_t.png
#          results/11_kaon_sf/dis_9x130_new_xl06_10k_xl_t.pdf
#          (appends its printout to results/11_kaon_sf/dis_9x130_new_xl06_10k.txt)

# ===== kaon_kinematics.C: kin_9x130_new_10k (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s403.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s404.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s405.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s406.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s407.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s408.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s409.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s410.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s411.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s412.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s413.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s414.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s415.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s416.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s417.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s418.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s419.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s420.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s421.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s422.eicreconmain1125.edm4eic.root,","results/11_kaon_sf/kin_9x130_new_10k")' > results/11_kaon_sf/kin_9x130_new_10k.txt
# creates: results/11_kaon_sf/kin_9x130_new_10k.txt
#          results/11_kaon_sf/kin_9x130_new_10k.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_new_10k.root","results/11_kaon_sf/kin_9x130_new_10k")' >> results/11_kaon_sf/kin_9x130_new_10k.txt
# creates: results/11_kaon_sf/kin_9x130_new_10k.png
#          results/11_kaon_sf/kin_9x130_new_10k.pdf
#          results/11_kaon_sf/kin_9x130_new_10k_xK.png
#          results/11_kaon_sf/kin_9x130_new_10k_xK.pdf
#          (appends its printout to results/11_kaon_sf/kin_9x130_new_10k.txt)

# ===== lambda_dis.C: dis_9x130_new_xl06_20k (fill, then plot) =====
root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/dis_9x130_new_xl06_20k",3,2.5,0.6)' > results/11_kaon_sf/dis_9x130_new_xl06_20k.txt
# creates: results/11_kaon_sf/dis_9x130_new_xl06_20k.txt
#          results/11_kaon_sf/dis_9x130_new_xl06_20k.root

root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/11_kaon_sf/dis_9x130_new_xl06_20k.root","results/11_kaon_sf/dis_9x130_new_xl06_20k")' >> results/11_kaon_sf/dis_9x130_new_xl06_20k.txt
# creates: results/11_kaon_sf/dis_9x130_new_xl06_20k.png
#          results/11_kaon_sf/dis_9x130_new_xl06_20k.pdf
#          results/11_kaon_sf/dis_9x130_new_xl06_20k_xl_t.png
#          results/11_kaon_sf/dis_9x130_new_xl06_20k_xl_t.pdf
#          (appends its printout to results/11_kaon_sf/dis_9x130_new_xl06_20k.txt)

# ===== kaon_kinematics.C: kin_9x130_new_20k (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/kin_9x130_new_20k")' > results/11_kaon_sf/kin_9x130_new_20k.txt
# creates: results/11_kaon_sf/kin_9x130_new_20k.txt
#          results/11_kaon_sf/kin_9x130_new_20k.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_new_20k.root","results/11_kaon_sf/kin_9x130_new_20k")' >> results/11_kaon_sf/kin_9x130_new_20k.txt
# creates: results/11_kaon_sf/kin_9x130_new_20k.png
#          results/11_kaon_sf/kin_9x130_new_20k.pdf
#          results/11_kaon_sf/kin_9x130_new_20k_xK.png
#          results/11_kaon_sf/kin_9x130_new_20k_xK.pdf
#          (appends its printout to results/11_kaon_sf/kin_9x130_new_20k.txt)

# ===== kaon_sensitivity.C: sens_9x130_new_10k (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s403.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s404.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s405.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s406.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s407.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s408.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s409.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s410.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s411.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s412.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s413.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s414.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s415.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s416.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s417.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s418.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s419.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s420.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s421.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s422.eicreconmain1125.edm4eic.root,","results/11_kaon_sf/sens_9x130_new_10k",152781,482.8)' > results/11_kaon_sf/sens_9x130_new_10k.txt
# creates: results/11_kaon_sf/sens_9x130_new_10k.txt
#          results/11_kaon_sf/sens_9x130_new_10k.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/11_kaon_sf/sens_9x130_new_10k.root","results/11_kaon_sf/sens_9x130_new_10k")' >> results/11_kaon_sf/sens_9x130_new_10k.txt
# creates: results/11_kaon_sf/sens_9x130_new_10k.png
#          results/11_kaon_sf/sens_9x130_new_10k.pdf
#          (appends its printout to results/11_kaon_sf/sens_9x130_new_10k.txt)

# ===== kaon_sensitivity.C: sens_9x130_new_20k (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/sens_9x130_new_20k",307297,482.8)' > results/11_kaon_sf/sens_9x130_new_20k.txt
# creates: results/11_kaon_sf/sens_9x130_new_20k.txt
#          results/11_kaon_sf/sens_9x130_new_20k.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/11_kaon_sf/sens_9x130_new_20k.root","results/11_kaon_sf/sens_9x130_new_20k")' >> results/11_kaon_sf/sens_9x130_new_20k.txt
# creates: results/11_kaon_sf/sens_9x130_new_20k.png
#          results/11_kaon_sf/sens_9x130_new_20k.pdf
#          (appends its printout to results/11_kaon_sf/sens_9x130_new_20k.txt)

# ===== kaon_kinematics.C: kin_9x130_new_20k_recoe (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/kin_9x130_new_20k_recoe",0.6,2.5,0.010,0.05,0.01,"reco")' > results/11_kaon_sf/kin_9x130_new_20k_recoe.txt
# creates: results/11_kaon_sf/kin_9x130_new_20k_recoe.txt
#          results/11_kaon_sf/kin_9x130_new_20k_recoe.root

root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_new_20k_recoe.root","results/11_kaon_sf/kin_9x130_new_20k_recoe")' >> results/11_kaon_sf/kin_9x130_new_20k_recoe.txt
# creates: results/11_kaon_sf/kin_9x130_new_20k_recoe.png
#          results/11_kaon_sf/kin_9x130_new_20k_recoe.pdf
#          results/11_kaon_sf/kin_9x130_new_20k_recoe_xK.png
#          results/11_kaon_sf/kin_9x130_new_20k_recoe_xK.pdf
#          (appends its printout to results/11_kaon_sf/kin_9x130_new_20k_recoe.txt)

# ===== kaon_sensitivity.C: sens_9x130_new_20k_recoe (fill, then plot) =====
root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_new_s4??.eicreconmain1125.edm4eic.root","results/11_kaon_sf/sens_9x130_new_20k_recoe",307297,482.8,10,0.6,0.01,0.95,0.05,0.010,2.5,"reco")' > results/11_kaon_sf/sens_9x130_new_20k_recoe.txt
# creates: results/11_kaon_sf/sens_9x130_new_20k_recoe.txt
#          results/11_kaon_sf/sens_9x130_new_20k_recoe.root

root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","results/11_kaon_sf/sens_9x130_new_20k_recoe.root","results/11_kaon_sf/sens_9x130_new_20k_recoe")' >> results/11_kaon_sf/sens_9x130_new_20k_recoe.txt
# creates: results/11_kaon_sf/sens_9x130_new_20k_recoe.png
#          results/11_kaon_sf/sens_9x130_new_20k_recoe.pdf
#          (appends its printout to results/11_kaon_sf/sens_9x130_new_20k_recoe.txt)

# ===== electron_id.C: electron_id_9x130_old (fill, then plot) =====
root -l -b -q 'macros/kaon/electron_id.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s403.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s404.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s405.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s406.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s407.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s408.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s409.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s410.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s411.eicreconmain1125.edm4eic.root,/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s412.eicreconmain1125.edm4eic.root,","results/11_kaon_sf/electron_id_9x130_old")' > results/11_kaon_sf/electron_id_9x130_old.txt
# creates: results/11_kaon_sf/electron_id_9x130_old.txt
#          results/11_kaon_sf/electron_id_9x130_old.root

root -l -b -q 'macros/kaon/electron_id.C+("plot","results/11_kaon_sf/electron_id_9x130_old.root","results/11_kaon_sf/electron_id_9x130_old")' >> results/11_kaon_sf/electron_id_9x130_old.txt
# creates: results/11_kaon_sf/electron_id_9x130_old.png
#          results/11_kaon_sf/electron_id_9x130_old.pdf
#          (appends its printout to results/11_kaon_sf/electron_id_9x130_old.txt)

