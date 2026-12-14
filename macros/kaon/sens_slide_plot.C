// sens_slide_plot.C
//
// Slide version of the per-bin precision plot of kaon_sensitivity.C, drawn from its printout (no event files, seconds):
// the expected statistical precision of F2^K per (x_K, Q2) bin at the luminosity of that run, one marker style per Q2
// bin, filled for bins with at least minMC simulated signal events and open for the others (the tables quote only the
// bins with >= 20 MC events). No 100 fb^-1 markers; legend outside the data area; short title.
//
// Input: the bin table of a kaon_sensitivity.C printout (the lines "  0.001-0.002      1-2      |  253  43 | ... |
//   2.527 %  | ..."), e.g. results/13_kaon_sullivan_111k/sens_msf111k_9x130_old_eme_reco.txt.
// Output: <outbase>.png.
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/sens_slide_plot.C+("<printout.txt>","<outbase>","old B0, reco e^{-}, 1 fb^{-1}")'
// Arguments
//   table     kaon_sensitivity.C printout
//   outbase   output name without .png
//   title     title of the plot
//   minMC     bins with fewer simulated signal events are drawn with open markers (default 20)
//   yMin, yMax  range of the precision axis [%] (log scale)
#include "TCanvas.h"
#include "TGraph.h"
#include "TH1D.h"
#include "TLegend.h"
#include "TStyle.h"
#include "TString.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace {

// one (x_K, Q2) bin of the printout
struct Bin {
  double xKLow;
  double xKHigh;
  double q2Low;
  double q2High;
  double nMC;          // simulated signal events in the bin
  double precision;    // expected statistical precision [%]
};

// reads the bin table of a kaon_sensitivity.C printout
std::vector<Bin> ReadTable(const char* table) {
  std::vector<Bin> bins;
  std::ifstream in(table);
  std::string line;
  while (std::getline(in, line)) {
    Bin b;
    double background;
    double expected;
    const int n = std::sscanf(line.c_str(), " %lf-%lf %lf-%lf | %lf %lf | %lf | %lf %%", &b.xKLow, &b.xKHigh, &b.q2Low,
                              &b.q2High, &b.nMC, &background, &expected, &b.precision);
    if (n == 8) {
      bins.push_back(b);
    }
  }
  return bins;
}

}  // namespace

void sens_slide_plot(const char* table, const char* outbase, const char* title, double minMC = 20, double yMin = 1,
                     double yMax = 40)
{
  const std::vector<Bin> bins = ReadTable(table);
  if (bins.empty()) {
    printf("no bin table found in %s\n", table);
    return;
  }

  // ===== Points per Q2 bin =====
  std::map<double, std::vector<const Bin*>> byQ2;   // keyed by the lower Q2 edge
  for (const Bin& b : bins) {
    byQ2[b.q2Low].push_back(&b);
  }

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

  const int colour[4] = {kBlue + 1, kRed + 1, kGreen + 2, kMagenta + 1};
  const int filledMarker[4] = {20, 21, 22, 23};
  const int openMarker[4] = {24, 25, 26, 32};
  TLegend legend(0.715, 0.45, 0.995, 0.88);
  legend.SetBorderSize(0);
  legend.SetFillStyle(0);
  legend.SetTextSize(0.032);
  int iq = 0;
  for (auto& [q2Low, list] : byQ2) {
    TGraph* filled = new TGraph();
    TGraph* open = new TGraph();
    const double offset = std::pow(1.06, iq - 1.5);   // small horizontal offset so that the Q2 bins do not overlap
    for (const Bin* b : list) {
      const double xCentre = std::sqrt(b->xKLow * b->xKHigh) * offset;
      if (b->nMC >= minMC) {
        filled->SetPoint(filled->GetN(), xCentre, b->precision);
      } else {
        open->SetPoint(open->GetN(), xCentre, b->precision);
      }
    }
    const int k = iq % 4;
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
    legend.AddEntry(filled, TString::Format("Q^{2} %g-%g GeV^{2}", list.front()->q2Low, list.front()->q2High), "p");
    ++iq;
  }
  // explanation of the open markers
  TGraph* openExample = new TGraph();
  openExample->SetMarkerStyle(24);
  openExample->SetMarkerSize(1.6);
  openExample->SetMarkerColor(kGray + 2);
  legend.AddEntry(openExample, TString::Format("open: < %.0f MC events", minMC), "p");
  legend.Draw();
  canvas.SaveAs(TString(outbase) + ".png");
}
