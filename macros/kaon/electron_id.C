// electron_id.C
//
// Scattered-electron finding without truth, for the kaon structure function analysis (Lambda-tagged DIS, 9x130).
// Until now the analysis used the truth-matched track (ScatteredElectronsTruth). Here:
//   candidates = EICrecon ReconstructedElectrons (charged ReconstructedParticles with an ECal cluster and
//                0.9 < E/p < 1.2), negative charge only;
//   choice (head-on frame, from the event's beams):
//     "E-pz"   the candidate for which E - pz of (candidate + all other ReconstructedParticles) is closest to 2 E_e.
//              NOTE: not a real discriminant as implemented: every candidate is in the sum anyway, only the mass
//              hypothesis changes, so it gives the same choice as "max pT" in practice. E - pz is an event-level cut.
//     "max pT" the candidate with the largest pT
// Compared with truth: the true scattered electron's reconstructed track (ScatteredElectronsTruth, matched to
//   ReconstructedParticles by momentum). Per true-y bin: fraction of events with >= 1 candidate, with the true electron
//   among the candidates, and with the chosen candidate = the true electron; x resolution of the hybrid method (DA if
//   y_DA < yHybrid (0.05), else electron) with the chosen electron vs with the truth-matched one.
// Also, for events with a B0-direction Lambda (5.5-20 mrad) at x_L > xLMin (the kaon SF sample), the same fractions.
//
// Two steps (mode):
//   fill: reads the events once, prints the tables and saves to <output>.root the histograms of the figure (hEmP: event
//     E - pz for the events with a candidate; hEmPt: the same when the chosen candidate is the true electron);
//   plot: draws the figure from that .root file only (seconds).
//
// Creates
//   fill: <output>.root (and the printout, on the screen)
//   plot: <output>.png, <output>.pdf (event E - pz for the events with a candidate)
// Usage (from the repository top; normally run through scripts/make_results.sh, sections 11 and 13):
//   root -l -b -q 'macros/kaon/electron_id.C+("fill","<files>","<outbase>")' > <outbase>.txt
//   root -l -b -q 'macros/kaon/electron_id.C+("plot","<outbase>.root","<outbase>")'
// Arguments
//   mode       "fill" or "plot"
//   input      fill: comma-separated list of EICrecon output files or patterns (E_p = 130 GeV if the names contain
//              9x130, else 275 GeV); plot: the .root file of the fill
//   output     output name without extension
//   xLMin      fill: x_L cut of the kaon SF sample (the printout label says 0.6)
//   yHybrid    fill: DA / electron switch of the hybrid method
#include "../common/LambdaB0.h"
#include "KaonKin.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TFile.h"
#include <cstdio>

namespace {

// ===== Plot =====
// The figure from the .root file of the fill (input): event E - pz; output = name of the figure without extension
void Plot(const char* input, const char* output)
{
  // --- 1. Histograms
  TFile* file = TFile::Open(input);
  if (!file || file->IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  TH1D* hEmP = file->Get<TH1D>("hEmP");
  TH1D* hEmPt = file->Get<TH1D>("hEmPt");

  // --- 2. Figure
  gStyle->SetOptStat(0);
  TCanvas c("c", "", 900, 700);
  hEmP->SetLineWidth(2);
  hEmPt->SetLineColor(kGreen + 2);
  hEmPt->SetLineWidth(2);
  hEmP->Draw("hist");
  hEmPt->Draw("hist same");
  TLegend lg(0.13, 0.75, 0.6, 0.88);
  lg.SetBorderSize(0);
  lg.AddEntry(hEmP, "events with an electron candidate", "l");
  lg.AddEntry(hEmPt, "  chosen candidate = true electron", "l");
  lg.Draw();
  lb0::SpaceTitles(&c);
  c.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(output) + ".pdf");
}

// ===== Fill: printout and output file =====
void Fill(const char* files, const char* outbase, double xLMin, double yHybrid)
{
  using namespace lb0;
  using namespace kk;
  TString fsn(files);
  const double Ep = fsn.Contains("9x130") ? 130 : 275;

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
  TTreeReaderArray<int> eleIdx(r, "ReconstructedElectrons_objIdx.index");

  // ===== Bins and counters =====
  const int ny = 5;
  const double yb[ny + 1] = {0, 0.01, 0.05, 0.2, 0.5, 1};   // true y bins
  enum { kAll, kSel };   // all events / events with a B0-direction Lambda at x_L > xLMin
  // [event group][(choice method)][y bin]; choice method 0 = E-pz, 1 = max pT
  long N[2][ny] = {{0}};          // events
  long Ncand[2][ny] = {{0}};      // with >= 1 candidate
  long Nin[2][ny] = {{0}};        // with the true electron among the candidates
  long Nok[2][2][ny] = {{{0}}};   // with the chosen candidate = the true electron
  std::vector<double> dxT[ny];      // x hybrid reco/true - 1, truth-matched electron
  std::vector<double> dxR[2][ny];   // ... chosen electron (per choice method)
  TH1D hEmP("hEmP", "E - p_{z} of the event, chosen candidate (E-p_{z} method);#Sigma(E - p_{z}) [GeV];events", 60, 0, 30);
  TH1D hEmPt("hEmPt", "", 60, 0, 30);
  long nEv = 0;

  // ===== Event loop =====
  while (r.Next()) {
    ++nEv;
    // --- 1. True kinematics, y bin, kaon-SF event?
    TLorentzVector eb;
    TLorentzVector pb;
    TrueBeams(ev, kMassProton, eb, pb);
    if (!mcScat.GetSize() || mcScat[0] < 0) {
      continue;
    }
    int im = mcScat[0];
    TLorentzVector et;
    et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kMassElectron);
    Kin kinTrue = Invariant(eb, pb, et);
    if (!kinTrue.ok) {
      continue;
    }
    int iy = -1;
    for (int k = 0; k < ny; ++k) {
      if (kinTrue.y >= yb[k] && kinTrue.y < yb[k + 1]) {
        iy = k;
      }
    }
    if (iy < 0) {
      continue;
    }
    bool sel = false;
    for (auto& L : ev.Lambdas()) {
      TVector3 pl = ev.P(L.idx);
      double th = BeamFrame(pl).Theta() * 1000;
      if (th >= 5.5 && th <= 20 && BeamFrame(pl).Z() / Ep > xLMin) {
        sel = true;
      }
    }
    const TLorentzRotation toHeadOn = HeadOnFrame(eb, pb);
    TLorentzVector ebHeadOn = eb;
    ebHeadOn.Transform(toHeadOn);
    const double Ee = ebHeadOn.E();
    const double s = (eb + pb).M2();

    // --- 2. ReconstructedParticles in the head-on frame
    const int n = rpx.GetSize();
    std::vector<TLorentzVector> P(n);
    double sumEmP = 0;
    for (int k = 0; k < n; ++k) {
      P[k] = TLorentzVector(rpx[k], rpy[k], rpz[k], rpE[k]);
      P[k].Transform(toHeadOn);
      sumEmP += P[k].E() - P[k].Pz();
    }

    // --- 3. The true scattered electron's reconstructed particle (truth-matched track)
    int iTrue = -1;
    if (scatIdx.GetSize() && scatIdx[0] >= 0 && scatIdx[0] < reco.N() && scatCol[0] == kColRecoCharged) {
      TVector3 e3 = reco.P(scatIdx[0]);
      for (int k = 0; k < n; ++k) {
        if ((TVector3(rpx[k], rpy[k], rpz[k]) - e3).Mag() < 1e-4 * e3.Mag()) {
          iTrue = k;
        }
      }
    }

    // --- 4. Candidates and the choice of each method
    std::vector<int> cand;
    for (size_t j = 0; j < eleIdx.GetSize(); ++j) {
      int k = eleIdx[j];
      if (k >= 0 && k < n && rq[k] < 0) {
        cand.push_back(k);
      }
    }
    int choice[2] = {-1, -1};   // E-pz, max pT
    double best = 1e9;
    double bestPt = -1;
    for (int k : cand) {
      // E - pz with this candidate as the electron: all particles count once, so the total is the same for every
      // candidate unless energies differ; use the electron's ECal-independent E - pz plus the rest (identical sum),
      // i.e. choose by |sum(E - pz) - 2 Ee| computed with the candidate given the electron mass.
      TLorentzVector ek;
      ek.SetVectM(TVector3(rpx[k], rpy[k], rpz[k]), kMassElectron);
      ek.Transform(toHeadOn);
      double tot = sumEmP - (P[k].E() - P[k].Pz()) + (ek.E() - ek.Pz());
      if (std::fabs(tot - 2 * Ee) < best) {
        best = std::fabs(tot - 2 * Ee);
        choice[0] = k;
      }
      if (ek.Pt() > bestPt) {
        bestPt = ek.Pt();
        choice[1] = k;
      }
    }

    // --- 5. Counts per event group
    for (int g : {kAll, kSel}) {
      if (g == kSel && !sel) {
        continue;
      }
      ++N[g][iy];
      if (!cand.empty()) {
        ++Ncand[g][iy];
      }
      if (iTrue >= 0 && std::find(cand.begin(), cand.end(), iTrue) != cand.end()) {
        ++Nin[g][iy];
      }
      for (int m = 0; m < 2; ++m) {
        if (choice[m] >= 0 && choice[m] == iTrue) {
          ++Nok[g][m][iy];
        }
      }
    }
    if (choice[0] >= 0) {
      hEmP.Fill(sumEmP);
      if (choice[0] == iTrue) {
        hEmPt.Fill(sumEmP);
      }
    }

    // --- 6. x resolution (hybrid) with the truth-matched electron and with each choice
    // x hybrid reco/true - 1 with particle k as the scattered electron, -9 if no valid result
    auto XHyb = [&](int k) {
      Kin kinReco[kNM];
      double sigmaH = 0;
      double sumPx = 0;
      double sumPy = 0;
      for (int j = 0; j < n; ++j) {
        if (j != k) {
          sigmaH += P[j].E() - P[j].Pz();
          sumPx += P[j].Px();
          sumPy += P[j].Py();
        }
      }
      TLorentzVector er;
      er.SetVectM(TVector3(rpx[k], rpy[k], rpz[k]), kMassElectron);
      er.Transform(toHeadOn);
      Methods(er, sigmaH, std::hypot(sumPx, sumPy), Ee, s, yHybrid, kinReco);
      return kinReco[kHyb].ok ? kinReco[kHyb].x / kinTrue.x - 1 : -9.;
    };
    if (iTrue >= 0) {
      double d = XHyb(iTrue);
      if (d > -9) {
        dxT[iy].push_back(d);
      }
    }
    for (int m = 0; m < 2; ++m) {
      if (choice[m] >= 0) {
        double d = XHyb(choice[m]);
        if (d > -9) {
          dxR[m][iy].push_back(d);
        }
      }
    }
  }

  // ===== Printout =====
  const TString selectedLabel = TString::Format("events with a B0-direction Lambda at x_L > %.2g", xLMin);
  const char* G[2] = {"all events", selectedLabel.Data()};
  printf("%s\n%ld events\n", files, nEv);
  for (int g : {kAll, kSel}) {
    printf("%s: fractions per true-y bin\n", G[g]);
    printf("  y (true)    events | >=1 candidate | true e among candidates | chosen = true e: E-pz   max pT\n");
    for (int k = 0; k < ny; ++k) {
      double nn = std::max<long>(N[g][k], 1);
      printf("  %.2f-%.2f  %6ld | %8.1f %%    | %10.1f %%             | %10.1f %%  %8.1f %%\n", yb[k], yb[k + 1], N[g][k],
             100. * Ncand[g][k] / nn, 100. * Nin[g][k] / nn, 100. * Nok[g][0][k] / nn, 100. * Nok[g][1][k] / nn);
    }
  }
  printf("x reco/true - 1, hybrid, all events: truth-matched electron | chosen (E-pz) | chosen (max pT)\n");
  for (int k = 0; k < ny; ++k) {
    printf("  %.2f-%.2f: %-24s | %-24s | %s\n", yb[k], yb[k + 1], Spread(dxT[k]).Data(), Spread(dxR[0][k]).Data(), Spread(dxR[1][k]).Data());
  }

  // ===== Output file: the histograms of the figure =====
  TFile file(TString(outbase) + ".root", "RECREATE");
  hEmP.Write();
  hEmPt.Write();
  file.Close();
}

}  // namespace

// ===== Main: fill or plot =====
void electron_id(const char* mode, const char* input, const char* output, double xLMin = 0.6, double yHybrid = 0.05)
{
  if (TString(mode) == "fill") {
    Fill(input, output, xLMin, yHybrid);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
