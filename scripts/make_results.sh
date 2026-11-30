#!/bin/bash
# make_results.sh: run all analysis macros on the samples in $EIC_DATA and write every plot
# (png) and printout (txt) into results/. Runs OUTSIDE eic-shell, with ROOT from LCG.
#   scripts/make_results.sh            # everything (~15 min, mostly reading from EOS)
#   scripts/make_results.sh 04 06      # only results/04_* and results/06_*
# Samples (see README.md):
#   $EIC_DATA/lambda_100ev/    lambda_{old,new}_s42.*        first 100-event samples
#   $EIC_DATA/lambda_1000ev/   lambda_{old,new}_s10{1,2}.*   2 x 500 events per geometry
#                              (.eicreconpr3116.: EICrecon#3116, hit seeding; results/07)
#   $EIC_DATA/lambda_100to275/ lambda_{old,new}_s20{1,2}.*   100-275 GeV, 2 x 500 events (results/08)
#   $EIC_DATA/lambda_dis/     dis_lambda_{old,new}_s30{1,2}.* Lambda-tagged DIS 18x275, 2 x 500 events (results/09)
#   $EIC_DATA/lambda_dis_9x130/ dis_lambda_9x130_{old,new}_s40{1,2}.* same at 9x130 (results/09)
#   $EIC_DATA/campaign/sidis_9x130/ 100 files of the campaign 26.07.3 SIDIS 9x130 RECO (results/09)
#   $EIC_DATA/geantino/        geantino_{old,new}_5000.*
#   $EIC_TOP/b0geo/           B0 tracker xml of both epic commits, from GitHub (results/10)
H=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source "$H/scripts/env.sh"
source "$EIC_ROOT_SETUP" > /dev/null 2>&1
cd "$EIC_REPO"
S=$EIC_DATA/lambda_100ev; L=$EIC_DATA/lambda_1000ev; G=$EIC_DATA/geantino
want() { [ $# -eq 0 ] || [ -z "$ONLY" ] || [[ " $ONLY " == *" ${1:0:2} "* ]]; }
ONLY="$*"

# run <macro> <output base (also the .txt)> <args...>: compiled macro, printout to <output>.txt
run() {
  local macro=$1 out=$2; shift 2
  local args="\"$1\""; shift
  for a in "$@"; do args+=",$a"; done
  mkdir -p "$(dirname "$out")"
  echo "== $out"
  root -l -b -q "$macro+($args)" 2>&1 \
    | grep -vE "no dictionary for class|^Processing|ACLiC|^Info in <TCanvas|TNetXNGFile|SetEntryBase|SetLocalEntry|^$" \
    > "$out.txt"
  tail -n +1 "$out.txt" | head -40
}
# geometry labels: old = epic 43f427e (before eic/epic#1194), new = epic main ec774d8 (with it)

if want 01; then
  R=results/01_first_look
  for g in old new; do
    run macros/exploration/b0_hit_origins.C $R/b0_hit_origins_$g "$S/lambda_${g}_s42.edm4hep.root"
  done
  run macros/exploration/compare_tracks.C $R/tracks_containerreco_old_vs_new \
      "$S/lambda_old_s42.containerreco.edm4eic.root" "\"$S/lambda_new_s42.containerreco.edm4eic.root\"" '"TrackerTruthSeeds"' '"TrackerTruthSeeds"'
  for g in old new; do
    run macros/exploration/compare_tracks.C $R/tracks_${g}_containerreco_vs_eicreconmain \
        "$S/lambda_${g}_s42.containerreco.edm4eic.root" "\"$S/lambda_${g}_s42.eicreconmain.edm4eic.root\"" '"TrackerTruthSeeds"' '"B0TrackerTruthSeeds"'
  done
fi
if want 02; then
  for g in old new; do
    run macros/acceptance/b0_geometric_acceptance.C results/02_geometric_acceptance/geometric_acceptance_$g "$G/geantino_${g}_5000.edm4hep.root" '"results/02_geometric_acceptance/geometric_acceptance_'$g'"'
  done
fi
if want 03; then
  for g in old new; do
    run macros/acceptance/lambda_daughter_acceptance.C results/03_daughter_acceptance/daughter_acceptance_$g "$L/lambda_${g}_s10?.edm4hep.root" '"results/03_daughter_acceptance/daughter_acceptance_'$g'"'
  done
fi
for t in "" _5keV; do
  for g in old new; do
    f="$L/lambda_${g}_s10?.eicreconmain$t.edm4eic.root"; tag=${g}${t:-_10keV}
    want 04 && run macros/efficiency/lambda_tracking_efficiency.C results/04_tracking_efficiency/tracking_efficiency_$tag "$f" '"results/04_tracking_efficiency/tracking_efficiency_'$tag'"'
    want 05 && run macros/efficiency/lambda_acceptance_x_efficiency.C results/05_acceptance_x_efficiency/acceptance_x_efficiency_$tag "$f" '"results/05_acceptance_x_efficiency/acceptance_x_efficiency_'$tag'"'
    if want 06; then
      run macros/mass/lambda_mass_reco.C results/06_mass/mass_reco_$tag "$f" '"results/06_mass/mass_reco_'$tag'"'
      run macros/mass/lambda_mass_notruth.C results/06_mass/mass_notruth_$tag "$f" '"results/06_mass/mass_notruth_'$tag'"'
      run macros/mass/lambda_ratio_truth.C results/06_mass/ratio_$tag "$f" '"results/06_mass/ratio_'$tag'"'
    fi
  done
done
if want 06; then
  for g in old new; do
    run macros/mass/lambda_mass_truth.C results/06_mass/mass_truth_$g "$L/lambda_${g}_s10?.edm4hep.root" '"results/06_mass/mass_truth_'$g'"'
  done
fi
# 07: hit seeding of the B0 tracks (EICrecon#3116, built from its branch at 1ca147bc; 5 keV
# threshold by default). Truth and hit seeding come from the same files, i.e. the same events.
if want 07; then
  R=results/07_hit_seeding
  for g in old new; do
    f="$L/lambda_${g}_s10?.eicreconpr3116.edm4eic.root"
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
# 08: acceptance and efficiency vs Lambda momentum, 50-100 GeV (lambda_1000ev) + 100-275 GeV
# (lambda_100to275), both reconstructed with EICrecon#3116 (truth and hit seeding).
if want 08; then
  R=results/08_momentum
  for g in old new; do
    f="$L/lambda_${g}_s10?.eicreconpr3116.edm4eic.root,$EIC_DATA/lambda_100to275/lambda_${g}_s20?.eicreconpr3116.edm4eic.root"
    run macros/efficiency/lambda_vs_momentum.C $R/vs_momentum_$g "$f" "\"$R/vs_momentum_$g\""
  done
fi
# 09: Lambda-tagged DIS. Own production (Pythia8 NC DIS, Q2 > 1, events with a Lambda at < 25 mrad;
# scripts/production/dis_lambda_sample.sh) at 18x275 and 9x130, EICrecon#3116 (truth and hit seeding);
# and the ePIC campaign 26.07.3 SIDIS 9x130 (pythia6-lhapdf ep, x 1e-3..1e-2, campaign reconstruction,
# campaign geometry; scripts/production/campaign_fetch.sh).
if want 09; then
  R=results/09_dis
  for g in old new; do
    run macros/dis/lambda_dis.C $R/dis_$g "$EIC_DATA/lambda_dis/dis_lambda_${g}_s30?.eicreconpr3116.edm4eic.root" "\"$R/dis_$g\""
    run macros/dis/lambda_dis.C $R/dis_9x130_$g "$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_${g}_s40?.eicreconpr3116.edm4eic.root" "\"$R/dis_9x130_$g\""
  done
  run macros/dis/lambda_dis.C $R/campaign_sidis_9x130 "$EIC_DATA/campaign/sidis_9x130/*.eicrecon.edm4eic.root" "\"$R/campaign_sidis_9x130\""
fi

# 11: kaon structure function (Sullivan region): the 9x130 Lambda-tagged DIS samples of 09 with x_L > 0.6
# on the B0-direction Lambdas and on the forward (+,-) pairs; also <out>_xl_t.png (x_L, |t|, resolutions);
# kin_*: DIS kinematics from the scattered electron and x_K (macros/kaon/kaon_kinematics.C).
if want 11; then
  R=results/11_kaon_sf
  for g in old new; do
    run macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06 "$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_${g}_s40?.eicreconpr3116.edm4eic.root" "\"$R/dis_9x130_${g}_xl06\"" 3 2.5 0.6
    # DIS kinematics from the scattered electron (own invariants with the true beams) and x_K = x / (1 - x_L)
    run macros/kaon/kaon_kinematics.C $R/kin_9x130_$g "$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_${g}_s40?.eicreconpr3116.edm4eic.root" "\"$R/kin_9x130_$g\""
    # 10 000 events (condor 2026-11-25: seeds 403-422, EICrecon main 1125 with #3116, pinned container)
    F10=$(for s in $(seq 403 422); do printf "%s," "$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_${g}_s$s.eicreconmain1125.edm4eic.root"; done)
    run macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06_10k "$F10" "\"$R/dis_9x130_${g}_xl06_10k\"" 3 2.5 0.6
    run macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_10k "$F10" "\"$R/kin_9x130_${g}_10k\""
    # 20 000 events: + condor 2026-11-29 (seeds 423-442), same chain; s4?? = seeds 403-442
    F20="$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_${g}_s4??.eicreconmain1125.edm4eic.root"
    run macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06_20k "$F20" "\"$R/dis_9x130_${g}_xl06_20k\"" 3 2.5 0.6
    run macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_20k "$F20" "\"$R/kin_9x130_${g}_20k\""
    # expected statistical precision (kaon_sensitivity.C): normalization from the generator logs (all generated
    # DIS events, Lambda filter included) and Pythia sigma(Q2 > 1) = 482.8 nb at 9x130
    ngen() { for s in "$@"; do grep -h GEN_SUMMARY "$EIC_DATA/lambda_dis_9x130/logs/dis_lambda_9x130_s${s}_gen.log"; done | awk '{g += $3} END {print g}'; }
    run macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_10k "$F10" "\"$R/sens_9x130_${g}_10k\"" $(ngen $(seq 403 422)) 482.8
    if ls "$EIC_DATA"/lambda_dis_9x130/logs/dis_lambda_9x130_s442_gen.log > /dev/null 2>&1; then
      run macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_20k "$F20" "\"$R/sens_9x130_${g}_20k\"" $(ngen $(seq 403 442)) 482.8
      # the same with the scattered electron found without truth (KaonKin.h PickElectron)
      run macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_20k_recoe "$F20" "\"$R/kin_9x130_${g}_20k_recoe\"" 0.6 2.5 0.010 0.05 0.01 "\"reco\""
      run macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_20k_recoe "$F20" "\"$R/sens_9x130_${g}_20k_recoe\"" $(ngen $(seq 403 442)) 482.8 10 0.6 0.01 0.95 0.05 0.010 2.5 "\"reco\""
    fi
  done
fi

# 10: B0 geometry, old vs new: sensitive area per station and straight-line coverage maps, from the B0 tracker
# xml of both epic commits (downloaded from GitHub into $EIC_TOP/b0geo, see notes/claude_commands.md 2026-11-18);
# writes b0_coverage_maps{,_beamline}.png (the second with the beam pipe, electron quadrupole and B0 magnet bore)
# 12: Sullivan signal model (2026-11-30): eic_mesonsf_generator v1.0.0 + Sullivan reweighting (scripts/gen/msf_reweight.C),
# 10 000 events at 9x130 = 2.38941 nb (msf_9x130_s501..520, nightly 2026-11-27, RECO=container, RTAG=nightly1127).
# Lambda side, kinematics, expected precision with the electron method (no hadronic final state in this sample), the same
# for the Pythia 20k, S = Sullivan / B = Pythia (sens_combine.py), and the acceptance comparison (compare_acc.C).
if want 12; then
  R=results/12_kaon_sullivan
  for g in old new; do
    M="$EIC_DATA/msf_9x130/msf_9x130_${g}_s5??.eicreconnightly1127.edm4eic.root"
    P="$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_${g}_s4??.eicreconmain1125.edm4eic.root"
    run macros/dis/lambda_dis.C $R/dis_msf_9x130_${g}_xl06 "$M" "\"$R/dis_msf_9x130_${g}_xl06\"" 3 2.5 0.6
    run macros/kaon/kaon_kinematics.C $R/kin_msf_9x130_$g "$M" "\"$R/kin_msf_9x130_$g\""
    for e in truth reco; do
      run macros/kaon/kaon_sensitivity.C $R/sens_msf_9x130_${g}_eme_$e "$M" "\"$R/sens_msf_9x130_${g}_eme_$e\"" 10000 2.38941 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      run macros/kaon/kaon_sensitivity.C $R/sens_pythia_9x130_${g}_20k_eme_$e "$P" "\"$R/sens_pythia_9x130_${g}_20k_eme_$e\"" 307297 482.8 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      python3 macros/kaon/sens_combine.py $R/sens_msf_9x130_${g}_eme_$e.txt $R/sens_pythia_9x130_${g}_20k_eme_$e.txt $R/combine_9x130_${g}_eme_$e "($g B0, $e e$^-$, electron method)" > /dev/null
    done
    run macros/kaon/compare_acc.C $R/compare_acc_9x130_$g "$P" "\"Pythia DIS (20k)\"" "\"$M\"" "\"Sullivan (10k)\"" "\"$R/compare_acc_9x130_$g\"" "\"9#times130, $g B0\"" 0.6 130 0.6365 4.185
    # the same Sullivan events through the afterburner (abconv --preset=ip6_ep_130x9 == 130x10; ddsim XBOOST=0): msf_9x130_ab
    A="$EIC_DATA/msf_9x130_ab/msf_9x130_ab_${g}_s5??.eicreconnightly1127.edm4eic.root"
    run macros/dis/lambda_dis.C $R/dis_msfab_9x130_${g}_xl06 "$A" "\"$R/dis_msfab_9x130_${g}_xl06\"" 3 2.5 0.6
    run macros/kaon/compare_ab.C $R/compare_ab_9x130_$g "$M" "\"Sullivan, no afterburner\"" "\"$A\"" "\"Sullivan, afterburner\"" "\"$R/compare_ab_9x130_$g\"" "\"9#times130, $g B0\""
    run macros/kaon/compare_acc.C $R/compare_acc_ab_9x130_$g "$M" "\"Sullivan, no afterburner\"" "\"$A\"" "\"Sullivan, afterburner\"" "\"$R/compare_acc_ab_9x130_$g\"" "\"9#times130, $g B0\"" 0.6 130 4.185 4.185
    for e in truth reco; do
      run macros/kaon/kaon_sensitivity.C $R/sens_msfab_9x130_${g}_eme_$e "$A" "\"$R/sens_msfab_9x130_${g}_eme_$e\"" 10000 2.38941 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
    done
  done
fi

# 11b: scattered-electron finding without truth, efficiency and choice vs truth (5000 events, old B0)
if want 11; then
  F5=$(for s in $(seq 403 412); do printf "%s," "$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_old_s$s.eicreconmain1125.edm4eic.root"; done)
  run macros/kaon/electron_id.C results/11_kaon_sf/electron_id_9x130_old "$F5" "\"results/11_kaon_sf/electron_id_9x130_old\""
fi

if want 10; then
  R=results/10_b0_geometry
  mkdir -p $R
  echo "== $R/b0_coverage_maps"
  python3 scripts/geometry/b0area.py "$EIC_TOP/b0geo" $R/b0_coverage_maps.png > $R/b0_coverage_maps.txt
fi
