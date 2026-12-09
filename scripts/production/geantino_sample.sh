#!/bin/bash
# geantino_sample.sh: geantino gun sample for the geometric B0 acceptance, copied to EOS.
# Runs OUTSIDE eic-shell.
#
#   scripts/production/geantino_sample.sh <GEO> <NAME> <N> [DEST]
#     GEO   container | local (see scripts/sim/ddsim_gun.sh)
#     NAME  e.g. geantino_new_5000 -> NAME.edm4hep.root
#     DEST  default $EIC_DATA/geantino
# 5000 events take ~2 min.
#
# Gun settings: seed 7, p = 100 GeV; simulation log in $EIC_WORK/NAME/sim.log (SIM_OK), copied to
# DEST/logs/NAME_sim.log.
set -e
SCRIPTS=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source "$SCRIPTS/env.sh"

# ===== Settings =====
GEO=$1
NAME=$2
N=$3
DEST=${4:-$EIC_DATA/geantino}
if [ -z "$N" ]; then
  sed -n 2,10p "$0"
  exit 1
fi
JOB_DIR=$EIC_WORK/$NAME
mkdir -p "$JOB_DIR"

# ===== Simulation in eic-shell =====
"$SCRIPTS/in_eic_shell.sh" "$SCRIPTS/sim/ddsim_gun.sh" GEO=$GEO PART=geantino N=$N SEED=7 PMIN=100 PMAX=100 \
    OUT=$NAME.edm4hep.root > "$JOB_DIR/sim.log" 2>&1 || true
if ! grep -q SIM_OK "$JOB_DIR/sim.log"; then
  echo "FAILED: $JOB_DIR/sim.log" >&2
  exit 1
fi

# ===== Copy to DEST =====
mkdir -p "$DEST/logs"
cp "$JOB_DIR/$NAME.edm4hep.root" "$DEST/" && cp "$JOB_DIR/sim.log" "$DEST/logs/${NAME}_sim.log"
echo "copied to $DEST"
