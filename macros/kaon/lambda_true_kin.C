// lambda_true_kin.C
//
// True Lambda angle and momentum of a sample, compared with the Lambda-gun ranges, in two steps.
//   fill: true Lambda -> p pi- with true x_L > xLMin (MCParticles; angle to the proton beam in the beam frame, x_L =
//         p_z / E_p), histograms of the angle (0-25 mrad, 0.05 mrad bins) and the momentum (0-150 GeV, 0.25 GeV bins)
//         saved to <output>.root. Several fills can run in parallel on parts of the files (part, nParts).
//   plot: sums the .root files of the fills, prints the fractions inside the gun angle range (8-18 mrad) and inside the
//         analysis region (5.5-20 mrad) and the mean / median angle and momentum, and draws <output>.png: one wide
//         figure (2.2:1), (a) the angle and (b) the momentum, normalized to unit area, with the gun ranges (8-18 mrad,
//         50-100 GeV) as shaded bands and the analysis region (5.5, 20 mrad) as dashed lines.
// Note: the Sullivan samples were generated with a filter on the Lambda angle (111k: 5-21 mrad, x_L > 0.55; 10k: 3-25
// mrad), so the angle distribution is cut by construction outside it.
//
//
// Creates
//   fill: <output>.root (and a one-line printout, on the screen)
//   plot: <output>.png, <output>.pdf (and the printout of the fractions, means and medians, on the screen)
// Usage (from the repository top; normally run through scripts/make_results.sh, section 13):
//   root -l -b -q 'macros/kaon/lambda_true_kin.C+("fill","<files>","<outbase>_part0","",0.6,130,0,4)' > <outbase>_part0.txt
//   ... the same for parts 1, 2, 3 ...
//   root -l -b -q 'macros/kaon/lambda_true_kin.C+("plot","<outbase>_part0.root,<outbase>_part1.root,...","<outbase>","<sample label>")' > <outbase>.txt
// Arguments
//   mode     "fill" or "plot"
//   input    fill: comma-separated EICrecon (or edm4hep) files or patterns; plot: the .root files of the fills
//   output   output name without extension
//   label    plot: the sample label in the legend
//   xLMin    fill: true x_L cut (default 0.6)
//   Ep       fill: proton beam momentum [GeV] (default 130)
//   part, nParts   fill: read only the files with index % nParts == part of the sorted list of all matching files
//                  (default 0, 1: all files)
#include "../common/LambdaB0.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TFile.h"
#include "TParameter.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TLine.h"
#include "TBox.h"
#include "TPad.h"
#include "TChainElement.h"
#include <algorithm>
#include <string>
#include <vector>
#include <cstdio>

namespace {

// ===== Ranges =====
const double kGunAngleLow = 8;       // Lambda gun: flat in angle, mrad
const double kGunAngleHigh = 18;
const double kGunMomentumLow = 50;   // Lambda gun: flat in momentum, GeV
const double kGunMomentumHigh = 100;
const double kRegionLow = 5.5;       // analysis region in angle, mrad
const double kRegionHigh = 20;

// ===== Fill =====
void Fill(const char* input, const char* output, double xLMin, double Ep, int part, int nParts) {
  // --- 1. Files: all matching files, sorted, then every nParts-th one starting at index part
  TChain allFiles("events");
  for (auto* o : *TString(input).Tokenize(",")) {
    allFiles.Add(((TObjString*)o)->GetString());
  }
  std::vector<std::string> names;
  for (TObject* element : *allFiles.GetListOfFiles()) {
    names.push_back(((TChainElement*)element)->GetTitle());
  }
  std::sort(names.begin(), names.end());
  TChain* chain = new TChain("events");
  for (size_t i = 0; i < names.size(); ++i) {
    if ((int)(i % nParts) == part) {
      chain->Add(names[i].c_str());
    }
  }

  // --- 2. Histograms of the true Lambdas
  TTreeReader r(chain);
  lb0::MCEvent ev(r);
  TH1D hAngle("hAngle", ";#Lambda angle to the proton beam [mrad];#Lambda", 500, 0, 25);
  TH1D hMomentum("hMomentum", ";#Lambda momentum [GeV];#Lambda", 600, 0, 150);
  long nEvents = 0;
  while (r.Next()) {
    ++nEvents;
    for (auto& L : ev.Lambdas()) {
      if (L.fate != lb0::MCEvent::kPPi) {
        continue;
      }
      const TVector3 p = ev.P(L.idx);
      const TVector3 pBeamFrame = lb0::BeamFrame(p);
      if (pBeamFrame.Z() / Ep < xLMin) {
        continue;
      }
      hAngle.Fill(pBeamFrame.Theta() * 1000);
      hMomentum.Fill(p.Mag());
    }
  }
  TFile file(TString(output) + ".root", "RECREATE");
  hAngle.Write();
  hMomentum.Write();
  TParameter<double>("nEvents", nEvents).Write();
  file.Close();
  printf("%ld events, %.0f true Lambda -> p pi- with x_L > %.2g -> %s.root\n", nEvents, hAngle.GetEntries(), xLMin, output);
}

// fraction of the entries of h between low and high (bin edges)
double Fraction(TH1D* h, double low, double high) {
  const int b1 = h->FindBin(low + 1e-9);
  const int b2 = h->FindBin(high - 1e-9);
  return h->Integral() > 0 ? h->Integral(b1, b2) / h->Integral() : 0;
}

// median of a histogram (linear interpolation inside the bin)
double Median(TH1D* h) {
  double probability = 0.5;
  double median = 0;
  h->GetQuantiles(1, &median, &probability);
  return median;
}

// ===== Plot =====
void Plot(const char* input, const char* output, const char* label) {
  TH1D* angle = nullptr;
  TH1D* momentum = nullptr;
  double nEvents = 0;
  for (auto* o : *TString(input).Tokenize(",")) {
    TFile* file = TFile::Open(((TObjString*)o)->GetString());
    if (!file || file->IsZombie()) {
      printf("cannot open %s (run the fill step first)\n", ((TObjString*)o)->GetString().Data());
      continue;
    }
    TH1D* a = file->Get<TH1D>("hAngle");
    TH1D* m = file->Get<TH1D>("hMomentum");
    nEvents += file->Get<TParameter<double>>("nEvents")->GetVal();
    if (!angle) {
      angle = (TH1D*)a->Clone("angle");
      momentum = (TH1D*)m->Clone("momentum");
      angle->SetDirectory(nullptr);
      momentum->SetDirectory(nullptr);
    } else {
      angle->Add(a);
      momentum->Add(m);
    }
  }
  if (!angle) {
    printf("no fill output found in \"%s\"\n", input);
    return;
  }
  // --- 1. Numbers
  printf("%s: %.0f events, %.0f true Lambda -> p pi- (x_L cut of the fill)\n", label, nEvents, angle->GetEntries());
  printf("  fraction inside the gun angle range %g-%g mrad: %.1f %%; inside the analysis region %g-%g mrad: %.1f %%\n",
         kGunAngleLow, kGunAngleHigh, 100 * Fraction(angle, kGunAngleLow, kGunAngleHigh), kRegionLow, kRegionHigh,
         100 * Fraction(angle, kRegionLow, kRegionHigh));
  printf("  fraction inside the gun momentum range %g-%g GeV: %.1f %%\n", kGunMomentumLow, kGunMomentumHigh,
         100 * Fraction(momentum, kGunMomentumLow, kGunMomentumHigh));
  printf("  angle: mean %.2f mrad, median %.2f mrad; momentum: mean %.1f GeV, median %.1f GeV\n", angle->GetMean(),
         Median(angle), momentum->GetMean(), Median(momentum));

  // --- 2. Figure: two panels, normalized, gun ranges shaded
  gStyle->SetOptStat(0);
  TCanvas canvas("c", "", 2200, 1000);
  TPad* pads[2] = {new TPad("padAngle", "", 0, 0, 0.5, 1), new TPad("padMomentum", "", 0.5, 0, 1, 1)};
  for (TPad* p : pads) {
    canvas.cd();
    p->Draw();
  }
  TH1D* shown[2] = {(TH1D*)angle->Rebin(10, "angleShown"), (TH1D*)momentum->Rebin(10, "momentumShown")};   // 0.5 mrad, 2.5 GeV
  const double gunLow[2] = {kGunAngleLow, kGunMomentumLow};
  const double gunHigh[2] = {kGunAngleHigh, kGunMomentumHigh};
  const char* gunText[2] = {"#Lambda gun range (8-18 mrad, flat)", "#Lambda gun range (50-100 GeV, flat)"};
  const char* panelName[2] = {"(a)", "(b)"};
  for (int i = 0; i < 2; ++i) {
    TPad* pad = pads[i];
    pad->cd();
    pad->SetLeftMargin(0.16);
    pad->SetRightMargin(0.04);
    pad->SetTopMargin(0.10);
    pad->SetBottomMargin(0.15);
    TH1D* h = shown[i];
    h->Scale(1. / h->Integral());
    h->SetTitle(i == 0 ? ";true #Lambda angle to the proton beam [mrad];fraction of #Lambda / 0.5 mrad"
                       : ";true #Lambda momentum [GeV];fraction of #Lambda / 2.5 GeV");
    h->SetLineColor(kAzure + 2);
    h->SetLineWidth(3);
    h->SetMinimum(0);
    h->SetMaximum(1.3 * h->GetMaximum());
    for (TAxis* axis : {h->GetXaxis(), h->GetYaxis()}) {
      axis->SetTitleSize(0.06);
      axis->SetLabelSize(0.05);
    }
    h->GetYaxis()->SetTitleOffset(1.3);
    h->GetXaxis()->SetTitleOffset(1.1);
    h->Draw("hist");
    TBox* band = new TBox(gunLow[i], 0, gunHigh[i], h->GetMaximum());
    band->SetFillColorAlpha(kOrange - 3, 0.3);
    band->SetLineWidth(0);
    band->Draw();
    h->Draw("hist same");
    TLegend* legend = new TLegend(i == 0 ? 0.38 : 0.19, 0.68, i == 0 ? 0.97 : 0.78, 0.89);
    legend->SetBorderSize(0);
    legend->SetFillStyle(0);
    legend->SetTextSize(0.042);
    legend->SetMargin(0.17);
    legend->AddEntry(h, label, "l");
    legend->AddEntry(band, gunText[i], "f");
    if (i == 0) {
      for (double x : {kRegionLow, kRegionHigh}) {
        TLine* line = new TLine(x, 0, x, h->GetMaximum());
        line->SetLineStyle(2);
        line->SetLineWidth(2);
        line->SetLineColor(kGray + 2);
        line->Draw();
        if (x == kRegionLow) {
          legend->AddEntry(line, "analysis region 5.5-20 mrad", "l");
        }
      }
    }
    legend->Draw();
    TLatex note;
    note.SetNDC();
    note.SetTextSize(0.036);
    note.SetTextFont(42);
    note.SetTextColor(kGray + 2);
    note.DrawLatex(i == 0 ? 0.41 : 0.21, 0.62, i == 0 ? "true #Lambda #rightarrow p#pi^{-}, x_{L} > 0.6" : "true #Lambda #rightarrow p#pi^{-}, x_{L} > 0.6");
    if (i == 0) {
      note.DrawLatex(0.41, 0.56, "generator filter: 5-21 mrad, x_{L} > 0.55");
    }
    TLatex text;
    text.SetNDC();
    text.SetTextSize(0.05);
    text.SetTextFont(42);
    text.DrawLatex(0.16, 0.925, TString(panelName[i]) + "  #it{ePIC B0 study (simulation)}");
  }
  canvas.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  canvas.SaveAs(TString(output) + ".pdf");
}

}  // namespace

void lambda_true_kin(const char* mode, const char* input, const char* output, const char* label, double xLMin = 0.6,
                     double Ep = 130, int part = 0, int nParts = 1)
{
  if (TString(mode) == "fill") {
    Fill(input, output, xLMin, Ep, part, nParts);
  } else if (TString(mode) == "plot") {
    Plot(input, output, label);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
