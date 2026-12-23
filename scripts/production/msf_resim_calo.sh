#!/bin/bash
# msf_resim_calo.sh
#
# Simulates and reconstructs a Sullivan production again (batch 2 msf_9x130_xl55_2_ab or batch 3 msf_9x130_xl55_3_ab)
# with the slimmed output PLUS the ECal clusters, their MC associations, the track projections and the track-cluster
# matches (dis_lambda_sample.sh SLIM_CALO=1), for the electron-ID studies (2026-12-23). Same afterburned input, same
# container, geometries and EICrecon as the original production, and the same Geant4 seed per file and geometry (read
# from the original simulation logs), so the events should be the original ones plus the new collections.
# Output in a new folder <sample>_calo (same file names); the original folder is not touched. With INPLACE=1 (since
# 2026-12-23, user: the EOS quota has no room for a second copy) the original files are replaced (each by a complete
# copy: temporary name, then rename), and the new logs go gzipped to <sample>/logs_calo (the original logs, with the
# seeds, stay).
#
# Usage (from the repository top, on lxplus)
#   [INPLACE=1] scripts/production/msf_resim_calo.sh <sample> [first last]
# Arguments
#   sample        msf_9x130_xl55_2_ab or msf_9x130_xl55_3_ab (folder in $EIC_DATA with gen/*.hepmc and logs/)
#   first, last   optional range of file seeds (e.g. 1000 1000 for a one-job test); default all files
# Creates
#   ~/private/eic/logs/queue_<sample>_calo.txt (one line per job: BEAM SEED N DEST HEPMC SIMSEED_OLD SIMSEED_NEW) and
#   the condor jobs (scripts/condor/dis_lambda.sub); output $EIC_DATA/<sample>_calo/ (INPLACE=1: $EIC_DATA/<sample>/)
set -e
source "$(dirname "$0")/../env.sh"

# ===== Arguments =====
SAMPLE=$1
FIRST=${2:-0}
LAST=${3:-999999}
SRC=$EIC_DATA/$SAMPLE
DEST=$EIC_DATA/${SAMPLE}_calo
LOG_ARGS=()
if [ "${INPLACE:-0}" = 1 ]; then
  DEST=$SRC
  LOG_ARGS=(-a LOGDIR=$SRC/logs_calo -a LOGGZ=1)
fi
QUEUE=~/private/eic/logs/queue_${SAMPLE}_calo.txt
if [ ! -d "$SRC/gen" ] || [ ! -d "$SRC/logs" ]; then
  echo "no $SRC/gen or $SRC/logs" >&2
  exit 1
fi
if [ "${INPLACE:-0}" = 1 ]; then
  mkdir -p "$SRC/logs_calo"
else
  mkdir -p "$DEST/logs"
fi

# ===== Functions =====
# seed_of <old|new> <file seed>: Geant4 seed of the original simulation (empty if the log has none)
seed_of() {
  local log=$SRC/logs/${SAMPLE}_$1_s$2_sim.log
  grep -m1 "Choosing random seed for you" "$log" 2>/dev/null | awk '{print $NF}'
}

# ===== Queue =====
: > "$QUEUE"
missing=0
for f in "$SRC"/gen/${SAMPLE}_s*.hepmc; do
  seed=${f##*_s}
  seed=${seed%.hepmc}
  if [ "$seed" -lt "$FIRST" ] || [ "$seed" -gt "$LAST" ]; then
    continue
  fi
  s_old=$(seed_of old "$seed")
  s_new=$(seed_of new "$seed")
  if [ -z "$s_old" ] || [ -z "$s_new" ]; then
    echo "file seed $seed: no Geant4 seed in the original logs, skipped" >&2
    missing=$((missing + 1))
    continue
  fi
  printf "9x130 %s 500 %s %s %s %s\n" "$seed" "$DEST" "$f" "$s_old" "$s_new" >> "$QUEUE"
done
echo "$(date) $(wc -l < "$QUEUE") jobs in $QUEUE ($missing skipped)"

# ===== Submission (settings of the original pipelines, ~/private/eic/logs/pipeline_xl55_{2,3}.sh) =====
condor_submit -a RECO=container -a OLD=epic_43f427e_n1127 -a NEW=epic-26.11.0 -a RTAG=nightly1127 \
    -a PREFIX=$SAMPLE -a XBOOST=0 -a KEEP_SIM=0 -a SLIM=1 -a SLIM_CALO=1 "${LOG_ARGS[@]}" \
    -a "queue BEAM,SEED,N,DEST,HEPMC,SIMSEED_OLD,SIMSEED_NEW from $QUEUE" scripts/condor/dis_lambda.sub
