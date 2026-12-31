// q2_reco.C
//
// Q2 of ep events at 9x130 from the reconstructed scattered electron, with the geometric cuts on its eta, against the
// true electron (study of 2026-12-31, results/19; the true-electron version is macros/dis/q2_eacc.C). Made in two steps.
//
// Samples: the simulated (ePIC, new B0, EICrecon) Pythia8 events of scripts/gen/q2_samples.sh: photoproduction
//   (q2photo_*, true Q2 > 0.05 GeV^2) and NC DIS (q2dis_*, Q2 > 1 GeV^2), joined at true Q2 = 1 GeV^2 as in q2_eacc.C
//   (photoproduction below, DIS above), with true W > wMin. Every event is weighted with the cross section of its kind
//   (pb): sigma x kept / generated of the generator trees (genTrees), divided by the events read of that kind.
// True kinematics: the beams (MCParticles, generatorStatus 4) and MCScatteredElectrons (KaonKin.h Invariant); eta of
//   the true electron in the lab (detector) frame.
// Reconstructed electron, three definitions (index d):
//   0 track   the charged particle matched to the true electron (best MC association): tracking only, by truth
//   1 EICrecon the largest-pT (head-on frame) negative ReconstructedElectrons candidate (EICrecon's cluster, 0.9-1.2):
//             KaonKin.h PickElectron, the "reco" electron of kaon_sensitivity.C
//   2 fixed   the same rule with EICrecon's cluster, else the largest barrel ScFi cluster of the track's MC particle,
//             and 0.9 <= E/p <= epHi (ElectronMatch.h FixedElectron; "fix16" of kaon_sensitivity.C, step 17)
//   "correct": the picked particle's MC particle is the true scattered electron.
//   Reconstructed Q2: the true beams and the reconstructed electron (electron method, Lorentz invariant); its eta in the
//   lab frame. Cuts as in q2_eacc.C: A |eta_e| < 3.5, B -3.5 < eta_e < 1.3 (true eta for the true electron, reconstructed
//   eta for the reconstructed one).
//
//   fill: reads the EICrecon files, fills the histograms below, saves them to <output>.root; printout: events per kind,
//     electron found / correct per definition, and per Q2 range the cross section with the true and the reconstructed
//     electron, the efficiency (found and correct, against true Q2) and the purity (correct among found, against
//     reconstructed Q2).
//   plot: from <output>.root, <output>.png / .pdf, six panels:
//     (a) dsigma/dQ2: true electron (all, |eta| < 3.5) and reconstructed Q2 with |eta_reco| < 3.5 (EICrecon, fixed)
//     (b) efficiency against true Q2: correct electron found, per definition, and the true |eta| < 3.5 acceptance
//     (c) purity against reconstructed Q2: correct among the picked electrons (EICrecon, fixed)
//     (d) Q2 resolution, reco / true - 1 against true Q2 (fixed, correct picks)
//     (e) reconstructed against true Q2 (fixed, all picks)
//     (f) eta of the reconstructed electron against reconstructed Q2 (fixed), with the detector eta edges
//
// Creates
//   fill: <output>.root (and the printout, on the screen)
//   plot: <output>.png, <output>.pdf
// Usage (from the repository top; normally run through scripts/make_results.sh, section 19):
//   root -l -b -q 'macros/dis/q2_reco.C+("fill","<EICrecon files>","<output>","<generator trees>")'
//   root -l -b -q 'macros/dis/q2_reco.C+("plot","<output>.root","<output>")'
// Arguments
//   mode      "fill" or "plot"
//   input     fill: comma-separated EICrecon output files or patterns (both kinds; q2photo in the name =
//             photoproduction); plot: the .root of fill
//   output    output name without extension
//   genTrees  fill: comma-separated generator trees (or shell patterns) of the simulated events (pythia8_dis_q2.cc,
//             from q2_samples.sh)
//   epHi      E/p upper edge of the fixed electron
//   wMin      true W cut [GeV]
#include "../common/LambdaB0.h"
#include "../kaon/ElectronMatch.h"
#include "../kaon/KaonKin.h"
#include "TCanvas.h"
#include "TChain.h"
#include "TEfficiency.h"
#include "TFile.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TLine.h"
#include "TNamed.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TParameter.h"
#include "TStyle.h"
#include "TSystem.h"
#include "TTreeReader.h"
#include "TTreeReaderArray.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

namespace {

// ===== Settings =====
const double kQ2Join = 1;              // photoproduction below, DIS above [GeV^2] (true Q2)
const double kEtaTracker = 3.5;        // cut A: |eta_e| < 3.5
const double kEtaBarrelForward = 1.3;  // cut B: -3.5 < eta_e < 1.3
const int kNSources = 2;               // 0 photoproduction, 1 DIS
const char* kSourceName[kNSources] = {"photo", "dis"};
const int kNCuts = 3;                  // 0 all, 1 cut A, 2 cut B
const char* kCutName[kNCuts] = {"all", "A", "B"};
const int kND = 3;                     // reconstructed electron definitions
const char* kDName[kND] = {"track", "eicrecon", "fixed"};
const char* kDLabel[kND] = {"track matched to the true e^{-}", "EICrecon e^{-} (E/p 0.9-1.2)", "fixed e^{-}"};
const int kNQ2 = 66;                   // Q2 binning as q2_eacc.C: 12 bins per decade, 10^-1.5 to 10^4
const double kLogQ2Min = -1.5;
const double kLogQ2Max = 4;
// Q2 ranges of the printout [GeV^2]
const std::vector<double> kQ2Table = {0.05, 0.1, 0.2, 0.3, 0.5, 1, 2, 10, 100, 1000, 5000};

// ===== Helpers =====
// n + 1 edges equally spaced in log10 from 10^lo to 10^hi
std::vector<double> LogEdges(int n, double lo, double hi)
{
  std::vector<double> edges(n + 1);
  for (int i = 0; i <= n; ++i) {
    edges[i] = std::pow(10, lo + (hi - lo) * i / n);
  }
  return edges;
}

// Comma-separated file names or shell patterns -> the files (patterns expanded with ls)
std::vector<TString> ExpandList(const char* list)
{
  std::vector<TString> out;
  for (auto* o : *TString(list).Tokenize(",")) {
    const TString item = ((TObjString*)o)->GetString();
    if (!item.Contains("*") && !item.Contains("?")) {
      out.push_back(item);
      continue;
    }
    const TString found = gSystem->GetFromPipe(Form("ls %s 2>/dev/null", item.Data()));
    for (auto* f : *found.Tokenize("\n")) {
      out.push_back(((TObjString*)f)->GetString());
    }
  }
  return out;
}

// Which electron cuts an electron at eta passes (index 0 = all, always true)
std::vector<bool> PassCuts(double eta)
{
  const bool a = std::fabs(eta) < kEtaTracker;
  const bool b = eta > -kEtaTracker && eta < kEtaBarrelForward;
  return {true, a, b};
}

// Range index of q2 in kQ2Table (-1 outside)
int TableRange(double q2)
{
  for (size_t t = 0; t + 1 < kQ2Table.size(); ++t) {
    if (q2 >= kQ2Table[t] && q2 < kQ2Table[t + 1]) {
      return t;
    }
  }
  return -1;
}

// MC particle of ReconstructedParticles entry k: the charged particle with the same momentum (within 1e-4 relative) and
// its best MC association; -1 if none
int McOfParticle(const TVector3& p, const std::vector<TVector3>& chargedP, const std::vector<int>& chargedMC)
{
  for (size_t c = 0; c < chargedP.size(); ++c) {
    if ((chargedP[c] - p).Mag() < 1e-4 * p.Mag()) {
      return chargedMC[c];
    }
  }
  return -1;
}

// Cross section of the kept events of each kind [pb], from the generator trees: sigma x kept / generated (sigma of the
// trees weighted by their generated events)
void KeptCrossSections(const char* genTrees, double sigmaKept[kNSources])
{
  double sigmaTimesN[kNSources] = {0, 0};
  double nGen[kNSources] = {0, 0};
  double nKept[kNSources] = {0, 0};
  for (const TString& name : ExpandList(genTrees)) {
    TFile f(name);
    const TString settings = ((TNamed*)f.Get("settings"))->GetTitle();
    const int s = settings.Contains("mode=photo") ? 0 : 1;
    const double sigma = ((TParameter<double>*)f.Get("sigma_pb"))->GetVal();
    const double n = ((TParameter<double>*)f.Get("nGenerated"))->GetVal();
    sigmaTimesN[s] += sigma * n;
    nGen[s] += n;
    nKept[s] += ((TParameter<double>*)f.Get("nKept"))->GetVal();
  }
  for (int s = 0; s < kNSources; ++s) {
    sigmaKept[s] = nGen[s] > 0 ? sigmaTimesN[s] / nGen[s] * nKept[s] / nGen[s] : 0;
    printf("%-6s generator trees: %.0f generated, %.0f kept, sigma of the kept events %.6g pb\n", kSourceName[s],
           nGen[s], nKept[s], sigmaKept[s]);
  }
}

// ===== Fill =====
void Fill(const char* input, const char* output, const char* genTrees, double epHi, double wMin)
{
  // --- 1. Files per kind, weights
  std::vector<TString> files[kNSources];
  for (auto* o : *TString(input).Tokenize(",")) {
    const TString pattern = ((TObjString*)o)->GetString();
    const int s = pattern.Contains("q2photo") ? 0 : 1;
    files[s].push_back(pattern);
  }
  double sigmaKept[kNSources];
  KeptCrossSections(genTrees, sigmaKept);

  // --- 2. Histograms
  const std::vector<double> q2Edges = LogEdges(kNQ2, kLogQ2Min, kLogQ2Max);
  TH1D* hTrue[kNCuts];       // true Q2, cut on the true eta, cross section
  TH1D* nTrue[kNCuts];       // the same, events
  for (int c = 0; c < kNCuts; ++c) {
    hTrue[c] = new TH1D(Form("hTrue_%s", kCutName[c]), ";true Q^{2} [GeV^{2}];#sigma per bin [pb]", kNQ2,
                        q2Edges.data());
    hTrue[c]->Sumw2();
    nTrue[c] = new TH1D(Form("nTrue_%s", kCutName[c]), ";true Q^{2} [GeV^{2}];events", kNQ2, q2Edges.data());
  }
  TH1D* hReco[kND][kNCuts];  // reconstructed Q2, cut on the reconstructed eta, cross section
  TH1D* nFound[kND];         // true Q2: an electron found (events)
  TH1D* nCorrect[kND];       // true Q2: the correct electron found (events)
  TH1D* hPick[kND];          // reconstructed Q2 (|eta_reco| < 3.5): picked, cross section
  TH1D* hPickCorrect[kND];   // the same, correct picks
  for (int d = 0; d < kND; ++d) {
    for (int c = 0; c < kNCuts; ++c) {
      hReco[d][c] = new TH1D(Form("hReco_%s_%s", kDName[d], kCutName[c]),
                             ";reconstructed Q^{2} [GeV^{2}];#sigma per bin [pb]", kNQ2, q2Edges.data());
      hReco[d][c]->Sumw2();
    }
    nFound[d] = new TH1D(Form("nFound_%s", kDName[d]), ";true Q^{2} [GeV^{2}];events", kNQ2, q2Edges.data());
    nCorrect[d] = new TH1D(Form("nCorrect_%s", kDName[d]), ";true Q^{2} [GeV^{2}];events", kNQ2, q2Edges.data());
    hPick[d] = new TH1D(Form("hPick_%s", kDName[d]), ";reconstructed Q^{2} [GeV^{2}];#sigma per bin [pb]", kNQ2,
                        q2Edges.data());
    hPick[d]->Sumw2();
    hPickCorrect[d] = new TH1D(Form("hPickCorrect_%s", kDName[d]), ";reconstructed Q^{2} [GeV^{2}];#sigma per bin [pb]",
                               kNQ2, q2Edges.data());
    hPickCorrect[d]->Sumw2();
  }
  TH2D hRes("hRes", ";true Q^{2} [GeV^{2}];Q^{2}_{reco} / Q^{2}_{true} - 1", kNQ2, q2Edges.data(), 80, -0.2, 0.2);
  TH2D hMig("hMig", ";true Q^{2} [GeV^{2}];reconstructed Q^{2} [GeV^{2}]", kNQ2, q2Edges.data(), kNQ2, q2Edges.data());
  TH2D hEtaReco("hEtaReco", ";reconstructed Q^{2} [GeV^{2}];reconstructed #eta_{e}", kNQ2, q2Edges.data(), 110, -7, 4);

  // printout accumulators per Q2 range: true (cut A on true eta) and reconstructed (cut A on reco eta) cross sections,
  // efficiency counts, purity sums
  const int nTable = kQ2Table.size() - 1;
  std::vector<double> tabTrueA(nTable, 0);
  std::vector<std::vector<double>> tabRecoA(kND, std::vector<double>(nTable, 0));
  std::vector<long> tabAll(nTable, 0);
  std::vector<std::vector<long>> tabCorrect(kND, std::vector<long>(nTable, 0));
  std::vector<std::vector<double>> tabPick(kND, std::vector<double>(nTable, 0));
  std::vector<std::vector<double>> tabPickCorrect(kND, std::vector<double>(nTable, 0));

  // --- 3. Events, per kind
  for (int s = 0; s < kNSources; ++s) {
    if (files[s].empty()) {
      continue;
    }
    TChain chain("events");
    for (const TString& pattern : files[s]) {
      chain.Add(pattern);
    }
    const long nEntries = chain.GetEntries();
    const double weight = nEntries > 0 ? sigmaKept[s] / nEntries : 0;
    TTreeReader r(&chain);
    lb0::MCEvent ev(r);
    lb0::RecoEvent reco(r, lb0::Seeding("hit"));
    TTreeReaderArray<int> mcScat(r, "MCScatteredElectrons_objIdx.index");
    TTreeReaderArray<float> rpx(r, "ReconstructedParticles.momentum.x");
    TTreeReaderArray<float> rpy(r, "ReconstructedParticles.momentum.y");
    TTreeReaderArray<float> rpz(r, "ReconstructedParticles.momentum.z");
    TTreeReaderArray<float> rq(r, "ReconstructedParticles.charge");
    TTreeReaderArray<int> eleIdx(r, "ReconstructedElectrons_objIdx.index");
    em::FixedElectron fixer(r);
    long nRead = 0;
    long nNoTrue = 0;
    long nUsed = 0;
    long found[kND] = {0, 0, 0};
    long correct[kND] = {0, 0, 0};
    while (r.Next()) {
      ++nRead;
      // --- 3a. True kinematics; the kind's side of the join, W cut
      TLorentzVector eb;
      TLorentzVector pb;
      kk::TrueBeams(ev, lb0::kMassProton, eb, pb);
      if (!mcScat.GetSize() || mcScat[0] < 0) {
        ++nNoTrue;
        continue;
      }
      const int im = mcScat[0];
      TLorentzVector et;
      et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kk::kMassElectron);
      const kk::Kin kinTrue = kk::Invariant(eb, pb, et);
      if (!kinTrue.ok) {
        ++nNoTrue;
        continue;
      }
      const double w2 = (pb + eb - et).M2();
      const bool sideOk = s == 0 ? kinTrue.Q2 < kQ2Join : kinTrue.Q2 >= kQ2Join;
      if (!sideOk || w2 < wMin * wMin) {
        continue;
      }
      ++nUsed;
      const std::vector<bool> passTrue = PassCuts(et.Eta());
      for (int c = 0; c < kNCuts; ++c) {
        if (passTrue[c]) {
          hTrue[c]->Fill(kinTrue.Q2, weight);
          nTrue[c]->Fill(kinTrue.Q2);
        }
      }
      const int tTrue = TableRange(kinTrue.Q2);
      if (tTrue >= 0) {
        ++tabAll[tTrue];
        if (passTrue[1]) {
          tabTrueA[tTrue] += weight;
        }
      }

      // --- 3b. The three reconstructed electrons: momentum (lab) and correct or not
      const TLorentzRotation toHeadOn = kk::HeadOnFrame(eb, pb);
      std::vector<TVector3> chargedP;
      for (int c = 0; c < reco.N(); ++c) {
        chargedP.push_back(reco.P(c));
      }
      const std::vector<int> chargedMC = reco.BestMC();
      TVector3 pReco[kND];
      bool has[kND] = {false, false, false};
      bool isCorrect[kND] = {false, false, false};
      // track matched to the true electron
      for (int c = 0; c < reco.N(); ++c) {
        if (chargedMC[c] == im) {
          pReco[0] = chargedP[c];
          has[0] = true;
          isCorrect[0] = true;
          break;
        }
      }
      // EICrecon and fixed electron: index in ReconstructedParticles
      const em::IndexList candidates = fixer.Candidates(0.9, epHi, true, chargedP, chargedMC);
      const int pick[2] = {kk::PickElectron(eleIdx, rpx, rpy, rpz, rq, toHeadOn),
                           kk::PickElectron(candidates, rpx, rpy, rpz, rq, toHeadOn)};
      for (int j = 0; j < 2; ++j) {
        const int k = pick[j];
        if (k < 0) {
          continue;
        }
        pReco[j + 1].SetXYZ(rpx[k], rpy[k], rpz[k]);
        has[j + 1] = true;
        isCorrect[j + 1] = McOfParticle(pReco[j + 1], chargedP, chargedMC) == im;
      }

      // --- 3c. Reconstructed Q2 and histograms
      for (int d = 0; d < kND; ++d) {
        if (!has[d]) {
          continue;
        }
        ++found[d];
        nFound[d]->Fill(kinTrue.Q2);
        if (isCorrect[d]) {
          ++correct[d];
          nCorrect[d]->Fill(kinTrue.Q2);
          if (tTrue >= 0) {
            ++tabCorrect[d][tTrue];
          }
        }
        TLorentzVector er;
        er.SetVectM(pReco[d], kk::kMassElectron);
        const kk::Kin kinReco = kk::Invariant(eb, pb, er);
        if (!kinReco.ok) {
          continue;
        }
        const std::vector<bool> passReco = PassCuts(er.Eta());
        for (int c = 0; c < kNCuts; ++c) {
          if (passReco[c]) {
            hReco[d][c]->Fill(kinReco.Q2, weight);
          }
        }
        if (!passReco[1]) {
          continue;
        }
        hPick[d]->Fill(kinReco.Q2, weight);
        if (isCorrect[d]) {
          hPickCorrect[d]->Fill(kinReco.Q2, weight);
        }
        const int tReco = TableRange(kinReco.Q2);
        if (tReco >= 0) {
          tabRecoA[d][tReco] += weight;
          tabPick[d][tReco] += weight;
          if (isCorrect[d]) {
            tabPickCorrect[d][tReco] += weight;
          }
        }
        if (d == 2) {
          hMig.Fill(kinTrue.Q2, kinReco.Q2, weight);
          hEtaReco.Fill(kinReco.Q2, er.Eta(), weight);
          if (isCorrect[d]) {
            hRes.Fill(kinTrue.Q2, kinReco.Q2 / kinTrue.Q2 - 1, weight);
          }
        }
      }
    }
    printf("%-6s: %ld events read (%.6g pb/event), %ld without a true scattered electron, %ld used (its true Q2 side "
           "of the join, W > %g GeV)\n", kSourceName[s], nRead, weight, nNoTrue, nUsed, wMin);
    for (int d = 0; d < kND; ++d) {
      printf("        %-9s electron found in %6.2f %% of the used events, correct %6.2f %%\n", kDName[d],
             lb0::Pct(found[d], nUsed), lb0::Pct(correct[d], nUsed));
    }
  }

  // --- 4. Printout per Q2 range
  printf("\nPer Q2 range (W > %g GeV; photoproduction below true Q2 = 1, DIS above; fixed e: E/p 0.9-%.1f)\n", wMin, epHi);
  printf("sigma [pb] with |eta_e| < 3.5: true electron (true Q2, true eta), reconstructed (reco Q2, reco eta)\n");
  printf("%-16s %11s %11s %11s %11s\n", "Q2 [GeV^2]", "true", "track", "EICrecon", "fixed");
  for (int t = 0; t < nTable; ++t) {
    printf("%6.2f - %-7.6g %11.5g %11.5g %11.5g %11.5g\n", kQ2Table[t], kQ2Table[t + 1], tabTrueA[t], tabRecoA[0][t],
           tabRecoA[1][t], tabRecoA[2][t]);
  }
  printf("\nefficiency (correct electron found, any eta) against true Q2 [%%]; events of the range in brackets\n");
  printf("%-16s %9s %9s %9s %9s\n", "Q2 [GeV^2]", "events", "track", "EICrecon", "fixed");
  for (int t = 0; t < nTable; ++t) {
    printf("%6.2f - %-7.6g %9ld %9.2f %9.2f %9.2f\n", kQ2Table[t], kQ2Table[t + 1], tabAll[t],
           lb0::Pct(tabCorrect[0][t], tabAll[t]), lb0::Pct(tabCorrect[1][t], tabAll[t]),
           lb0::Pct(tabCorrect[2][t], tabAll[t]));
  }
  printf("\npurity (correct among the picked electrons with |eta_reco| < 3.5, cross-section weighted) against "
         "reconstructed Q2 [%%]\n");
  printf("%-16s %9s %9s\n", "Q2 [GeV^2]", "EICrecon", "fixed");
  for (int t = 0; t < nTable; ++t) {
    printf("%6.2f - %-7.6g %9.2f %9.2f\n", kQ2Table[t], kQ2Table[t + 1],
           tabPick[1][t] > 0 ? 100 * tabPickCorrect[1][t] / tabPick[1][t] : 0.,
           tabPick[2][t] > 0 ? 100 * tabPickCorrect[2][t] / tabPick[2][t] : 0.);
  }

  // --- 5. Save
  TFile file(TString(output) + ".root", "RECREATE");
  for (int c = 0; c < kNCuts; ++c) {
    hTrue[c]->Write();
    nTrue[c]->Write();
  }
  for (int d = 0; d < kND; ++d) {
    for (int c = 0; c < kNCuts; ++c) {
      hReco[d][c]->Write();
    }
    nFound[d]->Write();
    nCorrect[d]->Write();
    hPick[d]->Write();
    hPickCorrect[d]->Write();
  }
  hRes.Write();
  hMig.Write();
  hEtaReco.Write();
  TParameter<double>("epHi", epHi).Write();
  TParameter<double>("wMin", wMin).Write();
  file.Close();
}

// ===== Plot =====
// Log-x frame over the plotted Q2 range (DrawFrame also draws the title)
void Frame(const char* title, double yMin, double yMax, bool logY)
{
  gPad->SetLogx();
  if (logY) {
    gPad->SetLogy();
  }
  gPad->DrawFrame(0.05, yMin, 1e4, yMax, title);
}

// Vertical dashed line at the join Q2 = 1
void JoinLine(double yLow, double yHigh)
{
  TLine* l = new TLine(kQ2Join, yLow, kQ2Join, yHigh);
  l->SetLineStyle(2);
  l->SetLineColor(kGray + 2);
  l->Draw();
}

// dsigma/dQ2 [pb/GeV^2] of a cross-section-per-bin histogram, styled
TH1D* Density(TFile& f, const char* name, int color, int marker)
{
  TH1D* h = (TH1D*)f.Get(name)->Clone(Form("density_%s", name));
  h->Scale(1, "width");
  h->SetLineColor(color);
  h->SetMarkerColor(color);
  h->SetMarkerStyle(marker);
  h->SetMarkerSize(0.7);
  return h;
}

// Draws a 2D map (log z) over the plotted Q2 range
void Map(TFile& f, const char* name, const char* title, bool logY)
{
  TH2D* h = (TH2D*)f.Get(name);
  h->SetTitle(title);
  h->SetStats(0);
  h->GetXaxis()->SetRangeUser(0.05, 1e4);
  if (logY) {
    h->GetYaxis()->SetRangeUser(0.05, 1e4);
  }
  h->GetZaxis()->SetTitle("#sigma per bin [pb]");
  h->GetZaxis()->SetTitleOffset(1.3);
  h->Draw("colz");
  gPad->SetLogx();
  gPad->SetLogz();
  if (logY) {
    gPad->SetLogy();
  }
  gPad->SetRightMargin(0.17);
}

void Plot(const char* input, const char* output)
{
  TFile f(input);
  const double epHi = ((TParameter<double>*)f.Get("epHi"))->GetVal();
  const double wMin = ((TParameter<double>*)f.Get("wMin"))->GetVal();
  gStyle->SetOptStat(0);
  gStyle->SetOptTitle(1);
  gStyle->SetTitleFontSize(0.05);
  gStyle->SetPalette(kBird);
  TCanvas canvas("cQ2reco", "", 1800, 1100);
  canvas.Divide(3, 2);
  const char* fixedLabel = Form("fixed e^{-} (E/p 0.9-%.1f)", epHi);
  const int dColors[kND] = {kGreen + 2, kBlue + 1, kRed + 1};
  const int dMarkers[kND] = {22, 24, 20};

  // --- (a) dsigma/dQ2, true and reconstructed
  canvas.cd(1);
  TH1D* trueAll = Density(f, "hTrue_all", kGray + 1, 1);
  TH1D* trueA = Density(f, "hTrue_A", kBlack, 1);
  TH1D* recoE = Density(f, "hReco_eicrecon_A", dColors[1], dMarkers[1]);
  TH1D* recoF = Density(f, "hReco_fixed_A", dColors[2], dMarkers[2]);
  const double yMax = trueAll->GetMaximum() * 5;
  Frame(Form("(a) ep 9#times130, W > %g GeV, simulated;Q^{2} [GeV^{2}] (true / reconstructed);d#sigma/dQ^{2} [pb/GeV^{2}]",
             wMin), 1e-3, yMax,
        true);
  trueAll->Draw("hist same");
  trueA->Draw("hist same");
  recoE->Draw("E1 same");
  recoF->Draw("E1 same");
  JoinLine(1e-3, yMax);
  TLegend* legA = new TLegend(0.40, 0.66, 0.89, 0.88);
  legA->AddEntry(trueAll, "true e^{-}, all", "l");
  legA->AddEntry(trueA, "true e^{-}, |#eta_{e}| < 3.5", "l");
  legA->AddEntry(recoE, "EICrecon e^{-}, |#eta_{reco}| < 3.5", "lp");
  legA->AddEntry(recoF, "fixed e^{-}, |#eta_{reco}| < 3.5", "lp");
  legA->Draw();

  // --- (b) efficiency against true Q2
  canvas.cd(2);
  Frame("(b) correct e^{-} found;true Q^{2} [GeV^{2}];efficiency", 0, 1.1, false);
  TH1D* nAll = (TH1D*)f.Get("nTrue_all");
  TEfficiency* acceptance = new TEfficiency(*(TH1D*)f.Get("nTrue_A"), *nAll);
  acceptance->SetStatisticOption(TEfficiency::kFCP);
  lb0::Style(*acceptance, kBlack, 1);
  acceptance->SetLineStyle(2);
  acceptance->Draw("L same");
  TLegend* legB = new TLegend(0.42, 0.18, 0.88, 0.40);
  legB->AddEntry(acceptance, "true |#eta_{e}| < 3.5", "l");
  for (int d = 0; d < kND; ++d) {
    TEfficiency* e = new TEfficiency(*(TH1D*)f.Get(Form("nCorrect_%s", kDName[d])), *nAll);
    e->SetStatisticOption(TEfficiency::kFCP);
    lb0::Style(*e, dColors[d], dMarkers[d]);
    e->SetMarkerSize(0.8);
    e->Draw("P same");
    legB->AddEntry(e, d == 2 ? fixedLabel : kDLabel[d], "p");
  }
  JoinLine(0, 1.1);
  legB->Draw();

  // --- (c) purity against reconstructed Q2
  canvas.cd(3);
  Frame("(c) picked e^{-} correct, |#eta_{reco}| < 3.5;reconstructed Q^{2} [GeV^{2}];purity", 0, 1.1, false);
  TLegend* legC = new TLegend(0.42, 0.18, 0.88, 0.32);
  for (int d = 1; d < kND; ++d) {
    TH1D* purity = (TH1D*)f.Get(Form("hPickCorrect_%s", kDName[d]))->Clone(Form("purity_%s", kDName[d]));
    purity->Divide(purity, (TH1D*)f.Get(Form("hPick_%s", kDName[d])), 1, 1, "B");
    purity->SetLineColor(dColors[d]);
    purity->SetMarkerColor(dColors[d]);
    purity->SetMarkerStyle(dMarkers[d]);
    purity->SetMarkerSize(0.8);
    purity->Draw("E1 same");
    legC->AddEntry(purity, d == 2 ? fixedLabel : kDLabel[d], "p");
  }
  JoinLine(0, 1.1);
  legC->Draw();

  // --- (d) resolution, (e) migration, (f) reconstructed eta
  canvas.cd(4);
  Map(f, "hRes", Form("(d) Q^{2} resolution, %s, correct", fixedLabel), false);
  // room for the y title (Q2 reco / true - 1)
  gPad->SetLeftMargin(0.17);
  ((TH2D*)f.Get("hRes"))->GetYaxis()->SetTitleOffset(1.6);
  ((TH2D*)f.Get("hRes"))->GetYaxis()->SetTitle("Q^{2}_{rec} / Q^{2}_{true} - 1");
  canvas.cd(5);
  Map(f, "hMig", Form("(e) reconstructed vs true Q^{2}, %s", fixedLabel), true);
  TLine* diagonal = new TLine(0.05, 0.05, 1e4, 1e4);
  diagonal->SetLineStyle(2);
  diagonal->Draw();
  canvas.cd(6);
  Map(f, "hEtaReco", Form("(f) reconstructed #eta_{e}, %s", fixedLabel), false);
  const double edges[4] = {-3.5, 3.5, -3.66, -1.75};
  const int edgeColor[4] = {kRed + 1, kRed + 1, kGray + 2, kGray + 2};
  const int edgeStyle[4] = {1, 1, 2, 2};
  for (int i = 0; i < 4; ++i) {
    TLine* l = new TLine(0.05, edges[i], 1e4, edges[i]);
    l->SetLineColor(edgeColor[i]);
    l->SetLineStyle(edgeStyle[i]);
    l->SetLineWidth(2);
    l->Draw();
  }

  lb0::SpaceTitles(&canvas);
  canvas.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  canvas.SaveAs(TString(output) + ".pdf");
}

}  // namespace

// ===== Main =====
void q2_reco(const char* mode, const char* input, const char* output, const char* genTrees = "", double epHi = 1.6,
             double wMin = 5)
{
  if (TString(mode) == "fill") {
    Fill(input, output, genTrees, epHi, wMin);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be fill or plot\n");
  }
}
