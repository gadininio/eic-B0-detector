// lambda_dis.C
//
// Lambda -> p pi- in the B0 for Lambda-tagged DIS (Pythia8 ep 18x275 or 9x130, Q2 > 1 GeV^2,
// scripts/gen/gen_dis_lambda.sh), with truth- and hit-seeded tracks (EICrecon#3116 build). Also runs on ePIC campaign
// RECO files (Lambdas decayed by the generator, campaign reconstruction).
//
// B0-direction Lambda: generated Lambda (generatorStatus 1, or 2 in campaign files) at 5.5-20 mrad from the proton beam
// (beam frame, crossing angle undone). For these, as for the particle gun (../common/LambdaB0.h):
//   decayed before the B0  p pi- decay at z < 5.8 m, per B0-direction Lambda
//   acceptance             accepted daughters (>= minLayers (3) B0 layers of own simulated hits) per p pi- decay
//   tracking efficiency    reconstructed / accepted daughters
//   fiducial efficiency    p, pi-, both reconstructed, for decays with both daughters accepted;
//                          acceptance(both) x eff(both, fiducial) = fiducial A x eff
//   acceptance x eff.      both daughters reconstructed, per p pi- decay (= A(both) x eff(both | accepted))
//   yield                  both daughters reconstructed, per B0-direction Lambda
// Mass: every (+,-) pair of FORWARD reconstructed particles (beam-frame theta < 30 mrad, i.e. B0 tracks; the central
// tracker starts at ~40 mrad), + as proton, - as pi-, p(+)/p(-) > minRatio (2.5) as in ../mass/lambda_mass_notruth.C.
// Truth only labels signal (both from the same Lambda -> p pi-).
//
// Kaon structure function (Sullivan region): xLMin > 0 keeps only B0-direction Lambdas with x_L = p_z(beam frame) / E_p
// > xLMin, and only (+,-) pairs whose summed momentum has x_L > xLMin (E_p from the file names: 9x130, 10x100, 5x41,
// else 275 GeV). The plot step then also writes <output>_xl_t.png: x_L and |t| = -(P_beam - P_Lambda)^2 of the selected Lambdas
// (generated and both daughters reconstructed, hit seeding) and the x_L, |t| resolution of the reconstructed Lambda
// (p + pi- momenta, Lambda mass).
//
// Two steps (mode):
//   fill: reads the events once, prints the numbers, and saves to <output>.root everything the figures need
//     (histograms, TEfficiency, the counters as TParameter<double>, minRatio, xLMin, and the figure title as TNamed);
//   plot: reads only that .root file and draws the figures (seconds).
//
// Creates
//   fill: <output>.root (and the printout, on the screen)
//   plot: <output>.png, <output>.pdf (4 x 2 under a title naming the sample (from the file names); the last pad lists the
//         main numbers); with xLMin > 0 also <output>_xl_t.png, <output>_xl_t.pdf
// Usage (from the repository top; normally run through scripts/make_results.sh, sections 09, 11, 12, 13):
//   root -l -b -q 'macros/dis/lambda_dis.C+("fill","/eos/user/g/gninio/eic/lambda_dis/dis_lambda_new_s30?.eicreconpr3116.edm4eic.root","results/09_dis/dis_new")' > results/09_dis/dis_new.txt
//   root -l -b -q 'macros/dis/lambda_dis.C+("plot","results/09_dis/dis_new.root","results/09_dis/dis_new")'
// Arguments
//   mode        "fill" or "plot"
//   input       fill: comma-separated list of EICrecon output files or patterns; plot: the .root file of the fill
//   output      output name without extension
//   minLayers   fill: B0 layers needed for an accepted daughter
//   minRatio    fill: p(+)/p(-) cut of the (+,-) pairs
//   xLMin       fill: kaon-SF selection (0 = none)
#include "../common/LambdaB0.h"
#include "../kaon/SampleTitle.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TLorentzVector.h"
#include "TH1D.h"
#include "THStack.h"
#include "TF1.h"
#include "TFile.h"
#include "TNamed.h"
#include "TParameter.h"
#include "TStyle.h"
#include "TPaveText.h"
#include "TLatex.h"
#include <cstdio>
#include <algorithm>
#include <vector>

namespace {

// ===== Saved numbers =====
// write a number to the current file as TParameter<double>
void WriteNumber(const TString& name, double value) {
  TParameter<double> parameter(name, value);
  parameter.Write();
}

// read a number written by WriteNumber
double ReadNumber(TFile* file, const TString& name) {
  return file->Get<TParameter<double>>(name)->GetVal();
}

// ===== Fill =====
void Fill(const char* files, const char* outbase, int minLayers, double minRatio, double xLMin) {
  using namespace lb0;
  const double thLo = 5.5;   // mrad, B0 direction
  const double thHi = 20;
  const double thFwd = 30;   // mrad, forward tracks
  TString fsn(files);
  const double Ep = fsn.Contains("9x130") ? 130 : fsn.Contains("10x100") ? 100 : fsn.Contains("5x41") ? 41 : 275;   // GeV
  const double Eb = std::sqrt(Ep * Ep + kMassProton * kMassProton);   // beam proton energy
  const bool kSF = xLMin > 0;   // kaon-SF selection
  auto XL = [&](const TVector3& p) {
    return BeamFrame(p).Z() / Ep;
  };
  // |t| = -(P_beam - P_Lambda)^2, beam frame, Lambda mass for the energy
  auto MinusT = [&](const TVector3& p) {
    TVector3 b = BeamFrame(p);
    double E = std::sqrt(b.Mag2() + kMassLambda * kMassLambda);
    double dz = Ep - b.Z();
    return -((Eb - E) * (Eb - E) - (b.X() * b.X() + b.Y() * b.Y() + dz * dz));
  };

  // ===== Input =====
  TChain* ch = new TChain("events");
  TObjArray* list = TString(files).Tokenize(",");
  for (auto* o : *list) {
    ch->Add(((TObjString*)o)->GetString());
  }
  TTreeReader r(ch);
  MCEvent ev(r);
  Seeding seed[2] = {Seeding("truth"), Seeding("hit")};
  RecoEvent reco0(r, seed[0]);
  RecoEvent reco1(r, seed[1]);
  RecoEvent* reco[2] = {&reco0, &reco1};
  const char* kind[2] = {"truth", "hit"};

  // ===== Histograms and efficiencies =====
  // vs Lambda momentum
  const int nb = 8;
  const double pLo = 0;
  const double pHi = 200;
  TH1D hAll("hAll", "B0-direction #Lambda (5.5-20 mrad);p_{#Lambda} [GeV];#Lambda / 25 GeV", nb, pLo, pHi);
  TH1D hBef("hBef", "", nb, pLo, pHi);
  TH1D hAcc("hAcc", "", nb, pLo, pHi);
  TH1D hRec("hRec", "", nb, pLo, pHi);
  TEfficiency aP("aP", "accepted (#geq 3 B0 layers), per p#pi^{-} decay;p_{#Lambda} [GeV];fraction", nb, pLo, pHi);
  TEfficiency aPi("aPi", "", nb, pLo, pHi);
  TEfficiency aB("aB", "", nb, pLo, pHi);
  // per seeding (truth, hit)
  std::vector<TEfficiency> eP;
  std::vector<TEfficiency> ePi;
  std::vector<TEfficiency> axe;
  std::vector<TEfficiency> yld;
  for (auto* v : {&eP, &ePi, &axe, &yld}) {
    v->reserve(2);
  }
  for (int s = 0; s < 2; ++s) {
    eP.emplace_back(TString("eP_") + kind[s], "tracking efficiency of accepted daughters;p_{#Lambda} [GeV];efficiency", nb, pLo, pHi);
    ePi.emplace_back(TString("ePi_") + kind[s], "", nb, pLo, pHi);
    axe.emplace_back(TString("axe_") + kind[s], "both daughters reconstructed (A#times#varepsilon), per p#pi^{-} decay;p_{#Lambda} [GeV];fraction", nb, pLo, pHi);
    yld.emplace_back(TString("yld_") + kind[s], "both daughters reconstructed, per B0-direction #Lambda;p_{#Lambda} [GeV];fraction", nb, pLo, pHi);
  }
  // mass, 3 MeV bins
  const int nm = 60;
  const double mLo = 1.08;
  const double mHi = 1.26;
  TH1D hS[2] = {TH1D("hS0", "", nm, mLo, mHi), TH1D("hS1", "", nm, mLo, mHi)};
  TH1D hB[2] = {TH1D("hB0", "", nm, mLo, mHi), TH1D("hB1", "", nm, mLo, mHi)};
  // truth-matched signal pairs with the binning of macros/mass/lambda_mass_reco.C (2 MeV, 1.06-1.17 GeV), for the
  // Gaussian fit of the mass resolution (comparable to the single-Lambda gun)
  TH1D hFit[2] = {TH1D("hFit0", ";M [GeV];pairs / 2 MeV", 55, 1.06, 1.17), TH1D("hFit1", ";M [GeV];pairs / 2 MeV", 55, 1.06, 1.17)};
  // kaon-SF figure
  TH1D hXLg("hXLg", "selected B0-direction #Lambda;x_{L} (true);#Lambda / 0.025", 24, 0.4, 1.0);
  TH1D hXLr("hXLr", "", 24, 0.4, 1.0);
  TH1D hTg("hTg", "selected B0-direction #Lambda;|t| (true) [GeV^{2}];#Lambda / 0.1 GeV^{2}", 30, 0, 3);
  TH1D hTr("hTr", "", 30, 0, 3);
  TH1D hdXL("hdXL", "both daughters reconstructed (hit seeding);x_{L}^{reco} - x_{L}^{true};#Lambda", 40, -0.1, 0.1);
  TH1D hdT("hdT", "both daughters reconstructed (hit seeding);|t|^{reco} - |t|^{true} [GeV^{2}];#Lambda", 40, -1, 1);
  std::vector<double> xLDifferences;   // x_L reco - true, per Lambda (for the central 68 % interval)
  std::vector<double> tDifferences;    // |t| reco - true [GeV^2], per Lambda

  // ===== Counters =====
  long nEv = 0;
  long nEvB0 = 0;     // events with a B0-direction Lambda
  long nLamAll = 0;   // generated Lambdas
  long nLamFwd = 0;   // ... at < 30 mrad
  long nB0 = 0;       // B0-direction Lambdas
  long nPPi = 0;      // ... decaying to p pi-
  long nBef = 0;      // ... before z = 5.8 m
  long nAccB = 0;     // ... both daughters accepted
  long nAccP = 0;
  long nAccPi = 0;
  // per seeding (truth, hit)
  long nRecB[2] = {0, 0};     // both daughters reconstructed
  long nEvRec[2] = {0, 0};    // events with such a Lambda
  long nFwdTrk[2] = {0, 0};   // forward tracks
  long nPair[2] = {0, 0};     // (+,-) pairs
  long nPairS[2] = {0, 0};    // ... signal
  long nRecP[2] = {0, 0};     // reconstructed accepted proton
  long nRecPi[2] = {0, 0};    // reconstructed accepted pi-
  // reconstructed, both daughters accepted
  long nFidP[2] = {0, 0};
  long nFidPi[2] = {0, 0};
  long nFidB[2] = {0, 0};

  // ===== Event loop =====
  while (r.Next()) {
    ++nEv;
    std::vector<int> recoOf[2] = {reco0.RecoOfMC(ev.pdg.GetSize()), reco1.RecoOfMC(ev.pdg.GetSize())};
    bool evB0 = false;
    bool evRec[2] = {false, false};

    // --- 1. Generated B0-direction Lambdas: decay, acceptance, reconstruction
    for (auto& L : ev.Lambdas()) {
      ++nLamAll;
      double th = BeamFrame(ev.P(L.idx)).Theta() * 1000;
      if (th < thFwd) {
        ++nLamFwd;
      }
      if (th < thLo || th > thHi) {
        continue;
      }
      if (kSF && XL(ev.P(L.idx)) < xLMin) {
        continue;
      }
      evB0 = true;
      ++nB0;
      double p = ev.P(L.idx).Mag();
      hAll.Fill(p);
      hXLg.Fill(XL(ev.P(L.idx)));
      hTg.Fill(MinusT(ev.P(L.idx)));
      bool pp = L.fate == MCEvent::kPPi;
      bool before = pp && ev.ez[L.idx] < kZFrontB0;
      nPPi += pp;
      nBef += before;
      if (before) {
        hBef.Fill(p);
      }
      bool recoBoth[2] = {false, false};
      if (pp) {
        bool accP = ev.SimLayers(L.p) >= minLayers;
        bool accPi = ev.SimLayers(L.pi) >= minLayers;
        aP.Fill(accP, p);
        aPi.Fill(accPi, p);
        aB.Fill(accP && accPi, p);
        nAccP += accP;
        nAccPi += accPi;
        nAccB += accP && accPi;
        if (accP && accPi) {
          hAcc.Fill(p);
        }
        for (int s = 0; s < 2; ++s) {
          bool recP = recoOf[s][L.p] >= 0;
          bool recPi = recoOf[s][L.pi] >= 0;
          recoBoth[s] = recP && recPi;
          axe[s].Fill(recoBoth[s], p);
          if (accP) {
            eP[s].Fill(recP, p);
            nRecP[s] += recP;
          }
          if (accPi) {
            ePi[s].Fill(recPi, p);
            nRecPi[s] += recPi;
          }
          if (accP && accPi) {
            nFidP[s] += recP;
            nFidPi[s] += recPi;
            nFidB[s] += recP && recPi;
          }
        }
      }
      for (int s = 0; s < 2; ++s) {
        yld[s].Fill(recoBoth[s], p);
        nRecB[s] += recoBoth[s];
        evRec[s] |= recoBoth[s];
      }
      // x_L and |t| of the reconstructed Lambda (hit seeding)
      if (recoBoth[1]) {
        hRec.Fill(p);
        TVector3 pr = reco1.P(recoOf[1][L.p]) + reco1.P(recoOf[1][L.pi]);
        double xLTrue = XL(ev.P(L.idx));
        double tTrue = MinusT(ev.P(L.idx));
        hXLr.Fill(xLTrue);
        hTr.Fill(tTrue);
        hdXL.Fill(XL(pr) - xLTrue);
        hdT.Fill(MinusT(pr) - tTrue);
        xLDifferences.push_back(XL(pr) - xLTrue);
        tDifferences.push_back(MinusT(pr) - tTrue);
      }
    }
    nEvB0 += evB0;
    for (int s = 0; s < 2; ++s) {
      nEvRec[s] += evRec[s];
    }

    // --- 2. Mass from forward (+,-) pairs, no truth in the selection
    for (int s = 0; s < 2; ++s) {
      RecoEvent& rc = *reco[s];
      std::vector<int> mc = rc.BestMC();
      std::vector<int> fwd;
      for (int k = 0; k < rc.N(); ++k) {
        if (BeamFrame(rc.P(k)).Theta() * 1000 < thFwd) {
          fwd.push_back(k);
        }
      }
      nFwdTrk[s] += fwd.size();
      for (int a : fwd) {
        for (int b : fwd) {
          if (!(rc.q[a] > 0 && rc.q[b] < 0)) {
            continue;
          }
          TLorentzVector vp;
          TLorentzVector vpi;
          vp.SetVectM(rc.P(a), kMassProton);
          vpi.SetVectM(rc.P(b), kMassPion);
          if (vp.P() / vpi.P() <= minRatio) {
            continue;
          }
          if (kSF && XL(vp.Vect() + vpi.Vect()) < xLMin) {
            continue;
          }
          int lambdaOfP = ev.LambdaOf(mc[a], 2212);
          int lambdaOfPi = ev.LambdaOf(mc[b], -211);
          bool sig = lambdaOfP >= 0 && lambdaOfP == lambdaOfPi;
          ++nPair[s];
          nPairS[s] += sig;
          (sig ? hS[s] : hB[s]).Fill((vp + vpi).M());
          if (sig) {
            hFit[s].Fill((vp + vpi).M());
          }
        }
      }
    }
  }

  // ===== Printout =====
  printf("%s\n", files);
  printf("events %ld; generated Lambdas %ld (%.3f / event), at < 30 mrad %ld, B0-direction (5.5-20 mrad) %ld\n",
         nEv, nLamAll, double(nLamAll) / nEv, nLamFwd, nB0);
  if (kSF) {
    printf("kaon-SF selection: x_L > %.2f (E_p = %.0f GeV) on the B0-direction Lambdas and on the (+,-) pairs\n", xLMin, Ep);
  }
  printf("events with a B0-direction Lambda: %ld (%.1f%%)\n", nEvB0, Pct(nEvB0, nEv));
  printf("B0-direction Lambdas: p pi- %ld (%.1f%%), before z = 5.8 m %ld (%.1f%%), both accepted %ld (%.1f%% of p pi-)\n",
         nPPi, Pct(nPPi, nB0), nBef, Pct(nBef, nB0), nAccB, Pct(nAccB, nPPi));
  for (int s = 0; s < 2; ++s) {
    printf("%-14s eff p %5.1f%% (%ld/%ld)  pi %5.1f%% (%ld/%ld)  both reco %ld = %.1f%% per p pi- decay (AxE),"
           " %.1f%% per B0-dir. Lambda;  events with one: %ld (%.2f%% of events)\n", seed[s].Name(),
           Pct(nRecP[s], nAccP), nRecP[s], nAccP, Pct(nRecPi[s], nAccPi), nRecPi[s], nAccPi,
           nRecB[s], Pct(nRecB[s], nPPi), Pct(nRecB[s], nB0), nEvRec[s], Pct(nEvRec[s], nEv));
  }
  for (int s = 0; s < 2; ++s) {
    printf("%-14s fiducial (both accepted, %ld): eff p %5.1f%%  pi %5.1f%%  both %5.1f%%;  fiducial AxE %.1f%% per p pi- decay\n",
           seed[s].Name(), nAccB, Pct(nFidP[s], nAccB), Pct(nFidPi[s], nAccB), Pct(nFidB[s], nAccB), Pct(nFidB[s], nPPi));
  }
  for (int s = 0; s < 2; ++s) {
    // signal and background within +-10 MeV of the Lambda mass
    int b1 = hS[s].FindBin(kMassLambda - 0.01);
    int b2 = hS[s].FindBin(kMassLambda + 0.01);
    double S = hS[s].Integral(b1, b2);
    double B = hB[s].Integral(b1, b2);
    printf("%-14s forward tracks / event %.2f; (+,-) pairs with p+/p- > %.1f: %ld, signal %ld; in +-10 MeV: S %.0f B %.0f\n",
           seed[s].Name(), double(nFwdTrk[s]) / nEv, minRatio, nPair[s], nPairS[s], S, B);
  }
  // mass resolution: Gaussian fit of the truth-matched pairs within +-15 MeV of the Lambda mass, as
  // macros/mass/lambda_mass_reco.C does for the gun (pairs after the forward, p+/p- and x_L cuts above)
  for (int s = 0; s < 2; ++s) {
    TF1 gaussian(TString::Format("massFit%d", s), "gaus", kMassLambda - 0.015, kMassLambda + 0.015);
    if (hFit[s].GetEntries() < 30) {
      printf("%-14s mass of truth-matched pairs: too few pairs for a fit (%.0f)\n", seed[s].Name(), hFit[s].GetEntries());
      continue;
    }
    hFit[s].Fit(&gaussian, "QR0");
    printf("%-14s mass of truth-matched pairs (%.0f): Gaussian fit (+-15 MeV): mean %.4f +- %.4f GeV  sigma %.4f +- %.4f GeV\n",
           seed[s].Name(), hFit[s].GetEntries(), gaussian.GetParameter(1), gaussian.GetParError(1),
           gaussian.GetParameter(2), gaussian.GetParError(2));
  }
  if (kSF) {
    printf("selected Lambdas: x_L mean %.3f, |t| mean %.3f GeV^2; both reconstructed (hit seeding) %.0f: x_L mean %.3f, |t| mean %.3f GeV^2\n",
           hXLg.GetMean(), hTg.GetMean(), hXLr.GetEntries(), hXLr.GetMean(), hTr.GetMean());
    printf("reconstructed Lambda (hit seeding): x_L reco-true mean %.4f RMS %.4f; |t| reco-true mean %.3f RMS %.3f GeV^2 (under/overflow %.0f/%.0f)\n",
           hdXL.GetMean(), hdXL.GetRMS(), hdT.GetMean(), hdT.GetRMS(), hdT.GetBinContent(0), hdT.GetBinContent(hdT.GetNbinsX() + 1));
    // central 68 % interval [16 %, 84 %] of the per-Lambda differences (no binning, no range limit)
    auto Quantile = [](std::vector<double> values, double fraction) {
      if (values.empty()) {
        return 0.;
      }
      std::sort(values.begin(), values.end());
      return values[(size_t)(fraction * (values.size() - 1))];
    };
    const double xL16 = Quantile(xLDifferences, 0.16);
    const double xL50 = Quantile(xLDifferences, 0.50);
    const double xL84 = Quantile(xLDifferences, 0.84);
    const double t16 = Quantile(tDifferences, 0.16);
    const double t50 = Quantile(tDifferences, 0.50);
    const double t84 = Quantile(tDifferences, 0.84);
    printf("reconstructed Lambda (hit seeding, %zu): x_L reco-true median %+.4f, central 68 %% [%+.4f, %+.4f], width %.4f; "
           "|t| reco-true median %+.3f, central 68 %% [%+.3f, %+.3f], width %.3f GeV^2\n",
           xLDifferences.size(), xL50, xL16, xL84, xL84 - xL16, t50, t16, t84, t84 - t16);
  }

  // ===== Saving the figure inputs =====
  // title: generator (Pythia8 or Sullivan, afterburner), beam energies and geometry, from the file names (SampleTitle.h)
  TString fs(files);
  const TString beam = kaontitle::Beam(fs, Ep);
  TString title;
  if (fs.Contains("campaign")) {
    title = "ePIC campaign 26.07.3 SIDIS, " + beam + ", campaign geometry and reconstruction";
  } else {
    title = kaontitle::Generator(fs) + ", " + beam + (fs.Contains("_old_") ? ", old B0 geometry (epic 43f427e)"
            : fs.Contains("_new_") ? ", new B0 geometry (epic ec774d8)" : "");
  }
  if (kSF) {
    title += TString::Format(", x_{L} > %.2g", xLMin);
  }
  TFile file(TString(outbase) + ".root", "RECREATE");
  // --- 1. Histograms and efficiencies
  for (TH1D* h : {&hAll, &hBef, &hAcc, &hRec, &hXLg, &hXLr, &hTg, &hTr, &hdXL, &hdT}) {
    h->Write();
  }
  for (int s = 0; s < 2; ++s) {
    hS[s].Write();
    hB[s].Write();
    hFit[s].Write();
  }
  for (TEfficiency* e : {&aP, &aPi, &aB}) {
    e->Write();
  }
  for (int s = 0; s < 2; ++s) {
    eP[s].Write();
    ePi[s].Write();
    axe[s].Write();
    yld[s].Write();
  }
  // --- 2. Numbers: cuts, counters (per seeding: _truth, _hit), title
  WriteNumber("minRatio", minRatio);
  WriteNumber("xLMin", xLMin);
  WriteNumber("nEv", nEv);
  WriteNumber("nB0", nB0);
  WriteNumber("nPPi", nPPi);
  WriteNumber("nBef", nBef);
  WriteNumber("nAccB", nAccB);
  WriteNumber("nAccP", nAccP);
  WriteNumber("nAccPi", nAccPi);
  for (int s = 0; s < 2; ++s) {
    WriteNumber(TString("nRecP_") + kind[s], nRecP[s]);
    WriteNumber(TString("nRecPi_") + kind[s], nRecPi[s]);
    WriteNumber(TString("nRecB_") + kind[s], nRecB[s]);
    WriteNumber(TString("nFidP_") + kind[s], nFidP[s]);
    WriteNumber(TString("nFidPi_") + kind[s], nFidPi[s]);
    WriteNumber(TString("nFidB_") + kind[s], nFidB[s]);
  }
  TNamed titleNamed("title", title.Data());
  titleNamed.Write();
  file.Close();
}

// ===== Plot =====
// The figures from the .root file of the fill (input); output = name of the figures without extension
void Plot(const char* input, const char* output) {
  using namespace lb0;
  TFile* file = TFile::Open(input);
  if (!file || file->IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  Seeding seed[2] = {Seeding("truth"), Seeding("hit")};
  const char* kind[2] = {"truth", "hit"};

  // --- 1. Read the histograms, efficiencies and numbers
  TH1D* hAll = file->Get<TH1D>("hAll");
  TH1D* hBef = file->Get<TH1D>("hBef");
  TH1D* hAcc = file->Get<TH1D>("hAcc");
  TH1D* hRec = file->Get<TH1D>("hRec");
  TH1D* hXLg = file->Get<TH1D>("hXLg");
  TH1D* hXLr = file->Get<TH1D>("hXLr");
  TH1D* hTg = file->Get<TH1D>("hTg");
  TH1D* hTr = file->Get<TH1D>("hTr");
  TH1D* hdXL = file->Get<TH1D>("hdXL");
  TH1D* hdT = file->Get<TH1D>("hdT");
  TH1D* hS[2];
  TH1D* hB[2];
  for (int s = 0; s < 2; ++s) {
    hS[s] = file->Get<TH1D>(TString::Format("hS%d", s));
    hB[s] = file->Get<TH1D>(TString::Format("hB%d", s));
  }
  TEfficiency* aP = file->Get<TEfficiency>("aP");
  TEfficiency* aPi = file->Get<TEfficiency>("aPi");
  TEfficiency* aB = file->Get<TEfficiency>("aB");
  TEfficiency* eP[2];
  TEfficiency* ePi[2];
  TEfficiency* axe[2];
  TEfficiency* yld[2];
  for (int s = 0; s < 2; ++s) {
    eP[s] = file->Get<TEfficiency>(TString("eP_") + kind[s]);
    ePi[s] = file->Get<TEfficiency>(TString("ePi_") + kind[s]);
    axe[s] = file->Get<TEfficiency>(TString("axe_") + kind[s]);
    yld[s] = file->Get<TEfficiency>(TString("yld_") + kind[s]);
  }
  const double minRatio = ReadNumber(file, "minRatio");
  const double xLMin = ReadNumber(file, "xLMin");
  const bool kSF = xLMin > 0;   // kaon-SF selection
  const long nEv = ReadNumber(file, "nEv");
  const long nB0 = ReadNumber(file, "nB0");
  const long nPPi = ReadNumber(file, "nPPi");
  const long nBef = ReadNumber(file, "nBef");
  const long nAccB = ReadNumber(file, "nAccB");
  const long nAccP = ReadNumber(file, "nAccP");
  const long nAccPi = ReadNumber(file, "nAccPi");
  long nRecP[2];
  long nRecPi[2];
  long nRecB[2];
  long nFidP[2];
  long nFidPi[2];
  long nFidB[2];
  for (int s = 0; s < 2; ++s) {
    nRecP[s] = ReadNumber(file, TString("nRecP_") + kind[s]);
    nRecPi[s] = ReadNumber(file, TString("nRecPi_") + kind[s]);
    nRecB[s] = ReadNumber(file, TString("nRecB_") + kind[s]);
    nFidP[s] = ReadNumber(file, TString("nFidP_") + kind[s]);
    nFidPi[s] = ReadNumber(file, TString("nFidPi_") + kind[s]);
    nFidB[s] = ReadNumber(file, TString("nFidB_") + kind[s]);
  }
  const TString title = file->Get<TNamed>("title")->GetTitle();

  // ===== Figure 1 (4 x 2) =====
  gStyle->SetOptStat(0);
  TCanvas c("c", "", 2400, 1080);
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.035);
  tl.SetTextFont(62);
  tl.DrawLatex(0.5, 0.965, title);
  TPad pm("pm", "", 0, 0, 1, 0.93);
  pm.Draw();
  pm.Divide(4, 2);

  // --- 1. Lambda momentum: all, decayed before the B0, accepted, reconstructed
  pm.cd(1);
  hAll->SetLineColor(kBlack);
  hBef->SetLineColor(kBlue);
  hAcc->SetLineColor(kGreen + 2);
  hRec->SetLineColor(kRed);
  for (TH1D* h : {hAll, hBef, hAcc, hRec}) {
    h->SetLineWidth(2);
  }
  hAll->SetMinimum(0);
  hAll->Draw("hist");
  hBef->Draw("hist same");
  hAcc->Draw("hist same");
  hRec->Draw("hist same");
  TLegend l1(0.42, 0.65, 0.88, 0.88);
  l1.SetBorderSize(0);
  l1.AddEntry(hAll, "all", "l");
  l1.AddEntry(hBef, "p#pi^{-} decay at z < 5.8 m", "l");
  l1.AddEntry(hAcc, "both daughters accepted", "l");
  l1.AddEntry(hRec, "both reconstructed (hit seeding)", "l");
  l1.Draw();

  // --- 2. acceptance
  Style(*aP, kBlue, 20);
  Style(*aPi, kRed, 21);
  Style(*aB, kBlack, 22);
  pm.cd(2);
  DrawEff({aP, aPi, aB});
  TLegend l2(0.6, 0.72, 0.88, 0.88);
  l2.SetBorderSize(0);
  l2.AddEntry(aP, "proton", "p");
  l2.AddEntry(aPi, "#pi^{-}", "p");
  l2.AddEntry(aB, "both", "p");
  l2.Draw();

  // --- 3. tracking efficiency
  for (int s = 0; s < 2; ++s) {
    int m = s ? 24 : 20;   // truth filled, hit open
    Style(*eP[s], kBlue, m);
    Style(*ePi[s], kRed, m + 1);
    Style(*axe[s], s ? kRed + 1 : kBlue + 1, m);
    Style(*yld[s], s ? kRed + 1 : kBlue + 1, m);
  }
  pm.cd(3);
  DrawEff({eP[0], eP[1], ePi[0], ePi[1]});
  TLegend l3(0.45, 0.15, 0.88, 0.38);
  l3.SetBorderSize(0);
  l3.AddEntry(eP[0], "proton, truth seeding", "p");
  l3.AddEntry(eP[1], "proton, hit seeding", "p");
  l3.AddEntry(ePi[0], "#pi^{-}, truth seeding", "p");
  l3.AddEntry(ePi[1], "#pi^{-}, hit seeding", "p");
  l3.Draw();

  // --- 4. + 5. A x eff and yield
  pm.cd(4);
  DrawEff({axe[0], axe[1]});
  TLegend l4(0.5, 0.75, 0.88, 0.88);
  l4.SetBorderSize(0);
  l4.AddEntry(yld[0], "truth seeding", "p");
  l4.AddEntry(yld[1], "hit seeding", "p");
  l4.Draw();
  pm.cd(5);
  DrawEff({yld[0], yld[1]});
  l4.Draw();

  // --- 6. + 7. mass, truth and hit seeding
  THStack st[2] = {THStack("st0", ""), THStack("st1", "")};
  TLegend l5(0.55, 0.72, 0.88, 0.88);
  l5.SetBorderSize(0);
  l5.AddEntry(hS[0], "signal (truth label)", "f");
  l5.AddEntry(hB[0], "background", "f");
  for (int s = 0; s < 2; ++s) {
    hS[s]->SetFillColor(kGreen - 6);
    hS[s]->SetLineColor(kGreen + 2);
    hB[s]->SetFillColor(kGray);
    hB[s]->SetLineColor(kGray + 2);
    st[s].SetTitle(TString::Format("forward (+,-) pairs, p(+)/p(-) > %.1f, %s;M(p#pi^{-}) [GeV];pairs / 3 MeV", minRatio, seed[s].Name()));
    st[s].Add(hB[s]);
    st[s].Add(hS[s]);
    pm.cd(6 + s);
    st[s].Draw("hist");
    l5.Draw();
  }

  // --- 8. main numbers (truth / hit seeding)
  pm.cd(8);
  TPaveText t(0.05, 0.05, 0.95, 0.95, "NDC");
  t.SetFillColor(0);
  t.SetBorderSize(0);
  t.SetTextAlign(12);
  t.SetTextFont(42);
  t.AddText(TString::Format("%ld events, %ld B0-direction #Lambda", nEv, nB0));
  t.AddText(TString::Format("p#pi^{-} decays %ld, at z < 5.8 m %ld", nPPi, nBef));
  t.AddText(TString::Format("both accepted: %.1f%% of p#pi^{-} decays", Pct(nAccB, nPPi)));
  t.AddText("truth / hit seeding:");
  t.AddText(TString::Format("  eff. proton %.1f / %.1f%%,  #pi^{-} %.1f / %.1f%%", Pct(nRecP[0], nAccP), Pct(nRecP[1], nAccP), Pct(nRecPi[0], nAccPi), Pct(nRecPi[1], nAccPi)));
  t.AddText(TString::Format("  fiducial eff. p %.1f / %.1f%%, #pi^{-} %.1f / %.1f%%, both %.1f / %.1f%%",
            Pct(nFidP[0], nAccB), Pct(nFidP[1], nAccB), Pct(nFidPi[0], nAccB), Pct(nFidPi[1], nAccB), Pct(nFidB[0], nAccB), Pct(nFidB[1], nAccB)));
  t.AddText(TString::Format("  A#times#varepsilon per p#pi^{-} decay %.1f / %.1f%%", Pct(nRecB[0], nPPi), Pct(nRecB[1], nPPi)));
  t.AddText(TString::Format("  both reco per B0-dir. #Lambda %.1f / %.1f%%", Pct(nRecB[0], nB0), Pct(nRecB[1], nB0)));
  t.Draw();
  lb0::SpaceTitles(&c);
  c.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(output) + ".pdf");

  // ===== Figure 2: kaon-SF selection, x_L and |t| (2 x 2) =====
  if (kSF) {
    TCanvas c2("c2", "", 1600, 1200);
    TLatex t2;
    t2.SetNDC();
    t2.SetTextAlign(22);
    t2.SetTextSize(0.028);
    t2.SetTextFont(62);
    t2.DrawLatex(0.5, 0.97, title);
    TPad p2("p2", "", 0, 0, 1, 0.94);
    p2.Draw();
    p2.Divide(2, 2);
    TLegend lg(0.15, 0.72, 0.6, 0.88);
    lg.SetBorderSize(0);
    for (TH1D* h : {hXLg, hTg}) {
      h->SetLineColor(kBlack);
      h->SetLineWidth(2);
      h->SetMinimum(0);
    }
    for (TH1D* h : {hXLr, hTr}) {
      h->SetLineColor(kRed);
      h->SetLineWidth(2);
    }
    lg.AddEntry(hXLg, "generated", "l");
    lg.AddEntry(hXLr, "both reconstructed (hit seeding)", "l");
    // --- 1. + 2. x_L and |t|, generated and reconstructed
    p2.cd(1);
    hXLg->Draw("hist");
    hXLr->Draw("hist same");
    lg.Draw();
    p2.cd(2);
    hTg->Draw("hist");
    hTr->Draw("hist same");
    lg.Draw();
    // --- 3. + 4. resolutions (with statistics box)
    gStyle->SetOptStat(1110);
    p2.cd(3);
    hdXL->SetLineWidth(2);
    hdXL->Draw("hist");
    p2.cd(4);
    hdT->SetLineWidth(2);
    hdT->Draw("hist");
    lb0::SpaceTitles(&c2);
    c2.SaveAs(TString(output) + "_xl_t.png");
    gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
    c2.SaveAs(TString(output) + "_xl_t.pdf");
  }
}

}  // namespace

// ===== Main: fill or plot =====
void lambda_dis(const char* mode, const char* input, const char* output, int minLayers = lb0::kMinLayers,
                double minRatio = 2.5, double xLMin = 0)
{
  if (TString(mode) == "fill") {
    Fill(input, output, minLayers, minRatio, xLMin);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
