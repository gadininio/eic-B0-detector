// pythia8_dis_lambda.cc
//
// Pythia8 neutral-current DIS (ep, head-on, proton along +z), keeping only events with a Lambda (pdg 3122, not
// anti-Lambda) at theta < thMax, written as HepMC3.
//
// Settings as in the ePIC NC DIS campaign (ParticleDecays:limitTau0 with 10 mm keeps the Lambda stable, so Geant4
// decays it). The 25 mrad crossing angle is applied later by ddsim (--crossingAngleBoost); no beam divergence /
// vertex spread. B0 = about 5.5-20 mrad.
//
// Usage (normally through scripts/gen/gen_dis_lambda.sh, which compiles it)
//   pythia8_dis_lambda <out.hepmc> <nAccepted> <seed> [eE=18] [eP=275] [Q2min=1] [thMax=25]
// Arguments
//   out.hepmc   output HepMC3 file
//   nAccepted   number of events to keep
//   seed        Pythia random seed
//   eE, eP      electron and proton beam energies [GeV]
//   Q2min       minimum Q2 [GeV^2]
//   thMax       largest Lambda angle to the beam axis for a kept event [mrad]
// Printout
//   Pythia statistics, then  GEN_SUMMARY generated <n> kept <n> (<fraction>) lambdas/event <n> sigma <sigma> mb
//   and GEN_OK.
#include "Pythia8/Pythia.h"
#include "Pythia8Plugins/HepMC3.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace Pythia8;

namespace {

const int kPdgLambda = 3122;

// ===== Pythia settings =====
void Configure(Pythia& py, double eE, double eP, double q2min, int seed) {
  // beams: proton (A) along +z, electron (B), head-on
  py.readString("Beams:frameType = 2");
  py.readString("Beams:idA = 2212");
  py.readString("Beams:idB = 11");
  py.settings.parm("Beams:eA", eP);
  py.settings.parm("Beams:eB", eE);
  // neutral-current DIS
  py.readString("WeakBosonExchange:ff2ff(t:gmZ) = on");
  py.settings.parm("PhaseSpace:Q2Min", q2min);
  py.readString("SpaceShower:dipoleRecoil = on");
  py.readString("SpaceShower:pTmaxMatch = 2");
  py.readString("PDF:lepton = off");
  py.readString("TimeShower:QEDshowerByL = off");
  // particles with c*tau0 > 10 mm (the Lambda) are not decayed
  py.readString("ParticleDecays:limitTau0 = on");
  py.readString("ParticleDecays:tau0Max = 10");
  py.readString("Random:setSeed = on");
  py.settings.mode("Random:seed", seed);
  py.readString("Next:numberCount = 0");
}

// ===== Event selection =====
// True if the event has a final-state Lambda at theta < thMax [rad]. Adds the number of final-state Lambdas
// (any angle) to nLambda.
bool HasForwardLambda(const Event& event, double thMax, long& nLambda) {
  bool found = false;
  for (int i = 0; i < event.size(); ++i) {
    const Particle& p = event[i];
    if (!p.isFinal() || p.id() != kPdgLambda) {
      continue;
    }
    ++nLambda;
    if (p.theta() < thMax) {
      found = true;
    }
  }
  return found;
}

}  // namespace

// ===== Main =====
int main(int argc, char** argv) {
  if (argc < 4) {
    printf("usage: %s out.hepmc nAccepted seed [eE eP Q2min thMax]\n", argv[0]);
    return 1;
  }
  const std::string out = argv[1];
  const long nAccepted = atol(argv[2]);
  const int seed = atoi(argv[3]);
  const double eE = argc > 4 ? atof(argv[4]) : 18;
  const double eP = argc > 5 ? atof(argv[5]) : 275;
  const double q2min = argc > 6 ? atof(argv[6]) : 1;
  const double thMax = (argc > 7 ? atof(argv[7]) : 25) * 1e-3;   // mrad -> rad

  Pythia py;
  Configure(py, eE, eP, q2min, seed);
  if (!py.init()) {
    return 1;
  }

  // generate until nAccepted events with a forward Lambda are written
  Pythia8ToHepMC toHepMC(out);
  long nGenerated = 0;
  long nKept = 0;
  long nLambda = 0;
  while (nKept < nAccepted) {
    if (!py.next()) {
      continue;
    }
    ++nGenerated;
    if (!HasForwardLambda(py.event, thMax, nLambda)) {
      continue;
    }
    toHepMC.writeNextEvent(py);
    ++nKept;
  }

  // summary (GEN_SUMMARY and GEN_OK are read by the production scripts)
  py.stat();
  printf("GEN_SUMMARY generated %ld kept %ld (%.4f) lambdas/event %.4f sigma %.4g mb\n", nGenerated, nKept,
         double(nKept) / nGenerated, double(nLambda) / nGenerated, py.info.sigmaGen());
  printf("GEN_OK\n");
  return 0;
}
