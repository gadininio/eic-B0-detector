#!/bin/bash
# msf_gen_job.sh
#
# HTCondor wrapper of scripts/gen/msf_sullivan.sh for one chunk of a Sullivan sample (see msf_gen.sub).
#
# Usage
#   msf_gen_job.sh <CHUNK> <NRAW> <SAMPLE>
# Output
#   $EIC_DATA/<SAMPLE>/gen/chunks/<SAMPLE>_c<CHUNK>.hepmc and <SAMPLE>_c<CHUNK>_gen.txt
# Settings
#   generator and unweighting seeds = CHUNK; all accepted events kept (NOUT=-1), no splitting (NPER=0);
#   filter and WMAX come from the environment (THMIN THMAX XLMIN WMAX, set by msf_gen.sub).
set -e
CHUNK=$1
NRAW=$2
SAMPLE=$3
REPO=/afs/cern.ch/user/g/gninio/private/eic/eic-B0-detector
source "$REPO/scripts/env.sh"

echo "host $(hostname), scratch $PWD, chunk $CHUNK, $NRAW raw events, sample $SAMPLE"
"$REPO/scripts/gen/msf_sullivan.sh" NRAW="$NRAW" GSEED="$CHUNK" RSEED="$CHUNK" NOUT=-1 NPER=0 \
  PREFIX="${SAMPLE}_c$CHUNK" OUTDIR="$EIC_DATA/$SAMPLE/gen/chunks" WORK="$PWD/work"
