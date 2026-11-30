// kaon_sensitivity.C
//
// Expected statistical precision of the kaon structure function measured with a Lambda tag in the B0, from the
// Lambda-tagged DIS simulation (Pythia8, 9x130), in bins of reconstructed x_K and Q2.
//
// Normalization: the simulated sample corresponds to L_MC = nGen / sigma, where nGen counts ALL generated DIS
// events (including those rejected by the generator's Lambda filter; sum of GEN_SUMMARY "generated" of the
// jobs) and sigma = Pythia sigma(Q2 > 1) in nb. Each selected simulated event stands for lumi / L_MC events.
//
// Selection (no truth), as in kaon_kinematics.C: Lambda candidate = best forward (+,-) hit-seeded pair with
// p(+)/p(-) > 2.5, x_L(pair) > xLMin, |M - M_Lambda| < 10 MeV; hybrid kinematics (DA if y_DA < 0.05, else
// electron) in the head-on frame; yMin < y_DA and y_hybrid < yMax. Reconstructed x_K = x_hyb / (1 - x_L,reco).
// Truth only labels signal (both tracks from one Lambda -> p pi-) and gives the true bin (true x from beams and
// MCScatteredElectrons, true x_L of that Lambda, true Q2).
//
// Per (x_K, Q2) bin: simulated counts (signal S, background B); expected counts at `lumi` fb^-1;
// statistical precision sqrt(S + B) / S (background subtracted, e.g. from mass sidebands); purity (selected
// signal reconstructed in the bin that is also true in the bin) and stability (true-in-bin signal that is also
// reconstructed in the bin); the simulation's own statistical uncertainty on the bin, 1/sqrt(S_MC).
// The relative statistical uncertainty of F2^K equals that of the tagged cross section (the flux is a factor).
// electron: "truth" = the truth-matched scattered-electron track (ScatteredElectronsTruth); "reco" = found without
// truth (KaonKin.h PickElectron: largest-pT negative ReconstructedElectrons candidate).
// method: "hybrid" (default; cut yMin < y_DA, y_hybrid < yMax; x, Q2 from the hybrid) or "electron" (cut
// yMin < y_e < yMax; x, Q2 from the electron method; for samples without a hadronic final state, e.g. Sullivan).
// Not included: unfolding (low purity inflates the uncertainty), systematics (flux model, normalization,
// acceptance), the |t| and x_L dependence (integrated over x_L > xLMin and the B0 |t| range).
//
// Output: printout and <outbase>.png.
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/kaon_sensitivity.C+("<files>","<outbase>",<nGen>,484.)'
#include "../common/LambdaB0.h"
#include "KaonKin.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TGraphErrors.h"
#include "TMultiGraph.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TPaveText.h"
#include "TLine.h"
#include <cstdio>

void kaon_sensitivity(const char* files, const char* outbase, double nGen, double sigmaNb = 484.,
                      double lumi = 10., double xLMin = 0.6, double yMin = 0.01, double yMax = 0.95,
                      double yHybrid = 0.05, double mWin = 0.010, double minRatio = 2.5,
                      const char* electron = "truth", const char* method = "hybrid")
{
  using namespace lb0;
  using namespace kk;
  const double thFwd = 30;   // mrad
  TString fsn(files);
  const double Ep = fsn.Contains("9x130") ? 130 : fsn.Contains("10x100") ? 100 : fsn.Contains("5x41") ? 41 : 275;
  auto XL = [&](const TVector3& p) { return BeamFrame(p).Z() / Ep; };
  const double lumiMC = nGen / sigmaNb;          // nb^-1
  const double scale = lumi * 1e6 / lumiMC;      // lumi in fb^-1 = 1e6 nb^-1

  // bins: reconstructed (and true) x_K and Q2
  const std::vector<double> xb = {0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5};
  const std::vector<double> qb = {1, 2, 5, 20, 100};
  const int nx = xb.size() - 1, nq = qb.size() - 1;
  auto Bin = [](const std::vector<double>& e, double v) { for (size_t i = 0; i + 1 < e.size(); ++i) if (v >= e[i] && v < e[i + 1]) return (int)i; return -1; };
  std::vector<double> S(nx * nq, 0), B(nx * nq, 0), Same(nx * nq, 0), TrueSel(nx * nq, 0);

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
  const bool recoE = TString(electron) == "reco";
  long nEv = 0, nSel = 0, nSelSig = 0, nSelOut = 0;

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
    const TVector3 toHeadOn = HeadOnBoost(eb, pb);
    TLorentzVector ebh = eb; ebh.Boost(toHeadOn);
    const double Ee = ebh.E(), s = (eb + pb).M2();

    // reconstructed kinematics
    TVector3 e3;
    if (recoE) {
      int k = PickElectron(eleIdx, rpx, rpy, rpz, rq, toHeadOn);
      if (k < 0) continue;
      e3.SetXYZ(rpx[k], rpy[k], rpz[k]);
    } else {
      if (!scatIdx.GetSize() || scatIdx[0] < 0 || scatIdx[0] >= reco.N() || scatCol[0] != kColRecoCharged) continue;
      e3 = reco.P(scatIdx[0]);
    }
    double Sh = 0, sx = 0, sy = 0;
    for (size_t k = 0; k < rpx.GetSize(); ++k) {
      TVector3 p3(rpx[k], rpy[k], rpz[k]);
      if ((p3 - e3).Mag() < 1e-4 * e3.Mag()) continue;
      TLorentzVector v(p3, rpE[k]); v.Boost(toHeadOn);
      Sh += v.E() - v.Pz(); sx += v.Px(); sy += v.Py();
    }
    TLorentzVector er; er.SetVectM(e3, kMassElectron); er.Boost(toHeadOn);
    Kin kr[kNM]; Methods(er, Sh, std::hypot(sx, sy), Ee, s, yHybrid, kr);
    const bool useE = TString(method) == "electron";
    const int mi = useE ? kE : kHyb;
    const double ycut = useE ? kr[kE].y : (kr[kDA].ok ? kr[kDA].y : -1);
    if (!kr[mi].ok || ycut < yMin || kr[mi].y > yMax) continue;

    // Lambda candidate (no truth)
    std::vector<int> mc = reco.BestMC(), fwd;
    for (int k = 0; k < reco.N(); ++k) if (BeamFrame(reco.P(k)).Theta() * 1000 < thFwd) fwd.push_back(k);
    int ba = -1, bb = -1; double bdm = mWin;
    for (int a : fwd) for (int b : fwd) {
      if (!(reco.q[a] > 0 && reco.q[b] < 0)) continue;
      TLorentzVector vp, vpi; vp.SetVectM(reco.P(a), kMassProton); vpi.SetVectM(reco.P(b), kMassPion);
      if (vp.P() / vpi.P() <= minRatio || XL(vp.Vect() + vpi.Vect()) < xLMin) continue;
      double dm = std::fabs((vp + vpi).M() - kMassLambda);
      if (dm < bdm) { bdm = dm; ba = a; bb = b; }
    }
    if (ba < 0) continue;
    double xLr = XL(reco.P(ba) + reco.P(bb));
    double xKr = kr[mi].x / (1 - xLr);
    int ix = Bin(xb, xKr), iq = Bin(qb, kr[mi].Q2);
    ++nSel;
    int lp = ev.LambdaOf(mc[ba], 2212), lpi = ev.LambdaOf(mc[bb], -211);
    bool sig = lp >= 0 && lp == lpi;
    nSelSig += sig;
    int jx = -1, jq = -1;
    if (sig) { jx = Bin(xb, kt.x / (1 - XL(ev.P(lp)))); jq = Bin(qb, kt.Q2); if (jx >= 0 && jq >= 0) TrueSel[jx * nq + jq] += 1; }
    if (ix < 0 || iq < 0) { ++nSelOut; continue; }
    int b = ix * nq + iq;
    (sig ? S : B)[b] += 1;
    if (sig && jx == ix && jq == iq) Same[b] += 1;
  }

  printf("%s\n", files);
  printf("method: %s\n", method);
  printf("scattered electron: %s\n", recoE ? "reconstructed without truth (largest-pT ReconstructedElectrons candidate)" : "truth-matched track");
  printf("events %ld; nGen %.0f, sigma %.1f nb => L_MC = %.3f pb^-1; projection to %.0f fb^-1 (x %.0f)\n",
         nEv, nGen, sigmaNb, lumiMC / 1e3, lumi, scale);
  printf("selected (Lambda candidate, %.2g < y (DA or e, see method), y < %.2g, x_L > %.2g): %ld, signal %ld; outside the bins %ld\n",
         yMin, yMax, xLMin, nSel, nSelSig, nSelOut);
  printf("  x_K bin        Q2 bin      | MC S   B | expected S at %4.0f fb^-1 | stat. prec. | purity stability | MC stat.\n", lumi);
  double totS = 0, totB = 0;
  struct Pt { double xc, prec, mcprec; int iq; };
  std::vector<Pt> pts;
  for (int ix = 0; ix < nx; ++ix) for (int iq = 0; iq < nq; ++iq) {
    int b = ix * nq + iq;
    totS += S[b]; totB += B[b];
    if (S[b] + B[b] == 0) continue;
    double Se = S[b] * scale, Be = B[b] * scale;
    double prec = S[b] > 0 ? std::sqrt(Se + Be) / Se : 0;
    double pur = S[b] > 0 ? Same[b] / S[b] : 0, stab = TrueSel[b] > 0 ? Same[b] / TrueSel[b] : 0;
    double mcp = S[b] > 0 ? 1 / std::sqrt(S[b]) : 0;
    printf("  %5.3f-%5.3f  %5.0f-%-5.0f  | %4.0f %3.0f | %12.3g              | %8.3f %%  | %5.2f  %5.2f      | %5.0f %%\n",
           xb[ix], xb[ix + 1], qb[iq], qb[iq + 1], S[b], B[b], Se, 100 * prec, pur, stab, 100 * mcp);
    if (S[b] > 0) pts.push_back({std::sqrt(xb[ix] * xb[ix + 1]), prec, mcp, iq});
  }
  double prT = totS > 0 ? std::sqrt((totS + totB) * scale) / (totS * scale) : 0;
  printf("total in bins: MC S %.0f B %.0f; expected S %.3g at %.0f fb^-1 (%.3g at 100 fb^-1); integrated stat. prec. %.4f %%\n",
         totS, totB, totS * scale, lumi, totS * scale * 100 / lumi, 100 * prT);
  printf("expected selected signal cross section: %.3g pb\n", totS / (lumiMC / 1e3));

  // ---- figure: statistical precision per bin (lumi and 100 fb^-1), simulation statistics ----
  gStyle->SetOptStat(0);
  TCanvas c("c", "", 1500, 700);
  TString title = TString::Format("%s, ep 9#times130 GeV%s, x_{L} > %.2g, %.2g < y_{%s}, y < %.2g%s: expected precision",
                                  fsn.Contains("msf_") ? "Sullivan (eic_mesonsf_generator, reweighted)" : "#Lambda-tagged DIS (Pythia8)",
                                  fsn.Contains("_old_") ? ", old B0" : fsn.Contains("_new_") ? ", new B0" : "", xLMin, yMin, TString(method) == "electron" ? "e" : "DA", yMax, (TString(recoE ? ", reco e^{-}" : "") + (TString(method) == "electron" ? ", electron method" : "")).Data());
  TLatex tl; tl.SetNDC(); tl.SetTextAlign(22); tl.SetTextSize(0.033); tl.SetTextFont(62); tl.DrawLatex(0.5, 0.965, title);
  TPad pm("pm", "", 0, 0, 1, 0.92); pm.Draw(); pm.Divide(2, 1);
  const int col[4] = {kBlue + 1, kRed + 1, kGreen + 2, kMagenta + 1}, mk[4] = {20, 21, 22, 23};
  pm.cd(1); gPad->SetLogx(); gPad->SetLogy(); gPad->SetGrid();
  TH1D fr("fr", TString::Format("statistical precision of F_{2}^{K} per bin;x_{K} (reconstructed);#deltaF_{2}^{K} / F_{2}^{K} (stat.) [%%]"), 10, xb.front(), xb.back());
  fr.SetMinimum(0.01); fr.SetMaximum(10); fr.Draw();
  TLegend lg(0.13, 0.66, 0.6, 0.88); lg.SetBorderSize(0); lg.SetTextSize(0.033);
  std::vector<TGraph*> keep;
  for (int iq = 0; iq < nq; ++iq) {
    TGraph *g1 = new TGraph(), *g2 = new TGraph(); keep.push_back(g1); keep.push_back(g2);
    for (auto& p : pts) if (p.iq == iq) {
      double off = std::pow(1.08, iq - 1.5);
      g1->SetPoint(g1->GetN(), p.xc * off, 100 * p.prec);
      g2->SetPoint(g2->GetN(), p.xc * off, 100 * p.prec * std::sqrt(lumi / 100.));
    }
    if (!g1->GetN()) continue;
    g1->SetMarkerStyle(mk[iq]); g1->SetMarkerColor(col[iq]); g1->SetMarkerSize(1.4); g1->Draw("P same");
    g2->SetMarkerStyle(mk[iq] + 4); g2->SetMarkerColor(col[iq]); g2->SetMarkerSize(1.4); g2->Draw("P same");
    lg.AddEntry(g1, TString::Format("Q^{2} %.0f-%.0f GeV^{2}, %.0f fb^{-1}", qb[iq], qb[iq + 1], lumi), "p");
  }
  lg.AddEntry((TObject*)0, "open markers: 100 fb^{-1}", ""); lg.Draw();
  pm.cd(2); gPad->SetLogx(); gPad->SetLogy(); gPad->SetGrid();
  TH1D fr2("fr2", "statistical uncertainty of this simulation per bin;x_{K} (reconstructed);1 / #sqrt{N_{MC}} [%]", 10, xb.front(), xb.back());
  fr2.SetMinimum(1); fr2.SetMaximum(200); fr2.Draw();
  TLegend lg2(0.55, 0.14, 0.88, 0.34); lg2.SetBorderSize(0); lg2.SetTextSize(0.033);
  for (int iq = 0; iq < nq; ++iq) {
    TGraph* g = new TGraph(); keep.push_back(g);
    for (auto& p : pts) if (p.iq == iq) g->SetPoint(g->GetN(), p.xc * std::pow(1.08, iq - 1.5), 100 * p.mcprec);
    if (!g->GetN()) continue;
    g->SetMarkerStyle(mk[iq]); g->SetMarkerColor(col[iq]); g->SetMarkerSize(1.4); g->Draw("P same");
    lg2.AddEntry(g, TString::Format("Q^{2} %.0f-%.0f GeV^{2}", qb[iq], qb[iq + 1]), "p");
  }
  lg2.Draw();
  TLatex t2; t2.SetNDC(); t2.SetTextSize(0.032);
  t2.DrawLatex(0.14, 0.2, TString::Format("simulation: %ld events = %.2f pb^{-1}", nEv, lumiMC / 1e3));
  t2.DrawLatex(0.14, 0.15, TString::Format("selected signal #sigma = %.3g pb", totS / (lumiMC / 1e3)));
  c.SaveAs(TString(outbase) + ".png");
}
