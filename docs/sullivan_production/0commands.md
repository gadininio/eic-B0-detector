# Sullivan production chain: the commands, for one chunk and one job

A record of the commands for reading, **not for running**. It shows what runs where, with which arguments, and which files each step reads and creates. The same content as a shell file is in [`0commands.sh`](0commands.sh).

Everything is written out for the **third production** (`msf_9x130_xl55_3`, 2026-12-22), for **one generation chunk** (chunk 74) and **one simulation job** (file s2235). The other chunks and files differ only in these numbers. The real runs go through the scripts named in each step, which add checks, logs and the copies to EOS.

## Overview

One production = 63 generation chunks → about 1,410 files of 500 events → 1,410 simulation jobs.

| step | what | where | tool |
|---|---|---|---|
| 1 | generation, one job per chunk | condor | `eic_mesonsf_generator` + Sullivan reweighting and unweighting |
| 2 | combine the chunks, split into files | lxplus (pipeline) | `scripts/gen/msf_combine.py` |
| 3 | afterburner (beam effects) | lxplus (pipeline), eic-shell | `abconv` |
| 4 | simulation + reconstruction, one job per file, old and new B0 in parallel | condor, eic-shell | `ddsim` + `eicrecon` |
| 5 | analysis | lxplus | `scripts/make_results.sh 15` |

Steps 2–4 are run by `~/private/eic/logs/pipeline_xl55_3.sh` (detached on lxplus) once all chunks of step 1 are done.

**Paths**

| variable | value |
|---|---|
| `EIC_TOP` | `/afs/cern.ch/user/g/gninio/private/eic` |
| `EIC_REPO` | `$EIC_TOP/eic-B0-detector` |
| `EIC_DATA` | `/eos/user/g/gninio/eic` |
| `EIC_WORK` | the job's scratch folder (condor) or `/tmp/gninio/eic_work` (lxplus) |

**Software.** Generation and combining run outside the container, with ROOT from LCG_107 (`source scripts/env.sh; source "$EIC_ROOT_SETUP"`). The afterburner, `ddsim` and `eicrecon` run inside eic-shell (`$EIC_TOP/eic-shell`), with the eic_xl container pinned to the 2026-11-27 nightly snapshot (`$EIC_DATA/containers/eic_xl_nightly_2026-11-27.sqfs`, set in `scripts/env.sh`), started by `scripts/in_eic_shell.sh`.

## 1. Generation: one chunk

Condor cluster 21426637; chunk 74 of 74–136. Submitted once for all 63 chunks:

```bash
condor_submit -a SAMPLE=msf_9x130_xl55_3 -a NRAW=2000000 -a THMIN=5 -a THMAX=21 -a XLMIN=0.55 -a WMAX=1 \
    -a "queue CHUNK from seq 74 136 |" scripts/condor/msf_gen.sub
```

Each job runs `scripts/condor/msf_gen_job.sh 74 2000000 msf_9x130_xl55_3`, which calls `scripts/gen/msf_sullivan.sh` with these settings:

| setting | value | meaning |
|---|---|---|
| `NRAW` | 2000000 | raw generator events |
| `GSEED`, `RSEED` | 74, 74 | generator and unweighting seeds = chunk number |
| `NOUT`, `NPER` | -1, 0 | keep all accepted events, no splitting (done in step 2) |
| `THMIN`, `THMAX`, `XLMIN` | 5, 21, 0.55 | filter: Λ at 5–21 mrad with \(x_L > 0.55\) |
| `WMAX` | 1 | fixed maximum weight for the unweighting |
| defaults | `EE=9 EP=130 Q2MIN=1 Q2MAX=500 XMIN=1e-4 XMAX=1` | beams and kinematic range |
| `PREFIX`, `OUTDIR` | `msf_9x130_xl55_3_c74`, `$EIC_DATA/msf_9x130_xl55_3/gen/chunks` | output names |

It then does the following in the job's scratch folder.

### 1a. Generator, flat phase space

2 M raw \(e\,p \to e'\,K^+\Lambda\) events at 9×130 GeV, seed 74, x = 1e-4 to 1, \(Q^2\) = 1 to 500 GeV². The generator's own weight has no kaon flux.

```bash
root -l -b -q \
    -e 'gSystem->AddIncludePath("-I$EIC_TOP/eic_mesonsf_generator/src"); gROOT->ProcessLine(".L EIC_mesonMC_Lambda.cpp+");' \
    -e 'mainx(1e-4,1,1,500,74,2000000,130,9,false)' > gen.log
```

| reads | creates |
|---|---|
| `$EIC_TOP/eic_mesonsf_generator/src` (generator sources, cteq tables) | `OUTPUTS/k_lambda_crossing_*_hepmc.dat` (2 M raw events) |
| | `gen.log` (line `TRIALS_ALL <n>`: all trials, for the cross section) |

### 1b. Sullivan reweighting, filter and unweighting

`scripts/gen/msf_reweight.C`:

- **Weight** = Sullivan cross section (s-exponential kaon flux with Λ² = 1 GeV², IMParton kaon \(F_2\)) / sampling density.
- **Filter:** keep only events with a Λ at 5–21 mrad and \(x_L > 0.55\).
- **Unweighting:** keep an event with probability \(w / w_{max}\). \(w_{max} = 1\) for all chunks of all productions, so every kept event stands for the same cross section and the productions add up.

```bash
root -l -b -q -e 'gSystem->AddIncludePath("-I$EIC_TOP/tagged-Lambda-DIS");' \
    -e 'gROOT->ProcessLine(".L msf_reweight.C+");' \
    -e 'msf_reweight("OUTPUTS/k_lambda_crossing_..._hepmc.dat","msf_9x130_xl55_3_c74.hepmc",<TRIALS_ALL>,-1,74,130,9,1,500,1e-4,1,true,5,21,0.55,1)' \
    > reweight.log
```

| reads | creates |
|---|---|
| the raw events of 1a | `$EIC_DATA/msf_9x130_xl55_3/gen/chunks/msf_9x130_xl55_3_c74.hepmc` (~11,200 kept events) |
| `$EIC_TOP/tagged-Lambda-DIS` (IMParton grids) | `.../chunks/msf_9x130_xl55_3_c74_gen.txt` (generator and reweighting printout; line `MSF_SUMMARY`: nTrials, σ, σ_F = filtered cross section) |
| | `~/private/eic/condor_logs/msf_gen_msf_9x130_xl55_3_c74.21426637.{out,err}` (last line `MSF_DONE`) |

## 2. Combine the 63 chunks and split into 500-event files

Run by `pipeline_xl55_3.sh` on lxplus.

```bash
condor_wait ~/private/eic/condor_logs/msf_gen.21426637.log          # wait for all chunks
python3 scripts/gen/msf_combine.py $EIC_DATA/msf_9x130_xl55_3/gen/chunks $EIC_DATA/msf_9x130_xl55_3/gen \
    msf_9x130_xl55_3 500 2235
```

It checks that all chunks have the same \(w_{max}\) and combines the cross sections: \(\sigma_F = \sum_i \sigma_{F,i}\, N_{trials,i} / \sum_i N_{trials,i}\).

| reads | creates |
|---|---|
| `$EIC_DATA/msf_9x130_xl55_3/gen/chunks/msf_9x130_xl55_3_c{74..136}.hepmc` and `_gen.txt` | `$EIC_DATA/msf_9x130_xl55_3/gen/msf_9x130_xl55_3_s2235.hepmc`, ... (~1,410 files of 500 events) |
| | `$EIC_DATA/msf_9x130_xl55_3/gen/msf_9x130_xl55_3_gen.txt` (last line `MSF_COMBINED`: σ_F, nKept, nFiles; read by `make_results.sh` for the normalization) |

## 3. Afterburner: beam effects

Run by `pipeline_xl55_3.sh` on lxplus; `abconv` runs in eic-shell. The inputs are staged in `$EIC_WORK`, since EOS is not visible inside the container.

```bash
scripts/gen/afterburner.sh OUTDIR=$EIC_DATA/msf_9x130_xl55_3_ab/gen $EIC_DATA/msf_9x130_xl55_3/gen/msf_9x130_xl55_3_s*.hepmc
# inside eic-shell, per file:
abconv --preset=ip6_ep_130x9 -f hepmc3 --plot-off -o msf_9x130_xl55_3_ab_s2235 msf_9x130_xl55_3_s2235.hepmc
```

Applies the 25 mrad crossing angle, crab cavities, beam divergence and momentum spread, and vertex smearing.

| reads | creates |
|---|---|
| `$EIC_DATA/msf_9x130_xl55_3/gen/msf_9x130_xl55_3_s2235.hepmc` | `$EIC_DATA/msf_9x130_xl55_3_ab/gen/msf_9x130_xl55_3_ab_s2235.hepmc` |
| | `$EIC_DATA/msf_9x130_xl55_3_ab/gen/ab_logs/msf_9x130_xl55_3_ab_s2235.log` |

## 4. Simulation and reconstruction: one job = one file, old and new B0

`pipeline_xl55_3.sh` writes a queue file, one line per file, and submits all jobs at once. One queue line:

```text
9x130 2235 500 /eos/user/g/gninio/eic/msf_9x130_xl55_3_ab /eos/user/g/gninio/eic/msf_9x130_xl55_3_ab/gen/msf_9x130_xl55_3_ab_s2235.hepmc
```

```bash
condor_submit -a RECO=container -a OLD=epic_43f427e_n1127 -a NEW=epic-26.11.0 -a RTAG=nightly1127 \
    -a PREFIX=msf_9x130_xl55_3_ab -a XBOOST=0 -a KEEP_SIM=0 -a SLIM=1 \
    -a "queue BEAM,SEED,N,DEST,HEPMC from ~/private/eic/logs/queue_msf_9x130_xl55_3_ab.txt" scripts/condor/dis_lambda.sub
```

Each job (4 CPUs, flavour "workday") runs `scripts/condor/dis_lambda_job.sh 9x130 2235 500 $EIC_DATA/msf_9x130_xl55_3_ab`, which calls `scripts/production/dis_lambda_sample.sh` with these settings:

| setting | value | meaning |
|---|---|---|
| `OLD` | `epic_43f427e_n1127` | old B0: epic 43f427e, own build in `$EIC_TOP/epic_43f427e_n1127` |
| `NEW` | `epic-26.11.0` | new B0: epic 26.11.0, in the container |
| `RECO`, `RTAG` | `container`, `nightly1127` | EICrecon of the container; tag in the file name |
| `XBOOST` | 0 | no crossing-angle boost in ddsim (the afterburner applied it) |
| `SLIM` | 1 | ddsim keeps only secondaries above 100 MeV in the truth record; EICrecon writes only the 20 collections the analysis reads |
| `KEEP_SIM` | 0 | the simulation file stays in the job's scratch folder; only the reconstruction file goes to EOS |

### 4a. Input

The afterburned file is copied into the job's scratch folder (and a copy is kept with the outputs).

```bash
cp $EIC_DATA/msf_9x130_xl55_3_ab/gen/msf_9x130_xl55_3_ab_s2235.hepmc $EIC_WORK/msf_9x130_xl55_3_ab_s2235/
```

| creates |
|---|
| `$EIC_DATA/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_s2235.hepmc` |
| `$EIC_DATA/msf_9x130_xl55_3_ab/logs/msf_9x130_xl55_3_ab_s2235_gen.log` |

### 4b. Simulation, old B0

In eic-shell. The new B0 runs the same in parallel, with `source /opt/detector/epic-26.11.0/bin/thisepic.sh`.

```bash
source $EIC_TOP/epic_43f427e_n1127/install/bin/thisepic.sh
ddsim --compactFile $DETECTOR_PATH/epic_craterlake_9x130.xml \
    --inputFiles $EIC_WORK/msf_9x130_xl55_3_ab_s2235/msf_9x130_xl55_3_ab_s2235.hepmc \
    --numberOfEvents -1 \
    --part.minimalKineticEnergy 100*MeV \
    --part.userParticleHandler Geant4TVUserParticleHandler \
    --outputFile $EIC_WORK/msf_9x130_xl55_3_ab_old_s2235/msf_9x130_xl55_3_ab_old_s2235.edm4hep.root
```

There is no `--crossingAngleBoost` (`XBOOST=0`). No `--random.seed` is given, so ddsim uses its default seed in every job; the events differ because each job reads a different input file.

| creates |
|---|
| `msf_9x130_xl55_3_ab_old_s2235.edm4hep.root` (job scratch only, ~280 MB) |
| `$EIC_DATA/msf_9x130_xl55_3_ab/logs/msf_9x130_xl55_3_ab_old_s2235_sim.log` |

### 4c. Reconstruction, old B0

In eic-shell, with the same geometry.

```bash
eicrecon -Pjana:nevents=-1 -Pdd4hep:xml_files=$DETECTOR_PATH/epic_craterlake_9x130.xml \
    -Ppodio:output_collections=<the 20 collections below> \
    -Ppodio:output_file=$EIC_WORK/msf_9x130_xl55_3_ab_old_s2235/msf_9x130_xl55_3_ab_old_s2235.eicreconnightly1127.edm4eic.root \
    $EIC_WORK/msf_9x130_xl55_3_ab_old_s2235/msf_9x130_xl55_3_ab_old_s2235.edm4hep.root
```

The 20 collections written (`SLIM=1`):

| truth | B0 tracker | reconstructed |
|---|---|---|
| `MCParticles` | `B0TrackerHits` | `ReconstructedParticles` |
| `MCScatteredElectrons` | `B0TrackerRawHits` | `ReconstructedChargedParticles` |
| `InclusiveKinematicsTruth` | `B0TrackerRawHitAssociations` | `ReconstructedChargedParticleAssociations` |
| `InclusiveKinematicsTruthBare` | `B0TrackerRecHits` | `ReconstructedTruthSeededChargedParticles` |
| `ScatteredElectronsTruth` | `B0TrackerCKFTrackAssociations` | `ReconstructedTruthSeededChargedParticleAssociations` |
| | `B0TrackerCKFTrackUnfilteredAssociations` | `ReconstructedElectrons` |
| | `B0TrackerCKFTruthSeededTrackAssociations` | `InclusiveKinematicsElectron` |
| | `B0TrackerCKFTruthSeededTrackUnfilteredAssociations` | |

| reads | creates |
|---|---|
| the simulation file of 4b | `$EIC_DATA/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_old_s2235.eicreconnightly1127.edm4eic.root` (~18 MB, copied to EOS) |
| | `$EIC_DATA/msf_9x130_xl55_3_ab/logs/msf_9x130_xl55_3_ab_old_s2235_reco.log` |

The new B0 gives `.../msf_9x130_xl55_3_ab_new_s2235.eicreconnightly1127.edm4eic.root` the same way. The job printout is `~/private/eic/condor_logs/dis_9x130_s2235.<cluster>.{out,err}`; its last line is `ALL_OK` when both geometries are done.

## 5. Analysis

`scripts/make_results.sh 15` reads all `*_ab_{old,new}_s*.eicreconnightly1127.edm4eic.root` files of the three productions, and the `_gen.txt` summaries for the normalization. Its commands are in [`results/15_kaon_sullivan_combined3/0commands.sh`](../../results/15_kaon_sullivan_combined3/0commands.sh).
