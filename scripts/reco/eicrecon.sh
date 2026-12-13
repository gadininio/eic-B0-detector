# eicrecon.sh: reconstruction with EICrecon (runs INSIDE eic-shell).
#
# Usage: run it with scripts/in_eic_shell.sh, which sets the variables:
#   scripts/in_eic_shell.sh scripts/reco/eicrecon.sh GEO=local IN=<sim.edm4hep.root> OUT=<reco.edm4eic.root> [...]
# Variables
#   GEO      which epic geometry, as in scripts/sim/ddsim_gun.sh (container | local | <name>);
#            must be the one used in the simulation
#   RECO     main (default) = local EICrecon build in $EIC_TOP/EICrecon/install
#            container      = EICrecon of the eic-shell container
#            <dir>          = local EICrecon build in $EIC_TOP/<dir>/install, e.g. EICrecon_pr3116
#                             (PR #3116, B0 hit seeding; scripts/build/build_eicrecon.sh)
#            A local build must be built in the same container image it runs in (libraries).
#   IN       input edm4hep file (absolute path, on a disk visible in the container)
#   OUT      output edm4eic file (absolute path)
#   BEAM     beam configuration, epic_craterlake_<BEAM>.xml (default 18x275); as in the simulation
#   EXTRA    more eicrecon options, e.g.
#              -PB0TRK:B0TrackerRawHits:threshold=5e-6                (B0 threshold 5 keV; GeV units)
#              -Ptracking:B0TrackerTruthSeeds:MomentumSmear=0         (no seed momentum smearing)
#            Parameter keys need the plugin prefix ("tracking:", "B0TRK:"); an unknown key makes
#            eicrecon stop at start-up ("appears to be unused") and leaves an empty output file.
#   OUTCOLL  comma-separated list of the collections to write (default: EICrecon's full default list); e.g. only
#            those the analysis reads (scripts/production/dis_lambda_sample.sh SLIM=1)
# Output
#   OUT; eicrecon runs in the folder <dir of OUT>/work_<OUT name>/; last printed line RECO_OK.
set -e
set --          # before sourcing thisepic.sh / eicrecon-this.sh (see scripts/in_eic_shell.sh)
RECO=${RECO:-main}
JOB=$(dirname "$OUT")/work_$(basename "${OUT%.edm4eic.root}")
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

# ===== EICrecon build =====
if [ "$RECO" = main ]; then
  source "$EIC_TOP/EICrecon/install/bin/eicrecon-this.sh"
elif [ "$RECO" != container ]; then
  if [ ! -f "$EIC_TOP/$RECO/install/bin/eicrecon-this.sh" ]; then
    echo "RECO=$RECO: no $EIC_TOP/$RECO/install" >&2
    exit 1
  fi
  source "$EIC_TOP/$RECO/install/bin/eicrecon-this.sh"
fi

# ===== Reconstruction =====
echo "DETECTOR_PATH=$DETECTOR_PATH"
command -v eicrecon            # "which" in the container fails under set -e
GEOM="$DETECTOR_PATH/epic_craterlake_${BEAM:-18x275}.xml"
COLLARG=()
if [ -n "$OUTCOLL" ]; then
  COLLARG=(-Ppodio:output_collections="$OUTCOLL")
fi
eicrecon -Pjana:nevents=-1 -Pdd4hep:xml_files="$GEOM" $EXTRA "${COLLARG[@]}" -Ppodio:output_file="$OUT" "$IN"
echo RECO_OK
