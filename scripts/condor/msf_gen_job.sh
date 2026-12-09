#!/bin/bash
# msf_gen_job.sh: HTCondor wrapper of scripts/gen/msf_sullivan.sh for one chunk of a Sullivan sample (see msf_gen.sub).
#   msf_gen_job.sh <CHUNK> <NRAW> <SAMPLE>
#   -> $EIC_DATA/<SAMPLE>/gen/chunks/<SAMPLE>_c<CHUNK>.hepmc and <SAMPLE>_c<CHUNK>_gen.txt
# Seeds = CHUNK; filter and WMAX come from the environment (THMIN THMAX XLMIN WMAX, set by msf_gen.sub).
set -e
C=$1; NRAW=$2; S=$3
REPO=/afs/cern.ch/user/g/gninio/private/eic/eic-B0-detector
source "$REPO/scripts/env.sh"
echo "host $(hostname), scratch $PWD, chunk $C, $NRAW raw events, sample $S"
"$REPO/scripts/gen/msf_sullivan.sh" NRAW="$NRAW" GSEED="$C" RSEED="$C" NOUT=-1 NPER=0 PREFIX="${S}_c$C" \
  OUTDIR="$EIC_DATA/$S/gen/chunks" WORK="$PWD/work"
