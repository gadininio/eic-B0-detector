// lambda_daughter_acceptance.C
//
// ACCEPTANCE of the B0 tracker for the Lambda -> p pi- daughters, from the full simulation
// (Lambda decay position, B0 dipole field and material all included).
//
//   acceptance = (daughters whose own simulated B0 hits cover >= 3 layers) / (Lambda -> p pi- decays)
//
// counted for the proton, the pi-, and both daughters of the same Lambda. Only simulated hits
// (Geant4, before digitization) are used: no threshold, no tracking. The tracking efficiency
// for accepted daughters is in ../efficiency/lambda_tracking_efficiency.C, and the product
// (decays with reconstructed daughters) in ../efficiency/lambda_acceptance_x_efficiency.C.
//
// The generated Lambdas are first classified (decayed to p pi-, to n pi0, or other = interacted
// in material / left the world volume); the denominator is the p pi- decays.
//
// Input: ddsim (edm4hep) or EICrecon (edm4eic) files of the Lambda gun; wildcards combine files.
// Output: printout and <outbase>.png: acceptance vs Lambda theta and phi (w.r.t. proton beam),
//   2D map vs Lambda theta_x, theta_y (both daughters), and vs Lambda decay z.
// Usage (from the repository top):
//   root -l -b -q 'macros/acceptance/lambda_daughter_acceptance.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.edm4hep.root","results/03_daughter_acceptance/daughter_acceptance_new")'
// Arguments
//   files       input file(s) (wildcards allowed)
//   outbase     output name without extension
//   minLayers   B0 layers of simulated hits needed for an accepted daughter (default 3)
#include "../common/LambdaB0.h"
#include <cstdio>

void lambda_daughter_acceptance(const char* files = "/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.edm4hep.root",
                                const char* outbase = "daughter_acceptance_new", int minLayers = lb0::kMinLayers)
{
  using namespace lb0;
  TChain* ch = MakeChain(files);
  TTreeReader r(ch);
  MCEvent ev(r);

  FourPanelPlots plots("acc", TString::Format("accepted (#geq%d layers)", minLayers));
  // generated Lambdas and how they ended
  int nL = 0;
  int nPPi = 0;
  int nNPi0 = 0;
  int nOther = 0;
  int nBefore = 0;   // p pi- decays in front of the B0 tracker
  // p pi- decays with accepted proton, pi-, both; and with >= 1 layer
  int nP = 0;
  int nPi = 0;
  int nBoth = 0;
  int nP1 = 0;
  int nPi1 = 0;
  int nBoth1 = 0;

  // ===== Event loop =====
  while (r.Next()) {
    for (auto& L : ev.Lambdas()) {
      ++nL;
      if (L.fate == MCEvent::kNPi0) {
        ++nNPi0;
        continue;
      }
      if (L.fate == MCEvent::kOther) {
        ++nOther;
        continue;
      }
      ++nPPi;
      if (ev.ez[L.idx] < kZFrontB0) {
        ++nBefore;
      }
      int layersP = ev.SimLayers(L.p);
      int layersPi = ev.SimLayers(L.pi);
      bool accP = layersP >= minLayers;
      bool accPi = layersPi >= minLayers;
      nP += accP;
      nPi += accPi;
      nBoth += accP && accPi;
      nP1 += layersP >= 1;
      nPi1 += layersPi >= 1;
      nBoth1 += layersP >= 1 && layersPi >= 1;
      plots.Fill(accP, accPi, BeamFrame(ev.P(L.idx)), ev.ez[L.idx] / 1000);
    }
  }

  // ===== Printout and plots =====
  printf("%s  (%lld events)\n", files, ch->GetEntries());
  printf("generated Lambda: %d   -> p pi-: %d (%.0f%%)   -> n pi0: %d (%.0f%%)   other: %d (%.0f%%)\n",
         nL, nPPi, Pct(nPPi, nL), nNPi0, Pct(nNPi0, nL), nOther, Pct(nOther, nL));
  printf("p pi- decays before the B0 tracker (z < %.0f mm): %d of %d (%.0f%%)\n", kZFrontB0, nBefore, nPPi, Pct(nBefore, nPPi));
  printf("ACCEPTANCE per p pi- decay (>= %d layers):  proton %d (%.1f%%)   pi- %d (%.1f%%)   both %d (%.1f%%)\n",
         minLayers, nP, Pct(nP, nPPi), nPi, Pct(nPi, nPPi), nBoth, Pct(nBoth, nPPi));
  printf("per p pi- decay, >= 1 layer:              proton %d (%.1f%%)   pi- %d (%.1f%%)   both %d (%.1f%%)\n",
         nP1, Pct(nP1, nPPi), nPi1, Pct(nPi1, nPPi), nBoth1, Pct(nBoth1, nPPi));
  printf("both daughters accepted, per generated Lambda: %d of %d (%.1f%%)\n", nBoth, nL, Pct(nBoth, nL));
  plots.Draw(TString(outbase) + ".png");
}
