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
//
// Two steps (mode):
//   fill: reads both samples once, prints the comparison and saves to <output>.root everything the figure needs (per
//     sample: the acceptance TEfficiency per variable a<s><k>, the vertex histograms vx<s> / vz<s>, the label label<s>,
//     the counts nLambda<s> / nAccepted<s>; the title and xLMin);
//   plot: draws the figure from that .root file only (seconds).
//
// Creates
//   fill: <output>.root (and the printout, on the screen)
//   plot: <output>.png, <output>.pdf (2 x 3; sample A black, sample B red)
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/ab_acceptance.C+("fill","<filesA>","<labelA>","<filesB>","<labelB>","<outbase>","<title>")' > <outbase>.txt
//   root -l -b -q 'macros/kaon/ab_acceptance.C+("plot","<outbase>.root","","","","<outbase>")'
// Arguments
//   mode               "fill" or "plot"
//   filesA, filesB     fill: comma-separated lists of EICrecon (or simulation) output files or patterns;
//                      plot: filesA = the .root file of the fill, filesB unused ("")
//   labelA, labelB     fill: legend labels (plot: unused, "")
//   output             output name without extension
//   title              fill: title prefix
//   xLMin              fill: x_L cut;  Ep  proton beam energy [GeV] (x_L = p_z(beam frame) / Ep)
//   zRef               fill: z of the straight-line extrapolation [m]
#include "../common/LambdaB0.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TFile.h"
#include "TNamed.h"
#include "TParameter.h"
#include "TEfficiency.h"
#include <cstdio>

namespace {

// ===== Variables and samples =====
// theta_x, theta_y, phi, decay z, x and y at zRef
const int kNV = 6;
const char* kVName[kNV] = {"#theta_{x} = p_{x}/p_{z} of the #Lambda (beam frame) [mrad]", "#theta_{y} = p_{y}/p_{z} of the #Lambda [mrad]",
                           "#phi of the #Lambda (beam frame) [rad]", "#Lambda decay z [m]",
                           "#Lambda x at z_{ref} (beam frame) [mm]", "#Lambda y at z_{ref} [mm]"};
const int kNb[kNV] = {16, 16, 12, 12, 16, 16};
const double kLo[kNV] = {-20, -20, -3.1416, 0, -120, -120};
const double kHi[kNV] = {20, 20, 3.1416, 6, 120, 120};

struct Sample {
  TString label;
  std::vector<TEfficiency> acc;   // per variable: both daughters accepted
  TH1D hvx;                       // primary vertex x
  TH1D hvz;                       // primary vertex z
  long n = 0;                     // B0-direction Lambda -> p pi-
  long nAcc = 0;                  // ... both daughters accepted
  double s[kNV] = {0};            // per variable: sum over all
  double sAcc[kNV] = {0};         // ... over the accepted
  // primary vertex: sums of x, y, z and their squares [mm, mm^2], number of events
  double svx = 0;
  double svy = 0;
  double svz = 0;
  double svx2 = 0;
  double svy2 = 0;
  double svz2 = 0;
  long nv = 0;
};

// ===== Reading a sample =====
void ReadSample(Sample& S, const char* files, double xLMin, double Ep, double zRef) {
  TChain* ch = new TChain("events");
  for (auto* o : *TString(files).Tokenize(",")) {
    ch->Add(((TObjString*)o)->GetString());
  }
  TTreeReader r(ch);
  lb0::MCEvent ev(r);
  TTreeReaderArray<double> vx(r, "MCParticles.vertex.x");
  TTreeReaderArray<double> vy(r, "MCParticles.vertex.y");
  while (r.Next()) {
    // primary vertex: first generator final-state particle (status 1)
    for (size_t i = 0; i < ev.pdg.GetSize(); ++i) {
      if (ev.status[i] == 1) {
        S.hvx.Fill(vx[i]);
        S.hvz.Fill(ev.vz[i]);
        S.svx += vx[i];
        S.svy += vy[i];
        S.svz += ev.vz[i];
        S.svx2 += vx[i] * vx[i];
        S.svy2 += vy[i] * vy[i];
        S.svz2 += ev.vz[i] * ev.vz[i];
        ++S.nv;
        break;
      }
    }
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
      // production vertex in the beam frame (mm); straight line to z = zRef (mm)
      TVector3 v(vx[L.idx], vy[L.idx], ev.vz[L.idx]);
      TVector3 vBeamFrame = lb0::BeamFrame(v);
      double zr = zRef * 1000;
      double xr = vBeamFrame.X() + (zr - vBeamFrame.Z()) * pBeamFrame.X() / pBeamFrame.Z();
      double yr = vBeamFrame.Y() + (zr - vBeamFrame.Z()) * pBeamFrame.Y() / pBeamFrame.Z();
      double val[kNV] = {1000 * pBeamFrame.X() / pBeamFrame.Z(), 1000 * pBeamFrame.Y() / pBeamFrame.Z(), pBeamFrame.Phi(),
                         ev.ez[L.idx] / 1000., xr, yr};
      bool acc = ev.SimLayers(L.p) >= lb0::kMinLayers && ev.SimLayers(L.pi) >= lb0::kMinLayers;
      ++S.n;
      S.nAcc += acc;
      for (int k = 0; k < kNV; ++k) {
        S.acc[k].Fill(acc, val[k]);
        S.s[k] += val[k];
        if (acc) {
          S.sAcc[k] += val[k];
        }
      }
    }
  }
}

// ===== Plot =====
// The figure from the .root file of the fill (input); output = name of the figure without extension
void Plot(const char* input, const char* output)
{
  // --- 1. Objects of the two samples
  TFile* file = TFile::Open(input);
  if (!file || file->IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  const TString title = file->Get<TNamed>("title")->GetTitle();
  const double xLMin = file->Get<TParameter<double>>("xLMin")->GetVal();
  TString label[2];
  double nLambda[2];
  double nAccepted[2];
  TEfficiency* acc[2][kNV];
  for (int s = 0; s < 2; ++s) {
    label[s] = file->Get<TNamed>(Form("label%d", s))->GetTitle();
    nLambda[s] = file->Get<TParameter<double>>(Form("nLambda%d", s))->GetVal();
    nAccepted[s] = file->Get<TParameter<double>>(Form("nAccepted%d", s))->GetVal();
    for (int k = 0; k < kNV; ++k) {
      acc[s][k] = file->Get<TEfficiency>(Form("a%d%d", s, k));
    }
  }

  // --- 2. Acceptance vs each variable (2 x 3)
  gStyle->SetOptStat(0);
  TCanvas c("c", "", 2100, 1300);
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.024);
  tl.SetTextFont(62);
  tl.DrawLatex(0.5, 0.975, title + Form(": B0-direction #Lambda #rightarrow p#pi^{-}, x_{L} > %.2g, acceptance (both daughters in #geq 3 B0 layers)", xLMin));
  TPad pm("pm", "", 0, 0, 1, 0.95);
  pm.Draw();
  pm.Divide(3, 2);
  const int col[2] = {kBlack, kRed + 1};
  const int mk[2] = {20, 24};
  const int show[6] = {0, 1, 2, 3, 4, 5};
  for (int i = 0; i < 6; ++i) {
    pm.cd(1 + i);
    std::vector<TEfficiency*> e;
    for (int s = 0; s < 2; ++s) {
      lb0::Style(*acc[s][show[i]], col[s], mk[s]);
      e.push_back(acc[s][show[i]]);
    }
    lb0::DrawEff(e);
    TLegend* lg = new TLegend(0.15, 0.78, 0.65, 0.9);
    lg->SetBorderSize(0);
    for (int s = 0; s < 2; ++s) {
      lg->AddEntry(e[s], label[s] + Form(" (%.1f %%)", 100. * nAccepted[s] / nLambda[s]), "p");
    }
    lg->Draw();
  }
  lb0::SpaceTitles(&c);
  c.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(output) + ".pdf");
}

// ===== Fill: printout and output file =====
void Fill(const char* filesA, const char* labelA, const char* filesB, const char* labelB, const char* outbase,
          const char* title, double xLMin, double Ep, double zRef)
{
  // ===== Samples =====
  Sample S[2];
  const char* lab[2] = {labelA, labelB};
  const char* fl[2] = {filesA, filesB};
  for (int s = 0; s < 2; ++s) {
    S[s].label = lab[s];
    S[s].acc.reserve(kNV);
    for (int k = 0; k < kNV; ++k) {
      S[s].acc.emplace_back(Form("a%d%d", s, k), Form(";%s;both daughters accepted", kVName[k]), kNb[k], kLo[k], kHi[k]);
    }
    S[s].hvx = TH1D(Form("vx%d", s), ";primary vertex x [mm];events", 100, -2, 2);
    S[s].hvz = TH1D(Form("vz%d", s), ";primary vertex z [mm];events", 100, -150, 150);
    ReadSample(S[s], fl[s], xLMin, Ep, zRef);
  }

  // ===== Printout =====
  for (int s = 0; s < 2; ++s) {
    auto& A = S[s];
    auto rms = [&](double a, double a2) {
      return std::sqrt(std::max(0., a2 / A.nv - std::pow(a / A.nv, 2)));
    };
    printf("== %s\n", A.label.Data());
    printf("   primary vertex (%ld events): x %.3f +- %.3f mm, y %.3f +- %.3f mm, z %.2f +- %.2f mm (mean +- RMS)\n", A.nv,
           A.svx / A.nv, rms(A.svx, A.svx2), A.svy / A.nv, rms(A.svy, A.svy2), A.svz / A.nv, rms(A.svz, A.svz2));
    printf("   B0-direction Lambda -> p pi- (x_L > %.2g): %ld, both accepted %.1f +- %.1f %%\n", xLMin, A.n,
           100. * A.nAcc / A.n, 100. * std::sqrt(A.nAcc * (1. - double(A.nAcc) / A.n)) / A.n);
    for (int k = 0; k < kNV; ++k) {
      printf("   mean %-58s all %8.3f   accepted %8.3f\n", kVName[k], A.s[k] / A.n, A.sAcc[k] / std::max(1L, A.nAcc));
    }
  }

  // ===== Output file: everything the figure needs =====
  TFile file(TString(outbase) + ".root", "RECREATE");
  for (int s = 0; s < 2; ++s) {
    for (int k = 0; k < kNV; ++k) {
      S[s].acc[k].Write();
    }
    S[s].hvx.Write();
    S[s].hvz.Write();
    TNamed(Form("label%d", s), S[s].label.Data()).Write();
    TParameter<double>(Form("nLambda%d", s), S[s].n).Write();
    TParameter<double>(Form("nAccepted%d", s), S[s].nAcc).Write();
  }
  TNamed("title", title).Write();
  TParameter<double>("xLMin", xLMin).Write();
  file.Close();
}

}  // namespace

// ===== Main: fill or plot =====
void ab_acceptance(const char* mode, const char* filesA, const char* labelA, const char* filesB, const char* labelB,
                   const char* output, const char* title = "", double xLMin = 0.6, double Ep = 130, double zRef = 6.0)
{
  if (TString(mode) == "fill") {
    Fill(filesA, labelA, filesB, labelB, output, title, xLMin, Ep, zRef);
  } else if (TString(mode) == "plot") {
    Plot(filesA, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
