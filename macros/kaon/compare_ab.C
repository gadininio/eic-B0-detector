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
// Two steps (mode):
//   fill: reads both samples once, prints the numbers, and saves to <output>.root everything the figure needs (the
//     histograms, the central 68 % of each quantity as TVectorD, the labels and the title as TNamed);
//   plot: reads only that .root file and draws the figure (seconds).
//
// Creates
//   fill: <output>.root (and the printout, on the screen: median, [16 %, 84 %], RMS)
//   plot: <output>.png, <output>.pdf (2 x 3, sample A black, sample B red)
// Usage (from the repository top; normally run through scripts/make_results.sh, section 12):
//   root -l -b -q 'macros/kaon/compare_ab.C+("fill","<filesA>","<labelA>","<filesB>","<labelB>","<outbase>","<title>")' > <outbase>.txt
//   root -l -b -q 'macros/kaon/compare_ab.C+("plot","<outbase>.root","","","","<outbase>")'
// Arguments
//   mode               "fill" or "plot"
//   filesA, filesB     fill: comma-separated lists of EICrecon output files or patterns;
//                      plot: filesA = the .root file of the fill, filesB unused ("")
//   labelA, labelB     fill: legend labels (plot: unused, "")
//   output             output name without extension
//   title              fill: title prefix
//   xLMin              fill: x_L cut;  Ep  proton beam energy [GeV] (for the x_L cut: p_z(beam frame) / Ep)
//   yMin               fill: cut on the reconstructed y_e
#include "../common/LambdaB0.h"
#include "KaonKin.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TFile.h"
#include "TNamed.h"
#include "TVectorD.h"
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
void ReadSample(Sample& S, const char* files, double xLMin, double Ep, double yMin) {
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

// ===== Fill =====
// Both samples: read, print, and save the histograms, the central 68 % of each quantity, labels and title to <outbase>.root
void Fill(const char* filesA, const char* labelA, const char* filesB, const char* labelB, const char* outbase,
          const char* title, double xLMin, double Ep, double yMin) {
  // --- 1. Samples
  Sample S[2];
  const char* lab[2] = {labelA, labelB};
  const char* fl[2] = {filesA, filesB};
  for (int s = 0; s < 2; ++s) {
    S[s].label = lab[s];
    for (int q = 0; q < kNQ; ++q) {
      S[s].h[q] = TH1D(Form("h%d%d", s, q), Form(";%s;normalized", kQName[q]), 60, kQLo[q], kQHi[q]);
    }
    ReadSample(S[s], fl[s], xLMin, Ep, yMin);
  }

  // --- 2. Printout
  for (int s = 0; s < 2; ++s) {
    printf("== %s: %ld reconstructed B0-direction Lambdas (x_L > %.2g); %ld events with the electron method at y_e > %.2g\n",
           S[s].label.Data(), S[s].nL, xLMin, S[s].nE, yMin);
    for (int q = 0; q < kNQ; ++q) {
      printf("   %-52s %s\n", kQName[q], Q(S[s].v[q]).Data());
    }
  }

  // --- 3. Save: histograms h<sample><quantity>, label<sample>, lo68_<sample> / hi68_<sample> (per quantity), title
  TFile file(TString(outbase) + ".root", "RECREATE");
  for (int s = 0; s < 2; ++s) {
    TVectorD lo68(kNQ);
    TVectorD hi68(kNQ);
    for (int q = 0; q < kNQ; ++q) {
      S[s].h[q].Write();
      // central 68 %: robust against outliers
      std::vector<double> v = S[s].v[q];
      std::sort(v.begin(), v.end());
      lo68[q] = v.empty() ? 0 : v[(size_t)(0.16 * (v.size() - 1))];
      hi68[q] = v.empty() ? 0 : v[(size_t)(0.84 * (v.size() - 1))];
    }
    lo68.Write(TString::Format("lo68_%d", s));
    hi68.Write(TString::Format("hi68_%d", s));
    TNamed label(TString::Format("label%d", s), S[s].label);
    label.Write();
  }
  TNamed titleNamed("title", title);
  titleNamed.Write();
  file.Close();
}

// ===== Plot =====
// The figure from the .root file of the fill (input); output = name of the figure without extension
void Plot(const char* input, const char* output) {
  TFile* file = TFile::Open(input);
  if (!file || file->IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  gStyle->SetOptStat(0);

  // --- 1. Read histograms, central 68 %, labels, title
  TH1D* h[2][kNQ];
  TVectorD* lo68[2];
  TVectorD* hi68[2];
  TString label[2];
  for (int s = 0; s < 2; ++s) {
    for (int q = 0; q < kNQ; ++q) {
      h[s][q] = file->Get<TH1D>(Form("h%d%d", s, q));
    }
    lo68[s] = file->Get<TVectorD>(TString::Format("lo68_%d", s));
    hi68[s] = file->Get<TVectorD>(TString::Format("hi68_%d", s));
    label[s] = file->Get<TNamed>(TString::Format("label%d", s))->GetTitle();
  }
  const TString title = file->Get<TNamed>("title")->GetTitle();

  // --- 2. Figure (2 x 3)
  TCanvas c("c", "", 2100, 1250);
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.026);
  tl.SetTextFont(62);
  tl.DrawLatex(0.5, 0.97, title + ": reconstruction with nominal beams vs truth with the event beams");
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
      if (h[s][q]->Integral() > 0) {
        h[s][q]->Scale(1. / h[s][q]->Integral());
      }
      mx = std::max(mx, h[s][q]->GetMaximum());
    }
    for (int s = 0; s < 2; ++s) {
      h[s][q]->SetLineColor(col[s]);
      h[s][q]->SetLineWidth(2);
      h[s][q]->SetMaximum(1.3 * mx);
      h[s][q]->SetMinimum(0);
      h[s][q]->Draw(s ? "hist same" : "hist");
    }
    TLegend* lg = new TLegend(0.13, 0.72, 0.6, 0.88);
    lg->SetBorderSize(0);
    lg->SetTextSize(0.035);
    for (int s = 0; s < 2; ++s) {
      // central 68 % (from the fill step)
      lg->AddEntry(h[s][q], label[s] + Form(" (68 %%: [%+.3g, %+.3g])", (*lo68[s])[q], (*hi68[s])[q]), "l");
    }
    lg->Draw();
  }
  lb0::SpaceTitles(&c);
  c.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(output) + ".pdf");
}

}  // namespace

// ===== Main: fill or plot =====
void compare_ab(const char* mode, const char* filesA, const char* labelA, const char* filesB, const char* labelB,
                const char* output, const char* title = "", double xLMin = 0.6, double Ep = 130, double yMin = 0.05)
{
  if (TString(mode) == "fill") {
    Fill(filesA, labelA, filesB, labelB, output, title, xLMin, Ep, yMin);
  } else if (TString(mode) == "plot") {
    Plot(filesA, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
