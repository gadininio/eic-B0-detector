#!/bin/bash
# msf_sullivan.sh
#
# Sullivan K+ Lambda sample, generated OUTSIDE eic-shell (LCG ROOT):
#   1. eic_mesonsf_generator (JLab, v1.0.0 with our patches: output to ./OUTPUTS, counter of all trials TRIALS_ALL,
#      ln Q2 sampling) in flat phase space,
#   2. scripts/gen/msf_reweight.C: Sullivan cross section per event (tagged-Lambda-DIS: s-exponential kaon flux,
#      IMParton kaon F2), Lambda-angle filter, unweighting to NOUT events,
#   3. split into files of NPER events (scripts/gen/hepmc_split.py), the input of scripts/production/dis_lambda_sample.sh
#      (HEPMC=..., PREFIX=...) or of scripts/gen/afterburner.sh.
#
# Usage
#   scripts/gen/msf_sullivan.sh [VAR=value ...]
# Variables (defaults in brackets)
#   EP, EE          beam energies in GeV (130, 9)
#   NRAW, GSEED     generator events (1000000, ~2 min) and seed (23456)
#   NOUT, RSEED     unweighted events to keep (10000; -1 = all accepted) and seed of the unweighting (1)
#   Q2MIN Q2MAX     GeV^2 (1 500); XMIN XMAX (1e-4 1)
#   THMIN THMAX     generator-level filter: Lambda angle in mrad (3 25), XLMIN x_L (0 = none)
#   WMAX            fixed maximum weight for the unweighting (0 = the largest weight of this run); give the same value
#                   to all chunks of one sample (scripts/condor/msf_gen.sub, combined with scripts/gen/msf_combine.py)
#   NPER, FIRST     events per file (500; 0 = do not split) and number of the first file (501): <PREFIX>_s<FIRST>.hepmc, ...
#   PREFIX          (msf_<EE>x<EP>);  OUTDIR ($EIC_DATA/<PREFIX>/gen);  WORK (/tmp/$USER/msf_<PREFIX>)
#   MSF_SRC         generator sources ($EIC_TOP/eic_mesonsf_generator/src)
#   TLD             tagged-Lambda-DIS clone with piIMParton.cpp and grid_*.dat ($EIC_TOP/tagged-Lambda-DIS)
# Output in OUTDIR
#   <PREFIX>_<NOUT>.hepmc (all kept events; <PREFIX>.hepmc if NOUT <= 0),
#   <PREFIX>_<NOUT>_gen.txt (generator and reweighting printout; the line MSF_SUMMARY has the cross sections:
#   sigmaF_nb = filtered cross section = what the kept events represent), and the split files.
#   Last printed line: MSF_DONE -> <OUTDIR>.
# The defaults reproduce the 9x130 sample of 2026-11-30 ($EIC_DATA/msf_9x130/gen; sigmaF 2.38941 nb, TRIALS_ALL 9220587).
set -e
for kv in "$@"; do
  export "$kv"
done
source "$(dirname "${BASH_SOURCE[0]}")/../env.sh"

# ===== Settings =====
EP=${EP:-130}
EE=${EE:-9}
NRAW=${NRAW:-1000000}
GSEED=${GSEED:-23456}
NOUT=${NOUT:-10000}
RSEED=${RSEED:-1}
Q2MIN=${Q2MIN:-1}
Q2MAX=${Q2MAX:-500}
XMIN=${XMIN:-1e-4}
XMAX=${XMAX:-1}
THMIN=${THMIN:-3}
THMAX=${THMAX:-25}
XLMIN=${XLMIN:-0}
WMAX=${WMAX:-0}
NPER=${NPER:-500}
FIRST=${FIRST:-501}
PREFIX=${PREFIX:-msf_${EE}x${EP}}
OUTDIR=${OUTDIR:-$EIC_DATA/$PREFIX/gen}
WORK=${WORK:-/tmp/$USER/msf_$PREFIX}
MSF_SRC=${MSF_SRC:-$EIC_TOP/eic_mesonsf_generator/src}
TLD=${TLD:-$EIC_TOP/tagged-Lambda-DIS}
if [ ! -f "$MSF_SRC/EIC_mesonMC_Lambda.cpp" ]; then
  echo "no generator in MSF_SRC=$MSF_SRC" >&2
  exit 1
fi
if [ ! -f "$TLD/piIMParton.cpp" ]; then
  echo "no piIMParton.cpp in TLD=$TLD" >&2
  exit 1
fi
source "$EIC_ROOT_SETUP"

# ===== Work folder =====
mkdir -p "$WORK/OUTPUTS" && cd "$WORK"
rm -f OUTPUTS/k_lambda_crossing_*
ln -sfn "$MSF_SRC/cteq-tbls" cteq-tbls                  # the generator reads ./cteq-tbls
for f in "$TLD"/grid_*.dat; do
  ln -sfn "$f" .                                        # IMParton grids, read from the current folder
done

# ===== Generation =====
# --- 1. Generator (flat phase space)
echo "== 1. generator: $NRAW events, ${EE}x${EP}, seed $GSEED"
cp "$MSF_SRC/EIC_mesonMC_Lambda.cpp" .                  # compiled here: parallel jobs must not share the build
# root exits with mainx's return value, hence "|| true"; success is checked below
root -l -b -q -e "gSystem->AddIncludePath(\"-I$MSF_SRC\"); gROOT->ProcessLine(\".L EIC_mesonMC_Lambda.cpp+\");" \
  -e "mainx($XMIN,$XMAX,$Q2MIN,$Q2MAX,$GSEED,$NRAW,$EP,$EE,false)" > gen.log 2>&1 || true
TRIALS=$(awk '/^TRIALS_ALL/{print $2}' gen.log)
RAW=$(ls OUTPUTS/k_lambda_crossing_*_hepmc.dat)
if [ -z "$TRIALS" ] || [ ! -f "$RAW" ]; then
  echo "generator failed, see $WORK/gen.log" >&2
  tail -20 gen.log >&2
  exit 1
fi
grep "^TRIALS_ALL" gen.log

# --- 2. Sullivan reweighting and unweighting
echo "== 2. Sullivan reweighting and unweighting (NOUT $NOUT; filter $THMIN-$THMAX mrad, x_L > $XLMIN; WMAX $WMAX)"
cp "$EIC_REPO/scripts/gen/msf_reweight.C" .
if [ "$NOUT" -gt 0 ]; then
  TAG=${PREFIX}_$NOUT
else
  TAG=$PREFIX
fi
OUT=$TAG.hepmc
root -l -b -q -e "gSystem->AddIncludePath(\"-I$TLD\");" -e "gROOT->ProcessLine(\".L msf_reweight.C+\");" \
  -e "msf_reweight(\"$RAW\",\"$OUT\",$TRIALS,$NOUT,$RSEED,$EP,$EE,$Q2MIN,$Q2MAX,$XMIN,$XMAX,true,$THMIN,$THMAX,$XLMIN,$WMAX)" \
  > reweight.log 2>&1 || true
if ! grep -q "^MSF_SUMMARY" reweight.log; then
  echo "reweighting failed, see $WORK/reweight.log" >&2
  tail -20 reweight.log >&2
  exit 1
fi
grep -E "^(Sullivan cross section|fixed wmax|kept|MSF_SUMMARY)" reweight.log

# --- 3. Split into files of NPER events
mkdir -p "$OUTDIR"
if [ "$NPER" -gt 0 ]; then
  echo "== 3. split into files of $NPER events"
  python3 "$EIC_REPO/scripts/gen/hepmc_split.py" "$OUT" "$PREFIX" "$NPER" "$FIRST"
  cp ${PREFIX}_s*.hepmc "$OUTDIR/"
fi

# ===== Output =====
cp "$OUT" "$OUTDIR/"
{
  echo "# scripts/gen/msf_sullivan.sh $*"
  echo "# ---- generator"
  grep -v "^\[=" gen.log
  echo "# ---- reweighting"
  cat reweight.log
} > "$OUTDIR/${TAG}_gen.txt"
echo "MSF_DONE -> $OUTDIR"
