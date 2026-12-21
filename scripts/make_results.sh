#!/bin/bash
# make_results.sh
#
# Runs all analysis macros on the samples in $EIC_DATA and writes every plot (png) and printout (txt) into
# results/. Runs OUTSIDE eic-shell, with ROOT from LCG.
#
# Usage
#   scripts/make_results.sh            # everything (~15 min, mostly reading from EOS)
#   scripts/make_results.sh 04 06      # only results/04_* and results/06_*
# Arguments
#   section numbers (first two characters are compared); none = all sections
#
# Samples (see README.md)
#   $EIC_DATA/lambda_100ev/    lambda_{old,new}_s42.*        first 100-event samples
#   $EIC_DATA/lambda_1000ev/   lambda_{old,new}_s10{1,2}.*   2 x 500 events per geometry
#                              (.eicreconpr3116.: EICrecon#3116, hit seeding; results/07)
#   $EIC_DATA/lambda_100to275/ lambda_{old,new}_s20{1,2}.*   100-275 GeV, 2 x 500 events (results/08)
#   $EIC_DATA/lambda_dis/     dis_lambda_{old,new}_s30{1,2}.* Lambda-tagged DIS 18x275, 2 x 500 events (results/09)
#   $EIC_DATA/lambda_dis_9x130/ dis_lambda_9x130_{old,new}_s40{1,2}.* same at 9x130 (results/09)
#   $EIC_DATA/campaign/sidis_9x130/ 100 files of the campaign 26.07.3 SIDIS 9x130 RECO (results/09)
#   $EIC_DATA/geantino/        geantino_{old,new}_5000.*
#   $EIC_TOP/b0geo/           B0 tracker xml of both epic commits, from GitHub (results/10)
# Geometry labels: old = epic 43f427e (before eic/epic#1194), new = epic main ec774d8 (with it).
#
# Sections (in the order they run): 01 first look, 02 geometric acceptance, 03 daughter acceptance,
# 04 tracking efficiency, 05 acceptance x efficiency, 06 mass, 07 hit seeding, 08 momentum, 09 DIS,
# 11 kaon structure function, 12 Sullivan signal model, 11b electron finding, 10 B0 geometry.
# In each section R is its results folder.
REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source "$REPO/scripts/env.sh"
source "$EIC_ROOT_SETUP" > /dev/null 2>&1
cd "$EIC_REPO"
LAMBDA_100EV=$EIC_DATA/lambda_100ev
LAMBDA_1000EV=$EIC_DATA/lambda_1000ev
GEANTINO=$EIC_DATA/geantino
DIS_9X130=$EIC_DATA/lambda_dis_9x130

# ===== Functions =====
# want <section>: true if the section was asked for (or no sections were given)
want() {
  [ $# -eq 0 ] || [ -z "$ONLY" ] || [[ " $ONLY " == *" ${1:0:2} "* ]]
}
ONLY="$*"

# run <macro> <output base (also the .txt)> <args...>: compiled macro, printout to <output>.txt
# (the first argument is quoted as a string, the others are passed as they are)
run() {
  local macro=$1
  local out=$2
  shift 2
  local args="\"$1\""
  shift
  for a in "$@"; do
    args+=",$a"
  done
  mkdir -p "$(dirname "$out")"
  echo "== $out"
  root -l -b -q "$macro+($args)" 2>&1 \
    | grep -vE "no dictionary for class|^Processing|ACLiC|^Info in <TCanvas|TNetXNGFile|SetEntryBase|SetLocalEntry|^$" \
    > "$out.txt"
  tail -n +1 "$out.txt" | head -40
}

# precompile <macro ...>: compile the macros once (ACLiC), so that several runs can then start in parallel without
# compiling the same library at the same time
precompile() {
  for macro in "$@"; do
    root -l -b -q -e "gROOT->ProcessLine(\".L $macro+\")" > /dev/null 2>&1
  done
}

# x_K u_v^K band (kaon_pdf_band.C): kaon_sensitivity.C with the x_K bins of the meson-structure group's projections
# (github.com/JeffersonLab/meson-structure, kaon-lambda/config.py) and all Q2 in one bin
PDFBAND_XK='"0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1"'
PDFBAND_Q2='"1,500"'

# pdfband <dir> <tag>: x_K u_v^K plots from <dir>/sens_pdfbins_<tag>_{old,new}_eme_{truth,reco}.txt
# (kaon_pdf_band.C writes its own .txt, so it is not run through run())
pdfband() {
  local dir=$1
  local tag=$2
  for e in truth reco; do
    local label="true scattered e^{-}"
    [ "$e" = reco ] && label="reconstructed scattered e^{-}"
    local out=$dir/pdfband_${tag}_eme_$e
    echo "== $out"
    root -l -b -q "macros/kaon/kaon_pdf_band.C+(\"$dir/sens_pdfbins_${tag}_old_eme_$e.txt\",\"$dir/sens_pdfbins_${tag}_new_eme_$e.txt\",\"$out\",\"$label\")" \
      > /dev/null 2>&1
    cat "$out.txt"
  done
}

# ngen <seed...>: number of generated DIS events (GEN_SUMMARY) of the 9x130 Pythia samples with these seeds
ngen() {
  for s in "$@"; do
    grep -h GEN_SUMMARY "$DIS_9X130/logs/dis_lambda_9x130_s${s}_gen.log"
  done | awk '{g += $3} END {print g}'
}

# ===== 01 First look =====
if want 01; then
  R=results/01_first_look
  for g in old new; do
    run macros/exploration/b0_hit_origins.C $R/b0_hit_origins_$g "$LAMBDA_100EV/lambda_${g}_s42.edm4hep.root"
  done
  run macros/exploration/compare_tracks.C $R/tracks_containerreco_old_vs_new \
      "$LAMBDA_100EV/lambda_old_s42.containerreco.edm4eic.root" \
      "\"$LAMBDA_100EV/lambda_new_s42.containerreco.edm4eic.root\"" '"TrackerTruthSeeds"' '"TrackerTruthSeeds"'
  for g in old new; do
    run macros/exploration/compare_tracks.C $R/tracks_${g}_containerreco_vs_eicreconmain \
        "$LAMBDA_100EV/lambda_${g}_s42.containerreco.edm4eic.root" \
        "\"$LAMBDA_100EV/lambda_${g}_s42.eicreconmain.edm4eic.root\"" '"TrackerTruthSeeds"' '"B0TrackerTruthSeeds"'
  done
fi

# ===== 02 Geometric acceptance =====
if want 02; then
  for g in old new; do
    run macros/acceptance/b0_geometric_acceptance.C results/02_geometric_acceptance/geometric_acceptance_$g \
        "$GEANTINO/geantino_${g}_5000.edm4hep.root" '"results/02_geometric_acceptance/geometric_acceptance_'$g'"'
  done
fi

# ===== 03 Daughter acceptance =====
if want 03; then
  for g in old new; do
    run macros/acceptance/lambda_daughter_acceptance.C results/03_daughter_acceptance/daughter_acceptance_$g \
        "$LAMBDA_1000EV/lambda_${g}_s10?.edm4hep.root" '"results/03_daughter_acceptance/daughter_acceptance_'$g'"'
  done
fi

# ===== 04 Tracking efficiency, 05 acceptance x efficiency, 06 mass (10 keV and 5 keV B0 threshold) =====
for t in "" _5keV; do
  for g in old new; do
    f="$LAMBDA_1000EV/lambda_${g}_s10?.eicreconmain$t.edm4eic.root"
    tag=${g}${t:-_10keV}
    if want 04; then
      run macros/efficiency/lambda_tracking_efficiency.C results/04_tracking_efficiency/tracking_efficiency_$tag \
          "$f" '"results/04_tracking_efficiency/tracking_efficiency_'$tag'"'
    fi
    if want 05; then
      run macros/efficiency/lambda_acceptance_x_efficiency.C results/05_acceptance_x_efficiency/acceptance_x_efficiency_$tag \
          "$f" '"results/05_acceptance_x_efficiency/acceptance_x_efficiency_'$tag'"'
    fi
    if want 06; then
      run macros/mass/lambda_mass_reco.C results/06_mass/mass_reco_$tag "$f" '"results/06_mass/mass_reco_'$tag'"'
      run macros/mass/lambda_mass_notruth.C results/06_mass/mass_notruth_$tag "$f" '"results/06_mass/mass_notruth_'$tag'"'
      run macros/mass/lambda_ratio_truth.C results/06_mass/ratio_$tag "$f" '"results/06_mass/ratio_'$tag'"'
    fi
  done
done
if want 06; then
  for g in old new; do
    run macros/mass/lambda_mass_truth.C results/06_mass/mass_truth_$g \
        "$LAMBDA_1000EV/lambda_${g}_s10?.edm4hep.root" '"results/06_mass/mass_truth_'$g'"'
  done
fi

# ===== 07 Hit seeding =====
# Hit seeding of the B0 tracks (EICrecon#3116, built from its branch at 1ca147bc; 5 keV threshold by default).
# Truth and hit seeding come from the same files, i.e. the same events.
if want 07; then
  R=results/07_hit_seeding
  for g in old new; do
    f="$LAMBDA_1000EV/lambda_${g}_s10?.eicreconpr3116.edm4eic.root"
    for s in truth hit; do
      tag=${g}_$s
      run macros/efficiency/lambda_tracking_efficiency.C $R/tracking_efficiency_$tag "$f" "\"$R/tracking_efficiency_$tag\"" 3 "\"$s\""
      run macros/efficiency/lambda_acceptance_x_efficiency.C $R/acceptance_x_efficiency_$tag "$f" "\"$R/acceptance_x_efficiency_$tag\"" 3 "\"$s\""
      run macros/mass/lambda_mass_reco.C $R/mass_reco_$tag "$f" "\"$R/mass_reco_$tag\"" 0 "\"$s\""
      run macros/mass/lambda_mass_notruth.C $R/mass_notruth_$tag "$f" "\"$R/mass_notruth_$tag\"" 2.5 "\"$s\""
    done
    run macros/mass/lambda_mass_seeding_compare.C $R/mass_seeding_compare_$g "$f" "\"$R/mass_seeding_compare_$g\""
  done
fi

# ===== 08 Momentum =====
# Acceptance and efficiency vs Lambda momentum, 50-100 GeV (lambda_1000ev) + 100-275 GeV (lambda_100to275), both
# reconstructed with EICrecon#3116 (truth and hit seeding).
if want 08; then
  R=results/08_momentum
  for g in old new; do
    f="$LAMBDA_1000EV/lambda_${g}_s10?.eicreconpr3116.edm4eic.root,$EIC_DATA/lambda_100to275/lambda_${g}_s20?.eicreconpr3116.edm4eic.root"
    run macros/efficiency/lambda_vs_momentum.C $R/vs_momentum_$g "$f" "\"$R/vs_momentum_$g\""
  done
fi

# ===== 09 Lambda-tagged DIS =====
# Own production (Pythia8 NC DIS, Q2 > 1, events with a Lambda at < 25 mrad; scripts/production/dis_lambda_sample.sh)
# at 18x275 and 9x130, EICrecon#3116 (truth and hit seeding); and the ePIC campaign 26.07.3 SIDIS 9x130
# (pythia6-lhapdf ep, x 1e-3..1e-2, campaign reconstruction, campaign geometry; scripts/production/campaign_fetch.sh).
if want 09; then
  R=results/09_dis
  for g in old new; do
    run macros/dis/lambda_dis.C $R/dis_$g \
        "$EIC_DATA/lambda_dis/dis_lambda_${g}_s30?.eicreconpr3116.edm4eic.root" "\"$R/dis_$g\""
    run macros/dis/lambda_dis.C $R/dis_9x130_$g \
        "$DIS_9X130/dis_lambda_9x130_${g}_s40?.eicreconpr3116.edm4eic.root" "\"$R/dis_9x130_$g\""
  done
  run macros/dis/lambda_dis.C $R/campaign_sidis_9x130 \
      "$EIC_DATA/campaign/sidis_9x130/*.eicrecon.edm4eic.root" "\"$R/campaign_sidis_9x130\""
fi

# ===== 11 Kaon structure function =====
# Sullivan region: the 9x130 Lambda-tagged DIS samples of 09 with x_L > 0.6 on the B0-direction Lambdas and on the
# forward (+,-) pairs; also <out>_xl_t.png (x_L, |t|, resolutions);
# kin_*: DIS kinematics from the scattered electron and x_K (macros/kaon/kaon_kinematics.C).
if want 11; then
  R=results/11_kaon_sf
  for g in old new; do
    # --- 1. The 1000-event samples (seeds 401, 402)
    F2=$DIS_9X130/dis_lambda_9x130_${g}_s40?.eicreconpr3116.edm4eic.root
    run macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06 "$F2" "\"$R/dis_9x130_${g}_xl06\"" 3 2.5 0.6
    # DIS kinematics from the scattered electron (own invariants with the true beams) and x_K = x / (1 - x_L)
    run macros/kaon/kaon_kinematics.C $R/kin_9x130_$g "$F2" "\"$R/kin_9x130_$g\""

    # --- 2. 10 000 events (condor 2026-11-25: seeds 403-422, EICrecon main 1125 with #3116, pinned container)
    F10=$(for s in $(seq 403 422); do
      printf "%s," "$DIS_9X130/dis_lambda_9x130_${g}_s$s.eicreconmain1125.edm4eic.root"
    done)
    run macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06_10k "$F10" "\"$R/dis_9x130_${g}_xl06_10k\"" 3 2.5 0.6
    run macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_10k "$F10" "\"$R/kin_9x130_${g}_10k\""

    # --- 3. 20 000 events: + condor 2026-11-29 (seeds 423-442), same chain; s4?? = seeds 403-442
    F20="$DIS_9X130/dis_lambda_9x130_${g}_s4??.eicreconmain1125.edm4eic.root"
    run macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06_20k "$F20" "\"$R/dis_9x130_${g}_xl06_20k\"" 3 2.5 0.6
    run macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_20k "$F20" "\"$R/kin_9x130_${g}_20k\""

    # --- 4. Expected statistical precision (kaon_sensitivity.C)
    # normalization from the generator logs (all generated DIS events, Lambda filter included) and Pythia
    # sigma(Q2 > 1) = 482.8 nb at 9x130
    run macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_10k "$F10" "\"$R/sens_9x130_${g}_10k\"" \
        $(ngen $(seq 403 422)) 482.8
    if ls "$EIC_DATA"/lambda_dis_9x130/logs/dis_lambda_9x130_s442_gen.log > /dev/null 2>&1; then
      run macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_20k "$F20" "\"$R/sens_9x130_${g}_20k\"" \
          $(ngen $(seq 403 442)) 482.8
      # the same with the scattered electron found without truth (KaonKin.h PickElectron)
      run macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_20k_recoe "$F20" "\"$R/kin_9x130_${g}_20k_recoe\"" \
          0.6 2.5 0.010 0.05 0.01 "\"reco\""
      run macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_20k_recoe "$F20" "\"$R/sens_9x130_${g}_20k_recoe\"" \
          $(ngen $(seq 403 442)) 482.8 10 0.6 0.01 0.95 0.05 0.010 2.5 "\"reco\""
    fi
  done
fi

# ===== 12 Sullivan signal model =====
# (2026-11-30) eic_mesonsf_generator v1.0.0 + Sullivan reweighting (scripts/gen/msf_reweight.C), 10 000 events at
# 9x130 = 2.38941 nb (msf_9x130_s501..520, nightly 2026-11-27, RECO=container, RTAG=nightly1127).
# Lambda side, kinematics, expected precision with the electron method (no hadronic final state in this sample), the
# same for the Pythia 20k, S = Sullivan / B = Pythia (sens_combine.py), and the acceptance comparison (compare_acc.C).
if want 12; then
  R=results/12_kaon_sullivan
  for g in old new; do
    MSF="$EIC_DATA/msf_9x130/msf_9x130_${g}_s5??.eicreconnightly1127.edm4eic.root"
    PYTHIA="$DIS_9X130/dis_lambda_9x130_${g}_s4??.eicreconmain1125.edm4eic.root"
    # --- 1. Sullivan sample, and S/B against the Pythia 20k
    run macros/dis/lambda_dis.C $R/dis_msf_9x130_${g}_xl06 "$MSF" "\"$R/dis_msf_9x130_${g}_xl06\"" 3 2.5 0.6
    run macros/kaon/kaon_kinematics.C $R/kin_msf_9x130_$g "$MSF" "\"$R/kin_msf_9x130_$g\""
    for e in truth reco; do
      run macros/kaon/kaon_sensitivity.C $R/sens_msf_9x130_${g}_eme_$e "$MSF" "\"$R/sens_msf_9x130_${g}_eme_$e\"" \
          10000 2.38941 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      run macros/kaon/kaon_sensitivity.C $R/sens_pythia_9x130_${g}_20k_eme_$e "$PYTHIA" \
          "\"$R/sens_pythia_9x130_${g}_20k_eme_$e\"" 307297 482.8 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      python3 macros/kaon/sens_combine.py $R/sens_msf_9x130_${g}_eme_$e.txt $R/sens_pythia_9x130_${g}_20k_eme_$e.txt \
          $R/combine_9x130_${g}_eme_$e "($g B0, $e e$^-$, electron method)" > /dev/null
    done
    run macros/kaon/compare_acc.C $R/compare_acc_9x130_$g "$PYTHIA" "\"Pythia DIS (20k)\"" "\"$MSF\"" \
        "\"Sullivan (10k)\"" "\"$R/compare_acc_9x130_$g\"" "\"9#times130, $g B0\"" 0.6 130 0.6365 4.185

    # --- 2. The same Sullivan events through the afterburner (abconv --preset=ip6_ep_130x9 == 130x10;
    #        ddsim XBOOST=0): msf_9x130_ab
    MSF_AB="$EIC_DATA/msf_9x130_ab/msf_9x130_ab_${g}_s5??.eicreconnightly1127.edm4eic.root"
    run macros/dis/lambda_dis.C $R/dis_msfab_9x130_${g}_xl06 "$MSF_AB" "\"$R/dis_msfab_9x130_${g}_xl06\"" 3 2.5 0.6
    run macros/kaon/compare_ab.C $R/compare_ab_9x130_$g "$MSF" "\"Sullivan, no afterburner\"" "\"$MSF_AB\"" \
        "\"Sullivan, afterburner\"" "\"$R/compare_ab_9x130_$g\"" "\"9#times130, $g B0\""
    run macros/kaon/compare_acc.C $R/compare_acc_ab_9x130_$g "$MSF" "\"Sullivan, no afterburner\"" "\"$MSF_AB\"" \
        "\"Sullivan, afterburner\"" "\"$R/compare_acc_ab_9x130_$g\"" "\"9#times130, $g B0\"" 0.6 130 4.185 4.185
    for e in truth reco; do
      run macros/kaon/kaon_sensitivity.C $R/sens_msfab_9x130_${g}_eme_$e "$MSF_AB" \
          "\"$R/sens_msfab_9x130_${g}_eme_$e\"" 10000 2.38941 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
    done
  done
fi

# ===== 13 Kaon structure function: the 111k Sullivan sample =====
# Step 9 (2026-12-09): 111 632 Sullivan events, generator filter 5-21 mrad and x_L > 0.55, sigma_F = 0.808447 nb
# (138.1 pb^-1), through the afterburner (msf_9x130_xl55_ab, reconstruction files only). Lambda side, kinematics,
# expected precision at 1 fb^-1 (the expected 9x130 luminosity; electron method, true and reconstructed electron),
# and a normalization check: in the region common
# to both filters (5.5-20 mrad, x_L > 0.6) the cross section must agree with the 10k afterburner sample (msf_9x130_ab).
if want 13; then
  R=results/13_kaon_sullivan_111k
  for g in old new; do
    MSF_AB="$EIC_DATA/msf_9x130_ab/msf_9x130_ab_${g}_s5??.eicreconnightly1127.edm4eic.root"
    MSF_111K="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_${g}_s???.eicreconnightly1127.edm4eic.root"
    run macros/dis/lambda_dis.C $R/dis_msf111k_9x130_${g}_xl06 "$MSF_111K" "\"$R/dis_msf111k_9x130_${g}_xl06\"" 3 2.5 0.6
    run macros/kaon/kaon_kinematics.C $R/kin_msf111k_9x130_$g "$MSF_111K" "\"$R/kin_msf111k_9x130_$g\""
    for e in truth reco; do
      run macros/kaon/kaon_sensitivity.C $R/sens_msf111k_9x130_${g}_eme_$e "$MSF_111K" \
          "\"$R/sens_msf111k_9x130_${g}_eme_$e\"" 111632 0.808447 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      # the same with the x_K bins of the x_K u_v^K band, Q2 summed (step 11, 2026-12-13)
      run macros/kaon/kaon_sensitivity.C $R/sens_pdfbins_msf111k_9x130_${g}_eme_$e "$MSF_111K" \
          "\"$R/sens_pdfbins_msf111k_9x130_${g}_eme_$e\"" 111632 0.808447 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" \
          "\"electron\"" $PDFBAND_XK $PDFBAND_Q2
    done
    # kinematics with the reconstructed electron (no truth), and the electron-finding study (20 files = 10,000 events),
    # as for the Pythia sample in section 11; the Sullivan sample has no hadronic system X (only the generator's K+), so
    # only the electron method is meaningful in these plots
    run macros/kaon/kaon_kinematics.C $R/kin_msf111k_9x130_${g}_recoe "$MSF_111K" "\"$R/kin_msf111k_9x130_${g}_recoe\"" \
        0.6 2.5 0.010 0.05 0.01 "\"reco\""
    F20=$(for s in $(seq 601 620); do
      printf "%s," "$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_${g}_s$s.eicreconnightly1127.edm4eic.root"
    done)
    run macros/kaon/electron_id.C $R/electron_id_msf111k_9x130_$g "$F20" "\"$R/electron_id_msf111k_9x130_$g\""
    run macros/kaon/compare_acc.C $R/compare_acc_10k_111k_9x130_$g "$MSF_AB" "\"Sullivan 10k, afterburner\"" \
        "\"$MSF_111K\"" "\"Sullivan 111k, afterburner\"" "\"$R/compare_acc_10k_111k_9x130_$g\"" "\"9#times130, $g B0\"" \
        0.6 130 4.185 138.082
  done
  # x_K u_v^K with the DSE-SCI / DSE-CSM curves and the projected 1 fb^-1 band (step 11)
  pdfband $R msf111k_9x130

  # --- Plots for the talk (2026-12-11 to 2026-12-14). Fill steps write .root files, plot steps only read them.
  F_OLD="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root"
  F_NEW="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root"
  precompile macros/kaon/b0_angle_mass.C macros/kaon/sens_slide_plot.C macros/kaon/lambda_true_kin.C
  # Lambda angle distribution with the old / new B0 acceptance vs angle, and the normalized mass peaks with a Gaussian
  # sigma (b0_angle_mass.C): fill old and new in parallel, then plot
  run macros/kaon/b0_angle_mass.C $R/angle_mass_msf111k_9x130_old_fill "fill" "\"$F_OLD\"" \
      "\"$R/angle_mass_msf111k_9x130_old\"" "\"old B0\"" &
  run macros/kaon/b0_angle_mass.C $R/angle_mass_msf111k_9x130_new_fill "fill" "\"$F_NEW\"" \
      "\"$R/angle_mass_msf111k_9x130_new\"" "\"new B0\"" &
  wait
  run macros/kaon/b0_angle_mass.C $R/angle_mass_msf111k_9x130 "plot" \
      "\"$R/angle_mass_msf111k_9x130_old.root,$R/angle_mass_msf111k_9x130_new.root\"" \
      "\"$R/angle_mass_msf111k_9x130\"" "\"Sullivan 111k, 9#times130, afterburner\""
  # slide version of the per-bin precision plot (reconstructed electron, 1 fb^-1 only, open markers for bins with
  # < 20 simulated signal events): plot step only, from the sens_msf111k_*.root files written above
  for g in old new; do
    echo "== $R/sens_slide_msf111k_9x130_${g}_eme_reco"
    root -l -b -q "macros/kaon/sens_slide_plot.C+(\"$R/sens_msf111k_9x130_${g}_eme_reco\",\"$R/sens_slide_msf111k_9x130_${g}_eme_reco\",\"$g B0, reco e^{-}, 1 fb^{-1}\")" \
      > /dev/null 2>&1
  done
  # true Lambda angle and momentum vs the Lambda-gun ranges (lambda_true_kin.C; truth only, so one geometry is enough):
  # 4 fills in parallel (every 4th file), then the plot
  FILES=($F_OLD)
  CHUNKS=""
  for c in 0 1 2 3; do
    LIST=$(for ((i = c; i < ${#FILES[@]}; i += 4)); do printf "%s," "${FILES[$i]}"; done)
    run macros/kaon/lambda_true_kin.C $R/lambda_true_kin_msf111k_9x130_part$c "fill" "\"$LIST\"" \
        "\"$R/lambda_true_kin_msf111k_9x130_part$c\"" "\"\"" &
    CHUNKS+="$R/lambda_true_kin_msf111k_9x130_part$c.root,"
  done
  wait
  run macros/kaon/lambda_true_kin.C $R/lambda_true_kin_msf111k_9x130 "plot" "\"$CHUNKS\"" \
      "\"$R/lambda_true_kin_msf111k_9x130\"" "\"Sullivan 9#times130 (111,632 events)\""
fi

# ===== 14 Kaon structure function: the combined Sullivan sample =====
# The 111k sample (msf_9x130_xl55_ab, 2026-12-09) plus the second production (msf_9x130_xl55_2_ab, 2026-12-13: same
# generator filter and the same fixed wmax = 1, so all events are equivalent and simply add up; slimmed output). Uses the
# reconstruction files that exist when it runs: the normalization is computed from them, per geometry,
#   L = 111,632 / sigma_F(111k) + N_new / sigma_F(new),  nGen = 111,632 + N_new,  sigma_eff = nGen / L,
# with N_new = generated events in the new files present (from their HepMC files) and sigma_F from the _gen.txt summaries.
# Same macros and arguments as section 13 (1 fb^-1). The runs of one geometry go in parallel (reading the 111k files,
# ~140 GB per run, takes ~25 min).
if want 14; then
  R=results/14_kaon_sullivan_combined
  mkdir -p $R
  precompile macros/dis/lambda_dis.C macros/kaon/kaon_kinematics.C macros/kaon/kaon_sensitivity.C
  SIGMA_111K=0.808447
  SIGMA_NEW=$(awk '/^MSF_COMBINED/{print $3}' "$EIC_DATA/msf_9x130_xl55_2/gen/msf_9x130_xl55_2_gen.txt")
  for g in old new; do
    MSF_111K="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_${g}_s???.eicreconnightly1127.edm4eic.root"
    MSF_NEW="$EIC_DATA/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_${g}_s*.eicreconnightly1127.edm4eic.root"
    N_NEW=0
    for f in $MSF_NEW; do
      [ -f "$f" ] || continue
      seed=${f##*_s}
      seed=${seed%%.*}
      N_NEW=$((N_NEW + $(grep -c "^E " "$EIC_DATA/msf_9x130_xl55_2_ab/gen/msf_9x130_xl55_2_ab_s$seed.hepmc")))
    done
    read NGEN SIGMA_EFF LUMI_PB < <(python3 -c "
n1, s1, n2, s2 = 111632, $SIGMA_111K, $N_NEW, ${SIGMA_NEW:-1}
lumi = n1 / s1 + (n2 / s2 if n2 else 0)       # nb^-1
print(n1 + n2, (n1 + n2) / lumi, lumi / 1e3)")
    echo "== $R normalization ($g B0): new events $N_NEW, nGen $NGEN, sigma_eff $SIGMA_EFF nb, L_MC $LUMI_PB pb^-1" \
        | tee $R/normalization_9x130_$g.txt
    FILES="$MSF_111K,$MSF_NEW"
    run macros/dis/lambda_dis.C $R/dis_msfall_9x130_${g}_xl06 "$FILES" "\"$R/dis_msfall_9x130_${g}_xl06\"" 3 2.5 0.6 &
    for e in truth reco; do
      run macros/kaon/kaon_kinematics.C $R/kin_msfall_9x130_${g}_$e "$FILES" "\"$R/kin_msfall_9x130_${g}_$e\"" \
          0.6 2.5 0.010 0.05 0.01 "\"$e\"" &
      run macros/kaon/kaon_sensitivity.C $R/sens_msfall_9x130_${g}_eme_$e "$FILES" \
          "\"$R/sens_msfall_9x130_${g}_eme_$e\"" $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\"" &
      run macros/kaon/kaon_sensitivity.C $R/sens_pdfbins_msfall_9x130_${g}_eme_$e "$FILES" \
          "\"$R/sens_pdfbins_msfall_9x130_${g}_eme_$e\"" $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" \
          "\"electron\"" $PDFBAND_XK $PDFBAND_Q2 &
    done
    wait
  done
  pdfband $R msfall_9x130
fi

# ===== 11b Scattered-electron finding =====
# Without truth: efficiency and choice vs truth (5000 events, old B0)
if want 11; then
  F5=$(for s in $(seq 403 412); do
    printf "%s," "$DIS_9X130/dis_lambda_9x130_old_s$s.eicreconmain1125.edm4eic.root"
  done)
  run macros/kaon/electron_id.C results/11_kaon_sf/electron_id_9x130_old "$F5" \
      "\"results/11_kaon_sf/electron_id_9x130_old\""
fi

# ===== 10 B0 geometry =====
# Old vs new: sensitive area per station and straight-line coverage maps, from the B0 tracker xml of both epic
# commits (downloaded from GitHub into $EIC_TOP/b0geo, see notes/SUMMARY.md, Reproducing);
# writes b0_coverage_maps{,_beamline}.png (the second with the beam pipe, electron quadrupole and B0 magnet bore)
if want 10; then
  R=results/10_b0_geometry
  mkdir -p $R
  echo "== $R/b0_coverage_maps"
  python3 scripts/geometry/b0area.py "$EIC_TOP/b0geo" $R/b0_coverage_maps.png > $R/b0_coverage_maps.txt
fi
