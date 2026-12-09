// ab_acceptance.C
//
// Why does the B0 acceptance of the Sullivan Lambdas change with the afterburner? Two samples made from the SAME generated
// events (e.g. msf_9x130 = ddsim crossing-angle boost, msf_9x130_ab = abconv + no boost). For B0-direction Lambda -> p pi-
// (5.5-20 mrad from the nominal proton beam, x_L > xLMin) compare:
//   - the primary vertex (x, y, z of the generated final-state particles), which the afterburner smears and may shift;
//   - the Lambda direction in the nominal beam frame: theta_x = p_x/p_z (horizontal, crossing plane), theta_y = p_y/p_z;
//     a shift of the whole event (beam direction / crab rotation) appears as a shift of these means;
//   - the acceptance (both daughters with own simulated hits in >= 3 B0 layers) vs theta_x, theta_y, phi and decay z;
//   - the straight-line position of the Lambda at z = zRef (default 6 m, around the first B0 layers), from the vertex.
// Output: printout and <outbase>.png (2 x 3; sample A black, sample B red).
// Usage: root -l -b -q 'macros/kaon/ab_acceptance.C+("<filesA>","<labelA>","<filesB>","<labelB>","<outbase>","<title>")'
#include "../common/LambdaB0.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TLegend.h"
#include <cstdio>

namespace {
const int kNV = 6;
const char* kVName[kNV] = {"#theta_{x} = p_{x}/p_{z} of the #Lambda (beam frame) [mrad]", "#theta_{y} = p_{y}/p_{z} of the #Lambda [mrad]",
                           "#phi of the #Lambda (beam frame) [rad]", "#Lambda decay z [m]",
                           "#Lambda x at z_{ref} (beam frame) [mm]", "#Lambda y at z_{ref} [mm]"};
const int kNb[kNV] = {16, 16, 12, 12, 16, 16};
const double kLo[kNV] = {-20, -20, -3.1416, 0, -120, -120}, kHi[kNV] = {20, 20, 3.1416, 6, 120, 120};

struct Sample {
  TString label;
  std::vector<TEfficiency> acc;
  TH1D hvx, hvz;
  long n = 0, nAcc = 0;
  double s[kNV] = {0}, sAcc[kNV] = {0};
  double svx = 0, svy = 0, svz = 0, svx2 = 0, svy2 = 0, svz2 = 0; long nv = 0;
};

void Fill(Sample& S, const char* files, double xLMin, double Ep, double zRef) {
  TChain* ch = new TChain("events");
  for (auto* o : *TString(files).Tokenize(",")) ch->Add(((TObjString*)o)->GetString());
  TTreeReader r(ch);
  lb0::MCEvent ev(r);
  TTreeReaderArray<double> vx(r, "MCParticles.vertex.x"), vy(r, "MCParticles.vertex.y");
  while (r.Next()) {
    // primary vertex: first generator final-state particle (status 1)
    for (size_t i = 0; i < ev.pdg.GetSize(); ++i) if (ev.status[i] == 1) {
      S.hvx.Fill(vx[i]); S.hvz.Fill(ev.vz[i]);
      S.svx += vx[i]; S.svy += vy[i]; S.svz += ev.vz[i];
      S.svx2 += vx[i] * vx[i]; S.svy2 += vy[i] * vy[i]; S.svz2 += ev.vz[i] * ev.vz[i]; ++S.nv;
      break;
    }
    for (auto& L : ev.Lambdas()) {
      if (L.fate != lb0::MCEvent::kPPi) continue;
      TVector3 p = ev.P(L.idx), pbf = lb0::BeamFrame(p);
      double th = pbf.Theta() * 1000;
      if (th < 5.5 || th > 20 || pbf.Z() / Ep < xLMin) continue;
      // production vertex in the beam frame (mm); straight line to z = zRef (mm)
      TVector3 v(vx[L.idx], vy[L.idx], ev.vz[L.idx]), vbf = lb0::BeamFrame(v);
      double zr = zRef * 1000;
      double xr = vbf.X() + (zr - vbf.Z()) * pbf.X() / pbf.Z(), yr = vbf.Y() + (zr - vbf.Z()) * pbf.Y() / pbf.Z();
      double val[kNV] = {1000 * pbf.X() / pbf.Z(), 1000 * pbf.Y() / pbf.Z(), pbf.Phi(), ev.ez[L.idx] / 1000., xr, yr};
      bool acc = ev.SimLayers(L.p) >= lb0::kMinLayers && ev.SimLayers(L.pi) >= lb0::kMinLayers;
      ++S.n; S.nAcc += acc;
      for (int k = 0; k < kNV; ++k) { S.acc[k].Fill(acc, val[k]); S.s[k] += val[k]; if (acc) S.sAcc[k] += val[k]; }
    }
  }
}
}  // namespace

void ab_acceptance(const char* filesA, const char* labelA, const char* filesB, const char* labelB, const char* outbase,
                   const char* title, double xLMin = 0.6, double Ep = 130, double zRef = 6.0)
{
  gStyle->SetOptStat(0);
  Sample S[2]; const char* lab[2] = {labelA, labelB}; const char* fl[2] = {filesA, filesB};
  for (int s = 0; s < 2; ++s) {
    S[s].label = lab[s];
    S[s].acc.reserve(kNV);
    for (int k = 0; k < kNV; ++k)
      S[s].acc.emplace_back(Form("a%d%d", s, k), Form(";%s;both daughters accepted", kVName[k]), kNb[k], kLo[k], kHi[k]);
    S[s].hvx = TH1D(Form("vx%d", s), ";primary vertex x [mm];events", 100, -2, 2);
    S[s].hvz = TH1D(Form("vz%d", s), ";primary vertex z [mm];events", 100, -150, 150);
    Fill(S[s], fl[s], xLMin, Ep, zRef);
  }
  for (int s = 0; s < 2; ++s) {
    auto& A = S[s];
    auto rms = [&](double a, double a2) { return std::sqrt(std::max(0., a2 / A.nv - std::pow(a / A.nv, 2))); };
    printf("== %s\n", A.label.Data());
    printf("   primary vertex (%ld events): x %.3f +- %.3f mm, y %.3f +- %.3f mm, z %.2f +- %.2f mm (mean +- RMS)\n", A.nv,
           A.svx / A.nv, rms(A.svx, A.svx2), A.svy / A.nv, rms(A.svy, A.svy2), A.svz / A.nv, rms(A.svz, A.svz2));
    printf("   B0-direction Lambda -> p pi- (x_L > %.2g): %ld, both accepted %.1f +- %.1f %%\n", xLMin, A.n,
           100. * A.nAcc / A.n, 100. * std::sqrt(A.nAcc * (1. - double(A.nAcc) / A.n)) / A.n);
    for (int k = 0; k < kNV; ++k)
      printf("   mean %-58s all %8.3f   accepted %8.3f\n", kVName[k], A.s[k] / A.n, A.sAcc[k] / std::max(1L, A.nAcc));
  }
  TCanvas c("c", "", 2100, 1300);
  TLatex tl; tl.SetNDC(); tl.SetTextAlign(22); tl.SetTextSize(0.024); tl.SetTextFont(62);
  tl.DrawLatex(0.5, 0.975, TString(title) + Form(": B0-direction #Lambda #rightarrow p#pi^{-}, x_{L} > %.2g, acceptance (both daughters in #geq 3 B0 layers)", xLMin));
  TPad pm("pm", "", 0, 0, 1, 0.95); pm.Draw(); pm.Divide(3, 2);
  const int col[2] = {kBlack, kRed + 1}, mk[2] = {20, 24};
  const int show[6] = {0, 1, 2, 3, 4, 5};
  for (int i = 0; i < 6; ++i) {
    pm.cd(1 + i);
    std::vector<TEfficiency*> e;
    for (int s = 0; s < 2; ++s) { lb0::Style(S[s].acc[show[i]], col[s], mk[s]); e.push_back(&S[s].acc[show[i]]); }
    lb0::DrawEff(e);
    TLegend* lg = new TLegend(0.15, 0.78, 0.65, 0.9); lg->SetBorderSize(0);
    for (int s = 0; s < 2; ++s) lg->AddEntry(e[s], S[s].label + Form(" (%.1f %%)", 100. * S[s].nAcc / S[s].n), "p");
    lg->Draw();
  }
  c.SaveAs(TString(outbase) + ".png");
}
