// kaon_kinematics.C
//
// Kaon structure function: DIS kinematics (x, Q2, y) and x_K = x / (1 - x_L) for Lambda-tagged DIS events (Pythia8,
// scripts/gen/), EICrecon#3116 output.
//
// Frame: our samples are Pythia head-on events boosted by ddsim --crossingAngleBoost -0.025, a pure Lorentz boost along x
//   that tilts BOTH beams (beam e- px/|pz| = -0.025; in the ePIC campaign files, made with the afterburner, the electron
//   beam is along -z). EICrecon's InclusiveKinematics* and HadronicFinalState put the beams into the ePIC frame and are
//   therefore wrong for our samples. Here every event is boosted back by beta_x = -(px / E) of the summed true beams
//   (MCParticles, generatorStatus 4), which restores the head-on frame exactly (beam |px| < 1e-10 GeV afterwards).
//
// Methods (head-on frame, proton along +z, electron along -z, theta = scattered-electron angle):
//   electron  Q2 = 2 Ee E' (1 + cos theta), y = 1 - E' (1 - cos theta) / (2 Ee)
//   JB        y = Sigma_h / (2 Ee), Q2 = pT_h^2 / (1 - y)
//   DA        hadron angle gamma from (pT_h, Sigma_h); y, Q2 from gamma and theta only
//   Sigma     y = Sigma_h / (Sigma_h + E' (1 - cos theta)), Q2 = E'^2 sin^2 theta / (1 - y)
//   eSigma    Q2 from the electron, x from Sigma
//   hybrid    DA if its y < yHybrid (default 0.05), else electron
//   x = Q2 / (s y) in all cases. Sigma_h = sum (E - pz), pT_h = |sum pT| of the hadronic final state.
// Inputs: scattered electron = the reconstructed charged particle EICrecon uses for InclusiveKinematicsElectron
//   (ScatteredElectronsTruth: truth-matched track; electron mass), or with electron = "reco" the one found without truth
//   (KaonKin.h PickElectron); hadronic final state = all ReconstructedParticles (tracks + ECal clusters, no HCal) except
//   that electron.
// True kinematics: beams and MCScatteredElectrons (identical to InclusiveKinematicsTruth[Bare], checked).
// Closure: the same formulas on the generated final state reproduce the true x (up to -6% at y < 0.01: the proton-mass
//   term in sum(E - pz) is neglected).
//
// Lambda: generated = B0-direction Lambda (5.5-20 mrad from the proton beam) with x_L > xLMin;
//   reconstructed (no truth) = forward (+,-) pair of hit-seeded tracks (beam-frame theta < 30 mrad), + as proton, - as
//   pi-, p(+)/p(-) > minRatio, x_L(pair) > xLMin, |M - M_Lambda| < mWin; per event the pair closest to the Lambda mass.
//   Signal = both tracks from the same Lambda -> p pi- (truth label).
//   x_L = p_z(beam frame) / E_p, E_p from the file name (9x130, 10x100, 5x41, else 275 GeV).
//
// Two steps (mode):
//   fill: reads the events once, prints, and saves every histogram, graph and number of the plots to <output>.root;
//   plot: reads only that .root file and draws the plots (seconds).
// Creates
//   fill: <output>.root (and the printout, on the screen)
//   plot: <output>.png, <output>.pdf (4 x 2) and <output>_xK.png, <output>_xK.pdf (3 x 2: x_K distributions, reco vs
//         true, resolution per method, x_K vs Q2)
// Usage (from the repository top; normally run through scripts/make_results.sh, sections 11 to 14):
//   root -l -b -q 'macros/kaon/kaon_kinematics.C+("fill","/eos/user/g/gninio/eic/lambda_dis_9x130/dis_lambda_9x130_old_s40?.eicreconpr3116.edm4eic.root","results/11_kaon_sf/kin_9x130_old")' > results/11_kaon_sf/kin_9x130_old.txt
//   root -l -b -q 'macros/kaon/kaon_kinematics.C+("plot","results/11_kaon_sf/kin_9x130_old.root","results/11_kaon_sf/kin_9x130_old")'
// Arguments
//   mode               "fill" or "plot"
//   input              fill: comma-separated list of EICrecon output files or patterns; plot: the .root file of the fill
//   output             output name without extension
//   (fill only)
//   xLMin              x_L cut (generated Lambda and candidate pair)
//   minRatio, mWin     p(+)/p(-) cut and mass window [GeV] of the candidate pair
//   yHybrid            DA / electron switch of the hybrid method
//   yMin               cut on the reconstructed y_DA of the candidates (and on the true y in the x_K figure)
//   electron           "truth" (ScatteredElectronsTruth track) or "reco" (found without truth)
// This macro keeps local copies of the KaonKin.h names (kMassElectron, Kin, Methods, ...): do not load it in the same
// ROOT session as kaon_sensitivity.C.
#include "../common/LambdaB0.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TLorentzVector.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TPaveText.h"
#include "KaonKin.h"
#include "SampleTitle.h"
#include "TGraph.h"
#include "TF1.h"
#include "TMarker.h"
#include "TFile.h"
#include "TNamed.h"
#include "TParameter.h"
#include <cstdio>

namespace {

// ===== Constants (local copies of KaonKin.h) =====
const double kMassElectron = 0.000511;             // GeV
const unsigned int kColRecoCharged = 0x538857ff;   // podio collection ID of ReconstructedChargedParticles
enum { kE, kJB, kDA, kSig, kESig, kHyb, kNM };
const char* kMName[kNM] = {"electron", "JB", "DA", "Sigma", "eSigma", "hybrid"};

// ===== Kinematics (local copies of KaonKin.h) =====
struct Kin {
  double Q2 = -1;    // GeV^2
  double x = -1;
  double y = -1;
  bool ok = false;   // valid result
};

// All methods; e = scattered electron, S = Sigma_h, pt = pT_h (head-on frame); Ee, s of the beams
void Methods(const TLorentzVector& e, double S, double pt, double Ee, double s, double yHybrid, Kin k[kNM]) {
  for (int m = 0; m < kNM; ++m) {
    k[m] = Kin();
  }
  double ePrime = e.E();   // scattered-electron energy
  double cosTh = std::cos(e.Theta());
  double sinTh = std::sin(e.Theta());
  // common final step: validity and x = Q2 / (s y)
  auto finish = [&](Kin& q) {
    q.ok = q.ok && q.y > 0 && q.y < 1 && q.Q2 > 0;
    if (q.ok) {
      q.x = q.Q2 / (s * q.y);
    }
  };

  // electron
  k[kE].Q2 = 2 * Ee * ePrime * (1 + cosTh);
  k[kE].y = 1 - ePrime * (1 - cosTh) / (2 * Ee);
  k[kE].ok = true;
  finish(k[kE]);

  if (S > 0 && pt > 0) {
    // Jacquet-Blondel
    k[kJB].y = S / (2 * Ee);
    k[kJB].Q2 = pt * pt / (1 - k[kJB].y);
    k[kJB].ok = k[kJB].y < 1;
    finish(k[kJB]);

    // double angle
    double tanHalfGamma = std::tan(0.5 * std::acos((pt * pt - S * S) / (pt * pt + S * S)));
    double tanHalfTheta = std::tan(0.5 * e.Theta());
    k[kDA].y = tanHalfGamma / (tanHalfGamma + tanHalfTheta);
    k[kDA].Q2 = 4 * Ee * Ee / tanHalfTheta / (tanHalfGamma + tanHalfTheta);
    k[kDA].ok = true;
    finish(k[kDA]);

    // Sigma
    k[kSig].y = S / (S + ePrime * (1 - cosTh));
    k[kSig].Q2 = ePrime * ePrime * sinTh * sinTh / (1 - k[kSig].y);
    k[kSig].ok = true;
    finish(k[kSig]);

    // eSigma: Q2 from the electron, x from Sigma
    if (k[kSig].ok && k[kE].Q2 > 0) {
      k[kESig].Q2 = k[kE].Q2;
      k[kESig].x = k[kSig].x;
      k[kESig].y = k[kE].Q2 / (s * k[kSig].x);
      k[kESig].ok = true;
    }
  }

  // hybrid: DA at low y, else electron
  k[kHyb] = (k[kDA].ok && k[kDA].y < yHybrid) ? k[kDA] : k[kE];
}

// ===== Helpers =====
// "median [16%, 84%]" of a sample
TString Spread(std::vector<double> v) {
  if (v.size() < 3) {
    return TString::Format("n=%zu", v.size());
  }
  std::sort(v.begin(), v.end());
  auto quantile = [&](double f) {
    return v[(size_t)(f * (v.size() - 1))];
  };
  return TString::Format("%+.2f [%+.2f, %+.2f]", quantile(0.5), quantile(0.16), quantile(0.84));
}

// median (upper middle element) of a sample, 0 if empty
double Median(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v.empty() ? 0. : v[v.size() / 2];
}

// n + 1 logarithmically spaced bin edges from lo to hi
std::vector<double> LogBins(int n, double lo, double hi) {
  std::vector<double> b(n + 1);
  for (int i = 0; i <= n; ++i) {
    b[i] = lo * std::pow(hi / lo, double(i) / n);
  }
  return b;
}

// median of a histogram's content, each entry placed at its bin centre (bin contents taken as integer counts)
double HistMedian(const TH1D& h) {
  std::vector<double> v;
  for (int b = 1; b <= h.GetNbinsX(); ++b) {
    for (int i = 0; i < h.GetBinContent(b); ++i) {
      v.push_back(h.GetBinCenter(b));
    }
  }
  return Median(v);
}

// Lambda candidate without truth: among the forward reconstructed particles (beam-frame theta < thFwd), the (+,-)
// pair (+ as proton, - as pi-) with p(+)/p(-) > minRatio and x_L(pair) > xLMin closest to the Lambda mass, within mWin.
// Sets iProton, iPion (both -1 if none).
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

// line colour, width 2 and style of a histogram
void LineH(TH1D& h, int col, int sty = 1) {
  h.SetLineColor(col);
  h.SetLineWidth(2);
  h.SetLineStyle(sty);
}

// ===== Saved numbers (<outbase>.root) =====
// counter, real number and text saved to the current directory
void SaveCount(const char* name, long value) {
  TParameter<Long64_t>(name, value).Write();
}

void SaveNumber(const char* name, double value) {
  TParameter<double>(name, value).Write();
}

void SaveText(const char* name, const TString& text) {
  TNamed(name, text.Data()).Write();
}

// the same read back from a file
long ReadCount(TFile& file, const char* name) {
  return (long)file.Get<TParameter<Long64_t>>(name)->GetVal();
}

double ReadNumber(TFile& file, const char* name) {
  return file.Get<TParameter<double>>(name)->GetVal();
}

TString ReadText(TFile& file, const char* name) {
  return file.Get<TNamed>(name)->GetTitle();
}

// object read back from a file
template <class T>
T& ReadObject(TFile& file, const char* name) {
  return *file.Get<T>(name);
}

// ===== Plot: the two figures from the .root file of the fill (input); output = name without extension =====
void Plot(const char* input, const char* output)
{
  // --- 1. Objects and numbers saved by the fill step
  TFile file(input);
  if (file.IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  TH2D& hQx = ReadObject<TH2D>(file, "hQx");
  TH2D& hQxR = ReadObject<TH2D>(file, "hQxR");
  TH1D& hY = ReadObject<TH1D>(file, "hY");
  TH1D& hYR = ReadObject<TH1D>(file, "hYR");
  TH1D& hdQ = ReadObject<TH1D>(file, "hdQ");
  TH1D& hdQe = ReadObject<TH1D>(file, "hdQe");
  TH2D& hdXyE = ReadObject<TH2D>(file, "hdXyE");
  TH2D& hdXyD = ReadObject<TH2D>(file, "hdXyD");
  TH1D& hXK = ReadObject<TH1D>(file, "hXK");
  TH1D& hXKR = ReadObject<TH1D>(file, "hXKR");
  TH1D& hXKRS = ReadObject<TH1D>(file, "hXKRS");
  TH1D& hXKg = ReadObject<TH1D>(file, "hXKg");
  TH1D& hXKgY = ReadObject<TH1D>(file, "hXKgY");
  TH1D& hXKs = ReadObject<TH1D>(file, "hXKs");
  TH1D& hXKsC = ReadObject<TH1D>(file, "hXKsC");
  TH1D& hXKrH = ReadObject<TH1D>(file, "hXKrH");
  TH1D& hXKrE = ReadObject<TH1D>(file, "hXKrE");
  TH1D& hXKrD = ReadObject<TH1D>(file, "hXKrD");
  TH1D& hXKtC = ReadObject<TH1D>(file, "hXKtC");
  TH1D* hdXKm[3] = {&ReadObject<TH1D>(file, "hdXKm0"), &ReadObject<TH1D>(file, "hdXKm1"), &ReadObject<TH1D>(file, "hdXKm2")};
  TH2D& hXKQ = ReadObject<TH2D>(file, "hXKQ");
  TH1D& hdXKh = ReadObject<TH1D>(file, "hdXKh");
  TH1D& hdXKe = ReadObject<TH1D>(file, "hdXKe");
  TGraph& g1 = ReadObject<TGraph>(file, "gPass");
  TGraph& g2 = ReadObject<TGraph>(file, "gFail");
  TGraph& g3 = ReadObject<TGraph>(file, "gCand");
  const TString title = ReadText(file, "title");
  const TString titleXK = ReadText(file, "titleXK");
  const double xLMin = ReadNumber(file, "xLMin");
  const double yMin = ReadNumber(file, "yMin");
  const long nEv = ReadCount(file, "nEv");
  const long nScat = ReadCount(file, "nScat");
  const long nSel = ReadCount(file, "nSel");
  const long nSelY0 = ReadCount(file, "nSelY0");
  const long nCand = ReadCount(file, "nCand");
  const long nCandSig = ReadCount(file, "nCandSig");
  const long nCandCut = ReadCount(file, "nCandCut");
  const long nCandCutSig = ReadCount(file, "nCandCutSig");
  const int ny = 5;   // true y bins
  TString yBin[ny];
  TString spreadXE[ny];
  TString spreadXDA[ny];
  for (int k = 0; k < ny; ++k) {
    yBin[k] = ReadText(file, Form("yBin%d", k));
    spreadXE[k] = ReadText(file, Form("spreadX_electron_y%d", k));
    spreadXDA[k] = ReadText(file, Form("spreadX_DA_y%d", k));
  }
  const TString spreadXKE = ReadText(file, "spreadXK_electron");
  const TString spreadXKDA = ReadText(file, "spreadXK_DA");
  const TString spreadXKHyb = ReadText(file, "spreadXK_hybrid");

  // ===== Figure 1: DIS kinematics (4 x 2) =====
  gStyle->SetOptStat(0);
  TCanvas c("c", "", 2600, 1250);
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.028);
  tl.SetTextFont(62);
  tl.DrawLatex(0.5, 0.97, title);
  TPad pm("pm", "", 0, 0, 1, 0.94);
  pm.Draw();
  pm.Divide(4, 2);

  // --- 1. x, Q2 of the events with a high-x_L Lambda; boxes: with a candidate
  pm.cd(1);
  gPad->SetLogx();
  gPad->SetLogy();
  gPad->SetRightMargin(0.13);
  hQx.Draw("colz");
  hQxR.SetLineColor(kRed);
  hQxR.Draw("box same");
  TLegend l1(0.14, 0.8, 0.6, 0.88);
  l1.SetBorderSize(0);
  l1.AddEntry(&hQxR, "#Lambda candidate reconstructed", "f");
  l1.Draw();

  // --- 2. true y
  pm.cd(2);
  gPad->SetLogx();
  hY.SetLineColor(kBlack);
  hY.SetLineWidth(2);
  hYR.SetLineColor(kRed);
  hYR.SetLineWidth(2);
  hY.SetMinimum(0);
  hY.Draw("hist");
  hYR.Draw("hist same");
  TLegend l2(0.14, 0.75, 0.6, 0.88);
  l2.SetBorderSize(0);
  l2.AddEntry(&hY, "generated", "l");
  l2.AddEntry(&hYR, "#Lambda candidate reconstructed", "l");
  l2.Draw();

  // --- 3. x_K: true and candidates
  pm.cd(3);
  hXK.SetLineColor(kBlack);
  hXK.SetLineWidth(2);
  hXKR.SetLineColor(kRed);
  hXKR.SetLineWidth(2);
  hXKRS.SetLineColor(kGreen + 2);
  hXKRS.SetLineWidth(2);
  hXK.SetMinimum(0);
  hXK.Draw("hist");
  hXKR.Draw("hist same");
  hXKRS.Draw("hist same");
  TLegend l3(0.14, 0.72, 0.62, 0.88);
  l3.SetBorderSize(0);
  l3.AddEntry(&hXK, "true (generated #Lambda)", "l");
  l3.AddEntry(&hXKR, "candidates, hybrid x", "l");
  l3.AddEntry(&hXKRS, "  of which signal", "l");
  l3.Draw();

  // --- 4. x_K resolution, hybrid and electron
  pm.cd(4);
  hdXKh.SetLineColor(kViolet + 1);
  hdXKh.SetLineWidth(2);
  hdXKe.SetLineColor(kBlue);
  hdXKe.SetLineWidth(2);
  hdXKh.SetMaximum(1.3 * std::max(hdXKh.GetMaximum(), hdXKe.GetMaximum()) + 1);
  hdXKh.Draw("hist");
  hdXKe.Draw("hist same");
  TLegend l4(0.12, 0.75, 0.62, 0.88);
  l4.SetBorderSize(0);
  l4.AddEntry(&hdXKh, TString::Format("hybrid, y_{DA} > %.2g", yMin), "l");
  l4.AddEntry(&hdXKe, TString::Format("electron, y_{DA} > %.2g", yMin), "l");
  l4.Draw();

  // --- 5. Q2 resolution, own and EICrecon
  pm.cd(5);
  hdQ.SetLineColor(kBlue);
  hdQ.SetLineWidth(2);
  hdQe.SetLineColor(kGray + 2);
  hdQe.SetLineWidth(2);
  hdQ.SetMaximum(1.15 * std::max(hdQ.GetMaximum(), hdQe.GetMaximum()));
  hdQ.Draw("hist");
  hdQe.Draw("hist same");
  TLegend l5(0.12, 0.75, 0.6, 0.88);
  l5.SetBorderSize(0);
  l5.AddEntry(&hdQ, "own (head-on frame from the true beams)", "l");
  l5.AddEntry(&hdQe, "EICrecon (ePIC beam frame assumed)", "l");
  l5.Draw();

  // --- 6. + 7. x resolution vs y, electron and DA
  pm.cd(6);
  gPad->SetRightMargin(0.13);
  hdXyE.Draw("colz");
  pm.cd(7);
  gPad->SetRightMargin(0.13);
  hdXyD.Draw("colz");

  // --- 8. numbers
  pm.cd(8);
  TPaveText t(0.03, 0.03, 0.97, 0.97, "NDC");
  t.SetFillColor(0);
  t.SetBorderSize(0);
  t.SetTextAlign(12);
  t.SetTextFont(42);
  t.SetTextSize(0.034);
  t.AddText(TString::Format("%ld events, scattered e^{-} found in %.1f%%", nEv, lb0::Pct(nScat, nEv)));
  t.AddText("x reco/true - 1, median [16%, 84%]:");
  for (int k = 0; k < ny; ++k) {
    t.AddText(TString::Format("  y %s: e %s, DA %s", yBin[k].Data(), spreadXE[k].Data(), spreadXDA[k].Data()));
  }
  t.AddText(TString::Format("x_{L} > %.2g #Lambda: %ld events, %ld with y < 0.01", xLMin, nSel, nSelY0));
  t.AddText(TString::Format("candidates %ld (signal %ld); y_{DA} > %.2g: %ld (%ld)", nCand, nCandSig, yMin, nCandCut, nCandCutSig));
  t.AddText(TString::Format("x_{K} hybrid, y_{DA} > %.2g: %s", yMin, spreadXKHyb.Data()));
  t.Draw();
  lb0::SpaceTitles(&c);
  c.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(output) + ".pdf");

  // ===== Figure 2: x_K (3 x 2) =====
  TCanvas c2("c2", "", 2100, 1250);
  TLatex t2;
  t2.SetNDC();
  t2.SetTextAlign(22);
  t2.SetTextSize(0.028);
  t2.SetTextFont(62);
  t2.DrawLatex(0.5, 0.97, titleXK);
  TPad p2("p2", "", 0, 0, 1, 0.94);
  p2.Draw();
  p2.Divide(3, 2);

  // --- 1. generated and reconstructed (at true x_K)
  p2.cd(1);
  LineH(hXKg, kBlack);
  LineH(hXKgY, kGray + 2, 2);
  LineH(hXKs, kRed);
  LineH(hXKsC, kGreen + 2);
  hXKg.SetMinimum(0);
  hXKg.Draw("hist");
  hXKgY.Draw("hist same");
  hXKs.Draw("hist same");
  hXKsC.Draw("hist same");
  TLegend k1(0.4, 0.66, 0.88, 0.88);
  k1.SetBorderSize(0);
  k1.SetTextSize(0.035);
  k1.AddEntry(&hXKg, "generated", "l");
  k1.AddEntry(&hXKgY, TString::Format("generated, y > %.2g", yMin), "l");
  k1.AddEntry(&hXKs, "#Lambda reconstructed (signal), true x_{K}", "l");
  k1.AddEntry(&hXKsC, TString::Format("  and y_{DA} > %.2g", yMin), "l");
  k1.Draw();

  // --- 2. reconstructed x_K per method vs true, same candidates
  p2.cd(2);
  LineH(hXKtC, kGreen + 2);
  LineH(hXKrH, kViolet + 1);
  LineH(hXKrE, kBlue, 2);
  LineH(hXKrD, kOrange + 7, 2);
  hXKrH.SetMaximum(1.4 * std::max({hXKtC.GetMaximum(), hXKrH.GetMaximum(), hXKrE.GetMaximum(), hXKrD.GetMaximum()}) + 1);
  hXKrH.SetTitle(TString::Format("x_{K}, signal candidates with y_{DA} > %.2g;x_{K};candidates", yMin));
  hXKrH.Draw("hist");
  hXKtC.Draw("hist same");
  hXKrE.Draw("hist same");
  hXKrD.Draw("hist same");
  TLegend k2(0.13, 0.68, 0.55, 0.88);
  k2.SetBorderSize(0);
  k2.SetTextSize(0.035);
  k2.AddEntry(&hXKtC, "true", "l");
  k2.AddEntry(&hXKrH, "reco, hybrid", "l");
  k2.AddEntry(&hXKrE, "reco, electron", "l");
  k2.AddEntry(&hXKrD, "reco, DA", "l");
  k2.Draw();

  // --- 3. reco vs true, event by event
  p2.cd(3);
  TH2D fr("fr", "x_{K}, signal candidates;x_{K} (true);x_{K} (reco, hybrid)", 10, 0, 1, 10, 0, 1.5);
  fr.SetStats(0);
  fr.Draw();
  g1.SetMarkerStyle(20);
  g1.SetMarkerColor(kViolet + 1);
  g2.SetMarkerStyle(24);
  g2.SetMarkerColor(kGray + 2);
  if (g2.GetN()) {
    g2.Draw("P same");
  }
  if (g1.GetN()) {
    g1.Draw("P same");
  }
  TF1 diag("diag", "x", 0, 1);
  diag.SetLineColor(kBlack);
  diag.SetLineStyle(2);
  diag.Draw("same");
  TLegend k3(0.13, 0.76, 0.55, 0.88);
  k3.SetBorderSize(0);
  k3.SetTextSize(0.035);
  k3.AddEntry(&g1, TString::Format("y_{DA} > %.2g", yMin), "p");
  k3.AddEntry(&g2, TString::Format("y_{DA} #leq %.2g", yMin), "p");
  k3.Draw();

  // --- 4. resolution per method
  p2.cd(4);
  LineH(*hdXKm[0], kBlue);
  LineH(*hdXKm[1], kOrange + 7);
  LineH(*hdXKm[2], kViolet + 1);
  hdXKm[0]->SetMaximum(1.4 * std::max({hdXKm[0]->GetMaximum(), hdXKm[1]->GetMaximum(), hdXKm[2]->GetMaximum()}) + 1);
  hdXKm[0]->Draw("hist");
  hdXKm[1]->Draw("hist same");
  hdXKm[2]->Draw("hist same");
  TLegend k4(0.13, 0.7, 0.62, 0.88);
  k4.SetBorderSize(0);
  k4.SetTextSize(0.035);
  k4.AddEntry(hdXKm[0], "electron " + spreadXKE, "l");
  k4.AddEntry(hdXKm[1], "DA " + spreadXKDA, "l");
  k4.AddEntry(hdXKm[2], "hybrid " + spreadXKHyb, "l");
  k4.Draw();

  // --- 5. x_K vs Q2 (true) with the reconstructed candidates
  p2.cd(5);
  gPad->SetLogy();
  gPad->SetRightMargin(0.13);
  hXKQ.SetStats(0);
  hXKQ.Draw("colz");
  g3.SetMarkerStyle(24);
  g3.SetMarkerColor(kRed);
  if (g3.GetN()) {
    g3.Draw("P same");
  }
  TLegend k5(0.13, 0.8, 0.6, 0.88);
  k5.SetBorderSize(0);
  k5.SetTextSize(0.035);
  k5.AddEntry(&g3, "#Lambda reconstructed (signal)", "p");
  k5.Draw();

  // --- 6. numbers
  p2.cd(6);
  TPaveText t3(0.03, 0.03, 0.97, 0.97, "NDC");
  t3.SetFillColor(0);
  t3.SetBorderSize(0);
  t3.SetTextAlign(12);
  t3.SetTextFont(42);
  t3.SetTextSize(0.045);
  t3.AddText(TString::Format("%ld events, %ld with a B0-direction #Lambda at x_{L} > %.2g", nEv, nSel, xLMin));
  t3.AddText(TString::Format("  of which y > %.2g (true): %.0f", yMin, hXKgY.GetEntries()));
  t3.AddText(TString::Format("signal candidates %.0f; with y_{DA} > %.2g: %.0f", hXKs.GetEntries(), yMin, hXKsC.GetEntries()));
  t3.AddText(TString::Format("x_{K} reco/true - 1 (y_{DA} > %.2g), median [16%%, 84%%]:", yMin));
  t3.AddText("  electron " + spreadXKE);
  t3.AddText("  DA " + spreadXKDA);
  t3.AddText("  hybrid " + spreadXKHyb);
  t3.AddText(TString::Format("x_{K} true: generated median %.2f", HistMedian(hXKg)));
  t3.Draw();
  lb0::SpaceTitles(&c2);
  c2.SaveAs(TString(output) + "_xK.png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c2.SaveAs(TString(output) + "_xK.pdf");
}

// ===== Fill: printout and output file =====
void Fill(const char* files, const char* outbase, double xLMin, double minRatio, double mWin, double yHybrid,
          double yMin, const char* electron)
{
  using namespace lb0;
  const double thLo = 5.5;   // mrad, B0 direction
  const double thHi = 20;
  const double thFwd = 30;   // mrad, forward tracks
  TString fsn(files);
  const double Ep = fsn.Contains("9x130") ? 130 : fsn.Contains("10x100") ? 100 : fsn.Contains("5x41") ? 41 : 275;   // GeV
  auto XL = [&](const TVector3& p) {
    return BeamFrame(p).Z() / Ep;
  };

  // ===== Input =====
  TChain* ch = new TChain("events");
  TObjArray* list = fsn.Tokenize(",");
  for (auto* o : *list) {
    ch->Add(((TObjString*)o)->GetString());
  }
  TTreeReader r(ch);
  MCEvent ev(r);
  RecoEvent reco(r, Seeding("hit"));   // ReconstructedChargedParticles: also holds the scattered electron
  TTreeReaderArray<double> mcMass(r, "MCParticles.mass");
  TTreeReaderArray<int> mcScat(r, "MCScatteredElectrons_objIdx.index");
  TTreeReaderArray<int> scatIdx(r, "_InclusiveKinematicsElectron_scat.index");
  TTreeReaderArray<unsigned int> scatCol(r, "_InclusiveKinematicsElectron_scat.collectionID");
  TTreeReaderArray<float> rpx(r, "ReconstructedParticles.momentum.x");
  TTreeReaderArray<float> rpy(r, "ReconstructedParticles.momentum.y");
  TTreeReaderArray<float> rpz(r, "ReconstructedParticles.momentum.z");
  TTreeReaderArray<float> rpE(r, "ReconstructedParticles.energy");
  TTreeReaderArray<float> rq(r, "ReconstructedParticles.charge");
  TTreeReaderArray<int> eleIdx(r, "ReconstructedElectrons_objIdx.index");
  const bool recoE = TString(electron) == "reco";   // "reco": electron found without truth (KaonKin.h PickElectron)
  // newer EICrecon: InclusiveKinematicsTruth is only an index into InclusiveKinematicsTruthBare
  const TString truthKin = ch->GetBranch("InclusiveKinematicsTruthBare") ? "InclusiveKinematicsTruthBare" : "InclusiveKinematicsTruth";
  TTreeReaderArray<float> tQ2(r, truthKin + ".Q2");
  TTreeReaderArray<float> eQ2(r, "InclusiveKinematicsElectron.Q2");

  // ===== Bins, counters, samples =====
  const int ny = 5;
  const double yb[ny + 1] = {0, 0.01, 0.05, 0.2, 0.5, 1};   // true y bins
  auto YBin = [&](double y) {
    for (int k = 0; k < ny; ++k) {
      if (y >= yb[k] && y < yb[k + 1]) {
        return k;
      }
    }
    return -1;
  };
  // per method and true y bin
  std::vector<double> rX[kNM][ny];    // x reco/true - 1, all events
  std::vector<double> rQ[kNM][ny];    // Q2 reco/true - 1, all events
  std::vector<double> rXL[kNM][ny];   // x reco/true - 1, events with a high-x_L Lambda
  std::vector<double> gX[kNM][ny];    // closure: x on the generated final state / true - 1
  std::vector<double> eicQ[ny];       // EICrecon InclusiveKinematicsElectron Q2 reco/true - 1
  long nEv = 0;
  long nScat = 0;             // events with a scattered electron
  long nScatOther = 0;        // ScatteredElectronsTruth linked to another collection (skipped)
  long nTruthMismatch = 0;    // own true Q2 differs from InclusiveKinematicsTruth
  long nEvY[ny] = {0};
  long nFail[kNM][ny] = {{0}};   // no valid result
  double maxBeamPx = 0;
  // Lambda side
  long nSel = 0;              // events with a generated B0-direction Lambda at x_L > xLMin
  long nSelY[ny] = {0};
  long nCand = 0;             // events with a Lambda candidate
  long nCandSig = 0;
  long nCandY[ny] = {0};
  long nCandSigY[ny] = {0};
  long nCandCut = 0;          // ... and y_DA > yMin
  long nCandCutSig = 0;
  std::vector<double> dXK[kNM];      // x_K reco/true - 1, signal
  std::vector<double> dXKcut[kNM];   // ... with y_DA > yMin
  std::vector<double> dXL;           // x_L reco - true, signal

  // ===== Histograms =====
  auto bx = LogBins(30, 1e-4, 1);
  auto bq = LogBins(20, 1, 100);
  auto byy = LogBins(32, 1e-4, 1);
  // first figure
  TH2D hQx("hQx", TString::Format("events with a B0-direction #Lambda, x_{L} > %.2g (true);x (true);Q^{2} (true) [GeV^{2}]", xLMin), 30, bx.data(), 20, bq.data());
  TH2D hQxR("hQxR", "", 30, bx.data(), 20, bq.data());
  TH1D hY("hY", TString::Format("events with a B0-direction #Lambda, x_{L} > %.2g;y (true);events", xLMin), 32, byy.data());
  TH1D hYR("hYR", "", 32, byy.data());
  TH1D hdQ("hdQ", "Q^{2}, electron method, all events;Q^{2}_{reco} / Q^{2}_{true} - 1;events", 50, -0.5, 0.5);
  TH1D hdQe("hdQe", "", 50, -0.5, 0.5);
  TH2D hdXyE("hdXyE", "x, electron method, all events;log_{10} y (true);x_{reco} / x_{true} - 1", 20, -4, 0, 50, -1, 1);
  TH2D hdXyD("hdXyD", "x, double-angle method, all events;log_{10} y (true);x_{reco} / x_{true} - 1", 20, -4, 0, 50, -1, 1);
  TH1D hXK("hXK", "x_{K} = x / (1 - x_{L});x_{K};events", 20, 0., 1.);
  TH1D hXKR("hXKR", "", 20, 0., 1.);
  TH1D hXKRS("hXKRS", "", 20, 0., 1.);
  // x_K figure
  TH1D hXKg("hXKg", TString::Format("x_{K}, events with a B0-direction #Lambda (x_{L} > %.2g);x_{K} (true);events", xLMin), 20, 0., 1.);
  TH1D hXKgY("hXKgY", "", 20, 0., 1.);
  TH1D hXKs("hXKs", "", 20, 0., 1.);
  TH1D hXKsC("hXKsC", "", 20, 0., 1.);
  TH1D hXKrH("hXKrH", "x_{K}, signal candidates with y_{DA} > cut;x_{K};candidates", 20, 0., 1.);
  TH1D hXKrE("hXKrE", "", 20, 0., 1.);
  TH1D hXKrD("hXKrD", "", 20, 0., 1.);
  TH1D hXKtC("hXKtC", "", 20, 0., 1.);
  TH1D hdXKm[3] = {TH1D("hdXKm0", "x_{K} resolution, signal candidates, y_{DA} > cut;x_{K}^{reco} / x_{K}^{true} - 1;candidates", 20, -1, 1),
                   TH1D("hdXKm1", "", 20, -1, 1), TH1D("hdXKm2", "", 20, -1, 1)};   // electron, DA, hybrid
  TH2D hXKQ("hXKQ", TString::Format("x_{K} vs Q^{2} (true), B0-direction #Lambda, x_{L} > %.2g;x_{K} (true);Q^{2} (true) [GeV^{2}]", xLMin), 20, 0., 1., 20, bq.data());
  // reco vs true x_K (pass / fail the y cut); candidate (x_K, Q2) true
  std::vector<double> gT;
  std::vector<double> gR;
  std::vector<double> gTf;
  std::vector<double> gRf;
  std::vector<double> cXK;
  std::vector<double> cQ2;
  TH1D hdXKh("hdXKh", TString::Format("x_{K}, #Lambda candidates (signal);x_{K}^{reco} / x_{K}^{true} - 1;candidates"), 20, -1, 1);
  TH1D hdXKe("hdXKe", "", 20, -1, 1);

  // ===== Event loop =====
  while (r.Next()) {
    ++nEv;
    // --- 1. Beams and head-on frame
    TLorentzVector eb;
    TLorentzVector pb;
    kk::TrueBeams(ev, kMassProton, eb, pb);
    const TLorentzRotation toHeadOn = kk::HeadOnFrame(eb, pb);   // head-on frame for any beams (KaonKin.h)
    TLorentzVector ebHeadOn = eb;
    TLorentzVector pbHeadOn = pb;
    ebHeadOn.Transform(toHeadOn);
    pbHeadOn.Transform(toHeadOn);
    maxBeamPx = std::max({maxBeamPx, std::fabs(ebHeadOn.Px()), std::fabs(pbHeadOn.Px())});
    const double Ee = ebHeadOn.E();
    const double s = (eb + pb).M2();

    // --- 2. True kinematics (beams and MCScatteredElectrons)
    if (!mcScat.GetSize() || mcScat[0] < 0) {
      continue;
    }
    int im = mcScat[0];
    TLorentzVector et;
    et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kMassElectron);
    TLorentzVector q = eb - et;
    Kin kinTrue;
    kinTrue.Q2 = -q.M2();
    kinTrue.y = pb.Dot(q) / pb.Dot(eb);
    kinTrue.x = kinTrue.Q2 / (2 * pb.Dot(q));
    kinTrue.ok = kinTrue.Q2 > 0 && kinTrue.y > 0;
    if (!kinTrue.ok) {
      continue;
    }
    if (tQ2.GetSize() && std::fabs(tQ2[0] / kinTrue.Q2 - 1) > 1e-3) {
      ++nTruthMismatch;
    }
    int iy = YBin(kinTrue.y);
    if (iy < 0) {
      continue;
    }
    ++nEvY[iy];
    TLorentzVector etHeadOn = et;
    etHeadOn.Transform(toHeadOn);

    // --- 3. Closure: the methods on the generated final state
    {
      double sigmaH = 0;
      double sumPx = 0;
      double sumPy = 0;
      for (size_t i = 0; i < ev.pdg.GetSize(); ++i) {
        if (ev.status[i] != 1 || (int)i == im) {
          continue;
        }
        TLorentzVector v;
        v.SetXYZM(ev.px[i], ev.py[i], ev.pz[i], mcMass[i]);
        v.Transform(toHeadOn);
        sigmaH += v.E() - v.Pz();
        sumPx += v.Px();
        sumPy += v.Py();
      }
      Kin kinGen[kNM];
      Methods(etHeadOn, sigmaH, std::hypot(sumPx, sumPy), Ee, s, yHybrid, kinGen);
      for (int m = 0; m < kNM; ++m) {
        if (kinGen[m].ok) {
          gX[m][iy].push_back(kinGen[m].x / kinTrue.x - 1);
        }
      }
    }

    // --- 4. Generated B0-direction Lambda with x_L > xLMin (largest x_L)
    double xLTrue = -1;
    for (auto& L : ev.Lambdas()) {
      TVector3 pl = ev.P(L.idx);
      double th = BeamFrame(pl).Theta() * 1000;
      if (th < thLo || th > thHi || XL(pl) < xLMin) {
        continue;
      }
      xLTrue = std::max(xLTrue, XL(pl));
    }
    if (xLTrue > 0) {
      ++nSel;
      ++nSelY[iy];
      hQx.Fill(kinTrue.x, kinTrue.Q2);
      hY.Fill(kinTrue.y);
      hXK.Fill(kinTrue.x / (1 - xLTrue));
      double xKGen = kinTrue.x / (1 - xLTrue);
      hXKg.Fill(xKGen);
      if (kinTrue.y > yMin) {
        hXKgY.Fill(xKGen);
      }
      hXKQ.Fill(xKGen, kinTrue.Q2);
    }

    // --- 5. Reconstructed kinematics
    Kin kinReco[kNM];
    TVector3 e3;
    bool haveE = false;
    if (recoE) {
      int ke = kk::PickElectron(eleIdx, rpx, rpy, rpz, rq, toHeadOn);
      if (ke >= 0) {
        e3.SetXYZ(rpx[ke], rpy[ke], rpz[ke]);
        haveE = true;
      }
    } else {
      haveE = scatIdx.GetSize() && scatIdx[0] >= 0 && scatIdx[0] < reco.N();
      if (haveE && scatCol[0] != kColRecoCharged) {
        ++nScatOther;
        haveE = false;
      }
      if (haveE) {
        e3 = reco.P(scatIdx[0]);
      }
    }
    if (haveE) {
      ++nScat;
      double sigmaH = 0;
      double sumPx = 0;
      double sumPy = 0;
      kk::HadronicSums(rpx, rpy, rpz, rpE, e3, toHeadOn, sigmaH, sumPx, sumPy);
      TLorentzVector er;
      er.SetVectM(e3, kMassElectron);
      er.Transform(toHeadOn);
      Methods(er, sigmaH, std::hypot(sumPx, sumPy), Ee, s, yHybrid, kinReco);
      for (int m = 0; m < kNM; ++m) {
        if (!kinReco[m].ok) {
          ++nFail[m][iy];
          continue;
        }
        rX[m][iy].push_back(kinReco[m].x / kinTrue.x - 1);
        rQ[m][iy].push_back(kinReco[m].Q2 / kinTrue.Q2 - 1);
        if (xLTrue > 0) {
          rXL[m][iy].push_back(kinReco[m].x / kinTrue.x - 1);
        }
      }
      if (kinReco[kE].ok) {
        hdQ.Fill(kinReco[kE].Q2 / kinTrue.Q2 - 1);
        hdXyE.Fill(std::log10(kinTrue.y), kinReco[kE].x / kinTrue.x - 1);
      }
      if (kinReco[kDA].ok) {
        hdXyD.Fill(std::log10(kinTrue.y), kinReco[kDA].x / kinTrue.x - 1);
      }
      if (eQ2.GetSize()) {
        eicQ[iy].push_back(eQ2[0] / kinTrue.Q2 - 1);
        hdQe.Fill(eQ2[0] / kinTrue.Q2 - 1);
      }
    }

    // --- 6. Reconstructed Lambda candidate (no truth): best forward (+,-) pair in the mass window
    std::vector<int> mc = reco.BestMC();
    int iProton;
    int iPion;
    BestLambdaPair(reco, thFwd, Ep, xLMin, minRatio, mWin, iProton, iPion);
    if (iProton < 0) {
      continue;
    }
    int lambdaOfP = ev.LambdaOf(mc[iProton], 2212);
    int lambdaOfPi = ev.LambdaOf(mc[iPion], -211);
    bool sig = lambdaOfP >= 0 && lambdaOfP == lambdaOfPi;
    ++nCand;
    nCandSig += sig;
    ++nCandY[iy];
    nCandSigY[iy] += sig;
    hQxR.Fill(kinTrue.x, kinTrue.Q2);
    hYR.Fill(kinTrue.y);
    double xLReco = XL(reco.P(iProton) + reco.P(iPion));
    bool pass = kinReco[kDA].ok && kinReco[kDA].y > yMin;   // y cut on the reconstructed (DA) y
    if (pass) {
      ++nCandCut;
      nCandCutSig += sig;
    }
    if (kinReco[kHyb].ok) {
      hXKR.Fill(kinReco[kHyb].x / (1 - xLReco));
      if (sig) {
        hXKRS.Fill(kinReco[kHyb].x / (1 - xLReco));
      }
    }
    if (!sig) {
      continue;
    }

    // --- 7. Signal candidate: x_K and x_L resolution
    double xKTrue = kinTrue.x / (1 - XL(ev.P(lambdaOfP)));
    dXL.push_back(xLReco - XL(ev.P(lambdaOfP)));
    for (int m = 0; m < kNM; ++m) {
      if (kinReco[m].ok) {
        double d = kinReco[m].x / (1 - xLReco) / xKTrue - 1;
        dXK[m].push_back(d);
        if (pass) {
          dXKcut[m].push_back(d);
        }
      }
    }
    if (pass && kinReco[kHyb].ok) {
      hdXKh.Fill(kinReco[kHyb].x / (1 - xLReco) / xKTrue - 1);
    }
    hXKs.Fill(xKTrue);
    cXK.push_back(xKTrue);
    cQ2.push_back(kinTrue.Q2);
    if (kinReco[kHyb].ok) {
      (pass ? gT : gTf).push_back(xKTrue);
      (pass ? gR : gRf).push_back(kinReco[kHyb].x / (1 - xLReco));
    }
    if (pass) {
      hXKsC.Fill(xKTrue);
      hXKtC.Fill(xKTrue);
      if (kinReco[kHyb].ok) {
        hXKrH.Fill(kinReco[kHyb].x / (1 - xLReco));
        hdXKm[2].Fill(kinReco[kHyb].x / (1 - xLReco) / xKTrue - 1);
      }
      if (kinReco[kE].ok) {
        hXKrE.Fill(kinReco[kE].x / (1 - xLReco));
        hdXKm[0].Fill(kinReco[kE].x / (1 - xLReco) / xKTrue - 1);
      }
      if (kinReco[kDA].ok) {
        hXKrD.Fill(kinReco[kDA].x / (1 - xLReco));
        hdXKm[1].Fill(kinReco[kDA].x / (1 - xLReco) / xKTrue - 1);
      }
    }
    if (pass && kinReco[kE].ok) {
      hdXKe.Fill(kinReco[kE].x / (1 - xLReco) / xKTrue - 1);
    }
  }

  // ===== Printout =====
  printf("%s\n", files);
  printf("events %ld (E_p = %.0f GeV); head-on frame: beam |px| after the inverse boost < %.1e GeV\n", nEv, Ep, maxBeamPx);
  TString linkedElsewhere = nScatOther ? TString::Format(", %ld linked elsewhere (skipped)", nScatOther) : TString("");
  printf("scattered electron (%s) in %ld (%.1f%%)%s; own truth vs InclusiveKinematicsTruth: %ld events differ\n",
         recoE ? "found without truth" : "ScatteredElectronsTruth track", nScat, Pct(nScat, nEv), linkedElsewhere.Data(), nTruthMismatch);
  // closure
  printf("closure (methods on the generated final state), x/x_true - 1, median:\n");
  for (int k = 0; k < ny; ++k) {
    printf("  y %.2f-%.2f:", yb[k], yb[k + 1]);
    for (int m = 0; m < kNM; ++m) {
      printf("  %s %+.3f", kMName[m], Median(gX[m][k]));
    }
    printf("\n");
  }
  // x resolution, all events
  printf("x reco/true - 1, median [16%%, 84%%], all events (failed = no valid result):\n");
  printf("  %-10s %6s", "y (true)", "events");
  for (int m = 0; m < kNM; ++m) {
    printf(" | %-23s", kMName[m]);
  }
  printf("\n");
  for (int k = 0; k < ny; ++k) {
    printf("  %.2f-%.2f  %6ld", yb[k], yb[k + 1], nEvY[k]);
    for (int m = 0; m < kNM; ++m) {
      printf(" | %-23s", Spread(rX[m][k]).Data());
    }
    printf("\n");
  }
  printf("  failed:          ");
  for (int m = 0; m < kNM; ++m) {
    long failed = 0;
    for (int k = 0; k < ny; ++k) {
      failed += nFail[m][k];
    }
    printf(" | %-23ld", failed);
  }
  // Q2 resolution, all events
  printf("\nQ2 reco/true - 1, median [16%%, 84%%], all events (EICrecon = its electron method, ePIC frame assumed):\n");
  printf("  %-10s", "y (true)");
  for (int m : {kE, kDA, kSig, kESig}) {
    printf(" | %-23s", kMName[m]);
  }
  printf(" | %-23s\n", "EICrecon");
  for (int k = 0; k < ny; ++k) {
    printf("  %.2f-%.2f", yb[k], yb[k + 1]);
    for (int m : {kE, kDA, kSig, kESig}) {
      printf(" | %-23s", Spread(rQ[m][k]).Data());
    }
    printf(" | %-23s\n", Spread(eicQ[k]).Data());
  }
  // x resolution, events with a high-x_L Lambda
  printf("x reco/true - 1 for the events with a B0-direction Lambda at x_L > %.2f:\n", xLMin);
  for (int k = 0; k < ny; ++k) {
    printf("  %.2f-%.2f  %6ld", yb[k], yb[k + 1], nSelY[k]);
    for (int m = 0; m < kNM; ++m) {
      printf(" | %-23s", Spread(rXL[m][k]).Data());
    }
    printf("\n");
  }
  // Lambda candidates
  printf("Lambda candidates (hit seeding, +-%.0f MeV, x_L > %.2f): %ld, signal %ld; with y_DA > %.2f: %ld, signal %ld\n",
         mWin * 1000, xLMin, nCand, nCandSig, yMin, nCandCut, nCandCutSig);
  printf("  per true y bin:");
  for (int k = 0; k < ny; ++k) {
    printf("  %.2f-%.2f %ld (%ld)", yb[k], yb[k + 1], nCandY[k], nCandSigY[k]);
  }
  printf("\n");
  printf("  x_K reco/true - 1 (signal), all / with y_DA > %.2f:\n", yMin);
  for (int m = 0; m < kNM; ++m) {
    printf("    %-8s %-23s / %s\n", kMName[m], Spread(dXK[m]).Data(), Spread(dXKcut[m]).Data());
  }
  printf("  x_L reco - true (signal): %s\n", Spread(dXL).Data());

  // ===== Save (<outbase>.root) =====
  // titles of the two figures: sample and beam from the file names (SampleTitle.h): Pythia8 or Sullivan, afterburner,
  // beam energies
  const TString generator = kaontitle::Generator(fsn);
  TString beam = kaontitle::Beam(fsn, Ep);
  TString geometry = fsn.Contains("_old_") ? ", old B0 geometry" : fsn.Contains("_new_") ? ", new B0 geometry" : "";
  TString title = generator + ", " + beam + geometry + TString::Format(", x_{L} > %.2g: DIS kinematics and x_{K}", xLMin);
  TString titleXK = generator + ", " + beam + geometry + TString::Format(", x_{L} > %.2g: x_{K} = x / (1 - x_{L})", xLMin);
  TGraph gPass(gT.size(), gT.data(), gR.data());     // reco vs true x_K, y_DA > yMin
  TGraph gFail(gTf.size(), gTf.data(), gRf.data());  // reco vs true x_K, y_DA <= yMin
  TGraph gCand(cXK.size(), cXK.data(), cQ2.data());  // signal candidates: true x_K, Q2
  gPass.SetName("gPass");
  gFail.SetName("gFail");
  gCand.SetName("gCand");
  TFile out(TString(outbase) + ".root", "RECREATE");
  // --- 1. Histograms and graphs
  for (TH1* h : std::vector<TH1*>{&hQx, &hQxR, &hY, &hYR, &hdQ, &hdQe, &hdXyE, &hdXyD, &hXK, &hXKR, &hXKRS, &hXKg, &hXKgY,
                                  &hXKs, &hXKsC, &hXKrH, &hXKrE, &hXKrD, &hXKtC, &hdXKm[0], &hdXKm[1], &hdXKm[2], &hXKQ,
                                  &hdXKh, &hdXKe}) {
    h->Write();
  }
  gPass.Write();
  gFail.Write();
  gCand.Write();
  // --- 2. Numbers and text of the titles, legends and text boxes
  SaveText("title", title);
  SaveText("titleXK", titleXK);
  SaveNumber("xLMin", xLMin);
  SaveNumber("yMin", yMin);
  SaveCount("nEv", nEv);
  SaveCount("nScat", nScat);
  SaveCount("nSel", nSel);
  SaveCount("nSelY0", nSelY[0]);
  SaveCount("nCand", nCand);
  SaveCount("nCandSig", nCandSig);
  SaveCount("nCandCut", nCandCut);
  SaveCount("nCandCutSig", nCandCutSig);
  // "median [16%, 84%]" of x reco/true - 1 per true y bin (electron, DA) and of x_K reco/true - 1 with y_DA > yMin
  for (int k = 0; k < ny; ++k) {
    SaveText(Form("yBin%d", k), TString::Format("%.2f-%.2f", yb[k], yb[k + 1]));
    SaveText(Form("spreadX_electron_y%d", k), Spread(rX[kE][k]));
    SaveText(Form("spreadX_DA_y%d", k), Spread(rX[kDA][k]));
  }
  SaveText("spreadXK_electron", Spread(dXKcut[kE]));
  SaveText("spreadXK_DA", Spread(dXKcut[kDA]));
  SaveText("spreadXK_hybrid", Spread(dXKcut[kHyb]));
  out.Close();
}

}  // namespace

// ===== Main: fill or plot =====
void kaon_kinematics(const char* mode, const char* input, const char* output, double xLMin = 0.6, double minRatio = 2.5,
                     double mWin = 0.010, double yHybrid = 0.05, double yMin = 0.01, const char* electron = "truth")
{
  if (TString(mode) == "fill") {
    Fill(input, output, xLMin, minRatio, mWin, yHybrid, yMin, electron);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
