#!/bin/bash
# afterburner.sh: beam effects on generated HepMC3 files with abconv (afterburner 0.2.1 in the eic_xl container):
# crossing angle (25 mrad), crab cavities, beam divergence, vertex smearing. Simulate its output WITHOUT the ddsim boost
# (XBOOST=0 in scripts/production/dis_lambda_sample.sh and scripts/condor/dis_lambda.sub).
#
#   scripts/gen/afterburner.sh OUTDIR=<dir> [PRESET=ip6_ep_130x9] <in1.hepmc> [<in2.hepmc> ...]
#
#   PRESET  abconv preset (default ip6_ep_130x9 for 9x130; it is a hidden preset, identical to ip6_ep_130x10 used by the
#           JLab meson-structure campaign; abconv --help lists only some presets)
# Output: <OUTDIR>/<name>.hepmc with "_ab" inserted before the _s<seed> part (msf_9x130_s501 -> msf_9x130_ab_s501),
# otherwise appended (<name>_ab); abconv printout in <OUTDIR>/ab_logs/.
# EOS is not visible inside eic-shell, so the inputs are staged in $EIC_WORK and the outputs copied back.
# Example (the sample of 2026-11-30):
#   scripts/gen/afterburner.sh OUTDIR=$EIC_DATA/msf_9x130_ab/gen $EIC_DATA/msf_9x130/gen/msf_9x130_s5??.hepmc
set -e
if [ -z "$AB_INSIDE" ]; then
  # ---- on the host: stage, run abconv in eic-shell, copy back ----
  files=()
  for a in "$@"; do case $a in *=*) export "$a";; *) files+=("$a");; esac; done
  source "$(dirname "${BASH_SOURCE[0]}")/../env.sh"
  PRESET=${PRESET:-ip6_ep_130x9}
  [ -n "$OUTDIR" ] && [ ${#files[@]} -gt 0 ] || { echo "usage: $0 OUTDIR=<dir> [PRESET=...] <in.hepmc> ..." >&2; exit 1; }
  STAGE=$EIC_WORK/afterburner_$$
  mkdir -p "$STAGE/in" "$STAGE/out"
  cp "${files[@]}" "$STAGE/in/"
  echo "abconv --preset=$PRESET on ${#files[@]} files (staged in $STAGE)"
  bash "$EIC_REPO/scripts/in_eic_shell.sh" "$EIC_REPO/scripts/gen/afterburner.sh" AB_INSIDE=1 STAGE="$STAGE" PRESET="$PRESET" \
    2>&1 | grep -E "^AB_" || true
  nout=$(ls "$STAGE"/out/*.hepmc 2>/dev/null | wc -l)
  [ "$nout" -eq ${#files[@]} ] || { echo "only $nout of ${#files[@]} outputs; see $STAGE/out/*.log" >&2; exit 1; }
  mkdir -p "$OUTDIR/ab_logs"
  cp "$STAGE"/out/*.hepmc "$OUTDIR/"
  cp "$STAGE"/out/*.log "$OUTDIR/ab_logs/"
  rm -rf "$STAGE"
  echo "AB_ALL_OK: $nout files -> $OUTDIR"
  exit 0
fi
# ---- inside eic-shell (piped in by scripts/in_eic_shell.sh) ----
set --
cd "$STAGE/in"
for f in *.hepmc; do
  b=${f%.hepmc}
  case $b in *_s[0-9]*) o="${b%_s*}_ab_s${b##*_s}";; *) o=${b}_ab;; esac
  if abconv --preset="$PRESET" -f hepmc3 --plot-off -o "$STAGE/out/$o" "$f" > "$STAGE/out/$o.log" 2>&1; then
    echo "AB_OK $f -> $o.hepmc"
  else
    echo "AB_FAILED $f"
  fi
done
