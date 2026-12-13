# ddsim_hepmc.sh: full simulation of generator events from a HepMC3 file (runs INSIDE eic-shell).
#
# Usage: run it with scripts/in_eic_shell.sh, which sets the variables:
#   scripts/in_eic_shell.sh scripts/sim/ddsim_hepmc.sh GEO=local BEAM=9x130 IN=<file.hepmc> OUT=<name>.edm4hep.root
# Variables
#   GEO    epic geometry, as in scripts/sim/ddsim_gun.sh (container | local | <name>)
#   IN     input HepMC3 file (absolute path, visible in the container)
#   N      number of events (default -1 = all)
#   OUT    output file name, written in $EIC_WORK/<OUT without .edm4hep.root>/
#   BEAM   beam configuration of the geometry, epic_craterlake_<BEAM>.xml (default 18x275; also
#          9x130, 10x275, ...); must match the generator energies
#   XBOOST crossing-angle boost applied by ddsim (default -0.025 = head-on generator input, pure Lorentz boost,
#          which also tilts the electron beam; no beam divergence or vertex spread). XBOOST=0: no boost, for input
#          that went through the afterburner (abconv: crossing angle, beam divergence, vertex smearing).
#   SIMSEED  Geant4 random seed (default: ddsim chooses one per job; set it to reproduce a simulation)
#   MINEKIN  minimal kinetic energy of Geant4 secondaries kept in the MC truth record, e.g. "100*MeV" (default: ddsim's
#            default). Most of the record are low-energy secondaries from the far-forward region (79 % at z > 4.5 m,
#            96 % below 100 MeV, Sullivan 9x130); a threshold makes the output much smaller.
# Output
#   $EIC_WORK/<OUT without .edm4hep.root>/<OUT>; last printed line SIM_OK.
set -e
set --          # before sourcing thisepic.sh (see scripts/in_eic_shell.sh)

# ===== Settings =====
N=${N:--1}
BOOST=${XBOOST:--0.025}
if [ "$BOOST" != 0 ]; then
  BOOSTARG=(--crossingAngleBoost "$BOOST")
else
  BOOSTARG=()
fi
echo "crossing-angle boost: ${BOOSTARG[*]:-none}"
EXTRAARG=()
if [ -n "$SIMSEED" ]; then
  EXTRAARG+=(--random.seed "$SIMSEED")
fi
if [ -n "$MINEKIN" ]; then
  EXTRAARG+=(--part.minimalKineticEnergy "$MINEKIN")
fi
echo "extra ddsim options: ${EXTRAARG[*]:-none}"
JOB=$EIC_WORK/${OUT%.edm4hep.root}
mkdir -p "$JOB" && cd "$JOB"

# ===== Geometry =====
if [ "$GEO" = local ]; then
  source "$EIC_TOP/epic/install/bin/thisepic.sh"
elif [ "$GEO" = container ]; then
  source /opt/detector/epic-main/bin/thisepic.sh
elif [ -f "/opt/detector/$GEO/bin/thisepic.sh" ]; then
  source "/opt/detector/$GEO/bin/thisepic.sh"
elif [ -f "$EIC_TOP/$GEO/install/bin/thisepic.sh" ]; then
  source "$EIC_TOP/$GEO/install/bin/thisepic.sh"
else
  echo "GEO=$GEO: no such epic (container, local, /opt/detector/<GEO>, \$EIC_TOP/<GEO>/install)" >&2
  exit 1
fi
GEOM="$DETECTOR_PATH/epic_craterlake_${BEAM:-18x275}.xml"
echo "DETECTOR_PATH=$DETECTOR_PATH"

# ===== Simulation =====
ddsim \
    --compactFile "$GEOM" \
    --inputFiles "$IN" \
    --numberOfEvents "$N" \
    "${BOOSTARG[@]}" \
    "${EXTRAARG[@]}" \
    --part.userParticleHandler "Geant4TVUserParticleHandler" \
    --outputFile "$JOB/$OUT"
echo SIM_OK
