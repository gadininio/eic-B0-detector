#!/bin/bash
# dis_lambda_sample.sh: one Lambda-tagged DIS sample = Pythia8 generation (once), then simulation
# and reconstruction (EICrecon#3116 build, truth + hit seeding) in the old and new geometry, copied
# to EOS. Runs OUTSIDE eic-shell.
#
#   scripts/production/dis_lambda_sample.sh <SEED> <N> [DEST]
#     N     number of kept events (Lambda at theta < 25 mrad, scripts/gen/gen_dis_lambda.sh)
#     DEST  default $EIC_DATA/lambda_dis (18x275) or $EIC_DATA/lambda_dis_<BEAM>
#   Files (P = dis_lambda for 18x275, dis_lambda_<BEAM> otherwise): P_sSEED.hepmc,
#          P_{old,new}_sSEED.edm4hep.root, P_{old,new}_sSEED.eicrecon<RTAG>.edm4eic.root, logs/
#   Environment (optional):
#     BEAM   beam configuration (default 18x275, e.g. 9x130): generator energies and
#            epic_craterlake_<BEAM>.xml in simulation and reconstruction
#     Q2MIN, THMAX as in gen_dis_lambda.sh (EE, EP override the energies taken from BEAM)
#     OLD, NEW geometries (default epic_43f427e, local); RECO (default EICrecon_pr3116);
#     RTAG tag of the reconstructed file name (default pr3116)
#     HEPMC  use this HepMC3 file instead of generating with Pythia (e.g. the Sullivan sample from
#            scripts/gen/msf_reweight.C); N is then ignored
#     XBOOST crossing-angle boost in ddsim (default -0.025; 0 for afterburner input)
#     PREFIX file-name prefix instead of dis_lambda[_<BEAM>] (e.g. msf_9x130)
#     KEEP_SIM 1 (default): copy the simulation file (edm4hep) to DEST too; 0: only the reconstruction file
#            (the analysis reads only edm4eic, which also holds the simulated B0 hits; saves ~55 % of the space)
#     GEOMS  which geometries to run: "old new" (default) or "new" (new B0 only) or "old"
#     SLIM   1: slimmed output (since 2026-12-13): ddsim keeps only Geant4 secondaries above 100 MeV in the MC truth
#            record (MINEKIN) and EICrecon writes only the collections the analysis reads (OUTCOLL); 33x smaller
#            reconstruction files, identical analysis results (slimming test, notes/SUMMARY.md step 9)
#     SLIM_CALO 1 (with SLIM=1; since 2026-12-23): also the ECal clusters, their MC associations, the track projections
#            and the track-cluster matches (electron-ID studies: kaon_band_diagnostics.C, kaon_electron_id.C,
#            kaon_sensitivity.C "real"; +4.2 kB/event, ~12 %)
#     SIMSEED_OLD, SIMSEED_NEW  Geant4 seed of the simulation in the old / new geometry (default: ddsim chooses one;
#            taken from the "Choosing random seed" line of an earlier simulation log to reproduce it)
#     LOGDIR folder for the copied logs (default DEST/logs); LOGGZ 1: copy them gzipped (.log.gz)
#   Files are copied to DEST under a temporary name and then renamed (since 2026-12-23), so an existing file of the same
#   name is replaced only by a complete copy.
#   Printout: "done: <log>" per step, last line ALL_OK when both geometries are done.
#
# Full DIS events: ~15 s/event in ddsim on lxplus (500 events ~2 h), both geometries in parallel.
# Stay on the same lxplus node (the job writes to its /tmp). Started 2026-11-12 with
#   for s in 301 302; do nohup setsid scripts/production/dis_lambda_sample.sh $s 500 \
#       > /tmp/$USER/dis_lambda_s$s.log 2>&1 < /dev/null & done
#   for s in 401 402; do BEAM=9x130 nohup setsid scripts/production/dis_lambda_sample.sh $s 500 \
#       > /tmp/$USER/dis_lambda_9x130_s$s.log 2>&1 < /dev/null & done
#
# Steps: 1. generation (or copy of HEPMC), 2. in parallel for old and new: ddsim (SIM_OK) and eicrecon (RECO_OK),
# each in eic-shell (scripts/in_eic_shell.sh); logs in $EIC_WORK/<P>_s<SEED>/, copied to DEST/logs.
set -e
SCRIPTS=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source "$SCRIPTS/env.sh"

# ===== Settings =====
BEAM=${BEAM:-18x275}
if [ -n "$PREFIX" ]; then
  FILE_PREFIX=$PREFIX
elif [ "$BEAM" = 18x275 ]; then
  FILE_PREFIX=dis_lambda
else
  FILE_PREFIX=dis_lambda_$BEAM
fi
SEED=$1
N=$2
if [ "$BEAM" = 18x275 ]; then
  DEST=${3:-$EIC_DATA/lambda_dis}
else
  DEST=${3:-$EIC_DATA/lambda_dis_$BEAM}
fi
if [ -z "$N" ]; then
  sed -n 2,24p "$0"
  exit 1
fi
OLD=${OLD:-epic_43f427e}
NEW=${NEW:-local}
RECO=${RECO:-EICrecon_pr3116}
RTAG=${RTAG:-pr3116}
EE=${EE:-${BEAM%x*}}
EP=${EP:-${BEAM#*x}}
GEN_NAME=${FILE_PREFIX}_s$SEED          # generated sample, also the name of the work folder
GEN_DIR=$EIC_WORK/$GEN_NAME
LOGDIR=${LOGDIR:-$DEST/logs}
mkdir -p "$GEN_DIR" "$LOGDIR"

# ===== Functions =====
# safe_copy <file> <target folder>: copy under a temporary name, then rename (no half-written file under the real name)
safe_copy() {
  local base
  base=$(basename "$1")
  cp "$1" "$2/.$base.part"
  mv -f "$2/.$base.part" "$2/$base"
}

# copy_log <log> <name in LOGDIR without .log>: plain or gzipped (LOGGZ=1)
copy_log() {
  if [ "${LOGGZ:-0}" = 1 ]; then
    gzip -c "$1" > "$LOGDIR/$2.log.gz"
  else
    cp "$1" "$LOGDIR/$2.log"
  fi
}

# step <log> <OK marker> <script> <VAR=value...>: runs the script in eic-shell, log in $GEN_DIR/<log>;
# returns 1 if the log has no <OK marker>
step() {
  local log=$1
  local ok_marker=$2
  shift 2
  "$SCRIPTS/in_eic_shell.sh" "$@" > "$GEN_DIR/$log" 2>&1 || true
  if ! grep -q "$ok_marker" "$GEN_DIR/$log"; then
    echo "FAILED: $GEN_DIR/$log" >&2
    return 1
  fi
  echo "done: $log"
}

# sim_reco <old|new> <GEO>: simulate and reconstruct in one geometry, copy the outputs to DEST
# slimmed output (SLIM=1): collections read by the analysis macros (macros/common/LambdaB0.h, macros/kaon, macros/dis)
SLIM_COLLECTIONS=MCParticles,MCScatteredElectrons,InclusiveKinematicsTruth,InclusiveKinematicsTruthBare
SLIM_COLLECTIONS+=,ScatteredElectronsTruth,B0TrackerHits,B0TrackerRawHits,B0TrackerRawHitAssociations,B0TrackerRecHits
SLIM_COLLECTIONS+=,B0TrackerCKFTrackAssociations,B0TrackerCKFTrackUnfilteredAssociations
SLIM_COLLECTIONS+=,B0TrackerCKFTruthSeededTrackAssociations,B0TrackerCKFTruthSeededTrackUnfilteredAssociations
SLIM_COLLECTIONS+=,ReconstructedParticles,ReconstructedChargedParticles,ReconstructedChargedParticleAssociations
SLIM_COLLECTIONS+=,ReconstructedTruthSeededChargedParticles,ReconstructedTruthSeededChargedParticleAssociations
SLIM_COLLECTIONS+=,ReconstructedElectrons,InclusiveKinematicsElectron
# with SLIM_CALO=1: ECal clusters + MC associations, track projections, track-cluster matches
CALO_COLLECTIONS=EcalEndcapNClusters,EcalBarrelClusters,EcalEndcapPClusters,EcalBarrelScFiClusters
CALO_COLLECTIONS+=,EcalBarrelImagingClusters,EcalEndcapNClusterAssociations,EcalBarrelClusterAssociations
CALO_COLLECTIONS+=,EcalEndcapPClusterAssociations,EcalBarrelScFiClusterAssociations
CALO_COLLECTIONS+=,EcalBarrelImagingClusterAssociations,CalorimeterTrackProjections
CALO_COLLECTIONS+=,EcalEndcapNTrackClusterMatches,EcalBarrelTrackClusterMatches,EcalEndcapPTrackClusterMatches
if [ "${SLIM_CALO:-0}" = 1 ]; then
  SLIM_COLLECTIONS+=,$CALO_COLLECTIONS
fi
SIM_SLIM=()
RECO_SLIM=()
if [ "${SLIM:-0}" = 1 ]; then
  SIM_SLIM=("MINEKIN=100*MeV")
  RECO_SLIM=("OUTCOLL=$SLIM_COLLECTIONS")
fi

sim_reco() {
  local which=$1
  local geo=$2
  local name=${FILE_PREFIX}_$1_s$SEED
  # Geant4 seed of this geometry, if given (SIMSEED_OLD / SIMSEED_NEW)
  local seed_var=SIMSEED_${which^^}
  local seed_arg=()
  if [ -n "${!seed_var}" ]; then
    seed_arg=("SIMSEED=${!seed_var}")
  fi
  step ${which}_sim.log SIM_OK "$SCRIPTS/sim/ddsim_hepmc.sh" GEO=$geo BEAM=$BEAM IN=$GEN_DIR/$GEN_NAME.hepmc \
       OUT=$name.edm4hep.root XBOOST=${XBOOST:--0.025} "${SIM_SLIM[@]}" "${seed_arg[@]}" || return 1
  local sim=$EIC_WORK/$name/$name.edm4hep.root
  step ${which}_reco.log RECO_OK "$SCRIPTS/reco/eicrecon.sh" GEO=$geo BEAM=$BEAM RECO=$RECO IN=$sim \
       OUT=$EIC_WORK/$name/$name.eicrecon$RTAG.edm4eic.root "${RECO_SLIM[@]}" || return 1
  local outputs=("$EIC_WORK/$name/$name.eicrecon$RTAG.edm4eic.root")
  if [ "${KEEP_SIM:-1}" != 0 ]; then
    outputs=("$sim" "${outputs[@]}")
  fi
  local f
  for f in "${outputs[@]}"; do
    safe_copy "$f" "$DEST"
  done
  for l in sim reco; do
    copy_log "$GEN_DIR/${which}_$l.log" "${name}_$l"
  done
  echo "copied $name to $DEST"
}

# ===== 1. Generation =====
gen_vars=(N=$N SEED=$SEED OUT=$GEN_NAME.hepmc EE=$EE EP=$EP)
for v in Q2MIN THMAX; do
  if [ -n "${!v}" ]; then
    gen_vars+=("$v=${!v}")
  fi
done
if [ -n "$HEPMC" ]; then
  # given input file instead of Pythia (a failed copy is noticed by the copy to DEST below)
  if cp "$HEPMC" "$GEN_DIR/$GEN_NAME.hepmc"; then
    {
      echo "input HepMC: $HEPMC ($(grep -c "^E " "$GEN_DIR/$GEN_NAME.hepmc") events)"
      echo GEN_OK
    } > "$GEN_DIR/gen.log"
  fi
  echo "done: gen.log (input $HEPMC)"
else
  step gen.log GEN_OK "$SCRIPTS/gen/gen_dis_lambda.sh" "${gen_vars[@]}"
  grep GEN_SUMMARY "$GEN_DIR/gen.log"
fi
safe_copy "$GEN_DIR/$GEN_NAME.hepmc" "$DEST"
copy_log "$GEN_DIR/gen.log" "${GEN_NAME}_gen"

# ===== 2. Simulation and reconstruction, old and new geometry in parallel =====
pids=()
for which in ${GEOMS:-old new}; do
  if [ "$which" = old ]; then
    geo=$OLD
  else
    geo=$NEW
  fi
  sim_reco "$which" "$geo" &
  pids+=($!)
done
# exit status of the script: failure if a chain failed (ALL_OK only if all geometries succeeded)
all_ok=1
for pid in "${pids[@]}"; do
  wait "$pid" || all_ok=0
done
[ "$all_ok" = 1 ] && echo ALL_OK
