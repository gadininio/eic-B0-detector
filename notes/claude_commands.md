# Commands run in Claude sessions

What each step was for is in `claude_log.md`. Commands run from the Mac go through `ssh lxplus '...'`; they are shown here as you'd type them on lxplus.

## 2026-11-02

### Connect / setup
```bash
ssh lxplus                      # 2FA once; connection reused for 8h
ssh -O exit lxplus              # close the master connection (e.g. to pick up X forwarding)
# ROOT on lxplus:
source /cvmfs/sft.cern.ch/lcg/views/LCG_107/x86_64-el9-gcc13-opt/setup.sh
```

### AFS quota investigation
```bash
fs listquota ~
cd ~ && du -sh .[!.]* * 2>/dev/null | sort -rh | head -30
du -sh private/* .cache/* .vscode-server/cli/servers/* | sort -rh
cat ~/.vscode-server/cli/servers/lru.json      # most recently used VS Code server first
```

### Cleanup (run by the user)
```bash
pip cache purge
rm -rf ~/.cache/pip ~/.cache/vscode-cpptools
rm -rf ~/.vscode-server/cli/servers            # user removed the whole folder
```

### EOS offload (cancelled; rerun later; rsync resumes where it stopped)
```bash
D=/eos/user/g/gninio/afs_offload/yytautauAnalysis
mkdir -p $D/Fitters/HGGfitter/run $D/hgam
rsync -a ~/private/yytautauAnalysis/Fitters/HGGfitter/run/yytautau $D/Fitters/HGGfitter/run/
rsync -a ~/private/yytautauAnalysis/hgam/build $D/hgam/
# verify before removing anything from AFS:
rsync -a --dry-run --itemize-changes ~/private/yytautauAnalysis/Fitters/HGGfitter/run/yytautau $D/Fitters/HGGfitter/run/
```

### lambda_b0: ROOT history found in ~/.root_hist
```cpp
TFile *_file0 = TFile::Open("lambda_b0.edm4hep.root")
.ls
events->Scan("MCParticles.PDG:MCParticles.endpoint.z", "MCParticles.PDG==3122", "", 20)
```

### lambda_b0: B0 tracker hits (rebuilt and tested)
In `~/private/eic/lambda_b0`, `root -l lambda_b0.edm4hep.root`:
```cpp
// which hit collections have hits, and in how many events
for (auto b : *events->GetListOfBranches()) { TString n = b->GetName(); if (n.Contains("Hit") && !n.BeginsWith("_")) cout << n << "  " << events->GetEntries(n + "@.size()>0") << endl; }

events->Print("*B0TrackerHits*")
events->GetEntries("B0TrackerHits@.size()>0")
events->Scan("B0TrackerHits.position.x:B0TrackerHits.position.y:B0TrackerHits.position.z:B0TrackerHits.eDep:_B0TrackerHits_particle.index", "", "", 20)
events->Draw("Length$(B0TrackerHits.position.z)")                  // hits per event
events->Draw("B0TrackerHits.position.z")                           // layer z positions
events->Draw("B0TrackerHits.position.y:B0TrackerHits.position.x", "", "colz")

// particle type that made each hit
events->Scan("B0TrackerHits.position.z:MCParticles.PDG[_B0TrackerHits_particle.index]", "", "", 20)
events->Draw("MCParticles.PDG[_B0TrackerHits_particle.index]>>h(5000,-2500,2500)")
events->Draw("MCParticles.generatorStatus[_B0TrackerHits_particle.index]")

// generator-level content (one Lambda per event)
events->Scan("MCParticles.PDG:MCParticles.generatorStatus:MCParticles.momentum.z", "MCParticles.generatorStatus!=0")
```

### lambda_b0: which B0 hits come from the Λ
Macro `~/private/eic/lambda_b0/b0_hit_origins.C`: follows each hit's MC particle up through its first parent and sorts hits into Λ daughter / deeper Λ descendant / not from Λ, by PDG code.
```bash
cd ~/private/eic/lambda_b0
root -l -b -q b0_hit_origins.C
```

# SSH FS workspace for lxplus eic
code ~/code/epic.code-workspace
# mount lxplus eic via sshfs, reusing the `ssh lxplus` master (no 2FA)
mkdir -p ~/mounts/lxplus-eic && sshfs -o volname=lxplus-eic,reconnect,ServerAliveInterval=30 lxplus:/afs/cern.ch/user/g/gninio/private/eic ~/mounts/lxplus-eic
umount ~/mounts/lxplus-eic
# (reverted) using SSH FS extension instead of the sshfs mount
umount ~/mounts/lxplus-eic && rmdir ~/mounts/lxplus-eic

# Notes sync (run on the Mac from ~/code/epic)
rsync -av lxplus:/afs/cern.ch/user/g/gninio/private/eic/notes/ notes/                  # lxplus notes -> local
rsync -av claude_log.md claude_commands.md lxplus:/afs/cern.ch/user/g/gninio/private/eic/notes/   # Claude logs -> lxplus

# lambda_b0: number of parents per MC particle (checks that following the first parent is enough)
# in ~/private/eic/lambda_b0, root -l lambda_b0.edm4hep.root
events->Draw("MCParticles.parents_end-MCParticles.parents_begin")

# lambda_b0: explore edm4eic file (in ~/private/eic/lambda_b0, root -l lambda_b0.edm4eic.root)
.ls
// non-empty collections, with number of events and total entries
for (auto b : *events->GetListOfBranches()) { TString n = b->GetName(); if (n.BeginsWith("_") || n.Contains("Contributions")) continue; Long64_t ne = events->GetEntries(n + "@.size()>0"); if (ne > 0) cout << n << "  events=" << ne << endl; }
events->SetScanField(0)
events->Scan("Entry$:ReconstructedTruthSeededChargedParticles.charge:ReconstructedTruthSeededChargedParticles.momentum.z", "ReconstructedTruthSeededChargedParticles@.size()>0")
events->Scan("Entry$:TrackerTruthSeedParameters.qOverP:TrackerTruthSeedParameters.theta", "TrackerTruthSeedParameters@.size()>0")
// where the generated Lambda ends (m)
events->Draw("MCParticles.endpoint.z/1000", "MCParticles.PDG==3122 && MCParticles.generatorStatus==1")

# check which epic commit the PR merge sits on (from the Mac)
curl -s https://api.github.com/repos/eic/epic/commits/ec774d8     # "parents" lists 43f427e
# B0 hit z layers (in ~/private/eic/lambda_b0, root -l lambda_b0.edm4hep.root)
events->Draw("B0TrackerHits.position.z>>hz(1200,5800,7000)")

# lambda_b0: Lambda mass from true daughter momenta
cd ~/private/eic/lambda_b0
root -l -b -q lambda_mass_truth.C        # prints per-event M(p pi-), decay counts; writes lambda_mass_truth.png

# which epic commit is inside the nightly eic-shell container
ls -d /cvmfs/singularity.opensciencegrid.org/eicweb/eic_xl:nightly/opt/software/linux-x86_64_v2/epic-git.*
ls -d /cvmfs/singularity.opensciencegrid.org/eicweb/eic_xl:*       # available container versions

# build epic main locally (on lxplus)
cd ~/private/eic
git clone --depth 1 https://github.com/eic/epic.git epic
cd epic
# (eic-shell -- bash -c "..." fails with "Illegal option --"; pipe the commands in instead)
printf "%s\n" "cd ~/private/eic/epic" "cmake -B build -S . -DCMAKE_INSTALL_PREFIX=install && cmake --build build -j8 && cmake --install build" | ../eic-shell > build.log 2>&1
# use it (inside eic-shell); skip this line to use the container's nightly epic instead
source ~/private/eic/epic/install/bin/thisepic.sh       # when piping commands into eic-shell, run `set --` first
echo $DETECTOR_PATH $DETECTOR_CONFIG        # should point to ~/private/eic/epic/install/share/epic

# rerun lambda_b0 with local epic main (on lxplus); script ~/private/eic/lambda_b0_main/run_sim.sh
cd ~/private/eic/lambda_b0_main
cat run_sim.sh | ../eic-shell > sim.log 2>&1
# EICrecon B0 hit threshold in main:
curl -s https://raw.githubusercontent.com/eic/EICrecon/main/src/detectors/B0TRK/B0TRK.cc | grep -n threshold
cat run_reco.sh | ../eic-shell > reco.log 2>&1        # eicrecon on the new simulation

# compare old vs new geometry: hits, seeds, tracks (on lxplus)
cd ~/private/eic
root -l -b -q compare_tracks.C          # defaults: lambda_b0/ vs lambda_b0_main/ edm4eic files

# build EICrecon main locally (on lxplus)
cd ~/private/eic
git clone --depth 1 https://github.com/eic/EICrecon.git EICrecon
cd EICrecon
printf "%s\n" "cd ~/private/eic/EICrecon" "cmake -B build -S . -DCMAKE_INSTALL_PREFIX=install -DCMAKE_BUILD_TYPE=Release && cmake --build build -j8 && cmake --install build" | ../eic-shell > build.log 2>&1
# what changed between the container EICrecon and main (from the Mac)
curl -s https://api.github.com/repos/eic/EICrecon/compare/a7bab3fad5b6b30d077e276137ddf1a58ef268e1...main

# reconstruct with local EICrecon main (on lxplus, in ~/private/eic)
(echo "DIR=lambda_b0 GEO=container"; cat run_reco_eicreconmain.sh) | ./eic-shell > lambda_b0/reco_eicreconmain.log 2>&1
(echo "DIR=lambda_b0_main GEO=local"; cat run_reco_eicreconmain.sh) | ./eic-shell > lambda_b0_main/reco_eicreconmain.log 2>&1
# compare container EICrecon vs main, per geometry (seed collection was renamed in main)
root -l -b -q 'compare_tracks.C("lambda_b0/lambda_b0.edm4eic.root","lambda_b0/lambda_b0.eicreconmain.edm4eic.root","TrackerTruthSeeds","B0TrackerTruthSeeds")'
root -l -b -q 'compare_tracks.C("lambda_b0_main/lambda_b0.edm4eic.root","lambda_b0_main/lambda_b0.eicreconmain.edm4eic.root","TrackerTruthSeeds","B0TrackerTruthSeeds")'

# Lambda mass from reconstructed B0 tracks, truth-matched (on lxplus, in ~/private/eic)
root -l -b -q 'lambda_mass_reco.C+("lambda_b0/lambda_b0.eicreconmain.edm4eic.root","lambda_b0/mass_reco")'          # old geometry
root -l -b -q 'lambda_mass_reco.C+("lambda_b0_main/lambda_b0.eicreconmain.edm4eic.root","lambda_b0_main/mass_reco")'  # new geometry
# per-track list (charge, p_reco, p_true, PDG, vertex z, match weight, tag) is printed; saved as <sample>/mass_reco.txt
# interactively, reco-to-MC link (in root -l <file>.edm4eic.root):
events->Scan("_ReconstructedTruthSeededChargedParticleAssociations_rec.index:_ReconstructedTruthSeededChargedParticleAssociations_sim.index:ReconstructedTruthSeededChargedParticleAssociations.weight", "ReconstructedTruthSeededChargedParticleAssociations@.size()>0")

# Geometrical B0 acceptance with a geantino gun (on lxplus, in ~/private/eic)
(echo "GEO=container N=5000 PART=geantino"; cat acceptance/run_acc.sh) | ./eic-shell > acceptance/sim_container.log 2>&1   # old geometry
(echo "GEO=local N=5000 PART=geantino"; cat acceptance/run_acc.sh) | ./eic-shell > acceptance/sim_local.log 2>&1           # new geometry
#   run_acc.sh = ddsim with the lambda_b0 gun settings, --gun.particle geantino, 100 GeV, and --filter.tracker "" (keep zero-energy hits)
cd acceptance
root -l -b -q 'b0_acceptance.C+("acc_geantino_container_5000.edm4hep.root","acc_container")'
root -l -b -q 'b0_acceptance.C+("acc_geantino_local_5000.edm4hep.root","acc_local")'
# local backup copies of the macros (on the Mac): ~/code/epic/macros/{b0_acceptance.C,run_acc.sh,lambda_mass_reco.C}
scp lxplus:private/eic/acceptance/{b0_acceptance.C,run_acc.sh} lxplus:private/eic/lambda_mass_reco.C macros/

# Lambda daughter acceptance (full simulation; on lxplus, in ~/private/eic)
root -l -b -q 'lambda_daughter_acceptance.C+("lambda_b0/lambda_b0.edm4hep.root","lambda_b0/daughter_acc")'
root -l -b -q 'lambda_daughter_acceptance.C+("lambda_b0_main/lambda_b0.edm4hep.root","lambda_b0_main/daughter_acc")'
# larger samples: 4 detached jobs (EOS is not visible inside eic-shell, so write to the node's /tmp; stay on the same lxplus node!)
mkdir -p /tmp/gninio_lambda_acc
for G in container local; do for S in 101 102; do
  nohup setsid bash -c "(echo \"GEO=$G N=500 SEED=$S\"; cat lambda_acc/run_lambda_acc.sh) | ./eic-shell > /tmp/gninio_lambda_acc/sim_${G}_s${S}.log 2>&1" >/dev/null 2>&1 < /dev/null &
done; done
grep -l SIM_OK /tmp/gninio_lambda_acc/sim_*.log      # which jobs finished
# daughter acceptance, now in ~/private/eic/lambda_acc (file pattern = several files combined)
cd ~/private/eic/lambda_acc
root -l -b -q 'lambda_daughter_acceptance.C+("../lambda_b0/lambda_b0.edm4hep.root","daughter_acc_old_100ev")'
root -l -b -q 'lambda_daughter_acceptance.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_local_s*.edm4hep.root","daughter_acc_new")'
root -l -b -q 'lambda_daughter_acceptance.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_container_s*.edm4hep.root","daughter_acc_old")'
# move finished samples from the node's /tmp to EOS (outside eic-shell)
cp /tmp/gninio_lambda_acc/lambda_*.edm4hep.root /eos/user/g/gninio/eic/lambda_acc/

# reconstruct the 1000-event samples (on lxplus, in ~/private/eic; detached, one work folder per job)
for N in container_s101 container_s102 local_s101 local_s102; do G=${N%_s*}
  nohup setsid bash -c "(echo \"GEO=$G NAME=$N\"; cat lambda_acc/run_reco_lambda_acc.sh) | ./eic-shell > /tmp/gninio_lambda_acc/reco_$N.log 2>&1" >/dev/null 2>&1 < /dev/null &
done
# same, with extra eicrecon options, e.g. no seed momentum smearing (key needs the "tracking:" plugin prefix)
nohup setsid bash -c "(echo \"GEO=local NAME=local_s101 TAG=_nosmear EXTRA=-Ptracking:B0TrackerTruthSeeds:MomentumSmear=0\"; cat lambda_acc/run_reco_lambda_acc.sh) | ./eic-shell > /tmp/gninio_lambda_acc/reco_local_s101_nosmear.log 2>&1" >/dev/null 2>&1 < /dev/null &
# acceptance + reconstruction efficiency (in ~/private/eic/lambda_acc)
root -l -b -q 'lambda_daughter_acceptance.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_local_s*.eicreconmain.edm4eic.root","daughter_acc_new")'
# where daughters are lost: seed -> CKF -> filter -> reco particle
root -l -b -q 'daughter_stage_efficiency.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_local_s*.eicreconmain.edm4eic.root")'
# tracking efficiency only (denominator = accepted daughters), plots trk_eff_*.png (in ~/private/eic/lambda_acc)
root -l -b -q 'daughter_stage_efficiency.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_container_s10?.eicreconmain.edm4eic.root","trk_eff_old")'
root -l -b -q 'daughter_stage_efficiency.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_local_s10?.eicreconmain.edm4eic.root","trk_eff_new")'
# 5 keV B0 threshold (on lxplus, in ~/private/eic); then the same macros on *_5keV files
for N in container_s101 container_s102 local_s101 local_s102; do G=${N%_s*}
  nohup setsid bash -c "(echo \"GEO=$G NAME=$N TAG=_5keV EXTRA=-PB0TRK:B0TrackerRawHits:threshold=5e-6\"; cat lambda_acc/run_reco_lambda_acc.sh) | ./eic-shell > /tmp/gninio_lambda_acc/reco_${N}_5keV.log 2>&1" >/dev/null 2>&1 < /dev/null &
done
# Lambda mass, 1000-event samples (in ~/private/eic/lambda_acc; macro moved here)
root -l -b -q 'lambda_mass_reco.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_container_s10?.eicreconmain.edm4eic.root","mass_reco_old_10keV")'
root -l -b -q 'lambda_mass_reco.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_local_s10?.eicreconmain.edm4eic.root","mass_reco_new_10keV")'
root -l -b -q 'lambda_mass_reco.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_local_s10?.eicreconmain_5keV.edm4eic.root","mass_reco_new_5keV")'
root -l -b -q 'lambda_mass_reco.C+("../lambda_b0/lambda_b0.eicreconmain.edm4eic.root","mass_reco_old_100ev",1)'   # 1 = print every track
# Lambda mass without truth matching (in ~/private/eic/lambda_acc)
root -l -b -q 'lambda_mass_notruth.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_local_s10?.eicreconmain_5keV.edm4eic.root","mass_notruth_new_5keV")'
root -l -b -q 'lambda_mass_notruth.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_container_s10?.eicreconmain.edm4eic.root","mass_notruth_old_10keV")'
# 3rd argument = min p(+)/p(-), default 2.5
# check of the p(+)/p(-) cut: true and reco momentum ratio (in ~/private/eic/lambda_acc)
root -l -b -q 'lambda_ratio_truth.C+("/eos/user/g/gninio/eic/lambda_acc/lambda_local_s10?.eicreconmain_5keV.edm4eic.root","ratio_new_5keV")'

## 2026-11-03 (paths above this line are the OLD layout; see README.md of the repository)

# repository working copy on lxplus
cd ~/private/eic/eic-B0-detector
scripts/make_results.sh                 # all results from /eos/user/g/gninio/eic (or e.g. scripts/make_results.sh 04 06)
nohup setsid scripts/production/lambda_sample.sh local lambda_new_s101 101 500 > /tmp/$USER/new_s101.log 2>&1 < /dev/null &
scripts/production/geantino_sample.sh local geantino_new_5000 5000
cd docs/report && latexmk -pdf report.tex; cd ../slides && latexmk -pdf slides.tex
# reach another lxplus node (e.g. its /tmp) from inside lxplus
ssh lxplus9116.cern.ch

# push the lxplus repo to GitHub through the Mac (lxplus key not on GitHub)
git clone lxplus:private/eic/eic-B0-detector pushclone && cd pushclone
git push git@github.com:gadininio/eic-B0-detector.git main
# on lxplus: record the pushed state without contacting GitHub
git update-ref refs/remotes/origin/main 54970c3 && git branch -u origin/main main

# lxplus -> GitHub over ssh (GitHub requires RSA >= 3072 bit; use ed25519)
ssh-keygen -t ed25519 -N "" -C "gadi.ninio@cern.ch lxplus" -f ~/.ssh/id_ed25519
cat ~/.ssh/id_ed25519.pub     # paste at https://github.com/settings/keys (Authentication Key)
ssh -T git@github.com         # "Hi gadininio! ..."
cd ~/private/eic/eic-B0-detector && git push

# ---- 2026-11-11: hit seeding (EICrecon#3116) ----
# build the PR, and the old geometry (container no longer has it)
scripts/build/build_eicrecon.sh EICrecon_pr3116 3116
scripts/build/build_epic.sh epic_43f427e 43f427e736223b963d02adefcda44bfa225d577b
# check what the container has now
printf '%s\n' 'ls -la /opt/detector/; eicrecon --version' | ~/private/eic/eic-shell
# re-reconstruct the 1000-event samples with the PR build (s101 and s102, old and new)
scripts/production/lambda_rereco.sh epic_43f427e lambda_old_s102 EICrecon_pr3116 eicreconpr3116
scripts/production/lambda_rereco.sh local        lambda_new_s102 EICrecon_pr3116 eicreconpr3116
# truth vs hit seeding on the same file
root -l -b -q 'macros/efficiency/lambda_tracking_efficiency.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s101.eicreconpr3116.edm4eic.root","te_hit",3,"hit")'
scripts/make_results.sh 07
# mass with truth- vs hit-seeded tracks, overlaid (same file)
root -l -b -q 'macros/mass/lambda_mass_seeding_compare.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconpr3116.edm4eic.root","results/07_hit_seeding/mass_seeding_compare_new")'

# ---- 2026-11-11: high-momentum Lambdas, 100-275 GeV ----
# simulate (PMIN/PMAX/SIM_ONLY are new in lambda_sample.sh), then hit-seeding reco; 2 x 500 ev per geometry
for s in 201 202; do for g in old new; do G=local; [ $g = old ] && G=epic_43f427e
  PMIN=100 PMAX=275 SIM_ONLY=1 scripts/production/lambda_sample.sh $G lambda_${g}_s$s $s 500 $EIC_DATA/lambda_100to275 &&
  scripts/production/lambda_rereco.sh $G lambda_${g}_s$s EICrecon_pr3116 eicreconpr3116 "" $EIC_DATA/lambda_100to275 &
done; done; wait
# acceptance / efficiency vs Lambda momentum, both seedings, 50-100 + 100-275 GeV together
root -l -b -q 'macros/efficiency/lambda_vs_momentum.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconpr3116.edm4eic.root,/eos/user/g/gninio/eic/lambda_100to275/lambda_new_s20?.eicreconpr3116.edm4eic.root","results/08_momentum/vs_momentum_new")'
scripts/make_results.sh 08
# update documents (first report/slides untouched)
for d in report_update slides_update; do (cd docs/$d && latexmk -pdf $d.tex); done

# ---- 2026-11-12: Lambda-tagged DIS (Pythia8, 18x275, Q2 > 1) ----
# campaign files on JLab xrootd are not reachable from lxplus (port 1094 closed):
timeout 10 bash -c "</dev/tcp/dtn-eic.jlab.org/1094" && echo open || echo closed
# generator test (inside eic-shell), then the chain: gen once -> sim + reco old/new
scripts/in_eic_shell.sh scripts/gen/gen_dis_lambda.sh N=10 SEED=3 OUT=t.hepmc
scripts/in_eic_shell.sh scripts/sim/ddsim_hepmc.sh GEO=local IN=/tmp/$USER/eic_work/t/t.hepmc N=5 OUT=t.edm4hep.root
scripts/production/dis_lambda_sample.sh 9 3 /tmp/$USER/dis_test        # smoke test
for s in 301 302; do nohup setsid scripts/production/dis_lambda_sample.sh $s 500 \
    > /tmp/$USER/dis_lambda_s$s.log 2>&1 < /dev/null & done
root -l -b -q 'macros/dis/lambda_dis.C+("/eos/user/g/gninio/eic/lambda_dis/dis_lambda_new_s30?.eicreconpr3116.edm4eic.root","results/09_dis/dis_new")'
# BNL xrootd works (JLab does not):
xrdfs root://epicxrd1.sdcc.bnl.gov:1095 ls /eic/EPIC/RECO/26.07.3/epic_craterlake/SIDIS/pythia6-lhapdf/1.1.0/ep_noradcor/9x130
scripts/production/campaign_fetch.sh /eic/EPIC/RECO/26.07.3/epic_craterlake/SIDIS/pythia6-lhapdf/1.1.0/ep_noradcor/9x130/x_1e-3to1e-2 100 $EIC_DATA/campaign/sidis_9x130
# own 9x130 production (BEAM selects generator energies and epic_craterlake_<BEAM>.xml)
BEAM=9x130 nohup setsid scripts/production/dis_lambda_sample.sh 401 500 > /tmp/$USER/dis_lambda_9x130_s401.log 2>&1 < /dev/null &
root -l -b -q 'macros/dis/lambda_dis.C+("/eos/user/g/gninio/eic/campaign/sidis_9x130/*.eicrecon.edm4eic.root","results/09_dis/campaign_sidis_9x130")'
scripts/make_results.sh 09
# when was EICrecon#2901 (B0 truth seeds for secondaries) merged?
curl -s https://api.github.com/repos/eic/EICrecon/pulls/2901 | python3 -c "import json,sys; print(json.load(sys.stdin)['merged_at'])"

## 2026-11-15: 9x130 with both seeds
```bash
# condor job status from its event log (works when condor_q is slow/empty)
grep -h -E "^(001|005|009|012) " ~/private/eic/condor_logs/dis.19773708.log
# rerun the 9x130 analysis only (same as make_results.sh 09, 9x130 part)
cd ~/private/eic/eic-B0-detector && source scripts/env.sh && source "$EIC_ROOT_SETUP"
for g in old new; do
  root -l -b -q "macros/dis/lambda_dis.C+(\"$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_${g}_s40?.eicreconpr3116.edm4eic.root\",\"results/09_dis/dis_9x130_$g\")"
done
# montage in a clean shell (no LCG)
montage dis_9x130_old.png dis_9x130_new.png -tile 1x2 -geometry +0+10 side_dis_9x130.png
```

## 2026-11-18: cleanup
```bash
rm -rf /eos/user/g/gninio/eic/condor_test   # 3-event condor test output
```

## 2026-11-18: one PDF per geometry (page 1 18x275, page 2 9x130)
```bash
cd results/09_dis
for g in old new; do pdfunite dis_$g.pdf dis_9x130_$g.pdf dis_${g}_geometry_18x275_9x130.pdf; done
```

## 2026-11-18: one PNG per geometry (replaces the PDF attempt)
```bash
cd results/09_dis   # clean shell (no LCG), montage needs its fonts
for g in old new; do montage dis_$g.png dis_9x130_$g.png -tile 1x2 -geometry +0+10 dis_${g}_geometry_18x275_9x130.png; done
```

## 2026-11-18: B0 sensitive area and straight-line coverage, old vs new geometry
```bash
D=b0geo; mkdir -p $D
for c in 43f427e ec774d8; do for f in compact/far_forward/B0_tracker.xml src/B0Tracker_geo.cpp; do
  curl -s -o $D/${c}_$(basename $f) https://raw.githubusercontent.com/eic/epic/$c/$f; done; done
python3 scripts/geometry/b0area.py $D    # areas per station, coverage (>= 3 stations) vs theta and phi
```
```bash
python3 scripts/geometry/b0area.py $D results/02_geometric_acceptance/b0_coverage_maps.png   # + coverage maps (matplotlib), also writes b0_coverage_maps_beamline.png
```

## 2026-11-19: everything on lxplus
```bash
# geometry files for scripts/geometry/b0area.py (once), then section 02 of make_results.sh runs it
D=$EIC_TOP/b0geo; mkdir -p $D
for c in 43f427e ec774d8; do for f in compact/far_forward/B0_tracker.xml src/B0Tracker_geo.cpp; do
  curl -s -o $D/${c}_$(basename $f) https://raw.githubusercontent.com/eic/epic/$c/$f; done; done
scripts/make_results.sh 10   # results/10_b0_geometry/b0_coverage_maps{,_beamline}.png (moved from 02 on 2026-11-19)
```

## Kaon SF: campaign Sullivan sample survey (2026-11-19)
```bash
source /cvmfs/sft.cern.ch/lcg/views/LCG_107/x86_64-el9-gcc13-opt/setup.sh
X="xrdfs root://epicxrd1.sdcc.bnl.gov:1095"
B=/eic/EPIC/RECO/26.07.3/epic_craterlake/EXCLUSIVE/MESON_SF_ABCONV/eicMesonSFGen-1.0.0/ep
for e in 5x41 10x100 9x130 9x275 18x275; do $X ls $B/$e; done
xrdcp -f root://epicxrd1.sdcc.bnl.gov:1095/$B/18x275/eicMesonSFGen-1.0.0_K+Lambda_ep_18x275_ab_run078.0014.eicrecon.edm4eic.root f.root
root -l -b -q "peek3.C(\"f.root\",275)"   # scratch macro in /tmp/gninio/ksf: Λ θ (beam frame), <x_L>, Λ end z
```

## Kaon SF: x_L vs θ, Sullivan vs Pythia DIS (2026-11-25)
```bash
source /cvmfs/sft.cern.ch/lcg/views/LCG_107/x86_64-el9-gcc13-opt/setup.sh
R=root://epicxrd1.sdcc.bnl.gov:1095; B=/eic/EPIC/RECO/26.07.3/epic_craterlake/EXCLUSIVE/MESON_SF_ABCONV/eicMesonSFGen-1.0.0/ep
F=$(xrdfs $R ls $B/9x130 | sed "s|^|$R/|" | tr "\n" " ")
root -l -b -q "macros/exploration/lambda_xl_theta.C(\"Sullivan 9x130\",\"$F\",130)"
D=$EIC_DATA/lambda_dis
root -l -b -q "macros/exploration/lambda_xl_theta.C(\"Pythia DIS 18x275\",\"$D/dis_lambda_old_s301.eicreconpr3116.edm4eic.root $D/dis_lambda_old_s302.eicreconpr3116.edm4eic.root\",275)"
```

## Kaon SF step 1: x_L > 0.6 on 9x130 (2026-11-25)
```bash
bash scripts/make_results.sh 11     # results/11_kaon_sf/dis_9x130_{old,new}_xl06{.txt,.png,_xl_t.png}
# single run: last argument = xLMin
root -l -b -q "macros/dis/lambda_dis.C+(\"$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_old_s40?.eicreconpr3116.edm4eic.root\",\"results/11_kaon_sf/dis_9x130_old_xl06\",3,2.5,0.6)"
```

## Kaon SF step 2: scattered electron (2026-11-25)
```bash
bash scripts/make_results.sh 11     # also results/11_kaon_sf/kin_9x130_{old,new}
root -l -b -q "macros/kaon/kaon_kinematics.C+(\"$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_old_s40?.eicreconpr3116.edm4eic.root\",\"results/11_kaon_sf/kin_9x130_old\")"
# collection IDs (EOS is not mounted in eic-shell: copy the file to /tmp first)
cp $EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_old_s401.eicreconpr3116.edm4eic.root /tmp/gninio/ksf/f9.root
echo "podio-dump /tmp/gninio/ksf/f9.root | grep -E \"ReconstructedChargedParticles|ScatteredElectrons\"" > /tmp/gninio/ksf/pd.sh
bash scripts/in_eic_shell.sh /tmp/gninio/ksf/pd.sh
# beam directions: campaign (afterburner) vs ours (ddsim --crossingAngleBoost)
root -l -b -q -e "auto f=TFile::Open(\"<file>\"); ((TTree*)f->Get(\"events\"))->Scan(\"MCParticles.PDG:MCParticles.momentum.x/abs(MCParticles.momentum.z)\",\"MCParticles.generatorStatus==4\",\"\",2);"
```

## Kaon SF step 3: HFS methods (2026-11-25)
```bash
bash scripts/make_results.sh 11     # kin_9x130_{old,new}: all methods, x_K
# arguments: files, outbase, xLMin=0.6, minRatio=2.5, mWin=0.010, yHybrid=0.05, yMin=0.01
root -l -b -q "macros/kaon/kaon_kinematics.C+(\"$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_old_s40?.eicreconpr3116.edm4eic.root\",\"results/11_kaon_sf/kin_9x130_old\",0.6,2.5,0.010,0.05,0.01)"
```

## Software rebuild in a pinned container and 9x130 production (2026-11-25)
```bash
# scripts/env.sh now exports SIF (nightly image of 2026-11-24); builds made in it
scripts/build/build_eicrecon.sh EICrecon_main_1125                     # main 378d6ae (with #3116)
scripts/build/build_epic.sh epic_43f427e_n1124 43f427e736223b963d02adefcda44bfa225d577b   # old B0
scripts/build/build_epic.sh epic_ec774d8_n1124 ec774d8fa33f02ec24fb5aa867c236af13b1f78a   # new B0
# smoke test
BEAM=9x130 RECO=EICrecon_main_1125 OLD=epic_43f427e_n1124 NEW=epic_ec774d8_n1124 RTAG=main1125 \
  scripts/production/dis_lambda_sample.sh 998 10 /tmp/gninio/smoke2
# production: 20 x 500 events, seeds 403-422
for s in $(seq 403 422); do printf "9x130 %d 500 default\n" $s; done > /tmp/gninio/queue_9x130.txt
condor_submit -a RECO=EICrecon_main_1125 -a OLD=epic_43f427e_n1124 -a NEW=epic_ec774d8_n1124 -a RTAG=main1125 \
  -a "queue BEAM,SEED,N,DEST from /tmp/gninio/queue_9x130.txt" scripts/condor/dis_lambda.sub   # cluster 20204682
condor_q 20204682 -totals; grep -l ALL_OK ~/private/eic/condor_logs/dis_9x130_s4*.20204682.out | wc -l
```

## Kaon SF on 10 000 events (2026-11-26)
```bash
bash scripts/make_results.sh 11     # includes *_10k (seeds 403-422, *.eicreconmain1125.edm4eic.root)
F10="$EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_old_s4??.eicreconmain1125.edm4eic.root"
root -l -b -q "macros/dis/lambda_dis.C+(\"$F10\",\"results/11_kaon_sf/dis_9x130_old_xl06_10k\",3,2.5,0.6)"
root -l -b -q "macros/kaon/kaon_kinematics.C+(\"$F10\",\"results/11_kaon_sf/kin_9x130_old_10k\")"
```

## Second 9x130 production (2026-11-29)
```bash
for s in $(seq 423 442); do printf "9x130 %d 500 default\n" $s; done > /tmp/gninio_queue2.txt
condor_submit -a RECO=EICrecon_main_1125 -a OLD=epic_43f427e_n1124 -a NEW=epic_ec774d8_n1124 -a RTAG=main1125 \
  -a "queue BEAM,SEED,N,DEST from /tmp/gninio_queue2.txt" scripts/condor/dis_lambda.sub          # cluster 20349860
bash scripts/make_results.sh 11      # *_10k (seeds 403-422, explicit list) and *_20k (s4?? = 403-442)
```

## Expected precision, electron finding (2026-11-29)
```bash
# kaon_sensitivity.C(files, outbase, nGen, sigma_nb, lumi_fb=10, xLMin=0.6, yMin=0.01, yMax=0.95, yHybrid=0.05, mWin=0.010,
#                    minRatio=2.5, electron="truth"|"reco", method="hybrid"|"electron")
# nGen = all generated DIS events (sum of GEN_SUMMARY "generated" in $EIC_DATA/lambda_dis_9x130/logs/*_gen.log)
root -l -b -q "macros/kaon/kaon_sensitivity.C+(\"$F20\",\"results/11_kaon_sf/sens_9x130_old_20k\",307297,482.8)"
root -l -b -q "macros/kaon/kaon_sensitivity.C+(\"$F20\",\"results/11_kaon_sf/sens_9x130_old_20k_recoe\",307297,482.8,10,0.6,0.01,0.95,0.05,0.010,2.5,\"reco\")"
root -l -b -q "macros/kaon/kaon_kinematics.C+(\"$F20\",\"results/11_kaon_sf/kin_9x130_old_20k_recoe\",0.6,2.5,0.010,0.05,0.01,\"reco\")"
root -l -b -q "macros/kaon/electron_id.C+(\"<10 files>\",\"results/11_kaon_sf/electron_id_9x130_old\")"
# never load kaon_kinematics.C and kaon_sensitivity.C in the same ROOT session (duplicate names with KaonKin.h)
```

## Sullivan sample: generator, reweighting, unweighting (2026-11-30)
```bash
cd ~/private/eic
git clone --branch v1.0.0 --depth 1 https://github.com/JeffersonLab/eic_mesonsf_generator.git   # patched: ./OUTPUTS, TRIALS_ALL, ln Q2
git clone --depth 1 https://github.com/rong-wang-impcas/tagged-Lambda-DIS.git                    # IMParton kaon F2 grids
mkdir -p /tmp/gninio/msf/OUTPUTS && cd /tmp/gninio/msf
ln -sfn ~/private/eic/eic_mesonsf_generator/src/cteq-tbls cteq-tbls
for f in ~/private/eic/tagged-Lambda-DIS/grid_*.dat; do ln -sfn $f .; done
source /cvmfs/sft.cern.ch/lcg/views/LCG_107/x86_64-el9-gcc13-opt/setup.sh
S=~/private/eic/eic_mesonsf_generator/src
root -l -b -q -e "gSystem->AddIncludePath(\"-I$S\"); gROOT->ProcessLine(\".L $S/EIC_mesonMC_Lambda.cpp+\");" \
  -e "mainx(0.0001,1.0,1.0,500.0,23456,1000000,130.0,9.0,false)"            # prints TRIALS_ALL 9220587
cp ~/private/eic/eic-B0-detector/scripts/gen/msf_reweight.C .
root -l -b -q -e "gSystem->AddIncludePath(\"-I$HOME/private/eic/tagged-Lambda-DIS\");" -e "gROOT->ProcessLine(\".L msf_reweight.C+\");" \
  -e "msf_reweight(\"OUTPUTS/<..>_hepmc.dat\",\"test_unw.hepmc\",9220587,10000,1,130,9,1,500,1e-4,1,true,3,25)"   # 2.38941 nb
# -> $EIC_DATA/msf_9x130/gen/msf_9x130_10000.hepmc, split into msf_9x130_s501..520.hepmc (500 events each, python)
```

## Container snapshot and old-B0 build in the 11-27 nightly (2026-11-30)
```bash
N=/cvmfs/singularity.opensciencegrid.org/.images/9f/28b30659de303f27ed3d968e68bda7fd2c571bd91bb9d1155d775a14a95dd1
SIF=$N scripts/build/build_epic.sh epic_43f427e_n1127 43f427e736223b963d02adefcda44bfa225d577b
mksquashfs $N /tmp/gninio/eic_xl_nightly_2026-11-27.sqfs -e var/tmp -processors 8 -no-progress -comp gzip   # 141 min, 4.7 GB
cp /tmp/gninio/eic_xl_nightly_2026-11-27.sqfs $EIC_DATA/containers/        # scripts/env.sh: SIF defaults to it
```

## Sullivan sample: simulation and reconstruction, without and with the afterburner (2026-11-30)
```bash
# without afterburner (ddsim --crossingAngleBoost -0.025)
for s in $(seq 501 520); do printf "9x130 %d 500 %s %s\n" $s "$EIC_DATA/msf_9x130" "$EIC_DATA/msf_9x130/gen/msf_9x130_s$s.hepmc"; done > /tmp/gninio_qmsf.txt
condor_submit -a RECO=container -a OLD=epic_43f427e_n1127 -a NEW=epic-26.11.0 -a RTAG=nightly1127 -a PREFIX=msf_9x130 \
  -a "queue BEAM,SEED,N,DEST,HEPMC from /tmp/gninio_qmsf.txt" scripts/condor/dis_lambda.sub             # cluster 20353352
# afterburner (inside eic-shell; ip6_ep_130x9 == ip6_ep_130x10, hidden presets of abconv 0.2.1)
for s in $(seq 501 520); do abconv --preset=ip6_ep_130x10 -f hepmc3 --plot-off -o msf_9x130_ab_s$s msf_9x130_s$s.hepmc; done
# -> $EIC_DATA/msf_9x130_ab/gen/; then ddsim without boost (XBOOST=0)
for s in $(seq 501 520); do printf "9x130 %d 500 %s %s\n" $s "$EIC_DATA/msf_9x130_ab" "$EIC_DATA/msf_9x130_ab/gen/msf_9x130_ab_s$s.hepmc"; done > /tmp/gninio_qab.txt
condor_submit -a RECO=container -a OLD=epic_43f427e_n1127 -a NEW=epic-26.11.0 -a RTAG=nightly1127 -a PREFIX=msf_9x130_ab -a XBOOST=0 \
  -a "queue BEAM,SEED,N,DEST,HEPMC from /tmp/gninio_qab.txt" scripts/condor/dis_lambda.sub             # cluster 20353449
condor_wait -num 20 ~/private/eic/condor_logs/dis.20353449.log     # reliable; condor_q sometimes returns nothing
```

## Sullivan analysis and comparisons (2026-11-30)
```bash
bash scripts/make_results.sh 12      # everything in results/12_kaon_sullivan:
#  lambda_dis.C (x_L > 0.6) on msf_9x130 and msf_9x130_ab; kaon_kinematics.C; kaon_sensitivity.C electron method
#  (0.05 < y_e < 0.95; Sullivan nGen 10000, sigma 2.38941 nb; Pythia 307297, 482.8 nb), truth / reco e;
#  sens_combine.py (S = Sullivan, B = Pythia); compare_acc.C (Pythia vs Sullivan, lumis 0.6365 / 4.185 pb-1;
#  Sullivan without vs with afterburner); compare_ab.C (resolution with nominal beams, |t| beam / detector parts)
python3 macros/kaon/sens_combine.py <sullivan_sens.txt> <pythia_sens.txt> <outbase> "<label>"
```
