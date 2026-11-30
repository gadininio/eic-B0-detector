# Kaon structure function with a Λ tag in the ePIC B0 tracker

**Workflow, files, definitions and selections — a self-contained guide**

Status of 2026-11-30 (analysis steps 0–8). Repository `eic-B0-detector` (lxplus `~/private/eic/eic-B0-detector`), section 12 of `notes/claude_summary.md`, results in `results/11_kaon_sf/` (Pythia) and `results/12_kaon_sullivan/` (Sullivan, with and without the afterburner).

This document assumes no prior knowledge of the detector or of the software. Section 1 explains the physics, sections 2–3 the accelerator, the detector and the beam effects, section 4 the event generators, sections 5–6 the processing chain and every file it reads and writes, sections 7–9 every definition and selection, section 10 the results with the most important plots and what they mean, and section 11 what is still missing. A glossary of all terms is at the end (section 12).

---

## 1. The physics question

### 1.1 What is a structure function?

In **deep inelastic scattering (DIS)** a high-energy electron scatters off a hadron (here a proton) by exchanging a virtual photon $\gamma^*$. If the photon carries enough momentum transfer it resolves the quarks and gluons inside the hadron. The probability of the scattering is described by **structure functions**, mainly $F_2(x, Q^2)$, which encode how the hadron's momentum is shared among its quarks. $F_2$ of the proton is measured very precisely; for mesons (pions, kaons) it is almost unknown, because there are no meson targets: mesons live only ~$10^{-8}$ s.

### 1.2 The Sullivan process: a kaon target inside the proton

Quantum mechanically a proton can briefly fluctuate into a baryon plus a meson. One such fluctuation is

$$ p \;\to\; \Lambda + K^{+} $$

(the $\Lambda$ is a neutral strange baryon, the $K^+$ a positive kaon; the kaon is "virtual", i.e. slightly off its mass shell). If the virtual photon of the DIS process hits the kaon instead of the proton, the reaction is

$$ e\,p \;\to\; e'\,\Lambda\,X , $$

where $e'$ is the scattered electron, $\Lambda$ is the leftover baryon that flies on almost along the proton beam, and $X$ is everything produced by the broken-up kaon. This is the **Sullivan process**. Detecting the fast forward $\Lambda$ ("**tagging**") selects events in which the photon most likely struck the kaon; the electron then measures the kaon's structure.

### 1.3 Kinematic variables

Four-momenta: $e$ = beam electron, $e'$ = scattered electron, $P$ = beam proton, $P_\Lambda$ = the $\Lambda$, $q = e - e'$ = the virtual photon.

| Variable | Definition | Meaning |
|---|---|---|
| $Q^2$ | $-q^2$ | virtuality of the photon: the resolution scale (GeV²). $Q^2 > 1$ GeV² is "deep" |
| $y$ | $P\cdot q \,/\, P\cdot e$ | fraction of the electron energy given to the photon (in the proton rest frame), 0–1 |
| $x$ | $Q^2 / (2\,P\cdot q)$ | Bjorken $x$: momentum fraction of the struck quark in the **proton** |
| $s$ | $(e+P)^2 \approx 4E_eE_p$ | squared centre-of-mass energy; $Q^2 = s\,x\,y$ |
| $x_L$ | $p_z(\Lambda)/E_p$ in the beam frame | fraction of the proton beam momentum carried by the $\Lambda$ ("longitudinal momentum fraction") |
| $t$ | $(P - P_\Lambda)^2$ (negative; we quote $\lvert t\rvert$) | four-momentum transferred to the $\Lambda$ = virtuality of the exchanged kaon |
| $x_K$ | $x/(1-x_L)$ | momentum fraction of the struck quark in the **kaon** (the kaon carries $1-x_L$ of the proton momentum) |
| $p_T$ | momentum transverse to the beam | for the $\Lambda$: $p_T \approx \theta\,x_L E_p$ |

### 1.4 Factorization and the kaon flux

In the Sullivan picture the tagged cross section factorizes into "how often the proton contains a kaon" times "DIS on that kaon":

$$ \frac{d^4\sigma}{dx\,dQ^2\,dx_L\,dt} \;=\; f_K(x_L,t)\;\times\;\frac{4\pi\alpha^2}{x\,Q^4}\Bigl(1-y+\frac{y^2}{2}\Bigr)\,F_2^K(x_K,Q^2) $$

Here $f_K(x_L,t)$ is the **kaon flux** (splitting function): the probability density of finding a kaon with momentum fraction $1-x_L$ and virtuality $t$. It is largest at **small $\lvert t\rvert$** (the kaon is closest to being real, "pole dominance") and **high $x_L$**. The model used here (s-channel exponential form factor, cutoff $\Lambda^2 = 1$ GeV²) is

$$ f_K(x_L,t) = \frac{1}{2\pi}\,14.688\;\frac{(1-x_L)\,(-t)}{(m_K^2-t)^2}\;\exp\!\Bigl(-\frac{m_K^2-t}{1-x_L}\Bigr). $$

- $F_2^K(x_K,Q^2)$ is the **kaon structure function**: what we want to measure. Count tagged events in bins of $(x_K, Q^2)$, correct for detector effects, divide by the flux.
- **Measurement region:** high $x_L$ (here $x_L > 0.6$) and small $\lvert t\rvert$, where kaon exchange dominates over other ways of producing a forward $\Lambda$.

### 1.5 Why the $\Lambda$ ends up in the B0 tracker, and why 9x130

The $\Lambda$ angle to the proton beam is $\theta_\Lambda \approx p_T / (x_L E_p)$. In Sullivan events $p_T \approx 0.4$–$1.2$ GeV, so the angle scales like $1/E_p$:

- at **18x275** GeV the high-$x_L$ $\Lambda$s are all below 5.5 mrad (they go to the Roman pots / zero-degree calorimeter, not the B0);
- at **9x130** and **10x100** most are at 5.5–20 mrad, inside the B0 tracker;
- at 5x41 most are at 20–40 mrad.

⇒ **The B0 measurement of the kaon structure function is done at 9x130** (9 GeV electrons on 130 GeV protons). The B0 starts at 5.5 mrad, i.e. $p_T \gtrsim 0.5$ GeV, so the smallest $\lvert t\rvert$ ($\lesssim 0.5$ GeV²) is out of reach and will have to be extrapolated.

### 1.6 How the $\Lambda$ is seen

The $\Lambda$ is neutral and leaves no track. It decays after a mean path $\lambda = (p/m)\,c\tau = p[\text{GeV}]\times7.07$ cm ($c\tau = 7.89$ cm, $m_\Lambda = 1.115683$ GeV), i.e. metres for 50–130 GeV $\Lambda$s. We use the decay $\Lambda \to p\,\pi^-$ (branching ratio 64 %): the proton (positive, carrying most of the momentum) and the $\pi^-$ (negative, soft) are both charged and are tracked; their invariant mass $M(p\pi^-)$ peaks at $m_\Lambda$.

---

## 2. The accelerator and the detector

### 2.1 EIC and ePIC

The **Electron-Ion Collider (EIC)** at Brookhaven collides electrons (5–18 GeV) with protons (41–275 GeV) or ions. A beam configuration is written `EexEp`, e.g. **9x130** = 9 GeV electrons, 130 GeV protons. **ePIC** is its general-purpose detector. Coordinate system: $z$ along the detector axis, the proton beam goes towards $+z$ ("forward", "hadron-going"), the electron beam towards $-z$.

**Crossing angle.** The two beams do not collide head-on but at **25 mrad** in the horizontal plane: the proton beam is tilted by −25 mrad in $x$ relative to the detector axis. Two frames are therefore used in the analysis:

- **beam frame**: momenta rotated by the 25 mrad so that the proton beam is along $+z$ (used for the $\Lambda$ angle and $x_L$; `BeamFrame()` in `LambdaB0.h`);
- **head-on frame**: a Lorentz boost that makes both beams exactly collinear (used for the electron and DIS kinematics; section 8.4).

### 2.2 The far-forward region and the B0 tracker

Particles at very small angles to the proton beam (forward of the main detector) are seen by the **far-forward** detectors, placed along the beamline between the accelerator magnets:

| Detector | Distance from the collision point | Angles (to the proton beam) |
|---|---|---|
| **B0 tracker** | $z \approx 5.8$–$6.9$ m, inside the B0 dipole magnet | **≈ 5.5–20 mrad** |
| Off-momentum detectors, Roman pots | ~22–28 m | < 5 mrad |
| Zero-degree calorimeter (ZDC) | ~35 m | neutrals, < 4 mrad |

The **B0 tracker** is a silicon tracker of **4 stations** (layers) perpendicular to the beam, inside the bore (radius 200 mm) of the **B0 dipole magnet**, whose field bends charged particles so that their momentum can be measured. The proton beam pipe (radius 31 mm) goes through the centre; the electron beam pipe and its focusing quadrupole (Q0EF, outer radius 61 mm) pass alongside, on the side of positive $x$ ($\varphi \approx 0$, "electron side"), which limits the silicon there.

![Interaction region schematic](figs/ir_schematic.svg)

**Figure D1 — the interaction region from above (schematic).** The electron beam (green) runs along the detector axis towards $-z$; the proton beam (orange) crosses it at 25 mrad at the interaction point (IP) and continues towards $+z$, where accelerator magnets later bend it away. The central detector (blue box) measures the scattered electron and most of the hadrons, but only from about 40 mrad outwards. At ≈ 6 m the proton beam passes through the **B0 dipole magnet**, which contains the **B0 tracker** (4 vertical blue lines). The B0 sees charged particles at 5.5–20 mrad around the proton beam (violet cone). A forward $\Lambda$ (dashed black) is neutral and invisible; it decays somewhere along its path into a proton (magenta, keeps most of the momentum, nearly straight) and a soft $\pi^-$ (blue, bent more by the magnet). Both must leave hits in at least 3 of the 4 stations to be reconstructed. Further downstream, the off-momentum detectors and Roman pots catch protons at smaller angles, and the zero-degree calorimeter (ZDC) catches neutral particles that go straight.

![B0 coverage maps](figs/det_b0_coverage.png)

**Figure D2 — what the B0 tracker looks like and what it covers** (`results/10_b0_geometry/b0_coverage_maps_beamline.png`, from the geometry files of both versions). Top row: old B0, bottom row: new B0. The first four panels of each row show the four stations as seen along the proton beam (frame centred on the proton beam, $+x$ = electron side), at their $z$ positions; blue = sensitive silicon, with its area in cm². Drawn on top: the proton beam pipe (orange circle at the centre), the electron beam and its quadrupole Q0EF (green, on the right), the B0 magnet bore (dotted violet), and the 5.5 and 20 mrad circles (dashed) that bound the angular region of interest. The right-hand map shows, for straight lines from the IP, how many stations each direction crosses ($\theta_x$, $\theta_y$ = angles from the proton beam); dark blue = 4 stations. **What it means:** the old B0 is a near-complete disk with only a notch for the quadrupole: 92 % of directions at 5.5–20 mrad cross ≥ 3 stations. The new B0 has half the silicon and **no coverage at all on the electron side** (right half), so only 56 % of directions cross ≥ 3 stations. Since a $\Lambda$ needs *both* daughters, this loss roughly squares; this is why every efficiency of the new B0 below is about half that of the old.

### 2.3 Two B0 geometries: "old" and "new"

The B0 design changed recently (pull request eic/epic#1194). Every result is given for both.

| | **Old B0** (epic commit `43f427e`) | **New B0** (epic `ec774d8` = release 26.11.0) |
|---|---|---|
| Layout | 4 layers of full silicon disks (36 trapezoids of 10°, r = 35–150 mm, shorter on the electron side) | 4 stations of 16 × 16 mm AC-LGAD sensors on staves, both faces of a support plate |
| Sensor thickness | 300 µm | 50 µm (≈ 14 keV deposited per hit, so a 5 keV threshold is needed) |
| Sensitive area per station | 585–605 cm² | 307–335 cm² (~52 %) |
| Straight lines from the collision point at 5.5–20 mrad crossing ≥ 3 stations | 92 % | 56 % |
| … on the electron side ($\varphi = -45°\ldots+45°$) | 70 % | **0 %** (a gap: the sensors stop ~40 mm before the quadrupole, and a slot next to the proton pipe removes the rest) |

The $\Lambda$ needs **both** daughters to be seen, so the loss roughly squares ($0.92^2 \approx 0.85$ vs $0.56^2 \approx 0.31$). The new geometry is the realistic one; the old one serves as a reference for what a fuller coverage gives.

### 2.4 The rest of ePIC used here

- **Central tracker** (silicon + gaseous detectors, solenoid field): reconstructs charged tracks from ~40 mrad outwards — in particular the scattered electron and the charged hadrons of $X$.
- **Electromagnetic calorimeters (ECal)**: measure electron and photon energies; an electron is identified by a track with an ECal cluster whose energy $E$ matches its momentum $p$ ($E/p \approx 1$).
- The hadronic calorimeter (HCal) is **not** used in this analysis' hadronic final state (section 8.4).

### 2.5 Beam effects and the afterburner

Real beams are not perfect lines. Three effects matter here:

- **Crossing angle** (25 mrad, section 2.1), together with **crab cavities** that tilt the bunches so they still overlap fully.
- **Beam divergence:** the particles of a bunch do not all move exactly parallel; each beam particle's direction scatters by a small angle around the nominal one (here 0.18 mrad for the 130 GeV protons, 0.12 / 0.09 mrad horizontal / vertical for the electrons). Since the analysis must assume the *nominal* beam direction, this smears the reconstructed $p_T$ of the $\Lambda$ by ≈ 0.18 mrad × 87 GeV ≈ 16 MeV and hence $\lvert t\rvert$.
- **Vertex spread:** the collision point varies from event to event (bunch lengths 70 mm for protons, 7 mm for electrons ⇒ the vertex $z$ spreads by centimetres).

The ePIC **afterburner** (`abconv`, version 0.2.1, in the eic-shell container) applies all of these to head-on generator events, with parameter sets ("presets") per beam configuration. For 9x130 the preset `ip6_ep_130x9` is used (hidden name, identical to `ip6_ep_130x10`; ion emittance 30 / 2.7 nm, β* 940 / 85 cm). After the afterburner the electron beam is along $-z$ and the proton beam at −25 mrad, exactly as in the official ePIC simulation campaigns, so `ddsim` must then be run **without** `--crossingAngleBoost` (`XBOOST=0`).

Most of our samples were made without the afterburner: head-on generator events plus `ddsim --crossingAngleBoost -0.025`, a pure Lorentz boost that reproduces the crossing angle on the proton side but also tilts the electron beam, and has **no divergence and no vertex spread** (section 5, step 2). The Sullivan sample exists both ways, which shows what the beam effects change (section 10.3).

---

## 3. Software and computing — what the tools are

| Term | What it is |
|---|---|
| **Event generator** | program producing simulated collisions (lists of final-state particles with four-momenta) from a physics model |
| **HepMC3** (`.hepmc`) | standard text file format for generator events |
| **Geant4 / DD4hep / ddsim** | Geant4 tracks particles through matter (energy loss, decays, showers, magnetic fields); DD4hep describes the detector geometry (xml files, here the ePIC `epic` repository, file `epic_craterlake_9x130.xml`); `ddsim` is the command that runs Geant4 on a HepMC3 file with that geometry |
| **edm4hep** (`.edm4hep.root`) | output of the simulation: the generated particles (`MCParticles`) and the simulated detector hits |
| **EICrecon** | ePIC reconstruction software: turns simulated hits into tracks, clusters and particles |
| **edm4eic** (`.edm4eic.root`) | output of EICrecon. ROOT file with a tree `events` and named **collections** (e.g. `ReconstructedChargedParticles`); it also contains `MCParticles`, so truth is available for studies |
| **Truth / MC** | the simulated "true" information. Used only to *label* and to *measure* performance, never to *select* candidates in the final selection |
| **Track, hit** | a hit is a position where a charged particle crossed a sensor; a track is a fitted trajectory through hits, giving the momentum |
| **Seeding, CKF** | track finding starts from a **seed** (initial estimate of the trajectory) and then follows it through the layers with the Combinatorial Kalman Filter (CKF, from the ACTS library) |
| **Truth seeding** | seeds taken from the true particle (EICrecon#2901: `B0TrackerTruthSeeds`, works for daughters of displaced decays). Unrealistic, a reference |
| **Hit seeding** | realistic seeds made from triplets of hits on 3 B0 stations (EICrecon PR #3116). **Used for the kaon analysis** |
| **Threshold** | minimum energy a pixel must collect to make a hit; 5 keV for the B0 (EICrecon#3084) |
| **eic-shell, container** | the ePIC software environment, distributed as a container image (`eic_xl`) on CVMFS; `nightly` images are rebuilt daily and deleted after a few days |
| **lxplus, EOS, HTCondor** | CERN interactive Linux cluster, CERN disk storage (`/eos/user/g/gninio/eic` = `$EIC_DATA`), and the CERN batch system ("condor") |
| **ROOT macro** | C++ analysis code run with ROOT (`root -l -b -q 'macro.C+(args)'`, `+` = compiled) |

---

## 4. The two signal models

### 4.1 Pythia8 Λ-tagged DIS (all results so far)

**Pythia8** is a general-purpose generator. For DIS it lets the photon hit a quark of the proton, described by the ordinary proton parton distributions; the remnant of the proton then hadronizes through **Lund strings**, and sometimes this produces a $\Lambda$ (the remnant diquark plus a popped $s$ quark) moving forward with a large fraction of the beam momentum. There is **no kaon** in this picture.

- **The final state is right.** A Pythia event has what we need to detect: a scattered $e'$, a fast $\Lambda$ at a few mrad decaying to $p\pi^-$ in front of or inside the B0, and a hadronic system $X$. The detector does not care how the $\Lambda$ was produced: the B0 acceptance, the tracking efficiency of the soft $\pi^-$, the mass resolution and the $x_L$, $\lvert t\rvert$ resolutions for a $\Lambda$ of given momentum and angle are the same in both models. All detector studies (steps 1–6 below) are therefore valid on Pythia.
- **The flux and the $t$ dependence are not right.** The $x_L$ and $\lvert t\rvert$ spectra come from string fragmentation and primordial transverse momentum, not from the kaon pole. Example: Pythia B0 $\Lambda$s at $x_L > 0.6$ have mean $\lvert t\rvert \approx 1.4$ GeV², the Sullivan-reweighted sample median $\lvert t\rvert \approx 0.9$ GeV². Rates in the measurement region and the $\lvert t\rvert$ extrapolation cannot be taken from Pythia.
- **There is no $F_2^K$ in Pythia.** $x_K = x/(1-x_L)$ is just a computed number; the cross section does not depend on any kaon structure. A closure test (put an $F_2^K$ in, check the analysis gets it back) is impossible.
- **The rates of step 5 are Pythia rates:** they count fragmentation $\Lambda$s, not kaon exchange. Strictly they are closer to the size of a *background* (non-pole forward-$\Lambda$ production) than of the signal.
- Caveat: in the Sullivan process $X$ comes from a $\gamma^*K$ collision at lower energy, in Pythia from the struck-quark jet plus the remnant, so the hadronic final state (and the hadron-based kinematics, section 8.4) can differ somewhat. What carries over cleanly is the per-$\Lambda$ acceptance × efficiency.

### 4.2 Sullivan sample: `eic_mesonsf_generator` + `msf_reweight.C` (steps 7–8)

- **`eic_mesonsf_generator`** v1.0.0 (github.com/JeffersonLab/eic_mesonsf_generator; the ePIC meson-structure group's fast Monte Carlo, used for the central "MESON_SF" campaigns). It samples **flat phase space**: $\ln Q^2$ uniform (our patch; originally $Q^2$ uniform), $\ln x$ uniform, the $\Lambda$ uniform inside a sphere $\lvert p\rvert \le p_{S,\max}$ in the proton rest frame ($\lvert t\rvert < 2$ GeV²). Its own weight depends only on $x, Q^2$, the output files carry no weight, and $X$ is not hadronized: the final state is $e'$, $\Lambda$ and a fake "$K^+$" with momentum $-q$.
- **`scripts/gen/msf_reweight.C`** (ours) gives each event the Sullivan cross section of section 1.4 (flux × IMParton kaon $F_2^K$, the formula of the tagged-Lambda-DIS generator, Xie et al., Chin. Phys. C 46 (2022) 064107) divided by the generator's sampling density
  $$ \frac{d\sigma}{dQ^2\,d\ln x\,d^3p} = \frac{d^4\sigma}{dx\,dQ^2\,dx_L\,dt}\;x\;\frac{2/E_\text{rest}}{2\pi}, $$
  normalizes $\sigma = V/n_\text{trials}\sum w$ ($V$ = phase-space volume, $n_\text{trials}$ = all generator attempts including rejected ones), keeps only events with the $\Lambda$ at 3–25 mrad, and **unweights** (keeps an event with probability $w/w_\text{max}$), so the output events have the physical Sullivan distributions.
- Result: 10 000 events, $\sigma = 2.389$ nb (Λ at 3–25 mrad; 3.24 nb without the angle filter) ⇒ equivalent luminosity 4.185 pb⁻¹.
- Good for: the signal rate in the B0, the $\lvert t\rvert$ shape, a closure test of the extraction. Not usable for hadron-based kinematics (no real $X$): **with this sample only the electron method is used** (section 8.4).
- Two versions of the same 10 000 generated events: `msf_9x130` (no afterburner, like the Pythia samples) and `msf_9x130_ab` (through the afterburner, section 2.5).
- Why not the central campaign samples: the BNL-hosted files (campaigns 26.03–26.07) were reconstructed before EICrecon#2901, so they have **no B0 tracks** of the $\Lambda$ daughters, and carry no weights; the 2026-11 campaign is only accessible at JLab.

---

## 5. The processing chain

```
 generator ──► .hepmc ──► ddsim (old B0)  ──► EICrecon ──► .edm4eic.root ─┐
                      └─► ddsim (new B0)  ──► EICrecon ──► .edm4eic.root ─┤  (EOS)
                                                                           ▼
 results/11_kaon_sf/*.txt,*.png ◄── analysis macros ◄── scripts/make_results.sh 11
```

| # | Step | Code | Where it runs |
|---|---|---|---|
| 0 | Environment | `scripts/env.sh`, `scripts/in_eic_shell.sh` | lxplus |
| 1a | Generation, Pythia | `scripts/gen/gen_dis_lambda.sh` → `pythia8_dis_lambda.cc` | inside eic-shell |
| 1b | Generation, Sullivan | `eic_mesonsf_generator`, then `scripts/gen/msf_reweight.C` | ROOT (LCG) |
| 1c | Afterburner (optional) | `abconv --preset=ip6_ep_130x9` | inside eic-shell |
| 2 | Simulation | `scripts/sim/ddsim_hepmc.sh` | inside eic-shell |
| 3 | Reconstruction | `scripts/reco/eicrecon.sh` | inside eic-shell |
| 4 | Production (1–3 per seed, both geometries) | `scripts/production/dis_lambda_sample.sh`, `scripts/condor/dis_lambda.sub` + `dis_lambda_job.sh` | lxplus / HTCondor |
| 5 | Λ tag: acceptance, efficiency, mass, $x_L$, $\lvert t\rvert$ | `macros/dis/lambda_dis.C` (+ `macros/common/LambdaB0.h`) | ROOT |
| 6 | DIS kinematics and $x_K$ | `macros/kaon/kaon_kinematics.C` (+ `macros/kaon/KaonKin.h`) | ROOT |
| 7 | Scattered electron without truth | `macros/kaon/electron_id.C` | ROOT |
| 8 | Expected precision of $F_2^K$ | `macros/kaon/kaon_sensitivity.C` | ROOT |
| 8b | Precision with S = Sullivan, B = Pythia | `macros/kaon/sens_combine.py` | python |
| 8c | Λ acceptance, sample A vs sample B (Sullivan vs Pythia; no-AB vs AB) | `macros/kaon/compare_acc.C` | ROOT |
| 8d | Resolutions with nominal vs event beams (no-AB vs AB) | `macros/kaon/compare_ab.C` | ROOT |
| 9 | Rerun all analysis | `scripts/make_results.sh 11` (Pythia), `scripts/make_results.sh 12` (Sullivan) | lxplus (LCG ROOT, outside eic-shell) |

**Step 0 — environment.** `env.sh` sets `EIC_TOP` (`~/private/eic`: software builds), `EIC_WORK` (local scratch, `/tmp/$USER/eic_work`; EOS is not visible inside the container), `EIC_DATA` (EOS), `EIC_REPO`, the container image `SIF` (currently the CVMFS nightly of 2026-11-27; a squashfs snapshot is in `$EIC_DATA/containers/`) and the LCG ROOT setup. Builds: old B0 = local `epic_43f427e_n1124` / `epic_43f427e_n1127`; new B0 = local `epic_ec774d8_n1124` or the container's `epic-26.11.0`; EICrecon = local `EICrecon_pr3116`, `EICrecon_main_1125` (main 378d6ae with #3116 merged), or the container's (aa1da54).

**Step 1a — Pythia.** Neutral-current DIS, $Q^2 > 1$ GeV², head-on beams, ePIC campaign settings; `ParticleDecays:tau0Max = 10` mm keeps the $\Lambda$ stable in Pythia so that Geant4 decays it in the detector. Only events with a $\Lambda$ at $\theta < 25$ mrad are written (about 7 % of events at 18x275). The total number of generated events (needed for the luminosity) is printed in the `GEN_SUMMARY` line.

**Step 1b — Sullivan.** Generator run with $10^{-4} < x < 1$, $1 < Q^2 < 500$ GeV², 130 GeV protons on 9 GeV electrons, 1 M events (9 220 587 attempts, ~2 min); `msf_reweight.C` → 10 000 events = 4.185 pb⁻¹, split in 20 files of 500.

**Step 1c — afterburner (Sullivan only).** `abconv --preset=ip6_ep_130x9` on each of the 20 files: crossing angle, crab cavities, beam divergence and vertex spread (section 2.5).

**Step 2 — simulation.** `ddsim` with `epic_craterlake_9x130.xml`. Without the afterburner: `--crossingAngleBoost -0.025` (`XBOOST`, default). That option is a pure Lorentz boost along $x$: it tilts the proton beam correctly by 25 mrad, but **also the electron beam** (in real ePIC files, made with the afterburner, the electron beam is along $-z$). The proton/$\Lambda$ side is unaffected; the electron side is corrected in the analysis (head-on frame). No beam divergence or vertex spread. With the afterburner: `XBOOST=0` (no boost; the beams are already as in ePIC).

**Step 3 — reconstruction.** `eicrecon` with the same geometry; B0 hit seeding from PR #3116, 5 keV B0 threshold.

**Step 4 — production.** `dis_lambda_sample.sh <SEED> <N>` generates once and then simulates and reconstructs the **same events** in the old and new geometry in parallel, and copies everything to EOS. On HTCondor: one job per seed,
`condor_submit -a "queue BEAM,SEED,N,DEST from (9x130 403 500 default)" scripts/condor/dis_lambda.sub` (optional `-a RECO=… OLD=… NEW=… RTAG=…`; for the Sullivan sample `HEPMC=<file> PREFIX=msf_9x130`, with the afterburner `HEPMC=<abconv output> PREFIX=msf_9x130_ab XBOOST=0`). Full DIS events take ~15 s each in `ddsim`.

**Steps 5–9** are described with their selections in sections 7–9.

---

## 6. Input and output files of every step

`$EIC_DATA` = `/eos/user/g/gninio/eic`. Samples:

| Sample | Folder | File prefix P | Seeds × events | Reconstruction tag (RTAG) |
|---|---|---|---|---|
| Pythia 9x130, first 1000 | `$EIC_DATA/lambda_dis_9x130/` | `dis_lambda_9x130` | 401–402 × 500 | `pr3116` |
| Pythia 9x130, 20 000 | same | same | 403–442 × 500 | `main1125` |
| Sullivan 9x130, 10 000, no afterburner | `$EIC_DATA/msf_9x130/` | `msf_9x130` | 501–520 × 500 | `nightly1127` |
| Sullivan 9x130, 10 000, afterburner (same events) | `$EIC_DATA/msf_9x130_ab/` | `msf_9x130_ab` | 501–520 × 500 | `nightly1127` |

### 6.1 Production (steps 1–4)

| Step | Input | Output |
|---|---|---|
| 1a Pythia | settings only: `N` (kept events), `SEED`, `EE=9 EP=130`, `Q2MIN=1`, `THMAX=25` | `P_sSEED.hepmc` (~2 MB / 500 events); `logs/P_sSEED_gen.log` with `GEN_SUMMARY generated … kept … sigma …` |
| 1b(i) Sullivan generator | CTEQ tables (`cteq-tbls/` linked into the run folder); $x$, $Q^2$ ranges, beam momenta, seed, N | `./OUTPUTS/k_lambda_crossing_…_hepmc.dat` (+ `_lund.dat`, `_pythia.dat`, `.root`); stdout `TRIALS_ALL 9220587 written 1000000`. **Only** `gen/msf_9x130_10000_gen.txt` (that line + run time) is kept; the raw file is not |
| 1b(ii) `msf_reweight.C` | raw `_hepmc.dat`, $n_\text{trials}$, IMParton grids `~/private/eic/tagged-Lambda-DIS/grid_*.dat` | `gen/msf_9x130_10000.hepmc` → `gen/msf_9x130_s501…s520.hepmc`; printout: σ, filtered σ, 4.19 pb⁻¹, $x_L$/$\lvert t\rvert$/angle quantiles |
| 1c Afterburner | `gen/msf_9x130_s5NN.hepmc` | `$EIC_DATA/msf_9x130_ab/gen/msf_9x130_ab_s5NN.hepmc` |
| 2 Simulation | `P_sSEED.hepmc`; geometry xml (old or new) | `P_{old,new}_sSEED.edm4hep.root` (~1.1 GB Pythia, ~0.6 GB Sullivan per 500 events); `logs/…_sim.log` (`SIM_OK`) |
| 3 Reconstruction | `.edm4hep.root`, same geometry, EICrecon build | `P_{old,new}_sSEED.eicrecon<RTAG>.edm4eic.root` (0.5–0.8 GB); `logs/…_reco.log` (`RECO_OK`) |
| 4 Condor | the above | `~/private/eic/condor_logs/dis_9x130_sSEED.<cluster>.{out,err}`, `dis.<cluster>.log` |

### 6.2 Analysis (steps 5–8)

All macros read the `.edm4eic.root` files; `<outbase>.txt` is the printout (captured by `make_results.sh`), the PNGs are written by the macros. `<g>` = `old` or `new`.

| Step | Macro | Inputs | Outputs in `results/11_kaon_sf/` |
|---|---|---|---|
| 5 | `lambda_dis.C` (args `3 2.5 0.6` = min. B0 layers, $p(+)/p(-)$ cut, $x_{L,\min}$) | 1k, 10k (s403–422) or 20k files | `dis_9x130_<g>_xl06{,_10k,_20k}.{txt,png}`, `…_xl_t.png` |
| 6 | `kaon_kinematics.C` | same; last arg `"reco"` for the electron without truth | `kin_9x130_<g>{,_10k,_20k,_20k_recoe}.{txt,png}`, `…_xK.png` |
| 7 | `electron_id.C` | old B0, s403–412 (5000 events) | `electron_id_9x130_old.{txt,png}` |
| 8 | `kaon_sensitivity.C` | files + $n_\text{gen}$ (sum of `GEN_SUMMARY` "generated" from `logs/*_gen.log`) + $\sigma = 482.8$ nb | `sens_9x130_<g>_{10k,20k,20k_recoe}.{txt,png}` |
| — | website | the PNGs | `docs/site/kaon_notebook.html`, `docs/site/figs/` |

Sullivan analysis (`scripts/make_results.sh 12`, outputs in `results/12_kaon_sullivan/`; M = `msf_9x130` files, A = `msf_9x130_ab` files, P = Pythia 20k files; `<e>` = `truth` or `reco` electron):

| Macro | Inputs and arguments | Outputs |
|---|---|---|
| `lambda_dis.C` | M (or A), `3 2.5 0.6` | `dis_msf_9x130_<g>_xl06.*`, `dis_msfab_9x130_<g>_xl06.*` |
| `kaon_kinematics.C` | M | `kin_msf_9x130_<g>.*`, `…_xK.png` |
| `kaon_sensitivity.C` | M (or A): $n_\text{gen}$ = 10000, σ = 2.38941 nb; P: 307297, 482.8 nb; then `10 0.6 0.05 0.95 0.05 0.010 2.5 "<e>" "electron"` | `sens_msf_…`, `sens_msfab_…`, `sens_pythia_9x130_<g>_20k_eme_<e>.{txt,png}` |
| `sens_combine.py` | the Sullivan and Pythia `sens_*.txt` | `combine_9x130_<g>_eme_<e>.{txt,png}` |
| `compare_acc.C` | P vs M, luminosities 0.6365 / 4.185 pb⁻¹; M vs A, 4.185 / 4.185 | `compare_acc_9x130_<g>{,_xsec}.png`, `compare_acc_ab_9x130_<g>{,_xsec}.png`, `.txt` |
| `compare_ab.C` | M vs A | `compare_ab_9x130_<g>.{txt,png}` |

Collections read (all in the edm4eic file): `MCParticles` (PDG code, momentum, vertex, endpoint, parents/daughters, generatorStatus, mass); `B0TrackerHits` (simulated) and `B0TrackerRecHits`; `ReconstructedChargedParticles` (hit seeding) and `ReconstructedTruthSeededChargedParticles` (truth seeding) with their `…Associations` to `MCParticles`; `TrackAssociations`; `ReconstructedParticles` (all reconstructed particles: charge, energy, momentum); `ReconstructedElectrons`; `ScatteredElectronsTruth`; `MCScatteredElectrons`; `InclusiveKinematicsTruth[Bare]`.

---

## 7. Definitions

### 7.1 Particles and frames

| Quantity | Definition |
|---|---|
| Generated particle | an `MCParticles` entry with generatorStatus 1 (stable in the generator, then decayed by Geant4) — or 2 in campaign files, where the generator decays it |
| **Λ → p π⁻ decay** | generated $\Lambda$ (PDG 3122) with exactly two daughters, a proton and a $\pi^-$. A $\Lambda$ that interacts in material also has daughters, but more than two, and does not count |
| **Beam frame** | momenta rotated about $y$ by the 25 mrad crossing angle (`BeamFrame()`), so the proton beam is along $+z$. All $\Lambda$-side angles and $x_L$ are in this frame |
| **Head-on frame** | each event boosted along $x$ by $\beta_x = -p_x/E$ of the sum of the two true beam four-vectors (generatorStatus 4); afterwards both beams are collinear ($\lvert p_x\rvert < 10^{-10}$ GeV), proton along $+z$, electron along $-z$. Used for $e'$ and DIS kinematics |
| **B0-direction Λ** | generated $\Lambda$ at $\theta$ = 5.5–20 mrad from the proton beam (beam frame). An angular proxy for "pointing at the B0"; not checked against the actual sensor layout |
| **High-$x_L$ Λ** | B0-direction $\Lambda$ with $x_L > 0.6$ — the kaon-SF denominator |
| **B0 station (layer)** | B0 hits grouped in $z$: a gap > 50 mm starts a new station (4 stations at $z$ ≈ 5.8–6.9 m) |
| Decay before the B0 | decay vertex at $z < 5.8$ m |

### 7.2 Acceptance, efficiency, yield

| Quantity | Definition |
|---|---|
| **Accepted daughter** | its own simulated `B0TrackerHits` cover **≥ 3 B0 stations** (`kMinLayers = 3`). Full simulation (decay point, dipole field, material), no digitization or tracking |
| **Acceptance A** | N(both daughters accepted) / N(p π⁻ decays) |
| **Reconstructed daughter** | a reconstructed charged particle whose best truth match (highest association weight) is that daughter |
| **Tracking efficiency ε** | N(reconstructed) / N(accepted), per daughter type (p or π⁻) |
| **Fiducial efficiency** | ε measured only on decays with both daughters accepted, so A · ε_both = fiducial A×ε |
| **A×ε** | N(both daughters reconstructed) / N(p π⁻ decays) |
| **Yield Y** | N(both reconstructed) / N(B0-direction Λ) ≈ 0.5 · A×ε (64 % branching ratio, and ~20 % of the $\Lambda$s interact in material instead of decaying) |

### 7.3 Candidates and labels

| Quantity | Definition |
|---|---|
| **Forward track** | reconstructed charged particle at $\theta < 30$ mrad in the beam frame (= a B0 track; the central tracker starts at ~40 mrad) |
| **Λ candidate** | a (+,−) pair of forward tracks, + taken as proton (mass 0.938272 GeV), − as $\pi^-$ (0.139570 GeV), passing the cuts of section 8.2 |
| **Signal / background** | signal: both tracks truth-matched to the daughters of the same $\Lambda \to p\pi^-$. A **label only**, never used to select. S and B counted within ±10 MeV of $m_\Lambda$ |
| **Purity (per bin)** | selected signal reconstructed in the bin whose true value is also in the bin / selected signal reconstructed in the bin |
| **Stability (per bin)** | true-in-bin selected signal that is also reconstructed in the bin / true-in-bin selected signal |

---

## 8. Selections — complete list

### 8.1 Generator level

| Sample | Cuts |
|---|---|
| Pythia | NC DIS, $Q^2 > 1$ GeV²; event kept if it contains a $\Lambda$ (not $\bar\Lambda$) at $\theta < 25$ mrad (head-on generator frame) |
| Sullivan | $10^{-4} < x < 1$, $1 < Q^2 < 500$ GeV², $\lvert t\rvert < 2$ GeV² (generator sphere); after reweighting: $\Lambda$ at 3–25 mrad; unweighting accept/reject with $w/w_\text{max}$ |

### 8.2 Reconstructed Λ candidate (no truth)

1. **Tracks:** hit-seeded tracks (`ReconstructedChargedParticles`), forward: $\theta < 30$ mrad in the beam frame.
2. **Pair:** one positive (proton hypothesis) and one negative ($\pi^-$ hypothesis) track.
3. **Momentum ratio:** $p(+)/p(-) > 2.5$. From two-body decay kinematics the proton carries most of the momentum (true ratio 3.1–14.6), so this removes wrong-sign and random pairs.
4. **$x_L(\text{pair}) > 0.6$**, with $x_L = p_z(p+\pi^-)/E_p$ in the beam frame ($E_p$ = 130 GeV, read from the file name).
5. **Mass window:** $\lvert M(p\pi^-) - m_\Lambda\rvert < 10$ MeV (resolution σ ≈ 6–7 MeV).
6. **One candidate per event:** if several pairs pass, the one closest to $m_\Lambda$.

Reconstructed $\Lambda$ four-momentum = $p + \pi^-$ track momenta; $x_L^\text{reco}$ and $\lvert t\rvert^\text{reco}$ from it.

### 8.3 Scattered electron

| Option | Definition |
|---|---|
| `"truth"` (default) | the reconstructed track EICrecon itself uses for its electron kinematics, `ScatteredElectronsTruth` (truth-matched to the true scattered electron), with the electron mass. Found in 97–98 % of events |
| `"reco"` (no truth, `KaonKin.h PickElectron`) | among `ReconstructedElectrons` (charged particles with an ECal cluster and $0.9 < E/p < 1.2$), negative charge only, the one with the **largest $p_T$** in the head-on frame. Exists in 87–89 % of kaon-SF events and is then the true electron in > 99 %; misses are 1/3 no ECal cluster, 2/3 $E/p > 1.2$ (bremsstrahlung photon in the cluster), mostly at pseudorapidity $\eta$ −2…−1 and < −3 |

### 8.4 DIS kinematics

All in the head-on frame (proton along $+z$, electron along $-z$); $E_e$ = electron beam energy, $E'$ and $\theta$ = energy and polar angle (from $+z$) of the scattered electron. EICrecon's own `InclusiveKinematics*` are **not** used: they assume the afterburner beam directions and are wrong for these samples ($Q^2$ off by ±25 %).

**Hadronic final state (HFS):** all `ReconstructedParticles` (tracks + ECal clusters; no HCal) except the scattered electron;
$\Sigma_h = \sum (E - p_z)$, $p_{T,h} = \lvert\sum \vec p_T\rvert$, hadron angle $\gamma$ with $\tan(\gamma/2) = \Sigma_h/p_{T,h}$.

| Method | $y$ | $Q^2$ |
|---|---|---|
| Electron | $1 - \dfrac{E'(1-\cos\theta)}{2E_e}$ | $2E_eE'(1+\cos\theta)$ |
| Jacquet–Blondel (JB) | $\Sigma_h/(2E_e)$ | $p_{T,h}^2/(1-y)$ |
| Double angle (DA) | $\dfrac{\tan(\gamma/2)}{\tan(\gamma/2)+\tan(\theta/2)}$ | $\dfrac{4E_e^2\cot(\theta/2)}{\tan(\gamma/2)+\tan(\theta/2)}$ |
| Σ | $\dfrac{\Sigma_h}{\Sigma_h + E'(1-\cos\theta)}$ | $\dfrac{E'^2\sin^2\theta}{1-y}$ |
| eΣ | $x$ from Σ | $Q^2$ from the electron |
| **Hybrid (used)** | DA if $y_\text{DA} < 0.05$, else electron | same choice |

In all methods $x = Q^2/(s\,y)$. Reconstructed $x_K = x_\text{hybrid}/(1 - x_L^\text{reco})$.

**True kinematics** (for resolutions and true bins): Lorentz invariants of section 1.3 from the true beams (generatorStatus 4) and the true scattered electron (`MCScatteredElectrons`); identical to `InclusiveKinematicsTruth[Bare]` (checked). Closure: the same formulas on the *generated* final state reproduce the true $x$ (to −6 % at $y < 0.01$, from the neglected proton-mass term).

### 8.5 Event selection, in the order applied (`kaon_sensitivity.C`)

1. True beams (generatorStatus 4) and `MCScatteredElectrons` present (true kinematics available).
2. Scattered electron found (section 8.3).
3. Hybrid kinematics valid; **$y_\text{DA} > 0.01$** and **$y_\text{hybrid} < 0.95$**. (Below $y \approx 0.01$ the hadrons go too far forward to be measured, $x$ is lost; near $y = 1$ the electron is very soft.)
4. $\Lambda$ candidate (section 8.2).
5. $(x_K^\text{reco}, Q^2_\text{reco})$ inside the grid:
   $x_K$ edges $\{0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5\}$ × $Q^2$ edges $\{1, 2, 5, 20, 100\}$ GeV² ($6\times4$ grid, 22 bins populated).

`lambda_dis.C` and `kaon_kinematics.C` use the same $\Lambda$ cuts; `kaon_kinematics.C` reports resolutions for candidates with $y_\text{DA} > 0.01$.

**Default parameters** (all macros): min. B0 stations 3, $x_{L,\min} = 0.6$, $p(+)/p(-) > 2.5$, mass window 10 MeV, hybrid switch $y = 0.05$, $y_\text{min} = 0.01$, $y_\text{max} = 0.95$, luminosity 10 fb⁻¹, hit seeding.

### 8.6 Selection for the Sullivan comparison (steps 7–8)

The Sullivan sample has no real hadronic final state, so the hadron-based methods (DA, hybrid) cannot be used with it. To compare Sullivan and Pythia with **the same selection**, steps 7–8 use (`kaon_sensitivity.C` with method `"electron"`):

1. scattered electron found (`"truth"` or `"reco"`, section 8.3);
2. **electron method** kinematics, **$0.05 < y_e < 0.95$** (the electron method is good only above $y \approx 0.05$, section 10.1);
3. $\Lambda$ candidate exactly as in section 8.2;
4. the same $(x_K, Q^2)$ grid; $x_K = x_e/(1-x_L^\text{reco})$.

**Nominal vs event beams** (`compare_ab.C`). With the afterburner every event has slightly different beams. A real analysis only knows the *nominal* beams, so the reconstruction uses the nominal beams (the average of the beam particles of the whole sample), while the truth uses each event's own beams. The $\lvert t\rvert$ error is split into a **beam part** (true $\Lambda$ with nominal minus event beam) and a **detector part** (reconstructed minus true $\Lambda$, both with the event beam). `compare_acc.C` computes $t$ with the event's beam proton.

---

## 9. Normalization and expected precision (`kaon_sensitivity.C`)

- Luminosity of the simulation: $L_\text{MC} = n_\text{gen}/\sigma$, $n_\text{gen}$ = **all** generated Pythia DIS events (including those rejected by the $\Lambda$ filter), $\sigma(Q^2>1) = 482.8$ nb (Pythia, 9x130). 10k sample: 0.316 pb⁻¹; 20k: 0.636 pb⁻¹.
- Each selected event stands for $L/L_\text{MC}$ events at the target luminosity $L$ = 10 fb⁻¹.
- Per $(x_K, Q^2)$ bin: simulated signal S and background B, expected counts, **statistical precision** $\sqrt{S+B}/S$ (background subtracted, e.g. from mass sidebands), purity, stability, and the simulation's own uncertainty $1/\sqrt{S_\text{MC}}$. The relative statistical uncertainty of $F_2^K$ equals that of the tagged cross section (the flux is a multiplicative factor).
- Not included: unfolding, systematics (flux model, normalization, acceptance), the $x_L$ and $\lvert t\rvert$ dependence (integrated over $x_L > 0.6$ and the B0 $\lvert t\rvert$ range).
- The Sullivan sample has its own normalization from `msf_reweight.C`: $n_\text{gen}$ = 10 000, $\sigma$ = 2.38941 nb ⇒ 4.185 pb⁻¹ (the same for the afterburner version: same events).
- **Signal vs background** (`sens_combine.py`): per bin, S = expected Sullivan events, B = expected Pythia events (all its $\Lambda$s plus its combinatorial background) + Sullivan combinatorial background, both at 10 fb⁻¹ with the selection of section 8.6; precision $\sqrt{S+B}/S$, compared with $1/\sqrt{S}$ (no background). B is a conservative bound: Pythia's high-$x_L$ $\Lambda$s from remnant fragmentation partly describe the same physics as the Sullivan model.
- **Cross-section-normalized distributions** (`compare_acc.C`, `_xsec.png`): each event weighs $1/L$ ($L$ = 0.6365 pb⁻¹ for Pythia 20k = 307 297 / 482.8 nb; 4.185 pb⁻¹ for Sullivan), giving $d\sigma/dX$ in pb per unit of $X$.

---

## 10. Results

All results at 9x130, hit seeding, $x_L > 0.6$. "old / new" = old / new B0 geometry. Figures show the old B0 unless stated; the new B0 versions are in the same folders with `new` in the name.

### 10.1 The steps so far

| Step | Question | Answer |
|---|---|---|
| 0 | Where do high-$x_L$ $\Lambda$s go? | into the B0 at 9x130 / 10x100; not at 18x275 |
| 1 | Can the B0 tag $\Lambda$s at $x_L > 0.6$? (Pythia, 1000 events) | yes, with almost no combinatorial background; $\lvert t\rvert < 0.5$ GeV² is out of reach |
| 2 | DIS kinematics from the electron | $Q^2$ good; $x$ useless at $y < 0.01$, where most high-$x_L$ events are |
| 3 | Hadron-based methods | DA best at low $y$; hybrid (DA below $y = 0.05$, electron above) adopted |
| 4 | 10 000 Pythia events | stable; only ~5 % of the high-$x_L$ $\Lambda$s have $y_\text{DA} > 0.01$ |
| 5 | Expected precision (Pythia) | statistics not limiting |
| — | 20 000 Pythia events | consistent with 10 000 |
| 6 | Electron without truth | 16 % fewer events, same resolution |
| 7 | Sullivan signal model vs Pythia | Sullivan $\Lambda$s sit at smaller angles ⇒ lower acceptance; ~10× less rate than Pythia's forward $\Lambda$s |
| 8 | Sullivan with vs without afterburner | beam divergence adds little to the $\lvert t\rvert$ resolution; electron side unchanged |

### 10.2 Pythia Λ-tagged DIS (steps 1–6)

![Lambda tag, Pythia, old B0](figs/res_pythia_lambda_tag_old.png)

**Figure R1 — tagging the $\Lambda$** (`results/11_kaon_sf/dis_9x130_old_xl06_20k.png`, 20 000 Pythia events, old B0). *Top row, left to right:* (1) momentum of the B0-direction $\Lambda$s with $x_L > 0.6$ (they all have 78–130 GeV, since $p_\Lambda = x_L \times 130$ GeV): all of them (black), those decaying to $p\pi^-$ before the B0 (blue), with both daughters accepted (green), with both reconstructed (red). (2) Acceptance per $p\pi^-$ decay, for the proton, the $\pi^-$ and both. (3) Tracking efficiency of accepted daughters, truth vs hit seeding. (4) A×ε, both daughters reconstructed per $p\pi^-$ decay. *Bottom row:* (5) the same per B0-direction $\Lambda$ (the yield); (6, 7) invariant mass $M(p\pi^-)$ of all forward (+,−) pairs passing $p(+)/p(-) > 2.5$, green = true $\Lambda$ (truth label), grey = background, for truth and hit seeding; (8) the numbers.
**What it means:** of 3017 B0-direction $\Lambda$s only 1349 decay to $p\pi^-$ (64 % branching ratio, and many travel through the B0 without decaying and then interact in material). Of those, 60 % have both daughters in the B0 and 49 % are fully reconstructed with hit seeding. The proton is almost always tracked (99.7 %); the soft $\pi^-$ is the weak point (82 %). The mass peak sits at the $\Lambda$ mass with a width of a few MeV and almost no background, so a simple ±10 MeV window gives a clean tag (S/B ≈ 500/11). Hit seeding (realistic) does as well as truth seeding, even slightly better.

![x_L and t, Pythia, old B0](figs/res_pythia_xl_t_old.png)

**Figure R2 — the $\Lambda$ variables $x_L$ and $\lvert t\rvert$** (`dis_9x130_old_xl06_20k_xl_t.png`). *Top:* true $x_L$ (left) and true $\lvert t\rvert$ (right) of all B0-direction $\Lambda$s (black) and of those with both daughters reconstructed (red). *Bottom:* resolution, reconstructed minus true, for $x_L$ (left) and $\lvert t\rvert$ (right).
**What it means:** the $\lvert t\rvert$ distribution starts at ≈ 0.5 GeV², the B0's inner edge (5.5 mrad ⇒ $p_T \gtrsim 0.5$ GeV): the small-$\lvert t\rvert$ region where kaon exchange dominates is not measured and must be extrapolated. The reconstructed sample is flatter in $x_L$ and favours larger $\lvert t\rvert$ (larger angles are better accepted). Resolutions: $x_L$ ± 0.036, $\lvert t\rvert$ ± 0.1 GeV² (RMS), small compared with the ranges studied. No beam effects in this sample (see 10.4).

![x_K, Pythia, old B0](figs/res_pythia_xK_old.png)

**Figure R3 — reconstructing $x_K$** (`kin_9x130_old_20k_xK.png`). *Top left:* true $x_K$ of events with a B0-direction $\Lambda$ (black), of those with $y > 0.01$ (dotted), with the $\Lambda$ reconstructed (red), and also $y_\text{DA} > 0.01$ (green). *Top middle:* $x_K$ of the selected signal candidates, true and reconstructed with three methods. *Top right:* reconstructed vs true $x_K$ (hybrid); filled = $y_\text{DA} > 0.01$, open = below. *Bottom left:* resolution $x_K^\text{reco}/x_K^\text{true} - 1$ per method, with median [16 %, 84 %]. *Bottom middle:* true $x_K$ vs $Q^2$ of all B0-direction $\Lambda$ events (colour) and of the reconstructed ones (red circles).
**What it means:** most high-$x_L$ events are at very small $y$ ($y < 0.01$: 2039 of 3017), where the hadrons go too far forward and $x$ cannot be reconstructed (open circles scatter far from the diagonal). Requiring $y_\text{DA} > 0.01$ keeps 166 of 462 signal candidates, which then follow the diagonal. The hybrid method has the best core (+0.04 [−0.24, +0.76]) but a long upper tail; the electron method alone is biased low at these small $y$. ⇒ wide $x_K$ bins, unfolding needed. The events are concentrated at $x_K \lesssim 0.15$ and $Q^2 \lesssim 10$ GeV².

![Expected precision, Pythia, old B0](figs/res_pythia_precision_old.png)

**Figure R4 — expected statistical precision** (`sens_9x130_old_20k.png`). *Left:* $\delta F_2^K/F_2^K$ per $(x_K, Q^2)$ bin for 10 fb⁻¹ (filled) and 100 fb⁻¹ (open), colours = $Q^2$ bins. *Right:* the statistical uncertainty of this simulation itself per bin, $1/\sqrt{N_\text{MC}}$.
**What it means:** with the Pythia rates every bin would be measured to better than 1 % statistically at 10 fb⁻¹, so the measurement is not limited by statistics but by systematics and unfolding. The simulation itself is the limiting factor of this study (20–100 % per bin). Caveat: these are Pythia (fragmentation) rates, not kaon-exchange rates; step 7 replaces them by the Sullivan model.

| Pythia, 20 000 events | old B0 | new B0 |
|---|---|---|
| Both daughters accepted, per $p\pi^-$ decay | 60.0 % | 31.8 % |
| A×ε per $p\pi^-$ decay | 49.1 % | 26.1 % |
| Mass ±10 MeV, S / B | 503 / 11 | 301 / 8 |
| $x_L$ reco − true, RMS (10k) | 0.037 | 0.024 |
| $\lvert t\rvert$ reco − true, RMS (10k) | 0.094 GeV² | 0.088 GeV² |
| Candidates with $y_\text{DA} > 0.01$ | 168 | 88 |
| $x_K$ reco/true − 1, hybrid, median [16 %, 84 %] | +0.04 [−0.24, +0.76] | +0.11 [−0.29, +0.55] |
| Selected signal σ, truth / reco electron | 244 / 204 pb | 126 / 105 pb |
| Events at 10 fb⁻¹ (reco electron) | ~2.0 M | ~1.0 M |
| Statistical precision per bin at 10 fb⁻¹ | 0.15–0.8 % | |

### 10.3 Sullivan signal model vs Pythia (step 7)

![Acceptance, Sullivan vs Pythia, new B0](figs/res_sullivan_vs_pythia_acc_new.png)

**Figure R5 — why the Sullivan acceptance is lower** (`results/12_kaon_sullivan/compare_acc_9x130_new.png`, new B0; B0-direction $\Lambda \to p\pi^-$ with $x_L > 0.6$; Pythia black, Sullivan red). Columns: $\Lambda$ angle from the proton beam, $\lvert t\rvert$, momentum, decay $z$. *Row 1:* the distributions, normalized to unit area (shapes only). *Row 2:* acceptance (both daughters accepted) vs each variable. *Row 3:* A×ε vs each variable.
**What it means:** the Sullivan $\Lambda$s are concentrated at small angles (mean 7.1 vs 9.4 mrad; ~60 % at 5.5–8 mrad) and small $\lvert t\rvert$ (0.93 vs 1.31 GeV²), exactly where the B0 acceptance is lowest (new B0: ~0 below 7 mrad, ~0.25 at 7–8, ~0.5 above 9 mrad; old B0: 0.15 at 5.5–6, 0.45–0.6 at 6–8, ~0.7 above). As a function of the angle, the acceptance and A×ε of the two samples **agree within errors**: the B0 sees a given $\Lambda$ equally well in both models. The lower Sullivan totals (A×ε 11.1 vs 26.1 % new, 34.6 vs 49.1 % old) and the apparent differences vs momentum and decay $z$ only reflect the different angle mix. ⇒ The difference is *where the $\Lambda$s are*, not how the detector sees them, and it is physics: kaon exchange prefers small $\lvert t\rvert$, i.e. small angles.

![Cross sections, Sullivan vs Pythia, old B0](figs/res_sullivan_vs_pythia_xsec_old.png)

**Figure R6 — how much of each** (`compare_acc_9x130_old_xsec.png`, old B0). The same variables as R5, now as cross sections $d\sigma/dX$ in pb per unit (log scale). *Top:* all B0-direction $\Lambda \to p\pi^-$ with $x_L > 0.6$; *bottom:* those with both daughters reconstructed.
**What it means:** Pythia produces about 11 times more such $\Lambda$s than the Sullivan model (2120 vs 196 pb), and after reconstruction about 15 times more in the old B0 (1040 vs 68 pb) and 25 times more in the new B0 (561 vs 22 pb), because the Sullivan $\Lambda$s are at the badly covered small angles. Sullivan falls much faster with angle and $\lvert t\rvert$ (the kaon pole). If Pythia's forward $\Lambda$s are a background to kaon exchange, it is a large one; separating them by their $x_L$ and $\lvert t\rvert$ shapes becomes the central issue.

![Combined precision, old B0](figs/res_combined_precision_old.png)

**Figure R7 — expected precision with background** (`combine_9x130_old_eme_truth.png`; old B0, truth electron, electron method $0.05 < y_e < 0.95$, 10 fb⁻¹). Filled markers: $\sqrt{S+B}/S$ with S = Sullivan and B = Pythia; open markers: $1/\sqrt{S}$ (no background). Colours = $Q^2$ bins.
**What it means:** with the Pythia $\Lambda$s counted as background (B/S ≈ 11), the statistical precision becomes ~1.2–3 % in the populated bins (up to 10–17 % in sparse ones), instead of 0.5–2 % without background. Integrated: 0.79 % (old, truth e) to 1.98 % (new, reco e). Still not statistics-limited; but this is an upper bound on the background, since part of Pythia's forward $\Lambda$s describes the same physics.

| Sullivan vs Pythia, old / new B0 | Sullivan | Pythia |
|---|---|---|
| Events with a B0-direction $\Lambda$ ($x_L > 0.6$) | 18 % | 15 % |
| Mean $x_L$; mean $\lvert t\rvert$ | 0.67; 0.93 GeV² | 0.72; 1.32 GeV² |
| Both daughters accepted, per $p\pi^-$ | 44.9 / 15.4 % | 60.0 / 31.8 % |
| Reconstructed, given both accepted | 77.0 / 71.7 % | 81.5 / 81.4 % |
| A×ε per $p\pi^-$ | 34.6 / 11.1 % | 49.1 / 26.1 % |
| $x_L$ resolution (RMS) | 0.034 / 0.026 | 0.037 / 0.024 |
| $\lvert t\rvert$ resolution (RMS) | 0.081 / 0.117 GeV² | 0.094 / 0.088 GeV² |
| Mass ±10 MeV, S / B | 228 / 1, 85 / 0 | 503 / 11, 301 / 8 |
| σ of B0-direction $\Lambda \to p\pi^-$ ($x_L > 0.6$), all / reconstructed | 196 / 68 pb (old), 197 / 22 pb (new) | 2119 / 1042 pb, 2152 / 561 pb |
| Selected, electron method, truth e (σ) | 30.6 / 12.2 pb | 248 / 132 pb |
| B/S (truth e / reco e) | old 10.7 / 11.6, new 13.2 / 17.8 | |
| Integrated precision $\sqrt{S+B}/S$ at 10 fb⁻¹ (truth / reco e) | old 0.79 / 0.93 %, new 1.36 / 1.98 % | ($1/\sqrt{S}$: 0.23–0.46 %) |

Also: with the Sullivan sample the electron method gives $x_K$ −0.13 [−0.90, +0.15] (old); 50 of the 128 selected Sullivan events (old, truth e) fall outside the grid ($x_K < 0.005$ or $Q^2 > 100$ GeV²), because the Sullivan events extend to much higher $Q^2$ than Pythia's.

### 10.4 Sullivan with vs without the afterburner (step 8)

![Resolutions with and without afterburner, old B0](figs/res_ab_resolution_old.png)

**Figure R8 — what the beam effects do to the resolutions** (`compare_ab_9x130_old.png`, old B0; no afterburner black, afterburner red; legends give the central 68 % interval). Reconstruction with the *nominal* beams, truth with each event's beams (section 8.6). *Top:* $\lvert t\rvert$ error — total (left), beam part only (middle), detector part only (right). *Bottom:* $x_L$ error, and $x$ and $x_K$ from the electron method (relative errors, all events).
**What it means:** without the afterburner the beam part is exactly zero (every event has the same beams). With the afterburner the beam divergence alone gives a $\lvert t\rvert$ error of about ±0.03 GeV² (0.18 mrad × ~87 GeV ⇒ $\delta p_T$ ≈ 16 MeV). Added to the detector part (≈ −0.05 … +0.08 GeV²), the total $\lvert t\rvert$ resolution barely changes in the old B0 ([−0.052, +0.084] → [−0.056, +0.086] GeV²) and widens on the low side in the new B0 ([−0.026, +0.046] → [−0.054, +0.048]). $x_L$, $x$ and $x_K$ are unchanged: the electron divergence (~0.1 mrad) is negligible. The wide low tail of $x$ in these panels is the electron method at low $y$ (all events, no $y$ cut), the same with or without afterburner. ⇒ At the present tracking resolution the $\lvert t\rvert$ measurement is detector-limited; beam effects are a small addition.

![Acceptance with and without afterburner, old B0](figs/res_ab_acceptance_old.png)

**Figure R9 — acceptance with and without the afterburner** (`compare_acc_ab_9x130_old.png`, old B0; same layout as R5, no afterburner black, afterburner red).
**What it means:** the $\Lambda$ distributions are identical (same generated events). In the old B0 the acceptance with the afterburner is higher at the smallest angles (5.5–8 mrad, where the acceptance edge is steep): both accepted 44.9 → 52.3 %, A×ε 34.6 → 40.7 % (reconstructed σ 67.9 → 81.5 pb). This ~3σ difference is **not understood**: the crossing geometry relative to the proton beam is the same, and the vertex spread (~mm in $x$) seems too small to matter. In the new B0 the two agree (15.4 → 13.8 %, A×ε 11.1 → 10.3 %). An event-by-event comparison (the events are the same) is the obvious next check.

| Sullivan, old / new B0 | no afterburner | afterburner |
|---|---|---|
| $\lvert t\rvert$ error, beam part (68 %) | 0 | [−0.027, +0.032] / [−0.032, +0.036] GeV² |
| $\lvert t\rvert$ error, total (68 %) | [−0.052, +0.084] / [−0.026, +0.046] GeV² | [−0.056, +0.086] / [−0.054, +0.048] GeV² |
| $x_L$ error (68 %, old) | [−0.033, +0.037] | [−0.034, +0.035] |
| $x$, $Q^2$ (electron method) | | unchanged |
| Both daughters accepted, per $p\pi^-$ | 44.9 / 15.4 % | 52.3 / 13.8 % |
| A×ε per $p\pi^-$ | 34.6 / 11.1 % | 40.7 / 10.3 % |
| Selected events, electron method, truth e | 128 / 51 | 129 / 41 |

### 10.5 Conclusions

- The B0 can tag high-$x_L$ $\Lambda$s at 9x130 with almost no combinatorial background. The new (realistic) geometry has about half the acceptance of the old one because of the electron-side gap; for the Sullivan $\Lambda$s, which sit at the smallest angles, it is a third.
- $x$ can only be measured for $y \gtrsim 0.01$ (DA method); this keeps ~5 % of the high-$x_L$ Pythia $\Lambda$s. $x_K$ resolution: core ±20–30 %, long upper tail ⇒ wide bins and unfolding.
- The Sullivan signal is ~10× smaller than Pythia's forward-$\Lambda$ production in the same region and concentrated at small $\lvert t\rvert$ / small angles. Even with all Pythia $\Lambda$s as background the statistical precision is ~1–3 % per bin at 10 fb⁻¹: the measurement is limited by systematics — separating kaon exchange from fragmentation, the kaon flux model, the $\lvert t\rvert$ extrapolation below 0.5 GeV², normalization, acceptance — and by unfolding.
- Beam effects (afterburner) add ≈ ±0.03 GeV² to the $\lvert t\rvert$ resolution, small compared with the detector part; the electron side is unaffected. An unexplained acceptance increase with the afterburner in the old B0 remains to be checked.

---

## 11. Status, open items and gaps

- **Afterburner acceptance puzzle (old B0):** +7 points in both-accepted at 5.5–8 mrad with the afterburner, not understood; check event by event.
- **Hadronic final state for the signal model:** the Sullivan sample has no real $X$ (only a fake $K^+$), so the hadron-based methods (DA, hybrid), needed at low $y$, cannot be tested on signal. Needs a hadronized $X$ (e.g. from Pythia) or another generator.
- **Signal vs fragmentation background:** the central issue now; use the different $x_L$ and $\lvert t\rvert$ shapes.
- **No $F_2^K$ extraction yet:** flux division, unfolding and the $t$ extrapolation are not implemented.
- The Pythia samples are still without the afterburner (electron side corrected by the head-on boost).
- Tune the hybrid switch point ($y = 0.05$); study the DA bias.
- The generator commands and raw output of step 1b(i) were not recorded / kept (only the `TRIALS_ALL` summary).
- Detector open points inherited from the $\Lambda$ study: why the CKF loses soft $\pi^-$; the +2 MeV mass shift in the old geometry; real events need vertexing / decay-length cuts against beam background.

---

## 12. Glossary

| Term | Meaning |
|---|---|
| A×ε | acceptance × efficiency (section 7.2) |
| AC-LGAD | AC-coupled low-gain avalanche diode: the thin (50 µm) fast silicon sensors of the new B0 |
| Afterburner (abconv) | ePIC tool applying crossing angle, crab cavities, beam divergence and vertex spread to generator events (section 2.5) |
| Beam divergence | spread of the beam particles' directions around the nominal beam direction |
| Nominal beam | the design beam four-vector (here: the sample average), all a real analysis can use |
| B0 | the B0 dipole magnet ~6 m downstream, and the silicon tracker inside it (section 2.2) |
| Beam frame / head-on frame | section 7.1 |
| CKF | Combinatorial Kalman Filter track finding (ACTS) |
| Crossing angle | 25 mrad angle between the beams at ePIC |
| DA, JB, Σ, eΣ, hybrid | DIS kinematics methods (section 8.4) |
| DIS | deep inelastic scattering |
| $E/p$ | calorimeter energy over track momentum; ≈ 1 for electrons |
| edm4hep / edm4eic | simulation / reconstruction output formats (section 3) |
| EICrecon PRs | #2901 B0 truth seeds for displaced vertices; #3116 B0 hit seeding; #3084 5 keV B0 threshold |
| $\eta$ | pseudorapidity $-\ln\tan(\theta/2)$; negative = electron-going direction |
| Flux $f_K$ | probability of a kaon in the proton (section 1.4) |
| HFS | hadronic final state |
| IMParton | a global fit of meson parton distributions, used for the input $F_2^K$ |
| mrad | milliradian; 10 mrad ≈ 0.57° |
| Old / new B0 | epic `43f427e` / `ec774d8` (section 2.3) |
| Pole dominance | kaon exchange dominates when the kaon is nearly on shell (small $\lvert t\rvert$) |
| Purity, stability | bin-migration measures (section 7.3) |
| RTAG | tag in the reconstructed file name giving the EICrecon build (section 6) |
| Seed (random) | random-number seed of a production job; also the file suffix `_sSEED` |
| Seeding (tracking) | initial track estimate (section 3) |
| Sullivan process | $ep \to e'\Lambda X$ via kaon exchange (section 1.2) |
| Tag | the detected forward $\Lambda$ that identifies kaon exchange |
| Vertex spread | event-to-event variation of the collision point, from the bunch lengths |
| XBOOST | `ddsim_hepmc.sh` option: the crossing-angle boost applied by ddsim (−0.025 default, 0 for afterburner input) |
| Unweighting | turning weighted events into events with physical frequencies by accept/reject |
| $x$, $Q^2$, $y$, $s$, $x_L$, $t$, $x_K$ | section 1.3 |

---

## 13. Reproduce

```bash
ssh lxplus
cd ~/private/eic/eic-B0-detector
source scripts/env.sh
# one sample (generation + both geometries), here Pythia seed 443 with 500 events, on HTCondor:
condor_submit -a "queue BEAM,SEED,N,DEST from (9x130 443 500 default)" scripts/condor/dis_lambda.sub
# Sullivan file instead of Pythia:
condor_submit -a HEPMC=$EIC_DATA/msf_9x130/gen/msf_9x130_s501.hepmc -a PREFIX=msf_9x130 \
    -a RECO=container -a OLD=epic_43f427e_n1127 -a NEW=epic-26.11.0 -a RTAG=nightly1127 \
    -a "queue BEAM,SEED,N,DEST from (9x130 501 500 /eos/user/g/gninio/eic/msf_9x130)" scripts/condor/dis_lambda.sub
# all kaon-SF results (Pythia: 11, Sullivan with/without afterburner: 12):
bash scripts/make_results.sh 11 12
# one macro by hand:
source $EIC_ROOT_SETUP
root -l -b -q 'macros/kaon/kaon_kinematics.C+("<files>","results/11_kaon_sf/kin_test",0.6,2.5,0.010,0.05,0.01,"reco")'
```
