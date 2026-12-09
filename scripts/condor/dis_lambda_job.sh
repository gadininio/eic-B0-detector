#!/bin/bash
# dis_lambda_job.sh
#
# HTCondor wrapper of scripts/production/dis_lambda_sample.sh (see dis_lambda.sub).
# Works in the job's scratch folder (bound into the container as the current directory): EIC_WORK=$PWD/eic_work.
#
# Usage
#   dis_lambda_job.sh <BEAM> <SEED> <N> [DEST|default]
# Arguments
#   BEAM, SEED, N  as in dis_lambda_sample.sh (BEAM is passed in its environment)
#   DEST           output folder; "default" (or empty) = the default of dis_lambda_sample.sh
set -e
BEAM=$1
SEED=$2
N=$3
DEST=$4
if [ "$DEST" = default ]; then
  DEST=
fi
export EIC_WORK=$PWD/eic_work
REPO=/afs/cern.ch/user/g/gninio/private/eic/eic-B0-detector

echo "host $(hostname), scratch $PWD, beam $BEAM seed $SEED N $N"
# $DEST unquoted on purpose: empty -> no argument
BEAM=$BEAM "$REPO/scripts/production/dis_lambda_sample.sh" "$SEED" "$N" $DEST
