// kaon_band_diagnostics.C
//
// Why the projected x_K band of kaon_pdf_band.C is wider with the reconstructed electron, and why it stops at
// x_K ~ 0.6: electron identification and x_K migration, with exactly the selection of the band (kaon_sensitivity.C with
// the electron method, 0.05 < y_e < 0.95, Lambda candidate, x_L > 0.6, the band's x_K bins, Q2 1-500 GeV2).
//
// (a) Electron identification. For every event with a true B0-direction Lambda -> p pi- in the signal region (5.5-20
//   mrad, true x_L > xLMin; "signal events") the truth-matched scattered-electron track (ScatteredElectronsTruth, as
//   "true e" in the band) is followed into ReconstructedParticles (matched by momentum) and put in one category:
//     no track           no truth-matched track (or not found in ReconstructedParticles)
//     no cluster         the particle has no ECal cluster
//     E/p < 0.9, > 1.2   E = energy of its first cluster (EcalEndcapN, EcalBarrel or EcalEndcapP clusters; the
//                        _ReconstructedParticles_clusters link, collection from its podio collection ID), p = |track|
//     not in ID          E/p in 0.9-1.2 but not in ReconstructedElectrons (should be ~0: consistency check)
//     ID, not chosen     in ReconstructedElectrons, but PickElectron (KaonKin.h) chose another candidate
//     chosen             PickElectron chose it: the event has "reco e" = "true e"
//   as a function of the true x_K, the true Q2 and the true electron eta (head-on frame, electron beam along -z); and for
//   the band-selected signal events with the true e (reconstructed x_K and Q2 of the band). Also the true electron eta
//   and energy, and the E/p of the true electron's particle in eta slices.
// (b) x_K migration of the selected signal (both tracks from one Lambda in the signal region): matrix of true x_K bin
//   (true x from the beams and MCScatteredElectrons, true x_L of that Lambda, true Q2 in 1-500) x reconstructed x_K bin,
//   with the true and with the reconstructed electron (column sums = S_MC of the band's sens_pdfbins printouts:
//   closure); with the true electron, per true x_K bin, the two factors of x_K(reco) / x_K(true):
//   x(reco) / x(true) and (1 - x_L,true) / (1 - x_L,reco); and x_L,reco - x_L,true vs x_L,true.
// (c) y of the selected signal (added 2026-12-23: is the migration to low x_K made of events at small true y that pass
//   the y_e > yMin cut?), with the true and with the reconstructed electron: y_e vs true y; x(reco)/x(true) vs true y;
//   Q2 (reco) vs Q2 (true); the fraction with true y < 0.05 per reconstructed and per true x_K bin; and the band's
//   simulated signal and stability with tighter y_e cuts (0.1, 0.2). (The DA and Sigma methods need the hadronic final
//   state, which the Sullivan sample does not have: the band uses the electron method.)
// (d) "fixed reco e" (added 2026-12-23): the band-selected events with the true e, kept with EICrecon's reco e and
//   with a fixed reco e. The fix: when EICrecon attached no cluster to the true e track and chose no electron in the
//   event, the track gets its largest barrel ScFi cluster (EcalBarrelScFiClusters of the same MC particle, through
//   EcalBarrelScFiClusterAssociations: EICrecon's MatchClusters rule on the ScFi clusters instead of the merged
//   EcalBarrelClusters; em::ScFiTruth of ElectronMatch.h) and is kept if its E/p is in a window: A = EICrecon's 0.9-1.2;
//   B = 0.9-1.2 times the peak of the ScFi E/p of these tracks in the barrel (-1.5 < eta < -0.5; most populated 0.06
//   bin in 0.5-2, refined by the mean within +-0.15); C = 0.9-2 (wide: how much is lost to the E/p tail). The tables
//   (d1), (d2) are printed by the plot step (the windows need the filled histograms).
//   "Realistic fix" (added 2026-12-23): the same, but the ScFi cluster is the one nearest in (eta, phi) to the track's
//   projection on the barrel ECal front face (CalorimeterTrackProjections), within dR < 0.5, with no truth
//   (em::ScFiPosition); window B from its own barrel peak. Table (d3): how often the position-matched cluster is the
//   truth one. Per reconstructed x_K bin and
//   per true-electron eta slice. Needs the calorimeter collections (the 111k sample; batches 2 and 3 are slimmed).
// The selection functions (BestLambdaPair, InTrueRegion, FindBin) are copies of those of kaon_sensitivity.C.
//
// Two steps (mode):
//   fill: reads the events once, prints the tables and saves every histogram of the figures to <output>.root;
//   plot: draws the figures from that .root file only (seconds).
// Creates
//   fill: <output>.root (and the printout, on the screen; saved as <output>.txt by the command line below)
//   plot: <output>_eid.png/.pdf (electron identification), <output>_mig.png/.pdf (x_K migration), <output>_y.png/.pdf
//         (y of the selected signal) and <output>_fix.png/.pdf (reco e vs fixed reco e; bottom row: realistic fix)
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/kaon_band_diagnostics.C+("fill","<files>","<outbase>")' > <outbase>.txt
//   root -l -b -q 'macros/kaon/kaon_band_diagnostics.C+("plot","<outbase>.root","<outbase>")'
// Arguments
//   mode               "fill" or "plot"
//   input              fill: comma-separated list of EICrecon output files or patterns (9x130 from the names);
//                      plot: the .root file of the fill
//   output             output name without extension
//   (fill only) xLMin, yMin, yMax, mWin, minRatio: as kaon_sensitivity.C (0.6, 0.05, 0.95, 0.010 GeV, 2.5)
// Do not load in the same ROOT session as kaon_sensitivity.C or kaon_kinematics.C.
#include "../common/LambdaB0.h"
#include "ElectronMatch.h"
#include "KaonKin.h"
#include "SampleTitle.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TGraph.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TLine.h"
#include "TNamed.h"
#include "TObjString.h"
#include "TParameter.h"
#include "TStyle.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {

// ===== Bins and categories =====
const std::vector<double> kXKEdges = {0.001, 0.002, 0.004, 0.01, 0.02, 0.04, 0.1, 0.2, 0.4, 1};   // the band's
const double kQ2Min = 1;     // GeV2
const double kQ2Max = 500;   // GeV2
const int kNX = 9;           // x_K bins; index kNX = outside the bins (migration matrices)
const double kEpMin = 0.9;   // electron ID window (EICrecon ReconstructedElectrons)
const double kEpMax = 1.2;
const double kYLeak = 0.05;                     // "small true y": below the band's y_e cut
const int kNYCut = 2;
const double kYCuts[kNYCut] = {0.1, 0.2};       // tighter y_e cuts tried on the band selection
const double kFixEpMax = 3;                     // E/p range of the fixed reco e histograms
const double kFixWideMax = 2;                   // upper edge of the wide window C of the fixed reco e
const double kFixDRMax = 0.5;                   // realistic fix: track projection - ScFi cluster dR(eta, phi) cut
// realistic fix, per recoverable track: categories of the match (histogram fixPosCat, y bins)
enum EPosCat { kPosRecoverable, kPosTruthCl, kPosProjection, kPosMatched, kPosSame, kNPosCat };

// podio collection IDs (MurmurHash3 x86_32 of the collection name; ReconstructedChargedParticles = 0x538857ff as in
// KaonKin.h) of the ECal cluster collections linked from ReconstructedParticles
const unsigned int kColEcalN = 2005297276u;   // EcalEndcapNClusters
const unsigned int kColEcalB = 2985794360u;   // EcalBarrelClusters
const unsigned int kColEcalP = 2822405817u;   // EcalEndcapPClusters

// electron categories (see the header)
enum ECat { kNoTrack, kNoCluster, kEpLow, kEpHigh, kNotInId, kIdNotChosen, kChosen, kNCat };
const char* kCatName[kNCat] = {"no track", "no cluster", "E/p < 0.9", "E/p > 1.2", "not in ID", "ID, not chosen", "chosen"};
const int kCatColor[kNCat] = {kGray + 2, kRed + 1, kOrange + 1, kMagenta + 1, kCyan + 2, kGreen + 2, kBlue + 1};

// event samples and variables of the category histograms
enum ESample { kSignal, kSelected, kNSample };   // signal events; band-selected signal with the true e
enum EVar { kVarXK, kVarQ2, kVarEta, kNVar };
const char* kSampleName[kNSample] = {"sig", "sel"};
const char* kHistPrefix[kNVar] = {"catXK", "catQ2", "catEta"};

// eta slices of the true electron (head-on frame)
const int kNSlice = 4;
const double kSliceEdges[kNSlice + 1] = {-4.0, -2.0, -1.5, -0.5, 1.3};
const char* kSliceName[kNSlice] = {"-4.0 < eta < -2.0", "-2.0 < eta < -1.5", "-1.5 < eta < -0.5", "-0.5 < eta < 1.3"};

// ===== Selection (copies of kaon_sensitivity.C) =====
// index of the bin of v between the edges, -1 outside
int FindBin(const std::vector<double>& edges, double v) {
  for (size_t i = 0; i + 1 < edges.size(); ++i) {
    if (v >= edges[i] && v < edges[i + 1]) {
      return (int)i;
    }
  }
  return -1;
}

// Lambda candidate without truth: the forward (+,-) pair closest to the Lambda mass (see kaon_sensitivity.C)
void BestLambdaPair(lb0::RecoEvent& reco, double thFwd, double Ep, double xLMin, double minRatio, double mWin,
                    int& iProton, int& iPion) {
  auto XL = [&](const TVector3& p) {
    return lb0::BeamFrame(p).Z() / Ep;
  };
  std::vector<int> fwd;
  for (int k = 0; k < reco.N(); ++k) {
    if (lb0::BeamFrame(reco.P(k)).Theta() * 1000 < thFwd) {
      fwd.push_back(k);
    }
  }
  iProton = -1;
  iPion = -1;
  double bestDm = mWin;
  for (int a : fwd) {
    for (int b : fwd) {
      if (!(reco.q[a] > 0 && reco.q[b] < 0)) {
        continue;
      }
      TLorentzVector vp;
      TLorentzVector vpi;
      vp.SetVectM(reco.P(a), lb0::kMassProton);
      vpi.SetVectM(reco.P(b), lb0::kMassPion);
      if (vp.P() / vpi.P() <= minRatio || XL(vp.Vect() + vpi.Vect()) < xLMin) {
        continue;
      }
      double dm = std::fabs((vp + vpi).M() - lb0::kMassLambda);
      if (dm < bestDm) {
        bestDm = dm;
        iProton = a;
        iPion = b;
      }
    }
  }
}

// True region of the signal: a Lambda generated at 5.5-20 mrad from the proton beam with true x_L > xLMin
bool InTrueRegion(lb0::MCEvent& ev, int lambdaIndex, double Ep, double xLMin) {
  const TVector3 pBeamFrame = lb0::BeamFrame(ev.P(lambdaIndex));
  const double thetaMrad = pBeamFrame.Theta() * 1000;
  return thetaMrad >= 5.5 && thetaMrad <= 20 && pBeamFrame.Z() / Ep >= xLMin;
}

// ===== Helpers =====
// "median [16%, 84%]" with three decimals ("n=<size>" if fewer than 5 values)
TString Quantiles(std::vector<double> v) {
  if (v.size() < 5) {
    return TString::Format("n=%zu", v.size());
  }
  std::sort(v.begin(), v.end());
  auto q = [&](double f) {
    return v[(size_t)(f * (v.size() - 1))];
  };
  return TString::Format("%.3f [%.3f, %.3f]", q(0.5), q(0.16), q(0.84));
}

// label of x_K bin i (kNX = outside)
TString BinLabel(int i) {
  if (i >= kNX) {
    return "out";
  }
  return TString::Format("%g-%g", kXKEdges[i], kXKEdges[i + 1]);
}

// log-spaced edges
std::vector<double> LogEdges(double lo, double hi, int n) {
  std::vector<double> e;
  for (int i = 0; i <= n; ++i) {
    e.push_back(lo * std::pow(hi / lo, double(i) / n));
  }
  return e;
}

// ===== Histograms of the fill =====
struct Histos {
  TH1D* cat[kNSample][kNVar][kNCat];   // category counts vs variable
  TH1D* etaAll;                        // true electron eta, all events
  TH1D* etaSig;                        // true electron eta, signal events
  TH1D* eSig;                          // true electron energy (head-on), signal events
  TH1D* ep[kNSlice];                   // E/p of the true electron's particle (signal events, >= 1 cluster)
  TH2D* mig[2];                        // migration: x = reconstructed bin, y = true bin; [0] true e, [1] reco e
  TH2D* rx;                            // log10 x(reco)/x(true) vs true x_K (true e)
  TH2D* rl;                            // log10 (1-x_L,true)/(1-x_L,reco) vs true x_K (true e)
  TH2D* xlRes;                         // x_L,reco - x_L,true vs x_L,true (true e)
  // (c) y of the selected signal; index m: 0 true e, 1 reco e
  TH2D* yy[2];                         // log10 y_e vs log10 y (true)
  TH2D* rxy[2];                        // log10 x(reco)/x(true) vs log10 y (true)
  TH2D* qq[2];                         // log10 Q2 (reco) vs log10 Q2 (true)
  TH1D* lowYReco[2][2];                // per reconstructed x_K bin: [m][0] all, [m][1] true y < kYLeak
  TH1D* lowYTrue[2][2];                // the same per true x_K bin
  TH2D* migY[kNYCut][2];               // migration with the tighter y_e cuts
  // (d) fixed reco e, band-selected with the true e; index v: 0 reconstructed x_K, 1 true-electron eta slice
  TH1D* fixAll[2];                     // all events
  TH1D* fixChosen[2];                  // kept with EICrecon's reco e
  TH1D* fixNoCl[2];                    // no cluster and no electron chosen: the tracks the fix can recover
  TH2D* fixEp[2];                      // their E/p with the largest ScFi cluster (no ScFi cluster: not filled)
  TH2D* fixEpPos[2];                   // realistic fix: E/p with the position-matched ScFi cluster
  TH2D* fixPosCat;                     // realistic fix: eta slice x EPosCat
  TH2D* fixPosDR;                      // realistic fix: eta slice x dR of the nearest ScFi cluster

  Histos() {
    TH1::AddDirectory(false);
    const std::vector<double> q2 = LogEdges(kQ2Min, kQ2Max, 14);
    for (int s = 0; s < kNSample; ++s) {
      for (int c = 0; c < kNCat; ++c) {
        const TString tag = TString::Format("_%s_%d", kSampleName[s], c);
        cat[s][kVarXK][c] = new TH1D(kHistPrefix[kVarXK] + tag, "", kNX, kXKEdges.data());
        cat[s][kVarQ2][c] = new TH1D(kHistPrefix[kVarQ2] + tag, "", q2.size() - 1, q2.data());
        cat[s][kVarEta][c] = new TH1D(kHistPrefix[kVarEta] + tag, "", 30, -4, 2);
      }
    }
    etaAll = new TH1D("etaAll", ";#eta of the true scattered e^{-};events", 60, -5, 2);
    etaSig = new TH1D("etaSig", ";#eta of the true scattered e^{-};events", 60, -5, 2);
    eSig = new TH1D("eSig", ";E of the true scattered e^{-} [GeV];events", 60, 0, 30);
    for (int k = 0; k < kNSlice; ++k) {
      ep[k] = new TH1D(TString::Format("ep%d", k), ";E_{cluster} / p_{track};fraction", 100, 0, 2.5);
    }
    for (int m = 0; m < 2; ++m) {
      mig[m] = new TH2D(TString::Format("mig%d", m), ";reconstructed x_{K} bin;true x_{K} bin", kNX + 1, 0, kNX + 1,
                        kNX + 1, 0, kNX + 1);
      for (int i = 0; i <= kNX; ++i) {
        mig[m]->GetXaxis()->SetBinLabel(i + 1, BinLabel(i));
        mig[m]->GetYaxis()->SetBinLabel(i + 1, BinLabel(i));
      }
    }
    rx = new TH2D("rx", ";x_{K} (true);log_{10} x_{reco} / x_{true}", 30, -3, 0, 80, -2, 2);
    rl = new TH2D("rl", ";x_{K} (true);log_{10} (1-x_{L,true}) / (1-x_{L,reco})", 30, -3, 0, 80, -2, 2);
    xlRes = new TH2D("xlRes", ";x_{L} (true);x_{L,reco} - x_{L,true}", 40, 0.6, 1.0, 80, -0.1, 0.1);
    for (int m = 0; m < 2; ++m) {
      yy[m] = new TH2D(TString::Format("yy%d", m), ";log_{10} y (true);log_{10} y_{e}", 60, -4, 0, 60, -4, 0);
      rxy[m] = new TH2D(TString::Format("rxy%d", m), ";log_{10} y (true);log_{10} x_{reco} / x_{true}", 60, -4, 0, 80,
                        -2, 2);
      qq[m] = new TH2D(TString::Format("qq%d", m), ";log_{10} Q^{2} (true) [GeV^{2}];log_{10} Q^{2}_{e} [GeV^{2}]", 60,
                       -0.5, 2.7, 60, -0.5, 2.7);
      for (int a = 0; a < 2; ++a) {
        lowYReco[m][a] = new TH1D(TString::Format("lowYReco%d_%d", m, a), "", kNX, kXKEdges.data());
        lowYTrue[m][a] = new TH1D(TString::Format("lowYTrue%d_%d", m, a), "", kNX, kXKEdges.data());
      }
      for (int c = 0; c < kNYCut; ++c) {
        migY[c][m] = (TH2D*)mig[m]->Clone(TString::Format("migY%d_%d", c, m));
      }
    }
    for (int v = 0; v < 2; ++v) {
      const int n = v == 0 ? kNX : kNSlice;
      const double* edges = kXKEdges.data();
      fixAll[v] = v == 0 ? new TH1D(TString::Format("fixAll%d", v), "", n, edges)
                         : new TH1D(TString::Format("fixAll%d", v), "", n, 0, n);
      fixChosen[v] = (TH1D*)fixAll[v]->Clone(TString::Format("fixChosen%d", v));
      fixNoCl[v] = (TH1D*)fixAll[v]->Clone(TString::Format("fixNoCl%d", v));
      fixEp[v] = v == 0 ? new TH2D(TString::Format("fixEp%d", v), "", n, edges, 150, 0, kFixEpMax)
                        : new TH2D(TString::Format("fixEp%d", v), "", n, 0, n, 150, 0, kFixEpMax);
      fixEpPos[v] = (TH2D*)fixEp[v]->Clone(TString::Format("fixEpPos%d", v));
    }
    fixPosCat = new TH2D("fixPosCat", "", kNSlice, 0, kNSlice, kNPosCat, 0, kNPosCat);
    fixPosDR = new TH2D("fixPosDR", "", kNSlice, 0, kNSlice, 200, 0, 2);
  }

  // (d) one band-selected event with the true e: bin of the variable (x_K value or eta slice), kept by reco e,
  // recoverable by the fix, ScFi E/p with the truth and with the position-matched cluster (0: no cluster)
  void FillFix(int v, double x, bool chosen, bool recoverable, double ep, double epPos) {
    fixAll[v]->Fill(x);
    if (chosen) {
      fixChosen[v]->Fill(x);
    }
    if (!recoverable) {
      return;
    }
    fixNoCl[v]->Fill(x);
    if (ep > 0) {
      fixEp[v]->Fill(x, std::min(ep, kFixEpMax - 1e-6));
    }
    if (epPos > 0) {
      fixEpPos[v]->Fill(x, std::min(epPos, kFixEpMax - 1e-6));
    }
  }

  // realistic fix: one recoverable track in eta slice k; truth and position-matched ScFi cluster (-1: none), dR of
  // the nearest ScFi cluster (-1: no barrel projection or no ScFi cluster)
  void FillFixPos(int k, int icTruth, int icPos, double dR) {
    const double x = k + 0.5;
    fixPosCat->Fill(x, int(kPosRecoverable) + 0.5);
    if (icTruth >= 0) {
      fixPosCat->Fill(x, int(kPosTruthCl) + 0.5);
    }
    if (dR >= 0) {
      fixPosCat->Fill(x, int(kPosProjection) + 0.5);
      fixPosDR->Fill(x, std::min(dR, 2 - 1e-6));
    }
    if (icPos >= 0) {
      fixPosCat->Fill(x, int(kPosMatched) + 0.5);
    }
    if (icPos >= 0 && icPos == icTruth) {
      fixPosCat->Fill(x, int(kPosSame) + 0.5);
    }
  }

  void Write() {
    for (int s = 0; s < kNSample; ++s) {
      for (int v = 0; v < kNVar; ++v) {
        for (int c = 0; c < kNCat; ++c) {
          cat[s][v][c]->Write();
        }
      }
    }
    etaAll->Write();
    etaSig->Write();
    eSig->Write();
    for (int k = 0; k < kNSlice; ++k) {
      ep[k]->Write();
    }
    mig[0]->Write();
    mig[1]->Write();
    rx->Write();
    rl->Write();
    xlRes->Write();
    for (int m = 0; m < 2; ++m) {
      yy[m]->Write();
      rxy[m]->Write();
      qq[m]->Write();
      for (int a = 0; a < 2; ++a) {
        lowYReco[m][a]->Write();
        lowYTrue[m][a]->Write();
      }
      for (int c = 0; c < kNYCut; ++c) {
        migY[c][m]->Write();
      }
    }
    for (int v = 0; v < 2; ++v) {
      fixAll[v]->Write();
      fixChosen[v]->Write();
      fixNoCl[v]->Write();
      fixEp[v]->Write();
      fixEpPos[v]->Write();
    }
    fixPosCat->Write();
    fixPosDR->Write();
  }
};

// ===== Fixed reco e (d) =====
// peak of the ScFi E/p of the recoverable tracks in the barrel slice (-1.5 < eta < -0.5) of the eta histogram: centre of
// the most populated 0.06-wide bin in 0.5-2, refined as the mean of the entries within +-0.15 of it (1 if empty)
double FixPeak(TH2D* fixEpEta) {
  const int barrel = 3;   // eta slice 2 (-1.5 to -0.5), histogram bin 3
  TH1D* p = fixEpEta->ProjectionY("fixPeakProj", barrel, barrel);
  TH1D* coarse = (TH1D*)p->Rebin(3, "fixPeakCoarse");
  double peak = 1;
  if (coarse->GetEntries() > 0) {
    coarse->GetXaxis()->SetRangeUser(0.5, 2);
    peak = coarse->GetBinCenter(coarse->GetMaximumBin());
    p->GetXaxis()->SetRangeUser(peak - 0.15, peak + 0.15);
    if (p->Integral() > 0) {
      peak = p->GetMean();
    }
  }
  delete p;
  delete coarse;
  return peak;
}

// the E/p windows of the fixed reco e: A (EICrecon), B (around the barrel peak), C (wide)
struct FixWindow {
  double lo;
  double hi;
  const char* name;
};
std::vector<FixWindow> FixWindows(double peak) {
  return {{kEpMin, kEpMax, "A"}, {kEpMin * peak, kEpMax * peak, "B"}, {kEpMin, kFixWideMax, "C"}};
}

// counts per bin kept with the fixed reco e: chosen by EICrecon plus the recoverable tracks with ScFi E/p in [lo, hi]
TH1D* FixKept(TH1D* chosen, TH2D* fixEp, double lo, double hi, const char* name) {
  TH1D* k = (TH1D*)chosen->Clone(name);
  const int b1 = fixEp->GetYaxis()->FindBin(lo + 1e-9);
  const int b2 = fixEp->GetYaxis()->FindBin(hi - 1e-9);
  for (int i = 0; i <= k->GetNbinsX() + 1; ++i) {
    k->SetBinContent(i, k->GetBinContent(i) + fixEp->Integral(i, i, b1, b2));
  }
  return k;
}

// the label of bin i of the variable v (x_K bin or eta slice)
TString FixBinLabel(int v, int i) {
  if (v == 0) {
    return BinLabel(i);
  }
  return TString::Format("%.1f to %.1f", kSliceEdges[i], kSliceEdges[i + 1]);
}

// table (d): per bin, events, kept with reco e, recoverable (with a ScFi cluster), kept with the fixed reco e per window,
// with the truth and with the position-matched ScFi cluster ("realistic fix")
void PrintFix(TFile* f, int v, const char* title) {
  TH1D* all = f->Get<TH1D>(TString::Format("fixAll%d", v));
  TH1D* chosen = f->Get<TH1D>(TString::Format("fixChosen%d", v));
  TH1D* noCl = f->Get<TH1D>(TString::Format("fixNoCl%d", v));
  TH2D* fixEp = f->Get<TH2D>(TString::Format("fixEp%d", v));
  TH2D* fixEpPos = f->Get<TH2D>(TString::Format("fixEpPos%d", v));
  const double peak = FixPeak(f->Get<TH2D>("fixEp1"));
  const double peakPos = FixPeak(f->Get<TH2D>("fixEpPos1"));
  const std::vector<FixWindow> w = FixWindows(peak);
  const std::vector<FixWindow> wPos = FixWindows(peakPos);
  std::vector<TH1D*> kept;
  for (const FixWindow& x : w) {
    kept.push_back(FixKept(chosen, fixEp, x.lo, x.hi, TString::Format("fixKept%s", x.name)));
  }
  for (const FixWindow& x : wPos) {
    kept.push_back(FixKept(chosen, fixEpPos, x.lo, x.hi, TString::Format("fixKeptPos%s", x.name)));
  }
  printf("\n%s\n", title);
  printf("  windows, truth ScFi cluster: A E/p %.2f-%.2f (EICrecon); B %.2f-%.2f (%.1f-%.1f x the barrel ScFi peak %.2f); "
         "C %.2f-%.2f (wide)\n", w[0].lo, w[0].hi, w[1].lo, w[1].hi, kEpMin, kEpMax, peak, w[2].lo, w[2].hi);
  printf("  windows, position-matched ScFi cluster (realistic, rA/rB/rC): B %.2f-%.2f (peak %.2f); A and C the same\n",
         wPos[1].lo, wPos[1].hi, peakPos);
  printf("  %-14s %7s | %16s | %22s | %16s | %16s | %16s | %16s | %16s | %16s\n", "bin", "events", "kept, reco e",
         "recoverable (ScFi cl.)", "kept, fixed A", "kept, fixed B", "kept, fixed C", "kept, real. rA", "kept, real. rB",
         "kept, real. rC");
  for (int i = 1; i <= all->GetNbinsX(); ++i) {
    const double a = all->GetBinContent(i);
    if (a == 0) {
      continue;
    }
    const double withScFi = fixEp->Integral(i, i, 0, fixEp->GetNbinsY() + 1);
    printf("  %-14s %7.0f | %7.0f %6.1f%% | %7.0f (%5.0f) %6.1f%%", FixBinLabel(v, i - 1).Data(), a,
           chosen->GetBinContent(i), 100 * chosen->GetBinContent(i) / a, noCl->GetBinContent(i), withScFi,
           100 * noCl->GetBinContent(i) / a);
    for (TH1D* k : kept) {
      printf(" | %7.0f %6.1f%%", k->GetBinContent(i), 100 * k->GetBinContent(i) / a);
    }
    printf("\n");
  }
  for (TH1D* k : kept) {
    delete k;
  }
}

// table (d3): realistic fix, per eta slice: recoverable tracks, with a truth ScFi cluster, with a barrel projection,
// median [16%, 84%] dR of the nearest ScFi cluster, position-matched (dR < kFixDRMax), the same cluster as the truth one
void PrintFixMatch(TFile* f) {
  TH2D* cat = f->Get<TH2D>("fixPosCat");
  TH2D* dr = f->Get<TH2D>("fixPosDR");
  printf("\n(d3) realistic fix, recoverable true-e tracks per true-electron eta slice: the position match to the ScFi "
         "clusters (dR(eta, phi) of the barrel-ECal front-face projection and the cluster, cut %.2g)\n", kFixDRMax);
  printf("  %-14s %11s | %15s | %15s | %-22s | %15s | %22s\n", "eta", "recoverable", "truth ScFi cl.", "barrel proj.",
         "dR nearest, med [16,84]", "matched", "matched = truth cl.");
  for (int k = 0; k < kNSlice; ++k) {
    const double n = cat->GetBinContent(k + 1, kPosRecoverable + 1);
    if (n == 0) {
      continue;
    }
    TH1D* d = dr->ProjectionY("fixPosDRproj", k + 1, k + 1);
    double q[3] = {0, 0, 0};
    double prob[3] = {0.5, 0.16, 0.84};
    if (d->GetEntries() > 0) {
      d->GetQuantiles(3, q, prob);
    }
    delete d;
    const double matched = cat->GetBinContent(k + 1, kPosMatched + 1);
    const double same = cat->GetBinContent(k + 1, kPosSame + 1);
    printf("  %-14s %11.0f | %7.0f %6.1f%% | %7.0f %6.1f%% | %5.3f [%5.3f, %5.3f]  | %7.0f %6.1f%% | %7.0f %5.1f%% of matched\n",
           FixBinLabel(1, k).Data(), n, cat->GetBinContent(k + 1, kPosTruthCl + 1),
           100 * cat->GetBinContent(k + 1, kPosTruthCl + 1) / n, cat->GetBinContent(k + 1, kPosProjection + 1),
           100 * cat->GetBinContent(k + 1, kPosProjection + 1) / n, q[0], q[1], q[2], matched, 100 * matched / n, same,
           matched > 0 ? 100 * same / matched : 0.);
  }
}

// ===== Printout =====
// category table of one sample and variable: one row per bin of the histograms
void PrintCategories(Histos& h, int s, int v, const char* title) {
  printf("\n%s\n", title);
  printf("  %-17s %7s |", "bin", "events");
  for (int c = 0; c < kNCat; ++c) {
    printf(" %14s", kCatName[c]);
  }
  printf(" | eff. (chosen / with track)\n");
  TH1D* ref = h.cat[s][v][0];
  for (int b = 1; b <= ref->GetNbinsX(); ++b) {
    double n = 0;
    for (int c = 0; c < kNCat; ++c) {
      n += h.cat[s][v][c]->GetBinContent(b);
    }
    if (n == 0) {
      continue;
    }
    printf("  %7.3g - %-7.3g %7.0f |", ref->GetXaxis()->GetBinLowEdge(b), ref->GetXaxis()->GetBinUpEdge(b), n);
    for (int c = 0; c < kNCat; ++c) {
      printf(" %13.1f%%", 100 * h.cat[s][v][c]->GetBinContent(b) / n);
    }
    const double withTrack = n - h.cat[s][v][kNoTrack]->GetBinContent(b);
    printf(" | %5.1f %%\n", withTrack > 0 ? 100 * h.cat[s][v][kChosen]->GetBinContent(b) / withTrack : 0.);
  }
}

// migration matrix with row sums, column sums, purity and stability
void PrintMigration(TH2D* m, const char* title) {
  printf("\n%s (rows: true x_K bin, columns: reconstructed x_K bin; out = outside the bins or Q2 1-500)\n", title);
  printf("  %-12s", "true \\ reco");
  for (int i = 0; i <= kNX; ++i) {
    printf(" %11s", BinLabel(i).Data());
  }
  printf(" | %7s %9s\n", "row sum", "stability");
  for (int j = 0; j <= kNX; ++j) {
    printf("  %-12s", BinLabel(j).Data());
    double row = 0;
    for (int i = 0; i <= kNX; ++i) {
      printf(" %11.0f", m->GetBinContent(i + 1, j + 1));
      row += m->GetBinContent(i + 1, j + 1);
    }
    const double diag = j < kNX ? m->GetBinContent(j + 1, j + 1) : 0;
    printf(" | %7.0f %9.3f\n", row, row > 0 && j < kNX ? diag / row : 0.);
  }
  printf("  %-12s", "column sum");
  for (int i = 0; i <= kNX; ++i) {
    double col = 0;
    for (int j = 0; j <= kNX; ++j) {
      col += m->GetBinContent(i + 1, j + 1);
    }
    printf(" %11.0f", col);
  }
  printf("\n  %-12s", "purity");
  for (int i = 0; i < kNX; ++i) {
    double col = 0;
    for (int j = 0; j <= kNX; ++j) {
      col += m->GetBinContent(i + 1, j + 1);
    }
    printf(" %11.3f", col > 0 ? m->GetBinContent(i + 1, i + 1) / col : 0.);
  }
  printf("\n");
}

// per x_K bin: simulated signal reconstructed in the bin (column sum) and stability, for several migration matrices
void PrintYCuts(TH2D* const* m, const char* const* names, int n, const char* title) {
  printf("\n%s\n  %-12s", title, "x_K bin");
  for (int k = 0; k < n; ++k) {
    printf(" | %-24s", names[k]);
  }
  printf("\n  %-12s", "");
  for (int k = 0; k < n; ++k) {
    printf(" | %10s %13s", "S_MC", "stability");
  }
  printf("\n");
  for (int i = 0; i < kNX; ++i) {
    printf("  %-12s", BinLabel(i).Data());
    for (int k = 0; k < n; ++k) {
      double col = 0;
      double row = 0;
      for (int j = 0; j <= kNX; ++j) {
        col += m[k]->GetBinContent(i + 1, j + 1);
        row += m[k]->GetBinContent(j + 1, i + 1);
      }
      printf(" | %10.0f %13.3f", col, row > 0 ? m[k]->GetBinContent(i + 1, i + 1) / row : 0.);
    }
    printf("\n");
  }
}

// ===== Fill =====
// category of the true electron's particle k (-1 = none) in this event
int Category(int k, bool hasCluster, double clusterE, double p, bool inId, bool chosen) {
  if (k < 0) {
    return kNoTrack;
  }
  if (inId) {
    return chosen ? kChosen : kIdNotChosen;
  }
  if (!hasCluster) {
    return kNoCluster;
  }
  const double ep = clusterE / p;
  if (ep < kEpMin) {
    return kEpLow;
  }
  if (ep > kEpMax) {
    return kEpHigh;
  }
  return kNotInId;
}

void Fill(const char* files, const char* outbase, double xLMin, double yMin, double yMax, double mWin, double minRatio)
{
  using namespace lb0;
  using namespace kk;
  const double thFwd = 30;   // mrad
  TString fsn(files);
  const double Ep = fsn.Contains("9x130") ? 130 : 275;
  auto XL = [&](const TVector3& p) {
    return BeamFrame(p).Z() / Ep;
  };
  const std::vector<double> q2b = {kQ2Min, kQ2Max};

  // ===== Input =====
  TChain* ch = new TChain("events");
  for (auto* o : *fsn.Tokenize(",")) {
    ch->Add(((TObjString*)o)->GetString());
  }
  TTreeReader r(ch);
  MCEvent ev(r);
  RecoEvent reco(r, Seeding("hit"));
  TTreeReaderArray<int> mcScat(r, "MCScatteredElectrons_objIdx.index");
  TTreeReaderArray<int> scatIdx(r, "_InclusiveKinematicsElectron_scat.index");
  TTreeReaderArray<unsigned int> scatCol(r, "_InclusiveKinematicsElectron_scat.collectionID");
  TTreeReaderArray<float> rpx(r, "ReconstructedParticles.momentum.x");
  TTreeReaderArray<float> rpy(r, "ReconstructedParticles.momentum.y");
  TTreeReaderArray<float> rpz(r, "ReconstructedParticles.momentum.z");
  TTreeReaderArray<float> rpE(r, "ReconstructedParticles.energy");
  TTreeReaderArray<float> rq(r, "ReconstructedParticles.charge");
  TTreeReaderArray<unsigned int> clBeg(r, "ReconstructedParticles.clusters_begin");
  TTreeReaderArray<unsigned int> clEnd(r, "ReconstructedParticles.clusters_end");
  TTreeReaderArray<int> clIdx(r, "_ReconstructedParticles_clusters.index");
  TTreeReaderArray<unsigned int> clCol(r, "_ReconstructedParticles_clusters.collectionID");
  TTreeReaderArray<float> eEcalN(r, "EcalEndcapNClusters.energy");
  TTreeReaderArray<float> eEcalB(r, "EcalBarrelClusters.energy");
  TTreeReaderArray<float> eEcalP(r, "EcalEndcapPClusters.energy");
  TTreeReaderArray<int> eleIdx(r, "ReconstructedElectrons_objIdx.index");
  em::ScFiTruth scfi(r);
  em::ScFiPosition scfiPos(r);

  Histos h;
  long nEv = 0;
  long nSignal = 0;
  long nNoRpMatch = 0;        // truth-matched track not found in ReconstructedParticles
  long nUnknownCol = 0;       // first cluster in another collection
  long nIdOutside = 0;        // in ReconstructedElectrons with E/p (first cluster) outside the window
  long nClCol[3] = {0};       // first cluster: EcalEndcapN, EcalBarrel, EcalEndcapP (signal events)
  long nClColSlice[kNSlice][3] = {};
  std::vector<double> fx[kNX];   // x(reco)/x(true) per true x_K bin (true e)
  std::vector<double> fl[kNX];   // (1-x_L,true)/(1-x_L,reco)
  std::vector<double> fk[kNX];   // x_K(reco)/x_K(true)
  const std::vector<double> xlEdges = {0.6, 0.7, 0.8, 0.85, 0.9, 0.95, 1.0};
  std::vector<double> dxl[6];    // x_L,reco - x_L,true per true x_L bin
  std::vector<double> fxLow[kNX];    // x(reco)/x(true) per true x_K bin, true y < kYLeak (true e)
  std::vector<double> fxHigh[kNX];   // the same, true y >= kYLeak

  // ===== Event loop =====
  while (r.Next()) {
    ++nEv;
    // --- 0. True signal Lambda of the event (signal region), true kinematics
    int trueLambda = -1;
    for (auto& L : ev.Lambdas()) {
      if (L.fate == MCEvent::kPPi && InTrueRegion(ev, L.idx, Ep, xLMin)) {
        trueLambda = L.idx;
        break;
      }
    }
    TLorentzVector eb;
    TLorentzVector pb;
    TrueBeams(ev, kMassProton, eb, pb);
    if (!mcScat.GetSize() || mcScat[0] < 0) {
      continue;
    }
    const int im = mcScat[0];
    TLorentzVector et;
    et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kMassElectron);
    Kin kinTrue = Invariant(eb, pb, et);
    if (!kinTrue.ok) {
      continue;
    }
    const TLorentzRotation toHeadOn = HeadOnFrame(eb, pb);
    TLorentzVector ebHeadOn = eb;
    ebHeadOn.Transform(toHeadOn);
    const double Ee = ebHeadOn.E();
    const double s = (eb + pb).M2();
    TLorentzVector etHeadOn = et;
    etHeadOn.Transform(toHeadOn);
    const double etaTrue = etHeadOn.Eta();
    h.etaAll->Fill(etaTrue);

    // --- 1. The true electron's track, its particle in ReconstructedParticles, cluster, ID and choice
    bool hasTruthTrack = scatIdx.GetSize() && scatIdx[0] >= 0 && scatIdx[0] < reco.N() && scatCol[0] == kColRecoCharged;
    TVector3 eTruth;
    int kRp = -1;
    if (hasTruthTrack) {
      eTruth = reco.P(scatIdx[0]);
      for (int k = 0; k < (int)rpx.GetSize(); ++k) {
        if ((TVector3(rpx[k], rpy[k], rpz[k]) - eTruth).Mag() < 1e-4 * eTruth.Mag()) {
          kRp = k;
        }
      }
      if (kRp < 0) {
        ++nNoRpMatch;
      }
    }
    double clusterE = 0;
    int clKind = -1;
    if (kRp >= 0 && clEnd[kRp] > clBeg[kRp]) {
      const unsigned int col = clCol[clBeg[kRp]];
      const int idx = clIdx[clBeg[kRp]];
      if (col == kColEcalN && idx < (int)eEcalN.GetSize()) {
        clusterE = eEcalN[idx];
        clKind = 0;
      } else if (col == kColEcalB && idx < (int)eEcalB.GetSize()) {
        clusterE = eEcalB[idx];
        clKind = 1;
      } else if (col == kColEcalP && idx < (int)eEcalP.GetSize()) {
        clusterE = eEcalP[idx];
        clKind = 2;
      } else {
        ++nUnknownCol;
      }
    }
    bool inId = false;
    for (size_t j = 0; j < eleIdx.GetSize(); ++j) {
      if (eleIdx[j] == kRp && kRp >= 0) {
        inId = true;
      }
    }
    const int pick = PickElectron(eleIdx, rpx, rpy, rpz, rq, toHeadOn);
    const double pTrack = kRp >= 0 ? TVector3(rpx[kRp], rpy[kRp], rpz[kRp]).Mag() : 1;
    const bool hasCluster = kRp >= 0 && clEnd[kRp] > clBeg[kRp];
    const int cat = Category(kRp, hasCluster, clusterE, pTrack, inId, pick >= 0 && pick == kRp);
    if (inId && clKind >= 0 && (clusterE / pTrack < kEpMin || clusterE / pTrack > kEpMax)) {
      ++nIdOutside;
    }
    const int slice = FindBin(std::vector<double>(kSliceEdges, kSliceEdges + kNSlice + 1), etaTrue);

    // --- 2. Signal events: categories vs true x_K, Q2, eta; electron eta, energy, E/p
    if (trueLambda >= 0) {
      ++nSignal;
      const double xKTrue = kinTrue.x / (1 - XL(ev.P(trueLambda)));
      h.cat[kSignal][kVarXK][cat]->Fill(xKTrue);
      h.cat[kSignal][kVarQ2][cat]->Fill(kinTrue.Q2);
      h.cat[kSignal][kVarEta][cat]->Fill(etaTrue);
      h.etaSig->Fill(etaTrue);
      h.eSig->Fill(etHeadOn.E());
      if (clKind >= 0) {
        nClCol[clKind]++;
        if (slice >= 0) {
          h.ep[slice]->Fill(clusterE / pTrack);
          nClColSlice[slice][clKind]++;
        }
      }
    }

    // --- 3. Lambda candidate (no truth) and the signal label
    std::vector<int> mc = reco.BestMC();
    int iProton;
    int iPion;
    BestLambdaPair(reco, thFwd, Ep, xLMin, minRatio, mWin, iProton, iPion);
    if (iProton < 0) {
      continue;
    }
    const int lambdaOfP = ev.LambdaOf(mc[iProton], 2212);
    const int lambdaOfPi = ev.LambdaOf(mc[iPion], -211);
    if (!(lambdaOfP >= 0 && lambdaOfP == lambdaOfPi && InTrueRegion(ev, lambdaOfP, Ep, xLMin))) {
      continue;
    }
    const double xLReco = XL(reco.P(iProton) + reco.P(iPion));
    const double xLTrue = XL(ev.P(lambdaOfP));
    const double xKTrue = kinTrue.x / (1 - xLTrue);
    const int jx = FindBin(kXKEdges, xKTrue);
    const int jq = FindBin(q2b, kinTrue.Q2);
    const int row = (jx >= 0 && jq >= 0) ? jx : kNX;

    // --- 4. Reconstructed bin with the true and with the reconstructed electron (band selection)
    for (int m = 0; m < 2; ++m) {
      TVector3 e3;
      if (m == 0) {
        if (!hasTruthTrack) {
          continue;
        }
        e3 = eTruth;
      } else {
        if (pick < 0) {
          continue;
        }
        e3.SetXYZ(rpx[pick], rpy[pick], rpz[pick]);
      }
      double sigmaH = 0;
      double sumPx = 0;
      double sumPy = 0;
      HadronicSums(rpx, rpy, rpz, rpE, e3, toHeadOn, sigmaH, sumPx, sumPy);
      TLorentzVector er;
      er.SetVectM(e3, kMassElectron);
      er.Transform(toHeadOn);
      Kin kinReco[kNM];
      Methods(er, sigmaH, std::hypot(sumPx, sumPy), Ee, s, 0.05, kinReco);
      if (!kinReco[kE].ok || kinReco[kE].y < yMin || kinReco[kE].y > yMax) {
        continue;
      }
      const double xKReco = kinReco[kE].x / (1 - xLReco);
      const int ix = FindBin(kXKEdges, xKReco);
      const int iq = FindBin(q2b, kinReco[kE].Q2);
      const int col = (ix >= 0 && iq >= 0) ? ix : kNX;
      h.mig[m]->Fill(col + 0.5, row + 0.5);
      // (c) y of the selected signal: y_e vs true y, the fraction at small true y, tighter y_e cuts
      const bool smallY = kinTrue.y < kYLeak;
      h.yy[m]->Fill(std::log10(kinTrue.y), std::log10(kinReco[kE].y));
      h.rxy[m]->Fill(std::log10(kinTrue.y), std::log10(kinReco[kE].x / kinTrue.x));
      h.qq[m]->Fill(std::log10(kinTrue.Q2), std::log10(kinReco[kE].Q2));
      if (col < kNX) {
        h.lowYReco[m][0]->Fill(xKReco);
        if (smallY) {
          h.lowYReco[m][1]->Fill(xKReco);
        }
      }
      if (jx >= 0) {
        h.lowYTrue[m][0]->Fill(xKTrue);
        if (smallY) {
          h.lowYTrue[m][1]->Fill(xKTrue);
        }
      }
      for (int c = 0; c < kNYCut; ++c) {
        if (kinReco[kE].y > kYCuts[c]) {
          h.migY[c][m]->Fill(col + 0.5, row + 0.5);
        }
      }
      if (m != 0) {
        continue;
      }
      // true e: categories of the selected events vs the band's reconstructed x_K and Q2; factors of the migration
      h.cat[kSelected][kVarXK][cat]->Fill(xKReco);
      h.cat[kSelected][kVarQ2][cat]->Fill(kinReco[kE].Q2);
      h.cat[kSelected][kVarEta][cat]->Fill(etaTrue);
      // (d) fixed reco e: a true-e track without a cluster, in an event without a chosen electron, gets its ScFi cluster
      const bool recoverable = cat == kNoCluster && pick < 0;
      const double epScFi = recoverable ? scfi.Energy(im) / pTrack : 0;
      double epPos = 0;
      if (recoverable) {
        // realistic fix: the ScFi cluster nearest to the track's barrel-ECal projection
        double dR = -1;
        const int icPos = scfiPos.Cluster(kRp, kFixDRMax, dR);
        epPos = scfiPos.Energy(icPos) / pTrack;
        if (slice >= 0) {
          h.FillFixPos(slice, scfi.Cluster(im), icPos, dR);
        }
      }
      h.FillFix(0, xKReco, cat == kChosen, recoverable, epScFi, epPos);
      if (slice >= 0) {
        h.FillFix(1, slice + 0.5, cat == kChosen, recoverable, epScFi, epPos);
      }
      const double rX = kinReco[kE].x / kinTrue.x;
      const double rL = (1 - xLTrue) / (1 - xLReco);
      h.rx->Fill(std::log10(xKTrue), std::log10(rX));
      h.rl->Fill(std::log10(xKTrue), std::log10(rL));
      h.xlRes->Fill(xLTrue, xLReco - xLTrue);
      if (row < kNX) {
        fx[row].push_back(rX);
        fl[row].push_back(rL);
        fk[row].push_back(rX * rL);
        if (smallY) {
          fxLow[row].push_back(rX);
        } else {
          fxHigh[row].push_back(rX);
        }
      }
      const int il = FindBin(xlEdges, xLTrue);
      if (il >= 0) {
        dxl[il].push_back(xLReco - xLTrue);
      }
    }
  }

  // ===== Printout =====
  printf("%s\n", files);
  printf("events %ld; signal events (true Lambda -> p pi-, 5.5-20 mrad, x_L > %.2g) %ld\n", nEv, xLMin, nSignal);
  printf("checks: truth-matched track not in ReconstructedParticles %ld; first cluster in another collection %ld; "
         "in ReconstructedElectrons with E/p (first cluster) outside %.1f-%.1f: %ld\n", nNoRpMatch, nUnknownCol, kEpMin,
         kEpMax, nIdOutside);
  printf("first cluster of the true electron (signal events): EcalEndcapN %ld, EcalBarrel %ld, EcalEndcapP %ld\n",
         nClCol[0], nClCol[1], nClCol[2]);
  PrintCategories(h, kSignal, kVarXK, "(a1) signal events: true electron category per TRUE x_K bin (fractions of the events)");
  PrintCategories(h, kSignal, kVarQ2, "(a2) signal events: per TRUE Q2 bin [GeV2]");
  printf("\n(a3) signal events: per true-electron eta slice (head-on frame); first cluster collection; E/p median [16%%, 84%%]\n");
  for (int k = 0; k < kNSlice; ++k) {
    TH1D* hEta = h.cat[kSignal][kVarEta][0];
    double n = 0;
    double nc[kNCat] = {0};
    for (int b = 1; b <= hEta->GetNbinsX(); ++b) {
      const double c = hEta->GetXaxis()->GetBinCenter(b);
      if (c < kSliceEdges[k] || c >= kSliceEdges[k + 1]) {
        continue;
      }
      for (int cc = 0; cc < kNCat; ++cc) {
        nc[cc] += h.cat[kSignal][kVarEta][cc]->GetBinContent(b);
        n += h.cat[kSignal][kVarEta][cc]->GetBinContent(b);
      }
    }
    printf("  %-18s events %6.0f:", kSliceName[k], n);
    for (int cc = 0; cc < kNCat; ++cc) {
      printf(" %s %.1f%%,", kCatName[cc], n > 0 ? 100 * nc[cc] / n : 0.);
    }
    double q[3] = {0, 0, 0};
    double probs[3] = {0.5, 0.16, 0.84};
    if (h.ep[k]->GetEntries() > 0) {
      h.ep[k]->GetQuantiles(3, q, probs);
    }
    printf(" clusters N/B/P %ld/%ld/%ld; E/p %.2f [%.2f, %.2f]\n", nClColSlice[k][0], nClColSlice[k][1],
           nClColSlice[k][2], q[0], q[1], q[2]);
  }
  PrintCategories(h, kSignal, kVarEta, "(a4) signal events: per true-electron eta bin");
  PrintCategories(h, kSelected, kVarXK,
                  "(a5) band-selected signal with the true e: category per RECONSTRUCTED x_K bin (chosen = kept with the reco e)");
  PrintMigration(h.mig[0], "(b1) migration, selected signal, true e");
  PrintMigration(h.mig[1], "(b2) migration, selected signal, reco e");
  printf("\n(b3) selected signal, true e, per TRUE x_K bin: median [16%%, 84%%] of the factors of x_K(reco)/x_K(true)\n");
  printf("  %-12s %6s | %-26s | %-26s | %-26s\n", "true x_K", "events", "x(reco)/x(true)", "(1-xL,true)/(1-xL,reco)",
         "x_K(reco)/x_K(true)");
  for (int j = 0; j < kNX; ++j) {
    printf("  %-12s %6zu | %-26s | %-26s | %-26s\n", BinLabel(j).Data(), fx[j].size(), Quantiles(fx[j]).Data(),
           Quantiles(fl[j]).Data(), Quantiles(fk[j]).Data());
  }
  printf("\n(b4) selected signal, true e: x_L,reco - x_L,true per true x_L bin, median [16%%, 84%%]\n");
  for (int il = 0; il < 6; ++il) {
    printf("  x_L %.2f-%.2f %6zu | %s\n", xlEdges[il], xlEdges[il + 1], dxl[il].size(), Quantiles(dxl[il]).Data());
  }
  printf("\n(c1) selected signal: fraction with true y < %.2g, per TRUE and per RECONSTRUCTED x_K bin\n", kYLeak);
  printf("  %-12s | %-22s %-22s | %-22s %-22s\n", "x_K bin", "true bin, true e", "true bin, reco e",
         "reco bin, true e", "reco bin, reco e");
  for (int i = 0; i < kNX; ++i) {
    printf("  %-12s", BinLabel(i).Data());
    for (TH1D* const* hh : {h.lowYTrue[0], h.lowYTrue[1], h.lowYReco[0], h.lowYReco[1]}) {
      const double all = hh[0]->GetBinContent(i + 1);
      const double low = hh[1]->GetBinContent(i + 1);
      printf(" | %6.0f of %6.0f %5.1f%%", low, all, all > 0 ? 100 * low / all : 0.);
    }
    printf("\n");
  }
  printf("\n(c2) selected signal, true e, per TRUE x_K bin: x(reco)/x(true), median [16%%, 84%%], for true y below and above %.2g\n",
         kYLeak);
  for (int j = 0; j < kNX; ++j) {
    printf("  %-12s y < %.2g: %6zu %-26s | y >= %.2g: %6zu %-26s\n", BinLabel(j).Data(), kYLeak, fxLow[j].size(),
           Quantiles(fxLow[j]).Data(), kYLeak, fxHigh[j].size(), Quantiles(fxHigh[j]).Data());
  }
  for (int m = 0; m < 2; ++m) {
    TH2D* const mm[kNYCut + 1] = {h.mig[m], h.migY[0][m], h.migY[1][m]};
    const TString n0 = TString::Format("y_e > %.2g (band)", yMin);
    const TString n1 = TString::Format("y_e > %.2g", kYCuts[0]);
    const TString n2 = TString::Format("y_e > %.2g", kYCuts[1]);
    const char* names[kNYCut + 1] = {n0.Data(), n1.Data(), n2.Data()};
    PrintYCuts(mm, names, kNYCut + 1, m == 0 ? "(c3) tighter y_e cuts, true e: simulated signal per reconstructed bin and stability"
                                             : "(c4) tighter y_e cuts, reco e");
  }

  // ===== Output file =====
  const TString geometry = fsn.Contains("_old_") ? "old B0" : fsn.Contains("_new_") ? "new B0" : "";
  const TString title = TString::Format("%s, %s, %s, x_{L} > %.2g, %.2g < y_{e} < %.2g", kaontitle::Generator(fsn).Data(),
                                        kaontitle::Beam(fsn, Ep).Data(), geometry.Data(), xLMin, yMin, yMax);
  TFile file(TString(outbase) + ".root", "RECREATE");
  h.Write();
  TNamed("title", title.Data()).Write();
  TParameter<double>("nEvents", nEv).Write();
  TParameter<double>("nSignal", nSignal).Write();
  TParameter<double>("yMin", yMin).Write();
  file.Close();
}

// ===== Plot =====
// fraction of each category vs the variable (one graph per category) on the current pad
// (legend at x1, y1 - x2, y2 in pad coordinates; no legend if x1 < 0)
void DrawFractions(TFile* f, int s, int v, const char* xTitle, bool logX, std::vector<TObject*>& keep, double x1 = -1,
                   double y1 = 0, double x2 = 0, double y2 = 0) {
  TH1D* total = nullptr;
  std::vector<TH1D*> hc(kNCat);
  for (int c = 0; c < kNCat; ++c) {
    hc[c] = f->Get<TH1D>(TString::Format("%s_%s_%d", kHistPrefix[v], kSampleName[s], c));
    if (!total) {
      total = (TH1D*)hc[c]->Clone(TString::Format("total_%d_%d", s, v));
      keep.push_back(total);
    } else {
      total->Add(hc[c]);
    }
  }
  if (logX) {
    gPad->SetLogx();
  }
  gPad->SetGridy();
  TH1D* frame = (TH1D*)total->Clone(TString::Format("frame_%d_%d", s, v));
  frame->Reset();
  frame->SetTitle(TString::Format(";%s;fraction of the events", xTitle));
  frame->SetMinimum(0);
  frame->SetMaximum(1.05);
  frame->GetXaxis()->SetTitleSize(0.05);
  frame->GetYaxis()->SetTitleSize(0.05);
  frame->Draw("AXIS");
  keep.push_back(frame);
  TLegend* lg = new TLegend(x1, y1, x2, y2);
  lg->SetBorderSize(0);
  lg->SetFillColorAlpha(kWhite, 0.85);
  lg->SetTextSize(0.04);
  keep.push_back(lg);
  for (int c = 0; c < kNCat; ++c) {
    TH1D* fr = (TH1D*)hc[c]->Clone(TString::Format("fr_%d_%d_%d", s, v, c));
    fr->Divide(hc[c], total, 1, 1, "B");
    fr->SetLineColor(kCatColor[c]);
    fr->SetMarkerColor(kCatColor[c]);
    fr->SetMarkerStyle(20);
    fr->SetMarkerSize(0.8);
    fr->SetLineWidth(2);
    fr->Draw("E1 same");
    keep.push_back(fr);
    lg->AddEntry(fr, kCatName[c], "lp");
  }
  if (x1 >= 0) {
    lg->Draw();
  }
}

// medians of a TH2 per x bin, as a graph (x bins with >= 10 entries)
TGraph* MedianGraph(TH2D* h2) {
  TGraph* g = new TGraph();
  for (int b = 1; b <= h2->GetNbinsX(); ++b) {
    TH1D* p = h2->ProjectionY("_py", b, b);
    if (p->GetEntries() >= 10) {
      double q = 0;
      double prob = 0.5;
      p->GetQuantiles(1, &q, &prob);
      g->SetPoint(g->GetN(), h2->GetXaxis()->GetBinCenter(b), q);
    }
    delete p;
  }
  g->SetLineColor(kRed + 1);
  g->SetLineWidth(3);
  return g;
}

// TH2 with a log10 x_K axis drawn with x_K tick labels: relabel the title only (the axis is log10 x_K)
void DrawRatioPanel(TH2D* h2, const char* title, std::vector<TObject*>& keep) {
  gPad->SetLogz();
  gPad->SetRightMargin(0.13);
  gPad->SetLeftMargin(0.17);
  h2->SetTitle(TString::Format("%s;log_{10} x_{K} (true);%s", title, h2->GetYaxis()->GetTitle()));
  h2->GetXaxis()->SetTitleSize(0.05);
  h2->GetYaxis()->SetTitleSize(0.045);
  h2->GetYaxis()->SetTitleOffset(1.6);
  h2->Draw("COLZ");
  TGraph* g = MedianGraph(h2);
  if (g->GetN() > 0) {
    g->Draw("L same");
  }
  keep.push_back(g);
  TLine* l = new TLine(-3, 0, 0, 0);
  l->SetLineStyle(2);
  l->Draw();
  keep.push_back(l);
}

// migration matrix, rows normalized to 1 (fraction of the true bin reconstructed in each bin), counts as text
void DrawMigration(TH2D* m, const char* title, std::vector<TObject*>& keep) {
  TH2D* n = (TH2D*)m->Clone(TString(m->GetName()) + "_rownorm");
  for (int j = 1; j <= n->GetNbinsY(); ++j) {
    double row = 0;
    for (int i = 1; i <= n->GetNbinsX(); ++i) {
      row += m->GetBinContent(i, j);
    }
    for (int i = 1; i <= n->GetNbinsX(); ++i) {
      n->SetBinContent(i, j, row > 0 ? m->GetBinContent(i, j) / row : 0);
    }
  }
  gPad->SetRightMargin(0.13);
  gPad->SetLeftMargin(0.17);
  n->SetTitle(TString::Format("%s: fraction of each true bin (columns: reconstructed x_{K} bin);;true x_{K} bin", title));
  n->SetMinimum(0);
  n->SetMaximum(1);
  n->GetXaxis()->SetLabelSize(0.04);
  n->GetYaxis()->SetLabelSize(0.04);
  n->GetXaxis()->LabelsOption("v");
  gStyle->SetPaintTextFormat(".2f");
  n->SetMarkerSize(0.9);
  n->Draw("COLZ TEXT");
  keep.push_back(n);
}

// fraction with true y < kYLeak per x_K bin (all[1] / all[0]) for the true and the reconstructed electron
void DrawLowYFraction(TFile* f, const char* name, const char* xTitle, std::vector<TObject*>& keep) {
  gPad->SetLogx();
  gPad->SetLeftMargin(0.15);
  gPad->SetGridy();
  TLegend* lg = new TLegend(0.2, 0.75, 0.6, 0.88);
  lg->SetBorderSize(0);
  lg->SetTextSize(0.04);
  keep.push_back(lg);
  const int color[2] = {kBlue + 1, kOrange + 1};
  const char* label[2] = {"true e^{-}", "reconstructed e^{-}"};
  for (int m = 0; m < 2; ++m) {
    TH1D* all = f->Get<TH1D>(TString::Format("%s%d_0", name, m));
    TH1D* low = f->Get<TH1D>(TString::Format("%s%d_1", name, m));
    TH1D* fr = (TH1D*)low->Clone(TString::Format("%s_fr%d", name, m));
    fr->Divide(low, all, 1, 1, "B");
    fr->SetTitle(TString::Format(";%s;fraction with y (true) < %.2g", xTitle, kYLeak));
    fr->SetMinimum(0);
    fr->SetMaximum(1.05);
    fr->SetLineColor(color[m]);
    fr->SetMarkerColor(color[m]);
    fr->SetMarkerStyle(20 + m);
    fr->SetLineWidth(2);
    fr->GetXaxis()->SetTitleSize(0.05);
    fr->GetYaxis()->SetTitleSize(0.05);
    fr->Draw(m == 0 ? "E1" : "E1 same");
    keep.push_back(fr);
    lg->AddEntry(fr, label[m], "lp");
  }
  lg->Draw();
}

// stability per true x_K bin (diagonal / row sum) of the true-e migration, for the band's and the tighter y_e cuts
void DrawYCutStability(TFile* f, double yMin, std::vector<TObject*>& keep) {
  gPad->SetLogx();
  gPad->SetLeftMargin(0.15);
  gPad->SetGridy();
  TLegend* lg = new TLegend(0.2, 0.7, 0.6, 0.88);
  lg->SetBorderSize(0);
  lg->SetTextSize(0.04);
  keep.push_back(lg);
  const int color[kNYCut + 1] = {kBlack, kGreen + 2, kRed + 1};
  for (int k = 0; k <= kNYCut; ++k) {
    TH2D* m = k == 0 ? f->Get<TH2D>("mig0") : f->Get<TH2D>(TString::Format("migY%d_0", k - 1));
    TH1D* st = new TH1D(TString::Format("stab%d", k), ";x_{K} (true);stability (true e^{-})", kNX, kXKEdges.data());
    for (int j = 0; j < kNX; ++j) {
      double row = 0;
      for (int i = 0; i <= kNX; ++i) {
        row += m->GetBinContent(i + 1, j + 1);
      }
      if (row > 0) {
        st->SetBinContent(j + 1, m->GetBinContent(j + 1, j + 1) / row);
      }
    }
    st->SetMinimum(0);
    st->SetMaximum(1.05);
    st->SetLineColor(color[k]);
    st->SetLineWidth(2);
    st->GetXaxis()->SetTitleSize(0.05);
    st->GetYaxis()->SetTitleSize(0.05);
    st->Draw(k == 0 ? "HIST" : "HIST same");
    keep.push_back(st);
    lg->AddEntry(st, TString::Format("y_{e} > %.2g", k == 0 ? yMin : kYCuts[k - 1]), "l");
  }
  lg->Draw();
}

// a log-log TH2 of the y figure with the diagonal (dashed) and the medians (red)
void DrawLogPanel(TH2D* h2, const char* title, bool diagonal, std::vector<TObject*>& keep) {
  gPad->SetLogz();
  gPad->SetRightMargin(0.13);
  gPad->SetLeftMargin(0.15);
  h2->GetYaxis()->SetTitleOffset(1.3);
  h2->SetTitle(title);
  h2->GetXaxis()->SetTitleSize(0.05);
  h2->GetYaxis()->SetTitleSize(0.05);
  h2->Draw("COLZ");
  TGraph* g = MedianGraph(h2);
  if (g->GetN() > 0) {
    g->Draw("L same");
  }
  keep.push_back(g);
  const double lo = h2->GetXaxis()->GetXmin();
  const double hi = h2->GetXaxis()->GetXmax();
  TLine* l = diagonal ? new TLine(lo, lo, hi, hi) : new TLine(lo, 0, hi, 0);
  l->SetLineStyle(2);
  l->Draw();
  keep.push_back(l);
  if (diagonal) {
    return;
  }
  TLine* v = new TLine(std::log10(kYLeak), h2->GetYaxis()->GetXmin(), std::log10(kYLeak), h2->GetYaxis()->GetXmax());
  v->SetLineStyle(3);
  v->Draw();
  keep.push_back(v);
}

// fraction of the band-selected true-e events kept with reco e and with the fixed reco e (windows A, B, C) vs the
// variable v (0: reconstructed x_K, 1: true-electron eta slice)
// (epName: "fixEp" truth ScFi cluster, "fixEpPos" position-matched; label: the legend's name of the fix)
void DrawFixKept(TFile* f, int v, const char* epName, const char* fixLabel, std::vector<TObject*>& keep) {
  TH1D* all = f->Get<TH1D>(TString::Format("fixAll%d", v));
  TH1D* chosen = f->Get<TH1D>(TString::Format("fixChosen%d", v));
  TH2D* ep = f->Get<TH2D>(TString::Format("%s%d", epName, v));
  const std::vector<FixWindow> w = FixWindows(FixPeak(f->Get<TH2D>(TString::Format("%s1", epName))));
  gPad->SetLeftMargin(0.15);
  gPad->SetGridy();
  if (v == 0) {
    gPad->SetLogx();
  }
  // drawn in this order: fixed (windows A, B, C; open markers), then reco e on top
  const int n = 4;
  TH1D* k[n];
  TString label[n];
  for (int j = 0; j < 3; ++j) {
    k[j] = FixKept(chosen, ep, w[j].lo, w[j].hi, TString::Format("%sFr%d_%d", epName, v, j));
    label[j] = TString::Format("%s, E/p %.2f-%.2f", fixLabel, w[j].lo, w[j].hi);
  }
  k[3] = (TH1D*)chosen->Clone(TString::Format("%sFr%d_3", epName, v));
  label[3] = "reco e^{-} (EICrecon)";
  const int color[n] = {kGreen + 2, kRed + 1, kMagenta + 1, kOrange + 1};
  const int marker[n] = {25, 26, 27, 20};
  TLegend* lg = new TLegend(v == 0 ? 0.2 : 0.45, 0.15, v == 0 ? 0.65 : 0.88, 0.42);
  lg->SetBorderSize(0);
  lg->SetTextSize(0.04);
  keep.push_back(lg);
  const char* xTitle = v == 0 ? "x_{K} (reconstructed, true e^{-})" : "#eta of the true e^{-}";
  for (int j = 0; j < n; ++j) {
    k[j]->Divide(k[j], all, 1, 1, "B");
    k[j]->SetTitle(TString::Format(";%s;fraction of the events kept", xTitle));
    k[j]->SetMinimum(0);
    k[j]->SetMaximum(1.05);
    k[j]->SetLineColor(color[j]);
    k[j]->SetMarkerColor(color[j]);
    k[j]->SetMarkerStyle(marker[j]);
    k[j]->SetMarkerSize(1.3);
    k[j]->SetLineWidth(2);
    k[j]->GetXaxis()->SetTitleSize(0.05);
    k[j]->GetYaxis()->SetTitleSize(0.05);
    if (v == 1) {
      for (int i = 0; i < kNSlice; ++i) {
        k[j]->GetXaxis()->SetBinLabel(i + 1, FixBinLabel(1, i));
      }
      k[j]->GetXaxis()->SetLabelSize(0.05);
    }
    k[j]->Draw(j == 0 ? "E1" : "E1 same");
    keep.push_back(k[j]);
    lg->AddEntry(k[j], label[j], "lp");
  }
  lg->Draw();
}

// ScFi E/p of the recoverable true-e tracks, all and in the barrel slice, with the windows (dashed: A, dotted: B,
// dash-dotted: upper edge of C)
void DrawFixEp(TFile* f, const char* epName, const char* xTitle, std::vector<TObject*>& keep) {
  TH2D* ep = f->Get<TH2D>(TString::Format("%s1", epName));
  const double peak = FixPeak(ep);
  const std::vector<FixWindow> w = FixWindows(peak);
  TH1D* p = ep->ProjectionY(TString::Format("%sProj", epName));
  TH1D* pb = ep->ProjectionY(TString::Format("%sProjBarrel", epName), 3, 3);
  p->Rebin(2);
  pb->Rebin(2);
  keep.push_back(p);
  keep.push_back(pb);
  gPad->SetLeftMargin(0.15);
  p->SetTitle(TString::Format(";%s;tracks", xTitle));
  p->SetLineColor(kBlack);
  p->SetLineWidth(2);
  p->GetXaxis()->SetTitleSize(0.05);
  p->GetYaxis()->SetTitleSize(0.05);
  p->Draw("HIST");
  pb->SetLineColor(kBlue + 1);
  pb->SetLineWidth(2);
  pb->Draw("HIST same");
  TLegend* lg = new TLegend(0.5, 0.55, 0.88, 0.75);
  lg->SetBorderSize(0);
  lg->SetTextSize(0.04);
  lg->AddEntry(p, "all #eta", "l");
  lg->AddEntry(pb, "-1.5 < #eta < -0.5", "l");
  lg->Draw();
  keep.push_back(lg);
  const double lim[5] = {w[0].lo, w[0].hi, w[1].lo, w[1].hi, w[2].hi};
  const int color[5] = {kGreen + 2, kGreen + 2, kRed + 1, kRed + 1, kMagenta + 1};
  const int style[5] = {2, 2, 3, 3, 4};
  for (int j = 0; j < 5; ++j) {
    TLine* l = new TLine(lim[j], 0, lim[j], p->GetMaximum());
    l->SetLineColor(color[j]);
    l->SetLineStyle(style[j]);
    l->SetLineWidth(2);
    l->Draw();
    keep.push_back(l);
  }
  TLatex* t = new TLatex(0.5, 0.82, TString::Format("peak (-1.5 < #eta < -0.5): %.2f", peak));
  t->SetNDC();
  t->SetTextFont(42);
  t->SetTextSize(0.04);
  t->Draw();
  keep.push_back(t);
}

void Plot(const char* input, const char* output)
{
  TFile* f = TFile::Open(input);
  if (!f || f->IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  gStyle->SetOptStat(0);
  const TString title = f->Get<TNamed>("title")->GetTitle();
  std::vector<TObject*> keep;
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.019);
  tl.SetTextFont(62);

  // ===== Figure 1: electron identification =====
  {
    TCanvas c("c1", "", 1800, 1100);
    tl.DrawLatex(0.5, 0.975, title + ": scattered-electron identification (signal events)");
    TPad pm("pm1", "", 0, 0, 1, 0.95);
    pm.Draw();
    pm.Divide(3, 2);
    // 1. true electron eta
    pm.cd(1);
    TH1D* etaSig = f->Get<TH1D>("etaSig");
    etaSig->SetLineColor(kBlack);
    etaSig->SetLineWidth(2);
    etaSig->SetTitle("true scattered e^{-}, signal events");
    etaSig->GetXaxis()->SetTitleSize(0.05);
    etaSig->Draw("HIST");
    // 2. true electron energy
    pm.cd(2);
    TH1D* eSig = f->Get<TH1D>("eSig");
    eSig->SetLineWidth(2);
    eSig->SetTitle("true scattered e^{-} energy (head-on frame), signal events");
    eSig->GetXaxis()->SetTitleSize(0.05);
    eSig->Draw("HIST");
    // 3. categories vs true eta
    pm.cd(3);
    DrawFractions(f, kSignal, kVarEta, "#eta of the true scattered e^{-}", false, keep, 0.62, 0.3, 0.95, 0.72);
    // 4. categories vs true x_K
    pm.cd(4);
    DrawFractions(f, kSignal, kVarXK, "x_{K} (true)", true, keep);
    // 5. categories vs true Q2
    pm.cd(5);
    DrawFractions(f, kSignal, kVarQ2, "Q^{2} (true) [GeV^{2}]", true, keep);
    // 6. E/p per eta slice
    pm.cd(6);
    const int col[kNSlice] = {kBlue + 1, kGreen + 2, kOrange + 1, kRed + 1};
    TLegend* lg = new TLegend(0.5, 0.6, 0.9, 0.88);
    lg->SetBorderSize(0);
    lg->SetTextSize(0.035);
    keep.push_back(lg);
    double yMax = 0;
    std::vector<TH1D*> eps;
    for (int k = 0; k < kNSlice; ++k) {
      TH1D* e = f->Get<TH1D>(TString::Format("ep%d", k));
      if (e->Integral() > 0) {
        e->Scale(1. / e->Integral());
      }
      yMax = std::max(yMax, e->GetMaximum());
      eps.push_back(e);
    }
    for (int k = 0; k < kNSlice; ++k) {
      eps[k]->SetLineColor(col[k]);
      eps[k]->SetLineWidth(2);
      eps[k]->SetMaximum(1.15 * yMax);
      eps[k]->SetTitle("E/p of the true e^{-} (first ECal cluster)");
      eps[k]->GetXaxis()->SetTitleSize(0.05);
      eps[k]->Draw(k == 0 ? "HIST" : "HIST same");
      lg->AddEntry(eps[k], TString::Format("%s (%.0f)", kSliceName[k], eps[k]->GetEntries()), "l");
    }
    lg->Draw();
    for (double cut : {kEpMin, kEpMax}) {
      TLine* l = new TLine(cut, 0, cut, 1.15 * yMax);
      l->SetLineStyle(2);
      l->Draw();
      keep.push_back(l);
    }
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_eid.png");
    gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
    c.SaveAs(TString(output) + "_eid.pdf");
  }

  // ===== Figure 2: x_K migration =====
  {
    TCanvas c("c2", "", 1800, 1100);
    tl.DrawLatex(0.5, 0.975, title + ": x_{K} migration of the selected signal (band selection)");
    TPad pm("pm2", "", 0, 0, 1, 0.95);
    pm.Draw();
    pm.Divide(3, 2);
    pm.cd(1);
    DrawMigration(f->Get<TH2D>("mig0"), "true e", keep);
    pm.cd(2);
    DrawMigration(f->Get<TH2D>("mig1"), "reco e", keep);
    pm.cd(3);
    DrawFractions(f, kSelected, kVarXK, "x_{K} (reconstructed, true e)", true, keep, 0.62, 0.3, 0.95, 0.72);
    pm.cd(4);
    DrawRatioPanel(f->Get<TH2D>("rx"), "x(reco)/x(true), true e (red: median)", keep);
    pm.cd(5);
    DrawRatioPanel(f->Get<TH2D>("rl"), "(1-x_{L,true})/(1-x_{L,reco}) (red: median)", keep);
    pm.cd(6);
    gPad->SetLogz();
    gPad->SetRightMargin(0.13);
    TH2D* xl = f->Get<TH2D>("xlRes");
    xl->SetTitle("x_{L} resolution of the #Lambda candidate (red: median)");
    xl->GetXaxis()->SetTitleSize(0.05);
    xl->GetYaxis()->SetTitleSize(0.05);
    xl->Draw("COLZ");
    TGraph* g = MedianGraph(xl);
    if (g->GetN() > 0) {
      g->Draw("L same");
    }
    keep.push_back(g);
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_mig.png");
    gStyle->SetLineScalePS(1.5);
    c.SaveAs(TString(output) + "_mig.pdf");
  }

  // ===== Figure 3: y of the selected signal (only if the fill had it: since 2026-12-23) =====
  if (f->Get<TH2D>("yy0")) {
    const double yMin = f->Get<TParameter<double>>("yMin") ? f->Get<TParameter<double>>("yMin")->GetVal() : 0.05;
    TCanvas c("c3", "", 1800, 1100);
    tl.DrawLatex(0.5, 0.975, title + ": y of the selected signal (band selection)");
    TPad pm("pm3", "", 0, 0, 1, 0.95);
    pm.Draw();
    pm.Divide(3, 2);
    pm.cd(1);
    DrawLogPanel(f->Get<TH2D>("yy0"), "y_{e} vs true y, true e^{-} (red: median)", true, keep);
    pm.cd(2);
    DrawLogPanel(f->Get<TH2D>("yy1"), "y_{e} vs true y, reconstructed e^{-} (red: median)", true, keep);
    pm.cd(3);
    DrawLogPanel(f->Get<TH2D>("rxy0"), "x(reco)/x(true) vs true y, true e^{-} (dotted: y = 0.05)", false, keep);
    pm.cd(4);
    DrawLogPanel(f->Get<TH2D>("qq0"), "Q^{2}_{e} vs true Q^{2}, true e^{-} (red: median)", true, keep);
    pm.cd(5);
    DrawLowYFraction(f, "lowYTrue", "x_{K} (true)", keep);
    pm.cd(6);
    DrawYCutStability(f, yMin, keep);
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_y.png");
    gStyle->SetLineScalePS(1.5);
    c.SaveAs(TString(output) + "_y.pdf");
  }

  // ===== Figure 4: reco e vs fixed reco e (only if the fill had it: since 2026-12-23) =====
  if (f->Get<TH2D>("fixEp0")) {
    // top row: ScFi cluster by truth; bottom row (if filled, since 2026-12-23): by position (realistic)
    const bool withPos = f->Get<TH2D>("fixEpPos0") != nullptr;
    TCanvas c("c4", "", 1800, withPos ? 1150 : 620);
    tl.SetTextSize(withPos ? 0.019 : 0.03);
    tl.DrawLatex(0.5, withPos ? 0.975 : 0.955,
                 title + ": events kept with reco e^{-} and with the fixed reco e^{-} (band selection, true e^{-})");
    TPad pm("pm4", "", 0, 0, 1, withPos ? 0.95 : 0.9);
    pm.Draw();
    pm.Divide(3, withPos ? 2 : 1);
    pm.cd(1);
    DrawFixKept(f, 0, "fixEp", "truth ScFi", keep);
    pm.cd(2);
    DrawFixKept(f, 1, "fixEp", "truth ScFi", keep);
    pm.cd(3);
    DrawFixEp(f, "fixEp", "E_{ScFi} / p_{track} (largest truth ScFi cluster)", keep);
    if (withPos) {
      pm.cd(4);
      DrawFixKept(f, 0, "fixEpPos", "position ScFi", keep);
      pm.cd(5);
      DrawFixKept(f, 1, "fixEpPos", "position ScFi", keep);
      pm.cd(6);
      DrawFixEp(f, "fixEpPos", "E_{ScFi} / p_{track} (position-matched ScFi cluster)", keep);
    }
    PrintFix(f, 0, "(d1) band-selected signal with the true e, per RECONSTRUCTED x_K bin: kept with reco e and with the fixed "
                   "reco e (recoverable = no cluster and no electron chosen; in brackets: of those, with a ScFi cluster)");
    PrintFix(f, 1, "(d2) the same per true-electron eta slice (head-on frame)");
    if (withPos) {
      PrintFixMatch(f);
    }
    fflush(stdout);   // the tables before ROOT's own messages of SaveAs (stderr) in the .txt
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_fix.png");
    gStyle->SetLineScalePS(1.5);
    c.SaveAs(TString(output) + "_fix.pdf");
  }
  for (auto* o : keep) {
    delete o;
  }
}

}  // namespace

// ===== Main: fill or plot =====
void kaon_band_diagnostics(const char* mode, const char* input, const char* output, double xLMin = 0.6,
                           double yMin = 0.05, double yMax = 0.95, double mWin = 0.010, double minRatio = 2.5)
{
  if (TString(mode) == "fill") {
    Fill(input, output, xLMin, yMin, yMax, mWin, minRatio);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
