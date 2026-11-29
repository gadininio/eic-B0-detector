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
// ReconstructedParticles by momentum). Per true-y bin: fraction of events with >= 1 candidate, with the
// true electron among the candidates, and with the chosen candidate = the true electron; x resolution of the
// hybrid method (DA if y_DA < 0.05, else electron) with the chosen electron vs with the truth-matched one.
// Also, for events with a B0-direction Lambda at x_L > 0.6 (the kaon SF sample), the same fractions.
//
// Usage: root -l -b -q 'macros/kaon/electron_id.C+("<files>","<outbase>")'
#include "../common/LambdaB0.h"
#include "KaonKin.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TStyle.h"
#include "TLatex.h"
#include <cstdio>

void electron_id(const char* files, const char* outbase, double xLMin = 0.6, double yHybrid = 0.05)
{
  using namespace lb0;
  using namespace kk;
  TString fsn(files);
  const double Ep = fsn.Contains("9x130") ? 130 : 275;
  TChain* ch = new TChain("events");
  for (auto* o : *fsn.Tokenize(",")) ch->Add(((TObjString*)o)->GetString());
  TTreeReader r(ch);
  MCEvent ev(r);
  RecoEvent reco(r, Seeding("hit"));
  TTreeReaderArray<int> mcScat(r, "MCScatteredElectrons_objIdx.index");
  TTreeReaderArray<int> scatIdx(r, "_InclusiveKinematicsElectron_scat.index");
  TTreeReaderArray<unsigned int> scatCol(r, "_InclusiveKinematicsElectron_scat.collectionID");
  TTreeReaderArray<float> rpx(r, "ReconstructedParticles.momentum.x"), rpy(r, "ReconstructedParticles.momentum.y"),
                          rpz(r, "ReconstructedParticles.momentum.z"), rpE(r, "ReconstructedParticles.energy"),
                          rq(r, "ReconstructedParticles.charge");
  TTreeReaderArray<int> eleIdx(r, "ReconstructedElectrons_objIdx.index");

  const int ny = 5; const double yb[ny + 1] = {0, 0.01, 0.05, 0.2, 0.5, 1};
  enum { kAll, kSel };   // all events / events with a B0-direction Lambda at x_L > xLMin
  long N[2][ny] = {{0}}, Ncand[2][ny] = {{0}}, Nin[2][ny] = {{0}}, Nok[2][2][ny] = {{{0}}};   // Nok[method]
  std::vector<double> dxT[ny], dxR[2][ny];   // x hybrid reco/true - 1: truth-matched e; chosen e (method)
  TH1D hEmP("hEmP", "E - p_{z} of the event, chosen candidate (E-p_{z} method);#Sigma(E - p_{z}) [GeV];events", 60, 0, 30);
  TH1D hEmPt("hEmPt", "", 60, 0, 30);
  long nEv = 0;

  while (r.Next()) {
    ++nEv;
    TLorentzVector eb, pb;
    for (size_t i = 0; i < ev.pdg.GetSize(); ++i) {
      if (ev.status[i] != 4) continue;
      if (ev.pdg[i] == 11) eb.SetXYZM(ev.px[i], ev.py[i], ev.pz[i], kMassElectron);
      if (ev.pdg[i] == 2212) pb.SetXYZM(ev.px[i], ev.py[i], ev.pz[i], kMassProton);
    }
    if (!mcScat.GetSize() || mcScat[0] < 0) continue;
    int im = mcScat[0];
    TLorentzVector et; et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kMassElectron);
    Kin kt = Invariant(eb, pb, et);
    if (!kt.ok) continue;
    int iy = -1; for (int k = 0; k < ny; ++k) if (kt.y >= yb[k] && kt.y < yb[k + 1]) iy = k;
    if (iy < 0) continue;
    bool sel = false;
    for (auto& L : ev.Lambdas()) {
      TVector3 pl = ev.P(L.idx); double th = BeamFrame(pl).Theta() * 1000;
      if (th >= 5.5 && th <= 20 && BeamFrame(pl).Z() / Ep > xLMin) sel = true;
    }
    const TVector3 toHeadOn = HeadOnBoost(eb, pb);
    TLorentzVector ebh = eb; ebh.Boost(toHeadOn);
    const double Ee = ebh.E(), s = (eb + pb).M2();

    // ReconstructedParticles in the head-on frame
    const int n = rpx.GetSize();
    std::vector<TLorentzVector> P(n); double sumEmP = 0;
    for (int k = 0; k < n; ++k) { P[k] = TLorentzVector(rpx[k], rpy[k], rpz[k], rpE[k]); P[k].Boost(toHeadOn); sumEmP += P[k].E() - P[k].Pz(); }
    // the true scattered electron's reconstructed particle (truth-matched track)
    int iTrue = -1;
    if (scatIdx.GetSize() && scatIdx[0] >= 0 && scatIdx[0] < reco.N() && scatCol[0] == kColRecoCharged) {
      TVector3 e3 = reco.P(scatIdx[0]);
      for (int k = 0; k < n; ++k) if ((TVector3(rpx[k], rpy[k], rpz[k]) - e3).Mag() < 1e-4 * e3.Mag()) iTrue = k;
    }
    // candidates
    std::vector<int> cand;
    for (size_t j = 0; j < eleIdx.GetSize(); ++j) { int k = eleIdx[j]; if (k >= 0 && k < n && rq[k] < 0) cand.push_back(k); }
    int choice[2] = {-1, -1}; double best = 1e9, bestPt = -1;
    for (int k : cand) {
      // E - pz with this candidate as the electron: all particles count once, so the total is the same for every
      // candidate unless energies differ; use the electron's ECal-independent E - pz plus the rest (identical sum),
      // i.e. choose by |sum(E - pz) - 2 Ee| computed with the candidate given the electron mass.
      TLorentzVector ek; ek.SetVectM(TVector3(rpx[k], rpy[k], rpz[k]), kMassElectron); ek.Boost(toHeadOn);
      double tot = sumEmP - (P[k].E() - P[k].Pz()) + (ek.E() - ek.Pz());
      if (std::fabs(tot - 2 * Ee) < best) { best = std::fabs(tot - 2 * Ee); choice[0] = k; }
      if (ek.Pt() > bestPt) { bestPt = ek.Pt(); choice[1] = k; }
    }
    for (int g : {kAll, kSel}) {
      if (g == kSel && !sel) continue;
      ++N[g][iy]; if (!cand.empty()) ++Ncand[g][iy];
      if (iTrue >= 0 && std::find(cand.begin(), cand.end(), iTrue) != cand.end()) ++Nin[g][iy];
      for (int m = 0; m < 2; ++m) if (choice[m] >= 0 && choice[m] == iTrue) ++Nok[g][m][iy];
    }
    if (choice[0] >= 0) { hEmP.Fill(sumEmP); if (choice[0] == iTrue) hEmPt.Fill(sumEmP); }

    // x resolution (hybrid) with the truth-matched electron and with each choice
    auto XHyb = [&](int k) {
      Kin kr[kNM];
      double Sh = 0, sx = 0, sy = 0;
      for (int j = 0; j < n; ++j) if (j != k) { Sh += P[j].E() - P[j].Pz(); sx += P[j].Px(); sy += P[j].Py(); }
      TLorentzVector er; er.SetVectM(TVector3(rpx[k], rpy[k], rpz[k]), kMassElectron); er.Boost(toHeadOn);
      Methods(er, Sh, std::hypot(sx, sy), Ee, s, yHybrid, kr);
      return kr[kHyb].ok ? kr[kHyb].x / kt.x - 1 : -9.;
    };
    if (iTrue >= 0) { double d = XHyb(iTrue); if (d > -9) dxT[iy].push_back(d); }
    for (int m = 0; m < 2; ++m) if (choice[m] >= 0) { double d = XHyb(choice[m]); if (d > -9) dxR[m][iy].push_back(d); }
  }

  const char* G[2] = {"all events", "events with a B0-direction Lambda at x_L > 0.6"};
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
  for (int k = 0; k < ny; ++k)
    printf("  %.2f-%.2f: %-24s | %-24s | %s\n", yb[k], yb[k + 1], Spread(dxT[k]).Data(), Spread(dxR[0][k]).Data(), Spread(dxR[1][k]).Data());

  gStyle->SetOptStat(0);
  TCanvas c("c", "", 900, 700);
  hEmP.SetLineWidth(2); hEmPt.SetLineColor(kGreen + 2); hEmPt.SetLineWidth(2);
  hEmP.Draw("hist"); hEmPt.Draw("hist same");
  TLegend lg(0.13, 0.75, 0.6, 0.88); lg.SetBorderSize(0);
  lg.AddEntry(&hEmP, "events with an electron candidate", "l"); lg.AddEntry(&hEmPt, "  chosen candidate = true electron", "l"); lg.Draw();
  c.SaveAs(TString(outbase) + ".png");
}
