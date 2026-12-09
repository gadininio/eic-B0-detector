// lambda_xl_theta.C
//
// Generated Lambdas (status 1 or 2): x_L vs theta (w.r.t. the proton beam), |t|, pT.
// Beam frame: rotate by +25 mrad about y (crossing angle undone).
//
// Per Lambda, in the beam frame:
//   x_L   = p_z / Ep
//   theta = pT / p [mrad]
//   t     = (P_beam - P_Lambda)^2, P_beam = (0, 0, Ep, sqrt(Ep^2 + m_p^2))
// Printout: a table of Lambdas per x_L bin (rows) and theta bin (<4.5, 4.5-5.5, 5.5-20 = B0, 20-25,
// >25 mrad), then the 10/50/90 % quantiles and maximum of |t|, pT and theta for x_L > 0.6, and of
// |t| and pT for x_L > 0.6 in the B0 (5.5-20 mrad).
//
// Input: ddsim or EICrecon files (MCParticles only), e.g. the campaign MESON_SF files (xrootd) or
// our Lambda-tagged DIS files.
// Output: printout only.
// Usage (from the repository top):
//   root -l -b -q 'macros/exploration/lambda_xl_theta.C("<label>","<files>",130)'
// Arguments
//   label   name printed in the header line
//   files   space-separated list of input files
//   Ep      proton beam energy [GeV]
#include "ROOT/RDataFrame.hxx"
#include "ROOT/RVec.hxx"
#include "TString.h"
#include "TObjArray.h"
#include "TObjString.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

// Print "name n=...: 10% .. 50% .. 90% .. max .." of the values (or "none")
static void PrintQuantiles(std::vector<double> v, const char* name) {
  if (v.empty()) {
    printf("  %s: none\n", name);
    return;
  }
  std::sort(v.begin(), v.end());
  auto quantile = [&](double f) {
    return v[(size_t)(f * (v.size() - 1))];
  };
  printf("  %-28s n=%4zu: 10%% %.3f  50%% %.3f  90%% %.3f  max %.3f\n", name, v.size(), quantile(.1), quantile(.5),
         quantile(.9), v.back());
}

void lambda_xl_theta(const char* label, const char* files, double Ep)
{
  // ===== Read the generated Lambda momenta =====
  std::vector<std::string> fileList;
  TString s(files);
  TObjArray* tokens = s.Tokenize(" ");
  for (auto o : *tokens) {
    fileList.push_back(((TObjString*)o)->GetString().Data());
  }
  ROOT::RDataFrame df("events", fileList);
  auto d = df.Define("sel", "MCParticles.PDG==3122&&(MCParticles.generatorStatus==1||MCParticles.generatorStatus==2)")
             .Define("px", "ROOT::VecOps::RVec<double>(MCParticles.momentum.x[sel])")
             .Define("py", "ROOT::VecOps::RVec<double>(MCParticles.momentum.y[sel])")
             .Define("pz", "ROOT::VecOps::RVec<double>(MCParticles.momentum.z[sel])");
  auto nev = d.Count();
  auto PX = d.Take<ROOT::VecOps::RVec<double>>("px");
  auto PY = d.Take<ROOT::VecOps::RVec<double>>("py");
  auto PZ = d.Take<ROOT::VecOps::RVec<double>>("pz");

  // ===== Constants and bins =====
  const double m = 1.115683;        // Lambda mass [GeV]
  const double mp = 0.938272;       // proton mass [GeV]
  const double c = cos(0.025);      // crossing-angle rotation
  const double sn = sin(0.025);
  double Eb = sqrt(Ep * Ep + mp * mp);   // proton beam energy
  double xe[6] = {0, 0.2, 0.4, 0.6, 0.8, 1.01};   // x_L bin edges
  double te[6] = {0, 4.5, 5.5, 20, 25, 1e9};      // theta bin edges [mrad]
  int H[5][5] = {{0}};   // Lambdas per [x_L bin][theta bin]
  int n = 0;
  // x_L > 0.6: |t|, pT, theta; and x_L > 0.6 in the B0: |t|, pT
  std::vector<double> tH;
  std::vector<double> ptH;
  std::vector<double> tB;
  std::vector<double> ptB;
  std::vector<double> thH;

  // ===== Loop over the Lambdas =====
  for (size_t e = 0; e < PX->size(); e++) {
    for (size_t i = 0; i < (*PX)[e].size(); i++) {
      double px = (*PX)[e][i];
      double py = (*PY)[e][i];
      double pz = (*PZ)[e][i];
      n++;
      // beam frame
      double x = px * c + pz * sn;
      double z = -px * sn + pz * c;
      double p = sqrt(x * x + py * py + z * z);
      double pt = sqrt(x * x + py * py);
      double th = 1000 * pt / p;
      double xl = z / Ep;
      double E = sqrt(p * p + m * m);
      double t = (Eb - E) * (Eb - E) - (x * x + py * py + (Ep - z) * (Ep - z));
      int ix = -1;
      int it = -1;
      for (int k = 0; k < 5; k++) {
        if (xl >= xe[k] && xl < xe[k + 1]) {
          ix = k;
        }
        if (th >= te[k] && th < te[k + 1]) {
          it = k;
        }
      }
      if (ix >= 0 && it >= 0) {
        H[ix][it]++;
      }
      if (xl > 0.6) {
        tH.push_back(-t);
        ptH.push_back(pt);
        thH.push_back(th);
        if (th >= 5.5 && th < 20) {
          tB.push_back(-t);
          ptB.push_back(pt);
        }
      }
    }
  }

  // ===== Printout =====
  printf("\n=== %s: %llu events, %d generated Lambdas (Ep=%g)\n", label, *nev, n, Ep);
  printf("  x_L \\ theta[mrad] |  <4.5 | 4.5-5.5 | 5.5-20 (B0) | 20-25 | >25 | all\n");
  for (int ix = 0; ix < 5; ix++) {
    int rowSum = 0;
    for (int it = 0; it < 5; it++) {
      rowSum += H[ix][it];
    }
    printf("  %.1f-%.1f          | %5d | %7d | %11d | %5d | %4d | %d\n", xe[ix], std::min(xe[ix + 1], 1.0),
           H[ix][0], H[ix][1], H[ix][2], H[ix][3], H[ix][4], rowSum);
  }
  PrintQuantiles(tH, "|t| [GeV2], x_L>0.6");
  PrintQuantiles(ptH, "pT [GeV], x_L>0.6");
  PrintQuantiles(thH, "theta [mrad], x_L>0.6");
  PrintQuantiles(tB, "|t| [GeV2], x_L>0.6 & B0");
  PrintQuantiles(ptB, "pT [GeV], x_L>0.6 & B0");
}
