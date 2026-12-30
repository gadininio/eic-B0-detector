// sens_slide_plot.C
//
// Slide version of the per-bin precision plot of kaon_sensitivity.C: a plot step only, reading the .root file that the
// fill step of kaon_sensitivity.C saves (<sens outbase>.root; seconds, no event files). It draws the expected statistical
// precision of F2^K per (x_K, Q2) bin at the luminosity of that run, one marker style per Q2 bin, filled for bins with
// at least minMC simulated signal events and open for the others (the tables quote only the bins with >= 20 MC events).
// No 100 fb^-1 markers; legend outside the data area; short title.
//
// Input: <sens outbase>.root of kaon_sensitivity.C (TVectorD q2Edges, pointXK, pointPrecision, pointMCPrecision,
//   pointQ2Bin; the number of simulated signal events of a bin is 1 / pointMCPrecision^2).
// Creates: <outbase>.png, <outbase>.pdf.
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/sens_slide_plot.C+("results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco",
//                  "<outbase>","old B0, reco e^{-}, 1 fb^{-1}")'
// Arguments
//   sensOutbase  output name (without .root) of the kaon_sensitivity.C run
//   outbase      output name without .png
//   title        title of the plot
//   minMC        bins with fewer simulated signal events are drawn with open markers (default 20)
//   yMin, yMax   range of the precision axis [%] (log scale)
#include "../common/LambdaB0.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TGraph.h"
#include "TH1D.h"
#include "TLegend.h"
#include "TStyle.h"
#include "TString.h"
#include "TVectorD.h"
#include <cmath>
#include <cstdio>

void sens_slide_plot(const char* sensOutbase, const char* outbase, const char* title, double minMC = 20, double yMin = 1,
                     double yMax = 40)
{
  // ===== Saved points of the kaon_sensitivity.C run =====
  TFile* file = TFile::Open(TString(sensOutbase) + ".root");
  if (!file || file->IsZombie()) {
    printf("cannot open %s.root (run kaon_sensitivity.C first: its fill step writes it)\n", sensOutbase);
    return;
  }
  const TVectorD& q2Edges = *file->Get<TVectorD>("q2Edges");
  const TVectorD& pointXK = *file->Get<TVectorD>("pointXK");
  const TVectorD& pointPrecision = *file->Get<TVectorD>("pointPrecision");
  const TVectorD& pointMCPrecision = *file->Get<TVectorD>("pointMCPrecision");
  const TVectorD& pointQ2Bin = *file->Get<TVectorD>("pointQ2Bin");
  const int nQ2 = q2Edges.GetNrows() - 1;

  // ===== Frame =====
  gStyle->SetOptStat(0);
  TCanvas canvas("c", "", 1100, 700);
  canvas.SetLogx();
  canvas.SetLogy();
  canvas.SetRightMargin(0.30);
  canvas.SetLeftMargin(0.12);
  canvas.SetBottomMargin(0.12);
  canvas.SetGridy();
  TH1D frame("frame", TString(title) + ";x_{K} (reconstructed);#deltaF_{2}^{K} / F_{2}^{K} (stat.) [%]", 10, 7e-4, 0.7);
  frame.SetMinimum(yMin);
  frame.SetMaximum(yMax);
  frame.GetXaxis()->SetTitleSize(0.045);
  frame.GetYaxis()->SetTitleSize(0.045);
  frame.GetXaxis()->SetLabelSize(0.04);
  frame.GetYaxis()->SetLabelSize(0.04);
  frame.Draw();

  // ===== Points per Q2 bin: filled (>= minMC simulated events) and open =====
  // one colour and marker per Q2 bin (5 bins since kaon_sensitivity.C's edges go up to 500 GeV2; repeat beyond kNStyle)
  const int kNStyle = 6;
  const int colour[kNStyle] = {kBlue + 1, kRed + 1, kGreen + 2, kMagenta + 1, kOrange + 7, kCyan + 2};
  const int filledMarker[kNStyle] = {20, 21, 22, 23, 33, 34};
  const int openMarker[kNStyle] = {24, 25, 26, 32, 27, 28};
  TLegend legend(0.715, 0.45, 0.995, 0.88);
  legend.SetBorderSize(0);
  legend.SetFillStyle(0);
  legend.SetTextSize(0.032);
  for (int iq = 0; iq < nQ2; ++iq) {
    TGraph* filled = new TGraph();
    TGraph* open = new TGraph();
    const double offset = std::pow(1.06, iq - 0.5 * (nQ2 - 1));   // small horizontal offset so that the Q2 bins do not overlap
    for (int i = 0; i < pointXK.GetNrows(); ++i) {
      if ((int)pointQ2Bin[i] != iq) {
        continue;
      }
      const double nMC = pointMCPrecision[i] > 0 ? 1. / (pointMCPrecision[i] * pointMCPrecision[i]) : 0;
      const double precisionPercent = 100 * pointPrecision[i];
      if (nMC >= minMC - 1e-6) {
        filled->SetPoint(filled->GetN(), pointXK[i] * offset, precisionPercent);
      } else {
        open->SetPoint(open->GetN(), pointXK[i] * offset, precisionPercent);
      }
    }
    const int k = iq % kNStyle;
    filled->SetMarkerStyle(filledMarker[k]);
    filled->SetMarkerSize(1.6);
    filled->SetMarkerColor(colour[k]);
    open->SetMarkerStyle(openMarker[k]);
    open->SetMarkerSize(1.6);
    open->SetMarkerColor(colour[k]);
    if (filled->GetN() > 0) {
      filled->Draw("P same");
    }
    if (open->GetN() > 0) {
      open->Draw("P same");
    }
    legend.AddEntry(filled, TString::Format("Q^{2} %g-%g GeV^{2}", q2Edges[iq], q2Edges[iq + 1]), "p");
  }
  // explanation of the open markers
  TGraph* openExample = new TGraph();
  openExample->SetMarkerStyle(24);
  openExample->SetMarkerSize(1.6);
  openExample->SetMarkerColor(kGray + 2);
  legend.AddEntry(openExample, TString::Format("open: < %.0f MC events", minMC), "p");
  legend.Draw();
  lb0::SpaceTitles(&canvas);
  canvas.SaveAs(TString(outbase) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  canvas.SaveAs(TString(outbase) + ".pdf");
}
