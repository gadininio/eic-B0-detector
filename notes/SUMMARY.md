# Summary: Λ and kaon studies with the ePIC B0 tracker (2026-11-02 – )

Current state, results and conclusions of each study, and how to reproduce them (section "Reproducing" at the end).
The chronological record (what was tried, decisions, questions and answers) is `WORKLOG.md`; the same content as this
file, with plots, is on the website (`docs/site/`, "EIC B0 Notebook"). Macros and scripts referred to below are in
this repository.

## Goal
Reconstruct the Λ mass from tracks in the far-forward B0 tracker, step by step, with a single-Λ
particle gun (p = 50–100 GeV, θ = 8–18 mrad, 25 mrad crossing angle, 18×275 GeV).

## 1. First look at the 100-event sample (old geometry, eic-shell nightly)
- B0 hits are in `B0TrackerHits`, at four layers z ≈ 5.9–6.7 m. Each hit's MC particle was traced
  up the parent chain (`b0_hit_origins.C`): hits come from the Λ daughters (p, π⁻) directly, from
  products of Λ interactions in material, and from shower particles ("Λ descendants").
- Only **4 B0 tracks in 3 of 100 events**. Cause: the truth seeder (`TrackParamTruthInit`) only
  seeded particles produced at |z| < 200 mm, so daughters of Λs decaying metres downstream had no
  seed. The 4 seeded events were exactly the p π⁻ decays at z < 200 mm.
- eic/epic#1194 (realistic B0 geometry) is a geometry change only and could not explain this; the
  nightly container had epic 43f427e, the commit just before its merge (ec774d8).
- Truth-level check: Λ → p π⁻ 45, n π⁰ 27, other 28 (interactions); M(p π⁻) from true momenta
  = 1.115683 GeV exactly (`lambda_mass_truth.C`).

## 2. New geometry and EICrecon main
- epic main (ec774d8, with #1194) built locally; the same 100 events re-simulated with it: B0 hits
  1478 → 651, layers at 5844/6266/6595/6873 mm.
- EICrecon main (8b44cae) built locally. Relevant difference to the nightly (a7bab3f): **#2901**, a
  dedicated `B0TrackerTruthSeeds` (vertex |x|,|y| < 240 mm, z < 6 m, perigee at the true vertex).
  PR #2926 (ChargedLambdaReconstruction) is still open and was not used.
- B0 tracks with EICrecon main: **4 → 77** (old geometry), **1 → 44** (new geometry); events with
  both a + and a − track: 1 → 18 and 0 → 14 (`compare_tracks.C`). Hits unchanged: all from seeding.

## 3. Truth-matched mass, 100 events
- 12 (old) / 14 (new) events with a reconstructed, truth-matched p + π⁻; M(p π⁻) ≈ 1.116 GeV,
  σ ≈ 5–6 MeV. A Λ daughter must come from a Λ with exactly two daughters (Λs interacting in
  material produce π±, K⁺ with the Λ as parent).

## 4. Acceptance
- **Geometric acceptance** along the Λ direction (geantino gun, straight lines; not a Λ
  acceptance): ≥ 3 layers 95.3 % (old) vs 70.1 % (new). The new geometry has a gap of ±45° in φ on
  the electron-beam side. ddsim needs `--filter.tracker ""` to keep geantino hits.
- **Daughter acceptance** (simulated hits of the daughter in ≥ 3 layers, per p π⁻ decay; 1000
  events): proton / π⁻ / both = 80 / 69 / **63 %** (old), 61 / 49 / **41 %** (new). Lower than the
  geometric number: decay point, opening angle, and the B0 dipole bending the π⁻.
- Kinematics: the proton carries 76–94 % of the Λ momentum (38–94 GeV), the π⁻ 6–25 % (3–25 GeV).

## 5. Tracking efficiency and acceptance × efficiency (1000 events)
- Tracking efficiency for accepted daughters, p / π⁻ / both: 82 / 56 / 47 % (old), 86 / 58 / 50 %
  (new, 10 keV), 93 / 61 / 59 % (new, 5 keV).
- Step by step (`lambda_tracking_efficiency.C`): seeds exist for 96–99 % of accepted daughters;
  the loss is in the CKF; track filtering and particle building lose nothing.
- π⁻ efficiency depends on momentum: 12–36 % below 10 GeV, 75–90 % at 10–25 GeV (as good as the
  proton). Soft tracks, not pions, are the problem. Seed momentum smearing (10 %) ruled out:
  without it 71 / 120 vs 70 / 120 accepted π⁻ reconstructed. Cause not identified (candidates: CKF
  χ² cuts, multiple scattering, (0,0,0) perigee extrapolation of #2901).
- **B0 threshold:** the new 50 µm sensors give ≈ 14 keV per hit (old 300 µm: ≈ 95 keV); 10 keV
  cuts 9 % of the hits and 7 % of the accepted daughters; **5 keV recovers them**
  (`-PB0TRK:B0TrackerRawHits:threshold=5e-6`). No effect in the old geometry. Since
  EICrecon#3084 (merged 2026-11-03, after our main build) 5 keV is the default.
- **Acceptance × efficiency**, both daughters, per p π⁻ decay: 30 % (old), 21 % (new, 10 keV),
  25 % (new, 5 keV); per generated Λ: 15.0 / 10.1 / 12.0 %.

## 6. Λ mass, 1000 events
- Truth-matched: 150 (old) / 101 (new, 10 keV) / 120 (new, 5 keV) pairs; Gaussian mean / σ:
  1.1177 GeV / 6.3 MeV, 1.1160 / 7.4, 1.1159 / 6.9. The old-geometry peak is ~2 MeV high (≈ 3σ of
  the fit error), not understood.
- **Without truth in the selection:** all (+,−) pairs, + = proton, cut p(+)/p(−) > 2.5. Two-body
  kinematics give 3.09 < p(p)/p(π⁻) < 14.6 for any Λ momentum (checked with true momenta:
  3.09–14.58). Purity 95 / 96 / 97 %, 98 % of the signal kept; within ±20 MeV of the PDG mass
  ≈ 100 % pure (single-Λ events; tracks still truth-seeded).

## 7. Hit (realistic) seeding — EICrecon#3116 (2026-11-11)
- Realistic B0 seeding is not in EICrecon main: #3028 (and the bot fix #3029, merged into the
  #3028 branch only) was closed for **#3116** (open): triplets of hits on 3 B0 stations with the
  Acts seeders, hits rotated so the field at the middle hit is along z; no vertex or charge
  assumption. Built from its branch (1ca147b = main of 2026-11-11 + #3116; includes #2901 and
  **#3084, merged 2026-11-03: B0 threshold 5 keV is now the EICrecon default**).
- The eic-shell container moved to the nightly of 2026-11-07, which already has the realistic B0;
  the old geometry is now a local build of epic 43f427e (epic tag 26.11.0 = ec774d8 = new).
- The same 1000 events per geometry re-reconstructed (`lambda_rereco.sh`); truth- and hit-seeded
  tracks come from the same files (`ReconstructedTruthSeededChargedParticles` vs
  `ReconstructedChargedParticles`); macros take `seeding = "truth" | "hit"`; hit seeds are matched
  to MC through their hits (≥ 2 of 3).

| (1000 Λ) | old, truth | old, hit | new, truth | new, hit |
|---|---|---|---|---|
| seed for accepted p / π⁻ | 99 / 99 % | 100 / 100 % | 97 / 96 % | 100 / 100 % |
| tracking efficiency p / π⁻ | 97.5 / 66.5 % | 99.5 / 72.5 % | 93.2 / 60.8 % | 100 / 64.6 % |
| A×ε both, per p π⁻ decay | 41.7 % | 45.5 % | 24.7 % | 27.0 % |
| both reconstructed, per generated Λ | 21.0 % | 22.9 % | 12.0 % | 13.1 % |
| M truth-matched: pairs, mean, σ | 210, 1.1174 GeV, 6.9 MeV | 229, 1.1175, 6.8 | 120, 1.1159, 6.8 | 131, 1.1159, 6.3 |
| dp/p of the daughters (RMS) | 3.8 % | 4.4 % | 3.4 % | 3.7 % |
| no truth: all (+,−) pairs, purity | 331, 63 % | 877, 26 % | 139, 86 % | 158, 83 % |
| after p(+)/p(−) > 2.5, purity | 242, 86 % | 348, 64 % | 122, 97 % | 138, 93 % |
| ±20 MeV window: signal / candidates | 200 / 207 | 206 / 219 | 110 / 110 | 116 / 116 |

- Hit seeding finds a seed for every accepted daughter and reconstructs every proton; the π⁻ are
  still lost in the CKF (5–10 GeV: 39 % new, 48 % old) ⇒ **the soft-π⁻ loss is not a seeding
  problem**.
- The mass peak is the same with both seedings (`lambda_mass_seeding_compare.C`): of the decays
  reconstructed with both, M(hit) − M(truth) has mean 0.0 and RMS 4.4 MeV; hit seeding adds 17–20
  decays and loses 1–6. Momentum resolution slightly worse with hit seeding (3.7 vs 3.4 % new).
- Hit seeding also tracks other particles (secondaries of interactions in material): in the old,
  thick geometry 432 "other" tracks vs 198, so a large combinatorial background without truth
  (purity after the cut 64 %); in the new, thin geometry little (93 %). The ±20 MeV window stays
  ≥ 94 % pure.
- **Unexplained:** with this build the *truth-seeded* old-geometry efficiency is much higher than
  with EICrecon main 8b44cae on the same simulation (proton 97.5 vs 82.2 %, A×ε both 41.7 vs
  29.8 %); new geometry unchanged (93.2 vs 92.9 %). Candidates: EICrecon changes 8b44cae → 1ca147b,
  the newer container (Acts), or the epic build (same commit 43f427e, container vs local).

## 8. Very energetic Λs: 50–275 GeV (2026-11-12)
- New samples 100–275 GeV, 2 × 500 Λ per geometry (`$EIC_DATA/lambda_100to275`, `PMIN/PMAX/SIM_ONLY`
  in `lambda_sample.sh`), reconstructed with #3116; `macros/efficiency/lambda_vs_momentum.C`
  (results/08_momentum) on 50–100 + 100–275 GeV.
- **Decay before the B0** follows BR·(1 − e^{−L/λ}), λ = p/m·cτ = p[GeV]·7.07 cm, L = 5.8 m:
  p π⁻ decays at z < 5.8 m per generated Λ fall from 48 % (50–75 GeV) to 17–18 % (250–275 GeV).
  A Λ not decayed by ~6 m nearly always interacts in material (fate "other", ending at z = 6–10 m),
  so "per p π⁻ decay" is a conditional denominator (90 % of p π⁻ decays are before 5.8 m at
  50–100 GeV) and "per generated Λ" is the unbiased one.
- For decays that do happen before the B0, things **improve** with momentum: the π⁻ is harder
  (6–24 % of p_Λ), so the soft-π⁻ CKF loss disappears: π⁻ tracking efficiency vs its own
  momentum rises from ~40 % below 5 GeV to ~100 % above ~20 GeV (both seedings). Hit seeding:
  protons 100 % at all momenta; truth seeding loses 5–10 % of the protons (new geometry).
- Net, both daughters reconstructed per generated Λ (truth / hit seeding): old 21 / 23 % at
  50–75 GeV, ~25 % at 125–175, 13–17 % above 175 GeV; new 10 / 10 % at 50–75, 9–14 % up to 275 GeV.
  The falling decay probability is largely compensated by the rising acceptance × efficiency of
  the early decays (new: 21 % of early p π⁻ decays at 50–75 GeV → ~50 % above 150 GeV).
- Decays inside/after the tracker (z > 6 m) are not accepted (≥ 3 layers needed). Statistics
  above 100 GeV are small (30–55 p π⁻ decays per 25 GeV bin).

## 9. Documents (2026-11-12)
- README updated for hit seeding, the 5 keV default, the 100–275 GeV samples and the results of 07/08.
- The first report/slides (3 Nov) are kept as they were; the changes and new results are in
  `docs/report_update/report_update.pdf` and `docs/slides_update/slides_update.pdf`. They also correct
  the first report: the "other" Λs interacted (none left the world volume), and "88–90 % of p π⁻ decays
  before the B0" is conditional; per generated Λ the decay law holds.

## 10. Λ-tagged DIS (2026-11-12 – 11-19)
- From the particle gun to a physics process: Pythia8 8.316 (container) NC DIS, ep 18×275,
  Q² > 1 GeV², ePIC campaign settings; Λ stable in Pythia (Geant4 decays it); only events with a Λ
  at θ < 25 mrad are kept (`scripts/gen/`). No beam effects; ddsim applies the crossing angle
  (`scripts/sim/ddsim_hepmc.sh`). The official campaign files (JLab xrootd) are not reachable from
  lxplus.
- 7 % of DIS events have a Λ at < 25 mrad; 3.2 % one in the B0 range (5.5–20 mrad). Most forward
  Λs are at 2.5–5 mrad (ZDC / Roman-pot angles). B0-range Λs are softer than the gun samples:
  momentum peak 25–100 GeV, few above 175 GeV.
- Samples: seeds 301, 302 × 500 kept events, the same events in the old and new geometry,
  reconstructed with #3116 (`scripts/production/dis_lambda_sample.sh`, `$EIC_DATA/lambda_dis`).
  Full DIS events: ~15 s/event in ddsim.
- Analysis `macros/dis/lambda_dis.C` (results/09_dis): same chain per B0-direction Λ (decay before
  the B0, acceptance, tracking efficiency, yield), and the mass from all forward (+,−) track pairs,
  where the rest of the DIS event now adds combinatorial background. One PNG per sample (4 × 2
  panels: spectrum, acceptance, efficiency, A×ε per p π⁻ decay, yield per B0-direction Λ, mass with
  truth and hit seeding, main numbers), titled with the beam energies and the geometry.
- Definitions. B0-direction Λ: generated Λ at θ = 5.5–20 mrad from the proton beam (an angular
  proxy; Λs pointing into the new geometry's φ gap are still counted). Acceptance: both daughters with
  their own simulated hits in ≥ 3 stations, per p π⁻ decay of a B0-direction Λ wherever it decays (decays
  behind the first station are in the denominator; per decay before z = 5.8 m it would be 60 / 18 %
  at 18×275 and 58 / 24 % at 9×130, old / new). Fiducial efficiency: p, π⁻, both reconstructed for
  decays with both daughters accepted.
- Only ~50 % of the B0-direction Λs decay to p π⁻ (18×275: old 216, new 206 of 417): n π⁰ 117 / 130,
  and ~20 % never decay (84 / 81), mostly interacting at z = 5.8–20 m (B0 and downstream material).
  Among the decays, p π⁻ / (p π⁻ + n π⁰) = 65 / 61 % ≈ BR 64 %. Old vs new differ only statistically
  (Geant4 draws decays independently in each geometry run).

- Λ filter efficiency at 9×130 (Q² > 1): 8.83 % of NC DIS events have a Λ (no θ filter), 6.7 % one at θ < 25 mrad
  (the production filter), 4.6 % one at 5.5–20 mrad, 1.0 % one at 5.5–20 mrad with x_L > 0.6 (18×275: 9.6 % / 7.1 %).
- Also at **9×130** (own production, same chain, `BEAM=9x130`), and as a cross-check the ePIC campaign
  26.07.3 **SIDIS 9×130** (pythia6-lhapdf ep, x 1e-3–1e-2, 100 RECO files from the BNL xrootd server;
  `scripts/production/campaign_fetch.sh`). Campaign files: Λ decayed by the generator (status 2, accepted
  by `LambdaB0.h` now), no material interactions of the Λ; the campaign reconstruction predates
  EICrecon#2901 (B0 truth seeds for secondaries, merged 2026-10-31) and has no hit seeding, so the B0
  tracking efficiency of the daughters is ~0 there: usable for rates, spectra and acceptance only.
  No campaign has the new B0 geometry or 18×275 ep DIS.

- Results (results/09_dis; own samples 1000 events each, the same events in both geometries;
  9×130 seed 402 ran on HTCondor, `scripts/condor/dis_lambda.sub`):

  | | 18×275 old | 18×275 new | 9×130 old | 9×130 new |
  |---|---|---|---|---|
  | B0-direction Λ (5.5–20 mrad) | 417 | 417 | 703 | 703 |
  | p π⁻ decays / before z = 5.8 m | 216 / 192 | 206 / 183 | 378 / 339 | 372 / 341 |
  | both daughters accepted, per p π⁻ | 53.2 % | 16.0 % | 51.9 % | 21.8 % |
  | eff p, truth / hit seeding | 93.5 / 98.8 % | 87.2 / 100 % | 95.1 / 99.7 % | 97.1 / 100 % |
  | eff π⁻, truth / hit | 55.7 / 67.9 % | 52.6 / 56.1 % | 51.1 / 58.1 % | 45.2 / 53.2 % |
  | A×ε both, per p π⁻ decay, truth / hit | 28.7 / 36.1 % | 7.3 / 10.2 % | 25.9 / 31.2 % | 10.5 / 12.6 % |
  | both reco per B0-direction Λ, truth / hit | 14.9 / 18.7 % | 3.6 / 5.0 % | 13.9 / 16.8 % | 5.5 / 6.7 % |
  | mass ±10 MeV, hit seeding, S / B | 54 / 54 | 18 / 10 | 89 / 24 | 34 / 8 |

  Fiducial volume = p π⁻ decays with both daughters accepted; the efficiencies below are measured on
  these decays only, so acceptance × ε(both) = fiducial A×ε exactly. The plain A×ε also counts the
  few decays reconstructed although a daughter has < 3 layers of its own hits.

  | beam | geometry | seeding | acceptance (both) | ε p | ε π⁻ | ε both | A×ε (fiducial) | A×ε (all) |
  |---|---|---|---|---|---|---|---|---|
  | 18×275 | old | truth | 53.2 % (115/216) | 92.2 % | 54.8 % | 52.2 % | 27.8 % | 28.7 % |
  | 18×275 | old | hit   | 53.2 % | 99.1 % | 65.2 % | 64.3 % | 34.3 % | 36.1 % |
  | 18×275 | new | truth | 16.0 % (33/206) | 78.8 % | 51.5 % | 42.4 % | 6.8 % | 7.3 % |
  | 18×275 | new | hit   | 16.0 % | 100 % | 60.6 % | 60.6 % | 9.7 % | 10.2 % |
  | 9×130 | old | truth | 51.9 % (196/378) | 95.9 % | 53.1 % | 50.0 % | 25.9 % | 25.9 % |
  | 9×130 | old | hit   | 51.9 % | 100 % | 59.2 % | 59.2 % | 30.7 % | 31.2 % |
  | 9×130 | new | truth | 21.8 % (81/372) | 97.5 % | 46.9 % | 46.9 % | 10.2 % | 10.5 % |
  | 9×130 | new | hit   | 21.8 % | 100 % | 56.8 % | 56.8 % | 12.4 % | 12.6 % |

  Campaign SIDIS 9×130 (19 900 events): 3.4 % of events have a B0-direction Λ; both daughters
  accepted 48.3 % of p π⁻ (as in our samples); truth-seeded eff p 6.4 %, π⁻ 3.0 %, A×ε 2.0 %.
- Inside the fiducial volume both geometries track about equally well (π⁻ 50–65 %, proton ~100 %
  with hit seeding); the difference in A×ε is almost all acceptance (old / new: 3.3× at 18×275,
  2.4× at 9×130). The per-daughter efficiencies of the first table use all accepted protons
  (pions), not only decays with both accepted, so acceptance × ε p × ε π⁻ does not reproduce A×ε;
  the fiducial ones do (up to the small p–π⁻ correlation).
- The new geometry loses acceptance mainly through its ±45° φ gap (beam frame, electron side:
  0 % there, 27 % of the decays) and at small θ (5.5–8 mrad: 11 vs 51 % at 18×275), where DIS Λs
  pile up; hence a larger drop than for the gun. A×ε rises with p_Λ (π⁻ efficiency).

- Why the new acceptance is so much lower: see section 11.

## 11. B0 geometry: sensitive area, coverage and beamline (2026-11-18/19)
- `scripts/geometry/b0area.py` (results/10_b0_geometry, `make_results.sh 10`) rasterizes the sensors
  of both epic commits from their `B0_tracker.xml` (copied from GitHub into `$EIC_TOP/b0geo`) and
  maps straight lines from the IP onto the stations (ion-axis frame, +x = electron side).
- Old B0: 4 layers of full silicon disks, 36 trapezoids of 10°, r = 35–150 mm, shorter (outer
  r = 85–105 mm) on the electron side: 585–605 cm² per layer. New B0: 4 stations of 16 × 16 mm
  AC-LGAD sensors, 3 per stave, staves on both faces of a support plate (44/44/44/48 staves):
  307–335 cm² per station (~52 %). Beam hole r = 36.75 mm (old inner r 35 mm), but the sensor grid
  leaves an effective ~±45 mm square hole at stations 3–4 (θ ≈ 7 mrad); a slot next to the beam pipe
  removes the sensors on the electron side.
- Straight lines from the IP crossing ≥ 3 stations (solid-angle weighted), old / new: θ = 5.5–20 mrad
  92 / 56 %; 5.5–8 mrad 94 / 32 %; 8–17 mrad ~97 / ~72 %; 17–20 mrad 83 / 33 %; φ = −45…+45° 70 / 0 %,
  other φ 99 / 70–79 %. Consistent with the geantino scan (95.3 / 70.1 %, 8–18 mrad). Sensitive area
  and coverage differ: area counts all silicon (the old disks reach beyond 20 mrad), coverage asks
  where the silicon is relative to the cone and whether the stations line up (new: 52 % of the area,
  61 % of the coverage).
- Beamline (same in both geometries): the proton beam pipe (Be tube, r = 31 mm) runs through the centre
  of the stations; the electron beam runs inside the final-focus quadrupole Q0EF (z = 5.8–7.0 m, outer
  support r = 61 mm) at x = +146 to +172 mm from the ion axis (25 mrad crossing angle); both are inside
  the B0 dipole bore (r = 200 mm, axis at global x = −145.8 mm). The old disks are cut back just to
  Q0EF's edge (85 → 111 mm); the new sensors stop ~40 mm before it. Second figure
  `b0_coverage_maps_beamline.png` draws them on the station maps.
- Consequence for Λs: both daughters must be covered, so the loss roughly squares
  (0.92² ≈ 0.85 vs 0.56² ≈ 0.31), and DIS Λs pile up at small θ, where the new coverage is lowest.
  (Straight lines only: displaced decays and the B0 dipole bending the π⁻ are not in these numbers.)

## 12. Kaon structure function (2026-11-19 – 11-25)
Sullivan process e p → e′ Λ X: the photon probes a virtual K⁺ of the proton, the fast Λ is the tag.
Variables: x_L = p_z(Λ, beam frame) / E_p, |t| = −(P_beam − P_Λ)², x_K = x / (1 − x_L). Measurement region:
high x_L (here > 0.6) and small |t|.

**Which Λs go where** (`macros/exploration/lambda_xl_theta.C`; generated Λs, angle from the proton beam).
- Signal model: ePIC campaign 26.07.3 `EXCLUSIVE/MESON_SF_ABCONV/eicMesonSFGen-1.0.0` (Sullivan K⁺Λ, RECO only,
  2–4 files × 100 events per beam energy, BNL xrootd). Λ pT ≈ 0.4–1.2 GeV at every energy, x_L ≥ 0.4,
  |t| ≲ 1.9 GeV², so θ ≈ pT / (x_L E_p) ∝ 1/E_p; hard edge θ_max · E_p ≈ 1.5 GeV (generator phase space).
- High-x_L (> 0.6) Λs in the B0 (5.5–20 mrad): Sullivan 9x130 239 / 299, 10x100 134 / 147, 18x275 **0 / 160**
  (all < 5.5 mrad: ZDC / Roman pots / off-momentum detectors), 5x41 75 / 306 (mostly 20–40 mrad).
  Our Pythia Λ-tagged DIS: 9x130 162 / 244 in the B0; 18x275 only 13 / 144 (at |t| ≈ 2 GeV²).
- The B0-direction Λs of the 18x275 DIS sample (section 10) are real but 404 / 417 have x_L < 0.6
  (remnant fragmentation). ⇒ **The B0 measurement of the kaon SF is a 9x130 / 10x100 measurement.**
- The Pythia sample is the right final state and can be used to start; Pythia has no kaon-exchange
  mechanism, so the Sullivan generator is needed later as the signal model (flux factor, t dependence).
  The campaign MESON_SF reconstruction predates EICrecon#2901 (no B0 tracking of Λ daughters) and has no
  FULL files ⇒ for B0 tracking it must be regenerated and simulated with our chain.

**The campaign Sullivan generator (checked 2026-11-25).** eicMesonSFGen 1.0.0 = github.com/JeffersonLab/eic_mesonsf_generator
tag v1.0.0, `src/EIC_mesonMC_Lambda.cpp` (R. Trotta, A. Singh; the meson-structure group's fast MC, arXiv:2102.11788).
It samples phase space flat: Q² uniform, ln x uniform, e′ φ uniform, and the Λ isotropic with |p| ≤ pSMax in the
proton rest frame (pSMax = 1.772 GeV, set for |t| ≤ 2 GeV² but with the neutron mass, so |t| ≤ 1.80 GeV²
for the Λ: no Sullivan Λ above 12 mrad in the B0); the physics is only a weight σ_tagged = σ_DIS(CTEQ6) × f_K/F2_N with f_K = kaon splitting
function × kaon F2 (s-exponential form factor). The HepMC output writes no weight, and X is not hadronized: the
final state is e′, Λ and a "K⁺" whose momentum is −q (it is computed as p_spectator − Λ − X). In the campaign files
EventHeader weights are 0/empty, momentum is not conserved, and the K⁺ was tracked by Geant4 as a real 10–15 GeV
kaon. Q² at 9x130: median 185 GeV² (vs 2 GeV² in Pythia DIS), y median 0.20 (vs 0.01).
⇒ The campaign files are unweighted phase space: usable for Λ acceptance / efficiency vs (x_L, t, θ) and for
e′ reconstruction, not for rates or physical distributions, and not for HFS methods. The step 0 Sullivan
fractions are phase-space fractions; the angle scaling (θ ∝ pT / (x_L E_p)) and the 18x275 edge stand.
For a signal model: run the generator ourselves and keep the weight, and hadronize X (or take it from Pythia).
Alternative signal model: tagged-Lambda-DIS (github.com/rong-wang-impcas/tagged-Lambda-DIS, EicC study arXiv:2109.08483):
unweighted accept/reject on d⁴σ/dQ² dx dx_L dt with an s-exponential kaon flux and the IMParton kaon F2; exact e′ and Λ
kinematics; but ROOT-tree output only, no X, Λ forced to n π⁰. Not used yet.

**Step 1: x_L > 0.6 on the 9x130 DIS samples** (`lambda_dis.C`, new last argument `xLMin`;
`make_results.sh 11` → results/11_kaon_sf/dis_9x130_{old,new}_xl06; with xLMin = 0 the old results are
reproduced exactly). 162 B0-direction Λs with x_L > 0.6 in 1000 events; mean x_L 0.71, mean |t| 1.38 GeV²,
none below |t| ≈ 0.5 GeV² (the B0 starts at 5.5 mrad ⇒ pT ≳ 0.5 GeV: the smallest |t| is out of reach).

| 9x130, x_L > 0.6 | old B0 | new B0 |
|---|---|---|
| both daughters accepted, per p π⁻ decay | 61.9 % | 30.1 % |
| A×ε per p π⁻ decay, truth / hit seeding | 42.9 / 51.2 % | 19.2 / 24.7 % |
| both reconstructed per B0-direction Λ, truth / hit | 22.2 / 26.5 % | 8.6 / 11.1 % |
| mass ±10 MeV, hit seeding, S / B | 31 / 2 | 11 / 0 |
| x_L reco − true (hit): mean, RMS | +0.012, 0.033 | −0.010, 0.014 |
| \|t\| reco − true (hit): mean, RMS [GeV²] | −0.025, 0.080 | −0.003, 0.049 |

Higher acceptance and π⁻ efficiency than without the cut (harder π⁻), and almost no combinatorial
background. Reconstructed Λs have larger |t| (acceptance favours larger angles). No beam effects
in the simulation: the |t| resolution is optimistic.

**Step 2: DIS kinematics from the scattered electron** (`macros/kaon/kaon_kinematics.C`,
results/11_kaon_sf/kin_9x130_{old,new}).
- **Crossing angle in our simulation:** ddsim `--crossingAngleBoost -0.025` is a pure Lorentz boost; it
  gives *both* beams px/E = −0.025 (beam e⁻ px/|pz| = −0.025). The campaign afterburner files have the
  electron beam along −z (px/|pz| ~ 1e-4) and the proton at −25 mrad. Proton side identical ⇒ the B0 / Λ
  results are not affected. Electron side tilted by 25 mrad ⇒ EICrecon's InclusiveKinematics* (which put
  the beams into the ePIC frame) are wrong for our samples: Q² reco/true spread ±25 %.
- Fix used: Lorentz invariants Q² = −q², y = P·q / P·e, x = Q² / 2P·q from the true beam four-vectors of
  the event (status 4) and the reconstructed scattered electron (the track EICrecon uses,
  ScatteredElectronsTruth = truth-matched; found in 97–98 % of events). Own truth = InclusiveKinematicsTruth.
- Electron method, old B0 (new similar), reco/true − 1, median [16 %, 84 %]: Q² −0.03 [−0.09, −0.01] at
  y < 0.01 and within a few % above; x useless at y < 0.01 (−0.90; reco y ≤ 0 in 1/3 of these events),
  −0.33 [−0.73, +0.74] at 0.01–0.05, ±25 % at 0.05–0.2, few % above 0.2.
- The high-x_L events sit at low y: of the 162 events with a B0-direction Λ at x_L > 0.6, 111 have
  y < 0.01, 29 have 0.01–0.05, 22 have y > 0.05. Reconstructed Λ candidates (no truth, best pair in
  ±10 MeV): old 32 (30 signal), 21 at y < 0.01; new 9 (9), 5 at y < 0.01. x_L of the candidate:
  +0.012 [−0.009, +0.031] (old).
- ⇒ with the electron method only the few y > 0.05 events give a usable x_K. Next: hadronic-final-state
  methods (Σ, eΣ, double angle) computed in the right frame, and the usual y cuts.

**Step 3: hadronic-final-state methods** (`kaon_kinematics.C` rewritten; same outputs kin_9x130_{old,new}).
- Head-on frame: undo the ddsim x boost with β_x = −p_x/E of the summed true beams (beam |p_x| < 1e-10 GeV
  afterwards). HFS = ReconstructedParticles (tracks + ECal clusters, no HCal) minus the scattered electron.
  Methods JB, DA, Σ, eΣ and a hybrid (DA if y_DA < 0.05, else electron); x = Q² / (s y).
- Closure on the generated final state: all methods reproduce the true x (−6 % at y < 0.01 from the neglected
  proton-mass term in Σ(E − p_z)).
- Reconstructed Σ_h is 25–60 % low. Generated Σ_h split: at y < 0.01, 53 % is at η > 3.5 (no detector),
  charged 29 %, photons 14 %, neutral hadrons 4 %; at y > 0.05 neutral hadrons 16 %, η > 3.5 2 %.
  ⇒ the low-y loss is acceptance, not the missing HCal.
- x reco/true − 1, all events, old B0 (median [16 %, 84 %]):

  | y (true) | electron | JB | DA | Σ | hybrid |
  |---|---|---|---|---|---|
  | < 0.01 | −0.90 [−0.98, −0.57] | −0.45 [−0.91, +0.56] | −0.01 [−0.67, +0.83] | +0.43 [−0.26, +2.90] | −0.02 [−0.68, +0.82] |
  | 0.01–0.05 | −0.33 [−0.73, +0.74] | −0.07 [−0.60, +0.93] | +0.10 [−0.27, +0.78] | +0.25 [−0.10, +1.23] | +0.13 [−0.24, +0.84] |
  | 0.05–0.2 | −0.04 [−0.28, +0.22] | −0.05 [−0.68, +1.54] | +0.31 [−0.24, +1.60] | +0.48 [+0.08, +1.94] | +0.13 [−0.16, +1.58] |
  | 0.2–0.5 | −0.02 [−0.06, +0.01] | −0.47 [−0.78, +0.38] | +0.15 [−0.20, +1.04] | +0.37 [+0.10, +1.07] | −0.01 [−0.05, +0.02] |

  DA Q² is good to ~1 % at y < 0.05. New B0 similar.
- Λ candidates with a reconstructed y_DA > 0.01: old 13 of 32 (12 signal), x_K hybrid reco/true − 1 =
  −0.00 [−0.17, +0.21]; new 4 of 9 (4), +0.16 [+0.02, +0.82].
- ⇒ DA is the best method at low y; below y ≈ 0.01 x cannot be measured (forward acceptance). With
  y_DA > 0.01 about 40 % of the high-x_L Λ candidates remain and x_K is measured to ~20 % (old B0, 12
  events). The hybrid switch point (0.05) should be tuned: at true y 0.05–0.2 it is worse than the electron
  method alone. x_K bins must be wide (a few per decade).

**Step 4: 10 000 events** (2026-11-25/26; condor cluster 20204682, seeds 403–422, EICrecon main 378d6ae with #3116
merged, pinned container; results/11_kaon_sf/*_10k). Old / new B0, hit seeding, x_L > 0.6:

| | old B0 | new B0 |
|---|---|---|
| B0-direction Λs at x_L > 0.6 | 1513 | 1513 |
| both daughters accepted, per p π⁻ | 59.5 % | 30.8 % |
| A×ε per p π⁻ decay | 49.7 % | 24.8 % |
| mass ±10 MeV, S / B | 241 / 8 | 147 / 4 |
| x_L reco − true, RMS | 0.037 | 0.024 |
| \|t\| reco − true, RMS [GeV²] | 0.094 | 0.088 |
| Λ candidates (signal); with y_DA > 0.01 | 227 (220); 79 (77) | 138 (135); 50 (50) |
| x_K reco/true − 1, hybrid, y_DA > 0.01 | +0.10 [−0.22, +1.19] | +0.05 [−0.32, +0.46] |
| x_K, electron, y_DA > 0.01 | −0.09 [−0.80, +0.23] | −0.12 [−0.75, +0.43] |

- 1041 of the 1513 high-x_L events are at y < 0.01; generated x_K falls from 0 (median 0.23) and the y > 0.01 events are
  almost all at x_K < 0.15. The usable sample (y_DA > 0.01) is ~5 % of the high-x_L Λs (old B0).
- x_K resolution: core ~±20 %, long upper tail; the 1000-event value (±20 %, 12 events) was optimistic. Next: tune the
  hybrid switch (electron from lower y), study the DA bias, bin in x_K with the measured migration.
- Software: newer EICrecon writes InclusiveKinematicsTruth only as an index into InclusiveKinematicsTruthBare
  (kaon_kinematics.C uses TruthBare when present).

**Step 5: expected precision** (`macros/kaon/kaon_sensitivity.C`, results/11_kaon_sf/sens_*). The 10k simulation is
0.316 pb⁻¹ (152 781 generated DIS events, σ(Q² > 1) = 482.8 nb). After all cuts (Λ candidate, x_L > 0.6, 0.01 < y_DA,
y < 0.95) the tagged signal cross section is 228 pb (old B0) / 145 pb (new B0): 2.3 M / 1.45 M events at 10 fb⁻¹, and
0.2–0.6 % statistical precision per (x_K, Q²) bin (22 bins, x_K 0.005–0.5, Q² 1–100). The measurement is not
statistics-limited; the precision will be set by systematics (kaon flux model, |t| extrapolation from |t| > ~0.5 GeV²,
normalization, acceptance), by unfolding (purity often < 0.5 in these bins), and in this study by the MC statistics of
the acceptance correction (1–11 MC events per bin; ~100× more MC, or a tighter generator filter, for ~5 % per bin).

**With 20 000 events** (2026-11-29, seeds 403–442, 0.636 pb⁻¹; results/11_kaon_sf/*_20k): consistent with 10 000.
Old / new B0: A×ε per p π⁻ 49.1 / 26.1 %; mass ±10 MeV S/B 503/11, 301/8; candidates with y_DA > 0.01: 168 / 88;
x_K hybrid +0.04 [−0.24, +0.76] / +0.11 [−0.29, +0.55]; selected signal σ 244 / 126 pb ⇒ 2.4 M / 1.3 M events at 10 fb⁻¹,
0.15–0.8 % statistical precision per (x_K, Q²) bin; MC statistics per bin 19–100 %.

**Step 6: scattered electron without truth** (`macros/kaon/electron_id.C`, `KaonKin.h` PickElectron; *_20k_recoe):
largest-pT negative EICrecon ReconstructedElectrons candidate (ECal cluster, 0.9 < E/p < 1.2), head-on frame. In the kaon-SF
sample (y < 0.2) a candidate exists in 87–89 % of events and is then the true electron (> 99 %); x resolution unchanged.
Misses: no cluster (1/3) or E/p > 1.2 from brems (2/3), at η −2…−1 and η < −3. With 20 000 events: selected signal σ
244 → 204 pb (old B0), 126 → 105 pb (new); x_K hybrid unchanged; precision 0.07 / 0.10 % integrated at 10 fb⁻¹.

**Step 7: Sullivan signal model** (2026-11-30; results/12_kaon_sullivan). eic_mesonsf_generator v1.0.0 (patched: trials
counter, ln Q2 sampling) reweighted with a Sullivan cross section (tagged-Lambda-DIS s-exp. flux, Lambda^2 = 1 GeV2, IMParton
kaon F2; scripts/gen/msf_reweight.C), Lambda filter 3-25 mrad, unweighted: 10 000 events = 2.389 nb = 4.19 pb-1 (total 3.24 nb).
Kept fake K+ (no hadronic final state => electron method only). Simulated/reconstructed with the 11-27 nightly (EICrecon aa1da54).
- Sullivan Lambdas have smaller |t| (0.93 vs 1.32 GeV2) => smaller angles => lower B0 acceptance: A x eff per p pi- 34.6 % (old)
  / 11.1 % (new) vs Pythia 49.1 / 26.1 %. Resolutions similar.
- Rate (electron method, 0.05 < y_e < 0.95): Sullivan 31 / 12 pb vs Pythia 248 / 132 pb (old / new B0, truth e) -> B/S ~ 11-18.
- Expected precision with S = Sullivan, B = Pythia (sens_combine.py), 10 fb-1: integrated 0.8 % (old, truth e) to 2.0 % (new,
  reco e); ~1.2-3 % per populated (x_K, Q2) bin. Still not statistics-limited, but separating Sullivan from fragmentation
  Lambdas (x_L, t shapes) becomes the central issue.

**Step 8: the Sullivan sample with the afterburner** (2026-11-30; results/12_kaon_sullivan/*msfab*, compare_ab_*,
compare_acc_ab_*). Same 10 000 generated events through abconv 0.2.1 (--preset=ip6_ep_130x9, identical to ip6_ep_130x10:
25 mrad crossing, crab cavities, divergence 0.18 mrad p / 0.12, 0.09 mrad e, bunch lengths 70 / 7 mm), ddsim without boost
(XBOOST=0); $EIC_DATA/msf_9x130_ab (the version without afterburner stays in $EIC_DATA/msf_9x130).
- compare_ab.C (reco with nominal beams, truth with event beams): |t| beam-only part +-0.03 GeV2 (0.18 mrad x 87 GeV =>
  dpT ~ 16 MeV); total |t| (68 %) old [-0.052, +0.084] -> [-0.056, +0.086], new [-0.026, +0.046] -> [-0.054, +0.048] GeV2;
  x_L, x, Q2 unchanged. Our earlier |t| resolution was only slightly optimistic.
- Acceptance: old B0 both accepted 44.9 -> 52.3 %, A x eff 34.6 -> 40.7 % (gain at theta_x = -7 ... 0 mrad); new B0
  15.4 -> 13.8 %. Checked (2026-12-09, macros/kaon/ab_acceptance.C, results/12_kaon_sullivan/ab_acceptance_*): the
  afterburner moves the vertex by 0.15 mm (x) / 36 mm (z) and the Lambda direction by < 0.3 mrad, too little to matter.
  Both samples re-simulated with new Geant4 seeds (same generated events): old B0 no AB 44.9 / 49.9 %, AB 52.3 / 49.2 %
  (run 1 / run 2); new B0 no AB 15.4 / 15.0 %. The run-to-run spread on identical events (5 points, from the random
  decays) is as large as the original effect: **no significant afterburner effect on the acceptance** (3.4 +- 1.7 points
  averaged over the two runs, none in run 2). ddsim picks its own random seed per job (not set by our scripts).

- **Afterburner impact, overview** (10k Sullivan sample, no AB -> AB):
  | quantity | old B0 | new B0 | impact |
  |---|---|---|---|
  | \|t\| resolution, central 68 % [GeV2] | [-0.052, +0.084] -> [-0.056, +0.086] | [-0.026, +0.046] -> [-0.054, +0.048] | yes for the new B0 (width 0.072 -> 0.102, ~40 % wider) |
  | beam-only part of \|t\| | +-0.03 GeV2 | +-0.03 GeV2 | source: proton divergence 0.18 mrad x ~87 GeV => dpT ~ 16 MeV |
  | x_L, x, Q2 resolution | unchanged | unchanged | no |
  | acceptance (both daughters) | 47.4 -> 50.8 % (mean of 2 runs) | 15.4 -> 13.8 % | not significant (3.4 +- 1.7 points, old B0) |
  | selected signal sigma (electron method) | 18.6 -> 17.4 pb | 7.7 -> 5.5 pb | not significant (32 vs 23 MC events, new B0) |
  The divergence tilts the incoming proton event by event, but the reconstruction must assume the nominal beam: |t| gets
  +-0.03 GeV2, which matters for the new B0 (its own resolution is of that size) and little for the old one. Longitudinal
  quantities (x_L) and the electron side (x, Q2) are not affected. Without the afterburner, the ddsim boost also tilts the
  electron beam by 25 mrad (EICrecon kinematics wrong; our macros use the head-on frame; the Pythia samples still have it).
  => use the afterburner for |t|-dependent results (flux, t-extrapolation); acceptance and x_K unaffected at today's
  statistics (the 111k afterburner sample will bound the acceptance effect).

**Step 9: a 111k-event Sullivan sample** (2026-12-09, in production; $EIC_DATA/msf_9x130_xl55{,_ab}).
Motivation: with 10k events only 1-17 MC events per (x_K, Q2) bin (24-100 % MC uncertainty on the acceptance).
- Generator filter on the true Lambda: 5-21 mrad and x_L > 0.55 (old: 3-25 mrad, any x_L). Tighter than the old filter,
  but a little looser than the analysis cuts (5.5-20 mrad, x_L > 0.6), so that events migrating across a cut by
  resolution are simulated. Applied in msf_reweight.C (weight 0 outside), not inside the generator.
  The Lambda angle distributions of angle_mass_*_angle and lambda_true_kin are therefore of the generated (filtered)
  events: their rise at 5 mrad is the filter edge (smeared by ~0.3 mrad, as the plots use the Lambdas after the
  afterburner), not physics; the true distribution keeps rising below 5 mrad. Acceptance per angle bin and the
  5.5-20 mrad averages do not depend on it. Below 5 mrad nothing is simulated, but the old B0 accepts only ~1-6 % at
  5-5.5 mrad (new B0: nothing below ~6.3 mrad), so the angle part of the filter loses little; the loss from the
  x_L > 0.55 part (migration from x_L < 0.55 into the bins) is not estimated. Legend and website captions say so
  since 2026-12-22 (894fb5a, e215d25).
- Efficiency breakdown:
  | stage | events | fraction | removed by |
  |---|---|---|---|
  | generator attempts (TRIALS_ALL) | 184.3 M | | flat sampling in ln x, ln Q2, Lambda momentum |
  | written by the generator | 20.0 M | 10.9 % of attempts | the generator's own rejection of unphysical kinematics (y >= 1, ~42 % of the ln x x ln Q2 box alone; impossible scattered electron; Lambda momentum above the beam; \|t\| < \|t\|min(x_L)); not our filter |
  | inside our filter | | 24.8 % of sigma | 0.808 of 3.265 nb |
  | kept after unweighting | 111 632 | 0.56 % of written (0.06 % of attempts) | keep with w/wmax (wmax = 1); flat sampling vs a peaked cross section: weights max 0.57, median ~4e-4 |
  | usable by the analysis | 58 451 | 52 % of kept | true Lambda at 5.5-20 mrad and x_L > 0.6 (81 % in the angle window) |
  The rejected attempts are in the normalization (sigma = V / nTrials * sum w): 111 632 events = sigma_F 0.808447 nb =
  138.1 pb^-1, unweighted. Chunks agree within +-0.4 %; no weight above wmax. The low efficiency costs only generation
  time (~15 min per 2 M chunk); simulation sees only kept events. Usable statistics x32 (1 800 -> 58 000).
- Simulation + reconstruction with the afterburner (XBOOST=0), reconstruction files only (KEEP_SIM=0): condor 20806589
  (58 OK, the rest failed on the EOS quota) + 20806883 (166 reruns).
- **Results** (2026-12-10; make_results.sh 13, results/13_kaon_sullivan_111k; all 448 files; projected to **1 fb^-1**, the
  expected 9x130 luminosity: each MC event stands for L / L_MC = 1,000 / 138.1 = 7.24 events).
  - Normalization check vs the 10k afterburner sample, region common to both filters (5.5-20 mrad, x_L > 0.6, Lambda ->
    p pi-): 202.2 vs 200.2 pb (old B0 files), 203.4 vs 205.5 pb (new): agree within 1 %.
  - Signal definition (since 2026-12-10): a pair from a Lambda generated inside the true region (5.5-20 mrad, true
    x_L > 0.6); Lambdas generated outside it but reconstructed inside are background (with the wrong pairings).
    This label is a truth cut: in data every correctly reconstructed Lambda -> p pi- is signal and the migration in
    angle / x_L belongs to the acceptance correction (a colleague's comment, 2026-12-22: "drop the truth Lambda in
    B0 acceptance cut"). 111k, true e: 451 such Lambdas vs 3,175 signal (old B0), 111 vs 1,245 (new B0), against
    16 / 3 true wrong pairings. Not changed yet (open point).
    x_K bins from 0.001 (edges 0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5 x Q2 1, 2, 5, 20, 100 GeV2): before,
    from 0.005, ~90 % of the selected events outside the bins were below it.
  - Signal cutflow in two tables on the same true signal Lambdas (kaon_sensitivity.C, 2026-12-13; electron method, true
    electron; % = of the previous step; total efficiency = last / step 0 = product of the step efficiencies).
    Table 1, detector (truth level, not cuts):
    | step | old B0 | new B0 |
    |---|---|---|
    | 0 true Lambda -> p pi-, 5.5-20 mrad, x_L > 0.6 | 27,914 (202 pb) | 28,089 (203 pb) |
    | 1 both daughters accepted (>= 3 B0 layers) = acceptance | 13,383 (47.9 %) | 4,666 (16.6 %) |
    | 2 both daughters reconstructed = tracking efficiency | 10,146 (75.8 %) | 3,345 (71.7 %) |
    | acceptance x efficiency | 36.3 % | 11.9 % |
    Table 2, analysis selection (the real cuts; steps 6-10 evaluated on this Lambda's own tracks; after the head-on
    frame fix of 2026-12-13, see below):
    | step | old B0 | new B0 |
    |---|---|---|
    | 0 true Lambda -> p pi-, 5.5-20 mrad, x_L > 0.6 | 27,914 | 28,089 |
    | 3 scattered electron reconstructed | 27,079 (97.0 %) | 27,243 (97.0 %) |
    | 4 y cut (0.05 < y_e < 0.95) | 15,433 (57.0 %) | 15,459 (56.7 %) |
    | 5 both daughter tracks reconstructed (acc x eff) | 5,667 (36.7 %) | 1,878 (12.1 %) |
    | 6 charges: p track +, pi track - | 5,649 (99.7 %) | 1,868 (99.5 %) |
    | 7 both tracks within 30 mrad of the proton beam | 5,640 (99.8 %) | 1,854 (99.3 %) |
    | 8 p(+) / p(-) > 2.5 | 5,609 (99.5 %) | 1,844 (99.5 %) |
    | 9 x_L(p + pi) > 0.6 | 4,921 (87.7 %) | 1,716 (93.1 %) |
    | 10 \|M(p pi) - M_Lambda\| < 10 MeV | 3,551 (72.2 %) | 1,391 (81.1 %) |
    | 11 chosen as the Lambda candidate | 3,551 (100 %) | 1,391 (100 %) |
    | 12 1 < Q2 < 100 GeV2 | 3,233 (91.0 %) | 1,266 (91.0 %) |
    | 13 0.001 < x_K < 0.5 | 3,175 (98.2 %) = 23.0 pb | 1,245 (98.3 %) = 9.02 pb |
    | total efficiency (13 / 0), true e / reco e | 11.4 % / 8.9 % | 4.4 % / 3.5 % |
    | background in the bins: wrong pairings + Lambdas from outside the region | 16 + 451 (B/S 0.15) | 3 + 111 (B/S 0.09) |
    With the reconstructed electron: 2,482 = 18.0 pb (old), 980 = 7.10 pb (new). Largest losses: y cut, acc x eff, the
    mass window (72 % / 81 %: the new B0's better resolution), x_L of the pair (88 % / 93 %), the Q2 range (91 %).
    Do not multiply table 1 by table 2 (step 5 already contains the acceptance and tracking losses).
  - Expected statistical precision at 1 fb^-1 (signal only, sqrt(S+B)/S, true e): per bin with >= 20 MC events
    1.9-7.4 % (old B0, 18 of 25 populated bins) and 3.0-7.1 % (new B0, 12 of 24); integrated over all bins 0.71 % /
    1.10 % (true e), 0.80 % / 1.24 % (reco e). The lowest-x_K bins (0.001-0.005) are among the best: 1.9-2.7 % (old B0),
    purity 0.66-0.81. (Integrated = 1/sqrt of all selected events; F2K is measured per bin.)
  - MC statistics per bin (same bins) 5-18 % (old) / 8-18 % (new): larger than the data statistics at 1 fb^-1 (the
    simulation is 138 pb^-1) -> the 0.81 M sample (step 10).
  - Purity (same bins) 0.29-0.90 (old) / 0.24-0.94 (new): lowest at x_K 0.005-0.05 with Q2 = 1-2 GeV2 (0.24-0.42),
    >= 0.55 elsewhere (definitions: among selected signal events in a bin, purity = reconstructed and true in the bin /
    reconstructed in the bin; stability = reconstructed and true in the bin / true in the bin; migration only).
  - Lambda-side resolution as the central 68 % interval [16 %, 84 %] of reco - true (lambda_dis.C, hit seeding, both
    daughters reconstructed; 2026-12-14):
    | | x_L: [16 %, 84 %], width | \|t\|: [16 %, 84 %], width |
    |---|---|---|
    | old B0 (10,167 Lambdas) | [-0.0342, +0.0380], 0.0723 | [-0.053, +0.064], 0.117 GeV2 |
    | new B0 (3,381 Lambdas) | [-0.0190, +0.0206], 0.0397 | [-0.032, +0.040], 0.072 GeV2 |
    (The RMS printed before, 0.0351 / 0.0231 and 0.077 / 0.066 GeV2, is tail-sensitive; the |t| histogram has overflows.)
    These widths are detector-only: lambda_dis.C computes x_L = p_z / E_p and |t| with the nominal beam (E_p along the
    beam-frame z axis) for both the reconstructed and the true Lambda, so the beam divergence is not in them; the beam
    effects come on top (compare_ab.C, step 8: beam-only |t| part +-0.03 GeV2).
  - Mass resolution (lambda_dis.C, Gaussian fit within +-15 MeV of the truth-matched pairs, 2 MeV bins, as
    lambda_mass_reco.C for the gun; 2026-12-13):
    | | old B0 truth seeding | old B0 hit seeding | new B0 truth seeding | new B0 hit seeding |
    |---|---|---|---|---|
    | Sullivan 111k (9x130, AB): pairs, mean | 9,314, 1.1161 GeV | 10,186, 1.1161 | 2,999, 1.1163 | 3,363, 1.1164 |
    | Sullivan 111k: mass sigma | 7.4 +- 0.1 MeV | 8.2 +- 0.1 | 6.1 +- 0.1 | 6.6 +- 0.1 |
    | Lambda gun (18x275, 50-100 GeV; results/07_hit_seeding): mass sigma | 6.9 +- 0.5 MeV | 6.8 +- 0.5 | 6.8 +- 1.0 | 6.3 +- 0.7 |
    | ratio Sullivan / gun | 1.07 | 1.21 | 0.90 | 1.05 |
    New B0 consistent with the gun and better than the old B0; old B0 with hit seeding ~20 % wider (2.5 sigma), matching
    the lower mass-window efficiency (72 % vs 81 %). The old-geometry +2 MeV shift of the gun (1.1175) is absent here
    (1.1161). Caveat: the B0 tracker and its field are the same for the gun (18x275) and the 9x130 sample: B0PF (the B0
    dipole, z 5.8-7.0 m) has B_max = 1.1840539 T and gradient -8.12238283 T/m in all beam settings and in both epic
    commits; only magnets downstream of the tracker (B0APF from 7.9 m, Q1APF, ...) and the Roman-pot offsets differ.
    (Corrected 2026-12-14; an earlier version of this caveat wrongly blamed different B0 magnet settings.) The remaining
    differences: the Lambda spectrum (gun flat 50-100 GeV at 8-18 mrad; Sullivan ~87 GeV, mostly 5-8 mrad), the beam
    effects (afterburner), and the EICrecon version (gun: #3116 build 1ca147b; Sullivan: container aa1da54). Pairs after the forward, p+/p- and x_L cuts (> 99 % of the
    truth-matched pairs pass them).
  - Head-on frame fix (2026-12-13): KaonKin.h used a pure x boost to the head-on frame, correct only for ddsim-boosted
    samples; with the afterburner it tilted the electron beam by ~23 mrad and spoiled the electron method (Q2 resolution
    +-22 % instead of a few %). Now a full Lorentz transformation (HeadOnFrame). The afterburner results (steps 8, 9)
    changed: purity at low Q2 up (e.g. 0.33 -> 0.42, 0.22 -> 0.29), the Q2-range step 87 -> 91 %, total efficiency
    10.9 -> 11.4 % (old B0). Pythia and no-afterburner results are unchanged.
  - Afterburner effect on the acceptance (same region): old B0 47.9 % (AB, 111k) vs 47.4 % (no AB, two 10k runs),
    new B0 16.6 % vs 15.2 %: differences of 0.5 and 1.4 points, not significant with the small no-AB samples.
  - Only 18 of 4,071 selected candidates in the Sullivan sample are not true Lambdas (wrong pairings).
  - Earlier steps (5-8) were projected to 10 fb^-1: for 1 fb^-1 multiply their precisions by sqrt(10) = 3.16.

**Step 10: a 0.81 M-event Sullivan sample, both geometries** (2026-12-13, in production; $EIC_DATA/msf_9x130_xl55_2{,_ab}).
Goal: at 1 fb^-1 the simulation (111k events = 138 pb^-1) limits the precision (MC uncertainty per bin larger than the
data's); 0.81 M events = 1 fb^-1 of simulation, MC = data statistics. ~700,000 new events added to the 111k.
- Why the reweighting is needed: eic_mesonsf_generator samples flat phase space (Lambda momentum uniform in a sphere in
  the proton rest frame; ln x, ln Q2 flat) and its own weight (typ = 3) depends only on x and Q2: no kaon flux, so the
  Lambda x_L, |t| and angle would be flat. msf_reweight.C multiplies in the Sullivan cross section (s-exp. flux,
  Lambda^2 = 1 GeV2, IMParton F2K) / the sampling density; the flux model is a systematic (step 4b).
- Why the same fixed wmax (= 1) everywhere: an event is kept with probability w / wmax, so a kept event represents
  wmax x V / N_trials of cross section; with the same wmax all kept events of all chunks and samples are equivalent and
  samples simply add up (L = L1 + L2). (wmax = 1 > largest weight seen, 0.57: no bias, slightly lower efficiency.)
- Slimmed output (SLIM=1): ddsim keeps only secondaries above 100 MeV in the truth record, EICrecon writes only the 20
  collections the analysis reads. Slimming test (same 500 events, same Geant4 seed): reconstruction file 602 -> 18 MB
  (33x), all analysis outputs identical (sensitivity, cutflow, kinematics, Lambda side, electron finding, acceptance).
- Space: EOS quota 1 TB logical; unused simulation files deleted (Pythia 9x130 / 18x275, gun 100-275 GeV: 103 GB);
  the production needs ~52 GB (both geometries, slimmed).
- Generation done (condor 21170971): 704,948 events, sigma_F 0.80894 nb (= 871 pb^-1; with the 111k: 816,580 events =
  1.01 fb^-1), 1,410 files s825-s2234, afterburner done; simulation condor 21173927 (1,410 jobs): all 1,410 files reconstructed in both geometries.
  Analysed together with the 111k in make_results.sh section 14 (step 12).

**Step 11: x_K u_v^K with the DSE models and the projected 1 fb^-1 band** (2026-12-13; macros/kaon/kaon_pdf_band.C,
DSEKaon.h; results/13_kaon_sullivan_111k/pdfband_*, sens_pdfbins_*). Our version of slide 19 of B. Fraisse et al.
(3rd ePIC physics readiness workshop, Lehigh 2026), where the kaon valence distribution of two DSE calculations is
compared with an "EIC 2.5 fb^-1" band.
- Curves: DSE-CSM (continuum Schwinger function methods, realistic interaction; Cui, Roberts et al., EPJC 80 (2020)
  1064) and DSE-SCI (symmetry-preserving contact interaction). Taken as the analytic fits of the ePIC meson-structure
  group, github.com/JeffersonLab/meson-structure commit 5e8cfe680ce7, analysis/common/model_dse.py:
  x u_v^K = A x^a (1-x)^b exp(c1 x + ... + c4 x^4). Scale not stated there; taken as zeta = 5.2 GeV (the companion glue
  curves are at zeta_5, and the CSM fit agrees with Cui et al. Table 5 at zeta_5 to 1-3 %). SCI peaks at 0.3205
  (x = 0.265), CSM at 0.3762 (x = 0.255).
- Band, the group's recipe (model_plotting.py plot_dse): central = (SCI + CSM)/2 at the geometric x_K bin centre;
  relative uncertainty sqrt(1/S + 0.025^2), S = expected selected signal at 1 fb^-1 summed over Q2 (1-500 GeV2),
  0.025 = point-to-point systematic; x_K bins (.001 .002 .004 .01 .02 .04 .1 .2 .4 1) = PROJECTION_X_EDGES of
  kaon-lambda/config.py (the repo default; NOTE 2026-12-22: the slide-19 band itself has vertices every 0.1 in x_K,
  i.e. linear 0.1-wide bins, and is for SURGE v1.0.0 at sqrt(s) = 100 GeV, 2.5 fb^-1: not made with these edges). Our addition (user): a
  lighter band behind the main one with the simulation statistics (dashed edges until 2026-12-21), sqrt(1/S + 1/S_MC + 0.025^2). Bins with < 3 simulated signal events
  are not drawn (< 10 until 2026-12-22). kaon_sensitivity.C got optional bin-edge arguments for this (defaults unchanged: byte-identical
  printout checked).
- Result (111k sample, electron method, 1 fb^-1; rerun 2026-12-14 with the head-on frame fix), relative band per bin from
  x_K = 0.001 to the 0.2-0.4 bin:
  | | old B0, true e | new B0, true e | old B0, reco e | new B0, reco e |
  |---|---|---|---|---|
  | stat + 2.5 % | 2.8-6.5 % | 3.1-10.6 % | 2.8-11.0 % | 3.2-11.5 % (to 0.2) |
  | + MC stat | 4.3-17.5 % | 5.9-29.7 % | 4.5-30.9 % | 6.3-32.3 % |
  | 0.4-1 bin (drawn if >= 3 MC events, since 2026-12-22) | 4 MC events, 29 expected, 18.8 % | 3, 22, 21.6 % | 1, 7 (not drawn) | 0 (0.2-0.4: 3 MC, 21.6 %, drawn) |
- The band reaches x_K ~ 0.3 (centre of the 0.2-0.4 bin; ~0.6 with the true e since minMC = 3, from 3-4 MC events); above it the B0 at 9x130 with 0.05 < y has almost no events.
  Stability (true in bin -> reconstructed in bin) is 0.25 / 0.15 / 0.02 in the 0.1-0.2 / 0.2-0.4 / 0.4-1 bins (old B0):
  migration dominates at high x_K, unfolding is needed there.
- Model separation, |CSM - SCI| / 2 relative to the mean: 36 / 22 / 14 % at x_K = 0.0014 / 0.0063 / 0.014, 1 % at 0.06,
  7-8 % at 0.14-0.28. Statistically the low-x_K bins separate the models clearly and the 0.1-0.4 bins at about 1 sigma
  (old B0); but at x_K < ~0.05 F2^K is sea-dominated, so delta(x u_v)/x u_v = delta F2^K / F2^K (the recipe's assumption)
  does not hold there, and the valence curves alone do not describe the measurement.
- Gluon panel (2026-12-21, as on the right of the Lehigh slide 19): the right panel of the band plots (before: the
  valence on log x_K) now shows the kaon gluon, x_K g^K(x_K; zeta_5) x (10 x_K)^2 (the quantity the group fits and
  plots; glue fits of the same model_dse.py, now in DSEKaon.h). Same relative band per bin around the mean of the two
  glue curves (the group's convention: a Lambda-tagged F2^K constrains the gluon only indirectly, through the Q2
  dependence). SCI peaks at 1.68 (x = 0.31), CSM at 1.55 (x = 0.27; <x>_g = 0.42, Cui et al. 0.44). Separation
  |CSM - SCI| / 2 relative to the mean: 80 / 59 / 43 / 27 % at x_K = 0.0014 / 0.0063 / 0.014 / 0.028, 11 % at 0.06,
  1-4 % at 0.14-0.28: in the band's reach the gluon models differ only below x_K ~ 0.05.
- Not included (as in the slide): kaon-flux model and t-extrapolation, unfolding, other systematics, the evolution of
  each Q2 to zeta_5.
- True vs reconstructed electron (2026-12-22; macros/kaon/kaon_pdf_band_ecomp.C, pdfband_*_eme_ecomp_{uv,glue}, sections
  13 and 14): per geometry (left old, right new B0) the main band with the truth-matched electron track ("true e") and
  with the electron found without truth ("reco e": EICrecon electron ID, ECal cluster with 0.9 < E/p < 1.2). Both use
  the same reconstructed track, so the difference is only the electron-ID efficiency: about -75 % of the events in the
  x_K > 0.1 bins, -15 to -25 % at low x_K (0.82 M sample), i.e. a band about 2x wider at high x_K with reco e.
- Band diagnostics (2026-12-22; macros/kaon/kaon_band_diagnostics.C, results/13_kaon_sullivan_111k/diag_msf111k_*;
  same selection and bins as the band, closure exact: migration column sums = S_MC of sens_pdfbins). (a) Electron ID of
  the true e (old B0; new within 1-2 points): kept 90 % at eta -4..-2 (EcalEndcapN, E/p 0.99), 56 % at -2..-1.5, 20 % at
  -1.5..-0.5 (61 % no cluster; barrel E/p 1.16-1.20, at the 1.2 cut), 12 % above; vs true Q2 87 % below 4 GeV2, 15-23 %
  above 9. High x_K needs x > 0.06 (selected true x_L <~ 0.85) hence Q2 > ~14 and eta > -1.8: that is why reco e loses
  ~75 % there. EICrecon MatchClusters attaches clusters to tracks by MC truth (all tracks), so "no cluster" in the barrel
  may be a matching artefact. (b) Migration: the band stops at ~0.6 because true high-x_K events are reconstructed far
  lower (stability 0.25 / 0.16 / 0.02 in 0.1-0.2 / 0.2-0.4 / 0.4-1, true e); the cause is x from the electron method
  (median x_reco/x_true 0.14 / 0.046 / 0.015), not x_L ((1-x_L) factor 1.00-1.02, x_L resolution ~0.03). The cause is
  low-true-y events passing the y_e > 0.05 cut (checked 2026-12-23, next bullet).
- y check (2026-12-23; kaon_band_diagnostics.C part (c), diag_msf111k_*_y; 111k, old B0, true e; new B0 the same within
  statistics): below true y ~ 0.05 the electron-method y_e no longer follows the true y but stays at ~0.05-0.1, so
  events well below the cut pass it and get x = Q2/(s y) far too small. Fraction of the selected signal with true
  y < 0.05 per TRUE x_K bin: 0 below 0.01, 5 % (0.01-0.02), 32 % (0.02-0.04), 56 % (0.04-0.1), 70 % (0.1-0.2), 81 %
  (0.2-0.4), 97 % (0.4-1, 174 of 179). Their median x_reco/x_true: 0.20 / 0.070 / 0.038 / 0.015 in 0.04-0.1 / 0.1-0.2
  / 0.2-0.4 / 0.4-1; with true y >= 0.05 it is 0.96-1.00 in every bin. They land at reconstructed x_K 0.004-0.04 (19-41 %
  of those bins); the high reconstructed bins stay clean (<= 8 %). So the band's reach is set by the few correctly
  reconstructed high-x_K events: at 9x130, x_K > 0.4 with y >= 0.05 needs Q2 >~ 14 GeV2 (40 such events in 0.2-0.4 and
  5 in 0.4-1). Tighter y_e cuts (0.1, 0.2) do not raise the stability and cut the signal 2-8x at x_K 0.01-0.4. The DA
  and Sigma methods need the hadronic final state, which the Sullivan sample does not have.
- Electron identification by cluster scheme (2026-12-23; macros/kaon/kaon_electron_id.C, ElectronMatch.h,
  eid_msf111k_*; 111k, 27,914 / 28,089 signal events old / new B0): E/p of the track with E from (1) the cluster EICrecon
  attaches by MC truth (what ReconstructedElectrons uses: "reco e"), (2) EICrecon's stored position match
  (TrackClusterMatches: track projected on the calorimeter face, nearest cluster within dR(eta, phi) < 0.5; EICrecon
  uses it only for particle flow), (3) the barrel ScFi / imaging clusters of the electron's MC particle. True e track,
  old B0 (new within 1-2 points): eta -4..-2 cluster 100 % in both EICrecon schemes, E/p 1.00, 91 % in 0.9-1.2;
  -2..-1.5 cluster 70 % (truth) / 49 % (position), ScFi cluster 58 %; -1.5..-0.5 (barrel) 32 % / 31 %, but a ScFi
  cluster in 99 %: the showers are there, the merged EcalBarrelClusters (imaging + ScFi, BEMC.cc; what both schemes use
  in the barrel) mostly does not have them. Barrel E/p: merged 1.16, ScFi 1.22 (the merged energy is the ScFi energy;
  imaging alone ~0.98; imaging + ScFi double counts, ~2). Efficiency per true x_K bin is flat (reco e ~80 %): most true
  high-x_K events have a backward electron (true y < 0.05); the losses are in the barrel (true Q2 > ~9 GeV2: ~20 %
  kept), i.e. among the correctly reconstructed high-x_K events.
- Realistic electron (2026-12-23; kaon_sensitivity.C electron mode "real": no truth at all, the EICrecon rule (first
  cluster, 0.9 <= E/p <= 1.2, largest-pT negative candidate) on the position matches; needs the calorimeter collections,
  so 111k only, batch 2 and 3 are slimmed): the same track as reco e in all 21,798 / 22,011 events where both find one,
  never another track; 1-3 points less efficient (eta -2..-1.5); band almost identical to reco e (integrated precision
  0.81 vs 0.80 % old B0, 1.28 vs 1.24 % new B0; pdfband_msf111k_9x130_eme_real_*). Purity against pi- cannot be judged on
  Sullivan events (almost no other negative tracks).
- Fixed reco e (2026-12-23; kaon_band_diagnostics.C part (d), tables (d1)/(d2) printed by the plot step, figure
  diag_msf111k_*_fix; em::ScFiTruth in ElectronMatch.h; d224c9e): band-selected events with the true e; when EICrecon
  attached no cluster to the true e track and chose no electron, the track gets its largest EcalBarrelScFiClusters
  cluster of the same MC particle (EICrecon MatchClusters rule, truth, on the ScFi instead of the merged collection) and
  is kept if E/p is in a window: A 0.9-1.2 (EICrecon), B 0.9-1.2 x the barrel ScFi peak (1.13 old, 1.16 new B0: 1.01-1.35
  / 1.05-1.39; most populated 0.06 bin in 0.5-2, mean within +-0.15), C 0.9-2. Kept fraction, old B0, per true-e eta
  (d2): barrel -1.5..-0.5 (298 events) 22 % reco e -> 44 / 50 / 68 % (A / B / C); -2..-1.5 (611) 49 % -> 66 / 65 / 77 %;
  endcap unchanged 87 %. Per reconstructed x_K (d1): 0.04-0.1 58 -> 63 / 66 / 77 %, 0.1-0.2 25 -> 31 / 37 / 63 %,
  0.2-0.4 32 -> 32 / 34 / 47 %; low x_K 0.001-0.002 62 -> 72 / 69 / 72 %. New B0 the same pattern (barrel 22 -> 51 / 58
  / 72 %). In the barrel 203 of 298 events have no EICrecon cluster, 202 of them a ScFi cluster; the ScFi E/p has a peak
  at ~1.1 and a long tail to > 3, so a wide window recovers most. Still lost with C (32 % of the barrel): no track, an
  EICrecon cluster with E/p > 1.2, ScFi E/p > 2 (not split yet). The pi- cost of a wide window needs a DIS sample.
  A first window B at 0.9-1.2 x the MEDIAN (1.41 old / 1.21 new, pulled by the tail) missed the peak: replaced.
- Realistic fix check (2026-12-23; kaon_band_diagnostics.C, tables (d1)-(d3), bottom row of diag_msf111k_*_fix;
  em::ScFiPosition; fed231c): the same recoverable true-e tracks, but the ScFi cluster chosen WITHOUT truth: the one
  nearest in (eta, phi) to the track's projection on the barrel ECal front face (CalorimeterTrackProjections, system
  101, surface 1, r = 825 mm), within dR < 0.5 (our copy of the idea of EICrecon's TrackClusterMatch; EICrecon's own
  matches use only the merged EcalBarrelClusters). Not a fully truth-free electron: the track is still the true e
  track, the base is still reco e (truth-attached clusters), and the windows are from the true-e distribution.
  Old B0, barrel -1.5..-0.5 (d3): of 203 recoverable tracks 202 have a barrel projection; the nearest ScFi cluster
  is at dR 0.34 median [0.06, 0.71]; 137 (67.5 %) are matched within 0.5, and 136 of them to the truth cluster.
  Kept (d2), truth vs position: 44 vs 43 % (0.9-1.2), 50 vs 50 % (around the peak), 68 vs 59 % (0.9-2); transition
  66 / 65 / 77 vs 65 / 64 / 69 %; new B0 barrel 51 / 58 / 72 vs 51 / 55 / 66 %. The tracks without a position match
  are almost all from the E/p tail: barrel, old B0, E/p 0.9-1.35: 92 (truth) vs 89 (position) clusters, E/p > 1.35:
  106 vs 44 (counted from fixEp1 / fixEpPos1 of diag_msf111k_9x130_old.root). So the tail clusters are mostly far
  from the track's projection. Possible reason, not checked: the electron radiated (bremsstrahlung) before the
  tracker measured it, so p is low, the track bends more, and the truth-associated cluster holds the photon's
  energy too.
- E/p windows (2026-12-24; kaon_ep_windows.C, make_results.sh section 16, results/16_kaon_ep_windows; 44e58a4):
  batches 2 and 3 after their calorimeter re-simulation (1.40 M events per geometry; band selection with the true e:
  44,951 events old B0, 16,863 new B0). Each negative track gets three kinds of cluster: EICrecon (the first cluster
  EICrecon attached), ScFi fix (tracks without one: the largest truth-associated EcalBarrelScFiClusters cluster, as in
  the fixed reco e but for every track) and inclusive (EICrecon if any, else ScFi fix); eta regions endcap -4..-2,
  transition -2..-1.5, barrel -1.5..1.3; the pick is EICrecon's rule (largest head-on pT among the candidates).
  E/p of the truth-matched track (table (e1), figure ep_msf23_9x130_*_ep), old B0: ScFi fix barrel peak ~1.15 and a long, slowly falling tail (5.3 % above 3), 33.6 / 58.7 / 71.8 / 92.4 % in 0.9-1.2 / -1.6 / -2.0 / -3.0; ScFi fix transition
  peak ~1.05, falling tail, 45.3 / 67.1 / 79.0 / 86.9 %; EICrecon barrel (merged cluster, only 1,304 tracks) peak
  ~1.15-1.2, 66.0 % in 0.9-1.2 but 95.9 % in 0.9-1.6; EICrecon transition 75.9 % in 0.9-1.2 with a low-side tail
  (0.8-2.0: 83.9 %); endcap 86.9 % in 0.9-1.2, 95.5 % in 0.9-2.0.
  Electron picked, % of the band-selected events, old B0, lower edge 0.9, no fix -> upper edge 1.2 / 1.6 / 2.0 / 3.0
  (table (e4) with every 0.05 step; figures _scan, _scaneic, _scanboth): ScFi-fix window (EICrecon clusters keep
  0.9-1.2): barrel 21.6 -> 44.2 / 61.0 / 69.9 / 83.7, transition 51.8 -> 66.1 / 73.0 / 76.8 / 79.3, all eta 75.5 ->
  79.8 / 82.3 / 83.7 / 85.4. EICrecon window without the fix: endcap 86.8 -> 86.8 / 93.4 / 95.4 / 97.3; transition and
  barrel at most 54 / 32 % (most of their electrons have no EICrecon cluster). One common window: barrel 44.2 / 70.8 /
  79.9 / 93.7 (61 % already at 1.3: both barrel peaks sit at ~1.15), transition 66.1 / 74.8 / 78.7 / 81.6, all eta
  79.8 / 88.4 / 91.4 / 94.5. New B0 within ~2 points; lower edge 0.8 instead of 0.9: +1-5 points (most in the
  transition). Wrong track picked <= 0.01 % for every window: the Sullivan events have no hadronic final state (10
  other negative tracks with a cluster in the 44,951 band-selected events, old B0, figure _ep), so this sample gives only the gain of a wider window,
  not its cost.
- ScFi cluster where EICrecon attached one (2026-12-24, user's question; 50d834b, section 16 refill): two more kinds
  of cluster, the largest truth ScFi cluster for every track ("ScFi all") and the EcalEndcapN cluster (when it is the
  EICrecon one) plus the ScFi-all cluster ("sum"; the merged barrel cluster is left out, it holds the ScFi energy),
  and two variants of the common window: ScFi-all in the transition and barrel; sum in the transition and ScFi-all in
  the barrel (each falls back to the inclusive cluster; endcap unchanged). Electron picked, old B0, lower edge 0.9,
  upper edge 1.2 / 1.6 / 2.0 / 3.0 (table (e4); figures ep_msf23_9x130_*_scanscfiall, _scansum): barrel, common
  window 44.2 / 70.8 / 79.9 / 93.7 -> ScFi-all 44.4 / 71.2 / 80.3 / 94.2 (+0.2-0.5: only 1,304 barrel electrons have
  an EICrecon cluster); transition, common window 66.1 / 74.8 / 78.7 / 81.6 -> ScFi-all 59.1 / 67.8 / 72.0 / 74.7
  (worse: the EcalEndcapN energy is lost) -> sum 63.4 / 78.2 / 82.6 / 85.5 (worse at 1.2, better from 1.4 on (+2.4 at 1.4, +3.4-3.9 from 1.6); 69.7 vs 69.1 at 1.3); all eta, common 79.8 / 88.4 / 91.4 / 94.5 -> sum 79.3 / 89.0 / 92.0 / 95.2. E/p of
  the truth-matched transition track (table (e1)): sum 63.5 / 78.2 / 82.7 % in 0.9-1.2 / 1.6 / 2.0 (inclusive 66.2 /
  74.8 / 78.8 %): adding the ScFi energy moves E/p up and narrows the low-side tail. New B0 the same pattern
  (transition at 2.0: common 77.7, ScFi-all 70.5, sum 81.7 %).
- Decision (user, 2026-12-24): the ScFi cluster in place of an existing EICrecon cluster is worse (transition) or
  changes nothing (barrel), so the association stays: EICrecon's cluster if the track has one, else its ScFi cluster.
  E/p window 0.9-1.6 for all regions: cautious, since the cost of a wider window cannot be measured without a hadronic
  final state. Introduced in two steps, so that each change is seen alone: first the new association with EICrecon's
  window 0.9-1.2, then 0.9-1.6.
- Fixed reco e in the band (2026-12-24; kaon_sensitivity.C electron modes fix12 / fix16, ElectronMatch.h
  FixedElectron, make_results.sh section 17, results/17_kaon_fixed_e; 454be7b): the section-15 sample without batch 3
  old s2288 (no calorimeter collections), 1,509,454 events per geometry, L_MC 1,865.8 pb^-1 in both. Fill check: the
  rule without the ScFi clusters picks the reco-e track in 1,509,454 of 1,509,454 events (new B0) and 1,509,453 of
  1,509,454 (old B0; the one event not looked at). Selected signal (sens_msfall3_9x130_*): old B0 true e 48,515, reco e
  36,580, fix12 38,670, fix16 42,860; new B0 18,254 / 13,772 / 14,549 / 16,129. Expected S at 1 fb^-1 / band width per
  x_K bin, old B0, true / reco / fix12 / fix16 (band_compare_msfall3_9x130.txt and .png): 0.001-0.002 2,088 / 1,536 /
  1,711 / 1,824 (band 3.32 / 3.57 / 3.48 / 3.43 %); 0.04-0.1 1,591 / 900 / 992 / 1,233 (3.54 / 4.17 / 4.04 / 3.79 %);
  0.1-0.2 502 / 122 / 159 / 316 (5.12 / 9.41 / 8.31 / 6.16 %); 0.2-0.4 227 / 50 / 55 / 129 (7.09 / 14.31 / 13.69 /
  9.15 %); 0.4-1 68.6 / 13.9 / 15.0 / 35.4 (12.33 / 26.91 / 25.93 / 17.00 %). New B0, 0.1-0.2: 201 / 51 / 65 / 117
  (7.48 / 14.24 / 12.67 / 9.58 %). Step 1 (association, window 0.9-1.2) gains 3-11 % of S below x_K = 0.1, 31 % in 0.1-0.2 and 8-10 % above: the barrel ScFi E/p peaks near 1.15, so only a third of the ScFi-fix electrons are inside 0.9-1.2
  (section 16, table (e1)). Step 2 (0.9-1.6) doubles S or more above x_K = 0.1 and brings the band from about 2x the true-e
  width (reco e: 1.8-2.2x) to 1.2-1.4x; S is still 52-63 % of true e there (old B0). Per-mode band figures
  pdfband_msfall3_9x130_eme_fix12/16_{old,new,both}.
- Slide-like x_K bins, four electrons on the same events (user, 2026-12-24; section 17, c19f843, 765a416): true, reco,
  fix12 and fix16 filled on section 17's file list (1,509,454 events per geometry; old B0: 15 (true) and 14 (reco) events fewer
  selected than in section 15, the s2288 events). band_compare_slide_msfall3_9x130.txt, old B0, S at 1 fb^-1 (band %),
  true / reco / fix12 / fix16: 0.2-0.3 158 / 40 / 44 / 93 (8.4 / 16.0 / 15.2 / 10.7); 0.3-0.4 70 / 10 / 11 / 36 (12.2 /
  31.4 / 30.7 / 16.8); 0.4-0.5 34 / 7.5 / 8.0 / 19 (17.3 / 36.6 / 35.4 / 22.9); 0.5-0.6 15 / 3.8 / 3.8 / 7.0 (25.9 /
  51.7 / 51.7 / 38.0). In 0.2-0.6 fix16 keeps 46-59 % of the true-e S, reco 15-26 %, fix12 as reco.
  Overlays (kaon_pdf_band_multi.C, new): pdfbandslide_msfall3_9x130_eme_4e_{uv,glue} (minMC 3, reco behind, then fix12,
  fix16, true; fix12 covers reco almost exactly) and per electron pdfbandslide_msfall3_9x130_eme_<e>_minmc_{uv,glue}
  (light: minMC 3, dark: minMC 10; the band is the same in the bins both draw). Last drawn bin, minMC 10 -> 3 (tables
  *_minmc.txt): old B0 true 0.6-0.7 -> 0.8-0.9, reco and fix12 0.4-0.5 -> 0.6-0.7, fix16 0.6-0.7 -> 0.7-0.8; new B0 true
  0.5-0.6 -> 0.8-0.9 (three bins of 3 events each), reco and fix12 0.3-0.4 -> 0.5-0.6, fix16 0.4-0.5 -> 0.5-0.6.
  kaon_pdf_band.C legend: "MC stat (1.51 M events)" instead of L_MC (user; earlier band figures keep L_MC until rerun).
- Window vs association (user, 2026-12-25; kaon_sensitivity.C modes recoNN, section 17, 98db338): reco16 = the reco
  rule with EICrecon's clusters only and E/p 0.9-1.6. Check first: reco12 (the rule written out with 0.9-1.2) = reco,
  13 of 13 bin rows and the selection line identical in both geometries (check_reco12_vs_reco_9x130_{old,new}.txt);
  the per-event pick check differs in one old-B0 event (s3088 entry 1,131,378: the only candidate has E/p 0.9000 at the
  window edge, EICrecon has no electron; not selected). Old B0, S at 1 fb^-1, reco / reco16 / fix12 / fix16
  (band_compare_msfall3_9x130.txt): 0.001-0.002 1,536 / 1,628 / 1,711 / 1,824; 0.01-0.02 4,722 / 4,790 / 4,841 / 4,996;
  0.04-0.1 900 / 948 / 992 / 1,233; 0.1-0.2 122 / 189 / 159 / 316; 0.2-0.4 50 / 105 / 55 / 129; 0.4-1 13.9 / 28.9 /
  15.0 / 35.4. So above x_K = 0.2 the loss of reco e is mostly EICrecon's own clusters outside 0.9-1.2: the window
  alone doubles S (+54 and +15), the ScFi clusters add +25 and +6 on top (fix16 - reco16) and only +5 and +1.1 at
  0.9-1.2 (fix12 - reco). Below x_K = 0.2 the ScFi clusters give more than the window (e.g. 0.04-0.1: +285 vs +48;
  0.1-0.2: +127 vs +67), except 0.002-0.004 (+298 vs +384).
  The two do not add: the ScFi clusters gain more with the wide window (their E/p peaks near 1.15, section 16). New B0
  the same pattern (0.2-0.4: 19.8 / 41.3 / 21.4 / 48.8). Slide bins: band_compare_slide_msfall3_9x130; overlay
  pdfbandslide_msfall3_9x130_eme_5e (replaces _4e; reco16 between fix12 and fix16; at x_K < 0.04 reco16 is up to 0.04
  points wider than fix12, invisible).
- Fate of the true-e track with reco e on the large sample (2026-12-27, for the supervisor slides; section 16 refill,
  kaon_ep_windows.C part (3), table (e5), figures ep_msf23_9x130_*_fate): the electron-identification figure of
  section 13 (111k) on batches 2+3 (1.40 M events), tracks without an EICrecon cluster split by whether a ScFi cluster
  exists, vs true eta, true Q2 and reconstructed x_K (slide bins). % of the band-selected events, old / new B0:
  endcap (33,776 / 12,569 events) picked 86.8 / 87.3, E/p > 1.2 12.2 / 11.8, E/p < 0.9 0.9 / 1.0; transition (7,193 /
  2,776) picked 51.8 / 51.8, no EICrecon cluster but a ScFi cluster 31.7 / 30.3, E/p < 0.9 13.9 / 14.8, E/p > 1.2
  2.6 / 3.0; barrel (-1.5..1.5 here, the histogram's bins; 3,982 / 1,518) picked 21.6 / 21.5, ScFi only 67.1 / 66.4,
  E/p > 1.2 10.2 / 10.9. No cluster at all <= 0.1 %, "E/p in window, not picked" 0 (no hadrons). So every electron
  that lost its EICrecon cluster still has a ScFi cluster (111k: 72 of 72, -1.5 < eta < -0.5, new B0). Tables (e1)-(e4)
  of the refill identical to the 2026-12-24 ones. Also new: ep_msf23_9x130_*_epkinds (E/p of the truth-matched track,
  EICrecon / ScFi cluster only / fixed e overlaid, means in the legend; barrel new B0: 1.14 / 1.56 / 1.41), the mean
  E/p in each _ep panel, no grid and larger axis titles in the scans; association names "ScFi cluster only" (was
  "ScFi fix") and "fixed e" (was "inclusive"). Band figures of sections 15 and 17 re-plotted: legend "1.51 M evts",
  fix16 band kCyan+1 in the overlays (was kGreen+2, too close to the green DSE-SCI curve; band_compare.py tab:cyan);
  the printouts unchanged apart from "evts".
- Slide-like x_K bins (2026-12-22): the slide-19 band corners, measured on the image (x axis calibrated on the ticks,
  +-0.002), sit at the GEOMETRIC centres of 0.1-0.2, 0.2-0.3, ..., 0.8-0.9 (0.141, 0.244, 0.346, 0.447, 0.547, 0.649,
  0.749, 0.849) plus one at ~0.067 (0.04-0.1 or 0.05-0.1): below 0.2 the same as our edges, above 0.2 0.1-wide bins.
  New tables and plots with 0.001 0.002 0.004 0.01 0.02 0.04 0.1 0.2 0.3 ... 0.9 1 (111k; sens_pdfbinslide_*,
  pdfbandslide_* incl. _ecomp; the existing pdfband_* untouched; fills in parallel on two nodes, 34 min). Totals
  identical to sens_pdfbins. With the 111k the 0.1-wide bins above 0.4 hold 0-3 events: the band (>= 3 events) ends at
  x_K ~ 0.35 (old B0, true e; 0.2-0.3: 24, 0.3-0.4: 14 events) and ~0.55 for the new B0 with true e (3 events in 0.5-0.6,
  drawn across the empty 0.4-0.5 bin); reco e: 0.35 (old), 0.14 (new).
  0.82 M sample (section 14, 08eb733; fills in parallel on 4 nodes, ~31-60 min; totals identical to sens_pdfbins): the
  band (>= 3 MC events) reaches x_K ~ 0.75 (old B0, true e), 0.55 (old B0, reco e; new B0, true e), 0.35 (new B0,
  reco e). Main band (stat + 2.5 %) in the 0.1-wide bins, old B0 true e: 8.0 / 12.3 / 18.2 / 28.0 / 30.4 / 41.1 % at
  0.25 / 0.35 / 0.45 / 0.55 / 0.65 / 0.75; new B0 true e: 12.4 / 19.2 / 35.6 / 33.6 % to 0.55; old B0 reco e: 15.2 /
  31.9 / 31.9 / 50.3 % to 0.55; new B0 reco e: 27.0 / 50.3 % to 0.35. Stability <= 0.10 in all these bins (true e).
  Trial (user): the true-vs-reco figures of the 0.82 M sample also with a dotted band-centre line, (SCI+CSM)/2 at the
  drawn bin centres joined linearly like the band edges, so it lies exactly midway in both bands
  (pdfbandslide_msfall_9x130_eme_ecomp_nominal_{uv,glue}; kaon_pdf_band_ecomp.C drawNominal, default off; b49077c).
  The same option in kaon_pdf_band.C (last argument drawNominal, default off; 3f01290); no figure made with it yet. make_results.sh: pdfband <dir> <tag> [kind] [prefix] 1 draws
  it (outputs *_eme_{truth,reco}_nominal_*; e610c29).

**Step 12: the 0.82 M-event Sullivan sample, both geometries** (2026-12-21; make_results.sh 14,
results/14_kaon_sullivan_combined, all 101 files of its 0commands.sh; the 111k + the second production = 816,580
events, sigma_eff 0.80887 nb, L_MC = 1,009.5 pb^-1, nGen from the nKept of msf_9x130_xl55_2_gen.txt with 1,410 of 1,410
files present; projected to 1 fb^-1; ran 92 min on lxplus966, commit aa5086c).
- Same as the 111k within the 111k's MC statistics (the 111k events are part of the sample, not independent):
  | | old B0, 111k | old B0, 816k | new B0, 111k | new B0, 816k |
  |---|---|---|---|---|
  | both daughters accepted (true Lambda, 5.5-20 mrad, x_L > 0.6) | 47.9 % | 47.9 % | 16.6 % | 16.4 % |
  | selected signal cross section, reco e | 18 pb | 18.3 pb | 7.1 pb | 7.0 pb |
  | integrated stat. precision at 1 fb^-1, reco e | 0.80 % | 0.79 % | 1.24 % | 1.25 % |
  | same, true e | 0.71 % | 0.71 % | 1.10 % | 1.11 % |
  | Lambda mass sigma (truth-matched pairs) | 8.2 +- 0.1 MeV (10,013) | 8.0 MeV (72,972) | 6.6 +- 0.1 (3,299) | 6.5 (23,565) |
- True Lambda kinematics (lambda_true_kin, 260,538 true Lambda -> p pi-, x_L > 0.6): 17.9 % inside the gun angle
  range 8-18 mrad, 78.5 % in 5.5-20 mrad, 93.8 % in 50-100 GeV; angle mean 6.70 / median 6.32 mrad, momentum mean
  87.3 / median 85.7 GeV.
- MC statistics: L_MC = 1.01 fb^-1, so the MC uncertainty per bin now equals the data's (2-38 % per x_K x Q2 bin, old
  B0, reco e); 2.7 x smaller than with the 111k. The precision at 1 fb^-1 itself does not change (set by the luminosity).
- x_K band (step 11 recipe, electron method), relative band stat (+) 2.5 % per x_K bin from 0.001 to the 0.2-0.4 bin,
  and the 0.4-1 bin (drawn when >= 3 MC events; 10 until 2026-12-22):
  | | old B0, true e | new B0, true e | old B0, reco e | new B0, reco e |
  |---|---|---|---|---|
  | stat + 2.5 %, to 0.2-0.4 | 2.8-6.9 % | 3.2-10.6 % | 2.8-13.8 % | 3.3-23.8 % |
  | + MC stat, to 0.2-0.4 | 3.0-9.4 % | 3.7-14.7 % | 3.1-19.3 % | 3.8-33.5 % |
  | 0.4-1 bin: MC events, band | 63, 12.9 % | 21, 22.1 % | 17, 24.5 % | 5, 45.0 % |
  With the 111k (reco e, old B0) the MC term reached 30.9 % and the 0.4-1 bin had 1 MC event: the band now reaches
  x_K ~ 0.6 in all four cases (the new B0 with reco e since minMC = 3, 2026-12-22).
- Figures as in section 13 for both geometries (dis, kin, sens, sens_slide, sens_pdfbins, pdfband, angle_mass,
  lambda_true_kin); all with the x-axis title spacing of lb0::SpaceTitles.

**Step 13: a third Sullivan production, 0.7 M more events, and the 1.51 M-event sample** (2026-12-22/23;
$EIC_DATA/msf_9x130_xl55_3{,_ab}; make_results.sh 15, results/15_kaon_sullivan_combined3, all 102 files of its
0commands.sh; ran 85 min on lxplus9116, commit 1c9e725).
- Goal: L_MC ~1.9 fb^-1 (816,580 + ~705,000 events), so the MC term of the precision and of the x_K band is below the
  data's at 1 fb^-1 (about 0.73 of it) instead of equal.
- Same as the second production: 63 chunks x 2 M raw events, seeds 74-136 (111k: 1-10, second: 11-73, 10k samples:
  23456), filter 5-21 mrad / x_L > 0.55, WMAX=1; generation condor 21426637; detached pipeline
  ~/private/eic/logs/pipeline_xl55_3.sh on lxplus9116 (combine into 500-event files from s2235, afterburner, simulation
  and reconstruction in both geometries, slimmed).
- Space: EOS 926 GB of 1 TB before; needs ~52 GB. Freeing the 262 GB of unslimmed 111k reconstruction files (by
  re-simulating the same events slimmed first, then deleting) is postponed by the user.
- Analysis: make_results.sh section 15 = section 14 with the third production added, per geometry
  L = 111,632/sigma_F(111k) + N_2/sigma_F(2) + N_3/sigma_F(3) (helper msf_events: generated events in the files
  present). Its dry run is identical to section 14's apart from the names and the third file list, and with no
  third-production files it gives section 14's normalization (816,580 events, 1,009.53 pb^-1).
- Production outcome (pipeline_xl55_3.log, msf_9x130_xl55_3_gen.txt): 62 of 63 chunks; chunk 75 generated normally
  (11,215 kept) but its copy to EOS failed (mkdir /eos/user/g: File exists, a worker-node EOS problem) and was not
  redone (1.6 % of the events; the combination weights each chunk by its own trials, so no bias). nTrials 1,142,771,907,
  sigma_F 0.809165 nb (second: 0.80894, 111k: 0.808447), 693,374 events = 856.9 pb^-1 in 1,387 files s2235-s3621.
  Simulation cluster 21426641: 1,386 of 1,387 jobs ALL_OK; s2288 failed in the new-B0 reconstruction (its log stayed in
  the job scratch), its old-B0 file is fine; not rerun (user). So the new B0 has 500 events fewer.
- Normalization (normalization_9x130_{old,new}.txt): old B0 1,509,954 events, L_MC 1,866.4 pb^-1; new B0 1,509,454,
  1,865.8 pb^-1; sigma_eff 0.80901 nb.
- Same as the 0.82 M sample (sens_msfall3_*_eme_{reco,truth}.txt "total in bins" and "total efficiency" lines,
  angle_mass_msfall3_9x130.txt, the angle plot legend):
  | | old B0, 816k | old B0, 1.51 M | new B0, 816k | new B0, 1.51 M |
  |---|---|---|---|---|
  | both daughters accepted (true Lambda, 5.5-20 mrad, x_L > 0.6) | 47.9 % | 48.0 % | 16.4 % | 16.3 % |
  | total efficiency, true / reco e | 11.4 / 9.0 % | 11.4 / 9.0 % | 4.3 / 3.4 % | 4.3 / 3.4 % |
  | selected signal cross section, reco e | 18.3 pb | 18.3 pb | 7.0 pb | 6.9 pb |
  | integrated stat. precision at 1 fb^-1, reco e | 0.79 % | 0.79 % | 1.25 % | 1.25 % |
  | same, true e | 0.71 % | 0.71 % | 1.11 % | 1.11 % |
  | Lambda mass sigma (truth-matched pairs) | 8.0 MeV (72,972) | 7.9 MeV (135,113) | 6.5 (23,565) | 6.5 (43,258) |
- Per bin (sens_*_eme_* tables, bins with >= 20 MC signal events): precision at 1 fb^-1 / section 14, median 0.998
  (old B0) and 1.012 (new B0), all bins 0.95-1.14 (the outliers are sparse bins); the MC uncertainty per bin is 1.33-1.38
  x smaller (median; sqrt(1.85) = 1.36), i.e. about 0.73 of the data's at 1 fb^-1; bins with >= 20 MC signal events,
  reco e: old B0 21 -> 22, new B0 17 -> 20.
- x_K band (pdfband_msfall3_9x130_eme_{truth,reco}.txt; same recipe as step 12):
  | | old B0, true e | new B0, true e | old B0, reco e | new B0, reco e |
  |---|---|---|---|---|
  | stat + 2.5 %, to 0.2-0.4 | 2.8-7.1 % | 3.2-11.0 % | 2.8-14.3 % | 3.3-22.6 % |
  | + MC stat, to 0.2-0.4 | 2.9-8.6 % | 3.5-13.4 % | 3.0-17.6 % | 3.6-27.9 % |
  | 0.4-1 bin: MC events, band | 128, 12.3 % | 44, 20.7 % | 26, 26.9 % | 10, 43.3 % |
  The band at 1 fb^-1 moves within its statistical spread (it uses the expected signal per bin, estimated from the MC);
  the MC term shrinks: in the 0.4-1 bin with reco e from 34.5 to 33.3 % (old B0) and 63.5 to 53.6 % (new B0).
- True Lambda kinematics (lambda_true_kin_msfall3_9x130.txt, 481,753 true Lambda -> p pi-, x_L > 0.6): as in step 12
  (17.9 % in 8-18 mrad, 78.5 % in 5.5-20 mrad, 93.8 % in 50-100 GeV; angle median 6.33 mrad).
- Titles of the angle_mass and lambda_true_kin figures show the new-B0 count (1,509,454 events) for both geometries
  (NGEN of the last geometry; in section 14 both counts were equal).
- The run ended with "make_results.sh: line 889: syntax error near unexpected token fi" (exit 2) after its last step:
  b49077c changed make_results.sh 4 min into the run; bash had already read section 15 whole, then continued at its
  old byte offset in the longer file. All outputs complete and as in the dry run. Rule since: no edits of
  make_results.sh while it runs (agreed between the sessions).
- Signal cutflow as bar charts (2026-12-29; macros/kaon/cutflow_plot.C, plot only, from the fill printouts;
  cutflow_msfall3_9x130_{old,new,both}_eme_{truth,reco}; "both" = the two geometries side by side): the analysis
  selection of step 9 table 2 as fractions of the true signal Lambdas, eps of each step relative to the previous one.
  Not drawn: the x_K range of the bins (no cut). Labelled as no cuts: the truth-matched Lambda candidate (100 % in the
  Sullivan sample, no hadronic final state) and the Q2 range of the bins. Left after the Q2 range (old / new B0, true e):
  11.6 / 4.4 %. kaon_sensitivity.C now also prints "per-step candidates": per step 6-13 the selected events (a pair
  passing the Lambda cuts so far; from step 11 the candidate, its Q2, x_K in the bins), split into signal = the signal
  cutflow (checked in the printout) and background = the rest. The existing printouts lack it, so the plots show the
  signal only; after the next fill of section 15 they stack the background with the purity from the charges on.

## 13. Q2 with the ePIC electron acceptance (2026-12-31)
User: the Q2 distribution of ep collisions from Q2 ~ 0.1 GeV^2 with a geometric cut on the scattered electron that
follows the ePIC geometry, for the true and the reconstructed electron. `results/19_q2_electron_acceptance`,
`make_results.sh` section 19; macros `macros/dis/q2_eacc.C` (true e), `macros/dis/q2_reco.C` (reco e); samples
`scripts/gen/q2_samples.sh` (generator `scripts/gen/pythia8_dis_q2.cc` through `gen_dis_q2.sh`).
- Geometry (epic ec774d8 compact files, front faces, evaluated by hand): EcalEndcapN z = -175 cm, r 9-63 cm -> eta
  -3.66 to -1.75; barrel ECal (BIC) z -258.75 to +176.25 cm, r 82.5 cm -> -1.86 to +1.50 (-1.36 to +1.04 at full depth,
  r 142 cm); EcalEndcapP z = 335 cm, r <= 206 cm -> from +1.26; backward silicon disks 3-4 (z -85 / -102 cm, r ~3.5-4.4
  cm) -> about -3.8. Cuts: A |eta_e| < 3.5 (tracker + ECal), B -3.5 < eta_e < 1.3 (backward + barrel ECal). The
  electron's eta in the head-on frame equals the detector eta to ~2e-5 rad (the crossing-angle transformation keeps the
  electron-beam axis).
- Pythia NC DIS defaults (20,000-event check): PhaseSpace:mHatMin = 4 GeV cuts x s > 16 GeV^2 (y < Q2 / 16 GeV^2 at
  9x130), pTHatMinDiverge = 1 GeV cuts Q2 (1 - y) > 1 GeV^2, and Q2Min < pTHatMinDiverge^2 is ignored (Q2Min = 0.1 gave
  Q2 >= 1.001, sigma 483,813 pb). With mHatMin = 0 and pTHatMinDiverge = 0.5 (the lowest allowed): sigma(Q2 > 1) =
  647,930 pb (+34 %). DIS still lacks y > 1 - 0.25 / Q2 (Q2 = 1-3: the empty wedge at eta_e > -2 in q2_eacc panel d).
- Below Q2 = 1: Pythia photoproduction (PDF:lepton2gamma, Photon:Q2max = 1, Photon:Wmin = 5 GeV, SoftQCD:all; central
  diffraction is not implemented for gamma p; MPI pT0Ref = 3 GeV): sigma = 25.69 ub (Q2 from the kinematic minimum),
  14.7 % of the events with Q2 > 0.05 (kept). The photon is treated as real (no fall of sigma(gamma* p) with Q2), so at
  the join photoproduction / DIS = 3.43 in dsigma/dQ2 (q2_eacc_9x130.txt, "Join"); accepted fractions are not affected.
  Proposed, not done: reweight the photoproduction to ALLM97 sigma(gamma* p)(W, Q2) / sigma(gamma p)(W). W > 5 GeV in
  both samples (removes 23.5 % of the DIS events: the resonance region).
- True electron (q2_eacc_9x130.png panels b, c; table in q2_eacc_9x130.txt): |eta_e| < 3.5 keeps 3.6 % of sigma at
  Q2 = 0.05-0.1, 9.5 % at 0.1-0.2, 36 % at 0.2-0.3 and 100 % from 0.3 GeV^2 up (edge Q2 ~ 0.03 E' GeV^2: at Q2 ~ 0.1
  only high-y electrons are inside). Cut B: the same below Q2 = 100, 98.4 % at 100-1000, 31 % at 1000-5000.
- Reconstructed electron (q2_reco_9x130.png, q2_reco_9x130.txt; 50,100 DIS + 50,100 photoproduction events simulated,
  new B0 epic-26.11.0, EICrecon of the nightly 2026-11-27, afterburner). Efficiency for the correct electron against
  true Q2 (panel b; Q2 = 0.2-0.3 / 0.3-0.5 / 0.5-1 / 1-10 / 10-100): track matched to the true e 31 / 58 / 92 / 97 / 94 %
  (the true |eta_e| < 3.5 acceptance is 36 / 100 / 100 % below 1: tracking loses about half the electrons near
  eta = -3.5); EICrecon e (E/p 0.9-1.2) 16 / 37 / 77 / 81-88 / 47 % (barrel loss, step 11); fixed e (E/p 0.9-1.6, step
  11 / web step 13) 17 / 40 / 79 / 88-90 / 85 %. Purity (correct among the picked electrons with |eta_reco| < 3.5,
  cross-section weighted) against reconstructed Q2 (panel c): >= 98.5 % below Q2 = 1; 2-10: EICrecon 99.2 %, fixed
  64.8 %; 10-100: 15.8 / 11.7 %; 100-1000: 1.4 / 1.9 %: hadrons of photoproduction events picked as the electron and
  reconstructed at high Q2 (panel e). This measures the cost of the wide E/p window that the Sullivan sample could not.
  Only photoproduction with true Q2 > 0.05 was simulated (3.79 of 25.7 ub), so the fake rate is underestimated.
- Conclusion: the central detector sees the scattered electron from Q2 ~ 0.2 GeV^2 (fully from 0.3 GeV^2 at the
  generator level), but tracking near eta = -3.5 loses about half of the electrons at Q2 = 0.3-0.5; above
  Q2 ~ 2 GeV^2 the reconstructed-electron sample needs a photoproduction rejection (e.g. E - pz, the E/p window,
  isolation), most of all with the 0.9-1.6 window.

## Software versions per sample (as of 2026-11-30)
Container = eic_xl image used by eic-shell (`nightly` = daily build, deleted from CVMFS after a few days; `XX.YY-stable` = kept).
Generation: Pythia8 (container) or eic_mesonsf_generator v1.0.0 (patched) + scripts/gen/msf_reweight.C (LCG ROOT).
Simulation: ddsim (Geant4 + DD4hep, container) with the epic geometry. Reconstruction: EICrecon with the same geometry.
Old B0 = epic 43f427e, new B0 = epic ec774d8 (= release 26.11.0) throughout; only the build environment changed.

| sample | container | old B0 | new B0 | EICrecon |
|---|---|---|---|---|
| gun, first look (11-02) | nightly ~11-02 | 43f427e (container) | – | a7bab3f (container) |
| gun 100/1000 (11-02/03) | nightly ~11-02 | 43f427e | ec774d8 (local) | main 8b44cae (local, #2901) |
| gun + DIS 1000, 18x275 / 9x130 (11-11..14) | nightly ~11-07/12 | 43f427e (local) | ec774d8 (local) | PR #3116 1ca147b (local) |
| Pythia 9x130 2 x 10 000 (11-25, 11-29) | nightly 2026-11-24 (pinned, deleted) | epic_43f427e_n1124 | epic_ec774d8_n1124 | main 378d6ae (local, #3116 merged) |
| Sullivan 9x130 10 000 (11-30) | nightly 2026-11-27 (snapshot $EIC_DATA/containers) | epic_43f427e_n1127 | epic-26.11.0 (container) | aa1da54 (container) = 378d6ae + 3 calorimetry commits |
| Sullivan 9x130 10 000, afterburner (11-30) | nightly 2026-11-27 (now snapshot .sqfs on EOS) | epic_43f427e_n1127 | epic-26.11.0 | aa1da54; abconv 0.2.1, ddsim without boost |

## Reproducing: environment, builds, productions, analysis (as of 2026-12-09)
This section replaces `notes/claude_commands.md` (folded in on 2026-12-09; the commands as typed from 2026-11-02 to
11-30 stay in git: `git show 1e4dec8:notes/claude_commands.md`). Every production step is a script in
`scripts/`; below is which script made which sample, with which settings. Repository layout, the older samples and the
first pitfalls: `README.md`.

### Environment
- lxplus: `cd ~/private/eic/eic-B0-detector && source scripts/env.sh` sets `EIC_TOP` (~/private/eic: builds, eic-shell
  launcher), `EIC_WORK` (/tmp/$USER/eic_work, where jobs run), `EIC_DATA` (/eos/user/g/gninio/eic), `SIF` (container image)
  and `EIC_ROOT_SETUP` (LCG_107 ROOT for the analysis macros, outside eic-shell).
- Inside eic-shell (ddsim, eicrecon, Pythia8, abconv): `scripts/in_eic_shell.sh <script> VAR=value ...`. EOS is not
  visible there: scripts stage through `$EIC_WORK` and copy to EOS afterwards.
- Container: `SIF=$EIC_DATA/containers/eic_xl_nightly_2026-11-27.sqfs`, a permanent snapshot of the 2026-11-27 nightly
  (CVMFS deletes nightlies after about a week). Made once with
  `mksquashfs /cvmfs/singularity.opensciencegrid.org/.images/9f/28b30659de303f27ed3d968e68bda7fd2c571bd91bb9d1155d775a14a95dd1 out.sqfs -e var/tmp -processors 8 -comp gzip`
  (141 min, 4.7 GB; `apptainer build` failed on /var/tmp). A local build only works in the image it was built in.
- GitHub from lxplus: ed25519 key registered on GitHub, plain `git push`.
- External code in `$EIC_TOP`: `eic_mesonsf_generator` (JLab, tag v1.0.0, with `scripts/gen/eic_mesonsf_generator_v1.0.0.patch`:
  output to ./OUTPUTS, counter of all trials TRIALS_ALL, ln Q2 sampling; apply with `git apply`) and `tagged-Lambda-DIS`
  (github.com/rong-wang-impcas/tagged-Lambda-DIS, commit 908d270: IMParton kaon F2, used by `msf_reweight.C`).

### Builds (`scripts/build/`, into `$EIC_TOP`)
| build | command | used for |
|---|---|---|
| epic_43f427e_n1127 | `build_epic.sh epic_43f427e_n1127 43f427e736223b963d02adefcda44bfa225d577b` (SIF = 11-27 image) | old B0, Sullivan samples |
| (container) | epic-26.11.0 (= ec774d8) and EICrecon aa1da54: `NEW=epic-26.11.0`, `RECO=container` | new B0, reconstruction, Sullivan samples |
| epic_43f427e_n1124, epic_ec774d8_n1124 | `build_epic.sh <dir> <commit>` (ec774d8fa33f02ec24fb5aa867c236af13b1f78a) in the 11-24 image | Pythia 9x130 20k (image deleted: cannot be rerun as is) |
| EICrecon_main_1125 | `build_eicrecon.sh EICrecon_main_1125` (main 378d6ae, with #3116) | Pythia 9x130 20k |
| EICrecon_pr3116, epic_43f427e | `build_eicrecon.sh EICrecon_pr3116 3116`, `build_epic.sh epic_43f427e 43f427e…` | sections 7–10 |

### Productions (EOS folders under `$EIC_DATA`, each with `logs/`)
| folder | what | how |
|---|---|---|
| `lambda_100ev`, `lambda_1000ev`, `lambda_100to275`, `geantino` | Λ / geantino gun (sections 1–8) | `scripts/production/lambda_sample.sh`, `lambda_rereco.sh`, `geantino_sample.sh` (README) |
| `lambda_dis` s301–302, `lambda_dis_9x130` s401–402 | Pythia8 Λ-tagged DIS 18x275 / 9x130, RECO EICrecon_pr3116 | `scripts/production/dis_lambda_sample.sh` (`BEAM=9x130`) |
| `lambda_dis_9x130` s403–442 | Pythia8 9x130, 20 000 events (307 297 generated, σ(Q² > 1) = 482.8 nb, 0.6365 pb⁻¹) | condor, `RECO=EICrecon_main_1125 OLD=epic_43f427e_n1124 NEW=epic_ec774d8_n1124 RTAG=main1125`, queue lines `9x130 <seed> 500 default`; clusters 20204682 (403–422), 20349860 (423–442) |
| `campaign/sidis_9x130` | campaign 26.07.3 SIDIS RECO files | `scripts/production/campaign_fetch.sh <folder> 100 <dest>` (BNL xrootd) |
| `msf_9x130/gen` | Sullivan generation, 10 000 events, σ_filtered = 2.38941 nb (4.185 pb⁻¹) | `scripts/gen/msf_sullivan.sh` (defaults) |
| `msf_9x130` | its simulation + reconstruction | condor, `RECO=container OLD=epic_43f427e_n1127 NEW=epic-26.11.0 RTAG=nightly1127 PREFIX=msf_9x130`, HEPMC per job; cluster 20353352 |
| `msf_9x130_ab/gen` | the same events through the afterburner | `scripts/gen/afterburner.sh OUTDIR=$EIC_DATA/msf_9x130_ab/gen $EIC_DATA/msf_9x130/gen/msf_9x130_s5??.hepmc` (preset ip6_ep_130x9) |
| `msf_9x130_ab` | its simulation + reconstruction | condor as `msf_9x130` with `PREFIX=msf_9x130_ab XBOOST=0`; cluster 20353449 |
| `msf_9x130_xl55/gen`, `msf_9x130_xl55_ab/gen` | Sullivan, filter 5-21 mrad and x_L > 0.55, 111 632 events, sigma_F = 0.808447 nb (138.1 pb^-1), then the afterburner | condor `msf_gen.sub` (20806206: 10 chunks x 2 M raw, WMAX=1), `msf_combine.py`, `afterburner.sh` |
| `msf_9x130_xl55_ab` | its simulation + reconstruction, reconstruction files only | condor as `msf_9x130_ab` with `PREFIX=msf_9x130_xl55_ab KEEP_SIM=0`, seeds 601-824; clusters 20806589 (58 OK) + 20806883 (166 reruns) |
| `msf_9x130_xl55_2/gen`, `msf_9x130_xl55_2_ab/gen` | second Sullivan sample, same filter and wmax, ~700,000 events, then the afterburner | condor `msf_gen.sub` 21170971 (63 chunks, seeds 11-73), pipeline_xl55_2.sh (combine from s825, afterburner) |
| `msf_9x130_xl55_2_ab` | its simulation + reconstruction, both geometries, slimmed (SLIM=1, KEEP_SIM=0) | submitted by pipeline_xl55_2.sh; cluster 21173927, all 1,410 files |
| `msf_9x130_xl55_3/gen`, `msf_9x130_xl55_3_ab/gen` | third Sullivan sample, same filter and wmax, 693,374 events, sigma_F = 0.809165 nb (856.9 pb^-1), then the afterburner | condor `msf_gen.sub` 21426637 (63 chunks, seeds 74-136; chunk 75 lost at the copy to EOS, 62 used), pipeline_xl55_3.sh (combine from s2235, 1,387 files s2235-s3621, afterburner) |
| `msf_9x130_xl55_3_ab` | its simulation + reconstruction, both geometries, slimmed (SLIM=1, KEEP_SIM=0) | submitted by pipeline_xl55_3.sh; cluster 21426641, 1,386 of 1,387 files (new B0 s2288 missing) |
| `msf_9x130_xl55_2_ab`, `msf_9x130_xl55_3_ab` (2026-12-23/24) | the same events again, with the calorimeter collections (ECal clusters, their MC associations, track projections, track-cluster matches; +1.9 kB/event), replacing the files in place | `INPLACE=1 scripts/production/msf_resim_calo.sh <sample>` (SLIM_CALO=1; same afterburned input, container, geometries and EICrecon, and the original Geant4 seed per file and geometry from the simulation logs); clusters 21436483 / 21436484, 2,796 jobs ALL_OK; identical events (scripts/tests/resim_check.C on 22 files: all 297 numeric leaves); batch 3 old s2288 not redone (no new-B0 seed), so it has no calorimeter collections; new logs gzipped in `<sample>/logs_calo` |
| `q2_9x130/gen` | Q2 study (section 19), generator level, no hadronization: Pythia8 9x130 NC DIS (1,000,000 events, Q2 > 1, mHatMin 0, pTHatMinDiverge 0.5, sigma 647,930 pb) and photoproduction (8 x 125,000 kept with Q2 > 0.05 of 6,786,725 generated, sigma 25.69 ub) | `scripts/gen/q2_samples.sh gen` (eic-shell, Pythia 8.316) |
| `q2_9x130/hepmc`, `q2dis_9x130_ab/gen`, `q2photo_9x130_ab/gen` | hadronized, 50,100 events per kind (pilot s700 / s800 + s1001-1100 / s2001-2100): generator trees, afterburned HepMC | `q2_samples.sh pilot`, `q2_samples.sh full` |
| `q2dis_9x130_ab`, `q2photo_9x130_ab` | their simulation + reconstruction, new B0 only, slimmed with the calorimeter collections | condor `dis_lambda.sub`, `RECO=container NEW=epic-26.11.0 RTAG=nightly1127 PREFIX=q2{dis,photo}_9x130_ab XBOOST=0 KEEP_SIM=0 SLIM=1 SLIM_CALO=1 GEOMS=new LOGGZ=1`; pilot clusters 21441970/1, full 21441977/8, 202 jobs ALL_OK; 5.5 s/event, 50-58 kB/event, 4.8 GB |

HTCondor (`scripts/condor/dis_lambda.sub`; one job = gen or HepMC input, sim and reco in both geometries, copy to EOS):
```bash
D=$EIC_DATA/msf_9x130_ab
for s in $(seq 501 520); do printf "9x130 %d 500 %s %s\n" $s $D $D/gen/msf_9x130_ab_s$s.hepmc; done > /tmp/$USER/queue.txt
condor_submit -a RECO=container -a OLD=epic_43f427e_n1127 -a NEW=epic-26.11.0 -a RTAG=nightly1127 -a PREFIX=msf_9x130_ab -a XBOOST=0 \
  -a "queue BEAM,SEED,N,DEST,HEPMC from /tmp/$USER/queue.txt" scripts/condor/dis_lambda.sub
# Pythia instead: queue lines "9x130 <seed> 500 default" and "queue BEAM,SEED,N,DEST from ..." (no HEPMC, PREFIX)
condor_wait -num 20 ~/private/eic/condor_logs/dis.<cluster>.log          # condor_q sometimes returns nothing
grep -l ALL_OK ~/private/eic/condor_logs/*.<cluster>.out | wc -l
```
Smoke test before a production (10 events, both geometries, into /tmp):
`BEAM=9x130 RECO=container OLD=epic_43f427e_n1127 NEW=epic-26.11.0 RTAG=nightly1127 scripts/production/dis_lambda_sample.sh 998 10 /tmp/$USER/smoke`
(add `HEPMC=<file> PREFIX=<name>` for a HepMC input, `XBOOST=0` for afterburner input).

### Sullivan sample production workflow (as used for msf_9x130_xl55, msf_9x130_xl55_2 and msf_9x130_xl55_3)
1. Generation in condor chunks: eic_mesonsf_generator (flat phase space) + msf_reweight.C (Sullivan weight, generator
   filter Lambda 5-21 mrad and x_L > 0.55, unweighting with the fixed wmax = 1), one chunk per job, seeds = chunk numbers:
   `condor_submit -a SAMPLE=<name> -a NRAW=2000000 -a THMIN=5 -a THMAX=21 -a XLMIN=0.55 -a WMAX=1 -a "queue CHUNK from seq <first> <last> |" scripts/condor/msf_gen.sub`
   (2 M raw events per chunk -> ~11,200 kept; ~15 min each).
2. Combine and split into 500-event files (checks equal wmax; sigma_F = sum sigma_F,i N_trials,i / sum N_trials,i):
   `python3 scripts/gen/msf_combine.py $EIC_DATA/<name>/gen/chunks $EIC_DATA/<name>/gen <name> 500 <first file number>`
3. Afterburner (beam effects; abconv in eic-shell, preset ip6_ep_130x9):
   `scripts/gen/afterburner.sh OUTDIR=$EIC_DATA/<name>_ab/gen $EIC_DATA/<name>/gen/<name>_s*.hepmc`
4. Simulation + reconstruction, one condor job per file (both geometries unless GEOMS=new; slimmed output; the
   simulation file stays in the job scratch):
   `condor_submit -a RECO=container -a OLD=epic_43f427e_n1127 -a NEW=epic-26.11.0 -a RTAG=nightly1127 -a PREFIX=<name>_ab -a XBOOST=0 -a KEEP_SIM=0 -a SLIM=1 -a "queue BEAM,SEED,N,DEST,HEPMC from <queue file>" scripts/condor/dis_lambda.sub`
   Steps 2-4 for msf_9x130_xl55_2 and msf_9x130_xl55_3 run automatically after step 1 (~/private/eic/logs/
   pipeline_xl55_2.sh, pipeline_xl55_3.sh, detached; the same script with the sample name and the first file number).
5. Analysis: make_results.sh section 13 (111k) / 14 (111k + second production) / 15 (+ third production) / 17 (the
   fixed reco e on the section-15 sample). The realistic-electron commands of section 13 run only with REAL_E=1 (off by
   default since 2026-12-24; their figures from 2026-12-23 stay in results/13).
6. More collections later (e.g. SLIM_CALO=1): `scripts/production/msf_resim_calo.sh <sample> [first last]` simulates
   the same events again (the Geant4 seeds of the simulation logs, SIMSEED_OLD/NEW); one test job first, compared with
   the original by `scripts/tests/resim_check.C`; INPLACE=1 replaces the files (temporary name, then rename).
Size before submitting: ~0.037 MB per event per geometry slimmed (1.2 MB unslimmed); check `eos quota -m`
(usedlogicalbytes vs maxlogicalbytes = 1 TB). The quota is shared with the non-EIC folders: `du $EIC_DATA` is not the
quota (2026-12-23: 494 GB in $EIC_DATA with 981 GB of 1 TB used).

### Analysis
`scripts/make_results.sh [section ...]` remakes `results/<NN>_*`; each section lists its macro calls with all arguments,
and each macro documents its arguments in its header. Kaon structure function: section 11 (Pythia 9x130: x_L > 0.6,
kinematics, expected precision, electron finding) and 12 (Sullivan with and without the afterburner, S/B combination,
acceptance comparisons). Normalization inputs: Pythia nGen 307 297, 482.8 nb; Sullivan nGen 10 000, 2.38941 nb.

### Fill and plot steps (rule since 2026-12-14; one call form since 2026-12-21)
Every analysis macro is split into a fill step (reads the events, prints, saves all plot inputs to `<outbase>.root`) and
a plot step that only reads that file (~5 s): kaon_sensitivity, kaon_kinematics, electron_id, compare_acc, compare_ab,
ab_acceptance, lambda_dis, b0_angle_mass, lambda_true_kin. All have the same form, a mode as first argument:
`macro("fill", <event files>, <outbase>, ...)` and `macro("plot", <outbase>.root, <outbase>)` (the two-sample macros
compare_acc, compare_ab, ab_acceptance: `("plot", <outbase>.root, "", "", "", <outbase>)`); the header of each macro
lists what each mode creates. make_results.sh calls fill, then plot (the plot printout is appended to `<outbase>.txt`).
To restyle a plot: `root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","<outbase>.root","<outbase>")'`.
Every plot macro calls lb0::SpaceTitles(canvas) before saving (x-axis title offset 1.4 with room at the bottom; the y
titles are as each macro draws them) and saves .png and .pdf.
Every results folder has a `0commands.sh` (first in the listing): the record of the commands of its section, written out one by one with the
files each reads and creates (scripts/write_commands.sh, from `DRY_RUN=1 scripts/make_results.sh NN`; rewritten after
every change of make_results.sh). The .root files are not in git (they sit next to the results on AFS); results made
before 2026-12-14 need one fill run before they can be redrawn.

### Other procedures
- B0 geometry files for section 10 (once): `for c in 43f427e ec774d8; do for f in compact/far_forward/B0_tracker.xml
  src/B0Tracker_geo.cpp; do curl -s -o $EIC_TOP/b0geo/${c}_$(basename $f) https://raw.githubusercontent.com/eic/epic/$c/$f; done; done`.
- Campaign files: BNL xrootd works from lxplus, JLab does not (port 1094 closed):
  `xrdfs root://epicxrd1.sdcc.bnl.gov:1095 ls /eic/EPIC/RECO/26.07.3/epic_craterlake/EXCLUSIVE/MESON_SF_ABCONV/eicMesonSFGen-1.0.0/ep/9x130`.
- Collection IDs of a file: `podio-dump <file>` inside eic-shell (copy the file from EOS to /tmp first).
- Website: master copy `docs/site/kaon_notebook.html` (+ `figs/`), published as the "EIC B0 Notebook" artifact.

### Pitfalls of the kaon work (the earlier ones are in README.md)
- `root -q` exits with the return value of the last macro: scripts check the printout, not root's exit code.
- Do not load `kaon_kinematics.C` and `kaon_sensitivity.C` in the same ROOT session (duplicate names with KaonKin.h).
- `TTree::Draw` with several vector branches gives misaligned entries: use RDataFrame or TTreeReader.
- Newer EICrecon: `InclusiveKinematicsTruth` is an index alias; read `InclusiveKinematicsTruthBare`.
- ddsim `--crossingAngleBoost` also tilts the electron beam: EICrecon kinematics are wrong for such samples;
  compute them in the head-on frame (`macros/kaon/KaonKin.h`) or use the afterburner.
- abconv refuses 9x130 in automatic mode: `--preset=ip6_ep_130x9` (hidden preset, identical to ip6_ep_130x10).
- Never pin `SIF` to a CVMFS nightly path (it disappears after a week): use the snapshot.
- EOS quota is 2 TB, shared with other projects: estimate the output (per 500-event job, both geometries: ~2.6 GB with sim files, ~1.16 GB with `KEEP_SIM=0`; EOS charges ~2x) before submitting. Sullivan simulation files and the point-1 re-simulations were deleted on 2026-12-09 (reconstruction files kept).
- Over ssh, `pkill -f` / `pgrep -f` also match the ssh command itself.
- Pythia NC DIS at EIC energies: the defaults PhaseSpace:mHatMin = 4 GeV and pTHatMinDiverge = 1 GeV remove the low-Q2,
  high-y events (25 % of sigma(Q2 > 1) at 9x130), and a Q2Min below pTHatMinDiverge^2 is ignored. Set mHatMin = 0,
  pTHatMinDiverge = 0.5 (`scripts/gen/pythia8_dis_q2.cc`). `pythia8_dis_lambda.cc` and its samples use the defaults.

## Open points
- Q2 study (section 19, 2026-12-31): ALLM97 reweighting of the photoproduction below Q2 = 1 (removes the step at the
  join); photoproduction with Q2 < 0.05 (not simulated) for the fake-electron rate; the tracking loss near eta = -3.5;
  a photoproduction rejection for the reconstructed electron above Q2 ~ 2. The Pythia Lambda-DIS samples
  (`lambda_dis*`, `pythia8_dis_lambda.cc`) were made with Pythia's default mHatMin / pTHatMinDiverge (missing 25 % of
  sigma(Q2 > 1) at 9x130, all at low Q2 and high y). The Sullivan generator below Q2 ~ 1.7: its CTEQ6.6 tables start at
  Q = 1.3 GeV (no check found in its cteqpdf.c), F2K is the ZEUS parametrization (typ 3, range to be checked), its
  weight is set only for x_Bj > 0.001, and there is no fall-off of the cross section as Q2 -> 0.
- Signal label (step 9): count the correctly paired Lambdas generated outside the true region (5.5-20 mrad,
  x_L > 0.6) as signal (colleague, 2026-12-22): S +14 % (old B0) / +9 % (new), B/S ~0.15 -> ~0.005; needs an option
  in kaon_sensitivity.C and refilled sens_pdfbins_*. Also estimate the migration from x_L < 0.55 (generator filter).
- x_K u_v^K band (step 11): redone with the 0.82 M sample (step 12, MC term = data term); add a flux/t-extrapolation
  systematic; at x_K < ~0.05 compare F2^K (sea included) rather than the valence curves; unfolding at x_K > 0.1.
- Electron ID (step 11, 2026-12-23): fixed reco e done (truth match to the barrel ScFi cluster: barrel 22 % -> 50-68 %
  kept). Next: a realistic barrel variant (our position match of the track projection, CalorimeterTrackProjections, to
  the ScFi clusters; both stored in the 111k files, so no resimulation needed to compare); the split of the remaining
  barrel loss; the ScFi E/p tail (the position-match check points to tracks far from their cluster: radiation?);
  E/p windows: the gain is measured (step 11, section 16) and the chosen 0.9-1.6 is in the band (section 17), 2026-12-24; the cost (wrong picks) needs a sample with the
  hadronic final state, e.g. the Pythia DIS sample lambda_dis_9x130 (keeps the clusters); also to try (user,
  2026-12-24): the ScFi cluster (or EcalEndcapN + ScFi) even when an EICrecon cluster exists, done (step 11: the sum
  helps in the transition for upper edges >= 1.4, ScFi-all changes nothing in the barrel); E/p vs track momentum for the barrel ScFi tail. Batches 2 and 3 have the calorimeter collections since their
  re-simulation of 2026-12-23/24 (not batch 3 old s2288).
  Later (user, 2026-12-23: not now): a clean truth-free version, i.e. the realistic electron ("real" mode: EICrecon
  position matches + its E/p rule) as the base plus the position-matched ScFi cluster where it has none, compared with
  true e; then in kaon_sensitivity.C "real" mode for all negative tracks. Check the matching distance first (front-face
  projection vs cluster ~17 cm deeper in a magnetic field).
- MC statistics at 1 fb^-1: resolved by the 0.82 M sample (step 12, L_MC = 1.01 fb^-1, slimmed output, both
  geometries): MC uncertainty per bin = data uncertainty (before: 111k, 5-22 % MC vs 1.8-8.3 % data).
- **Decision (2026-12-09): the main result is the signal-only precision** (Sullivan: 1/sqrt(S) per bin plus MC
  statistics); Pythia inclusive DIS is shown only as a pessimistic bound (its forward Lambdas partly describe the same
  physics). Real backgrounds still to study: Sigma0 -> Lambda gamma, other exchanges (K*), fragmentation Lambdas.
- Old-B0 acceptance with the afterburner: resolved; the 111k sample gives 47.9 +- 0.3 % with the afterburner vs
  47.4 +- 1.2 % without (step 9): effect < ~2 points.
- Sullivan vs fragmentation Lambdas: separation by x_L / t shape; B = Pythia is an upper bound (double counting).
- Software is now pinned to a snapshot ($EIC_DATA/containers/eic_xl_nightly_2026-11-27.sqfs); never pin to a CVMFS nightly path.
- Why the CKF loses soft π⁻ (rerun with CKF debug output on a few events).
- Realistic B0 seeding: works with #3116 (section 7); follow it until merged.
- The jump of the old-geometry truth-seeded efficiency between EICrecon builds (section 7).
- The +2 MeV mass shift in the old geometry.
- Real events (other tracks, beam background) need vertexing / decay-length cuts.
- A strict Λ acceptance (only Λs whose straight line would enter ≥ 3 B0 stations) and the effect of
  the B0 dipole on the π⁻ coverage.
- Why the new support plates have a slot on the electron side next to the beam pipe (not stated in
  the xml).
- Electron side of the Pythia samples: ddsim `--crossingAngleBoost` tilts the electron beam by 25 mrad (section 12);
  the Sullivan sample was redone with the afterburner (step 8), the Pythia samples not yet.
- Kaon SF: tune the hybrid switch; the Sullivan sample has no hadronic system X (HFS methods untested on signal);
  kaon flux / t-extrapolation; systematics.

## Next studies (planned 2026-11-19, each in its own session, in this repository)
All three build on the forward Λ reconstructed through Λ → p π⁻ in the B0 (`macros/common/LambdaB0.h`,
the DIS production and condor scripts, `make_results.sh`); each gets its own macro folder and
`results/1x_…` section. Start a session with "read notes/SUMMARY.md and start the … study".
1. **Λ polarization** (first: can start from the existing DIS samples). Needs the proton angle in
   the Λ rest frame, i.e. the full p π⁻ reconstruction and its angular acceptance × efficiency.
   Pythia does not polarize the Λ: reweight the decay angle, or use a generator with polarization.
2. **Kaon structure function** — started, see section 12 and results/11_kaon_sf. (Sullivan process, p → Λ K⁺ with the Λ as the forward tag): needs the
   tagged-Λ acceptance and efficiency in a kaon-exchange (TDIS-type) sample, probably a dedicated
   generator (check what ePIC uses).
3. **Kaon EM form factor** (exclusive e p → e′ K⁺ Λ): the same Λ tag plus the exclusive K⁺ and the
   t reconstruction; needs an exclusive generator.
