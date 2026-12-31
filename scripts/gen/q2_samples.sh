#!/bin/bash
# q2_samples.sh
#
# The Pythia8 samples of the Q2 / electron-acceptance study (results/19, 2026-12-31), 9x130, made with
# scripts/gen/gen_dis_q2.sh (scripts/gen/pythia8_dis_q2.cc) in eic-shell. Two kinds of events, joined at Q2 = 1 GeV^2:
#   dis    NC DIS, Q2 > 1 GeV^2, PhaseSpace:mHatMin = 0 and pTHatMinDiverge = 0.5 (Pythia's defaults cut y < Q2/16 and
#          Q2 (1 - y) > 1)
#   photo  photoproduction, Photon:Q2max = 1 GeV^2, W > 5 GeV, SoftQCD:all; only events with Q2 > 0.05 GeV^2 are kept
# Runs OUTSIDE eic-shell, on one lxplus node (the generation writes to its /tmp); the processes of a stage run in
# parallel (nice).
#
# Usage
#   scripts/gen/q2_samples.sh gen      # part A, generator level (no hadronization): trees only
#   scripts/gen/q2_samples.sh pilot    # part B pilot: 100 hadronized events per kind, HepMC3, afterburner
#   scripts/gen/q2_samples.sh full     # part B: 50,000 hadronized events per kind, 500-event HepMC3 files, afterburner
# Output ($EIC_DATA = /eos/user/g/gninio/eic)
#   gen:   $EIC_DATA/q2_9x130/gen/q2_dis_9x130_s501.root (1,000,000 events),
#          $EIC_DATA/q2_9x130/gen/q2_photo_9x130_s60{1..8}.root (8 x 125,000 kept events)
#   pilot: $EIC_DATA/q2{dis,photo}_9x130_ab/gen/q2{dis,photo}_9x130_ab_s{700,800}.hepmc (+ the trees of these events
#          in $EIC_DATA/q2_9x130/hepmc/)
#   full:  $EIC_DATA/q2dis_9x130_ab/gen/q2dis_9x130_ab_s1001..1100.hepmc,
#          $EIC_DATA/q2photo_9x130_ab/gen/q2photo_9x130_ab_s2001..2100.hepmc (+ the trees in $EIC_DATA/q2_9x130/hepmc/)
#   The simulation of the part B files: condor, scripts/condor/dis_lambda.sub (see notes/SUMMARY.md, Reproducing).
# Printout: the GEN_SUMMARY line of every generation, last line Q2_SAMPLES_OK <stage>.
set -e
REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
cd "$REPO"
source scripts/env.sh

STAGE=$1
OUTGEN=$EIC_DATA/q2_9x130/gen
OUTHEP=$EIC_DATA/q2_9x130/hepmc
LOGS=$EIC_WORK/q2_logs
mkdir -p "$LOGS"

# ===== Functions =====
# generate <log name> <VAR=value ...>: one gen_dis_q2.sh run in eic-shell, in the background (nice), printout in the log
generate() {
  local name=$1
  shift
  nice scripts/in_eic_shell.sh scripts/gen/gen_dis_q2.sh "$@" > "$LOGS/$name.log" 2>&1 &
}

# check <log names ...>: print the GEN_SUMMARY lines; fail if a run has no GEN_OK
check() {
  for name in "$@"; do
    grep -h GEN_SUMMARY "$LOGS/$name.log" | sed "s/^/$name: /"
    if ! grep -q GEN_OK "$LOGS/$name.log"; then
      echo "GENERATION FAILED: $LOGS/$name.log"
      exit 1
    fi
  done
}

# workfile <OUT name> <extension>: the file a generation wrote in $EIC_WORK
workfile() {
  echo "$EIC_WORK/${1%.root}/${1%.root}.$2"
}

# ===== Part A: generator level =====
if [ "$STAGE" = gen ]; then
  mkdir -p "$OUTGEN"
  generate q2_dis_9x130_s501 MODE=dis N=1000000 SEED=501 OUT=q2_dis_9x130_s501.root
  for s in 601 602 603 604 605 606 607 608; do
    generate q2_photo_9x130_s$s MODE=photo Q2KEEP=0.05 N=125000 SEED=$s OUT=q2_photo_9x130_s$s.root
  done
  wait
  check q2_dis_9x130_s501 q2_photo_9x130_s60{1..8}
  cp "$(workfile q2_dis_9x130_s501 root)" "$OUTGEN/"
  for s in 601 602 603 604 605 606 607 608; do
    cp "$(workfile q2_photo_9x130_s$s root)" "$OUTGEN/"
  done
  cp "$LOGS"/q2_dis_9x130_s501.log "$LOGS"/q2_photo_9x130_s60?.log "$OUTGEN/"
  echo "Q2_SAMPLES_OK gen"
  exit 0
fi

# ===== Part B: hadronized events for the simulation =====
# --- 1. Generation (HepMC3 + tree of the same events)
if [ "$STAGE" = pilot ]; then
  DIS_RUNS="q2dis_9x130_s700:700:100"
  PHOTO_RUNS="q2photo_9x130_s800:800:100"
elif [ "$STAGE" = full ]; then
  DIS_RUNS="q2dis_9x130_run1:701:25000 q2dis_9x130_run2:702:25000"
  PHOTO_RUNS="q2photo_9x130_run1:801:12500 q2photo_9x130_run2:802:12500 q2photo_9x130_run3:803:12500"
  PHOTO_RUNS+=" q2photo_9x130_run4:804:12500"
else
  echo "usage: $0 gen|pilot|full"
  exit 1
fi
mkdir -p "$OUTHEP"
for run in $DIS_RUNS; do
  IFS=: read -r name seed n <<< "$run"
  generate "$name" MODE=dis HADRONIZE=1 HEPMC=1 N="$n" SEED="$seed" OUT="$name.root"
done
for run in $PHOTO_RUNS; do
  IFS=: read -r name seed n <<< "$run"
  generate "$name" MODE=photo Q2KEEP=0.05 HADRONIZE=1 HEPMC=1 N="$n" SEED="$seed" OUT="$name.root"
done
wait
for run in $DIS_RUNS $PHOTO_RUNS; do
  check "${run%%:*}"
done

# --- 2. 500-event files (full) or the single pilot file, staged in $EIC_WORK/q2_split
SPLIT=$EIC_WORK/q2_split
rm -rf "$SPLIT"
mkdir -p "$SPLIT"
if [ "$STAGE" = pilot ]; then
  cp "$(workfile q2dis_9x130_s700 hepmc)" "$(workfile q2photo_9x130_s800 hepmc)" "$SPLIT/"
else
  cd "$SPLIT"
  python3 "$REPO/scripts/gen/hepmc_split.py" "$(workfile q2dis_9x130_run1 hepmc)" q2dis_9x130 500 1001
  python3 "$REPO/scripts/gen/hepmc_split.py" "$(workfile q2dis_9x130_run2 hepmc)" q2dis_9x130 500 1051
  python3 "$REPO/scripts/gen/hepmc_split.py" "$(workfile q2photo_9x130_run1 hepmc)" q2photo_9x130 500 2001
  python3 "$REPO/scripts/gen/hepmc_split.py" "$(workfile q2photo_9x130_run2 hepmc)" q2photo_9x130 500 2026
  python3 "$REPO/scripts/gen/hepmc_split.py" "$(workfile q2photo_9x130_run3 hepmc)" q2photo_9x130 500 2051
  python3 "$REPO/scripts/gen/hepmc_split.py" "$(workfile q2photo_9x130_run4 hepmc)" q2photo_9x130 500 2076
  cd "$REPO"
fi

# --- 3. Trees and logs of these events to EOS, beam effects (afterburner) to the sample folders
for run in $DIS_RUNS $PHOTO_RUNS; do
  name=${run%%:*}
  cp "$(workfile "$name" root)" "$LOGS/$name.log" "$OUTHEP/"
done
scripts/gen/afterburner.sh OUTDIR="$EIC_DATA/q2dis_9x130_ab/gen" "$SPLIT"/q2dis_9x130_s*.hepmc | tail -2
scripts/gen/afterburner.sh OUTDIR="$EIC_DATA/q2photo_9x130_ab/gen" "$SPLIT"/q2photo_9x130_s*.hepmc | tail -2
echo "Q2_SAMPLES_OK $STAGE"
