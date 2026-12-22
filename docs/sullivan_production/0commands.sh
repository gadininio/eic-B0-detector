#!/bin/bash
# docs/sullivan_production/0commands.sh
#
# RECORD of the commands of the Sullivan production chain, for reading, NOT for running: what runs where, with which
# arguments, and which files each step reads and creates. Everything is written out for the third production
# (msf_9x130_xl55_3, 2026-12-22) and for ONE generation chunk (chunk 74) and ONE simulation job (file s2235); the other
# chunks and files differ only in these numbers. The real runs go through the scripts named in each step (they add
# checks, logs and the copies to EOS).
#
# The chain (each production = 63 generation chunks -> ~1,410 files of 500 events -> 1,410 simulation jobs):
#   1. generation (condor, one job per chunk)       eic_mesonsf_generator + Sullivan reweighting/unweighting
#   2. combine the chunks, split into files          msf_combine.py                  (on lxplus, by the pipeline)
#   3. afterburner (beam effects)                    abconv in eic-shell              (on lxplus, by the pipeline)
#   4. simulation + reconstruction (condor, one job per file, old and new B0 in parallel)  ddsim + eicrecon in eic-shell
#   5. analysis                                       scripts/make_results.sh 15  (see results/15_*/0commands.sh)
# Steps 2-4 are run by ~/private/eic/logs/pipeline_xl55_3.sh (detached on lxplus) once all chunks of step 1 are done.
#
# Paths:  EIC_TOP=/afs/cern.ch/user/g/gninio/private/eic   EIC_REPO=$EIC_TOP/eic-B0-detector
#         EIC_DATA=/eos/user/g/gninio/eic                  EIC_WORK=job scratch (condor) or /tmp/gninio/eic_work (lxplus)
# Software: generation and combining outside the container (ROOT from LCG_107: source scripts/env.sh;
#   source "$EIC_ROOT_SETUP"); afterburner, ddsim and eicrecon inside eic-shell ($EIC_TOP/eic-shell, the eic_xl
#   container pinned to the 2026-11-27 nightly snapshot), started by scripts/in_eic_shell.sh.


# ===== 1. Generation: one chunk (condor cluster 21426637, chunk 74 of 74-136) =====
# Submitted once for all 63 chunks (CHUNK = 74 ... 136):
condor_submit -a SAMPLE=msf_9x130_xl55_3 -a NRAW=2000000 -a THMIN=5 -a THMAX=21 -a XLMIN=0.55 -a WMAX=1 \
    -a "queue CHUNK from seq 74 136 |" scripts/condor/msf_gen.sub
# Each job runs scripts/condor/msf_gen_job.sh 74 2000000 msf_9x130_xl55_3, i.e. scripts/gen/msf_sullivan.sh with
#   NRAW=2000000 GSEED=74 RSEED=74 NOUT=-1 NPER=0 PREFIX=msf_9x130_xl55_3_c74 OUTDIR=$EIC_DATA/msf_9x130_xl55_3/gen/chunks
#   THMIN=5 THMAX=21 XLMIN=0.55 WMAX=1 (and the defaults EE=9 EP=130 Q2MIN=1 Q2MAX=500 XMIN=1e-4 XMAX=1),
# which does, in the job's scratch folder:

# --- 1a. the generator, flat phase space: 2 M raw e p -> e' K+ Lambda events at 9x130 GeV, seed 74
#         (x 1e-4..1, Q2 1..500 GeV2; the generator's own weight has no kaon flux)
root -l -b -q -e 'gSystem->AddIncludePath("-I$EIC_TOP/eic_mesonsf_generator/src"); gROOT->ProcessLine(".L EIC_mesonMC_Lambda.cpp+");' \
    -e 'mainx(1e-4,1,1,500,74,2000000,130,9,false)' > gen.log
# reads:   $EIC_TOP/eic_mesonsf_generator/src (generator sources, cteq tables)
# creates: OUTPUTS/k_lambda_crossing_*_hepmc.dat   (2 M raw events)
#          gen.log                                 (line TRIALS_ALL <n>: all trials, for the cross section)

# --- 1b. Sullivan reweighting, generator-level filter and unweighting (scripts/gen/msf_reweight.C)
#         weight = Sullivan cross section (s-exponential kaon flux, Lambda^2 = 1 GeV2, IMParton kaon F2) / sampling density;
#         keep only Lambda at 5-21 mrad with x_L > 0.55; keep an event with probability w / WMAX (WMAX = 1 for all chunks
#         of all productions, so every kept event stands for the same cross section and the productions add up)
root -l -b -q -e 'gSystem->AddIncludePath("-I$EIC_TOP/tagged-Lambda-DIS");' -e 'gROOT->ProcessLine(".L msf_reweight.C+");' \
    -e 'msf_reweight("OUTPUTS/k_lambda_crossing_..._hepmc.dat","msf_9x130_xl55_3_c74.hepmc",<TRIALS_ALL>,-1,74,130,9,1,500,1e-4,1,true,5,21,0.55,1)' \
    > reweight.log
# reads:   the raw events of 1a; $EIC_TOP/tagged-Lambda-DIS (IMParton grids)
# creates: $EIC_DATA/msf_9x130_xl55_3/gen/chunks/msf_9x130_xl55_3_c74.hepmc       (~11,200 kept events)
#          $EIC_DATA/msf_9x130_xl55_3/gen/chunks/msf_9x130_xl55_3_c74_gen.txt     (generator + reweighting printout;
#                                                         line MSF_SUMMARY: nTrials, sigma, sigma_F = filtered cross section)
#          ~/private/eic/condor_logs/msf_gen_msf_9x130_xl55_3_c74.21426637.{out,err}   (last line MSF_DONE)


# ===== 2. Combine the 63 chunks and split into 500-event files (pipeline_xl55_3.sh, on lxplus) =====
condor_wait ~/private/eic/condor_logs/msf_gen.21426637.log          # wait for all chunks
python3 scripts/gen/msf_combine.py $EIC_DATA/msf_9x130_xl55_3/gen/chunks $EIC_DATA/msf_9x130_xl55_3/gen msf_9x130_xl55_3 500 2235
# checks that all chunks have the same wmax; sigma_F = sum_i sigma_F,i * nTrials_i / sum_i nTrials_i
# reads:   $EIC_DATA/msf_9x130_xl55_3/gen/chunks/msf_9x130_xl55_3_c{74..136}.hepmc and _gen.txt
# creates: $EIC_DATA/msf_9x130_xl55_3/gen/msf_9x130_xl55_3_s2235.hepmc ... (~1,410 files of 500 events)
#          $EIC_DATA/msf_9x130_xl55_3/gen/msf_9x130_xl55_3_gen.txt   (last line MSF_COMBINED: sigma_F, nKept, nFiles;
#                                                                     read by make_results.sh for the normalization)


# ===== 3. Afterburner: beam effects (pipeline_xl55_3.sh, on lxplus; abconv in eic-shell) =====
scripts/gen/afterburner.sh OUTDIR=$EIC_DATA/msf_9x130_xl55_3_ab/gen $EIC_DATA/msf_9x130_xl55_3/gen/msf_9x130_xl55_3_s*.hepmc
# inside eic-shell, per file (inputs staged in $EIC_WORK, since EOS is not visible in the container):
abconv --preset=ip6_ep_130x9 -f hepmc3 --plot-off -o msf_9x130_xl55_3_ab_s2235 msf_9x130_xl55_3_s2235.hepmc
# 25 mrad crossing angle, crab cavities, beam divergence and momentum spread, vertex smearing
# reads:   $EIC_DATA/msf_9x130_xl55_3/gen/msf_9x130_xl55_3_s2235.hepmc
# creates: $EIC_DATA/msf_9x130_xl55_3_ab/gen/msf_9x130_xl55_3_ab_s2235.hepmc
#          $EIC_DATA/msf_9x130_xl55_3_ab/gen/ab_logs/msf_9x130_xl55_3_ab_s2235.log


# ===== 4. Simulation and reconstruction: one job = one file, old and new B0 (pipeline_xl55_3.sh submits all) =====
# Queue file ~/private/eic/logs/queue_msf_9x130_xl55_3_ab.txt, one line per file, e.g.
#   9x130 2235 500 /eos/user/g/gninio/eic/msf_9x130_xl55_3_ab /eos/user/g/gninio/eic/msf_9x130_xl55_3_ab/gen/msf_9x130_xl55_3_ab_s2235.hepmc
condor_submit -a RECO=container -a OLD=epic_43f427e_n1127 -a NEW=epic-26.11.0 -a RTAG=nightly1127 \
    -a PREFIX=msf_9x130_xl55_3_ab -a XBOOST=0 -a KEEP_SIM=0 -a SLIM=1 \
    -a "queue BEAM,SEED,N,DEST,HEPMC from ~/private/eic/logs/queue_msf_9x130_xl55_3_ab.txt" scripts/condor/dis_lambda.sub
# Each job (4 CPUs, "workday") runs scripts/condor/dis_lambda_job.sh 9x130 2235 500 $EIC_DATA/msf_9x130_xl55_3_ab,
# i.e. scripts/production/dis_lambda_sample.sh 2235 500 $EIC_DATA/msf_9x130_xl55_3_ab with BEAM=9x130 and the settings
# above. Old B0 = epic 43f427e (own build $EIC_TOP/epic_43f427e_n1127), new B0 = epic 26.11.0 (in the container);
# EICrecon of the container. SLIM=1: ddsim keeps only secondaries above 100 MeV in the truth record, EICrecon writes
# only the 20 collections the analysis reads. KEEP_SIM=0: the simulation file stays in the job scratch.

# --- 4a. input: the afterburned file is copied into the job scratch
cp $EIC_DATA/msf_9x130_xl55_3_ab/gen/msf_9x130_xl55_3_ab_s2235.hepmc $EIC_WORK/msf_9x130_xl55_3_ab_s2235/
# creates: $EIC_DATA/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_s2235.hepmc (copy kept with the outputs)
#          $EIC_DATA/msf_9x130_xl55_3_ab/logs/msf_9x130_xl55_3_ab_s2235_gen.log

# --- 4b. simulation, old B0 (in eic-shell; the new B0 runs the same in parallel with epic-26.11.0)
source $EIC_TOP/epic_43f427e_n1127/install/bin/thisepic.sh       # new B0: source /opt/detector/epic-26.11.0/bin/thisepic.sh
ddsim --compactFile $DETECTOR_PATH/epic_craterlake_9x130.xml \
    --inputFiles $EIC_WORK/msf_9x130_xl55_3_ab_s2235/msf_9x130_xl55_3_ab_s2235.hepmc \
    --numberOfEvents -1 \
    --part.minimalKineticEnergy 100*MeV \
    --part.userParticleHandler Geant4TVUserParticleHandler \
    --outputFile $EIC_WORK/msf_9x130_xl55_3_ab_old_s2235/msf_9x130_xl55_3_ab_old_s2235.edm4hep.root
# no --crossingAngleBoost (XBOOST=0: the afterburner already applied the crossing angle); no --random.seed is given,
# so ddsim uses its default seed
# creates: msf_9x130_xl55_3_ab_old_s2235.edm4hep.root (job scratch only, ~280 MB)
#          $EIC_DATA/msf_9x130_xl55_3_ab/logs/msf_9x130_xl55_3_ab_old_s2235_sim.log

# --- 4c. reconstruction, old B0 (in eic-shell, same geometry)
eicrecon -Pjana:nevents=-1 -Pdd4hep:xml_files=$DETECTOR_PATH/epic_craterlake_9x130.xml \
    -Ppodio:output_collections=MCParticles,MCScatteredElectrons,InclusiveKinematicsTruth,InclusiveKinematicsTruthBare,ScatteredElectronsTruth,B0TrackerHits,B0TrackerRawHits,B0TrackerRawHitAssociations,B0TrackerRecHits,B0TrackerCKFTrackAssociations,B0TrackerCKFTrackUnfilteredAssociations,B0TrackerCKFTruthSeededTrackAssociations,B0TrackerCKFTruthSeededTrackUnfilteredAssociations,ReconstructedParticles,ReconstructedChargedParticles,ReconstructedChargedParticleAssociations,ReconstructedTruthSeededChargedParticles,ReconstructedTruthSeededChargedParticleAssociations,ReconstructedElectrons,InclusiveKinematicsElectron \
    -Ppodio:output_file=$EIC_WORK/msf_9x130_xl55_3_ab_old_s2235/msf_9x130_xl55_3_ab_old_s2235.eicreconnightly1127.edm4eic.root \
    $EIC_WORK/msf_9x130_xl55_3_ab_old_s2235/msf_9x130_xl55_3_ab_old_s2235.edm4hep.root
# reads:   the simulation file of 4b
# creates: $EIC_DATA/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_old_s2235.eicreconnightly1127.edm4eic.root   (~18 MB; copied to EOS)
#          $EIC_DATA/msf_9x130_xl55_3_ab/logs/msf_9x130_xl55_3_ab_old_s2235_reco.log
# and the same for the new B0: .../msf_9x130_xl55_3_ab_new_s2235.eicreconnightly1127.edm4eic.root
# Job printout: ~/private/eic/condor_logs/dis_9x130_s2235.<cluster>.{out,err} (last line ALL_OK when both geometries are done)


# ===== 5. Analysis =====
# scripts/make_results.sh 15 reads all *_ab_{old,new}_s*.eicreconnightly1127.edm4eic.root files of the three productions
# and the _gen.txt summaries (normalization); its commands are in results/15_kaon_sullivan_combined3/0commands.sh.
