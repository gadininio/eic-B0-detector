#!/bin/bash
# slimtest.sh: slimming test. The same 500 Sullivan events (msf_9x130_xl55_ab_s700, afterburner), new B0 (epic-26.11.0),
# the same Geant4 seed, simulated and reconstructed twice:
#   A  standard (today's settings)
#   B  slimmed: ddsim keeps only secondaries above 100 MeV in the MC truth record, EICrecon writes only the collections
#      the analysis reads
# Outputs (edm4eic, sizes, logs) in $EIC_DATA/slimtest. Last line SLIMTEST_DONE.
cd ~/private/eic/eic-B0-detector && source scripts/env.sh
export EIC_WORK=/tmp/$USER/slimtest_work
OUTDIR=$EIC_DATA/slimtest
rm -rf "$EIC_WORK"
mkdir -p "$EIC_WORK" "$OUTDIR"
cp "$EIC_DATA/msf_9x130_xl55_ab/gen/msf_9x130_xl55_ab_s700.hepmc" "$EIC_WORK/in.hepmc"
COLLECTIONS=MCParticles,MCScatteredElectrons,InclusiveKinematicsTruth,InclusiveKinematicsTruthBare,ScatteredElectronsTruth
COLLECTIONS+=,B0TrackerHits,B0TrackerRawHits,B0TrackerRawHitAssociations,B0TrackerRecHits
COLLECTIONS+=,B0TrackerCKFTrackAssociations,B0TrackerCKFTrackUnfilteredAssociations
COLLECTIONS+=,B0TrackerCKFTruthSeededTrackAssociations,B0TrackerCKFTruthSeededTrackUnfilteredAssociations
COLLECTIONS+=,ReconstructedParticles,ReconstructedChargedParticles,ReconstructedChargedParticleAssociations
COLLECTIONS+=,ReconstructedTruthSeededChargedParticles,ReconstructedTruthSeededChargedParticleAssociations
COLLECTIONS+=,ReconstructedElectrons,InclusiveKinematicsElectron

# chain <tag> <MINEKIN or ""> <OUTCOLL or "">
chain() {
  local tag=$1
  local sim_extra=()
  local reco_extra=()
  if [ -n "$2" ]; then
    sim_extra=(MINEKIN="$2")
  fi
  if [ -n "$3" ]; then
    reco_extra=(OUTCOLL="$3")
  fi
  local name=slim_$tag
  scripts/in_eic_shell.sh scripts/sim/ddsim_hepmc.sh GEO=epic-26.11.0 BEAM=9x130 IN="$EIC_WORK/in.hepmc" \
      OUT=$name.edm4hep.root XBOOST=0 SIMSEED=12345 "${sim_extra[@]}" > "$EIC_WORK/${tag}_sim.log" 2>&1
  if ! grep -q SIM_OK "$EIC_WORK/${tag}_sim.log"; then
    echo "$tag: SIM FAILED"
    return 1
  fi
  scripts/in_eic_shell.sh scripts/reco/eicrecon.sh GEO=epic-26.11.0 BEAM=9x130 RECO=container \
      IN="$EIC_WORK/$name/$name.edm4hep.root" OUT="$EIC_WORK/$name/$name.edm4eic.root" "${reco_extra[@]}" \
      > "$EIC_WORK/${tag}_reco.log" 2>&1
  if ! grep -q RECO_OK "$EIC_WORK/${tag}_reco.log"; then
    echo "$tag: RECO FAILED"
    return 1
  fi
  cp "$EIC_WORK/$name/$name.edm4eic.root" "$EIC_WORK/${tag}_sim.log" "$EIC_WORK/${tag}_reco.log" "$OUTDIR/"
  echo "$tag: sim $(du -m "$EIC_WORK/$name/$name.edm4hep.root" | cut -f1) MB, reco $(du -m "$EIC_WORK/$name/$name.edm4eic.root" | cut -f1) MB"
}

chain A "" "" &
pid_a=$!
chain B "100*MeV" "$COLLECTIONS" &
pid_b=$!
wait $pid_a
wait $pid_b
echo SLIMTEST_DONE
