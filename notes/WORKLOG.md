# Work log (chronological)

What was tried, decisions and their reasons, questions and answers, by date. Results and how to reproduce them:
`SUMMARY.md`. Until 2026-12-09 this file was `claude_log.md`; the commands file `claude_commands.md` was folded into
the "Reproducing" section of the summary.

## 2026-11-02

### Connecting to lxplus
- No SSH key called "lxplus" exists. `~/.ssh/config` has a host alias `lxplus` (user `gninio`) that reuses one 2FA login for 8h (ControlMaster).
- Connected through the existing master connection, landing on `lxplus956.cern.ch`.

### AFS quota at 96%
- Quota is 10 GB; 9.6 GB was used.
- Largest items: `~/.cache/pip` 1.7G, `~/.cache/vscode-cpptools` 1.5G, `~/.vscode-server/cli/servers` 1.9G (3 old versions, plus a failed `.staging` install of a 4th), `private/yytautauAnalysis/Fitters/HGGfitter/run/yytautau` 1.5G, `private/yytautauAnalysis/hgam/source/HGamCore` 922M, `private/yytautauAnalysis/hgam/build` 636M.
- Plan: (1) clear pip and cpptools caches, (2) remove old VS Code servers, (3) move fit outputs and hgam build to EOS.
- Steps 1 and 2: Claude Code's permission check blocked the deletions over ssh. **The user ran them themselves.** This removed all of `~/.vscode-server/cli/servers` (VS Code downloads it again on the next connection). Usage went from 96% to **46%**.
- Step 3: started an `rsync -a` to `/eos/user/g/gninio/afs_offload/yytautauAnalysis/`. **Cancelled at the user's request** (to rerun later). A partial copy (~1.2G) remains on EOS. Nothing was removed from AFS.

### ROOT commands on lambda_b0
- Wanted: the ROOT commands from about two weeks earlier that looked at tracker hits in `~/private/eic/lambda_b0/lambda_b0.edm4hep.root`.
- Not recoverable. `~/.root_hist` has no dates and is truncated; its only lambda_b0 lines are an `MCParticles` scan for PDG 3122. No saved Claude transcript or lxplus script contains them. The file was also regenerated on 2026-11-02 at 10:11.
- Rebuilt the commands instead (see `claude_commands.md`).

### lambda_b0 tracker hits
- The sample is a **single-Λ particle gun**: 100 events, each with one generated Λ (PDG 3122, status 1) with p_z of about 50–100 GeV, pointing forward.
- The central tracker collections (`SiBarrelHits`, `VertexBarrelHits`, `TrackerEndcapHits`) are empty. Tracker hits are in **`B0TrackerHits`** (77 of 100 events, 1478 hits), in layers at z ≈ 5900, 6170, 6440 and 6710 mm.
- Hits by particle type: e⁺ 538, e⁻ 280, π⁻ 269, p 218, π⁺ 95, n 36, γ 21, K± 14, μ± 6, ³He 1. No hit comes from a generator-level particle; all are from particles Geant4 produced.
- Hits traced back through parent particles (macro `~/private/eic/lambda_b0/b0_hit_origins.C`):
  - 392 hits from **direct Λ daughters**: π⁻ 182, p 171, π⁺ 26, K± 11, n 2.
  - 1086 hits from **deeper Λ descendants** (e.g. all 818 e± hits, 87 π⁻, 47 p).
  - 0 hits not from a Λ. Expected, since the Λ is the only generated particle.
  - Direct daughters that are not p or π⁻ (π⁺, K, n) point to Λ hadronic interactions in material rather than decays. Not yet verified.

### X forwarding
- Added `ForwardX11 yes` and `ForwardX11Trusted yes` (equivalent to `ssh -XY`) to the `lxplus` alias. XQuartz is installed on the Mac.
- Takes effect only after the master connection is restarted (`ssh -O exit lxplus`, then `ssh lxplus` with 2FA).

### Open items
- Rerun the EOS offload (`rsync -a` resumes where it stopped); verify; remove AFS originals only with approval.
- Restart the lxplus master connection to get graphics.

## 2026-11-02 — SSH FS workspace for lxplus eic
- Created ~/code/epic.code-workspace (same pattern as jettagger.code-workspace): local `epic` + `ssh://lxplus/afs/cern.ch/user/g/gninio/private/eic` via the SSH FS extension (Kelvin.vscode-sshfs), keyboard-interactive login (password + 2FA).
- Switched: the SSH FS extension (ssh2 library) can't reuse the OpenSSH ControlMaster, so I mounted with the command-line sshfs instead (`lxplus:` alias, reuses the master, no 2FA) at ~/mounts/lxplus-eic. The workspace now opens that path.
- Reverted to the SSH FS extension (ssh://lxplus/... in epic.code-workspace) at the user's request; it is fast but logs in separately (password + 2FA). Unmounted and removed ~/mounts/lxplus-eic.

## 2026-11-02 — Notes sync
- Copied lxplus `~/private/eic/notes` (log.md + 3 screenshots) to local `~/code/epic/notes`.
- Copied `claude_log.md` and `claude_commands.md` into lxplus `~/private/eic/notes`. Both copies are kept in sync after each update.
- One-way copies only (no `--delete`), so nothing is removed on either side.

## 2026-11-02 — What "direct Λ daughter" / "further down the chain" mean
The macro `b0_hit_origins.C` starts at the MC particle that made each B0 hit and steps back through its parents in `MCParticles` until it reaches the Λ. The categories count generations between that particle and the Λ:
- **Direct Λ daughter:** the particle's parent is the Λ itself, so it was created where the Λ ended, in its decay (Λ → p π⁻ or n π⁰) or in a collision of the Λ with detector material. Example: the decay proton crosses the B0 tracker and leaves a hit.
- **Further down the chain** (called "Lambda descendant" in the macro output): the Λ is a grandparent or older ancestor. Example: Λ → p π⁻; the π⁻ hits material and makes a π⁰; π⁰ → γγ; one γ converts to e⁺e⁻; the e⁺ leaves the hit. That e⁺ is four generations below the Λ.
- So the 392 direct hits are mostly the decay p and π⁻ themselves. The 1086 others come from what the Λ and its products went on to produce in the material, mainly e± showers.

Caveats:
- **Saved particles only.** The simulation doesn't save every low-energy secondary. A hit made by an unsaved particle is assigned to its nearest saved ancestor. That's why 36 hits are assigned to neutrons, which leave no charge trail themselves. Some "direct" hits were really made further down the chain.
- **First parent only.** The macro follows only each particle's first parent. Checked: in this file the 100 generated Λs have no parent and all 840,146 other particles have exactly one, so nothing is missed.

## 2026-11-02 — Goal: reconstruct the Λ mass from tracks
Plan, step by step. Step 1: explore the reconstruction file `~/private/eic/lambda_b0/lambda_b0.edm4eic.root`.

### Step 1: explore lambda_b0.edm4eic.root
- Trees: `events` (100 entries), `metadata`, `runs`, `podio_metadata`. Same 100 events as the edm4hep file; `MCParticles` is copied in.
- **B0 tracker:** hits are reconstructed (`B0TrackerRecHits`: 1416 hits in 76 events), but there are only **4 tracks in 3 events** (`B0TrackerCKFTruthSeededTracks`, `ReconstructedTruthSeededChargedParticles`). Only truth-seeded B0 tracking ran; there is no realistic-seeded B0 track collection.
- Truth seeds (`TrackerTruthSeeds`) exist in only **4 events** (39, 53, 58, 85), always 2 per event: one negative with p ≈ 5–14 GeV and one positive with p ≈ 50–65 GeV (from q/p), consistent with Λ → p π⁻. The other 96 events got no seed, so no B0 track could be built. Likely reason, not verified: the truth seeder only takes certain MC particles (e.g. generator-level or near the IP), and the Λ daughters come from Geant4 (generatorStatus 0).
- Reconstructed B0 charged particles: event 39 (+, p_z 57.9 GeV), event 53 (−, 14.0 GeV and +, 65.6 GeV), event 85 (+, 57.6 GeV). PDG = 0 (no PID). **Only event 53 has both a + and a − track**, which is one Λ mass candidate.
- Central tracker: almost only noise hits (`SiBarrel*`, `SiEndcap*` NoiseRawHits); 1 track in the whole file. Expected, since the Λs go forward.
- Where the generated Λ ends (`MCParticles.endpoint.z`, generatorStatus 1): 32 within 2 m, 31 at 2–5 m, 37 at 5–9 m. The B0 tracker layers are at z ≈ 5.9–6.7 m, so many Λs end inside or past it, which leaves too little lever arm for tracking.
- Pitfall: `PDG==3122` without `generatorStatus==1` also counts secondary Λs from material interactions (179 entries instead of 100).

### Implication for the goal
With the reconstruction as it was run, the file gives about one Λ candidate from reco tracks. Options are listed in the chat; nothing has been decided yet.

### Only 4 tracks: bug or physics? (checked against eic/epic PR #1194)
- **PR #1194** ("B0_tracker: realistic geometry with AC-LGAD staves", merged 2026-11-01 as `ec774d8`; read from the GitHub page, not the diff) is a **geometry** change: realistic 4-station B0 tracker, a fix for the B0 exit window built 8 mm thick instead of 4 mm, and a lower B0 digitization threshold in EICrecon (5 keV). It says explicitly that B0 tracking is still **truth-seeded only**; realistic B0 seeding is tracked in eic/EICrecon#2930.
- **Our files predate it.** They were made with epic `43f427e` (from the fieldmap symlinks in `lambda_b0/fieldmaps`). The GitHub compare shows that commit is 1 commit behind `ec774d8`, i.e. main just before the PR merged. So they have the old B0 geometry and the 8 mm window.
- **Why only 4 events have tracks (from the data):** Λs that end before z = 0.5 m: events 15 (z = 61 mm), 39 (13), 85 (94), 53 (190), 58 (197), 90 (269), 82 (317), 95 (407), 63 (443). The seeded events are exactly 39, 53, 58, 85: all 4 Λs ending at z < 200 mm except event 15, and none beyond. This points to the truth seeder only accepting particles produced within about 20 cm of the IP. Event 15 is probably Λ → n π⁰ (no charged daughters). Neither the cut value nor event 15's decay mode has been checked yet.
- **Conclusion:** the 4 tracks are a **reconstruction limitation (truth-seeding vertex cut), not physics**. PR #1194 does not change seeding, so rerunning with it alone would not fix it.

### Is the detector configuration "main" with PR #1194?
- The build used is labelled `main`, but it is main **as of epic commit `43f427e`** (30 Oct 2026; path `/opt/software/.../epic-git.43f427e..._main-...`, seen through the `lambda_b0/fieldmaps` symlinks).
- On GitHub, the PR merge commit `ec774d8` (1 Nov 2026 14:36 UTC) has exactly one parent, `43f427e`. So the build is main from just **before** the merge.
- The B0 hits agree: 4 layers, each about 6 mm wide in z (5896–5902, 6166–6172, 6435–6442, 6706–6712 mm). That fits the old single-plane-per-station geometry; the new one has sensors on both faces of each station. Not proven, but it agrees with the commit evidence.
- To use the PR: a software build from main after 1 Nov 2026 14:36 UTC is needed (e.g. a newer eic-shell nightly). Not yet checked which build is available.

### Step 2: Λ mass from true momenta
Macro `~/private/eic/lambda_b0/lambda_mass_truth.C` (on `lambda_b0.edm4eic.root`): for the generated Λ, looks at its direct daughters and computes M(p π⁻) from their true momenta at production. Plot saved to `lambda_b0/lambda_mass_truth.png`.
- **Λ → p π⁻: 45 events. Λ → n π⁰: 27. Other: 28.** p π⁻ is 62.5% of decays, close to the expected 64%.
- **"Other" = the Λ hit material before decaying** (6–134 daughters). These end at z ≈ 5.8, 6.9–7.1, 7.9, 8.1 and 8.5 m, i.e. in the B0/forward region material.
- **M(p π⁻) = 1.115683 GeV for every event** (RMS 1.5e-8 GeV), exactly the PDG value. Expected: the simulation conserves energy and momentum exactly at the decay, with PDG masses. So this only checks the mass code and the daughter lookup, not the detector.
- The p π⁻ decays are spread from z = 13 mm to 7.3 m. The 4 seeded events (39, 53, 58, 85) are all p π⁻ decays at z < 200 mm. Event 90 (p π⁻ at 269 mm) has no seed, consistent with a ~20 cm cut in the truth seeder. Event 15 (Λ ending at 61 mm, no seed) is in neither the p π⁻ nor the 'other' list, so it is Λ → n π⁰. That confirms the earlier guess.

### Which version am I using? (clarified)
- `main` is a moving branch. PR #1194 was developed on `b0_trackers_realistic_geometry`, merged into main on 1 Nov 2026 14:36 UTC (merge commit `ec774d8`), and that branch was deleted. The PR is now only in main.
- The software comes from `~/private/eic/eic-shell` (ORGANIZATION=eicweb, CONTAINER=eic_xl, VERSION=nightly → `/cvmfs/singularity.opensciencegrid.org/eicweb/eic_xl:nightly`). That container holds epic main at `43f427e` (30 Oct), the commit just before the merge.
- As of 2026-11-02 the nightly container on CVMFS **still** has `43f427e`, so it does not contain the PR yet.
- Ways to get it: wait until the CVMFS nightly shows a commit after `ec774d8`, or build epic main yourself inside eic-shell and source its setup script.

### Local epic build: where, how big, reversible?
- The nightly epic is built by the EIC developers into the `eic_xl:nightly` container on CVMFS (shared and read-only), so it uses no AFS space.
- Installed epic in the container is 114 MB (measured). GitHub repo is 114 MB with full history; a shallow clone is smaller. The build folder is probably a few hundred MB (estimate). Total for a local build is roughly 0.3–0.5 GB. AFS is at 53% (4.9 GB free).
- Reversible: a local build is only used in a shell where `source <install>/bin/thisepic.sh` is run. Without it, eic-shell uses the container's epic. Record which geometry each output file was simulated with.

### Building epic main locally (~/private/eic/epic)
- Shallow-cloned `eic/epic` main into `~/private/eic/epic`. HEAD = `ec774d8` (the PR #1194 merge, 2026-11-01). Clone is 3.4 MB.
- Build and install inside eic-shell (nightly container, which provides DD4hep/Geant4): `cmake -B build -S . -DCMAKE_INSTALL_PREFIX=install`, `cmake --build build -j8`, `cmake --install build`. Log in `~/private/eic/epic/build.log`.
- First attempt with `../eic-shell -- bash -c "..."` did nothing ("Illegal option --"): the container's entrypoint `/opt/local/bin/eic-shell` runs `bash -c "$@"`, so `--` reaches bash. It works by piping the commands on stdin: `printf '%s\n' cmd1 cmd2 | ../eic-shell`.
- To use it: inside eic-shell, `source ~/private/eic/epic/install/bin/thisepic.sh`. Without that line, the container's epic (43f427e) is used.
- **Build OK** (no errors). `build/` 75 MB, `install/` 23 MB. AFS at 54%.
- Checked: after `source install/bin/thisepic.sh`, `DETECTOR_PATH` = `~/private/eic/epic/install/share/epic` (before: the container's `epic-git.43f427e…`). The installed `B0_tracker.xml` has staves, and `beampipe_hadron_B0.xml` passes `B0Win_thickness/2` (the 8→4 mm window fix). So the PR #1194 geometry is installed.
- Pitfall when **piping** commands into eic-shell: it passes `--norc --noprofile` as arguments, so `thisepic.sh` (which takes its first argument as the detector config) set `DETECTOR_CONFIG=--norc`. Fix: run `set --` before sourcing. Then `DETECTOR_CONFIG=epic` → `epic.xml`. Interactive eic-shell has no arguments, so this does not apply there. Piped mode also prints a harmless "Illegal option --".
- Not yet checked: which detector config the original lambda_b0 files used. The rerun should use the same config, to compare like with like.

### Rerun lambda_b0 with epic main (PR #1194 geometry)
- Original commands (from the user): `source /opt/detector/epic-main/bin/thisepic.sh` (= container epic `43f427e`), geometry `epic_craterlake_18x275.xml`, ddsim Λ gun with 100 events, p 50–100 GeV, θ 8–18 mrad uniform, `--crossingAngleBoost -0.025`, seed 42, `Geant4TVUserParticleHandler`; then `eicrecon` with defaults.
- Container EICrecon: `a7bab3f` (main, 30 Oct 2026).
- **B0 hit threshold is still 10 keV** in EICrecon main (`src/detectors/B0TRK/B0TRK.cc`, `B0TrackerRawHits` `.threshold = 10.0 * dd4hep::keV`). The 5 keV change for the thinner PR #1194 sensors is not merged; the last B0TRK commit is 2026-09-02.
- **Relevant open EICrecon PRs:** #3028 "B0TripletSeeding: dedicated hit seeding for the B0 tracker" (realistic B0 seeding, would remove the truth-seed ~20 cm limitation) and #2926 "Add ChargedLambdaReconstruction: far-forward Lambda -> p pi- candidates".
- Started the rerun in a new folder `~/private/eic/lambda_b0_main` (originals untouched): `run_sim.sh` = same ddsim command with the local epic build. Log in `sim.log`.
- **Simulation OK** (~85 s for 100 events); `sim.log` confirms it used `~/private/eic/epic/install/share/epic/epic_craterlake_18x275.xml`.
- **Old vs new (edm4hep):** event 0 has the same generated Λ, but from event 1 on they differ (the new geometry changes how random numbers are used during simulation). So compare statistically, not event by event.
  - B0 layers: old z ≈ 5896, 6166, 6435, 6706 mm; new ≈ 5844, 6266, 6595, 6873 mm (grouped with ≤3 mm gaps; the two faces per station are not resolved yet).
  - Events with B0 hits: 77 → 64. B0 hits: 1478 → 651. Consistent with the PR's smaller active area and open electron side.
- Started reconstruction: `run_reco.sh` (same eicrecon command, local geometry, default 10 keV B0 threshold). Log in `reco.log`.
- **Reconstruction OK** (`RECO_OK`). Errors in `reco.log` such as "No beam protons found" / "No beam electrons found" (ForwardOffM, LOWQ2) are expected for a particle gun with no beam particles.
- **New geometry, old EICrecon:** `B0TrackerRecHits` 593 hits in 64 events (old: 1416 in 76). `TrackerTruthSeeds`: 4 seeds in 2 events. B0 tracks: **1** (old: 4). The seeding cut still limits it.

### EICrecon PR #2926 (ChargedLambdaReconstruction), https://github.com/eic/EICrecon/pull/2926
- Open, by DraTeots, opened 2026-08-30; changes requested (veprbl, wdconinc wants existing secondary vertex finders used); merge conditions listed by mdiefent on 2026-10-03.
- Pairs positive with negative tracking particles under the p/π⁻ mass hypothesis, with cuts on opening angle, pair polar angle, DCA of two straight lines (+ z of the midpoint as decay-vertex proxy), momentum asymmetry, and mass window ±25 MeV. Keeps all passing pairs.
- Inputs: `ReconstructedChargedParticles` (+ RP, OffM) → `ReconstructedChargedLambdas`; `ReconstructedTruthSeededChargedParticles` (+ RP, OffM) → `ReconstructedTruthSeededChargedLambdas`.
- Their validation (9x130, 2000 events): stock truth seeding → 7 Λ; **truth-seed vertex acceptance opened to 30 m → 118 Λ (110 truth-matched)**, peak μ = 1117 MeV, σ = 8.6 MeV. Real seeding → 0 (no B0 real seeding yet).

### Seeding cut confirmed, and already fixed in EICrecon main
- `TrackParamTruthInitConfig.h` defaults: `maxVertexX = 80 mm`, `maxVertexY = 80 mm`, **`maxVertexZ = 200 mm`** (= the ~20 cm cut inferred from data), `minMomentum = 100 MeV`, `useVertexAsPerigee = false`.
- **EICrecon PR #2901** (merged 2026-10-31 14:25 UTC as `3909334`), "TrackParamTruthInit: implement relaxed mode to include secondaries in B0TrackerTruthSeeds": adds a dedicated `B0TrackerTruthSeeds` with `maxVertexX/Y = 240 mm`, `maxVertexZ = 6000 mm`, `maxEtaBackward = 0`, `useVertexAsPerigee = true` (seed anchored at the decay vertex).
- The container's EICrecon `a7bab3f` is from 2026-10-30 22:57 UTC, i.e. **before #2901**. Same situation as epic #1194: fixed in main, not yet in the nightly container. Likely the "tracking fix" the user remembered (#1194 is the geometry).

### Step 3: old vs new geometry: hits, seeds, tracks
Macro `~/private/eic/compare_tracks.C` (run in `~/private/eic`). Both use the container EICrecon `a7bab3f` (old truth seeder, `maxVertexZ` = 200 mm, B0 threshold 10 keV). Old = epic `43f427e`, new = epic `ec774d8` (PR #1194). 100 events each.

| | old: events / total | new: events / total |
|---|---|---|
| B0 sim hits | 77 / 1478 | 64 / 651 |
| B0 rec hits | 76 / 1416 | 64 / 593 |
| truth seeds | 4 / 8 | 2 / 4 |
| B0 CKF tracks | 3 / 4 | 1 / 1 |
| B0 charged particles (+ / −) | 3 / 4 (3 + / 1 −) | 1 / 1 (1 + / 0 −) |
| central CKF tracks | 1 / 1 | 0 / 0 |
| events with both + and − | 1 | 0 |
| Λ ending at z < 200 mm (seedable) | 5 | 3 |
| Λ ending at z < 6 m | 70 | 71 |

- Hits: the new geometry has ~56% fewer B0 sim hits and 16% fewer events with hits (smaller active area, open electron side; fewer secondaries likely).
- Tracks: 4 → 1. **Not a meaningful comparison:** the number of seeds is set by how many Λs end within 200 mm (5 vs 3, a statistical fluctuation, since the events differ after event 0). Track counts of 1–4 carry no information about PR #1194's tracking performance.
- For a real comparison of tracks: relaxed B0 truth seeding (EICrecon #2901) and/or many more events.

### Building EICrecon main locally (~/private/eic/EICrecon)
- Shallow clone of `eic/EICrecon` main: HEAD `8b44cae` (2026-11-01 23:42 UTC), 14 MB. Building inside eic-shell: `cmake -B build -S . -DCMAKE_INSTALL_PREFIX=install -DCMAKE_BUILD_TYPE=Release`, `cmake --build build -j8`, `cmake --install build`. Log in `~/private/eic/EICrecon/build.log`. AFS at 56% before the build.

### Container EICrecon (a7bab3f) vs main (8b44cae): only 3 commits
1. `3909334` **#2901** "TrackParamTruthInit: implement relaxed mode to include secondaries in B0TrackerTruthSeeds", the change that matters:
   - Before: one truth seeder `TrackerTruthSeeds` (vertex |x|,|y| < 80 mm, |z| < 200 mm), split by θ into central and B0 seeds.
   - After: two seeders. `CentralTrackerTruthSeeds` keeps the old cuts. New `B0TrackerTruthSeeds` uses |x|,|y| < 240 mm, z < 6000 mm, forward only, and `UseVertexAsPerigee = true`.
   - `UseVertexAsPerigee`: the seed reference point is the true production vertex, instead of a back-extrapolation to the beam axis near z = 0. For daughters produced metres downstream (with the 25 mrad crossing angle), the old back-extrapolation put the seed far away and made the CKF propagate many metres, which "degrades or eliminates CKF efficiency".
   - `CKFTracking.cc`: the CKF starting surface is now the seed's perigee point instead of always (0,0,0).
   - Known limitation (from the PR): the final track parameters are still extrapolated to a perigee at (0,0,0), which "will not always work for the secondaries".
   - **Breaking change in the output:** `TrackerTruthSeeds` / `TrackerTruthSeedParameters` are no longer written; replaced by `CentralTrackerTruthSeeds(Parameters)` and `B0TrackerTruthSeeds(Parameters)`. `compare_tracks.C` must use the new names for main-reconstructed files.
2. `f509210` #3075: CI only (builds against older stable releases).
3. `8b44cae` #3081: CALOROC digitization (keep first TOA in a 25 ns bin), calorimeter timing only, not relevant here.
- Not in main: the 5 keV B0 threshold, B0 realistic seeding (#3028, open), ChargedLambdaReconstruction (#2926, open).
- **EICrecon build OK:** `build/` 142 MB, `install/` 48 MB (smaller than the 1–2 GB I had guessed). AFS at 58%. Use it inside eic-shell with `source ~/private/eic/EICrecon/install/bin/eicrecon-this.sh` (after `set --` when piping). `eicrecon --version` prints `0.0.0-unknown` because a shallow clone has no tags.

### Step 4: reconstruct both samples with EICrecon main
- Script `~/private/eic/run_reco_eicreconmain.sh` (pipe into eic-shell with `DIR=... GEO=container|local` as the first line). Output `lambda_b0.eicreconmain.edm4eic.root` in each sample folder; the original reco files are untouched. Logs: `reco_eicreconmain.log`.
- Pitfalls hit: (1) `which` inside the container is a small script that fails on the arguments eic-shell passes ("Illegal option --"), which with `set -e` aborted the script; use `command -v`. (2) My first rerun raced with the fix (two runs started in parallel, one read the script before it was edited). (3) My edit of `compare_tracks.C` through nested quoting put a real newline into a `printf` string; ROOT then got stuck at 100% CPU in error recovery instead of failing. I rewrote the macro cleanly. Lesson: write macros from a local heredoc, not through nested ssh/python quoting, and run ROOT under `timeout`.

| | old geom.: container reco → main reco | new geom.: container reco → main reco |
|---|---|---|
| B0 rec hits (events / total) | 76 / 1416 → 76 / 1416 | 64 / 593 → 64 / 593 |
| truth seeds | 4 / 8 → **61 / 650** | 2 / 4 → **59 / 504** |
| B0 tracks | 3 / 4 → **45 / 77** | 1 / 1 → **30 / 44** |
| positive / negative tracks | 3 / 1 → 48 / 29 | 1 / 0 → 27 / 17 |
| events with both + and − | 1 → **18** | 0 → **14** |

- **EICrecon #2901 is the big effect:** about 20× more B0 tracks in the old geometry and 44× in the new. Hits are unchanged (same simulation, same digitization), so all of the gain comes from seeding.
- Seeds per event are many (~10): the relaxed B0 seeder takes every charged MC particle above 100 MeV with a vertex in its window, including shower secondaries, not just p and π⁻. Tracks are therefore not all Λ daughters; truth matching is needed.
- The old geometry still gives more tracks than the new (77 vs 44; 18 vs 14 events with + and −). That fits the PR's lower acceptance, but this is 100 events, different Λs after event 0, and the 10 keV threshold (5 keV intended for the thinner sensors) is not applied. Not a firm conclusion.

### Q: which EICrecon did we use, and is PR #2926 in it?
- Container: EICrecon `a7bab3f`. Local build: plain main `8b44cae`. The only relevant difference is **#2901** (B0 truth seeding, see above).
- **#2926 (ChargedLambdaReconstruction) was NOT used:** it is still open, so it is not in main. The Λ mass below is computed by hand; #2926 could serve as a cross-check later.

### Step 5: truth-matched B0 tracks → M(p π⁻) from reconstructed momenta
- Macro `~/private/eic/lambda_mass_reco.C` (args: input file, output basename). Reads `ReconstructedTruthSeededChargedParticles` (reco momentum, charge) and `ReconstructedTruthSeededChargedParticleAssociations` (`_rec.index` → reco particle, `_sim.index` → MCParticles, `weight` = fraction of shared hits; the highest weight is used).
- A track counts as a **Λ daughter** if its MC particle's first parent is the generated Λ (generatorStatus 1) **and that Λ has exactly 2 daughters**. Without the second condition, Λs that interacted in material near z ≈ 5.8 m (events 38 and 49, old geometry) had their collision products (π±, K⁺) tagged as "π⁻ from Λ". Fixed.
- Mass: p and π⁻ PDG masses with reconstructed 3-momenta. Also histogrammed: all (+,−) pairs without truth (+ = p, − = π⁻ hypothesis). Output: `<sample>/mass_reco.png`, full per-track list in `<sample>/mass_reco.txt`.

| (EICrecon main reco) | old geometry (`lambda_b0`) | new geometry (`lambda_b0_main`) |
|---|---|---|
| reco tracks | 77 | 44 |
| matched p from Λ / π⁻ from Λ / other | 33 / 16 / 28 | 27 / 16 / 1 |
| events with matched p + π⁻ | 12 | 14 |
| M(p π⁻) mean / RMS | 1.1161 / 0.0050 GeV | 1.1189 / 0.0136 GeV (1.1155 / 0.0059 without event 96) |
| Δp/p of matched daughters, mean / RMS | 0.000 / 0.043 | 0.002 / 0.026 |
| all (+,−) pairs | 41 (12 signal + tail up to 1.27 GeV) | 14 (= the signal pairs) |

- **The Λ peak is there** at the PDG value 1.1157 GeV, about 5–6 MeV wide, with 12–14 Λs out of 100 generated.
- Outliers: event 96 (new geometry), π⁻ measured 12.4 GeV vs true 7.3 GeV → M = 1.164 GeV. Event 62 (old geometry): proton 2% low → M = 1.103 GeV.
- **"Other" tracks: 28 in the old geometry vs 1 in the new.** These are shower secondaries (e±, π±, p) starting at z ≈ 5.80–5.97 m, i.e. in the material in front of and inside the B0 tracker. The new geometry (PR #1194, thinner exit window, 8 → 4 mm) makes far fewer, so the untruthed (+,−) pairs in the new geometry are already clean. Likely explanation, not checked in detail.
- Momentum resolution is better in the new geometry (2.6% vs 4.3% RMS), which fits less material. Low statistics.
- Caveat: reco momenta are taken at the track parameters as written; #2901 says these are extrapolated to a perigee at (0,0,0), which may bias secondaries. The good mass peak suggests the effect is small here.

### Q: what does "truth seeds (events / total)" mean?
- **Seed:** a starting guess for a track (position, direction, momentum, charge) that the track finder (ACTS CKF) uses to look for hits layer by layer. The fit that comes out of the CKF is the track; the seed is only where the search starts.
- **Truth seed:** a seed made from the true MC particle (true vertex, momentum and charge from `MCParticles`), not from the hits. EICrecon makes one for each MC particle that passes the seeder's cuts. In main, `B0TrackerTruthSeeds` keeps charged particles with p > 100 MeV, going forward, with a vertex inside |x|,|y| < 240 mm, z < 6000 mm. The realistic alternative builds seeds from hit triplets (#3028, open).
- **events / total:** events = how many of the 100 events have at least one seed; total = number of seeds summed over all events. Example: 61 / 650 = 61 events have seeds, 650 seeds in all (about 11 per seeded event).
- Seeds ≠ tracks: a seed becomes a track only if the CKF finds enough hits along it. 650 seeds → 77 tracks, because most seeded particles are soft shower particles, or never cross enough B0 layers.

### Step 6: geometrical B0 acceptance, θ = 8–18 mrad, 25 mrad crossing angle
- Question was asked as "2.5 mrad"; the sample uses `--crossingAngleBoost -0.025` = **25 mrad**, so 25 mrad was used.
- Method: ddsim **geantino** gun (straight line, no field, no interactions = pure geometry), same angles, `uniform` distribution and crossing-angle boost as the Λ sample, 100 GeV, 5000 events per geometry. Default ddsim tracker filter `edep1kev` drops geantino hits: needs `--filter.tracker ""` (`None` is rejected: "Filter(s) 'None' are not registered", and then no hit collections are written at all).
- Folder `~/private/eic/acceptance/`: `run_acc.sh` (pipe into eic-shell with `GEO=container|local N=5000 PART=geantino` first), `b0_acceptance.C`, plots `acc_container.png` / `acc_local.png`. Files are small (~4 MB per 5000 events).
- Layers = hit z positions grouped (gap > 50 mm starts a new layer). Angles are w.r.t. the proton beam axis (crossing rotation undone). `uniform` in ddsim is flat in θ here (ratio of events 13–18 / 8–13 mrad = 1.02).

| | old geometry (container epic 43f427e) | new geometry (epic main ec774d8, PR #1194) |
|---|---|---|
| ≥ 1 layer | 95.8 % | 83.5 % |
| **≥ 3 layers** (enough for a track) | **95.3 %** | **70.1 %** |
| all 4 layers | 93.2 % | 66.9 % |
(statistical error 0.3–0.7 %)

- Old geometry: 100 % up to θ = 15 mrad. Losses only at θ > 15 mrad on the side towards the electron beam (θx > +15 mrad, φ ≈ 0).
- New geometry: a **cut-out of about ±45° in φ around φ = 0** (θx > ~+8 mrad), i.e. on the side of the electron beam pipe, which passes through the B0 region. Almost nothing is accepted there. Elsewhere ≈ 85–100 %, with extra losses at θ > 16 mrad.
- This is the acceptance for straight lines from the IP. Λ daughters start downstream and the π⁻ is bent by the B0 dipole field, so the Λ → p π⁻ acceptance is lower.
- Kept macros: `b0_acceptance.C` and `run_acc.sh` in `~/private/eic/acceptance/` (header now explains how to make the input). Local copies in `~/code/epic/macros/` (also `lambda_mass_reco.C`). Re-ran after the edit: same numbers.

### Q: is the geantino number the acceptance of the Λ?
- No. It is the acceptance for **straight lines from the IP at the Λ's generated angles**. The Λ itself is neutral and leaves no hits. Its daughters start at the decay point (often metres downstream), at other angles than the Λ, and are bent by the B0 dipole (the π⁻ much more). So the daughter acceptance needs the full simulation.

### Step 7: acceptance for the Λ → p π⁻ daughters (full simulation)
- Macro `~/private/eic/lambda_daughter_acceptance.C` (on edm4hep files). Λ classification as in `lambda_mass_truth.C` (p π⁻ = exactly 2 daughters). A daughter is accepted if its own `B0TrackerHits` cross ≥ 3 B0 layers (same z grouping as `b0_acceptance.C`). Also saves acceptance vs decay z.
- First results, existing 100-event samples:

| | old geometry (`lambda_b0`) | new geometry (`lambda_b0_main`) |
|---|---|---|
| Λ → p π⁻ / n π⁰ / other | 45 / 27 / 28 | 48 / 30 / 22 |
| p π⁻ decays before z = 5.8 m | 41 of 45 | 42 of 48 |
| per p π⁻ decay, ≥ 3 layers: proton / π⁻ / **both** | 93 % / 80 % / **78 %** | 62 % / 46 % / **46 %** |
| per p π⁻ decay, ≥ 1 layer: proton / π⁻ / both | 93 % / 84 % / 82 % | 79 % / 65 % / 62 % |
| both accepted, per generated Λ | 35 % | 22 % |
| for comparison: reconstructed truth-matched p + π⁻ pairs (step 5) | 12 | 14 |

- "Other" (22–28 %) = Λ that interacted in material or did not decay inside the world volume; not yet split.
- Statistical uncertainty ≈ ±7 % on the per-decay numbers. Larger sample (2 × 500 events per geometry, seeds 101/102) running on lxplus9116, output in `/tmp/gninio_lambda_acc` (EOS is not mounted inside eic-shell), to be moved to `/eos/user/g/gninio/eic/lambda_acc`.
- Notable: in the old geometry 35 events have both daughters in acceptance but only 12 were reconstructed as a pair, so tracking efficiency (not acceptance) is the main loss there. In the new geometry 22 accepted vs 14 reconstructed.
- **Reorganized:** everything for the daughter acceptance is now in `~/private/eic/lambda_acc/`: `lambda_daughter_acceptance.C`, `run_lambda_acc.sh`, plots `daughter_acc_{old,new}[_100ev].png`. Local copies mirror the layout: `~/code/epic/macros/acceptance/`, `~/code/epic/macros/lambda_acc/`.
- Macro now takes a file pattern (TChain, wildcards ok) and draws the same plots as `b0_acceptance.C`: acceptance vs Λ θ and φ (proton / π⁻ / both), 2D map vs Λ θx, θy (both; zero-acceptance cells drawn in the lowest colour, empty cells white), and vs Λ decay z.
- Larger samples: 500 events × 2 seeds per geometry, ~6 min each on lxplus9116 even under load. Copied to `/eos/user/g/gninio/eic/lambda_acc/` (~0.5 GB each). Reading `/eos/...` paths in ROOT prints "TNetXNGFile::Open ... [3001] Required argument not present" for the wildcard, but all files are read (1000 events counted).
- Pitfall: the 4 jobs started together in one folder, and each downloads the `calibrations/` files there at start-up. One job read a half-written file ("cannot get file size ... calibrations/bic_edepToNpe_layer.lut") and stopped. Rerun alone; failed log kept as `sim_container_s102.failed_race.log`. Next time: start one job first, or use one folder per job.

**New geometry, 1000 events** (`daughter_acc_new.png`):
- Λ → p π⁻ 485 (48 %), n π⁰ 278 (28 %), other 237 (24 %); 90 % of the p π⁻ decays happen before z = 5.8 m.
- Per p π⁻ decay, ≥ 3 layers: proton **61 %**, π⁻ **49 %**, both **41 %** (±2 %). ≥ 1 layer: 77 / 67 / 60 %. Per generated Λ: 19.9 %.
- vs φ: the same gap around φ = 0 (±45°) as the geantino map, where acceptance is ≈ 0. Elsewhere both ≈ 55–70 %.
- vs decay z: acceptance rises from ≈ 20 % (decay near the IP) to ≈ 60 % (decay at 4–5 m). Early decays give daughters more time to spread away from the Λ direction, and the π⁻ is bent more before reaching B0.
- vs θ: flat ≈ 45–50 % up to 13 mrad, dropping to ≈ 20 % at 17–18 mrad.

**Old geometry, 1000 events** (`daughter_acc_old.png`; container s102 rerun OK, all 4 samples on EOS):
- Λ → p π⁻ 503 (50 %), n π⁰ 250 (25 %), other 247 (25 %); 88 % of p π⁻ decays before z = 5.8 m.
- Per p π⁻ decay, ≥ 3 layers: proton **80 %**, π⁻ **69 %**, both **63 %** (±2 %). ≥ 1 layer: 85 / 80 / 75 %. Per generated Λ: 31.8 %.
- vs φ: only a dip around φ = 0 (both ≈ 30–40 %), not a hole as in the new geometry.
- vs decay z: ≈ 55–60 % for decays near the IP, ≈ 70–85 % at 1–6 m, then a drop for decays beyond 6 m (inside the tracker, too few layers left).

| per p π⁻ decay, ≥ 3 layers | old geometry | new geometry |
|---|---|---|
| proton | 80 % | 61 % |
| π⁻ | 69 % | 49 % |
| both | **63 %** | **41 %** |
| both, per generated Λ | 31.8 % | 19.9 % |
| geantino at Λ angles (step 6) | 95 % | 70 % |
- Side-by-side image (old | new): `~/private/eic/lambda_acc/daughter_acc_old_vs_new.png`, local copy `~/code/epic/notes/daughter_acc_old_vs_new.png` (made on the Mac with Python PIL from the two pngs).

### Step 8: acceptance × tracking with the 1000-event samples, and why the π⁻ efficiency is low
- Reconstructed all 4 samples with EICrecon main: `~/private/eic/lambda_acc/run_reco_lambda_acc.sh` (own work folder per job; optional `EXTRA` options and `TAG` suffix). ~5 min per 500 events. Outputs `lambda_<geo>_s10X.eicreconmain.edm4eic.root` copied to `/eos/user/g/gninio/eic/lambda_acc/`.
- `lambda_daughter_acceptance.C` extended: on EICrecon files it also counts daughters with a truth-matched reconstructed particle and writes `<outbase>_reco.png` (same 4 panels). Checked on the 100-event file: reproduces 33 p / 16 π⁻ / 12 pairs from step 5.

| per p π⁻ decay | old geometry | new geometry |
|---|---|---|
| accepted (≥ 3 layers): p / π⁻ / both | 80 / 69 / 63 % | 61 / 49 / 41 % |
| reconstructed: p / π⁻ / both | 66 / 39 / **30 %** | 53 / 29 / **21 %** |
| tracking eff. for accepted: p / π⁻ / both | 82 / 56 / 47 % | 86 / 58 / 50 % |
| both reconstructed, per generated Λ | 15.0 % | 10.1 % |

- New macro `daughter_stage_efficiency.C`: for accepted daughters, step by step: seed → CKF track (unfiltered) → filtered track → reco particle. Seeds have no MC link; matched by charge sign + direction (seed momentum is smeared by 10 %, `momentumSmear = 0.1` in `TrackParamTruthInit`).
- Result (1000 events): seeds exist for 96–99 % of accepted π⁻; **the loss is entirely in the CKF step** (56–58 % get a track); filtering and particle building lose nothing. Strongly momentum-dependent: accepted π⁻ below 10 GeV are reconstructed 12–36 % of the time, above 15 GeV 75–90 %. 3-layer π⁻ are worse than 4-layer ones.
- Hypothesis tested and **rejected**: seed momentum smearing. Rerun of `local_s101` with `-Ptracking:B0TrackerTruthSeeds:MomentumSmear=0` (verified: seed q/p = true q/p exactly) gives 71 / 120 vs 70 / 120.
  - Parameter key needs the plugin prefix: `tracking:B0TrackerTruthSeeds:...`. Without it eicrecon stops at start-up ("appears to be unused") and writes an empty file (kept as `*.failed_wrongkey.*`).
- The reco log has no CKF warnings at the default log level (only unrelated "No beam protons/electrons found" errors from far-forward detectors).
- Open: why the CKF fails for soft π⁻. Candidates not yet tested: the CKF χ² / measurement cuts, multiple scattering at low momentum, and the #2901 caveat (final parameters extrapolated to a perigee at (0,0,0), which can fail for strongly bent tracks).
- Side-by-side reco plots (old | new): `~/private/eic/lambda_acc/daughter_acc_reco_old_vs_new.png`, local `~/code/epic/notes/daughter_acc_reco_old_vs_new.png`. Hit-based ("accepted") vs track-based ("reconstructed") plots use the same denominator (all p π⁻ decays), so their ratio is the tracking efficiency.

### Step 9: tracking efficiency only (denominator = accepted daughters)
- `daughter_stage_efficiency.C` extended (args: files, outbase): plots `trk_eff_{old,new}.png` = tracking efficiency for proton / π⁻ vs daughter true momentum, daughter θ w.r.t. proton beam, Λ decay z, layers with reconstructed hits. New step "rec hits ok": the daughter's reconstructed hits (B0TrackerRecHits → raw hit → B0TrackerRawHitAssociations → sim hit → MC particle) still cover ≥ 3 layers. Side by side: `~/code/epic/notes/trk_eff_old_vs_new.png` (also in `lambda_acc/`).
- Pitfall: with two TEfficiency graphs on one pad the x axis is sized to the first one (proton, 30–100 GeV) and the π⁻ points (0–30 GeV) were off the plot. Fixed by setting the axis to the histogram range.

| accepted daughters (1000 events) | old geometry: p / π⁻ | new geometry: p / π⁻ |
|---|---|---|
| keep ≥ 3 layers of reconstructed hits | 100 % / 100 % | **93 % / 93 %** |
| tracking efficiency (reco particle / accepted) | 82 % / 56 % | 86 % / 58 % |
| tracking efficiency given ≥ 3 layers of rec hits | 82 % / 56 % | 92 % / 61 % |

- **Digitization:** in the new geometry 7 % of accepted daughters lose hits below the 10 keV threshold (thinner sensors; the 5 keV threshold intended for them is not in EICrecon main). None in the old geometry.
- **The π⁻ loss is a momentum effect, not a π⁻ effect:** π⁻ efficiency is ≈ 15–35 % below 10 GeV and ≈ 75–90 % at 10–25 GeV, comparable to the proton (≈ 80–90 %, flat in 35–95 GeV). The π⁻ is low on average only because most π⁻ are soft. Points to strongly bent tracks in the B0 dipole (CKF cuts, scattering, or the (0,0,0) perigee extrapolation of #2901); not tested yet.
- Other trends: π⁻ efficiency lower at small (< 8 mrad) and large (> 20 mrad) θ, i.e. near the edges; tracks with 4 layers of rec hits do better than with 3 (old: 84 / 58 % vs 33 / 32 %; new: 95 / 67 % vs 86 / 53 %). No clear dependence on decay z.

### Step 10: B0 threshold 5 keV instead of 10 keV
- Parameter `-PB0TRK:B0TrackerRawHits:threshold=5e-6` (GeV; default 1e-5 = 10 keV). All 4 samples re-reconstructed with `TAG=_5keV`; outputs `*.eicreconmain_5keV.edm4eic.root` on EOS. Raw B0 hits: old geometry 10215 → 10297 (+1 %), new geometry 6002 → 6472 (+8 %), so the threshold was applied.
- Old geometry: no change at all (thick sensors; nothing was lost at 10 keV).
- New geometry:

| new geometry, accepted daughters | 10 keV | 5 keV |
|---|---|---|
| keep ≥ 3 layers of rec hits: p / π⁻ | 93 / 93 % | **100 / 100 %** |
| tracking efficiency: p / π⁻ / both | 86 / 58 / 50 % | **93 / 61 / 59 %** |
| reconstructed per p π⁻ decay: p / π⁻ / both | 53 / 29 / 21 % | 57 / 31 / **25 %** |
| both reconstructed, per generated Λ | 10.1 % | **12.0 %** |

- 5 keV recovers all the digitization losses of the thinner sensors. The π⁻ momentum dependence (≈ 12–35 % below 10 GeV) is unchanged: that loss is in the CKF, not in the hits. Old geometry still better overall (both 15.0 % per Λ) because of the larger acceptance.
- Side by side (new geometry, 10 vs 5 keV): `~/code/epic/notes/trk_eff_new_10keV_vs_5keV.png`.

### Q: what is the 5 / 10 keV threshold?
- EICrecon digitization (`SiliconTrackerDigi`, factory `B0TrackerRawHits` in `src/detectors/B0TRK/B0TRK.cc`): the Geant4 energy deposited in each pixel is summed, and only pixels above the threshold become raw hits (hence reconstructed hits). It models the readout's noise cut. Parameter `B0TRK:B0TrackerRawHits:threshold`, default 10 keV.
- Sensor thickness: old geometry 0.3 mm sensitive layer (`B0_tracker.xml` in the container epic 43f427e); new geometry `B0TrackerSensorThickness` = 0.05 mm (epic main, PR #1194).
- Measured deposits for hadron hits (non-electron secondaries, i.e. mostly Λ daughters; s101 samples): old geometry most probable 95 keV, median 103 keV, 2.6 % below 10 keV; new geometry most probable 13.8 keV, median 14.5 keV, **9.3 % below 10 keV**, 0.3 % below 5 keV. A minimum-ionizing particle loses ≈ 0.28 keV/µm (most probable) in silicon: 50 µm → ≈ 14 keV, matching.
- So 10 keV sits just below the signal peak of the thin sensors and cuts its low tail (Landau fluctuations); 5 keV keeps almost all of it. For the 300 µm sensors either threshold is far below the signal.

### Q: why are the proton and π⁻ momenta so different?
- Λ → p π⁻ releases only 38 MeV: p* = 0.101 GeV in the Λ rest frame, so both daughters move with nearly the Λ velocity and share its momentum roughly as their rest-frame energies: proton E* = 0.943 GeV → (0.943 ± 0.101)/1.1157 = 76–94 % of p(Λ); π⁻ E* = 0.172 GeV → (0.172 ± 0.101)/1.1157 = 6–25 %. For p(Λ) = 50–100 GeV: proton 38–94 GeV, π⁻ 3–25 GeV, as in the plots. The π⁻ is always soft, hence bends more in the B0 dipole.

### Step 11: Λ mass with the 1000-event samples, 10 and 5 keV
- `lambda_mass_reco.C` moved to `~/private/eic/lambda_acc/` (old copy in `lambda_acc/old/`). Now takes a file pattern (TChain), `verbose` flag (per-track list off by default), mass histogram 1.06–1.17 GeV in 2 MeV bins, Gaussian fit of the core (1.101–1.131 GeV, only with ≥ 30 pairs). Check on the 100-event file: same 12 pairs, 1.1161 / 0.0050 GeV.
- Combined plot: `~/code/epic/notes/mass_reco_all.png` (rows: old 10 keV, new 10 keV, new 5 keV).

| | old geometry, 10 keV (5 keV identical) | new geometry, 10 keV | new geometry, 5 keV |
|---|---|---|---|
| truth-matched p π⁻ pairs (of 1000 Λ) | 150 | 101 | **120** |
| Gaussian mean | 1.1177 ± 0.0007 GeV | 1.1160 ± 0.0010 GeV | 1.1159 ± 0.0008 GeV |
| Gaussian σ | 6.3 ± 0.6 MeV | 7.4 ± 1.1 MeV | 6.9 ± 1.1 MeV |
| histogram RMS (1.06–1.17) / pairs above 1.17 | 8.0 MeV / 4 | 9.2 MeV / 6 | 9.2 MeV / 6 |
| Δp/p RMS of matched daughters | 4.4 % | 3.2 % | 3.2 % |
| all (+,−) pairs, no truth | 201 | 116 | 139 |

- PDG mass 1.11568 GeV. New geometry: peak at the PDG value. Old geometry: +2 MeV (≈ 3σ of the fit error); not understood, could be a momentum-scale effect; not checked.
- Width ≈ 6–7 MeV in both; the better Δp/p of the new geometry does not show up as a narrower peak at this statistics. A tail to high mass (pairs above 1.13 GeV) in all samples.
- Without truth, all (+,−) combinations: old geometry 201 pairs for 150 signal (shower tracks), new geometry 139 for 120.

### Step 12: Λ mass without truth matching in the selection
- Macro `~/private/eic/lambda_acc/lambda_mass_notruth.C`: every (+,−) pair of reco particles in an event, + = proton, − = π⁻. One cut: p(+)/p(−) > 2.5 (true pairs always have > ~3, from the decay kinematics). Truth only labels candidates afterwards (signal = + matched to the proton and − to the π⁻ of the same Λ → p π⁻). Caveat: tracks still come from truth seeding. Plots `mass_notruth_*.png`; combined `~/code/epic/notes/mass_notruth_all.png`.

| | old geometry, 10 keV | new geometry, 10 keV | new geometry, 5 keV |
|---|---|---|---|
| all (+,−) pairs / signal / purity | 201 / 150 / 75 % | 116 / 101 / 87 % | 139 / 120 / 86 % |
| after p(+)/p(−) > 2.5 / signal / purity | 155 / 147 / **95 %** | 103 / 99 / **96 %** | 122 / 118 / **97 %** |
| signal kept by the cut | 98 % | 98 % | 98 % |
| ±20 MeV window: candidates / signal | 144 / 142 | 92 / 92 | 110 / 110 |
| Gaussian mean / σ | 1.1174 / 6.6 MeV | 1.1164 / 6.4 MeV | 1.1166 / 6.7 MeV |
| events with a candidate (of 1000) | 155 | 102 | 121 |

- The one momentum-ratio cut removes most background and keeps 98 % of the signal; inside ±20 MeV of the PDG mass the sample is ≈ 99–100 % pure. Remaining background is far from the peak (shower tracks, mostly old geometry).
- This is a single-Λ particle gun with nothing else in the event; in real events (other tracks, beam background) the combinatorics will be much worse and vertexing/decay-length cuts will be needed.

### Q: what is purity, and why p(+)/p(−) > 2.5?
- **Purity** = real candidates / all selected candidates, i.e. the fraction of the selected (+,−) pairs that truly are the p and π⁻ of the same Λ (from the truth labels). Example new geometry 5 keV: 118 / 122 = 97 %. Its partner is the **efficiency** of the cut = real candidates kept / real candidates before the cut (118 / 120 = 98 %).
- **Ratio cut from the decay kinematics:** in the Λ rest frame p* = 0.101 GeV, E*(p) = 0.9435 GeV, E*(π) = 0.1723 GeV, back to back. Boosting to the lab (β ≈ 1, γ ≥ 45 for p(Λ) ≥ 50 GeV), with θ* the proton emission angle w.r.t. the Λ direction: p(p) ≈ γ (E*(p) + p* cos θ*), p(π) ≈ γ (E*(π) − p* cos θ*) (transverse p* sin θ* ≤ 0.1 GeV is negligible). γ cancels in the ratio:
  p(p)/p(π) = (0.9435 + 0.101 cos θ*) / (0.1723 − 0.101 cos θ*) → from 0.8425/0.2733 = **3.08** (cos θ* = −1, proton emitted backwards) to 1.0445/0.0713 = **14.6** (cos θ* = +1).
  So every true pair has a ratio between 3.1 and 14.6, independent of the Λ momentum. The cut at 2.5 sits ~20 % below 3.08 to allow for momentum mismeasurement (Δp/p ≈ 3–4 % per track; occasional bad tracks like the π⁻ at 12.4 vs 7.3 GeV). Background pairs (shower tracks, wrong combinations) have no such constraint and often have p(+) ≲ p(−).

### Step 13: check of the momentum-ratio cut
- Macro `~/private/eic/lambda_acc/lambda_ratio_truth.C`: true p(p)/p(π⁻) for all Λ → p π⁻ decays, the expectation for an isotropic decay in the collinear limit, f(r) = (E*p + E*π) / (2 p* (1 + r)²) on 3.09 < r < 14.61, and the reconstructed ratio of truth-matched pairs. Plots `~/code/epic/notes/ratio_new_5keV.png`, `ratio_old_10keV.png`.
- Result: true ratio min/max 3.09/14.58 (new) and 3.10/14.60 (old), exactly the predicted limits; shape follows f(r) (peaked at 3, falling as 1/(1+r)²); mean 6.76 / 6.35 vs 6.43 expected (≈ 485–503 decays, statistical).
- Reconstructed pairs: 2 of 120 (new, 5 keV) and 3 of 150 (old) at or below 2.5, i.e. the cut loses ~2 % of the signal through momentum mismeasurement.
- The reconstructed pairs sit mostly at low ratio (3–6): a high ratio means a soft π⁻, and soft π⁻ are the ones the CKF loses (step 9). Same effect seen from another side.

## 2026-11-03

### Step 14: repository, reorganization, report and slides
- GitHub repo https://github.com/gadininio/eic-B0-detector (public; was empty). Working copy on lxplus: `~/private/eic/eic-B0-detector` (git). Pushed from lxplus once its key (`~/.ssh/id_rsa.pub`) is added to GitHub.
- **Reorganized `~/private/eic`** (paths in older entries of this log are the old ones):
  - code and results → `eic-B0-detector/` (repo); `notes/` moved into it (this log, the commands, the user's `log.md` and images).
  - ROOT files → EOS `/eos/user/g/gninio/eic/`, renamed with old/new geometry and seed:
    `lambda_100ev/lambda_{old,new}_s42.{edm4hep, containerreco.edm4eic, eicreconmain.edm4eic}.root`,
    `lambda_1000ev/lambda_{old,new}_s10{1,2}.{edm4hep, eicreconmain.edm4eic, eicreconmain_5keV.edm4eic}.root` (was `lambda_acc/`, container→old, local→new),
    `lambda_1000ev/tests/lambda_new_s101.eicreconmain_nosmear.edm4eic.root` (copied from lxplus9116 /tmp), `geantino/geantino_{old,new}_5000.edm4hep.root`; logs in `logs/` of each.
  - AFS copies of the ROOT files removed after `cmp` against the EOS copies (AFS 60 % → 54 %).
  - Old work folders (lambda_b0, lambda_b0_main, acceptance, lambda_acc, compare_tracks.C, run_reco_eicreconmain.sh) moved to `~/private/eic/old_workdirs_2026-11-02/` (69 MB, no ROOT files; can be deleted).
  - Builds untouched: `epic/`, `EICrecon/`, `local/`, `eic-shell` (absolute paths baked in).
- **Code reorganized**, shared code in `macros/common/LambdaB0.h`; separate, documented macros for: geometric acceptance (geantino, `macros/acceptance/b0_geometric_acceptance.C`), daughter acceptance (`macros/acceptance/lambda_daughter_acceptance.C`), tracking efficiency (`macros/efficiency/lambda_tracking_efficiency.C`), acceptance × efficiency (`macros/efficiency/lambda_acceptance_x_efficiency.C`, also prints A, ε and checks A·ε), mass (`macros/mass/`), exploration (`macros/exploration/`).
- Scripts: `scripts/sim/ddsim_gun.sh`, `scripts/reco/eicrecon.sh`, `scripts/in_eic_shell.sh`, `scripts/production/{lambda,geantino}_sample.sh` (one folder per job), `scripts/build/`, `scripts/make_results.sh` (all results). Tested end to end with 5 Λ and 50 geantinos.
- `scripts/make_results.sh` regenerated all of `results/` from the EOS files: every number agrees with the earlier steps (A×ε factorization agrees to < 0.6 %).
- Documents: `docs/report/report.pdf` (14 pages), `docs/slides/slides.pdf` (16 slides, beamer), `notes/claude_summary.md` (Λ/B0 work only), `README.md` (definitions, results, layout, reproduction).
- Pitfall: on a new day the ssh master connection was re-made and landed on another node (lxplus930); files in lxplus9116's /tmp were reached with `ssh lxplus9116.cern.ch` from inside lxplus (Kerberos).
- **Pushed to GitHub** (https://github.com/gadininio/eic-B0-detector, branch `main`, commit 54970c3). lxplus key still refused by GitHub ("Permission denied (publickey)"), so the lxplus repo was cloned to the Mac over ssh and pushed from there (the Mac key is on GitHub).
- **Push from lxplus enabled:** GitHub rejected the 2020 RSA key (2048 bit, "Key is too short"); made a new ed25519 key `~/.ssh/id_ed25519` (no passphrase; ~/.ssh AFS ACL: others only `l`), added on GitHub by the user. `ssh -T git@github.com` greets gadininio; pushes now go directly from lxplus. (A token pasted in the chat was not used and should be revoked.)

## 2026-11-11
- The user moved the Mac work folder `~/code/epic` → `~/code/epic-all/epic` (workspace file `~/code/epic-all/epic.code-workspace`). Logs live here now; Claude memory paths updated and the memory copied to the project folder of the new path.
- Clarified the slide "compare the B0 geometry of the nightly with the realistic B0 of eic/epic#1194": old = epic 43f427e (geometry in the eic-shell nightly, just before #1194; 300 µm sensors), new = epic main ec774d8 (#1194; 50 µm, φ gap); same EICrecon main, same seeds.
- Note: the jettagger repo (tau, `gadininio/jettagger-analysis`) belongs to another project and came up here by accident; it is not part of this work and is left alone.
- Checked EICrecon PR status (2026-11-11): #2901 (B0 truth seeding for secondaries) merged 2026-10-31, in our main build 8b44cae. #3028 (B0 triplet seeding) closed 2026-11-05 in favor of **#3116** (B0 seeding with the Acts triplet seeder, open); issue #2930 open. **#3084 merged 2026-11-03: B0 threshold 10 → 5 keV is now the EICrecon default** (after our build) → README/report/slides/summary say "not yet the default": to update.

### Hit (realistic) seeding of the B0 tracks — EICrecon#3116
- The user pointed to #3029 (merged): it is a bot include-fix merged into the *branch* of #3028, not into main; #3028 was closed (2026-11-05) for **#3116** (open), "seed B0 tracks with the Acts triplet seeder": triplets on 3 different B0 stations, hits rotated so the field at the middle hit is along z, no vertex/charge assumption, min p across the field 1 GeV, ≥3 measurements. Its branch = main + 6 commits (has #2901 and #3084 = 5 keV default).
- Built it: `scripts/build/build_eicrecon.sh EICrecon_pr3116 3116` → `~/private/eic/EICrecon_pr3116` at **1ca147b** (206 MB; AFS 77 → 79 %). Build script now takes `<dir> [PR]`.
- **The eic-shell container changed:** now the nightly of 2026-11-07 (epic-main 7023314, already with the realistic B0; EICrecon 7b22d52; also /opt/detector/epic-26.11.0 = ec774d8 = our "new"). So `GEO=container` is no longer the old geometry. epic tags: 26.11.0 = ec774d8 = 43f427e + #1194 only; 43f427e has no tag. → Built **epic 43f427e** locally: `scripts/build/build_epic.sh epic_43f427e 43f427e736223b963d02adefcda44bfa225d577b` → `~/private/eic/epic_43f427e`. `GEO`/`RECO` in the scripts now also accept `/opt/detector/<name>` or `$EIC_TOP/<name>/install`.
- Hit-seeded B0 tracks go to `B0TrackerSeeds` → `B0TrackerCKFTracks[Unfiltered]` (+ `...TrackAssociations`) → `CombinedTracks` → **`ReconstructedChargedParticles`** (+ `ReconstructedChargedParticleAssociations`). Macros got a `seeding` argument ("truth" default | "hit"), via `lb0::Seeding` in LambdaB0.h; hit seeds are matched to MC through their hits (≥ 2 of 3 made by the daughter). Truth-seeding regression on the 5 keV files: identical numbers (92.9 / 60.8 %, A×ε 24.7 %).
- New `scripts/production/lambda_rereco.sh GEO NAME RECO TAG [EXTRA] [DEST]`: re-reconstruct an existing simulation, copy to EOS. Outputs `lambda_{old,new}_s10{1,2}.eicreconpr3116.edm4eic.root` (old with GEO=epic_43f427e, new with GEO=local).
- Pitfall: `-Pjana:nevents=20` in EXTRA is ignored — the script's earlier `-Pjana:nevents=-1` wins in JANA (first value kept). The "20-event test" of s101 was in fact the full 500 events → kept as the final s101 output (noted at the top of its log).
- First look, new geometry s101 (500 ev), same events: B0 tracks 268 hit-seeded vs 240 truth-seeded (old geometry: 568 vs 416). Accepted daughters p / π⁻: truth seeding seed 98/96 %, track 94/60 %; **hit seeding seed 100/100 %, CKF 100/68 %, reco particle 100/64 %**. Soft π⁻ (5–10 GeV) still lost in the CKF (39 %) although every one has a seed ⇒ the π⁻ loss is not a seeding problem.
- **Results, 1000 events per geometry (`results/07_hit_seeding`, same events for truth and hit seeding, EICrecon#3116 build, 5 keV):**
  - Tracking efficiency p / π⁻: new truth 93.2 / 60.8 %, **new hit 100.0 / 64.6 %**; old truth 97.5 / 66.5 %, **old hit 99.5 / 72.5 %**. Hit seeds exist for 100 % of accepted daughters; the π⁻ loss stays in the CKF (5–10 GeV: 39 % new, 48 % old).
  - A×ε both daughters per p π⁻ decay: new 24.7 % (truth) → **27.0 %** (hit); old 41.7 % → **45.5 %**. Per generated Λ: new 12.0 → 13.1 %, old 21.0 → 22.9 %.
  - Mass (truth-matched, Gaussian): new hit 1.1159 GeV, σ 6.3 MeV (131 pairs); old hit 1.1175 GeV, σ 6.8 MeV (229).
  - No truth, p(+)/p(−) > 2.5: purity new 92.8 % (hit) vs 96.7 % (truth); old 64.1 % vs 85.5 %. Hit seeding also tracks other particles (secondaries): "other" tracks old 432 (hit) vs 198 (truth), new 91 vs 68. In ±20 MeV: new 117/117 signal, old 207/220.
  - **Unexplained:** old-geometry *truth-seeded* efficiency with this build (97.5 / 66.5 %, A×ε 41.7 %) is much higher than with EICrecon main 8b44cae on the same simulation (82.2 / 55.6 %, A×ε 29.8 %), while the new geometry is unchanged (93.2 vs 92.9 %). Differences: EICrecon 8b44cae → 1ca147b (main of 2026-11-11 + #3116), container 2026-11-02 → 11-07 (Acts etc.), epic 43f427e from the container → local build of the same commit. Not yet investigated.
- **Mass, truth vs hit seeding overlaid** (new macro `macros/mass/lambda_mass_seeding_compare.C`, both kinds read from the same file; `results/07_hit_seeding/mass_seeding_compare_{old,new}`, also in `make_results.sh 07`):
  - truth-matched: same peak — old 1.1174 / 1.1175 GeV, σ 6.9 / 6.8 MeV (210 / 229 pairs); new 1.1159 / 1.1159, σ 6.8 / 6.3 MeV (120 / 131).
  - decays reconstructed with both seedings: old 209 (only truth 1, only hit 20), new 114 (6, 17); M(hit) − M(truth) mean ≈ 0, RMS 4.4 MeV (the two track sets differ slightly).
  - dp/p of the daughters RMS: old 3.8 → 4.4 %, new 3.4 → 3.7 % (hit seeding slightly worse).
  - no truth: old all pairs 331 → 877 (purity 63 → 26 %), after the cut 86 → 64 %; new 86 → 83 %, 97 → 93 %. ±20 MeV window: old 200/207 vs 206/219, new 110/110 vs 116/116 (exact |M − m_Λ| < 20 MeV; lambda_mass_notruth.C integrates whole bins, hence ±1 differences).
- The user asked to keep `claude_summary.md` (repo `notes/`) updated along with the log and commands: added section 7 (hit seeding) and updated the open points and the 5 keV default (#3084).
- Q&A: how the tracking efficiency is defined. Denominator = "accepted" daughters (p or π⁻ of a Λ → p π⁻ decay whose own simulated B0TrackerHits cover ≥ 3 layers, before digitization), not a fiducial volume; numerator = those with a reconstructed charged particle whose best truth match is the daughter.
- Q&A: very energetic Λ (decays after the B0 tracker). λ_decay = p[GeV] × 7.07 cm; decay before the first B0 layer (z ≈ 5.8 m): 81 % at 50 GeV, 56 % at 100, 34 % at 200, 26 % at 275. Later decays leave no daughter hits → drop out of the acceptance (and of the efficiency denominator), the Λ itself leaves none. For accepted daughters the efficiency should rise with energy (π⁻ carries ~6–24 % of p_Λ, so fewer soft π⁻, which the CKF loses); decays inside the tracker give < 3 layers or, beyond z = 6 m, no truth seed (hit seeding has no vertex cut). Our sample is 50–100 GeV only; a 100–275 GeV sample would quantify it (offered).

### Very energetic Λs: 100–275 GeV samples
- The "decays before the B0" numbers: decay law P = 1 − exp(−L/λ), λ = (p/m)·cτ = p[GeV] × 7.07 cm, L = 5.8 m (path ≈ z at ~10 mrad). Checked on the 50–100 GeV sample, × BR(p π⁻) = 0.641: 50–75 GeV 47.7 % simulated vs 46.8 % expected, 75–100 GeV 39.5 vs 39.0 %.
- `lambda_sample.sh` takes `PMIN`, `PMAX` and `SIM_ONLY=1` from the environment. Started on lxplus9110: lambda_{old,new}_s20{1,2}, 500 events each, 100–275 GeV, simulation then `lambda_rereco.sh ... EICrecon_pr3116 eicreconpr3116` (truth- and hit-seeded tracks in one file) → `$EIC_DATA/lambda_100to275`.
- New macro `macros/efficiency/lambda_vs_momentum.C`: vs p_Λ (50–275 GeV): p π⁻ decays before z = 5.8 m with the decay-law curve, acceptance, tracking efficiency (truth/hit seeding; also vs the daughter's own momentum), A×ε both per generated Λ; acceptance vs decay z.
- Q: why are 90 % of the p π⁻ decays before the B0 when the decay law gives 56–81 %? Checked the fates in lambda_new_s10? (1000 Λ, 50–100 GeV): p π⁻ 485 (438 at z < 5.8 m, max 8.7 m), n π⁰ 278 (246), other 237 (11; all have daughters, i.e. they interacted, 205 of them ending at z = 6–10 m). A Λ that has not decayed by ~6 m nearly always interacts in material before it can decay, so the p π⁻ decays that exist are mostly early ones: 90 % is per p π⁻ decay. Per generated Λ: 438 + 246 = 684 decays (68 %) before 5.8 m, matching the decay-law average (66 %); p π⁻ before 5.8 m 43.8 % vs 0.641 × 66 % = 42 %. ⇒ "per p π⁻ decay" is a conditional denominator; "per generated Λ" is the unbiased one.
- 2026-11-12: the four 100–275 GeV chains had finished (EOS files 18:45–18:50; RECO_OK in all logs); the background wait failed only because the ssh connection dropped (new node lxplus993). ~1.2–1.5 GB per 500-event file.
- **Results vs Λ momentum** (`results/08_momentum/vs_momentum_{old,new}`, make_results.sh 08):
  - p π⁻ decays at z < 5.8 m per generated Λ follow the decay law: 48 % (50–75 GeV) → 17–18 % (250–275 GeV), e.g. new 47.7/39.5/24.2/28.4/25.3/21.6/21.9/19.2/17.8 % vs expected 46.8/39.0/33.2/28.8/25.4/22.7/20.5/18.7/17.2 %.
  - π⁻ tracking efficiency vs its own momentum: ~40 % below 5 GeV, ~100 % above ~20 GeV; vs p_Λ it rises from 52–62 % (50–75 GeV) to 90–100 % above 150 GeV. Proton: hit seeding 100 %, truth seeding 90–97 % (new).
  - Both daughters reconstructed per generated Λ, truth/hit: old 20.9/22.5 % (50–75) → 24.6/26.1 % (150–175) → 16.3/17.0 % (250–275); new 9.8/10.0 % → 8.9/11.6 % → 8.9/9.6 %. Falling decay probability ≈ compensated by the better reconstruction of the early decays.
  - Acceptance vs decay z: nothing accepted for decays beyond ~6.5 m.
- Q&A: "beam-like energies" = Λ momenta close to the 275 GeV proton beam (leading Λs from proton fragmentation, carrying a large fraction of the beam momentum). Yes: at 275 GeV only 26 % of the Λs decay (any mode) before z = 5.8 m, 17 % to p π⁻; the rest pass the B0 position undecayed (in the simulation most then interact in material at z = 6–10 m). Correction to the earlier remark: the reconstructed fraction per generated Λ does not fall as fast as the decay probability, because the early decays are reconstructed better at high momentum (results/08).

### README and update documents (2026-11-12)
- README updated: hit seeding (#3116) and the #3116 build, 5 keV default (#3084), old geometry now a local build (container changed), 100–275 GeV samples, "per generated Λ" denominator, results tables of 07 and 08, findings (incl. the unexplained old-geometry jump), layout (lambda_vs_momentum.C, lambda_rereco.sh, build scripts with DIR/REF/PR), data folders, reproducing, pitfalls (JANA first -P wins; the nightly changes).
- The first report and slides (3 Nov) are left unchanged. New: `docs/report_update/report_update.{tex,pdf}` (9 pages) and `docs/slides_update/slides_update.{tex,pdf}` (14 slides): what changed since 3 Nov, hit vs truth seeding (steps, A×ε vs the first report, mass, purity), the correction on the denominator (Λ fates: "other" = interacted, not left the world; per generated Λ follows the decay law), and Λs up to 275 GeV.
- Q&A: mapped the conclusions on the momentum results to the six panels of results/08_momentum/vs_momentum_{old,new}.png (by panel title and x axis); the two bottom-left/middle panels share the title "tracking efficiency of accepted daughters" and differ only in x (p_Λ vs daughter p).
- Q&A: the "per generated Λ" remark concerns acceptance × efficiency (overall yield), not the tracking efficiency, whose denominator stays the accepted daughters. Chain: both reconstructed / generated Λ = (p π⁻ decays / generated) × A(both | decay) × ε(both | accepted); new geometry, hit seeding, 50–100 GeV: 0.485 × 0.410 × 0.653 = 13.0 % (measured 13.1 %).

### Λ-tagged DIS (2026-11-12)
- Request: move from the particle gun to a physics process, Λ-tagged DIS.
- Official ePIC campaign event files (root://dtn-eic.jlab.org, /volatile/eic/EPIC/EVGEN/DIS/NC/18x275) are not reachable: port 1094 closed from lxplus and from the Mac. ⇒ generate ourselves with Pythia8 8.316 from the container (it has the HepMC3 interface).
- New `scripts/gen/pythia8_dis_lambda.cc` + `scripts/gen/gen_dis_lambda.sh`: Pythia8 NC DIS, ep 18×275 head-on (proton along +z), Q² > 1 GeV², settings as in the ePIC campaign (ff2ff(t:gmZ), dipoleRecoil, pTmaxMatch 2, PDF:lepton off, QEDshowerByL off, limitTau0 with 10 mm ⇒ Λ stable, Geant4 decays it). Keeps only events with a Λ (3122) at θ < 25 mrad; writes HepMC3. No beam effects (divergence/vertex spread); ddsim applies the 25 mrad crossing angle.
  - Pitfall: `pythia8-config` reads an environment variable `OUT` (ours was exported) → link error "cannot find t.hepmc"; fixed with `env -u OUT pythia8-config`.
  - `in_eic_shell.sh` now also exports `EIC_REPO` into the container.
- Generator numbers (3000 kept events, seed 7): 7.2 % of DIS events kept (Λ at < 25 mrad), 0.10 Λ / event overall; 3.2 % of events have a Λ in the B0 range 5.5–20 mrad. θ of the forward Λs peaks at 2.5–5 mrad (many go to ZDC/Roman-pot angles). Momentum of the 5.5–20 mrad Λs: 0–25: 132, 25–50: 284, 50–75: 319, 75–100: 217, 100–125: 167, 125–150: 101, 150–175: 68, 175–200: 31, 200–250: 26, > 250: 0 ⇒ softer than the gun samples, peak 25–100 GeV.
- New `scripts/sim/ddsim_hepmc.sh` (full simulation of HepMC input, 18×275 craterlake, crossing-angle boost): ~15 s/event (DIS events, full detector), startup ~35 s.
- New `scripts/production/dis_lambda_sample.sh <SEED> <N>`: generate once, simulate + reconstruct (EICrecon_pr3116: truth + hit seeding) in old (epic_43f427e) and new (local) geometry in parallel → `$EIC_DATA/lambda_dis`.
- New `macros/dis/lambda_dis.C`: B0-direction Λ = generated Λ at 5.5–20 mrad from the proton beam; spectrum (all / p π⁻ before 5.8 m / both accepted / both reconstructed), acceptance, tracking efficiency, yield per B0-direction Λ vs p_Λ (0–200 GeV); mass from forward (+,−) reco pairs (beam-frame θ < 30 mrad), p(+)/p(−) > 2.5, signal/background by truth label, truth and hit seeding.
- Smoke test (3 events, seed 9, to /tmp) OK: gen → sim old/new → reco old/new, ~3 min; ~3 MB/event per file. `lambda_dis.C` compiles and runs.
- Production started on lxplus993 (detached): seeds 301, 302 × 500 kept events (6991 / 7005 generated, 7.1 %). Bug on first start: both chains wrote `$DEST/gen.log` and moved it → the second `mv` failed and s302 stopped; fixed (copy straight to `logs/<name>_gen.log`) and s302 restarted (same seed ⇒ identical events). 4 ddsim jobs running, ~2–2.5 h expected.
- `make_results.sh 09` → results/09_dis/dis_{old,new}; summary section 10 added.
- User: the BNL xrootd works (root://epicxrd1.sdcc.bnl.gov:1095, /eic/EPIC/FULL, /eic/EPIC/RECO); maybe better to use produced samples. Survey:
  - No Λ-specific samples (SINGLE has e±, γ, K±, μ−, n, π±, π0, p only). ep Pythia8 NC DIS: FULL/RECO 26.04.1 Bkg_Exact1S_2us 10x100, 10x275 (minQ2 = 1…1000, 1500 files each, 38 events/file = 2 µs frames with one signal event + beam background, ~250 MB); RECO 26.07.3 only 5x130. 18x275 ep NC: none in the recent campaigns. 9x130 ep: SIDIS pythia6-lhapdf ep_noradcor (x bins 1e-4…1e-1, ~78k files, 199 events/file, ~75 MB, RECO only, simulated B0TrackerHits kept).
  - In the campaign files the Λ is decayed by the generator (generatorStatus 2, simulatorStatus 134217728): p π⁻ start at the generator decay vertex, the Λ never meets material in Geant4 (no "other" fate) — our macros take status-1 Λs and need adapting.
  - Rates: 10x275 file 0 B0-direction Λs in 38 events (≈ 3 % expected ⇒ ~1 per 250 MB file); 9x130 SIDIS: 2 + 10 in 2 × 199 events (1–5 %), mean p ≈ 55 GeV ⇒ ~80 files (~6 GB) for ~500 B0-direction Λs.
  - Campaign reco = campaign EICrecon (no #3116 hit seeding), campaign geometry (26.07 ⇒ old B0 presumably); the new B0 geometry exists in no campaign ⇒ own simulation needed for it anyway. Both our epic builds have epic_craterlake_9x130.xml.
- User: "what about the 9x130 config?" → only SIDIS pythia6-lhapdf ep 9x130 (RECO 26.07.3); ep Pythia8 NC there is 5x130.
- User: do both (campaign 9x130 SIDIS cross-check + own 9x130 production), keep 18x275.
  - `BEAM` variable (default 18x275) in `ddsim_hepmc.sh`, `eicrecon.sh` and `dis_lambda_sample.sh` (EE/EP from BEAM; files `dis_lambda_9x130_*`, DEST `$EIC_DATA/lambda_dis_9x130`). Running scripts replaced by `mv` (new inode), not in place, so the running 18x275 bash processes were not disturbed.
  - Tried lxplus930 (less loaded): a job started over a node-to-node ssh dies at logout (no AFS token without `-o GSSAPIDelegateCredentials=yes`; with it, the processes are killed when the session ends; with `systemd-run --user --scope` they survive but lose AFS access at logout). Giving the job its own copy of the Kerberos ticket was blocked (credential handling) → 9x130 runs on lxplus993 (where our ssh master keeps the session): s401 started now, s402 queued (starts after the two 18x275 chains end) to limit the load (993: load 22 on 16 cores).
  - 9x130 generation: 7199 generated → 500 kept (6.95 %), 0.089 Λ / event.
  - `macros/common/LambdaB0.h`: generated Λ = generatorStatus 1 **or 2** (`IsGenLambda`), so campaign files (Λ decayed by the generator) work; our samples unchanged (Λ status 1).
  - New `scripts/production/campaign_fetch.sh`: copies the first N files of a campaign folder from BNL xrootd to EOS; 100 files of SIDIS 9x130 x 1e-3..1e-2 → `$EIC_DATA/campaign/sidis_9x130` (~7.5 GB).
  - `make_results.sh 09`: dis_{old,new} (18x275), dis_9x130_{old,new}, campaign_sidis_9x130.
  - Campaign SIDIS 9x130, first 10 files (1990 events): 3.4 % of events with a B0-direction Λ (68 Λs), p π⁻ 43, of which 42 before z = 5.8 m (no material interactions for generator-decayed Λs; softer Λs), both accepted 19 (44 %). **Tracking efficiency ~0** (truth seeding: proton 2/30, π⁻ 0/28; hit-seeded collection has no B0 tracks). Reason: B0 truth seeds for secondaries came with EICrecon#2901 ("TrackParamTruthInit: relaxed mode to include secondaries in B0TrackerTruthSeeds"), merged 2026-10-31 → v1.43.0 (2026-11-01); campaign 26.07.x used a summer EICrecon (~v1.39). ⇒ campaign RECO is good for rates, spectra and acceptance (sim B0 hits stored), not for B0 tracking of Λ daughters; re-reconstruction would need FULL (edm4hep) files, which 9x130 SIDIS does not have.
- User: don't change anything (keep the lxplus993 jobs); if a chain fails, submit to condor. Condor setup written meanwhile: `scripts/condor/dis_lambda.sub` + `dis_lambda_job.sh` (4 CPUs, workday; scratch dir as EIC_WORK); 3-event test job 19768902 submitted (idle). The account already has 19227 condor jobs of the jettagger project (not touched); per-user priority ⇒ our jobs queue behind them.
- 18x275 chains done (ALL_OK both seeds, ~2 h). Campaign fetch done (100 files, 19900 events). 9x130: s401 in reco, s402 started after 18x275 ended.
- **Results 18x275** (1000 events each geometry, same events; 417 B0-direction Λs; 41.6 % of the kept events have one):
  - old: p π⁻ 216, before 5.8 m 192, both accepted 115 (53.2 % of p π⁻); eff truth/hit p 93.5/98.8 %, π⁻ 55.7/67.9 %; both reco 14.9/18.7 % per B0-direction Λ (62/78). Mass, forward (+,−) pairs with p+/p− > 2.5, ±10 MeV: truth S 48 B 41, hit S 54 B 54; forward tracks / event 1.9–2.1.
  - new: p π⁻ 206, before 183, both accepted 33 (16.0 %); eff p 87.2/100 %, π⁻ 52.6/56.1 %; both reco 3.6/5.0 % (15/21). ±10 MeV: truth S 14 B 9, hit S 18 B 10; forward tracks / event ~1.0.
- **Campaign SIDIS 9x130** (100 files, 19900 events): 3.4 % of events with a B0-direction Λ (683); p π⁻ 356, before 5.8 m 318, both accepted 172 (48.3 %); truth-seeded eff p 6.4 %, π⁻ 3.0 %, both reco 7 (1.0 %); hit-seeded collection empty in B0. As expected from the pre-#2901 EICrecon.
- The ssh master to lxplus expired (~14:40) → the lxplus993 session ended and **9x130 s402 was killed** mid-simulation (edm4hep at ~0.8 of 1.1 GB, no processes left, no FAILED line). s401 had finished (ALL_OK). As agreed, s402 submitted to condor: cluster 19773708 (`condor_submit -a "queue BEAM,SEED,N,DEST from (9x130 402 500 default)" scripts/condor/dis_lambda.sub`). The condor test 19768902 is still idle after > 1 h (queue behind the jettagger jobs). Node hop from the new login node: `ssh -o StrictHostKeyChecking=accept-new lxplus993.cern.ch`.
- **Results 9x130, s401 only** (500 events, 344 B0-direction Λs; 68.6 % of the kept events have one — larger than at 18x275, 41.6 %, since the B0 range is a larger part of the forward cone at lower proton energy):
  - old: p π⁻ 188, before 5.8 m 168, both accepted 101 (53.7 %); eff truth/hit p 93.1/99.3 %, π⁻ 50.9/59.6 %; both reco 14.0/18.0 % per B0-direction Λ; ±10 MeV truth S 39 B 8, hit S 45 B 14.
  - new: p π⁻ 172, before 158, both accepted 39 (22.7 %); eff p 97.6/100 %, π⁻ 44.1/59.3 %; both reco 5.8/7.6 %; ±10 MeV truth S 14 B 4, hit S 18 B 6.
  - Λ momenta stop at 125 GeV (130 GeV beam), peak 50–75 GeV.
- Side-by-side montages (old | new) shown: results/09_dis/dis_{,9x130_}{old,new}.png and campaign_sidis_9x130.png.
- Q&A: the numbers in parentheses of the proton row = reconstructed (truth, hit) / accepted protons, e.g. new 18x275 "68, 78 / 78".
- Q: why is the DIS acceptance so much lower in the new geometry (16 vs 53 % at 18x275; gun: 41 vs 63 %)? Split of both-daughter acceptance per p π⁻ decay (18x275, scratch macro /tmp/gninio/accsplit/acc_split.C):
  - φ (beam frame): new 0 % for −45°…+45° (56 of 206 decays, 27 %), old 53–61 % there → the ±45° gap of the new B0 (electron-beam side, seen earlier with geantinos).
  - θ: 5.5–8 mrad new 10.7 % vs old 50.6 % (proton alone 22.7 vs 72.2 %), 8–11 mrad 31.6 vs 69.5 %, 17–20 mrad 0 vs 22.7 %. DIS Λs pile up at small θ (75 of 206 at 5.5–8 mrad), where the gun (8–18 mrad uniform) had none ⇒ larger drop than for the gun. Outside the gap the new geometry still has ~15–30 % vs ~50–60 %.
  - decay z: new 13–19 % in every z range, old 45 → 67 → 85 % (z < 2, 2–4, 4–5.8 m), 25 % beyond 5.8 m.
- Q&A: explained the six panels of lambda_dis.C (spectrum funnel; acceptance per p π⁻ decay; tracking efficiency of accepted daughters; both reconstructed per B0-direction Λ = yield; mass of forward (+,−) pairs with p(+)/p(−) > 2.5, truth and hit seeding). A×ε per p π⁻ decay was not plotted; the yield panel = (p π⁻ decays / Λ) × A × ε.
- User: add the A×ε per p π⁻ decay panel. `lambda_dis.C` now 4 × 2: top spectrum, acceptance, efficiency, **A×ε per p π⁻ decay** (new); bottom yield per B0-direction Λ, mass truth, mass hit, a text pad with the main numbers; the printout also gives A×ε per p π⁻ decay. Rerun on all samples (results/09_dis):
  - A×ε per p π⁻ decay, truth / hit: 18x275 old 28.7 / 36.1 %, new 7.3 / 10.2 %; 9x130 (s401) old 25.5 / 33.0 %, new 11.6 / 15.1 %; campaign SIDIS 9x130 2.0 / 0 %.
  - vs p_Λ: rises with momentum (π⁻ efficiency): old ~12–20 % below 50 GeV → ~50–60 % at 100–160 GeV; new ~2 % → ~15–35 %.
  - Montages now old above new (each set 4 × 2). Note: montage in an LCG-sourced shell loses its fonts (magic.xml/type.xml warnings) → run it in a clean shell.
- Condor: watcher now reads the job's own event log (005/009/012 lines) — the condor_q-based one gave a false "finished" (query returned nothing). Both condor jobs still idle at ~17:30.
- 2026-11-14: condor jobs ran (both started 06:12 after ~15 h idle). 19773708 (9x130 s402): 37 min on 4 CPUs, ALL_OK, outputs in `$EIC_DATA/lambda_dis_9x130`. Test job 19768902 (3 events) also done (`/eos/user/g/gninio/eic/condor_test`). ⇒ condor chain works.
- 2026-11-15: **Results 9x130, s401 + s402** (1000 events, 703 B0-direction Λs; 70.2 % of the kept events have one):
  - old: p π⁻ 378, before 5.8 m 339, both accepted 196 (51.9 %); eff truth/hit p 95.1/99.7 %, π⁻ 51.1/58.1 %; A×ε per p π⁻ 25.9/31.2 %; both reco per B0-direction Λ 13.9/16.8 %; ±10 MeV truth S 83 B 13, hit S 89 B 24.
  - new: p π⁻ 372, before 341, both accepted 81 (21.8 %); eff p 97.1/100 %, π⁻ 45.2/53.2 %; A×ε 10.5/12.6 %; per Λ 5.5/6.7 %; ±10 MeV truth S 31 B 6, hit S 34 B 8.
  - Consistent with s401 alone. Montage (old above new) shown. claude_summary.md section 10: results table for both energies + campaign, section marked done.
- 2026-11-18: deleted the 3-event condor test output `/eos/user/g/gninio/eic/condor_test` (seed 9, ~21 MB; user request).
- 2026-11-18: Q: why acceptance × ε p × ε π⁻ ≠ A×ε? Per-daughter efficiencies were over all accepted protons / pions (not only decays with both accepted, a harder subset), and "both reco" did not require acceptance. User: add efficiencies in the fiducial volume (both daughters accepted). `lambda_dis.C`: new printout line "fiducial (both accepted, N): eff p, pi, both; fiducial AxE" + line in the text pad; reran the four own samples (campaign not rerun). Fiducial table added to claude_summary.md section 10.
  - fiducial ε p / ε π⁻ / ε both, truth | hit: 18x275 old 92.2/54.8/52.2 | 99.1/65.2/64.3; new 78.8/51.5/42.4 | 100/60.6/60.6; 9x130 old 95.9/53.1/50.0 | 100/59.2/59.2; new 97.5/46.9/46.9 | 100/56.8/56.8.
  - fiducial A×ε truth | hit: 18x275 old 27.8 | 34.3, new 6.8 | 9.7; 9x130 old 25.9 | 30.7, new 10.2 | 12.4 (all-reco A×ε 0–2 points higher).
- 2026-11-18: Λ fate check (18x275, B0-direction Λs; scratch /tmp/gninio/fate/fate.C): old p π⁻ 216, n π⁰ 117, no decay 84 (20 %); new 206 / 130 / 81. The non-decaying ones interact mostly at z = 5.8–20 m (B0 and downstream material). p π⁻ / (p π⁻ + n π⁰) = 65 / 61 % ≈ BR 64 %. ⇒ 206 not 640: 1000 events → 417 B0-direction Λs → ~50 % p π⁻.
- User: separate old/new geometries into 2 files, PDF. `lambda_dis.C` also saves `<outbase>.pdf` and names the input in the text pad; reran 4 own samples; `results/09_dis/dis_{old,new}_geometry_18x275_9x130.pdf` (pdfunite, page 1 18x275, page 2 9x130); added to make_results.sh 09.
- 2026-11-18: the ROOT PDFs put the wide canvas on a rotated A4 page (looked shrunken). Tried paper size / EPS route, then user: revert, back to PNG, just split old and new into two PNGs. Reverted b85d92c (macro back to PNG only, PDFs removed, make_results back); notes kept. New: `results/09_dis/dis_{old,new}_geometry_18x275_9x130.png` (montage, 18x275 above 9x130). The leftover ROOT run on lxplus was stopped.
- 2026-11-18: user wants one file per sample (the 4 per-sample PNGs dis_{,9x130_}{old,new}.png) → combined per-geometry PNGs deleted. `lambda_dis.C`: title above the 4 × 2 panels naming the sample, from the file names (e.g. "Λ-tagged DIS (Pythia8), ep 9×130 GeV, new B0 geometry (epic ec774d8)"; campaign files get "ePIC campaign 26.07.3 SIDIS …"); canvas 2400 × 1080. Reran the 4 own samples (numbers unchanged). Campaign not rerun (user: not needed); its committed png/txt kept. (A first rerun used wrong file names — dropped ".eicreconpr3116" — and read 0 events; redone.)
- 2026-11-18: Q: why is the old/new acceptance difference so large, and what is the surface area? (lxplus down → geometry read from GitHub eic/epic at 43f427e and ec774d8, `compact/far_forward/B0_tracker.xml` + `src/B0Tracker_geo.cpp`; scratch script `scratchpad/b0area/b0area.py` rasterizes the sensors, 0.25 mm grid.)
  - old: 4 layers (z 5895/6165/6435/6705 mm), each 36 trapezoids of 10°, full silicon (SiliconOxide) from r = 35 to 150 mm, except 6 shorter modules on the +x (electron) side (outer r 85–105 mm). 585–605 cm² per layer.
  - new: 4 stations (z 5850/6272/6601/6880 mm), staves with 3 AC-LGAD sensors of 16×16 mm on both faces of a support plate; 44/44/44/48 staves = 338–369 cm² of sensors, union per station 307/307/307/335 cm² (~52 % of old). Beam hole r = 36.75 mm (old inner r 35 mm), slot on the +x side: no sensors at |φ| < 45°.
  - straight-line coverage from the IP, ≥ 3 stations (solid-angle weighted): 5.5–20 mrad old 92 %, new 56 %; θ 5.5–8: 94 vs 32 %; 8–17: ~100 vs ~72 %; 17–20: 83 vs 33 %; φ −45…45°: 70 vs 0 %, elsewhere 99 vs 70–79 %. Consistent with the geantino result (95.3 vs 70.1 %, 8–18 mrad).
  - both daughters must be covered → the loss roughly squares (0.56² ≈ 0.31 vs 0.92² ≈ 0.85), and DIS Λs pile up at small θ where the new coverage is lowest.
  - Script added as `scripts/geometry/b0area.py`; summary section 10 updated.
- 2026-11-18: coverage maps: `scripts/geometry/b0area.py <dir> <out.png>` now also draws them → `results/02_geometric_acceptance/b0_coverage_maps.png`: per station the sensitive area in the station plane (with the 5.5 and 20 mrad circles at that z), and the number of stations a straight line from the IP crosses vs its direction (θx, θy). New geometry: no sensors at x > ~65 mm, and none for x > −40 mm at |y| < ~40–45 mm (beam-hole slot) → the hole is effectively a ~±45 mm square at stations 3–4 (θ ≈ 7 mrad), and stations 1–2 have nothing next to the hole on the electron side. Old map: tiny dots at module edges are rasterization artifacts.
  - Q&A: sensitive area = cm² of silicon per station plane (counts silicon outside the B0 cone too, e.g. the old disks reach r = 150 mm, beyond 20 mrad); straight-line coverage = fraction of directions in the 5.5–20 mrad cone (solid-angle weighted) whose line from the IP crosses sensors in ≥ 3 stations, i.e. where the silicon is and whether the stations line up. Neither is the Λ acceptance (displaced decay vertex, B0 dipole bends the π⁻, both daughters needed).
- 2026-11-19: coverage maps with the beamline (user: keep the previous plots too). `b0area.py <dir> out.png` now writes out.png (unchanged) and out_beamline.png: station panels (±235 mm) also show the proton pipe (Be tube r = 31 mm on the ion axis, src/forwardBeamPipeBrazil.cpp, same in both geometries), the electron final-focus quadrupole Q0EF (z = 5.8–7.0 m, on the electron axis at x = +z·tan 25 mrad = 146–172 mm, outer support r = 60.9 mm) and the B0 dipole bore (r = 200 mm, axis at global x = −145.8 mm). Old: the +x wedge cut-out hugs Q0EF; new: sensors end ~40 mm before it. → `results/02_geometric_acceptance/b0_coverage_maps{,_beamline}.png`.
- Note: the Mac work folder moved from ~/code/epic-all/epic to ~/code/epic (logs and repo copy now there).
- 2026-11-19: **lxplus is now the only working copy** (user: no local copy; code, logs and plots updated and run on lxplus). Logs (`notes/claude_log.md`, `notes/claude_commands.md`) are edited directly in the repo; the Mac copies are retired. The old Mac folder (`~/code/epic`, 143 files: early macros, an old plain copy of this repo, `notes/log.md` + plots, `my_log.md`, `p.json` = GitHub API page of EICrecon#3116) archived to `~/private/eic/mac_archive_2026-11-19/` (outside the public repo, checksums verified).
  - Geometry files for `b0area.py` now in `$EIC_TOP/b0geo` (= ~/private/eic/b0geo); the coverage maps were re-made on lxplus (same figures, lxplus matplotlib) and are part of `make_results.sh 02` (printout `b0_coverage_maps.txt`).
  - User confirmed: the Mac folder ~/code/epic was emptied (contents in ~/private/eic/mac_archive_2026-11-19/).
- 2026-11-19: coverage maps moved to their own folder `results/10_b0_geometry/` (b0_coverage_maps{,_beamline}.png + .txt; user request); new section `make_results.sh 10` (removed from 02). Rerun: figures byte-identical.
- 2026-11-19: README updated for results/09_dis (Λ-tagged DIS: setup row, definitions of B0-direction Λ and fiducial efficiency, results table with fiducial efficiencies, findings, campaign) and results/10_b0_geometry (area and coverage table, beamline explanation); repository layout, reproduce commands, data folders and pitfalls (pythia8-config OUT, session-bound jobs → condor, campaign EICrecon pre-#2901) extended.
- 2026-11-19: claude_summary.md: section 10 extended (plot layout, definitions, Λ fate breakdown, fiducial vs per-daughter efficiencies), new section 11 (B0 geometry: area, coverage, beamline), open points added.

### Kaon structure function: what is missing (2026-11-19)
- Question: what is needed to go from the Λ/B0 study to a kaon structure function measurement (Sullivan process e p → e′ K⁺(virtual) Λ X, tagged by a forward Λ).
- Found: the ePIC campaign 26.07.3 has a dedicated Sullivan sample, RECO only: `/eic/EPIC/RECO/26.07.3/epic_craterlake/EXCLUSIVE/MESON_SF_ABCONV/eicMesonSFGen-1.0.0/ep/{5x41,10x100,9x130,9x275,18x275}`, all `K+Lambda`, only 2–4 files per energy, 100 events/file, ~70 MB. Λ status 1 (Geant4 decays it); K⁺ goes to the central detector.
- Generated Λ angle wrt the proton beam (one file = 100 events each; beam frame = rotate by +25 mrad):
  | beam | <4.5 mrad | 4.5–5.5 | 5.5–20 (B0) | 20–40 | <x_L> | Λ ends before 5.8 m |
  |---|---|---|---|---|---|---|
  | 5x41 | 0 | 1 | 27 | 72 | 0.71 | 97 |
  | 10x100 | 7 | 2 | 91 | 0 | 0.74 | 62 |
  | 9x130 | 11 | 7 | 82 | 0 | 0.74 | 50 |
  | 18x275 | 73 | 27 | 0 | 0 | 0.75 | 42 |
  ⇒ B0 Λ → p π⁻ is the main tag at 10x100 / 9x130; at 18x275 the Λ goes to ZDC / Roman-pot / off-momentum angles (n π⁰ in the ZDC, p π⁻ with the proton in RP/OMD).
- 18x275 file: `ReconstructedLambdas` (EICrecon `LambdaReconstruction`, ZDC n + π⁰ → γγ) is empty in all 100 events; no charged-Λ (p π⁻) reconstruction exists in EICrecon main (#2926 open). Campaign reco predates #2901, so B0 tracking of Λ daughters ~0 there (as for the SIDIS sample) ⇒ must re-reconstruct, but MESON_SF is RECO only (no FULL) ⇒ resimulate from the generator.
- Missing pieces listed in the answer: Sullivan generator in own chain (eicMesonSFGen); 9x130 / 10x100 focus; p π⁻ vertex + Λ 4-vector reconstruction (decay vertex, no truth); event kinematics (x, Q², y from the scattered electron), t and x_L from the Λ, x_K = x/(1−x_L); beam effects (afterburner) for t resolution; backgrounds (non-Sullivan Λ from Pythia DIS = our lambda_dis samples, Σ⁰ → Λγ); acceptance/efficiency in (x_K, Q², t, x_L) bins, flux-factor extraction, luminosity; ZDC n π⁰ channel and RP/OMD for 18x275.
- Scratch files: /tmp/gninio/ksf (peek*.C, one file per energy).
- 2026-11-19: next studies (Λ polarization, kaon structure function, kaon EM form factor) added to claude_summary.md; each to be done in its own session, in this repository.

### Kaon SF follow-up (2026-11-25): Λ-tagged DIS vs Sullivan, x_L vs θ
- User: confused — the Pythia Λ-tagged DIS samples (18x275 and 9x130) had Λs in the B0, so why "0 % in B0 at 18x275", and why a new sample?
- New `macros/exploration/lambda_xl_theta.C` (RDataFrame; a first TTree::Draw version with 3 columns of a vector branch gave misaligned garbage): generated Λs (status 1|2), x_L = p_z/E_p and θ in the beam frame, |t| = −(P_beam − P_Λ)², pT. Run on all campaign MESON_SF files (BNL xrootd) and the old-geometry DIS reco files (same generated events in both geometries).
- High-x_L (> 0.6) Λs — the kaon SF region:
  | sample | Λs | x_L > 0.6 | of which 5.5–20 mrad (B0) | θ median (x_L>0.6) | |t| median |
  |---|---|---|---|---|---|
  | Sullivan 5x41 | 400 | 306 | 75 | 26 mrad | 1.08 |
  | Sullivan 10x100 | 200 | 147 | 134 | 10.5 | 1.05 |
  | Sullivan 9x130 | 400 | 299 | 239 | 8.6 | 1.16 |
  | Sullivan 18x275 | 200 | 160 | **0** | 4.0 | 1.14 |
  | Pythia DIS 9x130 | 1016 | 244 | 162 | 7.2 | 0.90 |
  | Pythia DIS 18x275 | 1036 | 144 | **13** (at |t| ≈ 2 GeV²) | 3.0 | 0.73 |
- Pythia 18x275 B0-direction Λs: 417, of which 404 at x_L < 0.6 (167 / 180 / 57 in x_L 0–0.2 / 0.2–0.4 / 0.4–0.6) ⇒ the earlier B0 results are right, but those Λs are mostly not in the kaon SF region.
- θ ≈ pT / (x_L E_p) with pT ≈ 0.4–1.2 GeV at every energy ⇒ θ scales as 1/E_p. Sullivan sample has a hard edge θ_max · E_p ≈ 1.5 GeV (5.47 mrad at 275, 11.2 at 130, 14.9 at 100, 36 at 41): a generator phase-space limit (x_L ≥ 0.4, |t| ≲ 1.9 GeV²), so 0 % in B0 at 18x275 is not a statistics effect.
- Conclusion: at 18x275 kaon-SF Λs (both generators) go below the B0 (ZDC/RP/OMD); at 9x130 and 10x100 the B0 sees most of them. The Pythia Λ-tagged DIS sample can be used to start (cut x_L > 0.6, small |t|); the Sullivan generator is needed later as the signal model for the extraction (flux factor, t dependence), not to start.

### Kaon SF step 1 (2026-11-25): x_L > 0.6 on the 9x130 Λ-tagged DIS samples
- `macros/dis/lambda_dis.C`: new last argument `xLMin` (default 0 = unchanged; regression check on 9x130 old: printout identical to results/09_dis). With xLMin > 0: B0-direction Λs need x_L = p_z(beam frame)/E_p > xLMin (E_p from the file name), forward (+,−) pairs need x_L of the summed momentum > xLMin (no truth); title gets "x_L > …"; extra `<out>_xl_t.png`: x_L and |t| of the selected Λs (generated, both reconstructed with hit seeding) and the reco − true x_L, |t| of the reconstructed Λ (p + π⁻ momenta, Λ mass).
- `make_results.sh 11` → results/11_kaon_sf/dis_9x130_{old,new}_xl06 (~2 min).
- Results, 1000 events each, 162 B0-direction Λs with x_L > 0.6 (both geometries; mean x_L 0.71, mean |t| 1.38 GeV², none below ~0.5 GeV² — the 5.5 mrad lower edge of the B0 means pT ≳ 0.4–0.5 GeV):
  | 9x130, x_L > 0.6 | old | new |
  |---|---|---|
  | p π⁻ / before 5.8 m | 84 / 71 | 73 / 58 |
  | both accepted, per p π⁻ | 61.9 % | 30.1 % |
  | fiducial eff both, truth / hit | 69.2 / 82.7 % | 63.6 / 81.8 % |
  | A×ε per p π⁻, truth / hit | 42.9 / 51.2 % | 19.2 / 24.7 % |
  | both reco per B0-dir. Λ, truth / hit | 22.2 / 26.5 % | 8.6 / 11.1 % |
  | mass ±10 MeV, truth: S / B; hit: S / B | 30 / 1; 31 / 2 | 9 / 0; 11 / 0 |
  | x_L reco − true (hit): mean, RMS | +0.012, 0.033 | −0.010, 0.014 |
  | |t| reco − true (hit): mean, RMS [GeV²] | −0.025, 0.080 | −0.003, 0.049 |
- vs no cut (results/09_dis): acceptance and π⁻ efficiency are higher at high x_L (harder π⁻), and the combinatorial background almost disappears (hit, ±10 MeV: old 89/24 → 31/2, new 34/8 → 11/0). Reconstructed Λs have larger mean |t| (1.58 / 1.83 vs 1.38 GeV² generated): acceptance favours larger angles. No beam effects in the simulation, so the |t| resolution is optimistic. Statistics small (18–43 reconstructed Λs).

### Kaon SF step 2 (2026-11-25): DIS kinematics from the scattered electron
- User: go ahead with the scattered electron; keep notes/claude_summary.md updated as we go (new section 12).
- Collections: InclusiveKinematics{Truth,Electron,ESigma,Sigma,DA,JB,ML}; EICrecon (reco.cc) feeds all
  reconstructed methods with ScatteredElectronsTruth (track truth-matched to the scattered e⁻, in
  ReconstructedChargedParticles, podio ID 0x538857ff, resolved with podio-dump in eic-shell).
- Diagnostics (scratch macros /tmp/gninio/ksf/kin_diag.C, ele_diag.C, 9x130 old, 1000 events):
  own truth from MCParticles (beams status 4, scattered e⁻) = InclusiveKinematicsTruth exactly; but every
  reco method had Q² spread ±25 % (16–84 %) and electron-method x −73 % median, while the electron track
  itself is fine (dθ ≈ 0.3 mrad, dp/p 1–7 % at η −3.5…−2). Q² bias −36 % at η −3.5…−3.
- Cause: EICrecon `round_beam_four_momentum` puts the beams into the ePIC frame (e⁻ along −z, crossing
  0; proton at −25 mrad; 9 GeV is in its list). Our ddsim `--crossingAngleBoost -0.025` boosts the whole
  event: beam e⁻ (−0.225, 0, −9.0), i.e. tilted 25 mrad. Campaign files (afterburner): beam e⁻ px/|pz|
  ~1e-4, proton −0.025 (checked in MESON_SF 9x130 and SIDIS 9x130). Hadron side identical ⇒ B0 results ok.
- New `macros/kaon/kaon_kinematics.C`: own electron-method invariants with the true beams; Λ candidate =
  best hit-seeded forward pair in ±10 MeV with x_L > 0.6 (no truth); x_K = x / (1 − x_L). Added to
  `make_results.sh 11` → results/11_kaon_sf/kin_9x130_{old,new}.{txt,png}.
  - First version counted only candidates with valid electron kinematics (22 vs 31 signal of step 1);
    10 events had reco y ≤ 0 (low y). Now all candidates are counted and "no e⁻ kinematics" is listed.
- Results (old / new B0): scattered e⁻ found 97.8 / 97.2 %. Q² within a few %; x at y < 0.01 unusable
  (median −0.90), 0.01–0.05 −0.33 [−0.73, +0.74] / −0.39 [−0.78, +0.48], 0.05–0.2 ±25–30 %, > 0.2 few %.
  EICrecon's own: Q² ±25 % at all y (frame). Events with a B0-direction Λ at x_L > 0.6: 162 (111 at
  y < 0.01, 29 at 0.01–0.05, 22 above). Candidates: old 32 (30 signal; 21 at y < 0.01, 8 without e⁻
  kinematics), new 9 (9; 5 at y < 0.01). x_L reco − true +0.012 [−0.009, +0.031] old, −0.008 new.
- Next: hadronic-final-state methods (Σ / eΣ / DA) in the right frame for low y; decide whether to
  redo the simulation with the afterburner.

### Project website (2026-11-25)
- User: in addition to the notes, keep a website to follow steps, methods and conclusions.
- Page "Kaon Structure Function Notebook" (private claude.ai artifact, https://claude.ai/artifact/QCeLBwphJFRByy3osqmvMo):
  status (where we are / latest conclusion / next), analysis-chain progress, one entry per step
  (question, method, result, conclusion, figures with an old/new B0 toggle), B0/Λ foundation, open
  issues, definitions, how to reproduce. Master copy: `docs/site/kaon_notebook.html` + `docs/site/figs/`
  (copies of results PNGs). Publishing needs a staging copy in the Mac working directory (~/code/epic/site).
  Updated after each step, together with these notes.

### Kaon SF step 3 (2026-11-25): hadronic-final-state methods
- User: go ahead with the HFS methods; the website will hold all EIC B0 work (next EM form factor, then Λ polarization).
- EICrecon HadronicFinalState = ReconstructedParticles (MatchClusters: hit-seeded charged particles + ECal clusters;
  no HCal) minus the scattered electron, boosted with the rounded ePIC beams ⇒ wrong frame for our samples.
- Dev macros /tmp/gninio/ksf/hfs_dev.C, sig_split.C: inverse boost β_x = −p_x/E(total beams) gives beam |p_x| 2e-11;
  closure exact except −6 % at y < 0.01; reco Σ_h 25–60 % low; generated Σ_h at y < 0.01: 53 % at η > 3.5.
- `kaon_kinematics.C` rewritten: methods electron, JB, DA, Σ, eΣ, hybrid (DA if y_DA < yHybrid = 0.05) in the
  head-on frame; closure printout; x and Q² resolution per method and y bin (all events and high-x_L Λ events);
  x_K per method for signal candidates, all and with y_DA > yMin = 0.01; 4 x 2 figure. `make_results.sh 11` rerun.
- Results: see summary section 12, step 3. Old: candidates with y_DA > 0.01 13 (12), x_K hybrid −0.00 [−0.17, +0.21];
  new 4 (4), +0.16 [+0.02, +0.82]. DA best at low y; electron best above y ≈ 0.05.
- Commit 0cd38bd.
- Website: now the "EIC B0 Notebook" (same URL https://claude.ai/artifact/QCeLBwphJFRByy3osqmvMo, version 2) for all
  B0 work: studies overview (Λ in the B0 done; kaon SF in progress; kaon EM form factor next; Λ polarization planned),
  kaon SF steps 0–3, open issues, definitions, reproduce. Master copy docs/site/kaon_notebook.html.

### What is eicMesonSFGen (2026-11-25)
- User: are Sullivan and our Pythia DIS the same process? (No: Pythia = remnant fragmentation, Sullivan = kaon
  exchange; same final state.) Then: what is eicMesonSFGen and how does it work?
- Source: github.com/JeffersonLab/eic_mesonsf_generator, tag v1.0.0 (only tag), src/EIC_mesonMC_Lambda.cpp. No repo
  named eicMesonSFGen. Fork/maintainer copy avnishphy/EIC_mesonsf_generator; kaon projections also cite
  avnishphy/kaon_sullivan_gen and JeffersonLab/meson-structure.
- How it works: flat sampling (Q² uniform in [Q2Min, Q2Max], ln x uniform, e′ φ uniform, Λ isotropic in the proton
  rest frame with |p| ≤ pSMax, uniform in p³); weight xsec_tagged_dis = cdissigma_p (CTEQ6 inclusive) × fk/F2N,
  fk = f2kp (kaon splitting function, s-exp form factor, cutoff L) × kaon F2; options t-exp or ZEUS-type F2L.
  t_min cut. Outputs ROOT trees (with weights), LUND, "pythia" text and HepMC3; HepMC "E" line has no weight; K⁺ =
  pSpectator_Rest − (Λ + X) which equals −q (checked: K⁺ = e′ − e_beam in every event).
- Campaign files (9x130, 400 events): EventHeader.weight 0, _EventHeader_weights empty, GP* empty; final state exactly
  e′, K⁺, Λ; momentum not conserved. Q² median 185 GeV² [29, 418], x 0.20, y 0.20 (our Pythia: Q² 2.0, x 0.053, y 0.0105).
- Consequence: campaign Sullivan = unweighted phase space. Step 0 Sullivan fractions are phase-space fractions (the
  angle scaling stands). For a signal model run the generator ourselves, keep the weight, hadronize X.
- Scratch macro /tmp/gninio/ksf/q2camp2.C.

### Λ filter efficiency, 9x130 (2026-11-25)
- User: what is the Λ filter efficiency of the Λ-tagged DIS generation, with and without the θ filter (9x130 only).
- With the θ < 25 mrad filter (production logs): s401 500 / 7199 = 6.95 %, s402 500 / 7640 = 6.54 %, together 1000 / 14839 = 6.74 %.
- Without it: same generator, THMAX = 3200 mrad (seed 912, 2000 kept, $EIC_WORK/nofilt_9x130, not kept): 2000 / 22661 = 8.83 %
  of NC DIS events (Q² > 1) have a final-state Λ (3122; anti-Λ not counted), 0.090 Λ / event. Pythia σ(Q² > 1) = 0.484 µb.
- Per generated event, from the same run: Λ at θ < 25 mrad 6.68 % (75.7 % of the Λ events; matches production 6.74 %),
  Λ at 5.5–20 mrad 4.64 %, B0-range Λ with x_L > 0.6 1.00 %, any Λ with x_L > 0.6 1.50 %.
- Side finding: the 18x275 s301 gen log is a copy of s302 (both say 7005 generated; the old shared gen.log bug); the
  events differ (checked). s301 had 6991 generated per the 2026-11-12 log. Also an 18x275 no-filter run: 9.60 % with a Λ.

### tagged-Lambda-DIS generator (2026-11-25)
- User: did we use `tagged-Lambda-DIS` as well? No (not in the repo, not in any ePIC campaign: RECO 26.07.x has only
  EXCLUSIVE/MESON_SF_ABCONV for this physics).
- github.com/rong-wang-impcas/tagged-Lambda-DIS (R. Wang, IMP CAS; G. Xie et al., Chin. Phys. C 46 (2022) 064107,
  arXiv:2109.08483, kaon SF at EicC); last push 2023-08, no tags. ROOT macro (test.cpp), output = ROOT tree only.
- How it works: sample Q², x_B, x_L, t uniformly (t within the kinematic t_min/t_max for M_X²); build e′ and Λ
  four-vectors exactly (Λ from t and x_L in the proton rest frame, boost to the collider frame; crossing angle settable);
  d⁴σ/dQ² dx_B dx_L dt = (4πα²/x Q⁴)(1 − y + y²/2) F2_K(x_K, Q²) · f_K/p(x_L, t), f = (1/2π)·14.688·(1 − x_L)(−t)/(m_K² − t)²
  · exp(−(m_K² − t)/(1 − x_L)); F2_K from the IMParton kaon global-fit grid; SamplingMode 1 = accept/reject against a
  fixed max_d4sigma = 100 nb ⇒ unweighted, physical events. X only as M_X² (not generated). Λ decay forced to n π⁰
  (π⁰ → γγ), with EicC-type smearing and decay vertices in the tree.
- Compared with eicMesonSFGen (campaign): physical (unweighted) distributions and consistent kinematics; but no HepMC,
  no X, forced n π⁰ decay, max_d4sigma must be checked at 9x130. Candidate signal model: run at 9x130 / 10x100, write
  e′ + undecayed Λ (+ X from a simple model or Pythia) to HepMC, afterburner, our chain.

### More 9x130 Λ-tagged DIS events on condor: software update first (2026-11-25)
- User: leave the Sullivan generators; produce more events with condor. Plan: 9x130, 20 jobs × 500 kept events
  (seeds 403–422), both geometries, ~3.8 GB per job (~76 GB on EOS; 46 GB used). Condor queue of the user was empty.
- Smoke test (2 events, seed 999, /tmp) with the current chain: gen and sim OK, **reco FAILED**: EICrecon_pr3116
  cannot load libalgocore.so.1.0 — eic-shell uses the CVMFS "nightly", which moved to algorithms 2.2.0. Our build
  links algorithms-2.0.0-sczj5f4… (+ edm4eic 2ae1454…, jana2 2026.03.01, podio 1.8, dd4hep 1.38, root 6.40.04);
  no tagged image matches (26.11-stable 4/6). The production nightly of 2026-11-12/14 has no tag.
- EICrecon#3116 was merged on 2026-11-23 (head 47e7365); the nightly of 2026-11-24 has EICrecon ff59ecf
  (2026-11-22), 13 commits behind the merge ⇒ no hit seeding in the container yet.
- Fix: pin the container in scripts/env.sh (SIF = nightly image of 2026-11-24,
  /cvmfs/singularity.opensciencegrid.org/.images/c1/0bb172fa…) and build in it: EICrecon_main_1125 (main, with
  #3116), epic_43f427e_n1124 (old B0), epic_ec774d8_n1124 (new B0, = 26.11.0). Production script: output tag RTAG
  (default pr3116); condor .sub passes RECO, OLD, NEW, RTAG. New files: *.eicreconmain1125.edm4eic.root.
- Note: new samples use a newer container and EICrecon than s401/s402; re-reconstruct those from their edm4hep for a
  consistent set if needed.

### x_K distributions (2026-11-25)
- User: plot the x_K distributions (in addition to the other x plots) for the Sullivan-like sample (= our Pythia
  Λ-tagged DIS with a B0-direction Λ at x_L > 0.6, 9x130).
- `kaon_kinematics.C` now also writes `<outbase>_xK.png` (3 x 2): generated x_K (all, y > 0.01) and true x_K of the
  reconstructed signal candidates (all, y_DA > 0.01); reconstructed x_K per method vs true for the same candidates;
  reco vs true event by event (pass / fail y_DA > 0.01); resolution per method; x_K vs Q² (true) with the candidates.
  results/11_kaon_sf/kin_9x130_{old,new}_xK.png (numbers unchanged).
- Old B0: generated x_K median 0.35 (mostly > 0.2); 51 of 162 at y > 0.01. Candidates with y_DA > 0.01 (12) sit at
  x_K ≈ 0.01–0.2: the y cut removes high x_K (large x ↔ small y at Q² 1–5). x_K hybrid −0.00 [−0.17, +0.21].
  Candidates with y_DA ≤ 0.01 still lie near the diagonal (DA ~20–30 % high): to recheck with more statistics.

### 9x130 production submitted (2026-11-25)
- Builds in the pinned container (SIF nightly 2026-11-24): EICrecon_main_1125 = EICrecon main 378d6ae
  (2026-11-25, contains #3116), epic_43f427e_n1124 (old B0), epic_ec774d8_n1124 (new B0). All BUILD_OK.
- Smoke test 10 events (seed 998, /tmp/gninio/smoke2): ALL_OK in 2 min; lambda_dis.C runs on the
  *.eicreconmain1125.edm4eic.root files; hit-seeded B0 tracks present (proton 2/2, one Λ in the new geometry).
- x_K axes now linear (user request); in linear bins generated x_K is broad over 0–1 with most events < 0.1
  (median 0.33); events with y > 0.01 are all at x_K < 0.2.
- Condor cluster 20204682: 20 jobs, BEAM 9x130, seeds 403–422, N = 500 kept each (10 000 events), RECO=EICrecon_main_1125,
  OLD=epic_43f427e_n1124, NEW=epic_ec774d8_n1124, RTAG=main1125 → $EIC_DATA/lambda_dis_9x130/dis_lambda_9x130_{old,new}_s4NN.*;
  logs ~/private/eic/condor_logs/dis_9x130_s4NN.20204682.{out,err}. Expected ~40 min per job once running.

### 9x130 production done (checked 2026-11-26)
- Condor cluster 20204682: 20 / 20 jobs ALL_OK, normal termination, finished 2026-11-25 20:59–21:55.
- 10 000 kept events (152 781 generated, 6.55 % with a Λ at θ < 25 mrad), seeds 403–422, old and new geometry:
  40 *.eicreconmain1125.edm4eic.root + 40 edm4hep + 20 hepmc in $EIC_DATA/lambda_dis_9x130 (79 GB in the folder).
- Next (proposed): rerun the kaon SF analysis (make_results 11) on the main1125 files.
- 2026-11-26: website (EIC B0 Notebook, version 10): Definitions section expanded and grouped — samples and detector (beam frame, B0-direction Λ, Λ → pπ⁻ decay, stations, decay before the B0, seeding, reconstructed daughter), acceptance and efficiency (accepted daughter, acceptance A, tracking efficiency, fiducial efficiency, A×ε, yield Y = f_pπ·A×ε, per generated Λ, geometric acceptance, sensitive area vs coverage), mass and selection (forward tracks, candidates, signal/background, purity), kaon kinematics; contents rail links to each group.
- 2026-11-26: README Definitions replaced by the grouped definitions of the website (samples and detector, acceptance and efficiency with A, ε, fiducial ε, A×ε, yield, mass and selection, kaon kinematics). Website version 11: the contents rail marks the section on screen (and its study / group), and keeps it visible.

### Kaon SF with 10 000 events (2026-11-26)
- User: go ahead with the analysis on the 10 000 new events. `make_results.sh 11` now also runs the *_10k outputs
  (seeds 403–422, *.eicreconmain1125.edm4eic.root); the four jobs were run in parallel by hand.
- kaon_kinematics.C first read 0 events: newer EICrecon writes InclusiveKinematicsTruth only as an index
  (InclusiveKinematicsTruth_objIdx) into InclusiveKinematicsTruthBare. The macro now uses TruthBare when present (old
  files unchanged: 500-event check 0 differences). Own truth vs TruthBare: 42 / 10 000 events differ by > 0.1 % in Q²
  (not investigated; the newer EICrecon may pick a different scattered electron in a few events).
- Λ side (lambda_dis.C, x_L > 0.6), old / new B0, hit seeding: 1513 B0-direction Λs (15.1 % of events); p π⁻ 650 / 694;
  both accepted 59.5 / 30.8 % of p π⁻; A×ε per p π⁻ 49.7 / 24.8 %; per B0-dir. Λ 21.3 / 11.4 %; fiducial eff both
  82.9 / 79.4 %; mass ±10 MeV S/B 241 / 8 and 147 / 4; x_L reco − true RMS 0.037 / 0.024; |t| RMS 0.094 / 0.088 GeV².
- Kinematics: as with 1000 events (DA best at y < 0.05, electron above; reco Σ_h low). Events with a high-x_L Λ:
  1041 at y < 0.01, 299 at 0.01–0.05, 173 above.
- Λ candidates (best pair ±10 MeV, x_L > 0.6): old 227 (220 signal), with y_DA > 0.01: 79 (77); new 138 (135), 50 (50).
- x_K reco/true − 1 (signal, y_DA > 0.01), old / new: hybrid +0.10 [−0.22, +1.19] / +0.05 [−0.32, +0.46];
  electron −0.09 [−0.80, +0.23] / −0.12 [−0.75, +0.43]; DA +0.15 [−0.18, +1.34] / +0.19 [−0.18, +0.78].
  Core about ±20 %, long upper tail (DA positive bias, hybrid switch at 0.05 too high for 0.05–0.2).
  The 1000-event result (hybrid −0.00 [−0.17, +0.21], 12 events) was optimistic.
- Generated x_K falls from 0 (median 0.23); y > 0.01 events almost all at x_K < 0.15. Candidates below the y cut scatter
  widely at high x_K (DA) ⇒ the earlier hint that DA could recover high x_K does not hold.

### Another 10 000 events at 9x130 (2026-11-29)
- User: generate additional 10 000 events and repeat. Same chain: condor cluster 20349860, seeds 423–442, 500 kept each,
  RECO=EICrecon_main_1125, OLD=epic_43f427e_n1124, NEW=epic_ec774d8_n1124, RTAG=main1125, pinned container (still on CVMFS).
- AFS (user.gninio) at 98 % (10.29 / 10.49 GB): the jobs only read the builds from AFS and write to EOS (condor logs are a
  few KB), so production is not affected. Largest AFS users: .vscode-server 4.0 GB, private/yytautauAnalysis 3.4 GB,
  private/eic 1.1 GB (superseded builds EICrecon, EICrecon_pr3116, epic, epic_43f427e: ~610 MB). Nothing deleted (user to decide).
- Plan: analysis on all 20 000 events (seeds 403–442, pattern s4??) → results/11_kaon_sf/*_20k.

### Expected precision of F2K (2026-11-29)
- User: no closure test for now; wants the simulation-based expected sensitivity (precision).
- New `macros/kaon/kaon_sensitivity.C` (+ `macros/kaon/KaonKin.h`, shared kinematics: frame boost, methods):
  normalization L_MC = nGen / sigma (nGen = all generated DIS events incl. the Λ filter, from the GEN_SUMMARY lines;
  sigma(Q² > 1) = 482.8 nb at 9x130); selection without truth (Λ candidate ±10 MeV, x_L > 0.6, hybrid kinematics,
  0.01 < y_DA, y_hyb < 0.95); bins of reconstructed x_K {0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5} × Q² {1, 2, 5, 20, 100};
  per bin expected S, B at L (10 fb⁻¹; 100 fb⁻¹ also drawn), stat. precision sqrt(S+B)/S, purity, stability,
  MC statistical uncertainty 1/sqrt(N_MC). make_results 11 → results/11_kaon_sf/sens_9x130_{old,new}_{10k,20k}.
- 10k events = 0.316 pb⁻¹. Selected signal cross section 228 pb (old B0) / 145 pb (new B0) ⇒ 2.3 M / 1.45 M tagged events
  at 10 fb⁻¹; per (x_K, Q²) bin stat. precision 0.2–0.6 % (old), integrated 0.07 %.
- Conclusion: data statistics are not a limit; each MC event stands for ~31 600 events at 10 fb⁻¹. The projection is
  limited by (1) MC statistics for the acceptance correction (1–11 MC events per bin ⇒ 30–100 %), (2) bin migration
  (purity often < 0.5 ⇒ unfolding), (3) systematics not estimated (kaon flux model, normalization, acceptance, the
  B0 |t| > ~0.5 GeV² range). Rates are Pythia's (includes non-Sullivan Λs; the Sullivan fraction is model dependent).

### 20 000 events (2026-11-29)
- Condor cluster 20349860: 20 / 20 ALL_OK; seeds 423–442, 10 000 kept from 154 516 generated. Total 20 000 events
  (seeds 403–442) from 307 297 generated = 0.636 pb⁻¹.
- results/11_kaon_sf/*_20k (dis, kin, sens; old / new B0):
  - Λ side: 3017 B0-direction Λs at x_L > 0.6; both accepted 60.0 / 31.8 % of p π⁻; A×ε per p π⁻ 49.1 / 26.1 %;
    mass ±10 MeV S/B 503/11 and 301/8; x_L RMS 0.036 / 0.023; |t| RMS 0.098 / 0.073 GeV².
  - candidates 471 (462) / 282 (275); with y_DA > 0.01: 168 (166) / 88 (87).
  - x_K reco/true − 1 (signal, y_DA > 0.01): hybrid +0.04 [−0.24, +0.76] / +0.11 [−0.29, +0.55]; electron −0.12 [−0.72, +0.19] /
    −0.12 [−0.61, +0.46]; DA +0.10 [−0.19, +0.99] / +0.20 [−0.18, +0.85].
  - expected precision: selected signal σ 244 / 126 pb (10k: 228 / 145, within the ~8–10 % MC stat.); 2.4 M / 1.3 M events
    at 10 fb⁻¹; 0.15–0.8 % per (x_K, Q²) bin; MC stat. per bin 19–100 %.
  - own truth vs TruthBare: 73 / 20 000 events differ (0.4 %, as before).

### Scattered electron without truth (2026-11-29)
- User: can we reconstruct the electron as well? (Until now: ScatteredElectronsTruth, the truth-matched track.)
- EICrecon: ReconstructedElectrons = charged ReconstructedParticles with an ECal cluster and 0.9 < E/p < 1.2;
  ScatteredElectronsEMinusPz ranks candidates by E − pz without boosting to the head-on frame (wrong frame for our samples).
- New `macros/kaon/electron_id.C` (study) and `PickElectron` in `macros/kaon/KaonKin.h`: negative ReconstructedElectrons,
  largest pT in the head-on frame. (A "closest E − pz to 2 E_e" choice is not discriminating as implemented: all
  candidates are in the sum anyway; E − pz is an event-level cut. Same choice as max pT in practice.)
- 5000 events (old B0), events with a B0-direction Λ at x_L > 0.6: candidate exists in 88 / 89 / 87 % (y < 0.01 /
  0.01–0.05 / 0.05–0.2) and the chosen candidate is the true electron in all of these except ~1 %; x resolution unchanged.
  At y > 0.2 (soft electron) only 21–50 % and wrong choices appear (few events there).
- Missed true electrons (~14 % of events): 1/3 no ECal cluster attached, 2/3 E/p outside 0.9–1.2 (mostly > 1.2, median
  1.31: cluster with a brems photon); concentrated at η −2…−1 (backward ECal–barrel transition, 36 % missed) and η < −3.
  A wider E/p window would recover many.
- `kaon_kinematics.C` and `kaon_sensitivity.C` take a last argument electron = "truth" (default, regression identical) or "reco".
  Note: never load both macros in one ROOT session (kaon_kinematics.C has local copies of the KaonKin.h names).
- 20 000 events with the reco electron (results/11_kaon_sf/*_20k_recoe), truth → reco e⁻, old / new B0:
  electron found 97.7 → 84.4 %; candidates with y_DA > 0.01: 168 → 137 / 88 → 74; x_K hybrid +0.04 [−0.26, +0.76] (old),
  +0.09 [−0.37, +0.47] (new), unchanged; selected signal σ 244 → 204 pb / 126 → 105 pb (−16…−17 %); integrated stat.
  precision at 10 fb⁻¹ 0.071 / 0.098 %.

### Sullivan sample: eic_mesonsf_generator / central meson-structure campaigns (2026-11-30)
- User: generate a new sample with eic_mesonsf_generator; choices: keep the events as generated (incl. the fake K⁺),
  unweight, 9x130, 10 000 events — but first try the centrally produced samples
  (https://jeffersonlab.github.io/meson-structure/campaign-2026-11/campaign-2026-11.html).
- Generator cloned at v1.0.0 into ~/private/eic/eic_mesonsf_generator (12 MB). Runs as ROOT macro
  (.L src/EIC_mesonMC_Lambda.cpp+; mainx(xMin, xMax, Q2Min, Q2Max, seed, N, pBeam, kBeam, smear)); output paths
  hard-coded to /w/eic-scshelf2104/... (to patch); has a beam-smearing option.
- Campaign 2026-11 (per the page): 40 000 K⁺Λ signal events per energy (5x41, 9x100, 9x130, 9x275) = first 500 events
  of 80 afterburner files of campaign 2026-07; container eic_xl:26.11-stable; EICrecon 1.43.0 (B0 secondary truth
  seeds #2901, no hit seeding #3116); also 2 µs / 200 ns frames with beam backgrounds; reco "in production" (2026-11-05).
  Generator name/version, weights and the K⁺/X content not stated.
- Access: files only on JLab ifarm (/work/eic3/users/romanov/meson-structure-2026-11, 2026-07 under /work/eic/users/romanov).
  Public JLab xrootd root://dtn2304.jlab.org:8443/ exports /jlab-osdf-ro/eic/EPIC/{cache,volatile,work} only: checked from
  lxplus, /work/eic3/... "stating path is disallowed", no users/ area under work/eic ⇒ not reachable without a JLab account.
- BNL xrootd (root://epicxrd1.sdcc.bnl.gov:1095): no 26.11 campaign (latest 26.07.x). MESON_SF_ABCONV/eicMesonSFGen-1.0.0 RECO only
  (no FULL): 26.03.1 and 26.04.1 at 5x41/10x100/10x130/18x275 (~800–1800 files); 26.07.1 at 5x41, 9x100, 9x130 (2000 files,
  616 GB, 500 events/file = 1 M events), 9x275, 10x100, 18x275; 26.07.3 2–4 files each.
- One 26.07.1 9x130 file: 500 events; final state e-, K+, Lambda with K+ = e-(scattered) - e(beam) (fake, 500/500); flat phase
  space (Q2 median 191 GeV2), no weights; B0 sim hits stored (7 / event) but NO B0 tracks (pre-#2901 reconstruction, no
  B0TrackerTruthSeeds) => usable only for hit-level acceptance, not for the reconstructed analysis. => generate ourselves
  (user choice: keep as generated, unweight, 9x130, 10 000 events).

### Sullivan sample with eic_mesonsf_generator + Sullivan reweighting (2026-11-30)
- Problem with the generator (default typ = 3): weight depends only on x, Q2 (sigma_DIS * 0.361 F2L/F2N); the Lambda is
  sampled flat in its proton-rest-frame momentum (|t| < 2 GeV2) => x_L, t flat, rates in the B0 region unreliable.
  User agreed: reweight with a Sullivan cross section, unweight, 9x130, 10 000 events, keep the fake K+; compare with Pythia.
- Generator (~/private/eic/eic_mesonsf_generator, v1.0.0) patched: output paths ./OUTPUTS; counter of ALL attempts
  (TRIALS_ALL, incl. rejected, needed for the normalization); ln Q2 sampling instead of uniform Q2 (efficiency).
  Needs links to cteq-tbls/ in the run folder. ~1M events / 2 min.
- New scripts/gen/msf_reweight.C: per event d4sigma/(dx dQ2 dx_L dt) (tagged-Lambda-DIS formula: s-exp. kaon flux,
  cutoff 1 GeV2, IMParton kaon F2, ~/private/eic/tagged-Lambda-DIS) / generator density (x * 2/E_rest / 2pi * Q2);
  sigma = V/nTrials * sum(w); Lambda-angle filter 3-25 mrad; accept/reject with w/wmax; writes HepMC3 (e-, Lambda, fake K+).
- Tests: uniform-Q2 200k raw: sigma 3.35 nb, unweighting eff 3.4e-4. ln-Q2 1M raw (9 220 587 trials): sigma 3.24 nb
  (agrees within 3 %), filtered 2.39 nb, eff 1.3 %, 10 000 kept = 4.19 pb-1. Kept: x_L median 0.59, |t| 0.86 GeV2,
  Lambda angle 5.5 mrad; 51 % at 5.5-20 mrad, 18 % also x_L > 0.6 (~0.43 nb vs ~4.8 nb in Pythia).
  Generator sampling check: (p_rest/pSMax)^3 deciles 11.4 ... 8.5 % (rejections depend mildly on p; counted in trials).
- Sample: $EIC_DATA/msf_9x130/gen/msf_9x130_10000.hepmc + 20 x 500 (msf_9x130_s501..520.hepmc), summary _gen.txt.
- Production chain: dis_lambda_sample.sh takes HEPMC (input file instead of Pythia) and PREFIX; condor .sub passes them.
- Smoke test failed: the pinned image (nightly 2026-11-24, by path) was deleted from CVMFS; no tagged image matches the
  builds. User: snapshot + rebuild. Nightly 2026-11-27 (.images/9f/28b306...) has EICrecon aa1da54 = our 378d6ae + 3
  commits (contains #3116) and epic-26.11.0 (= ec774d8, new B0) => RECO=container, NEW=epic-26.11.0; only the old B0
  needs a build (epic_43f427e_n1127). Image saved as $EIC_DATA/containers/eic_xl_nightly_2026-11-27.sif (apptainer build).
- Old B0 built in the 11-27 nightly: epic_43f427e_n1127 (BUILD_OK). apptainer build of a SIF failed (tar error on the
  empty /var/tmp of the CVMFS image) -> squashfs snapshot with mksquashfs (-e var/tmp) instead.
- Smoke test (5 Sullivan events, SIF = CVMFS path of the 11-27 nightly, RECO=container, OLD=epic_43f427e_n1127,
  NEW=epic-26.11.0, RTAG=nightly1127): ALL_OK in 3.7 min.
- Versions table added to claude_summary.md (user question).

### Sullivan sample: simulation, reconstruction, comparison with Pythia (2026-11-30)
- Condor cluster 20353352: 20 / 20 ALL_OK; msf_9x130_{old,new}_s501..520.eicreconnightly1127.edm4eic.root in $EIC_DATA/msf_9x130
  (43 GB). Chain: SIF = nightly 2026-11-27 (CVMFS), RECO=container (aa1da54), OLD=epic_43f427e_n1127, NEW=epic-26.11.0, HEPMC input.
- kaon_sensitivity.C: new last argument method = "hybrid" (default) | "electron" (cut yMin < y_e; x, Q2 from the electron);
  title from the sample. Default mode: numbers identical to before (only a printout line reworded).
- results/12_kaon_sullivan: lambda_dis (x_L > 0.6) and kaon_kinematics on Sullivan; kaon_sensitivity with the electron method
  (0.05 < y_e < 0.95; truth / reco e) for Sullivan (nGen 10000, sigma 2.38941 nb = 4.185 pb-1) and Pythia 20k; new
  macros/kaon/sens_combine.py: per bin S = Sullivan, B = Pythia (all its Lambdas) -> sqrt(S+B)/S.
- Lambda side, Sullivan vs Pythia (x_L > 0.6, old / new B0): B0-direction Lambdas 18 % vs 15 % of events; mean x_L 0.67 vs 0.72,
  mean |t| 0.93 vs 1.32 GeV2 (smaller angles); both accepted per p pi- 44.9 / 15.4 % vs 60.0 / 31.8 %; A x eff per p pi-
  34.6 / 11.1 % vs 49.1 / 26.1 %; x_L RMS 0.034 / 0.026; |t| RMS 0.081 / 0.117 GeV2; mass +-10 MeV S/B 228/1, 85/0.
- Kinematics on Sullivan: DA / hybrid unusable (only the fake K+ as hadronic final state; x_K tails to +30); electron method
  x_K -0.13 [-0.90, +0.15] (old).
- Selected (electron method, 0.05 < y_e < 0.95, all x_K/Q2): Sullivan 128 / 51 events (old / new, truth e) = 30.6 / 12.2 pb;
  Pythia 158 / 84 = 248 / 132 pb (ratio ~8-11). Many Sullivan events outside the bins (50 of 128: x_K < 0.005 or Q2 > 100).
- Combined precision at 10 fb-1, S = Sullivan, B = Pythia: B/S 10.7 (old, truth e), 11.6 (old, reco e), 13.2 (new, truth e),
  17.8 (new, reco e); integrated sqrt(S+B)/S 0.79 / 0.93 / 1.36 / 1.98 % vs 1/sqrt(S) 0.23 / 0.26 / 0.36 / 0.46 %; per bin
  ~1.2-3 % in the populated bins. B is an upper bound (Pythia fragmentation Lambdas partly the same physics).

### Sullivan sample with the afterburner (2026-11-30)
- User: use the afterburner and redo the Sullivan sample; keep the version without it for comparison.
- Until now all samples: head-on generator + ddsim --crossingAngleBoost -0.025 (pure boost; electron beam tilted; no
  beam divergence, energy spread or vertex smearing).
- abconv in the 11-27 nightly has no 9x130 preset (auto mode refuses 9x130); the JLab meson-structure pipeline
  (msf-simulation-pipeline, 10_create_afterburner_jobs.py) uses --preset=ip6_ep_130x10 for 9x130 (hidden preset name, works):
  crossing angle 25 mrad hor (0.1 mrad ver), crab cavities, ion emittance 30 / 2.7 nm, beta* 940 / 85 cm, divergence
  0.18 mrad; electron emittance 20 / 1.3 nm, beta* 1430 / 180, divergence 0.118 / 0.086 mrad; bunch lengths 70 / 7 mm.
- Same 10 000 generated Sullivan events (msf_9x130_s501..520) through abconv -> $EIC_DATA/msf_9x130_ab/gen/msf_9x130_ab_s5NN.hepmc.
- ddsim_hepmc.sh: XBOOST (default -0.025; 0 = no boost, for afterburner input); dis_lambda_sample.sh and the condor .sub pass it.
- Smoke test (5 events, XBOOST=0): ALL_OK; beams as from abconv (e along -z, p at -25 mrad + divergence), vertex z spread ~ cm.
- Condor submitted: PREFIX=msf_9x130_ab, XBOOST=0, same builds (RECO=container, OLD=epic_43f427e_n1127, NEW=epic-26.11.0).
- User asked about preset_ip6_ep_130x9: abconv 0.2.1 (/opt/local/bin/abconv in the eic_xl container, spack afterburner@0.2.1,
  github.com/eic/afterburner) has hidden presets not listed in --help, among them ip6_ep_130x9 and ip6_ep_130x10 (also eD,
  hidiv/hiacc *x9). Compared on the same 5 events: ALL written beam parameters identical (crossing angle 25 mrad, emittances,
  beta*, divergences 0.18 / 0.118 / 0.086 mrad, crab beta, bunch lengths) => the sample made with ip6_ep_130x10 equals what
  ip6_ep_130x9 gives. Use the name ip6_ep_130x9 for 9x130 from now on.
- Snapshot done: mksquashfs of the 11-27 nightly (141 min; apptainer build of a SIF had failed) =
  $EIC_DATA/containers/eic_xl_nightly_2026-11-27.sqfs (4.7 GB). eic-shell with it: eicrecon/ddsim/abconv, epic-26.11.0,
  EICrecon aa1da54 and our old-B0 build OK. scripts/env.sh now defaults SIF to it (EIC_DATA is defined before SIF).
- User: why is A x eff per p pi- 34.6 / 11.1 % (Sullivan) vs 49.1 / 26.1 % (Pythia)? Split: both accepted 44.9 / 15.4 vs 60.0 / 31.8 %;
  reconstructed given accepted 77.0 / 71.7 vs 81.5 / 81.4 % => mostly acceptance.
- New macros/kaon/compare_acc.C (results/12_kaon_sullivan/compare_acc_9x130_{old,new}): B0-direction Lambda -> p pi-, x_L > 0.6;
  distributions of angle, |t|, p, decay z (row 1), acceptance (row 2) and A x eff (row 3) vs each, Pythia vs Sullivan.
  Result: acceptance and A x eff vs angle (and vs |t| above ~0.75 GeV2) agree between the samples within errors; Sullivan
  Lambdas are concentrated at small angle (mean 7.1 vs 9.4 mrad; ~60 % at 5.5-8 mrad, new B0) and small |t| (0.93 vs 1.31 GeV2),
  where the acceptance is lowest (new B0: ~0 below 7 mrad, ~0.25 at 7-8, ~0.5 above 9; old B0: 0.15 at 5.5-6, 0.45-0.6 at
  6-8, ~0.7 above). The lower Sullivan values vs p and decay z only reflect this angle mix. Mean p 87 vs 93 GeV; decay z similar.
  => the difference is where the Lambdas are, not how the B0 sees a given Lambda.
- User wants compare_acc.C in the repo: committed (05aedf9) and added to make_results.sh as step 12 (all Sullivan results).
- compare_acc.C: also <outbase>_xsec.png, the same variables normalized to the cross section (d sigma/dX in pb per unit; each
  event weighs 1/L, L = 0.6365 pb-1 for Pythia 20k = 307297 / 482.8 nb, 4.185 pb-1 for Sullivan 10k = 10000 / 2.389 nb); log y.
  Unit-normalized figure unchanged. B0-direction Lambda -> p pi-, x_L > 0.6, old / new B0: Pythia 2119 / 2152 pb, reconstructed
  1042 / 561 pb; Sullivan 196 / 197 pb, reconstructed 68 / 22 pb (factor ~11 produced, ~15 / ~25 reconstructed).
- Afterburner Sullivan jobs (20353449): the watcher stopped early (condor_q returned nothing once, as on 11-14); 18 / 20 done,
  2 running; now waiting with condor_wait on the job event log.

### Sullivan with vs without the afterburner (2026-11-30)
- Condor 20353449: 20 / 20 ALL_OK (msf_9x130_ab_{old,new}_s501..520.eicreconnightly1127.edm4eic.root, $EIC_DATA/msf_9x130_ab).
- New macros/kaon/compare_ab.C: reconstruction with the NOMINAL beams (average of the sample's beam particles; no-AB:
  e (-0.225, 0, -9), p (-3.251, 0, 130); AB: e (0, 0, -9), p (-3.252, 0.014, 129.99)) vs truth with each event's beams.
  |t| split into beam-only (true Lambda, nominal - event beam) and detector-only parts.
- Results (median [16 %, 84 %]; RMS dominated by a few outliers), old / new B0:
  |t| beam-only with AB: [-0.027, +0.032] / [-0.032, +0.036] GeV2 (RMS 0.03; 0.18 mrad x ~87 GeV => dpT ~ 16 MeV, dt ~ 0.03).
  |t| total: no-AB [-0.052, +0.084] / [-0.026, +0.046]; AB [-0.056, +0.086] / [-0.054, +0.048] GeV2.
  x_L: unchanged ([-0.033, +0.035] old). Electron method Q2, x: unchanged (electron divergence 0.1 mrad negligible).
- Acceptance (compare_acc, same normalization 4.185 pb-1): old B0 both accepted 44.9 -> 52.3 %, A x eff 34.6 -> 40.7 %
  (reconstructed 67.9 -> 81.5 pb), gain at 5.5-8 mrad (steep acceptance edge); Lambda distributions identical. ~3 sigma,
  NOT understood (same crossing geometry relative to the proton beam; vertex smearing ~mm in x seems too small). New B0:
  15.4 -> 13.8 %, A x eff 11.1 -> 10.3 % (consistent). Possible check: event-by-event comparison (same generated events).
- Electron-method selection (0.05 < y_e < 0.95): old 128 -> 129 events (truth e), new 51 -> 41 (stat.).

## 2026-12-09: documentation reorganized
- User asked for my default way of keeping track. Proposal, accepted: website = results and conclusions with plots;
  notes/SUMMARY.md = the same as text + "Reproducing" section; notes/WORKLOG.md = chronological record; commands live in
  scripts and make_results.sh (git keeps the history), not in a separate md file.
- Renamed notes/claude_summary.md -> notes/SUMMARY.md, notes/claude_log.md -> notes/WORKLOG.md (notes/log.md is the
  user's own first log, now log_old.md, left untouched); claude_commands.md folded into the summary and removed
  (last version: git show 1e4dec8:notes/claude_commands.md).
- The two Sullivan steps done by hand on 2026-11-30 are now scripts:
  scripts/gen/msf_sullivan.sh (generator -> msf_reweight.C -> split with scripts/gen/hepmc_split.py) and
  scripts/gen/afterburner.sh (abconv in eic-shell, staged through $EIC_WORK). The generator patches are saved as
  scripts/gen/eic_mesonsf_generator_v1.0.0.patch.
- Tests: hepmc_split.py on msf_9x130_10000.hepmc reproduces the 20 EOS files byte for byte; msf_sullivan.sh with
  NRAW=20000 NOUT=40: TRIALS_ALL 184268, sigma 3.27 nb (3.24 nb with 1M), filtered 2.45 nb, 40 kept, split OK;
  afterburner.sh on 2 x 20 events: AB_ALL_OK, proton beam at -25 mrad, electron along -z.
- Fix found in the test: root -q exits with the macro's return value (mainx returns the event count), so the script
  ignores root's exit code and checks the printout (TRIALS_ALL, MSF_SUMMARY) instead.
- Order at the end of each step from now on: commit scripts/results -> summary -> worklog -> website -> push.
- Same day: the user asked for capital letters (my default convention): notes/SUMMARY.md and notes/WORKLOG.md;
  all references updated; workflow guide PDF re-rendered.

## 2026-12-09: old-B0 acceptance with the afterburner (open point of step 8)
- User approved the step. New macro macros/kaon/ab_acceptance.C (no-AB vs AB, same generated events): primary vertex,
  Lambda direction in the nominal beam frame, acceptance vs theta_x, theta_y, phi, decay z, straight-line x/y at z = 6 m.
- Results (results/12_kaon_sullivan/ab_acceptance_9x130_{old,new}): afterburner vertex x 0.004 +- 0.151 mm, z 1.0 +- 35.7 mm
  (no-AB: exactly 0); Lambda direction means change by < 0.3 mrad. Neither can move Lambdas across the B0 inner edge.
- Old B0: the gain is only at theta_x = -7 ... 0 mrad (x at 6 m = -45 ... 0 mm): acceptance 0.29-0.30 (no AB) vs
  0.43-0.44 (AB), ~3.5 sigma over two bins; all other bins agree. Mean decay z of all selected Lambdas 3.57 (no AB) vs 3.27 m
  (AB), accepted ones 2.69 m in both. New B0: 15.4 -> 13.8 % (agrees).
- ddsim draws its own random seed per job ("Choosing random seed for you"), so the Lambda decays of the two productions
  are independent: a fluctuation is possible. Test: both samples re-simulated with new seeds (same HepMC files):
  condor 20806157 (msf_9x130_r2, no AB) and 20806158 (msf_9x130_ab_r2, XBOOST=0) -> $EIC_DATA/msf_9x130{,_ab}_r2.
- Note for reproducibility: ddsim_hepmc.sh sets no --random.seed (unlike ddsim_gun.sh).
- User questions answered: samples table, precision definition (1/sqrt(S) per bin, or sqrt(S+B)/S with Pythia as B),
  Pythia as background is not right (it is inclusive DIS whose forward Lambdas are partly the same physics: upper bound only),
  afterburner impact per geometry, more Sullivan events (proposed: ~100k with a tighter generator filter).

## 2026-12-09: larger Sullivan sample (point 5, in parallel with the resimulation)
- User: go ahead with more Sullivan events. Plan: ~100k events with a tighter generator-level filter, with the afterburner.
- scripts/gen/msf_reweight.C: two passes over the input (memory independent of the number of events); new arguments xLMin
  (filter on x_L) and wmaxFix (common fixed wmax, so chunks with different seeds give equally weighted events; the excess of
  weights above it is printed as the bias); nOut < 0 keeps all accepted events. Check: with the old arguments the output
  is byte-identical to the old version (first attempt was not: weights stored as float underflow to 0 for a few events,
  which skips their random number and shifts all later decisions; fixed by keeping the weights in double).
- Filter 5-21 mrad and x_L > 0.55 (margins around the analysis cuts 5.5-20 mrad, x_L > 0.6, for resolution): 24.5 % of the
  Sullivan cross section (0.80 nb); kept events 86 % at 5.5-20 mrad and 56 % at x_L > 0.6 (old filter: 51 %, 18 %);
  with wmax = 1 (largest weight seen 0.57 in 20k, 0.998 in the old 1M) 0.55 % of the raw events are kept.
- scripts/gen/msf_sullivan.sh: XLMIN, WMAX, NOUT=-1, NPER=0 (no split); the generator is compiled in the work folder
  (parallel jobs must not share the ACLiC build in the source folder).
- New scripts/condor/msf_gen.sub + msf_gen_job.sh (one chunk per job, seeds = chunk number) and scripts/gen/msf_combine.py
  (checks equal wmax, sigma_F = sum sigma_F,i nTrials_i / sum nTrials_i, concatenates and splits). Test with 2 x 20k raw:
  sigma_F 0.819 / 0.795 nb -> 0.807 nb, 219 events, split OK.
- Submitted: condor 20806206, sample msf_9x130_xl55, 10 chunks x 2 M raw (expected ~110k events) ->
  $EIC_DATA/msf_9x130_xl55/gen/chunks. Next: combine -> afterburner -> ~220 sim/reco jobs (XBOOST=0).

## 2026-12-09: msf_reweight.C rewritten for readability
- User asked for more readable code, starting with scripts/gen/msf_reweight.C only. New structure: header with the steps,
  formulas, generator sampling, selection, usage and arguments; small functions (HepMCReader, EventKinematics, KaonF2,
  KaonFlux, SullivanCrossSection, Weight, PassesSelection); main function in labelled blocks. User style: one statement
  per line, every if/for body on its own lines in braces, one declaration per line (no "{ a; b; }" one-liners).
- Wording: the angle / x_L cut is a SELECTION of generated events applied in the reweighting (weight 0), not a filter
  inside the generator (as the user pointed out); the printout keeps "filtered" / sigmaF because scripts read it.
- Check: byte-identical output to the 2026-11-30 version (old arguments) and to the streaming version (selection
  5-21 mrad, x_L > 0.55, wmax 1), identical printout.
- Noted: the constant 3.881e5 nb GeV2 comes from tagged-Lambda-DIS; (hbar c)^2 = 3.894e5 => all Sullivan cross sections
  0.3 % low (kept, documented in the header).

## 2026-12-09: all code reformatted (user style), and the 111k Sullivan sample generated
- User: reformat all other code files like msf_reweight.C (header, short `// ===== Name =====` titles, one statement
  per line, braced bodies, one declaration per line). Done in three git worktrees by three agents, each verifying
  old-vs-new output on small inputs:
  - refmt-gun (f3a4b27): LambdaB0.h + acceptance/efficiency/mass/exploration macros: all printouts identical.
  - refmt-kaon (695b08e): macros/kaon/* + lambda_dis.C: 29 printouts identical, 34 PNGs same md5.
  - refmt-scripts (0f525c5): all scripts/: hepmc_split/msf_combine/msf_sullivan/Pythia generation byte-identical,
    b0area identical, make_results.sh: all 106 macro calls identical (mock run) + sections 03, 10 rerun with no diff,
    dis_lambda_sample.sh smoke run ALL_OK. Merged only after the condor jobs that run these scripts are finished
    (on AFS a script must not be replaced under a running job).
- Merged refmt-gun and refmt-kaon into main; combined check (new kaon macros with the new LambdaB0.h vs b9b141a):
  lambda_dis, kaon_kinematics, kaon_sensitivity, compare_acc, compare_ab, electron_id printouts identical, PNG md5 identical.
- Issues in the original code noticed by the agents (not fixed, to decide with the user):
  kaon_kinematics.C titles always say "Lambda-tagged DIS (Pythia8)" and "x_L > 0.6" (also for Sullivan / other xLMin);
  kaon_sensitivity.C title always "ep 9x130"; electron_id.C prints "x_L > 0.6" for any xLMin; compare_ab/compare_acc/
  ab_acceptance print NaN for empty samples; ab_acceptance fills vertex histograms never drawn; lambda_vs_momentum.C
  table clamps momenta outside 50-275 GeV into the edge rows while the plots drop them; compare_tracks.C counts only
  generatorStatus 1 Lambdas (campaign files use 2); LambdaB0.h relies on ROOT for <cstdio>/<cstdlib>; scripts: under
  set -e "mkdir -p X && cd X" does not stop on failure; dis_lambda_sample.sh "wait p1 && wait p2" orphans the second chain
  if the first fails; hepmc_split.py / msf_combine.py drop an optional "@ x y z t" event position on the E line (matters
  only for afterburner output, which is not split).
- Generation (condor 20806206): 10 chunks x 2 M raw, all MSF_DONE, sigma_F 0.805-0.812 nb per chunk, no weight above
  wmax = 1. msf_combine.py: 184 270 945 trials, sigma 3.265 nb, sigma_F 0.808447 nb, 111 632 events = 138.1 pb^-1
  (33 x the first sample) -> $EIC_DATA/msf_9x130_xl55/gen/msf_9x130_xl55_s601..824.hepmc (+ _gen.txt).
- Afterburner: scripts/gen/afterburner.sh on all 224 files (2 min) -> $EIC_DATA/msf_9x130_xl55_ab/gen/msf_9x130_xl55_ab_s*.hepmc.
- Next: merge refmt-scripts once the last no-AB resimulation jobs end, then submit the 224 sim/reco jobs (XBOOST=0).
- Point 1 (2026-12-09): no-afterburner sample re-simulated with new Geant4 seeds (msf_9x130_r2, condor 20806157, 20/20 OK).
  Old B0 acceptance (both daughters) run 1 44.9 +- 1.7 %, run 2 49.9 +- 1.7 % (same generated events!), afterburner 52.3 %:
  run 1 vs run 2 differ by 5.0 points (~2 sigma) from Geant4 randomness alone; afterburner vs run 2 is 2.4 +- 2.4 (~1 sigma).
  => the "afterburner gain" was mostly a downward fluctuation of run 1. Mean theta_x of accepted Lambdas 1.09 -> 0.50 mrad
  (afterburner 0.37). New B0: 15.4 / 15.0 %. results/12_kaon_sullivan/ab_acceptance_rerun_noab_9x130_{old,new}.
  Pending: afterburner re-simulation (msf_9x130_ab_r2, condor 20806158) and the 111k sample (condor 20806589, 224 jobs).
- Point 1, afterburner re-simulation (msf_9x130_ab_r2, condor 20806158): 19/20 OK (s505 failed at start: EOS "mkdir -p:
  File exists" race between jobs creating the same folder; not rerun). Old B0 acceptance: AB run 1 52.3 +- 1.7 %, AB run 2
  49.2 +- 1.8 %. Summary: no AB 44.9 / 49.9 (mean 47.4 +- 1.2), AB 52.3 / 49.2 (mean 50.8 +- 1.2): difference 3.4 +- 1.7
  (2 sigma) averaged, none in run 2 alone (49.9 vs 49.2). Run-to-run spread on identical events (5 points) is the size of
  the original effect => no significant afterburner effect on the old-B0 acceptance; the 111k sample will bound it.
  results/12_kaon_sullivan/ab_acceptance_rerun_ab_9x130_old.

## 2026-12-09: plot titles fixed; "filter" wording
- User: fix the plot-title bugs. New macros/kaon/SampleTitle.h (generator Pythia8 / Sullivan, afterburner, beam energies
  from the file names); kaon_kinematics.C (titles said "Pythia8" for every sample; 4 histogram titles had "x_L > 0.6"
  fixed: now xLMin), kaon_sensitivity.C (title always "ep 9x130"; now also says "afterburner"), electron_id.C (printout
  label "x_L > 0.6" fixed: now xLMin). Check (clean ACLiC builds): all printouts identical; Pythia PNGs byte-identical;
  only the Sullivan PNG titles changed. (A first test reused stale .so files copied with the macros and showed no change:
  test copies must exclude .so/.d/.pcm.)
- User: call the cut on generated events a "filter" as before (not "selection"): msf_reweight.C renamed back
  (Filter, PassesFilter, comments); the header still says it is applied in the reweighting, not inside the generator.
  Output byte-identical.
- Section 12 results rerun so that the Sullivan plots get the right titles.

## 2026-12-09: EOS quota full during the 111k production; refmt-scripts merged
- Condor 20806589 (224 jobs, msf_9x130_xl55_ab): 58 ALL_OK, 137 failed at the copy to EOS ("Disk quota exceeded"),
  29 held. EOS quota 2.00 TB (shared with other projects), used 2.03 TB. My mistake: no estimate of the output size
  (per job ~0.72 GB sim + 0.58 GB reco; ~480 GB for 111k events with sim files; EOS counts ~2x per stored byte).
- User chose: delete the simulation files (edm4hep) of the Sullivan samples msf_9x130, msf_9x130_ab, msf_9x130_xl55_ab
  (211 files) and all ROOT files of msf_9x130_r2 and msf_9x130_ab_r2 (156 files; point-1 results are committed).
  HepMC copies and logs kept. EOS: 2.03 -> 1.67 TB (83 %). The analysis reads only edm4eic (it also holds the simulated
  B0TrackerHits); only re-reconstruction without re-simulation is lost for these samples.
- refmt-scripts (reformatted scripts) merged into main (e49fa05) while no job was running.
- New KEEP_SIM option (dis_lambda_sample.sh, passed by dis_lambda.sub): 0 = copy only the reconstruction file. Smoke test
  (3 events, KEEP_SIM=0): ALL_OK, only edm4eic files in DEST.
- Cluster 20806589 removed; the 166 seeds without ALL_OK resubmitted with KEEP_SIM=0: condor 20806883
  (~0.58 GB per job, ~190 GB of quota).

## 2026-12-09: decision on the background
- User: signal-only precision as the main result, Pythia (inclusive DIS) only as a bound. Next: step 4 explained
  (unfolding, |t| extrapolation and kaon-flux model, new-B0 acceptance) before implementing.

## 2026-12-09: 111k production done (445/448 + s824 rerun); section 13
- Condor 20806883: 165/166 ALL_OK; s824 (the short last file, 132 events) failed in the old-geometry reconstruction (log
  not kept: dis_lambda_sample.sh copies logs only after success) -> resubmitted alone, condor 20807400.
- My size estimate was off by 2x again: 0.58 GB is per reconstruction FILE, a job writes two (old, new): 1.16 GB per job
  reco only; msf_9x130_xl55_ab = 262 GB; EOS at 97.9 % (~40 GB margin). Fixed in SUMMARY pitfalls and memory.
- make_results.sh section 13 (results/13_kaon_sullivan_111k): lambda_dis, kaon_kinematics, kaon_sensitivity (electron
  method, truth/reco e; nGen 111632, sigma 0.808447 nb), compare_acc 10k-AB vs 111k-AB (normalization check in the common
  region). Runs when s824 is done.

## 2026-12-10: results of the 111k Sullivan sample (section 13)
- s824 rerun OK; 448/448 files; make_results.sh 13 done. Key numbers in SUMMARY step 9: normalization agrees with the 10k
  sample within 1 %; old-B0 acceptance with AB 47.9 +- 0.3 % (closes point 1); precision 0.24 % (old) / 0.40 % (new)
  integrated, MC statistics 5-22 % per populated bin; purity 0.20-0.33 at Q2 1-2 GeV2.

## 2026-12-10: 1 fb^-1, signal cutflow, storage for 10x
- User: the expected 9x130 luminosity is 1 fb^-1. make_results.sh section 13 now projects to 1 fb^-1 (the 10 fb^-1
  rerun was stopped; only the 4 kaon_sensitivity.C runs redone). Earlier steps keep 10 fb^-1 (scale by sqrt(10)).
- Signal cutflow added to kaon_sensitivity.C (checked against compare_acc on 4 files: identical steps 0-2; existing
  printout unchanged). Full-sample cutflow in SUMMARY step 9. Note: steps 1-2 require acceptance AND tracking per
  Lambda (13,383 / 10,146) vs compare_acc's independent counts (13,371 accepted, 10,161 reconstructed; a few tracks are
  reconstructed without own hits in 3 layers).
- User questions answered: binomial uncertainties (dropped from now on), why the selection is not 100 % after tracking,
  weight = L / L_MC (not circular), purity/stability definitions, table vs plot.
- User asked for x10 more events: does not fit (needs ~2.8 TB logical, ~5.6 TB quota; 40 GB free). One edm4eic file:
  1.25 MB/event, 77 % MCParticles. Proposed: store fewer MC particles + only needed collections (test first), new B0
  only?, free space. Waiting for the user's decisions.

## 2026-12-13: deletion, slimmed output, new-B0-only production prepared
- EOS quota is 1 TB logical (user; eos quota -m maxlogicalbytes; the 2 TB maxbytes counts 2 replicas).
- User: delete the simulation files not used by the analysis: lambda_dis_9x130 (84 files, 88 GB), lambda_dis (4, 9 GB),
  lambda_100to275 (4, 6 GB) edm4hep deleted; their edm4eic kept; gun sim files used by make_results 01-06 kept.
  EOS 979 -> 870 GB used (130 GB free).
- Why the reconstruction files are big: MCParticles = 77 % (10,583 particles per event, 5 from the generator; 79 % of
  the secondaries produced at z > 4.5 m, 96 % below 100 MeV kinetic energy).
- New options: ddsim_hepmc.sh SIMSEED (fixed Geant4 seed) and MINEKIN (--part.minimalKineticEnergy); eicrecon.sh OUTCOLL
  (-Ppodio:output_collections); dis_lambda_sample.sh GEOMS (default "old new") and SLIM=1 (MINEKIN=100*MeV + the 20
  collections the analysis reads), waits for all chains (fixes the orphaned second chain); dis_lambda.sub passes them.
- Slimming test (scripts/tests/slim_test.sh): the same 500 Sullivan events (s700, afterburner), new B0, SIMSEED=12345:
  A standard 602 MB reco (741 MB sim), B slimmed 18 MB reco (284 MB sim): 33x smaller.
  Analysis-level comparison (scripts/tests/slim_compare.sh): kaon_sensitivity (true/reco e), kaon_kinematics (true/reco e),
  lambda_dis, electron_id printouts IDENTICAL; compare_acc identical (116 Lambdas, 22.4 % accepted, 15.5 % reconstructed).
  (A first comparison was trivially identical: test files without "9x130" in the name made the macros use E_p = 275 GeV,
  so no Lambda passed x_L > 0.6; rerun with production-style links.)
- Smoke test of the production chain with GEOMS=new SLIM=1 (3 events): ALL_OK, only the new geometry, slim settings applied.
- Capacity (new B0 only, 0.037 MB/event, 20 GB margin): 0.7 M more events ~26 GB, 1.5 M ~55 GB, 2.4 M ~88 GB.

## 2026-12-13: 0.81 M production started (both geometries); morning analysis scheduled
- User: 0.81 M events is enough for now, both old and new B0 (fits: ~52 GB slimmed). Generation condor 21170971
  (msf_9x130_xl55_2: 63 chunks x 2 M raw, seeds 11-73, filter 5-21 mrad / x_L > 0.55, WMAX=1).
- Detached pipeline on lxplus (~/private/eic/logs/pipeline_xl55_2.sh): waits for the chunks, msf_combine.py (files from
  s825), afterburner, condor submission (both geometries, SLIM=1, KEEP_SIM=0, XBOOST=0).
- User: run the analysis on the finished files tomorrow morning: new make_results.sh section 14 (111k + new files
  present; normalization L = 111,632/0.808447 + N_new/sigma_F(new) computed per geometry); detached job
  ~/private/eic/logs/morning14.sh starts it at 2026-12-14 06:00.
- User questions: what the fixed wmax is for (equivalent events -> samples add up); whether the reweighting is needed
  (yes: the generator weight has no kaon flux, the Lambda x_L, |t|, angle would be flat). Both written in SUMMARY step 10.
- Notes: SUMMARY Reproducing has the Sullivan production workflow (5 steps with commands), step 10, new production rows.
- 12:30: pipeline done: 63/63 chunks, 1,160,949,705 trials, sigma 3.26695 nb, sigma_F 0.80894 nb (111k: 0.808447, agree
  within 0.06 %), 704,948 events = 871.4 pb^-1 -> 1,410 files msf_9x130_xl55_2_s825..2234; afterburner AB_ALL_OK (1,410);
  condor 21173927: 1,410 simulation jobs (both geometries, SLIM=1, KEEP_SIM=0, XBOOST=0). With the 111k: 816,580 events
  = 1.01 fb^-1.

## 2026-12-13: final section-13 sensitivity (x_K from 0.001, migration-in as background, total efficiency)
- kaon_sensitivity.C: x_K bins from 0.001 (step 7 kept 59.8 -> 85.4 %, old B0); signal = Lambda generated inside the true
  region (user: count the migration-in Lambdas as background); total-efficiency line in the cutflow. Results in SUMMARY
  step 9; website step 9 updated (tables, precision plots; kinematic figures of the 111k sample added).

## 2026-12-13: cutflow restructured (user)
- Two tables on the same true signal Lambdas: detector (acceptance, tracking; truth level, not cuts) and analysis
  selection starting from all true signal Lambdas (not conditioned on tracks): electron, y, both daughter tracks
  (acc x eff), then each Lambda quality cut on the true pair (charges, 30 mrad, p ratio, x_L, mass), candidate choice,
  Q2 range, x_K range (separate). Total efficiency = last / step 0 (= product of step efficiencies). Section 13 rerun in
  parallel (4 processes, ~22 min instead of ~100 min sequential; each run reads ~140 GB of the unslimmed 111k files).
- New B0 total 1,168 (was 1,161): the analysis table no longer requires the truth acceptance (7 Lambdas reconstructed
  without own hits in 3 layers). Old B0 unchanged (3,036).

## 2026-12-13: x_K u_v^K plot with the DSE-SCI / DSE-CSM curves (step 11)
- User: make a plot like the left one of slide 19 of the Lehigh talk (Fraisse et al.): the DSE-SCI and DSE-CSM kaon
  valence distributions with our projected measurement band, central value = average of the two models.
- Source of the curves: not in a paper as such; analytic fits in github.com/JeffersonLab/meson-structure
  (analysis/common/model_dse.py, commit 5e8cfe680ce7), with the band recipe in model_plotting.py (plot_dse):
  central x sqrt(stat^2 + 0.025^2), stat from N summed over Q2 per x_K bin. Copied to macros/kaon/DSEKaon.h.
- User questions: (1) data statistics vs MC statistics: data = Poisson fluctuation of the measured counts, 1/sqrt(S);
  MC = the finite simulation used for the acceptance correction and unfolding, 1/sqrt(S_MC); independent, so they add
  in quadrature; with 138 pb^-1 of simulation for 1 fb^-1 of data the MC term dominates (S_MC = S / 7.2).
  (2) zeta = the resolution scale (GeV) at which a PDF is defined (zeta^2 ~ Q^2); DSE PDFs start at the hadron scale
  0.33 GeV and are evolved, here to zeta_5 = 5.2 GeV. "Q2 summed" = count every event of an x_K bin whatever its Q2,
  assuming the measurement is evolved to one scale.
- Decisions (user): the group's recipe plus a dashed variant with the MC term; old and new B0; 1 fb^-1; Q2 > 1 summed;
  their x_K bins; curves at zeta_5. Bins with < 10 simulated events not drawn (my choice: the 0.4-1 bin has 1-4).
- kaon_sensitivity.C: optional arguments xKEdges, q2Edges (another session had uncommitted changes in it; waited for its
  commit). Default-bin rerun byte-identical to the committed printout. make_results.sh: PDFBAND_XK/Q2, pdfband() helper,
  in sections 13 and 14.
- Results in SUMMARY step 11.

## 2026-12-13: BUG FIX, head-on frame for afterburner samples (found in another session)
- KaonKin.h HeadOnBoost() was a pure x boost (beta = -sum px / sum E of the beams): head-on only when both beams are
  tilted alike (ddsim crossing-angle boost: Pythia, Sullivan 10k without afterburner). With the afterburner only the
  proton is tilted; the boost then tilted the electron beam by ~23 mrad (beam |px| after it up to 0.22 GeV) and spoiled
  the electron method: Q2 resolution [-0.25, +0.22] instead of [-0.05, +0.02]. (EICrecon assumes the ePIC frame: right
  for afterburner samples, wrong for ddsim-boosted ones; ours was the opposite.)
- Fix: HeadOnFrame() = TLorentzRotation: boost to the e-p CM frame, rotate the proton onto +z, boost back along z
  (any beams). Used in kaon_sensitivity.C, kaon_kinematics.C (had its own copy of the boost), electron_id.C, KaonKin.h
  (HadronicSums, PickElectron).
- Validation (old vs new code): afterburner 111k (10 files): beam |px| 0.22 GeV -> 4e-13, Q2 resolution (y 0.05-0.2)
  [-0.25, +0.22] -> [-0.05, +0.02], x (y 0.2-0.5) [-0.21, +0.19] -> [-0.12, +0.05], equal to the no-AB sample.
  No-afterburner Sullivan and Pythia: identical output (except the printed beam |px| at 1e-13).
- Affected and rerun: section 13 (sensitivity, kinematics, electron finding), section 12 afterburner sensitivity
  (sens_msfab). Not affected: Pythia and no-AB results, Lambda side (x_L, |t|, acceptance, tracking), compare_ab.C
  (invariant formulas), the truth kinematics (Lorentz invariants). Section 14 (06:00) uses the fixed code.
- Rerun after the fix (14 parallel processes, 26 min): section 13 sensitivity / kinematics / electron finding, section
  12 afterburner sensitivity; also the section-12 no-afterburner sensitivity (new bins and signal definition) for a
  like-for-like step-8 comparison: selected sigma (true e) old B0 22.2 (no AB, 10k) / 24.4 (AB, 10k) / 23.0 pb (AB, 111k),
  new B0 9.8 / 7.2 / 9.0 pb: no significant afterburner effect.

## 2026-12-13: mass resolution of the Sullivan sample
- User: Gaussian fit +-15 MeV of the truth-matched pairs in lambda_dis.C (as lambda_mass_reco.C for the gun), on the
  111k sample, compared with the gun (6.8 / 6.3 MeV, hit seeding). Added (dedicated 2 MeV histogram, 1.06-1.17 GeV, fit
  "QR0"); printout otherwise unchanged. Sigma: old B0 7.4 (truth) / 8.2 (hit) MeV, new B0 6.1 / 6.6 MeV; ratios to the
  gun 1.07 / 1.21 / 0.90 / 1.05. Table in SUMMARY step 9 and on the website.

## 2026-12-14: angle/acceptance and mass-peak plots (111k); fill/plot rule
- User asked for two plots on the 111k sample: Lambda angle distribution with old and new acceptance vs angle (why the new
  B0 keeps ~1/3) and normalized mass peaks with Gaussian sigma. New macro macros/kaon/b0_angle_mass.C (fill / plot
  modes): results/13_kaon_sullivan_111k/angle_mass_msf111k_9x130_{angle,mass}.png. Lambdas peak at 5-6.5 mrad, where the
  new B0 accepts ~0 and the old 0.15-0.5; sigma 8.2 (old) / 6.6 MeV (new), as from lambda_dis.C.
- User rule: every analysis macro split into a fill step (saves <outbase>.root) and a fast plot step. Agents split
  kaon_sensitivity, electron_id, ab_acceptance (split-a), kaon_kinematics, compare_acc (split-b, 165baa0), lambda_dis,
  compare_ab (split-c, 16d0fb9); all verified byte-identical on small inputs.
- User: stop the combined-sample analysis (section 14), focus on the 111k sample. Section 14 old-B0 outputs of the 06:00
  run are left uncommitted; the new-B0 runs had died at 06:32 (empty outputs, empty log: lost AFS write access overnight).

## 2026-12-14: requests of the slides session (build-b0-tracker-deck)
- Step 11 band (sens_pdfbins + kaon_pdf_band.C) regenerated for the 111k sample with the head-on frame fix (the files were
  from before it); SUMMARY step 11 table updated (small changes, e.g. old B0 reco e 2.9-10.2 -> 2.8-11.0 %).
- lambda_dis.C prints the central 68 % interval [16 %, 84 %] and width of x_L and |t| reco - true (hit seeding); 111k:
  x_L width 0.0723 (old) / 0.0397 (new), |t| width 0.117 / 0.072 GeV2. SUMMARY step 9.
- Slide version of the per-bin precision plot (1 fb^-1 only, open markers < 20 MC, short title): sens_slide_plot.C, a plot
  step reading <sens>.root; user: create the .root files (fill runs of the 4 section-13 sensitivity outputs) rather than
  parsing the printout.
- Corrections from the slides session (verified): (1) the lambda_dis.C 68 % widths are detector-only (nominal beam for reco
  and true); (2) the B0 field is the same for 18x275 and 9x130 (B0PF_Bmax 1.1840539 T, gradient -8.12238283 T/m in both
  epic commits; only B0APF and later differ, e.g. B0APF_Bmax 3.43 vs -0.37 T), so the mass-resolution caveat blaming
  different B0 magnet settings was wrong; remaining differences: Lambda spectrum, beam effects, EICrecon version.
- True Lambda angle and momentum of the 111k sample vs the Lambda-gun ranges (slides session request; new
  macros/kaon/lambda_true_kin.C, fill/plot; 4 parallel fills, ~6 min): 35,596 true Lambda -> p pi- with x_L > 0.6;
  18.2 % inside the gun angle range 8-18 mrad, 78.4 % inside 5.5-20 mrad, 93.8 % inside 50-100 GeV; angle mean 6.71 /
  median 6.33 mrad, momentum mean 87.2 / median 85.7 GeV. Most Sullivan Lambdas are at 5-8 mrad, where the new B0
  acceptance is small: hence new/old ~1/3 for Sullivan vs ~2/3 for the gun (8-18 mrad).
  results/13_kaon_sullivan_111k/lambda_true_kin_msf111k_9x130.{png,txt}.

## 2026-12-21: commands of the talk plots in make_results.sh
- Section 13 of scripts/make_results.sh now also runs the plots made for the talk with temporary drivers outside the repo
  (~/private/eic/logs/{truekin,sensfill,req_slides}.sh): b0_angle_mass.C (fill old/new, plot), sens_slide_plot.C (plot
  step from the sens_msf111k_*.root files), lambda_true_kin.C (4 parallel fills, plot). Checked by rerunning the plot
  steps through the script functions: all PNGs and the lambda_true_kin printout identical; angle_mass txt now keeps two
  harmless TGraphAsymmErrors::Divide warnings (empty angle bins skipped). lambda_true_kin.C plot step guards against
  missing fill files (it crashed on an empty input list).
- Every plot macro now also saves its figures as .pdf (vector) next to the .png (user request; 26 SaveAs places in 21
  macros, the FourPanelPlots helper in LambdaB0.h, kaon_pdf_band.C and sens_combine.py). All macros compile. Plot steps
  rerun from the saved .root files (no fill): 27 PDFs, mostly section 13 (sensitivity, pdfbins, band, slide plots,
  angle/mass, true kinematics, dis); all PNGs identical. Figures made before the fill/plot split (no .root: 143 PNGs in
  sections 02-13, e.g. kin_msf111k_*, electron_id_msf111k_*, compare_acc_10k_111k_*) get their PDF at the next full run.
  (By mistake the band of section 14 was also redrawn from its existing printouts; the two new PDFs there were removed.)
- PDF line widths: gStyle->SetLineScalePS(1.5) before every PDF save (25 places; ROOT default 3 made all PDF lines too
  thick, 1.5 matches the PNG; compared 3 / 1.5 / 1.0 on lambda_true_kin, user chose 1.5). LambdaB0.h now includes
  TStyle.h. All 31 committed PDFs regenerated from the plot steps (PNGs identical; section 14 untouched).

## 2026-12-21: one call form for all fill/plot macros; dry run and commands.sh
- The 7 macros that had x(files, outbase, ...) (fill + plot) and x_plot(outbase) now have the form of lambda_true_kin.C
  (user request): x("fill", <event files>, <outbase>, ...) and x("plot", <outbase>.root, <outbase>), the main function
  calling Fill or Plot: lambda_dis, kaon_kinematics, kaon_sensitivity, electron_id (one sample), compare_acc,
  compare_ab, ab_acceptance (two samples; plot: ("plot", <outbase>.root, "", "", "", <outbase>)). lambda_true_kin.C got
  part / nParts (fill only every nParts-th file of the sorted list, for parallel fills). Every macro header lists what
  each mode creates. lambda_dis.C lost its default file arguments.
- scripts/make_results.sh: every call is fill, then plot (plot printout appended to <outbase>.txt; helpers fillplot,
  fillplot2); parallel runs as before (inpar). DRY_RUN=1 runs nothing and prints every command written out (variables
  and loops expanded) with the files it reads and creates. Section 14 also gets the talk plots (angle/mass, slide plot,
  true kinematics; one true-kinematics fill over all files) and takes nGen of the new production from the nKept of its
  _gen.txt when all 1410 files are present (else counted in the HepMC files as before).
- New scripts/write_commands.sh: results/<NN>_*/commands.sh, the record of the commands of each section (from the dry
  run; header = the section comment of make_results.sh, commit, date). Rerun after every change of make_results.sh.
- Checks (~/private/eic/logs/check_style_a.sh, compare_root.C, check_plot_commands.py; lxplus966, the usual node was at
  load ~50): all 23 macros compile; the plot steps rerun from all 16 existing .root files (sections 12, 13): 50 of 50
  PNG/PDF identical to results/ (PDF compared without date, title and byte offsets); old (663cabe) vs new code on 2
  event files for all 7 converted macros + lambda_true_kin (12 cases incl. truth/reco electron, pdf bins, part 0/1 of
  2): printouts, .root contents (all objects) and figures identical; parts 153 + 157 = 310 Lambdas = one fill.
- The dry run lists for 01-13 match the files in results/ except figures made before the fill/plot split (no .root/.pdf)
  and two older gaps: results/11 electron_id_9x130_old.txt was never written, and the ab_acceptance_* figures of
  results/12 are not made by make_results.sh.

## 2026-12-21: axis-title spacing; 0commands.sh with what each figure shows
- Axis titles were too close to the tick labels (x) or cut at the left edge (y) in many plots (user). New
  lb0::SpaceTitles(canvas) in LambdaB0.h, called before every save in all plot macros (and in FourPanelPlots): x title
  offset 1.4 with a bottom margin of at least 0.15 (more for large titles: title size x (1.5 x 1.4 + 1)); y title placed
  by ROOT from the label widths (offset 0) with a left margin of at least 0.15. It works on the drawn frame of each pad
  (histogram, graph, multigraph, stack, efficiency), so also on histograms read back from a fill .root. The per-macro
  offsets of lambda_true_kin, compare_acc and kaon_pdf_band are gone. Tried on sens_slide (x offset 1.2 / 1.4 / 1.6: user
  chose 1.4) and on dis_msf111k (y: automatic vs fixed 1.5: automatic clear of 5-digit labels). The first version cut
  the large x titles of lambda_true_kin (size 0.06), hence the margin from the title size.
- All 23 macros compile; redrawn from the plot steps (no fill) the 31 figures (png + pdf) of sections 12 and 13 that
  have a .root file or, for the x_K band, a printout; no printout changed. Figures without a .root (made before the
  fill/plot split) and section 14 get the spacing at their next run.
- results/<NN>_*/commands.sh renamed 0commands.sh (first in the listing; user). Each figure in their creates lists now
  says in a few words what it shows (describe() in make_results.sh, by file name; all 194 figures of 01-14 covered).
- (Process) Checks ran on lxplus966 (lxplus947 at load ~50), reached by ssh from lxplus947 with the Kerberos ticket.

## 2026-12-21: gluon panel in the x_K u_v^K band plots
- User: replace the right panel of the pdfband plots (valence on log x_K) by the gluon, as on the right of the Lehigh
  slide 19, with the glue parameters of model_dse.py (commit 5e8cfe680ce7); same relative uncertainty, models and
  nominal change; the 111k sample (batch 2 / section 14 not ready).
- The fitted function of the glue is already the plotted quantity x g (10 x)^2 (y axis of the group's plot; CSM momentum
  fraction 0.42 checks it). DSEKaon.h: XGSCI, XGCSM, XGMean; kaon_pdf_band.C: right panel glue, linear x_K, y 0-2.9
  (the group: 0-1.9; room for the labels); table with glue columns. Plan shown and approved before running; only the
  two plot runs of section 13 (seconds, from the saved sens_pdfbins tables) and write_commands.sh. Section 14 untouched.
- Results in SUMMARY step 11 (gluon paragraph).
- Band plots: the MC-stat variant is now a lighter band behind the main band (user: draw it as another band instead
  of dashed edges); legend entry a fill box; labels moved inside the frame (drawn after SpaceTitles), smaller title.

## 2026-12-21: section 14 (0.82 M events); y-title spacing taken back
- Section 14 run (plan shown, user OK): make_results.sh 14 on lxplus966 (nohup setsid, 13:31-15:03, commit aa5086c;
  lxplus947 at load 30-50). 37 commands; all 101 files of results/14_kaon_sullivan_combined/0commands.sh present; no
  errors (only the TGraphAsymmErrors::Divide warnings of angle_mass, as in section 13). Normalization as planned: nGen
  816,580 (111,632 + nKept 704,948, 1,410 of 1,410 files), sigma_eff 0.80887 nb, L_MC 1,009.53 pb^-1.
- Checks against section 13: acceptance, cross sections, integrated precision and mass widths agree within the 111k MC
  statistics (table in SUMMARY step 12); true Lambdas 35,596 -> 260,538 (x 7.32 for x 7.31 events); the old-B0 numbers
  were checked when its fills ended (~14:15), before the new-B0 fills finished.
- Legends (user, on kin_msfall_9x130_old_reco_xK): in multi-panel plots the legends covered the last digit of the y
  labels. Cause: the automatic y titles of the morning (lb0::SpaceTitles: offset 0, left margin >= 0.15) moved the
  frames right, while legends stay at their NDC positions. Tried in a scratch copy on that figure: moving legends with the
  margin, raising the y range under legends, log colour maps and boxes for the 2D panels. User: still not shown
  properly; take back the y change, keep the x change (which caused no problems).
- Done: SpaceTitles now only sets the x title (offset 1.4, bottom margin); y-title offsets restored in compare_acc (1.5)
  and lambda_true_kin (1.3). kaon_pdf_band.C (the band session's file; lost its 1.2 in 909d342) left as is, the band
  session was told. Y titles that were cut before 909d342 are cut again (e.g. "candidates" in the kin pages).
- Redrawn from the .root files (scripts in ~/private/eic/logs/redraw_xonly.sh): the plot steps of sections 12, 13 and 14
  (36 commands, all 23 macros compile); no pdfband lines (band figures belong to the band session). The 32 plot
  printouts were written to temporary files and are identical to those in results/ (results printouts untouched).
- (Process) The kaon PDF-band session (epic-kaon-sf-pdf-plot) works in the same checkout: coordinated by messages
  (no uncommitted edits on either side; git add by path; it was told the commit hash).

## 2026-12-22 (band session)
- kaon_pdf_band.C: y-title offset 1.2 and left margin 0.15 restored (909d342 had removed the 1.2; SpaceTitles spaces
  only the x title since 7279cdf). Section-13 band plots redrawn: PNGs byte-identical, tables unchanged (5b0408f).

## 2026-12-22: website with step 12 (section 14), results-folder tags, PDF links
- EIC B0 Notebook updated (docs/site): step 10 marked done (production table: 111,632 + 704,948 = 816,580 events,
  1,009.5 pb^-1); new step 12 = the section-14 results (111k vs 816k table, true Lambda kinematics, MC statistics, x_K
  band table; figures pdfband, sens_slide, sens, lambda_true_kin, angle_mass, kin, kin_xK, dis, dis_xl_t, each with the
  old/new toggle); step 11 conclusion points to step 12; status, study card, analysis chain (signal sample, statistics,
  beam effects done) and open issues (simulation statistics done; new: systematics and unfolding) updated.
- Numbering (user): the results/NN folders follow the make_results.sh sections, the website steps are per study (e.g.
  results/14 = kaon step 12, results/11 = kaon steps 1-6). Each step now names its folder and section under the step
  label, and Reproduce has a folder <-> step table; no folders renamed.
- PDF links ("PDF", new tab) under every figure whose variants all have a PDF (17 figures: sections 12-14); the link
  follows the selected old/new variant. The PNGs of sections 12-13 with a PDF were refreshed to the 7279cdf redraws.
- Noted, not changed: in sens_* and sens_pdfbins_* the legend box hides some of the 1 fb^-1 points (the sens_pdfbins
  figures are not on the website; the sens caption says so).
- (later, user) Enlarged figure view: it showed only the image, so the variant tabs were not reachable. The view now has
  a bar with the figure title, the same tabs, the PDF link and Close; a tab there switches the enlarged and the page
  figure together, and the left / right arrow keys step through the variants. Checked in headless Chrome.
- (later, user) Enlarged view: an arrow key worked only once. Cause: each switch rebuilt the tab buttons, the focused
  one was removed and the focus fell outside the view. Now the tabs are built once per opening (a switch only moves the
  highlight) and the arrow keys are read on the whole page while the view is open. Checked in headless Chrome
  (right x3, left x1: every press switches, focus stays in the view).

## 2026-12-22: third Sullivan production (0.7 M events) started; make_results.sh section 15
- User: another batch, the same size as the second (step 3 of the plan), and its analysis (step 4); re-slimming and
  deleting the unslimmed 111k files (steps 1-2) later. EOS before: 926 GB of 1 TB (111k reco 262 GB, second 52 GB).
- Seeds checked: chunks 1-10 (111k), 11-73 (second), 23456 (10k samples); files s601-s2234 taken. Third: chunks 74-136,
  files from s2235.
- Generation condor 21426637 (msf_9x130_xl55_3: 63 chunks x 2 M raw, filter 5-21 mrad / x_L > 0.55, WMAX=1).
  Detached pipeline ~/private/eic/logs/pipeline_xl55_3.sh on lxplus9116 (pid 1296614; copy of pipeline_xl55_2.sh with
  the sample name and first file 2235): waits for the chunks, msf_combine.py, afterburner, condor simulation (both
  geometries, SLIM=1, KEEP_SIM=0, XBOOST=0). Log ~/private/eic/logs/pipeline_xl55_3.log.
- make_results.sh: new helper msf_events and section 15 (results/15_kaon_sullivan_combined3, tag msfall3): section 14
  plus the third production. Dry run: 37 commands, identical to section 14's after the names and the third file list;
  normalization without third-production files = section 14's (816,580 events, 1,009.53 pb^-1).
- (Process) Two arguments of the new section were lost on the first edit (a single quote and a brace inside the
  single-quoted ssh command; the brace expansion also ran the command twice: a harmless failed second edit). Fixed
  and checked by the diff against git and the section 14/15 dry-run comparison; edits since go through scp'd scripts.
- kaon_pdf_band.C: minMC (smallest number of simulated signal events for a bin to be drawn) 10 -> 3 (user). Band plots
  of sections 13 and 14 redrawn (4 plot runs): newly drawn 0.4-1 bin (111k: old and new B0, true e; 0.82 M: new B0,
  reco e, 45 %) and 0.2-0.4 (111k: new B0, reco e). Tables: only the * markers and the header changed.
- Kept the minMC = 10 band plots for comparison (user): results/13_kaon_sullivan_111k and 14_kaon_sullivan_combined,
  pdfband_*_eme_{truth,reco}_minmc10{.txt,_old,_new,_both}, restored from git (2612731^), not made by make_results.sh;
  to redo: kaon_pdf_band.C(<old>, <new>, <outbase>_minmc10, <label>, 0.025, 10). The "true e" -> "truth-matched e" label
  rename is dropped for now (user).
- kaon_pdf_band_ecomp.C (user: one figure per PDF, left old B0, right new B0, each with the true-e and reco-e band):
  pdfband_{msf111k,msfall}_9x130_eme_ecomp_{uv,glue}.{png,pdf} + .txt; make_results.sh sections 13 and 14 (helper
  pdfband_ecomp; section 15 not touched); 0commands.sh rewritten (bce7bdd). Note in SUMMARY step 11.
- kaon_band_diagnostics.C (user OK; run in the background on lxplus9116, ~27 min per geometry): electron ID and x_K
  migration of the band; committed 1bff5cf (+ 0commands.sh 0ce52db), summary in SUMMARY step 11.
- User: the x_K edges .001...1 are config.py PROJECTION_X_EDGES, but the slide-19 band has linear 0.1-wide bins
  (vertices every 0.1 in x_K): the slide was not made with these edges; noted in SUMMARY step 11.

## 2026-12-22: right axis of the Lambda-angle plot (b0_angle_mass.C)
- User: in angle_mass_msfall_9x130_angle.pdf the right-axis title touched the axis labels. Cause: the 0.82 M sample
  gives 5-digit labels (25000; 111k: 4 digits), not the title-spacing change (SpaceTitles does not touch the TGaxis).
  Fix (angle plot only): right margin 0.13 -> 0.16, right-axis title offset 1.3 -> 1.65, legend 0.03 to the left.
  Redrawn from the saved .root files (plot step only): angle_mass_{msf111k,msfall}_9x130_angle.{png,pdf} in results/13
  and 14, docs/site/figs and the artifact; the Gaussian-fit printouts are unchanged. Not committed yet (user: commit
  with the next change). Section 15 picks it up when it runs.

## 2026-12-22: Lambda-angle plot legend (b0_angle_mass.C)
- User asked how the Lambda angle distribution of angle_mass_*_angle can peak at 5-5.5 mrad: it is the distribution of
  the generated events, i.e. after the generator filter (5-21 mrad, x_L > 0.55, head-on frame; all Sullivan
  productions); the rise at 4.5-5.25 mrad is the filter edge, smeared by the afterburner (BeamFrame only rotates the
  25 mrad back). The true distribution keeps rising below 5 mrad. Acceptance points and the 5.5-20 mrad averages are
  unaffected (ratios per bin; region inside the filter).
- Legend "Lambda angle distribution (right axis)" -> "generated Lambda angles, filter 5-21 mrad (right axis)"; header
  comment says so. Redrawn (plot step only) in results/13 and 14, docs/site/figs and the artifact; committed together
  with the right-axis fix above.
- Context (a colleague of the user: "drop the truth Lambda in B0 acceptance cut"): the signal label of
  kaon_sensitivity.C (InTrueRegion: generated at 5.5-20 mrad with true x_L > 0.6) counts correctly paired Lambdas from
  outside the region as background (111k, true e: 451 vs 3,175 signal old B0, 111 vs 1,245 new B0); not changed
  (proposal only).
- Website (user): captions of the Lambda-angle figures (steps 9, 12) and of the true-Lambda kinematics figure explain
  the generator filter (e215d25); SUMMARY step 9 has the filter note, the signal-label note and an open point.

## 2026-12-22: x_K band with slide-like x_K bins (binning session)
- Slide-like x_K bins (user): corners of the slide-19 band measured on the image = geometric centres of 0.1-wide bins above
  0.1-0.2 (below 0.2 same as ours). New outputs *_pdfbinslide_* / pdfbandslide_* (111k), make_results.sh section 13
  (helpers pdfband/pdfband_ecomp got optional table-kind and prefix arguments; existing commands unchanged), a7d80b1 +
  0commands.sh 6e033e4. Fills on lxplus9101/9103 in held ssh sessions (nohup setsid jobs on other nodes are killed when
  the ssh session ends; set -u breaks sourcing the LCG setup).
- Same for the 0.82 M sample (user): section 14 fills on lxplus9109/9103/9101/9102 (one per node, held ssh sessions,
  21:09-22:10), pdfbandslide_msfall_* (08eb733, 0commands.sh 52cf17f); numbers in SUMMARY step 11.
- Band-centre line (user, 2026-12-23): dotted (SCI+CSM)/2 at the bin centres on the 0.82 M true-vs-reco figures,
  *_ecomp_nominal_{uv,glue} (b49077c, 0commands.sh 11334e0); other figures unchanged.
- Band-centre line option also in kaon_pdf_band.C (user): drawNominal, default off (3f01290); the line function is shared
  with kaon_pdf_band_ecomp.C. Checked in a scratch folder: default outputs byte-identical to the committed ones.
- make_results.sh pdfband helper: optional 5th argument nominal=1 for the band-centre line (e610c29), as pdfband_ecomp;
  no call uses it yet.

## 2026-12-23: y check, electron ID by cluster scheme, realistic electron (band session)
- Plan approved by the user ("run the plan"): (A) true vs reconstructed y; (B.1) E/p and cluster presence by matching
  scheme for the true e track, the reco e and realistic e picks and the other negative tracks; (C.1) a "realistic e"
  exactly as EICrecon has it (stored position matches + its E/p rule), before any variation.
- Checked first: only the 111k files keep the calorimeter collections, projections and track-cluster matches; batch 2
  and 3 are slimmed (SLIM=1 since 2026-12-13), so this is 111k only. Collection IDs (MurmurHash3 of the names) and the
  match -> CentralCKFTracks -> ReconstructedParticles chain checked on one file.
- Code: kaon_band_diagnostics.C part (c) and figure <out>_y; new macros/kaon/ElectronMatch.h (truth and position cluster
  of a particle, realistic candidates) and kaon_electron_id.C (fill/plot; <out>_ep, <out>_eff); kaon_sensitivity.C
  electron mode "real" (readers created only in that mode); make_results.sh section 13 (two fills per geometry, pdfband
  with an optional electron list, "real"). Tested on 2 files, then the six 111k fills in parallel on lxplus927 (31 min,
  ~45 % CPU each: EOS-bound). Commits 92e2502, 0commands.sh d10936c.
- Results in SUMMARY step 11 (y check, electron ID by scheme, realistic electron). Next (asked, not started): B.2, E
  from the barrel ScFi cluster and the E/p window from its peak, with the truth matching kept.

## 2026-12-23: fixed reco e (band session)
- User: compare reco e with true e and see where events are lost; then (approved) the fix B.2 with two E/p windows,
  later "use the barrel peak and add the 0.9-2 window".
- Code: kaon_band_diagnostics.C part (d) (fill: per band-selected true-e event, kept by reco e, recoverable = no cluster
  and no electron chosen, ScFi E/p of the largest truth-associated EcalBarrelScFiClusters cluster; plot: tables (d1),
  (d2) and figure <out>_fix with windows A 0.9-1.2, B 0.9-1.2 x barrel peak, C 0.9-2); em::ScFiTruth in ElectronMatch.h;
  make_results.sh: _fix figure. Tested on 10 files, then the 111k fills for both geometries in parallel (33 min). The
  first window B (x median) missed the peak; the windows were changed in the plot step only (no refill): the (d) tables
  of the earlier fill were cut from the .txt and the plot step appended the new ones (rest of the .txt identical to the
  committed version). Commits d224c9e, 0commands.sh a23dbd1.
- Results in SUMMARY step 11 (Fixed reco e). Checked: CalorimeterTrackProjections and EcalBarrelScFiClusters are in the
  111k files, so a realistic (position-matched) barrel variant can be compared without resimulation.

## 2026-12-23: realistic fix check (band session)
- User approved a realistic version of the fix (ScFi cluster by position, no truth): em::ScFiPosition in
  ElectronMatch.h (CentralCKFTracks track of the particle -> CalorimeterTrackProjections, point with system 101 =
  barrel ECal, surface 1 = front face, r = 825 mm; nearest EcalBarrelScFiClusters cluster in (eta, phi), dR < 0.5;
  checked on one file: the projection track link is CentralCKFTracks, surface is a ULong_t leaf).
  kaon_band_diagnostics.C: fixEpPos, fixPosCat, fixPosDR histograms, table (d3), bottom row of <out>_fix. 10-file
  test, then the 111k fills for both geometries (15:07-15:38).
- Explained to the user: the matching uses no truth, but the track is the true e track, the base is reco e (truth
  clusters) and the windows come from the true-e distribution; and it is our copy of EICrecon's TrackClusterMatch idea,
  not an EICrecon mode. The user then decided not to use the realistic fix further for now; documented as a check,
  the clean truth-free version left as an open point.
- Printouts: ROOT messages had landed inside table (d3) (stdout buffering) and the compiler warnings of the new code in
  the old-B0 .txt: fixed (fflush before SaveAs; int() of the enum), the .txt rebuilt as the committed fill part plus the
  plot step's tables. Commit fed231c.
- Discussed with the user: the ScFi E/p tail is not flat but falls ~2x per 0.4 (all eta); E/p windows per region
  proposed (endcap 0.9-1.2, transition 0.9-1.6, barrel 0.9-1.6 / 0.9-2; needs one refill), awaiting the user's OK.


## 2026-12-22/23: third production done, make_results.sh section 15 (1.51 M events)
- docs/sullivan_production/0commands.{sh,md} (user: the production chain written out for one chunk and one job, for
  reading; commit 3b0839c).
- Production: generation 62 of 63 chunks (chunk 75: copy to EOS failed, "mkdir: cannot create directory /eos/user/g:
  File exists"; not redone, 1.6 % of the events); combine 693,374 events, sigma_F 0.809165 nb, 1,387 files s2235-s3621;
  afterburner; simulation cluster 21426641 submitted 2026-12-22 11:27, 1,386 of 1,387 ALL_OK (s2288 new-B0
  reconstruction failed, log lost in the job scratch; user: run section 15 without it).
- AFS was 97 % full (user): deleted the three older ~/.vscode-server/cli/servers versions (memory rule), then on the
  user's OK the obsolete Claude Code extension 2.1.353 and ~/.vscode-server/data/CachedExtensionVSIXs/*: 70 %.
- make_results.sh 15 (user OK), dry run first (exit 0; normalization old 1,509,954 / new 1,509,454 events). A detached
  start (nohup setsid) died at logout without output; rerun in the foreground over a held ssh connection on lxplus9116
  (~/private/eic/logs/run15.sh, log make_results_15_2026-12-23.log), 09:39-11:04. It ended with a syntax error at line
  889 after its last step, because b49077c (band session) changed make_results.sh at 09:43; section 15 had been read
  whole before, all 102 outputs complete. Agreed with the band session: no make_results.sh edits during a run.
- Checked against section 14 (SUMMARY step 13): same acceptance, efficiency, cross section, integrated precision and
  mass resolution; per-bin precision ratio median 0.998 / 1.012 (old / new B0); MC uncertainty per bin 1.33-1.38x smaller.
- Calorimeter re-simulation (band session): submitted 2026-12-23 into new _calo folders with EOS at 980.9 of 1,000 GB;
  I warned it (~109 GB needed), it held the clusters; on the user's OK it then overwrote batches 2 and 3 in place
  (clusters 21436483/4, temporary name + rename, same events + calo collections, +5 GB). Section 15 was run on the
  originals before; a rerun on the overwritten files is to check that nothing changes.
- Website: step 13 (section 15) added.
- Rerun of make_results.sh 15 on the overwritten batch 2/3 files (user OK; lxplus966, 10:41-12:28 on 2026-12-24, log
  make_results_15_2026-12-24_rerun.log, commit 87a9f32, exit 0): all 23 .txt tables and all PNGs byte-identical to
  87a9f32; the 31 PDFs differ only in CreationDate (checked with the dates stripped), so they were restored from git.
  The calorimeter overwrite left the analysis unchanged.

## 2026-12-23/24: calorimeter re-simulation of batches 2 and 3; E/p windows (band session)
- Production scripts (44854c3): dis_lambda_sample.sh SLIM_CALO=1 (the ECal clusters, their MC associations,
  CalorimeterTrackProjections and the three TrackClusterMatches added to the slimmed output) and SIMSEED_OLD/NEW (the
  Geant4 seed per geometry); dis_lambda.sub passes them; scripts/production/msf_resim_calo.sh builds the queue from the
  original afterburned files and the seeds of the original simulation logs; scripts/tests/resim_check.C compares a
  file with its original (leaf sums, added collections, ScFi associations).
- Test job on batch 2 s1000 (into a new _calo folder): all 297 numeric leaves identical in both geometries, +1.9
  kB/event, ScFi cluster for 13 of 13 barrel true-e tracks. Then both batches submitted into new _calo folders with EOS
  at 980.9 of 1,000 GB: my check had used du of $EIC_DATA (494 GB), not the quota. The analysis session warned; the
  clusters were held after 97 jobs started (only the test files written) and removed.
- On the user's OK, the files overwritten in place instead (1a69131: copy to DEST under a temporary name, then rename;
  LOGDIR/LOGGZ: new logs gzipped to <sample>/logs_calo; INPLACE=1), after the analysis session confirmed nothing of
  its reads the folders. 22 originals kept for the comparison. In-place test on s1000, then clusters 21436483 (1,410)
  and 21436484 (1,386; s2288 skipped), 2026-12-23 21:21 - 2026-12-24 02:21: all ALL_OK, no leftover temporary files,
  every file rewritten (batch 3 new s2707 shows a 1970 modification time on EOS but is the new file); the 22 originals
  identical to the new files (297 leaves each); quota 987.2 GB. Originals and the test folder deleted (user OK).
  The analysis session reran section 15 on the new files: identical (its WORKLOG entry above).
- E/p windows (user: is a different window better for the ScFi-fix clusters? E/p per region and per kind of
  track-cluster association first): kaon_ep_windows.C (fill/plot). First design showed the other negative tracks;
  discussed with the user (the leading-track alternative misses that any candidate in the window can win) and kept.
  10-file test (no-fix pick = EICrecon's reco e in all events), then 8 parallel fills on lxplus993 (4.5 min). Found:
  no wrong picks at all, because the Sullivan events have no hadronic final state. On request: upper edges 1.20-2.00
  in 0.05 steps (refill), then the EICrecon-window and common-window scans and table (e4) (refill). Results in step 11.
- make_results.sh section 16 (44e58a4; 0commands.sh 7ed7c34), run on lxplus993 (~12 min, four fills in parallel):
  tables identical to the work-folder run. Told the analysis session before editing make_results.sh.
- ScFi cluster where EICrecon attached one (user's question on table (e2)): kaon_ep_windows.C got two more cluster
  kinds (ScFi for every track; EcalEndcapN + ScFi) and two common-window variants; 10-file test (155 events, no-fix
  pick = reco e in all), then make_results.sh 16 on lxplus993 (8.5 min): every earlier table line and the earlier
  scan PNGs unchanged. Result in step 11: ScFi alone is worse in the transition, the sum better from 1.4 on (+2.4 at 1.4, +3.4-3.9 from 1.6), the barrel unchanged. Commits 50d834b, cb5f9a6. Told the analysis session first.

## 2026-12-24: the fixed reco electron in the band, in two steps (band session)
- Decision (user): association = EICrecon's cluster if any, else the ScFi cluster (ScFi in place of an EICrecon cluster
  was worse); E/p 0.9-1.6 for all regions (cautious: no hadronic final state to measure the cost); intermediate step
  with 0.9-1.2 first. The realistic electron gets an option, default off (user: no new plots with it).
- Code (454be7b): ElectronMatch.h FixedElectron; kaon_sensitivity.C modes fixNN with a fill check (without ScFi = reco
  pick) and "@list" inputs (batch 3 old s2288 has no calorimeter collections: a missing branch in a chain would stop
  the event loop, so the file is left out and its 500 generated events taken out of nGen); make_results.sh REAL_E
  (section 13's eid fill, "real" sensitivity fill and band only with REAL_E=1; in the dry run shown with a note, so
  0commands.sh keeps them) and section 17; band_compare.py.
- Tests: dry run (section 13's record changes only by the REAL_E notes); 10 files, old B0: fix check 5,000 / 5,000,
  selected reco 136, fix12 146, fix16 165; band_compare.py on section 15's true / reco printouts.
- make_results.sh 17 on lxplus993: 48.5 min (8 fills in parallel). Results in step 12 of SUMMARY.md (old B0 at
  x_K 0.1-0.2: S true 502, reco 122, fix12 159, fix16 316; band 5.1 / 9.4 / 8.3 / 6.2 %). Commits 454be7b, 6079afb.
  Told the analysis session before the edits.
- Later the same day (user): the four electrons with the slide-like x_K bins on the same events (8 fills, 44 min on
  lxplus993; band_compare.py now matches bins by their edges: a printout lists only bins with simulated signal, which
  broke the first try; the default-bin table is unchanged); the MC-stat legend in events; kaon_pdf_band_multi.C for
  overlaid bands: minMC 10 vs 3 per electron and the four electrons with minMC 3 (layout: y axis 35 % higher, short
  titles). Commits c19f843, 9782106, 765a416, 40aff56.

## 2026-12-25: reco e with E/p 0.9-1.6 (band session)
- User: fix12 and reco differ less than expected; add reco with the wider window, and make sure reco12 = reco.
  kaon_sensitivity.C modes recoNN (FixedElectron without ScFi), mismatch printout of the pick check,
  compare_sens_tables.py; section 17: reco16 (3 binnings) and reco12 (slide bins), five electrons in the comparisons
  and the overlay (_5e replaces _4e). 10-file test: reco12 = reco in 5,000 of 5,000 events and all rows. Full run 46 min
  (lxplus993, 8 fills). reco12 = reco in all rows; the window explains most of the high-x_K loss (SUMMARY step 12).
  Commits 98db338, 40fa14e.

## 2026-12-27: figures for the supervisor slides (band session, fork)
- User (slides on minMC and the fixed reco e): the electron-ID figure on the full sample with the ScFi-only category,
  an E/p overlay per region, means, no grid, new association names; band plots: fix16 not green, "evts".
- kaon_ep_windows.C: fate histograms (true eta, true Q2, reco x_K) and table (e5), figures _epkinds and _fate, means in
  _ep; kaon_pdf_band.C "evts" and legend margin 0.2 (the MC entry reached the frame); band_compare.py and section 17:
  fix16 cyan. kaon_band_diagnostics.C was not used: ~6 h per geometry on 1.51 M; section 16 refill took 9 min
  (lxplus957). Refill check: tables (e1)-(e4) identical (labels renamed). Section 15 and 17 band plot steps re-run:
  printouts identical apart from "evts". Told the other band session before the edits.

## 2026-12-27: website PDF links and contents jumps
- PDF links did not open: the claude.ai frame blocks the page's own PDF files (new tab and download). A script
  at the end of the page now points every relative .pdf link (figures, enlarged view, slide decks) to the same
  file in the public repo, https://github.com/gadininio/eic-B0-detector/blob/main/docs/site/ (also links that
  the figure tabs set later). A new figure's PDF link works once its PDF is pushed to docs/site/figs.
- Contents links landed above the chosen section: smooth scrolling plus lazy images without a size, which grew
  while the page slid. Removed the smooth scrolling, added width/height (the PNG's pixels) to all 67 figure
  images, and after a contents click the page keeps the section at the top while images load (until the reader
  scrolls, at most 6 s). New figures: give the <img> width and height.

## 2026-12-29 — window-scan legend; links to cited papers

- Window-scan figures of section 16 (`kaon_ep_windows.C`, `DrawScanPanel`): the dotted reco-e⁻ reference lines
  (EICrecon, window 0.9–1.2) are drawn for each outcome, but only the blue one ("electron picked") had a legend
  entry; the grey one (nothing picked) had none. Now one entry per dotted line ("reco e⁻: electron picked",
  "reco e⁻: nothing picked", lower row "reco e⁻: wrong track picked"); legend box taller, lower row: wider left
  margin. Re-plotted (plot step only, from the existing .root files, both geometries); the printouts are
  identical to the committed ones. Website caption and the deck (slide 9, backup 23) updated.
- Website: links on every cited paper or talk (Lehigh slide 19 on indico, Cui et al. EPJC 80 (2020) 1064,
  Xie et al. Chin. Phys. C 46 (2022) 064107 = arXiv:2109.08483, meson-structure files at 5e8cfe6), each checked
  (Crossref for the DOIs). New website rule 6: link and check every citation.

## 2026-12-29 — kaon SF selections; |t|; cutflow labels

- User asked which selections the kaon SF analysis uses and whether there is a |t| cut. Checked in the code
  (`kaon_sensitivity.C`): no |t| cut; the results are integrated over the B0 |t| range. The lower edge comes from
  the 5.5 mrad angle window (|t|min about 0.5 GeV² at x_L ≈ 0.95, about 0.8 GeV² at x_L = 0.6). Found an upper edge
  in the generator: `EIC_mesonMC.h` sets `minus_t_max = 2`, but `pSMax` is computed with the neutron mass, so for a
  Λ the sampled sphere gives |t| ≤ 1.80 GeV² (not 2, as `msf_reweight.C` and the entry above say), i.e. Sullivan Λs
  only up to about 10.5–11.4 mrad. The flux makes that region small (exp factor 30–80× below |t| = 0.5 at
  x_L = 0.6–0.7); not measured. An upper |t| cut or |t| bins would test kaon-pole dominance (open).
- The x_K "cut" is only the bin range: events outside the edges are counted as outside the bins.
- Cutflow labels (`kaon_sensitivity.C`, new `StepNames`): the step names were fixed text, so runs with other bin
  edges printed "1 < Q2 < 100 GeV2" and "0.001 < x_K < 0.5" although they used x_K 0.001–1 and Q² 1–500 (the counts
  were right). Now built from the run's bin edges, p(+)/p(-), x_L and mass-window values; identical text for the
  default runs. Compiled (ACLiC, temporary copy); nothing rerun. The 40 committed printouts with non-default bins
  (results/13: 10, 14: 8, 15: 4, 17: 18) keep the old labels until their next refill.
- Docs of the generator |t| limit (user OK): `msf_reweight.C` header comment, SUMMARY.md (Sullivan generator) and
  the website (reweighting paragraph) now say |t| ≤ 1.80 GeV² for the Λ. Checked in the 111k sample
  (`angle_mass_msf111k_9x130_old.root`, hAngle, true Λ → pπ⁻ with x_L > 0.6): 998 Λs at 10–11 mrad, 298 at 11–12, 0 above.
  Generator log of chunk 1: |t| 10/50/90 % = 0.64 / 0.88 / 1.33 GeV², angle 5.3 / 6.5 / 9.2 mrad.
- Cutflow bar chart (user: like meson-structure truth_cutflow_mixed.png at 5e8cfe6, per geometry, step 9 table, 1.51 M
  sample). Background per step needs a refill (the printouts have it only in the bins). User: plot now from the
  existing printouts, and the next fill must give the per-step background; both electrons, separate figures.
  - New `macros/kaon/cutflow_plot.C` (plot only, reads <sens>.txt): green = signal cutflow, grey = background where
    known; eps, P, S, B above the bars. Section 15 of make_results.sh (`cutflowplot`), 0commands.sh rewritten. Ran the
    four plots (results/15, png + pdf). Tested the per-step path on an invented printout in /tmp (deleted).
  - `kaon_sensitivity.C`: per-step candidates (BestPairUpTo, IsSignalPair): after the electron and y cuts, the best pair
    after the Lambda cuts up to each step 6-10 (step 10 = BestLambdaPair), then 11 candidate, 12 Q2, 13 x_K, as signal
    or background; printed as "per-step candidates" after the cutflow (no existing parser reads it; bin table and
    cutflow unchanged). Compiled (ACLiC, temporary copy); not run on events.
  - Website: the figure (four-way toggle) and three points after the 1.51 M efficiency table.
- Cutflow plots, user changes: x labels and numbers in the normal font; m_{p pi}, m_Lambda; y title "Fraction of the
  true signal Lambda [%]"; eps relative to the previous step; no x_K bar (the bin range is no cut, user); step 11
  "truth-matched Lambda candidate (no cut)" (it moves an event from signal to background when the chosen pair is not the
  signal one, never removes events; 100 % in the Sullivan sample, no hadronic final state; no Pythia printout has the
  cutflow); Q2 step "(bins)": it is the range of the bins too (default 1-100 GeV2, band runs 1-500, generator 1-500).
  New "both" plots (old and new B0 side by side, per electron). User: the signal must stay the same at every step, so
  the per-step table now counts selected events (each once) and splits them into signal = the signal cutflow (checked:
  "signal per step = signal cutflow") and background = the rest. User chose: no background in the current plots (the
  printouts have it only in the bins, which no drawn bar matches once x_K is gone). Compiled kaon_sensitivity.C (temp
  copy), tested the per-step plot path on an invented printout (/tmp, deleted), made the six plots, website updated.
- Cutflow plots: legend line "eps = S / S of the previous step" dropped (user; the website caption explains eps);
  "both" plots: 100% on the first bars. User keeps the label "e' reconstructed" (prime = scattered electron). Six
  plots redone, website figures updated.

## 2026-12-30 — website: points after their plots; 1.51 M cutflow tables
- Rule: every point list now follows the figure or table it is about (18 lists moved in web steps 1, 4, 8–13; step 9 block split; 122 points kept).
- Web step 12 (1.51 M): Table 1 (detector) and Table 2 (analysis selection, old/new B0 x true/reco e-) as in step 9, each cell with MC events, % of previous and sigma = events / L_MC; row 12prime with Q2 1–500 (from sens_pdfbins_*); final selected sigma 23.05 / 18.33 / 8.762 / 6.927 pb. Per-step background: after the next section 15 fill.
- Artifact version 1798626858-68a9.
- Wording (2026-12-30): "events" = raw counts, "yield" = sigma x L; page phrases changed accordingly (artifact 1798627047-6be2).
- Q2 bins (2026-12-30): kaon_sensitivity.C default Q2 edges {1,2,5,20,100} -> {1,2,5,20,100,500}, the same range as the generator (Q2MIN 1, Q2MAX 500) and the band runs (PDFBAND_Q2 1,500). Measured on the 1.51 M printouts: Q2 > 100 adds 0.03-0.3 % of the events; the 5-10 % lost at the Q2 step are events reconstructed below 1 GeV2 (all have true Q2 >= 1). The per-bin plots of kaon_sensitivity.C and sens_slide_plot.C had colours/markers for 4 Q2 bins only (kaon_sensitivity.C would read past its arrays); now 6, with a centred x offset. Both compiled (ACLiC, temp copy); not run. Takes effect at the next fill of each section.
- Step 12 cutflow tables now as yields at 1 fb^-1 (events x 1000 / L_MC) with % of previous; sigma only in row 0 and the final row; simulated S and B event totals in a bullet (artifact 1798627969-cc6a).

## 2026-12-31 — Q2 with the ePIC electron acceptance (results/19)
- User: plot the Q2 distribution in ep with a geometric cut on the electron that corresponds to the ePIC geometry.
  Plan agreed first (rule: run only on request). Electron eta edges read from the epic ec774d8 compact files by hand
  (EcalEndcapN -3.66 / -1.75, BIC -1.86 / +1.50, EcalEndcapP from +1.26, silicon disks to ~-3.8); cuts |eta_e| < 3.5 and
  -3.5 < eta_e < 1.3.
- 20,000-event check with the planned Q2Min = 0.1 and Pythia's defaults: no event below Q2 = 1.001 (Q2Min below
  pTHatMinDiverge^2 is ignored), sigma 483,813 pb (= the notebook's 482.8 nb), y cut off at low Q2 (mHatMin = 4: x s > 16;
  pTHatMinDiverge: Q2 (1 - y) > 1). Stopped and proposed new settings.
- User: go to the smallest Q2 possible, for the true and the reco electron; then: "from 0.1 or something like this".
  Plan (approved): photoproduction (Pythia lepton2gamma, Q2 0.05-1) + DIS (Q2 > 1, mHatMin 0, pTHatMinDiverge 0.5)
  joined at Q2 = 1, W > 5 GeV; part A generator level (1 M + 1 M), part B full simulation 50k + 50k (pilot first, full
  only within 2x of the estimate).
- Opened DIS cuts: sigma(Q2 > 1) 647,930 pb (+34 %). Photoproduction: 14.7 % of events with Q2 > 0.05; its
  dsigma/dQ2 is 3.4x the DIS one at Q2 = 1 (real-photon cross section): kept, labelled in the plot; macro option
  suppressM02 (off). Part A figure: q2_eacc_9x130 (titles via DrawFrame; y binning 1e-3-1; label moved).
- Part B: q2_samples.sh pilot / full (HepMC split into 500-event files, afterburner), condor new B0 only with SLIM_CALO.
  Pilot 5.5 s/event, 50-58 kB/event (estimate 10 s, 40-100 kB): full run submitted, 200 jobs ALL_OK.
- q2_reco.C: three electrons (matched track, EICrecon, fixed 0.9-1.6), efficiency vs true Q2, purity vs reco Q2;
  photoproduction hadrons faked as electrons dominate the reconstructed Q2 above ~10 GeV^2 (purity 12-16 % at 10-100).
- User questions: (1) the step at Q2 = 1 in panel (a): Pythia's photoproduction treats the photon as real; proposed
  ALLM97 reweighting (not done, awaiting the user). (2) Can the Sullivan generator go down to Q2 ~ 0.3? The Q2 range is
  an argument and the electron is accepted there, but its cross section uses CTEQ6.6 (from Q = 1.3 GeV) and the ZEUS F2K
  parametrization, weights only x_Bj > 0.001 and has no Q2 -> 0 fall-off: kinematics yes, rates not reliable.
- make_results.sh section 19 (reproduces both printouts identically), 0commands.sh. The other session's uncommitted
  section 18 edits of make_results.sh were left out of the commit (only the section 19 changes staged).
