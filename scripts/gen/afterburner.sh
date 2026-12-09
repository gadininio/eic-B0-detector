#!/bin/bash
# afterburner.sh
#
# Beam effects on generated HepMC3 files with abconv (afterburner 0.2.1 in the eic_xl container): crossing angle
# (25 mrad), crab cavities, beam divergence, vertex smearing. Simulate its output WITHOUT the ddsim boost
# (XBOOST=0 in scripts/production/dis_lambda_sample.sh and scripts/condor/dis_lambda.sub).
#
# Usage
#   scripts/gen/afterburner.sh OUTDIR=<dir> [PRESET=ip6_ep_130x9] <in1.hepmc> [<in2.hepmc> ...]
# Example (the sample of 2026-11-30)
#   scripts/gen/afterburner.sh OUTDIR=$EIC_DATA/msf_9x130_ab/gen $EIC_DATA/msf_9x130/gen/msf_9x130_s5??.hepmc
# Variables
#   OUTDIR  output folder (required)
#   PRESET  abconv preset (default ip6_ep_130x9 for 9x130; it is a hidden preset, identical to ip6_ep_130x10 used by
#           the JLab meson-structure campaign; abconv --help lists only some presets)
# Output
#   <OUTDIR>/<name>.hepmc with "_ab" inserted before the _s<seed> part (msf_9x130_s501 -> msf_9x130_ab_s501),
#   otherwise appended (<name>_ab); abconv printout in <OUTDIR>/ab_logs/.
#   Printout: AB_OK / AB_FAILED per file, last line AB_ALL_OK when all outputs are there.
#
# How it works
#   The script runs twice: on the host (stage the inputs, run itself in eic-shell, copy back) and inside eic-shell
#   (AB_INSIDE=1, piped in by scripts/in_eic_shell.sh: abconv on every staged file).
#   EOS is not visible inside eic-shell, so the inputs are staged in $EIC_WORK and the outputs copied back.
set -e

if [ -z "$AB_INSIDE" ]; then
  # ===== On the host =====
  # --- 1. Arguments: VAR=value are exported, the rest are input files
  inputs=()
  for arg in "$@"; do
    case $arg in
      *=*)
        export "$arg"
        ;;
      *)
        inputs+=("$arg")
        ;;
    esac
  done
  source "$(dirname "${BASH_SOURCE[0]}")/../env.sh"
  PRESET=${PRESET:-ip6_ep_130x9}
  if [ -z "$OUTDIR" ] || [ ${#inputs[@]} -eq 0 ]; then
    echo "usage: $0 OUTDIR=<dir> [PRESET=...] <in.hepmc> ..." >&2
    exit 1
  fi

  # --- 2. Stage the inputs in $EIC_WORK
  STAGE=$EIC_WORK/afterburner_$$
  mkdir -p "$STAGE/in" "$STAGE/out"
  cp "${inputs[@]}" "$STAGE/in/"

  # --- 3. abconv in eic-shell (this script again, with AB_INSIDE=1)
  echo "abconv --preset=$PRESET on ${#inputs[@]} files (staged in $STAGE)"
  bash "$EIC_REPO/scripts/in_eic_shell.sh" "$EIC_REPO/scripts/gen/afterburner.sh" AB_INSIDE=1 STAGE="$STAGE" PRESET="$PRESET" \
    2>&1 | grep -E "^AB_" || true

  # --- 4. Check and copy back
  n_out=$(ls "$STAGE"/out/*.hepmc 2>/dev/null | wc -l)
  if [ "$n_out" -ne ${#inputs[@]} ]; then
    echo "only $n_out of ${#inputs[@]} outputs; see $STAGE/out/*.log" >&2
    exit 1
  fi
  mkdir -p "$OUTDIR/ab_logs"
  cp "$STAGE"/out/*.hepmc "$OUTDIR/"
  cp "$STAGE"/out/*.log "$OUTDIR/ab_logs/"
  rm -rf "$STAGE"
  echo "AB_ALL_OK: $n_out files -> $OUTDIR"
  exit 0
fi

# ===== Inside eic-shell (piped in by scripts/in_eic_shell.sh) =====
set --
cd "$STAGE/in"
for f in *.hepmc; do
  base=${f%.hepmc}
  # output name: "_ab" before the _s<seed> part, otherwise appended
  case $base in
    *_s[0-9]*)
      out_name="${base%_s*}_ab_s${base##*_s}"
      ;;
    *)
      out_name=${base}_ab
      ;;
  esac
  if abconv --preset="$PRESET" -f hepmc3 --plot-off -o "$STAGE/out/$out_name" "$f" > "$STAGE/out/$out_name.log" 2>&1; then
    echo "AB_OK $f -> $out_name.hepmc"
  else
    echo "AB_FAILED $f"
  fi
done
