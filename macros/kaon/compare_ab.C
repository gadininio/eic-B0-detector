// compare_ab.C
//
// Effect of the afterburner (crossing angle, beam divergence, vertex smearing; abconv) on the reconstruction: the same
// generated events with and without the afterburner (e.g. the Sullivan sample msf_9x130 and msf_9x130_ab).
// As in a real analysis, the RECONSTRUCTION uses the NOMINAL beams (the average beam four-vectors of the sample, from
// MCParticles generatorStatus 4, first 2000 events), while the TRUTH uses each event's own beams (which carry the
// divergence when the afterburner was applied).
//   Lambda (B0-direction Lambda -> p pi- (5.5-20 mrad) with x_L > xLMin, both daughters reconstructed with hit seeding;
//   reconstructed Lambda = p + pi- momenta, Lambda mass):
//     t = (P - p_Lambda)^2, x_L = p_Lambda.k / P.k
//     |t| resolution: total (reco Lambda, nominal beam - true Lambda, event beam),
//                     beam part (true Lambda, nominal beam - true Lambda, event beam),
//                     detector part (reco Lambda, event beam - true Lambda, event beam); same for x_L.
//   electron method (truth-matched scattered-electron track, electron mass): x, Q2, y with nominal beams vs truth with the
//   event beams and the true scattered electron; x_K = x / (1 - x_L) with the reconstructed Lambda, for events with
//   y_e > yMin (reconstructed).
//
// Output: printout (median, [16 %, 84 %], RMS) and <outbase>.png (2 x 3, sample A black, sample B red).
// Usage: root -l -b -q 'macros/kaon/compare_ab.C+("<filesA>","<labelA>","<filesB>","<labelB>","<outbase>","<title>")'
//   Normally run through scripts/make_results.sh (section 12).
// Arguments
//   filesA, filesB     comma-separated lists of EICrecon output files or patterns
//   labelA, labelB     legend labels
//   outbase, title     output name without extension; title prefix
//   xLMin              x_L cut;  Ep  proton beam energy [GeV] (for the x_L cut: p_z(beam frame) / Ep)
//   yMin               cut on the reconstructed y_e
#include "../common/LambdaB0.h"
#include "KaonKin.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TLegend.h"
#include <cstdio>

namespace {

// ===== Quantities and samples =====
// |t| total, beam part, detector part; x_L; Q2, x, x_K (electron method)
enum { kTt, kTb, kTd, kXL, kQ2, kX, kXK, kNQ };
const char* kQName[kNQ] = {"|t| reco - true [GeV^{2}] (total)", "|t|: nominal - event beam [GeV^{2}] (beam only)",
                           "|t|: detector only [GeV^{2}]", "x_{L} reco - true", "Q^{2} reco/true - 1 (electron method)",
                           "x reco/true - 1 (electron method)", "x_{K} reco/true - 1 (electron method)"};
const double kQLo[kNQ] = {-0.6, -0.6, -0.6, -0.1, -0.1, -0.6, -0.6};
const double kQHi[kNQ] = {0.6, 0.6, 0.6, 0.1, 0.1, 0.6, 0.6};

struct Sample {
  TString label;
  std::vector<double> v[kNQ];   // per quantity: the values
  TH1D h[kNQ];                  // ... and their histogram
  long nL = 0;                  // reconstructed B0-direction Lambdas
  long nE = 0;                  // events with the electron method
};

// ===== Helpers =====
// "median [16 %, 84 %] RMS (n)" of a sample ("n=<size>" if fewer than 5 values)
TString Q(std::vector<double> v) {
  if (v.size() < 5) {
    return TString::Format("n=%zu", v.size());
  }
  std::sort(v.begin(), v.end());
  double sum = 0;
  double sum2 = 0;
  for (double a : v) {
    sum += a;
    sum2 += a * a;
  }
  double rms = std::sqrt(std::max(0., sum2 / v.size() - std::pow(sum / v.size(), 2)));
  auto quantile = [&](double f) {
    return v[(size_t)(f * (v.size() - 1))];
  };
  return TString::Format("%+.4f [%+.4f, %+.4f] RMS %.4f (n=%zu)", quantile(.5), quantile(.16), quantile(.84), rms, v.size());
}

// Nominal beams = average beam four-vectors of the first 2000 events (prints them)
void NominalBeams(TChain* ch, const TString& label, TLorentzVector& ebN, TLorentzVector& pbN) {
  long nb = 0;
  TTreeReader r0(ch);
  TTreeReaderArray<int> pdg(r0, "MCParticles.PDG");
  TTreeReaderArray<int> st(r0, "MCParticles.generatorStatus");
  TTreeReaderArray<double> px(r0, "MCParticles.momentum.x");
  TTreeReaderArray<double> py(r0, "MCParticles.momentum.y");
  TTreeReaderArray<double> pz(r0, "MCParticles.momentum.z");
  TVector3 sumE;
  TVector3 sumP;
  while (r0.Next() && nb < 2000) {
    for (size_t i = 0; i < pdg.GetSize(); ++i) {
      if (st[i] == 4) {
        if (pdg[i] == 11) {
          sumE += TVector3(px[i], py[i], pz[i]);
        }
        if (pdg[i] == 2212) {
          sumP += TVector3(px[i], py[i], pz[i]);
        }
      }
    }
    ++nb;
  }
  ebN.SetVectM(sumE * (1. / nb), kk::kMassElectron);
  pbN.SetVectM(sumP * (1. / nb), lb0::kMassProton);
  printf("%s: nominal beams (average of %ld events): e (%.4f, %.4f, %.4f), p (%.4f, %.4f, %.4f)\n", label.Data(), nb,
         ebN.Px(), ebN.Py(), ebN.Pz(), pbN.Px(), pbN.Py(), pbN.Pz());
}

// |t| = -(P - L)^2
double MinusT(const TLorentzVector& P, const TLorentzVector& L) {
  return -(P - L).M2();
}

// x_L = L.k / P.k
double XLOf(const TLorentzVector& P, const TLorentzVector& k, const TLorentzVector& L) {
  return L.Dot(k) / P.Dot(k);
}

// ===== Reading a sample =====
void Fill(Sample& S, const char* files, double xLMin, double Ep, double yMin) {
  TChain* ch = new TChain("events");
  for (auto* o : *TString(files).Tokenize(",")) {
    ch->Add(((TObjString*)o)->GetString());
  }
  // --- 1. Pre-pass: nominal beams
  TLorentzVector ebN;
  TLorentzVector pbN;
  NominalBeams(ch, S.label, ebN, pbN);

  // --- 2. Event loop
  TTreeReader r(ch);
  lb0::MCEvent ev(r);
  lb0::RecoEvent reco(r, lb0::Seeding("hit"));
  TTreeReaderArray<int> mcScat(r, "MCScatteredElectrons_objIdx.index");
  TTreeReaderArray<int> scatIdx(r, "_InclusiveKinematicsElectron_scat.index");
  TTreeReaderArray<unsigned int> scatCol(r, "_InclusiveKinematicsElectron_scat.collectionID");
  while (r.Next()) {
    // this event's beams
    TLorentzVector eb;
    TLorentzVector pb;
    kk::TrueBeams(ev, lb0::kMassProton, eb, pb);

    // electron method: truth with the event beams, reconstruction with the nominal beams
    kk::Kin kinTrue;
    kk::Kin kinReco;
    bool haveE = false;
    if (mcScat.GetSize() && mcScat[0] >= 0) {
      int im = mcScat[0];
      TLorentzVector et;
      et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kk::kMassElectron);
      kinTrue = kk::Invariant(eb, pb, et);
      if (scatIdx.GetSize() && scatIdx[0] >= 0 && scatIdx[0] < reco.N() && scatCol[0] == kk::kColRecoCharged) {
        TLorentzVector er;
        er.SetVectM(reco.P(scatIdx[0]), kk::kMassElectron);
        kinReco = kk::Invariant(ebN, pbN, er);
        haveE = kinTrue.ok && kinReco.ok && kinReco.y > yMin;
      }
    }
    if (haveE) {
      ++S.nE;
      S.v[kQ2].push_back(kinReco.Q2 / kinTrue.Q2 - 1);
      S.v[kX].push_back(kinReco.x / kinTrue.x - 1);
    }

    // Lambda: B0-direction p pi- decays with both daughters reconstructed
    std::vector<int> recoOf = reco.RecoOfMC(ev.pdg.GetSize());
    for (auto& L : ev.Lambdas()) {
      if (L.fate != lb0::MCEvent::kPPi) {
        continue;
      }
      TVector3 p = ev.P(L.idx);
      TVector3 pBeamFrame = lb0::BeamFrame(p);
      double th = pBeamFrame.Theta() * 1000;
      if (th < 5.5 || th > 20 || pBeamFrame.Z() / Ep < xLMin) {
        continue;
      }
      if (recoOf[L.p] < 0 || recoOf[L.pi] < 0) {
        continue;
      }
      TLorentzVector lambdaTrue;
      lambdaTrue.SetVectM(p, lb0::kMassLambda);
      TLorentzVector lambdaReco;
      lambdaReco.SetVectM(reco.P(recoOf[L.p]) + reco.P(recoOf[L.pi]), lb0::kMassLambda);
      double tTrue = MinusT(pb, lambdaTrue);
      ++S.nL;
      S.v[kTt].push_back(MinusT(pbN, lambdaReco) - tTrue);
      S.v[kTb].push_back(MinusT(pbN, lambdaTrue) - tTrue);
      S.v[kTd].push_back(MinusT(pb, lambdaReco) - tTrue);
      double xLTrue = XLOf(pb, eb, lambdaTrue);
      double xLReco = XLOf(pbN, ebN, lambdaReco);
      S.v[kXL].push_back(xLReco - xLTrue);
      if (haveE) {
        S.v[kXK].push_back((kinReco.x / (1 - xLReco)) / (kinTrue.x / (1 - xLTrue)) - 1);
      }
    }
  }

  // --- 3. Histograms
  for (int q = 0; q < kNQ; ++q) {
    for (double a : S.v[q]) {
      S.h[q].Fill(a);
    }
  }
}

}  // namespace

void compare_ab(const char* filesA, const char* labelA, const char* filesB, const char* labelB, const char* outbase,
                const char* title, double xLMin = 0.6, double Ep = 130, double yMin = 0.05)
{
  gStyle->SetOptStat(0);

  // ===== Samples =====
  Sample S[2];
  const char* lab[2] = {labelA, labelB};
  const char* fl[2] = {filesA, filesB};
  for (int s = 0; s < 2; ++s) {
    S[s].label = lab[s];
    for (int q = 0; q < kNQ; ++q) {
      S[s].h[q] = TH1D(Form("h%d%d", s, q), Form(";%s;normalized", kQName[q]), 60, kQLo[q], kQHi[q]);
    }
    Fill(S[s], fl[s], xLMin, Ep, yMin);
  }

  // ===== Printout =====
  for (int s = 0; s < 2; ++s) {
    printf("== %s: %ld reconstructed B0-direction Lambdas (x_L > %.2g); %ld events with the electron method at y_e > %.2g\n",
           S[s].label.Data(), S[s].nL, xLMin, S[s].nE, yMin);
    for (int q = 0; q < kNQ; ++q) {
      printf("   %-52s %s\n", kQName[q], Q(S[s].v[q]).Data());
    }
  }

  // ===== Figure (2 x 3) =====
  TCanvas c("c", "", 2100, 1250);
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.026);
  tl.SetTextFont(62);
  tl.DrawLatex(0.5, 0.97, TString(title) + ": reconstruction with nominal beams vs truth with the event beams");
  TPad pm("pm", "", 0, 0, 1, 0.94);
  pm.Draw();
  pm.Divide(3, 2);
  const int show[6] = {kTt, kTb, kTd, kXL, kX, kXK};
  const int col[2] = {kBlack, kRed + 1};
  for (int i = 0; i < 6; ++i) {
    pm.cd(1 + i);
    int q = show[i];
    double mx = 0;
    for (int s = 0; s < 2; ++s) {
      if (S[s].h[q].Integral() > 0) {
        S[s].h[q].Scale(1. / S[s].h[q].Integral());
      }
      mx = std::max(mx, S[s].h[q].GetMaximum());
    }
    for (int s = 0; s < 2; ++s) {
      S[s].h[q].SetLineColor(col[s]);
      S[s].h[q].SetLineWidth(2);
      S[s].h[q].SetMaximum(1.3 * mx);
      S[s].h[q].SetMinimum(0);
      S[s].h[q].Draw(s ? "hist same" : "hist");
    }
    TLegend* lg = new TLegend(0.13, 0.72, 0.6, 0.88);
    lg->SetBorderSize(0);
    lg->SetTextSize(0.035);
    for (int s = 0; s < 2; ++s) {
      // central 68 %: robust against outliers
      std::vector<double> v = S[s].v[q];
      std::sort(v.begin(), v.end());
      double lo = v.empty() ? 0 : v[(size_t)(0.16 * (v.size() - 1))];
      double hi = v.empty() ? 0 : v[(size_t)(0.84 * (v.size() - 1))];
      lg->AddEntry(&S[s].h[q], S[s].label + Form(" (68 %%: [%+.3g, %+.3g])", lo, hi), "l");
    }
    lg->Draw();
  }
  c.SaveAs(TString(outbase) + ".png");
}
