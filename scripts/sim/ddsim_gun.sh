# ddsim_gun.sh: particle-gun simulation into the B0 region (runs INSIDE eic-shell).
#
# Usage: run it with scripts/in_eic_shell.sh, which sets the variables:
#   scripts/in_eic_shell.sh scripts/sim/ddsim_gun.sh GEO=local PART=lambda N=500 SEED=101 OUT=lambda_new_s101.edm4hep.root
# Variables
#   GEO    container = epic of the eic-shell container (/opt/detector/epic-main)
#          local     = local epic build in $EIC_TOP/epic/install
#          <name>    = /opt/detector/<name> in the container (e.g. epic-26.11.0), or a local build
#                      $EIC_TOP/<name>/install (e.g. epic_43f427e, scripts/build/build_epic.sh)
#          This study: old geometry = epic_43f427e (= container in the nightly of 2026-11-02),
#                      new geometry = local (ec774d8) = epic-26.11.0
#   PART   lambda (default) or geantino (geometric acceptance; straight lines, no interactions)
#   N      number of events (default 100)
#   SEED   random seed (default 42)
#   PMIN, PMAX  momentum range in GeV (default 50, 100)
#   OUT    output file name (default <PART>_<GEO>_s<SEED>.edm4hep.root), written in
#          $EIC_WORK/<OUT without .edm4hep.root>/ (own folder per job: the geometry downloads calibrations/ into the
#          current folder, and jobs sharing a folder can read each other's half-written files)
# Output
#   $EIC_WORK/<OUT without .edm4hep.root>/<OUT>; last printed line SIM_OK.
#
# Gun: theta 8-18 mrad uniform, phi uniform, 18x275 craterlake geometry, 25 mrad crossing angle.
# For geantinos the tracker hit filter is switched off (--filter.tracker ""): the default
# "edep1kev" drops hits below 1 keV, i.e. all geantino hits. ("None" is not accepted.)
set -e
set --          # before sourcing thisepic.sh (see scripts/in_eic_shell.sh)

# ===== Settings =====
PART=${PART:-lambda}
N=${N:-100}
SEED=${SEED:-42}
PMIN=${PMIN:-50}
PMAX=${PMAX:-100}
OUT=${OUT:-${PART}_${GEO}_s${SEED}.edm4hep.root}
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
GEOM="$DETECTOR_PATH/epic_craterlake_18x275.xml"
echo "DETECTOR_PATH=$DETECTOR_PATH"

# ===== Simulation =====
# geantino: keep zero-energy hits; Lambda: keep the MC history of particles made in the trackers
if [ "$PART" = geantino ]; then
  OPTS=(--filter.tracker "")
else
  OPTS=(--part.userParticleHandler "Geant4TVUserParticleHandler")
fi
ddsim \
    --compactFile "$GEOM" \
    --numberOfEvents "$N" \
    --enableGun \
    --gun.particle "$PART" \
    --gun.momentumMin "${PMIN}*GeV" \
    --gun.momentumMax "${PMAX}*GeV" \
    --gun.thetaMin "8*mrad" \
    --gun.thetaMax "18*mrad" \
    --gun.distribution uniform \
    --crossingAngleBoost -0.025 \
    --random.seed "$SEED" \
    "${OPTS[@]}" \
    --outputFile "$JOB/$OUT"
echo SIM_OK
