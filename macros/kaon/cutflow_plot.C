// cutflow_plot.C
//
// Signal cutflow of the kaon structure function selection as a bar chart: a plot step only, reading the printout of a
// kaon_sensitivity.C fill (<sens outbase>.txt, which make_results.sh saves; seconds, no event files).
//
// One bar per step of the analysis selection (the "analysis selection" table of the printout: true signal Lambda,
// scattered electron, y cut, both daughter tracks, charges, 30 mrad, p(+)/p(-), x_L, mass window, candidate, Q2 range,
// x_K range), its height in % of the true signal Lambdas (step 0):
//   green  signal: the true signal Lambdas whose own p and pi- tracks pass the cuts so far (signal cutflow);
//   grey   background, stacked on top, where the printout has it:
//          - printouts since 2026-12-29 have the table "per-step candidates": from the charges on (steps 6-13), S and B
//            of what the selection keeps (the best pair after the cuts so far); those bars use its S and B;
//          - older printouts have the background only in the bins (after all cuts): only the last bar has it, with S
//            and B from the line "total in bins".
// Above each bar: the efficiency eps = S / true signal Lambdas, and for bars with background the purity P = S / (S + B),
// S and B (simulated events). Signal: both tracks from one Lambda -> p pi- generated at 5.5-20 mrad, x_L > cut.
//
// Input: <sens outbase>.txt of kaon_sensitivity.C (fill printout).
// Creates: <outbase>.png, <outbase>.pdf.
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/cutflow_plot.C+("results/15_kaon_sullivan_combined3/sens_msfall3_9x130_old_eme_truth",
//                  "<outbase>","old B0, true e^{-}")'
// Arguments
//   sensOutbase  output name (without .txt) of the kaon_sensitivity.C fill
//   outbase      output name without .png
//   title        title of the plot (geometry and electron)
#include "../common/LambdaB0.h"
#include "SampleTitle.h"
#include "TBox.h"
#include "TCanvas.h"
#include "TColor.h"
#include "TH1D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TStyle.h"
#include "TString.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// ===== Reading the printout =====
// One bar: step number, printout label, signal, background (-1 if the printout has none for this step)
struct Bar {
  int step;
  std::string label;
  double signal;
  double background;
};

// Integer with thousands separators (111632 -> "111,632")
TString Thousands(long n)
{
  const TString digits = TString::Format("%ld", n);
  const int length = digits.Length();
  TString out;
  for (int i = 0; i < length; ++i) {
    if (i > 0 && (length - i) % 3 == 0) {
      out += ",";
    }
    out += digits[i];
  }
  return out;
}

// One row of a step table, "  <step> <label> <three numbers>": the signal cutflow ends with count, % of the previous
// step and cross section; the per-step candidates with signal, background and purity %. Gives the step number, the
// label and the three numbers. Returns false if the line is not such a row.
bool ParseRow(const std::string& line, int& step, std::string& label, std::vector<double>& numbers)
{
  std::istringstream in(line);
  std::vector<std::string> tokens;
  std::string token;
  while (in >> token) {
    tokens.push_back(token);
  }
  const int nTail = 3;
  if ((int)tokens.size() < nTail + 2) {
    return false;
  }
  if (sscanf(tokens[0].c_str(), "%d", &step) != 1) {
    return false;
  }
  const int firstNumber = (int)tokens.size() - nTail;
  label.clear();
  for (int i = 1; i < firstNumber; ++i) {
    label += (i > 1 ? " " : "") + tokens[i];
  }
  numbers.clear();
  for (int i = 0; i < nTail; ++i) {
    double value;
    if (sscanf(tokens[firstNumber + i].c_str(), "%lf", &value) != 1) {
      return false;
    }
    numbers.push_back(value);
  }
  return true;
}

// The bars, the y-cut values and the sample text from a kaon_sensitivity.C printout
bool ReadPrintout(const TString& file, std::vector<Bar>& bars, double& yMin, double& yMax, TString& sample)
{
  std::ifstream in(file.Data());
  if (!in) {
    printf("cannot open %s (run the fill step of kaon_sensitivity.C first)\n", file.Data());
    return false;
  }
  std::string line;
  std::string files;
  long nEvents = 0;
  double totalSignal = -1;
  double totalBackground = -1;
  bool inAnalysis = false;
  bool inPerStep = false;
  bool perStep = false;
  yMin = 0;
  yMax = 0;
  while (std::getline(in, line)) {
    if (files.empty()) {
      files = line;   // first line: the input files
      continue;
    }
    sscanf(line.c_str(), "events %ld;", &nEvents);
    sscanf(line.c_str(), "total in bins: MC S %lf B %lf", &totalSignal, &totalBackground);
    const size_t yPos = line.find("selected (Lambda candidate, ");
    if (yPos == 0) {
      sscanf(line.c_str(), "selected (Lambda candidate, %lf < y", &yMin);
      const size_t yMaxPos = line.find("y < ");
      if (yMaxPos != std::string::npos) {
        sscanf(line.c_str() + yMaxPos, "y < %lf", &yMax);
      }
    }
    if (line.find(" analysis selection (no truth)") == 0) {
      inAnalysis = true;
      continue;
    }
    if (line.find("per-step candidates") == 0) {
      inPerStep = true;
      perStep = true;
      continue;
    }
    if (inAnalysis) {
      int step;
      std::string label;
      std::vector<double> numbers;
      if (!ParseRow(line, step, label, numbers)) {
        if (line.find("    total efficiency") == 0) {
          inAnalysis = false;
        }
        continue;
      }
      bars.push_back({step, label, numbers[0], -1});
    }
    if (inPerStep) {
      int step;
      std::string label;
      std::vector<double> numbers;
      if (!ParseRow(line, step, label, numbers)) {
        if (line.find("signal  backgr.") == std::string::npos) {
          inPerStep = false;   // the end of the table
        }
        continue;
      }
      for (auto& bar : bars) {
        if (bar.step == step) {
          bar.signal = numbers[0];
          bar.background = numbers[1];
        }
      }
    }
  }
  if (bars.empty()) {
    printf("%s: no signal cutflow found\n", file.Data());
    return false;
  }
  // older printouts: background only in the bins, on the last bar
  if (!perStep && totalSignal >= 0) {
    bars.back().signal = totalSignal;
    bars.back().background = totalBackground;
  }
  sample = kaontitle::Beam(files, 130) + TString::Format(", %s events", Thousands(nEvents).Data());
  if (TString(files).Contains("msf_")) {
    sample = "Sullivan, " + sample;
  }
  return true;
}

// ===== Labels =====
// Short label of a step for the x axis (ROOT LaTeX), with the cut values read from the printout label
TString ShortLabel(const Bar& bar, double yMin, double yMax)
{
  const char* label = bar.label.c_str();
  double a = 0;
  double b = 0;
  switch (bar.step) {
    case 0:
      return "true #Lambda#rightarrowp#pi^{-} (signal)";
    case 3:
      return "e' reconstructed";
    case 4:
      return TString::Format("%g < y < %g", yMin, yMax);
    case 5:
      return "both tracks reconstructed";
    case 6:
      return "charges";
    case 7:
      return "tracks #theta < 30 mrad";
    case 8:
      sscanf(label, "p(+) / p(-) > %lf", &a);
      return TString::Format("p_{+}/p_{-} > %g", a);
    case 9:
      sscanf(label, "x_L(p + pi) > %lf", &a);
      return TString::Format("x_{L} > %g", a);
    case 10:
      sscanf(label, "|M(p pi) - M_Lambda| < %lf MeV", &a);
      return TString::Format("|M_{p#pi} - M_{#Lambda}| < %g MeV", a);
    case 11:
      return "#Lambda candidate";
    case 12:
      sscanf(label, "%lf < Q2 < %lf GeV2", &a, &b);
      return TString::Format("%g < Q^{2} < %g GeV^{2}", a, b);
    case 13:
      sscanf(label, "%lf < x_K < %lf", &a, &b);
      return TString::Format("%g < x_{K} < %g", a, b);
  }
  return bar.label.c_str();
}

}  // namespace

void cutflow_plot(const char* sensOutbase, const char* outbase, const char* title)
{
  // ===== Bars from the printout =====
  std::vector<Bar> bars;
  double yMin;
  double yMax;
  TString sample;
  if (!ReadPrintout(TString(sensOutbase) + ".txt", bars, yMin, yMax, sample)) {
    return;
  }
  const double trueSignal = bars.front().signal;
  const int nBars = bars.size();
  double tallest = 0;
  double xLCut = 0;
  bool anyBackground = false;
  bool backgroundPerStep = false;
  for (const auto& bar : bars) {
    tallest = std::max(tallest, 100 * (bar.signal + std::max(bar.background, 0.)) / trueSignal);
    if (bar.step == 9) {
      sscanf(bar.label.c_str(), "x_L(p + pi) > %lf", &xLCut);
    }
    if (bar.background >= 0) {
      anyBackground = true;
      if (&bar != &bars.back()) {
        backgroundPerStep = true;
      }
    }
  }

  // ===== Frame =====
  gStyle->SetOptStat(0);
  TCanvas canvas("c", "", 1800, 1000);
  canvas.SetLeftMargin(0.07);
  canvas.SetRightMargin(0.02);
  canvas.SetTopMargin(0.07);
  canvas.SetBottomMargin(0.24);
  const double yTop = 1.3 * tallest;   // room for the numbers above the bars
  TH1D frame("frame", ";;% of the true signal #Lambda", nBars, -0.5, nBars - 0.5);
  frame.SetMinimum(0);
  frame.SetMaximum(yTop);
  frame.GetXaxis()->SetLabelSize(0);
  frame.GetXaxis()->SetTickLength(0);
  frame.GetYaxis()->SetTitleSize(0.045);
  frame.GetYaxis()->SetTitleOffset(0.7);
  frame.GetYaxis()->SetLabelSize(0.035);
  frame.Draw();

  // ===== Bars: signal (green), background stacked on top (grey) =====
  const int green = TColor::GetColor("#2e8b57");
  const int grey = TColor::GetColor("#5b6475");
  const double halfWidth = 0.35;
  TLatex text;
  text.SetTextAlign(21);
  text.SetTextSize(0.021);
  TLatex axisLabel;
  axisLabel.SetTextAlign(32);
  axisLabel.SetTextAngle(30);
  axisLabel.SetTextSize(0.026);
  for (int i = 0; i < nBars; ++i) {
    const Bar& bar = bars[i];
    const double s = 100 * bar.signal / trueSignal;
    const double b = bar.background > 0 ? 100 * bar.background / trueSignal : 0;
    TBox* signalBox = new TBox(i - halfWidth, 0, i + halfWidth, s);
    signalBox->SetFillColor(green);
    signalBox->Draw();
    if (b > 0) {
      TBox* backgroundBox = new TBox(i - halfWidth, s, i + halfWidth, s + b);
      backgroundBox->SetFillColor(grey);
      backgroundBox->Draw();
    }
    // numbers above the bar, bottom line first
    std::vector<TString> lines;
    if (bar.background >= 0) {
      lines.push_back("B = " + Thousands((long)bar.background));
      lines.push_back("S = " + Thousands((long)bar.signal));
      lines.push_back(TString::Format("P = %.1f%%", 100 * bar.signal / (bar.signal + bar.background)));
    } else {
      lines.push_back("S = " + Thousands((long)bar.signal));
    }
    lines.push_back(TString::Format("#varepsilon = %.1f%%", s));
    const double lineStep = 0.042 * yTop;
    for (size_t k = 0; k < lines.size(); ++k) {
      text.DrawLatex(i, s + b + 0.015 * yTop + k * lineStep, lines[k]);
    }
    // step label under the axis
    axisLabel.DrawLatex(i + 0.25, -0.03 * yTop, ShortLabel(bar, yMin, yMax));
  }

  // ===== Title, legend, notes =====
  TLatex header;
  header.SetNDC();
  header.SetTextSize(0.04);
  header.DrawLatex(0.07, 0.945, TString::Format("Signal cutflow: %s", title));
  header.SetTextAlign(31);
  header.SetTextSize(0.028);
  header.DrawLatex(0.98, 0.945, sample);
  TLegend legend(0.62, 0.74, 0.97, 0.91);
  legend.SetBorderSize(0);
  legend.SetFillStyle(0);
  legend.SetTextSize(0.026);
  TBox* signalKey = new TBox();
  signalKey->SetFillColor(green);
  TBox* backgroundKey = new TBox();
  backgroundKey->SetFillColor(grey);
  legend.AddEntry(signalKey, TString::Format("signal: #Lambda#rightarrowp#pi^{-} at 5.5-20 mrad, x_{L} > %g (true)", xLCut), "f");
  if (anyBackground) {
    legend.AddEntry(backgroundKey, backgroundPerStep ? "background: selected pairs that are not signal"
                                                     : "background (counted after the last cut only)", "f");
  }
  legend.Draw();
  lb0::SpaceTitles(&canvas, 1.4, 0.24);
  canvas.SaveAs(TString(outbase) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  canvas.SaveAs(TString(outbase) + ".pdf");
}
