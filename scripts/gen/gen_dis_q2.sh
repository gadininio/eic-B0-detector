# gen_dis_q2.sh
#
# Pythia8 ep sample for the Q2 / electron-acceptance study (scripts/gen/pythia8_dis_q2.cc): DIS or photoproduction,
# true kinematics and scattered electron of every kept event in a ROOT tree (macros/dis/q2_eacc.C), and optionally the
# hadronized events as HepMC3 for simulation; runs INSIDE eic-shell.
#
# Usage: run it with scripts/in_eic_shell.sh, which sets the variables:
#   scripts/in_eic_shell.sh scripts/gen/gen_dis_q2.sh N=1000000 SEED=501 OUT=q2_dis_9x130_s501.root
#   scripts/in_eic_shell.sh scripts/gen/gen_dis_q2.sh MODE=photo Q2KEEP=0.05 N=125000 SEED=601 OUT=q2_photo_9x130_s601.root
# Variables
#   N         number of kept events (Q2 > Q2KEEP; default 1000)
#   SEED      random seed (default 1)
#   OUT       output file (default q2_<MODE>_s<SEED>.root), written in $EIC_WORK/<OUT without .root>/
#   MODE      dis (default) or photo
#   EE, EP    beam energies in GeV (default 9, 130)
#   Q2MIN     dis: PhaseSpace:Q2Min in GeV^2 (default 1)
#   Q2MAX     photo: Photon:Q2max in GeV^2 (default 1)
#   WMIN      photo: Photon:Wmin in GeV (default 5)
#   Q2KEEP    keep only events with Q2 > Q2KEEP (default 0)
#   MHATMIN   dis: PhaseSpace:mHatMin in GeV (default 0; negative = Pythia's default, 4 GeV)
#   PTDIV     dis: PhaseSpace:pTHatMinDiverge in GeV (default 0.5; negative = Pythia's default, 1 GeV)
#   HADRONIZE 1: hadronization and decays on (needed for simulation); default 0
#   HEPMC     1: also write the kept events to <OUT without .root>.hepmc next to the tree (needs HADRONIZE=1)
# Output
#   $EIC_WORK/<OUT without .root>/<OUT> (and the .hepmc); printout ends with GEN_SUMMARY and GEN_OK (from the generator)
#
# Compiles scripts/gen/pythia8_dis_q2.cc once (again when the source is newer) into $EIC_WORK/bin.
# (pythia8-config reads an environment variable OUT, hence "env -u OUT".)
set -e
set --

# ===== Settings =====
N=${N:-1000}
SEED=${SEED:-1}
MODE=${MODE:-dis}
OUT=${OUT:-q2_${MODE}_s$SEED.root}
SRC=$EIC_REPO/scripts/gen/pythia8_dis_q2.cc
BIN=$EIC_WORK/bin/pythia8_dis_q2

# --- 1. Compile the generator
mkdir -p "$EIC_WORK/bin"
if [ ! -x "$BIN" ] || [ "$SRC" -nt "$BIN" ]; then
  g++ -O2 $(env -u OUT pythia8-config --cxxflags) $(root-config --cflags) -I/opt/local/include "$SRC" -o "$BIN" \
      $(env -u OUT pythia8-config --libs) $(root-config --libs) -L/opt/local/lib -lHepMC3
fi

# --- 2. Generate
JOB=$EIC_WORK/${OUT%.root}
mkdir -p "$JOB" && cd "$JOB"
HEPMC_ARG="hepmc="
if [ "${HEPMC:-0}" = 1 ]; then
  HEPMC_ARG="hepmc=$JOB/${OUT%.root}.hepmc"
fi
"$BIN" "$JOB/$OUT" "$N" "$SEED" eE="${EE:-9}" eP="${EP:-130}" mode="$MODE" Q2min="${Q2MIN:-1}" Q2max="${Q2MAX:-1}" \
    Wmin="${WMIN:-5}" Q2keep="${Q2KEEP:-0}" mHatMin="${MHATMIN:-0}" pTdiv="${PTDIV:-0.5}" hadronize="${HADRONIZE:-0}" \
    "$HEPMC_ARG"
