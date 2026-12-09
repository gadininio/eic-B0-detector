# gen_dis_lambda.sh
#
# Lambda-tagged DIS events with Pythia8 (scripts/gen/pythia8_dis_lambda.cc); runs INSIDE eic-shell.
# 18x275, Q2 > 1: 7 % of the events are kept (3 % have a Lambda in 5.5-20 mrad), ~10 ms/event.
#
# Usage: run it with scripts/in_eic_shell.sh, which sets the variables:
#   scripts/in_eic_shell.sh scripts/gen/gen_dis_lambda.sh N=100 SEED=1 OUT=dis_lambda_s1.hepmc
# Variables
#   N       number of KEPT events (with a Lambda at theta < THMAX), default 100
#   SEED    random seed (default 1)
#   OUT     output HepMC3 file (default dis_lambda_s<SEED>.hepmc), written in $EIC_WORK/<OUT without .hepmc>/
#   EE, EP  beam energies in GeV (default 18, 275)
#   Q2MIN   in GeV^2 (default 1)
#   THMAX   in mrad (default 25)
# Output
#   $EIC_WORK/<OUT without .hepmc>/<OUT>; printout ends with GEN_SUMMARY and GEN_OK (from the generator)
#
# Compiles scripts/gen/pythia8_dis_lambda.cc once (again when the source is newer) into $EIC_WORK/bin.
# (pythia8-config reads an environment variable OUT, hence "env -u OUT".)
set -e
set --

# ===== Settings =====
N=${N:-100}
SEED=${SEED:-1}
OUT=${OUT:-dis_lambda_s$SEED.hepmc}
SRC=$EIC_REPO/scripts/gen/pythia8_dis_lambda.cc
BIN=$EIC_WORK/bin/pythia8_dis_lambda

# --- 1. Compile the generator
mkdir -p "$EIC_WORK/bin"
if [ ! -x "$BIN" ] || [ "$SRC" -nt "$BIN" ]; then
  g++ $(env -u OUT pythia8-config --cxxflags) -I/opt/local/include "$SRC" -o "$BIN" \
      $(env -u OUT pythia8-config --libs) -L/opt/local/lib -lHepMC3
fi

# --- 2. Generate
JOB=$EIC_WORK/${OUT%.hepmc}
mkdir -p "$JOB" && cd "$JOB"
"$BIN" "$JOB/$OUT" "$N" "$SEED" "${EE:-18}" "${EP:-275}" "${Q2MIN:-1}" "${THMAX:-25}"
