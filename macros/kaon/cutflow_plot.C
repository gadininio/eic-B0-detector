// cutflow_plot.C
//
// Signal cutflow of the kaon structure function selection as a bar chart: a plot step only, reading the printout of a
// kaon_sensitivity.C fill (<sens outbase>.txt, which make_results.sh saves; seconds, no event files).
//
// One bar per step of the analysis selection (the "analysis selection" table of the printout: true signal Lambda,
// scattered electron, y cut, both daughter tracks, charges, 30 mrad, p(+)/p(-), x_L, mass window, truth-matched
// candidate, Q2 range of the bins), its height as a fraction of the true signal Lambdas (step 0). The x_K range of the
// bins (step 13) is left out: it is no cut, only where the bins end (user, 2026-12-29). Step 11 is no cut either (every
// event with a pair passing the cuts has a candidate): it shows whether the chosen pair is the truth-matched signal
// pair, and is labelled so. Step 12 is the Q2 range of the bins.
//   green  signal: the signal cutflow at every step (the true signal Lambdas whose own p and pi- tracks pass the cuts
//          so far);
//   grey   background, stacked on top, from the table "per-step candidates" of printouts since 2026-12-29 (steps 6-12:
//          the selected events that are not signal; its signal column is the signal cutflow, checked here). Older
//          printouts have no background per step, so their plots show the signal only.
// Above each bar: the efficiency relative to the previous bar, eps = S / S(previous step), and S (simulated events);
// for bars with background also the purity P = S / (S + B) and B. Signal: both tracks from one Lambda -> p pi-
// generated at 5.5-20 mrad, x_L > cut.
// "Both" mode (two printouts, old and new B0): the two geometries side by side per step, eps (and P) above the bars.
//
// Input: <sens outbase>.txt of kaon_sensitivity.C (fill printout); in "both" mode two of them, "<old>,<new>".
// Creates: <outbase>.png, <outbase>.pdf.
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/cutflow_plot.C+("results/15_kaon_sullivan_combined3/sens_msfall3_9x130_old_eme_truth",
//                  "<outbase>","old B0, true e^{-}")'
//   root -l -b -q 'macros/kaon/cutflow_plot.C+("<old sens outbase>,<new sens outbase>","<outbase>","true e^{-}")'
// Arguments
//   sensOutbase  output name (without .txt) of the kaon_sensitivity.C fill; or two, old and new B0, comma-separated
//   outbase      output name without .png
//   title        title of the plot (geometry and electron; in "both" mode the electron)
#include "../common/LambdaB0.h"
#include "SampleTitle.h"
#include "TBox.h"
#include "TCanvas.h"
#include "TColor.h"
#include "TH1D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TStyle.h"
#include "TString.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// ===== Reading the printout =====
const int kXKRangeStep = 13;   // the x_K range of the bins in the printout's step list (not drawn)

// One bar: step number, printout label, signal, background (-1 if the printout has none for this step)
struct Bar {
  int step;
  std::string label;
  double signal;
  double background;
};

// One printout: its bars and what the labels need
struct Printout {
  std::vector<Bar> bars;
  double yMin;          // y cut
  double yMax;
  double xLCut;         // x_L cut (from the step-9 label)
  long nEvents;         // simulated events
  TString beam;         // e.g. "ep 9#times130 GeV"
  bool sullivan;        // Sullivan sample (file names with msf_)
  bool perStep;         // background at every step from the charges on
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

// One row of a step table, "  <step> <label> <nTail numbers>": the signal cutflow ends with count, % of the previous
// step and cross section (3); the per-step candidates with selected, signal, background and purity % (4). Gives the
// step number, the label and the numbers. Returns false if the line is not such a row.
bool ParseRow(const std::string& line, int nTail, int& step, std::string& label, std::vector<double>& numbers)
{
  std::istringstream in(line);
  std::vector<std::string> tokens;
  std::string token;
  while (in >> token) {
    tokens.push_back(token);
  }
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

// The bars and the label values of a kaon_sensitivity.C printout
bool ReadPrintout(const TString& file, Printout& out)
{
  std::ifstream in(file.Data());
  if (!in) {
    printf("cannot open %s (run the fill step of kaon_sensitivity.C first)\n", file.Data());
    return false;
  }
  std::string line;
  std::string files;
  bool inAnalysis = false;
  bool inPerStep = false;
  out.bars.clear();
  out.yMin = 0;
  out.yMax = 0;
  out.xLCut = 0;
  out.nEvents = 0;
  out.perStep = false;
  while (std::getline(in, line)) {
    if (files.empty()) {
      files = line;   // first line: the input files
      continue;
    }
    sscanf(line.c_str(), "events %ld;", &out.nEvents);
    if (line.find("selected (Lambda candidate, ") == 0) {
      sscanf(line.c_str(), "selected (Lambda candidate, %lf < y", &out.yMin);
      const size_t yMaxPos = line.find("y < ");
      if (yMaxPos != std::string::npos) {
        sscanf(line.c_str() + yMaxPos, "y < %lf", &out.yMax);
      }
    }
    if (line.find(" analysis selection (no truth)") == 0) {
      inAnalysis = true;
      continue;
    }
    if (line.find("per-step candidates") == 0) {
      inPerStep = true;
      out.perStep = true;
      continue;
    }
    int step;
    std::string label;
    std::vector<double> numbers;
    if (inAnalysis) {
      if (!ParseRow(line, 3, step, label, numbers)) {
        if (line.find("    total efficiency") == 0) {
          inAnalysis = false;
        }
        continue;
      }
      out.bars.push_back({step, label, numbers[0], -1});
      if (step == 9) {
        sscanf(label.c_str(), "x_L(p + pi) > %lf", &out.xLCut);
      }
    }
    if (inPerStep) {
      if (!ParseRow(line, 4, step, label, numbers)) {
        if (line.find("signal cutflow") == std::string::npos && line.find("selected    signal") == std::string::npos) {
          inPerStep = false;   // the end of the table
        }
        continue;
      }
      for (auto& bar : out.bars) {
        if (bar.step != step) {
          continue;
        }
        if (std::fabs(numbers[1] - bar.signal) > 0.5) {
          printf("%s: step %d, per-step signal %.0f differs from the signal cutflow %.0f\n", file.Data(), step,
                 numbers[1], bar.signal);
        }
        bar.background = numbers[2];
      }
    }
  }
  if (out.bars.empty()) {
    printf("%s: no signal cutflow found\n", file.Data());
    return false;
  }
  // the x_K range of the bins is no cut: not drawn
  out.bars.erase(std::remove_if(out.bars.begin(), out.bars.end(), [](const Bar& bar) { return bar.step == kXKRangeStep; }),
                 out.bars.end());
  out.beam = kaontitle::Beam(files, 130);
  out.sullivan = TString(files).Contains("msf_");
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
      return TString::Format("|m_{p#pi} - m_{#Lambda}| < %g MeV", a);
    case 11:
      return "truth-matched #Lambda candidate (no cut)";
    case 12:
      sscanf(label, "%lf < Q2 < %lf GeV2", &a, &b);
      return TString::Format("%g < Q^{2} < %g GeV^{2} (bins)", a, b);
    case 13:
      sscanf(label, "%lf < x_K < %lf", &a, &b);
      return TString::Format("%g < x_{K} < %g", a, b);
  }
  return bar.label.c_str();
}

}  // namespace

void cutflow_plot(const char* sensOutbase, const char* outbase, const char* title)
{
  // ===== Printouts: one, or old and new B0 ("both") =====
  std::vector<Printout> printouts;
  TObjArray* inputs = TString(sensOutbase).Tokenize(",");
  for (int i = 0; i < inputs->GetEntriesFast(); ++i) {
    Printout p;
    if (!ReadPrintout(((TObjString*)inputs->At(i))->GetString() + ".txt", p)) {
      delete inputs;
      return;
    }
    printouts.push_back(p);
  }
  delete inputs;
  const bool both = printouts.size() == 2;
  if (both && printouts[0].bars.size() != printouts[1].bars.size()) {
    printf("the two printouts have different steps\n");
    return;
  }
  const Printout& first = printouts.front();
  const int nBars = first.bars.size();
  double tallest = 0;
  bool anyBackground = false;
  bool backgroundPerStep = false;
  for (const auto& p : printouts) {
    const double trueSignal = p.bars.front().signal;
    for (const auto& bar : p.bars) {
      tallest = std::max(tallest, 100 * (bar.signal + std::max(bar.background, 0.)) / trueSignal);
      if (bar.background >= 0) {
        anyBackground = true;
      }
    }
    if (p.perStep) {
      backgroundPerStep = true;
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
  TH1D frame("frame", ";;Fraction of the true signal #Lambda [%]", nBars, -0.5, nBars - 0.5);
  frame.SetMinimum(0);
  frame.SetMaximum(yTop);
  frame.GetXaxis()->SetLabelSize(0);
  frame.GetXaxis()->SetTickLength(0);
  frame.GetYaxis()->SetTitleSize(0.045);
  frame.GetYaxis()->SetTitleOffset(0.7);
  frame.GetYaxis()->SetLabelSize(0.035);
  frame.Draw();

  // ===== Bars: signal, background stacked on top; "both": old B0 left (dark), new B0 right (light) =====
  const int signalColor[2] = {TColor::GetColor("#2e8b57"), TColor::GetColor("#93d3ab")};
  const int backgroundColor[2] = {TColor::GetColor("#5b6475"), TColor::GetColor("#b3b9c5")};
  const double halfWidth = both ? 0.2 : 0.35;
  TLatex text;
  text.SetTextFont(42);
  text.SetTextAlign(21);
  text.SetTextSize(both ? 0.017 : 0.021);
  TLatex axisLabel;
  axisLabel.SetTextFont(42);
  axisLabel.SetTextAlign(32);
  axisLabel.SetTextAngle(30);
  axisLabel.SetTextSize(0.026);
  const double lineStep = (both ? 0.034 : 0.042) * yTop;
  for (size_t ip = 0; ip < printouts.size(); ++ip) {
    const Printout& p = printouts[ip];
    const double trueSignal = p.bars.front().signal;
    const double offset = both ? (ip == 0 ? -0.21 : 0.21) : 0;
    for (int i = 0; i < nBars; ++i) {
      const Bar& bar = p.bars[i];
      const double x = i + offset;
      const double s = 100 * bar.signal / trueSignal;
      const double b = bar.background > 0 ? 100 * bar.background / trueSignal : 0;
      TBox* signalBox = new TBox(x - halfWidth, 0, x + halfWidth, s);
      signalBox->SetFillColor(signalColor[ip]);
      signalBox->Draw();
      if (b > 0) {
        TBox* backgroundBox = new TBox(x - halfWidth, s, x + halfWidth, s + b);
        backgroundBox->SetFillColor(backgroundColor[ip]);
        backgroundBox->Draw();
      }
      // numbers above the bar, bottom line first; "both": only eps and P
      std::vector<TString> lines;
      if (!both && bar.background >= 0) {
        lines.push_back("B = " + Thousands((long)bar.background));
      }
      if (!both) {
        lines.push_back("S = " + Thousands((long)bar.signal));
      }
      if (bar.background >= 0) {
        lines.push_back(TString::Format("P = %.1f%%", 100 * bar.signal / (bar.signal + bar.background)));
      }
      if (i > 0) {
        const double relative = 100 * bar.signal / p.bars[i - 1].signal;   // efficiency of this step
        lines.push_back(TString::Format(both ? "%.1f%%" : "#varepsilon = %.1f%%", relative));
      }
      for (size_t k = 0; k < lines.size(); ++k) {
        text.DrawLatex(x, s + b + 0.015 * yTop + k * lineStep, lines[k]);
      }
    }
  }
  // step labels under the axis
  for (int i = 0; i < nBars; ++i) {
    axisLabel.DrawLatex(i + 0.25, -0.03 * yTop, ShortLabel(first.bars[i], first.yMin, first.yMax));
  }

  // ===== Title, legend =====
  TString sample = first.beam + ", ";
  if (both) {
    sample += Thousands(printouts[0].nEvents) + " (old B0) / " + Thousands(printouts[1].nEvents) + " (new B0) events";
  } else {
    sample += Thousands(first.nEvents) + " events";
  }
  if (first.sullivan) {
    sample = "Sullivan, " + sample;
  }
  TLatex header;
  header.SetNDC();
  header.SetTextFont(42);
  header.SetTextSize(0.04);
  header.DrawLatex(0.07, 0.945, TString::Format("Signal cutflow: %s", title));
  header.SetTextAlign(31);
  header.SetTextSize(0.028);
  header.DrawLatex(0.98, 0.945, sample);
  TLegend legend(both ? 0.55 : 0.62, both ? 0.66 : 0.74, 0.97, 0.91);
  legend.SetBorderSize(0);
  legend.SetFillStyle(0);
  legend.SetTextSize(0.024);
  const TString signalText = TString::Format("#Lambda#rightarrowp#pi^{-} at 5.5-20 mrad, x_{L} > %g (true)", first.xLCut);
  const TString backgroundText = "selected events that are not signal";
  for (size_t ip = 0; ip < printouts.size(); ++ip) {
    const TString geometry = both ? (ip == 0 ? "old B0, " : "new B0, ") : "";
    TBox* signalKey = new TBox();
    signalKey->SetFillColor(signalColor[ip]);
    legend.AddEntry(signalKey, geometry + "signal" + (ip == 0 ? ": " + signalText : TString("")), "f");
    if (anyBackground) {
      TBox* backgroundKey = new TBox();
      backgroundKey->SetFillColor(backgroundColor[ip]);
      legend.AddEntry(backgroundKey, geometry + "background" + (ip == 0 ? ": " + backgroundText : TString("")), "f");
    }
  }
  if (!backgroundPerStep) {
    legend.AddEntry((TObject*)nullptr, "background: from the next fill (per-step table)", "");
  }
  legend.AddEntry((TObject*)nullptr, anyBackground ? "#varepsilon = S / S of the previous step; P = S / (S + B)"
                                                   : "#varepsilon = S / S of the previous step", "");
  legend.Draw();
  lb0::SpaceTitles(&canvas, 1.4, 0.24);
  canvas.SaveAs(TString(outbase) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  canvas.SaveAs(TString(outbase) + ".pdf");
}
