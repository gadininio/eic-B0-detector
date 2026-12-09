#!/bin/bash
# lambda_rereco.sh: reconstruct an existing simulated Lambda sample again, with another EICrecon
# build or other options, and copy the output to EOS. Runs OUTSIDE eic-shell.
#
#   scripts/production/lambda_rereco.sh <GEO> <NAME> <RECO> <TAG> [EXTRA] [DEST]
#     GEO    geometry of the simulation (scripts/sim/ddsim_gun.sh): old = epic_43f427e, new = local
#     NAME   sample, e.g. lambda_new_s101: reads DEST/NAME.edm4hep.root
#     RECO   EICrecon build (scripts/reco/eicrecon.sh), e.g. EICrecon_pr3116
#     TAG    output DEST/NAME.TAG.edm4eic.root, log DEST/logs/NAME_TAG.log
#     EXTRA  more eicrecon options ("" for none)
#     DEST   default $EIC_DATA/lambda_1000ev
#
# Hit seeding (EICrecon#3116, 5 keV threshold by default since #3084):
#   for s in 101 102; do
#     scripts/production/lambda_rereco.sh epic_43f427e lambda_old_s$s EICrecon_pr3116 eicreconpr3116 &
#     scripts/production/lambda_rereco.sh local        lambda_new_s$s EICrecon_pr3116 eicreconpr3116 &
#   done; wait
# Stay on the same lxplus node until it is done: the job writes to that node's /tmp.
#
# Work folder $EIC_WORK/NAME_TAG/ (input copy, output, reco.log with RECO_OK); the input copy is deleted at the end.
set -e
SCRIPTS=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source "$SCRIPTS/env.sh"

# ===== Settings =====
GEO=$1
NAME=$2
RECO=$3
TAG=$4
EXTRA=$5
DEST=${6:-$EIC_DATA/lambda_1000ev}
if [ -z "$TAG" ]; then
  sed -n 2,19p "$0"
  exit 1
fi
JOB_DIR=$EIC_WORK/${NAME}_$TAG
mkdir -p "$JOB_DIR"

# ===== Reconstruction in eic-shell =====
cp "$DEST/$NAME.edm4hep.root" "$JOB_DIR/"            # EOS is not visible inside eic-shell
"$SCRIPTS/in_eic_shell.sh" "$SCRIPTS/reco/eicrecon.sh" GEO=$GEO RECO=$RECO IN=$JOB_DIR/$NAME.edm4hep.root \
    OUT=$JOB_DIR/$NAME.$TAG.edm4eic.root "EXTRA=$EXTRA" > "$JOB_DIR/reco.log" 2>&1 || true
if ! grep -q RECO_OK "$JOB_DIR/reco.log"; then
  echo "FAILED: $JOB_DIR/reco.log" >&2
  exit 1
fi

# ===== Copy to DEST =====
mkdir -p "$DEST/logs"
cp "$JOB_DIR/$NAME.$TAG.edm4eic.root" "$DEST/"
cp "$JOB_DIR/reco.log" "$DEST/logs/${NAME}_$TAG.log"
rm "$JOB_DIR/$NAME.edm4hep.root"
echo "copied $NAME.$TAG.edm4eic.root to $DEST"
