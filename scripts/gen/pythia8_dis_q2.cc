// pythia8_dis_q2.cc
//
// Pythia8 ep events (head-on, proton along +z, electron along -z) for Q2 distributions with geometric cuts on the
// scattered electron (macros/dis/q2_eacc.C, true electron; macros/dis/q2_reco.C, reconstructed electron). Two modes,
// joined at Q2 = 1 GeV^2 in the analysis:
//   dis    neutral-current DIS (WeakBosonExchange:ff2ff(t:gmZ)), settings as scripts/gen/pythia8_dis_lambda.cc (ePIC NC
//          DIS campaign settings) plus two phase-space cuts opened (2026-12-31): PhaseSpace:mHatMin (default 4 GeV, a
//          cut x s > 16 GeV^2, i.e. y < Q2 / 16 GeV^2 at 9x130) and PhaseSpace:pTHatMinDiverge (default 1 GeV, a cut
//          Q2 (1 - y) > 1 GeV^2); Pythia applies Q2Min only if Q2Min >= pTHatMinDiverge^2.
//   photo  photoproduction: photon flux of the electron (PDF:lepton2gamma, Q2 sampled from the kinematic minimum to
//          Photon:Q2max), photon-proton W > Photon:Wmin, soft QCD processes (SoftQCD:all), MPI pT0Ref = 3 GeV (Pythia's
//          recommendation for photon-hadron). The photon is treated as real: the photon-proton cross section does not
//          fall with Q2, so the normalization near Q2 ~ 1 GeV^2 is only approximate.
//
// Kept events: Q2 > Q2keep (the photo mode keeps a few % of the generated events with Q2keep = 0.05). The cross section of
// the kept events is sigma_pb x kept / nGenerated.
//
// Scattered electron: followed from the beam electron (event record entry 2) through its electron daughters to the final
// state; if that fails, the final-state electron with the largest energy (counted, printed in GEN_SUMMARY).
// Kinematics: Lorentz invariants from the two beam particles of the event record (P proton, k electron) and the
// scattered electron k':  q = k - k',  Q2 = -q^2,  y = (P.q)/(P.k),  x = Q2/(2 P.q),  W2 = (P + q)^2.
// Head-on frame: the 25 mrad crossing-angle transformation (boost + rotation) leaves the electron-beam axis fixed and
// changes the angle of an electron at 60 mrad (eta = -3.5) from it by ~2e-5 rad, so eta here is the eta in the detector.
//
// Usage (normally through scripts/gen/gen_dis_q2.sh, which compiles it inside eic-shell)
//   pythia8_dis_q2 <out.root> <nKept> <seed> [key=value ...]
// Arguments
//   out.root    output file: tree "dis" (one entry per kept event) and the cross section
//   nKept       number of kept events (Q2 > Q2keep)
//   seed        Pythia random seed
//   keys        eE=9, eP=130 (beam energies [GeV]); mode=dis or photo; Q2min=1 (dis: PhaseSpace:Q2Min [GeV^2]);
//               Q2max=1 (photo: Photon:Q2max [GeV^2]); Wmin=5 (photo: Photon:Wmin [GeV]); Q2keep=0 [GeV^2];
//               mHatMin=0, pTdiv=0.5 (dis: PhaseSpace:mHatMin, PhaseSpace:pTHatMinDiverge [GeV]; negative = Pythia's
//               default); hadronize=0 (1: hadronization and decays on, for simulation); hepmc= (HepMC3 output of the
//               kept events; empty = none)
// Output (out.root)
//   tree "dis": Q2, x, y, W2 (from the electron), eE (scattered electron energy [GeV]), thetaE (angle to +z = proton
//     direction [rad]), etaE (pseudorapidity), phiE, traced (1: electron found by following the beam electron)
//   TParameter<double> "sigma_pb" (Pythia's estimate after all events, of everything generated), "nGenerated", "nKept",
//   TNamed "settings"
// Printout
//   Pythia statistics, then  GEN_SUMMARY generated <n> kept <n> sigma <sigma> pb untraced <n>  and GEN_OK.
#include "Pythia8/Pythia.h"
#include "Pythia8Plugins/HepMC3.h"
#include "TFile.h"
#include "TNamed.h"
#include "TParameter.h"
#include "TString.h"
#include "TTree.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
using namespace Pythia8;

namespace {

const int kPdgElectron = 11;
const double kMbToPb = 1e9;

// One event of the output tree
struct DisEvent {
  float Q2;      // from the beams and the scattered electron [GeV^2]
  float x;       // Bjorken x
  float y;       // inelasticity
  float W2;      // hadronic invariant mass squared [GeV^2]
  float eE;      // scattered electron energy [GeV]
  float thetaE;  // scattered electron angle to +z [rad]
  float etaE;    // scattered electron pseudorapidity
  float phiE;    // scattered electron azimuth [rad]
  int traced;    // 1: found by following the beam electron, 0: largest-energy final-state electron
};

// Settings from the key=value arguments, with their defaults
struct Options {
  double eE = 9;
  double eP = 130;
  std::string mode = "dis";
  double q2min = 1;
  double q2max = 1;
  double wmin = 5;
  double q2keep = 0;
  double mHatMin = 0;
  double pTdiv = 0.5;
  int hadronize = 0;
  std::string hepmc;
};

// ===== Arguments =====
// Reads key=value arguments from argv[first] on; false for an unknown key.
bool ReadOptions(int argc, char** argv, int first, Options& o)
{
  for (int i = first; i < argc; ++i) {
    const std::string arg = argv[i];
    const size_t eq = arg.find('=');
    const std::string key = arg.substr(0, eq);
    const std::string value = eq == std::string::npos ? "" : arg.substr(eq + 1);
    if (key == "eE") {
      o.eE = atof(value.c_str());
    } else if (key == "eP") {
      o.eP = atof(value.c_str());
    } else if (key == "mode") {
      o.mode = value;
    } else if (key == "Q2min") {
      o.q2min = atof(value.c_str());
    } else if (key == "Q2max") {
      o.q2max = atof(value.c_str());
    } else if (key == "Wmin") {
      o.wmin = atof(value.c_str());
    } else if (key == "Q2keep") {
      o.q2keep = atof(value.c_str());
    } else if (key == "mHatMin") {
      o.mHatMin = atof(value.c_str());
    } else if (key == "pTdiv") {
      o.pTdiv = atof(value.c_str());
    } else if (key == "hadronize") {
      o.hadronize = atoi(value.c_str());
    } else if (key == "hepmc") {
      o.hepmc = value;
    } else {
      printf("unknown argument %s\n", arg.c_str());
      return false;
    }
  }
  return o.mode == "dis" || o.mode == "photo";
}

// ===== Pythia settings =====
void Configure(Pythia& py, const Options& o, int seed)
{
  // beams: proton (A) along +z, electron (B) along -z, head-on
  py.readString("Beams:frameType = 2");
  py.readString("Beams:idA = 2212");
  py.readString("Beams:idB = 11");
  py.settings.parm("Beams:eA", o.eP);
  py.settings.parm("Beams:eB", o.eE);
  if (o.mode == "dis") {
    // neutral-current DIS
    py.readString("WeakBosonExchange:ff2ff(t:gmZ) = on");
    py.settings.parm("PhaseSpace:Q2Min", o.q2min);
    if (o.mHatMin >= 0) {
      py.settings.parm("PhaseSpace:mHatMin", o.mHatMin);
    }
    if (o.pTdiv >= 0) {
      py.settings.parm("PhaseSpace:pTHatMinDiverge", o.pTdiv);
    }
    py.readString("SpaceShower:dipoleRecoil = on");
    py.readString("SpaceShower:pTmaxMatch = 2");
    py.readString("PDF:lepton = off");
    py.readString("TimeShower:QEDshowerByL = off");
  } else {
    // photoproduction: quasi-real photons from the electron, soft QCD photon-proton interactions
    py.readString("PDF:lepton2gamma = on");
    py.readString("Photon:ProcessType = 0");
    py.settings.parm("Photon:Q2max", o.q2max);
    py.settings.parm("Photon:Wmin", o.wmin);
    py.readString("SoftQCD:all = on");
    py.readString("MultipartonInteractions:pT0Ref = 3.0");
  }
  // particles with c*tau0 > 10 mm are not decayed (Geant4 decays them), as in pythia8_dis_lambda.cc
  py.readString("ParticleDecays:limitTau0 = on");
  py.readString("ParticleDecays:tau0Max = 10");
  if (!o.hadronize) {
    py.readString("HadronLevel:all = off");
  }
  py.readString("Random:setSeed = on");
  py.settings.mode("Random:seed", seed);
  py.readString("Next:numberCount = 0");
}

// ===== Scattered electron =====
// Follows the beam electron (entry 2) through its electron daughters to the final state; -1 if that fails.
int TraceElectron(const Event& event)
{
  int i = 2;
  for (int step = 0; step < 50; ++step) {
    if (event[i].isFinal()) {
      return i;
    }
    int next = -1;
    for (int d : event[i].daughterList()) {
      if (event[d].id() == kPdgElectron) {
        next = d;
        break;
      }
    }
    if (next < 0) {
      return -1;
    }
    i = next;
  }
  return -1;
}

// The final-state electron with the largest energy; -1 if none
int LeadingElectron(const Event& event)
{
  int best = -1;
  for (int i = 0; i < event.size(); ++i) {
    if (!event[i].isFinal() || event[i].id() != kPdgElectron) {
      continue;
    }
    if (best < 0 || event[i].e() > event[best].e()) {
      best = i;
    }
  }
  return best;
}

// ===== Event kinematics =====
// Fills ev from the beams (entries 1 = proton, 2 = electron) and the scattered electron. False if there is none.
bool Kinematics(const Event& event, DisEvent& ev)
{
  int iElectron = TraceElectron(event);
  ev.traced = 1;
  if (iElectron < 0) {
    iElectron = LeadingElectron(event);
    ev.traced = 0;
  }
  if (iElectron < 0) {
    return false;
  }
  const Vec4 P = event[1].p();
  const Vec4 k = event[2].p();
  const Vec4 kOut = event[iElectron].p();
  const Vec4 q = k - kOut;
  const double Q2 = -q.m2Calc();
  const double Pq = P * q;
  ev.Q2 = Q2;
  ev.y = Pq / (P * k);
  ev.x = Q2 / (2 * Pq);
  ev.W2 = (P + q).m2Calc();
  ev.eE = kOut.e();
  ev.thetaE = kOut.theta();
  ev.etaE = kOut.eta();
  ev.phiE = kOut.phi();
  return true;
}

}  // namespace

// ===== Main =====
int main(int argc, char** argv)
{
  if (argc < 4) {
    printf("usage: %s out.root nKept seed [key=value ...]\n", argv[0]);
    return 1;
  }
  const std::string out = argv[1];
  const long nKeep = atol(argv[2]);
  const int seed = atoi(argv[3]);
  Options o;
  if (!ReadOptions(argc, argv, 4, o)) {
    return 1;
  }

  // --- 1. Pythia
  Pythia py;
  Configure(py, o, seed);
  if (!py.init()) {
    return 1;
  }

  // --- 2. Outputs: tree, and HepMC3 if asked for
  TFile file(out.c_str(), "RECREATE");
  TTree tree("dis", "Pythia8 ep, generator level: true kinematics and scattered electron");
  DisEvent ev;
  tree.Branch("Q2", &ev.Q2);
  tree.Branch("x", &ev.x);
  tree.Branch("y", &ev.y);
  tree.Branch("W2", &ev.W2);
  tree.Branch("eE", &ev.eE);
  tree.Branch("thetaE", &ev.thetaE);
  tree.Branch("etaE", &ev.etaE);
  tree.Branch("phiE", &ev.phiE);
  tree.Branch("traced", &ev.traced);
  std::unique_ptr<Pythia8ToHepMC> toHepMC;
  if (!o.hepmc.empty()) {
    toHepMC = std::make_unique<Pythia8ToHepMC>(o.hepmc);
  }

  // --- 3. Generate until nKeep events with Q2 > Q2keep
  long nGenerated = 0;
  long nKept = 0;
  long nNoElectron = 0;
  long nUntraced = 0;
  while (nKept < nKeep) {
    if (!py.next()) {
      continue;
    }
    ++nGenerated;
    if (!Kinematics(py.event, ev)) {
      ++nNoElectron;
      continue;
    }
    if (ev.Q2 <= o.q2keep) {
      continue;
    }
    if (!ev.traced) {
      ++nUntraced;
    }
    tree.Fill();
    if (toHepMC) {
      toHepMC->writeNextEvent(py);
    }
    ++nKept;
  }

  // --- 4. Cross section and settings
  py.stat();
  const double sigmaPb = py.info.sigmaGen() * kMbToPb;
  TParameter<double> sigma("sigma_pb", sigmaPb);
  TParameter<double> generated("nGenerated", nGenerated);
  TParameter<double> kept("nKept", nKept);
  TNamed settings("settings", Form("mode=%s eE=%g eP=%g Q2min=%g Q2max=%g Wmin=%g Q2keep=%g mHatMin=%g pTdiv=%g "
                                   "hadronize=%d seed=%d", o.mode.c_str(), o.eE, o.eP, o.q2min, o.q2max, o.wmin,
                                   o.q2keep, o.mHatMin, o.pTdiv, o.hadronize, seed));
  tree.Write();
  sigma.Write();
  generated.Write();
  kept.Write();
  settings.Write();
  file.Close();

  // summary (GEN_SUMMARY and GEN_OK as in pythia8_dis_lambda.cc)
  printf("GEN_SUMMARY generated %ld kept %ld sigma %.6g pb untraced %ld no-electron %ld\n", nGenerated, nKept, sigmaPb,
         nUntraced, nNoElectron);
  printf("GEN_OK\n");
  return 0;
}
