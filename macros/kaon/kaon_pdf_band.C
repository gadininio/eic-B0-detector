// kaon_pdf_band.C
//
// Projected uncertainty band of the kaon valence distribution x_K u_v^K(x_K) (left) and gluon distribution
// x_K g^K(x_K) (10 x_K)^2 (right) measured with a Lambda tag in the B0, drawn with the two DSE calculations (DSE-SCI,
// DSE-CSM; DSEKaon.h), in the style of B. Fraisse et al., ePIC physics readiness workshop, Lehigh 2026, slide 19.
//
// Method (the meson-structure group's recipe, github.com/JeffersonLab/meson-structure commit 5e8cfe680ce7,
// analysis/common/model_plotting.py plot_dse):
//   1. per x_K bin: S = expected selected signal events at the projected luminosity, summed over Q^2
//      (S = S_MC x lumi / L_MC, from a kaon_sensitivity.C printout made with these x_K bins);
//   2. central value = (SCI + CSM) / 2 at the geometric bin centre, for the valence and for the glue;
//   3. relative uncertainty = sqrt(1/S + 0.025^2): data statistics and a 2.5 % point-to-point systematic;
//      variant (light band behind, single-geometry plots): sqrt(1/S + 1/S_MC + 0.025^2), adding the statistics of the simulation used for the
//      acceptance correction (S_MC = selected simulated signal events in the bin);
//   4. band = central x (1 +- uncertainty), joined linearly between bin centres; the same relative uncertainty for
//      the valence and the glue band (the group's convention).
// Assumptions: delta(x u_v^K) / (x u_v^K) = delta F2^K / F2^K = relative uncertainty of the tagged cross section (the
//   kaon flux is a common factor and the valence u quark dominates F2^K at these x_K); the Q^2-summed measurement is
//   evolved to the scale of the curves (zeta = 5.2 GeV). Not included: flux-model and t-extrapolation uncertainties,
//   unfolding, other systematics. A Lambda-tagged F2^K constrains the gluon only indirectly (through the Q^2
//   dependence), so the glue band is a convention, not a direct measurement. Bins with fewer than minMC simulated signal events are not drawn (they are listed in
//   the table): with a handful of events neither the acceptance nor the migration is known.
//
// Creates: <outbase>_<geometry>.png and .pdf for each geometry given (old, new; left: valence, right: glue, both on
//   linear x_K as on the slide), <outbase>_both.png and .pdf (both geometries) and <outbase>.txt (the band values,
//   also printed).
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/kaon_pdf_band.C+("<old.txt>","<new.txt>","<outbase>","<label>")'
//   Normally run through scripts/make_results.sh.
// Arguments
//   oldTxt, newTxt   kaon_sensitivity.C printouts for the old and the new B0 ("" = geometry not shown)
//   outbase          output name without extension
//   label            extra line on the plots, e.g. "true scattered e^{-}"
//   p2p              point-to-point systematic (0.025)
//   minMC            smallest number of simulated signal events for a bin to be drawn (3; 10 until 2026-12-22)
//   drawNominal      also draw the band's centre line: (SCI + CSM)/2 at the drawn bin centres, joined linearly like the
//                    band edges (dotted; false)
// The legend entry of the light band gives the size of the simulated sample in generated events (e.g. "1.51 M evts";
//   "events" until 2026-12-27, the simulation's luminosity L_MC until 2026-12-24); the table header keeps L_MC.
#include "../common/LambdaB0.h"
#include "DSEKaon.h"
#include "TCanvas.h"
#include "TGraph.h"
#include "TH1D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TPad.h"
#include "TStyle.h"
#include "TString.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace {

// ===== Band per x_K bin =====
// one x_K bin of the band
struct BandBin {
  double xLow;       // lower x_K edge
  double xHigh;      // upper x_K edge
  double xc;         // geometric bin centre
  double sMC;        // selected simulated signal events (summed over Q2)
  double sExp;       // expected signal events at lumi
  double relStat;    // 1 / sqrt(S)
  double relMC;      // 1 / sqrt(S_MC)
  double relMain;    // sqrt(1/S + p2p^2)
  double relWithMC;  // sqrt(1/S + 1/S_MC + p2p^2)
  double central;    // valence (SCI + CSM) / 2 at xc
  double centralG;   // glue (SCI + CSM) / 2 at xc, x g (10 x)^2
  bool drawn;        // S_MC >= minMC
};

// one geometry: its printout read into bins
struct Geometry {
  TString name;                // "old B0" or "new B0"
  double lumi = 0;             // projected luminosity [fb^-1]
  double lumiMC = 0;           // luminosity of the simulation [pb^-1]
  double nGen = 0;             // generated events of the simulation
  std::vector<BandBin> bins;   // bins with simulated signal, in x_K order
  std::vector<BandBin> drawn;  // the bins that are drawn (S_MC >= minMC)
};

// Size of a sample in words: "1.51 M evts" from 500,000 events on, "111k evts" from 1,000 (truncated, as the sample
// names), else the number
TString EventsText(double n) {
  if (n >= 5e5) {
    return TString::Format("%.2f M evts", n / 1e6);
  }
  if (n >= 1e3) {
    return TString::Format("%dk evts", (int)(n / 1e3));
  }
  return TString::Format("%.0f evts", n);
}

// Read a kaon_sensitivity.C printout: the luminosities and, per x_K bin, the simulated signal summed over Q2 bins
bool ReadPrintout(const char* fileName, Geometry& g) {
  std::ifstream in(fileName);
  if (!in) {
    printf("kaon_pdf_band: cannot open %s\n", fileName);
    return false;
  }
  std::map<double, std::pair<double, double>> edges;   // lower edge -> (lower, upper)
  std::map<double, double> sum;                        // lower edge -> S_MC
  std::string line;
  while (std::getline(in, line)) {
    // "events ...; nGen ..., sigma ... nb => L_MC = 138.082 pb^-1; projection to 1 fb^-1 (x 7)"
    const size_t pos = line.find("L_MC = ");
    if (pos != std::string::npos) {
      sscanf(line.c_str() + pos, "L_MC = %lf pb^-1; projection to %lf fb^-1", &g.lumiMC, &g.lumi);
      const size_t posGen = line.find("nGen ");
      if (posGen != std::string::npos) {
        sscanf(line.c_str() + posGen, "nGen %lf", &g.nGen);
      }
      continue;
    }
    // bin row: "  0.001-0.002      1-500    |  236  30 | ..."
    double x0;
    double x1;
    double q0;
    double q1;
    double s;
    double b;
    if (sscanf(line.c_str(), " %lf-%lf %lf-%lf | %lf %lf |", &x0, &x1, &q0, &q1, &s, &b) == 6) {
      edges[x0] = {x0, x1};
      sum[x0] += s;
    }
  }
  if (g.lumiMC <= 0 || g.lumi <= 0) {
    printf("kaon_pdf_band: no luminosity line in %s\n", fileName);
    return false;
  }
  for (auto& e : edges) {
    if (sum[e.first] <= 0) {
      continue;
    }
    BandBin bin;
    bin.xLow = e.second.first;
    bin.xHigh = e.second.second;
    bin.xc = std::sqrt(bin.xLow * bin.xHigh);
    bin.sMC = sum[e.first];
    bin.sExp = bin.sMC * g.lumi * 1e3 / g.lumiMC;
    g.bins.push_back(bin);
  }
  return !g.bins.empty();
}

// Fill the uncertainties and the central value of every bin, and select the bins to draw
void ComputeBand(Geometry& g, double p2p, double minMC) {
  for (auto& bin : g.bins) {
    bin.relStat = 1 / std::sqrt(bin.sExp);
    bin.relMC = 1 / std::sqrt(bin.sMC);
    bin.relMain = std::sqrt(1 / bin.sExp + p2p * p2p);
    bin.relWithMC = std::sqrt(1 / bin.sExp + 1 / bin.sMC + p2p * p2p);
    bin.central = dsekaon::XUvMean(bin.xc);
    bin.centralG = dsekaon::XGMean(bin.xc);
    bin.drawn = bin.sMC >= minMC;
    if (bin.drawn) {
      g.drawn.push_back(bin);
    }
  }
}

// ===== Graphs =====
// central value of a bin: valence or glue
double Central(const BandBin& bin, bool glue) {
  if (glue) {
    return bin.centralG;
  }
  return bin.central;
}

// closed polygon: central x (1 + rel) left to right, then central x (1 - rel) right to left
TGraph* BandPolygon(const Geometry& g, bool withMC, bool glue) {
  TGraph* poly = new TGraph();
  const int n = g.drawn.size();
  for (int i = 0; i < n; ++i) {
    const BandBin& bin = g.drawn[i];
    const double rel = withMC ? bin.relWithMC : bin.relMain;
    poly->SetPoint(poly->GetN(), bin.xc, Central(bin, glue) * (1 + rel));
  }
  for (int i = n - 1; i >= 0; --i) {
    const BandBin& bin = g.drawn[i];
    const double rel = withMC ? bin.relWithMC : bin.relMain;
    poly->SetPoint(poly->GetN(), bin.xc, std::max(0., Central(bin, glue) * (1 - rel)));
  }
  return poly;
}

// the band's centre line: (SCI + CSM)/2 at the centres of the bins drawn in any of the given bands, in x_K order
TGraph* NominalLine(const std::vector<const Geometry*>& geos, bool glue) {
  std::map<double, double> points;   // x_c -> central value
  for (const Geometry* g : geos) {
    for (const auto& bin : g->drawn) {
      points[bin.xc] = Central(bin, glue);
    }
  }
  TGraph* line = new TGraph();
  for (const auto& p : points) {
    line->SetPoint(line->GetN(), p.first, p.second);
  }
  line->SetLineColor(kBlack);
  line->SetLineStyle(3);
  line->SetLineWidth(2);
  return line;
}

// a model curve on a grid in x (log-spaced, so that it is smooth on both axes)
TGraph* ModelCurve(double (*f)(double)) {
  TGraph* curve = new TGraph();
  const int n = 600;
  for (int i = 0; i <= n; ++i) {
    const double x = std::pow(10., -4 + 4. * i / n);
    curve->SetPoint(curve->GetN(), x, f(x));
  }
  return curve;
}

// ===== Drawing =====
const int kBandColor[2] = {kBlue - 9, kOrange - 4};   // fill: old, new (main band opacity 0.75, MC-stat band 0.3)

// frame and the two model curves (valence or glue) on the current pad; returns the curves for the legend
void DrawFrame(bool glue, std::vector<TObject*>& keep, TGraph*& sci, TGraph*& csm, double yScale = 1) {
  TString titles = ";x_{K};x_{K} u_{v}^{K}(x_{K})";
  double yMax = 0.65;
  if (glue) {
    titles = ";x_{K};x_{K} g^{K}(x_{K}) #times (10 x_{K})^{2}";
    yMax = 2.9;   // the group uses 0-1.9; more room here for the labels above the curves
  }
  yMax *= yScale;   // more room above (kaon_pdf_band_multi.C: wide bands under the labels)
  TH1D* frame = new TH1D(TString::Format("frame%zu", keep.size()), titles, 100, 0, 1);
  frame->SetMinimum(0);
  frame->SetMaximum(yMax);
  frame->GetXaxis()->SetTitleSize(0.05);
  frame->GetYaxis()->SetTitleSize(0.05);
  frame->GetXaxis()->SetLabelSize(0.045);
  frame->GetYaxis()->SetLabelSize(0.045);
  frame->GetYaxis()->SetTitleOffset(1.2);   // SpaceTitles spaces only the x title (since 7279cdf)
  frame->Draw();
  keep.push_back(frame);
  if (glue) {
    sci = ModelCurve(dsekaon::XGSCI);
    csm = ModelCurve(dsekaon::XGCSM);
  } else {
    sci = ModelCurve(dsekaon::XUvSCI);
    csm = ModelCurve(dsekaon::XUvCSM);
  }
  keep.push_back(sci);
  keep.push_back(csm);
}

// the band of one geometry: the main band, and behind it (withMCVariant) a lighter, wider band that also contains
// the statistics of the simulation
void DrawBand(const Geometry& g, bool glue, int colorIndex, bool withMCVariant, std::vector<TObject*>& keep,
              TGraph*& fill, TGraph*& fillMC) {
  fillMC = nullptr;
  if (withMCVariant) {
    fillMC = BandPolygon(g, true, glue);
    fillMC->SetFillColorAlpha(kBandColor[colorIndex], 0.3);
    fillMC->SetLineColor(kBandColor[colorIndex]);
    fillMC->Draw("F same");
    keep.push_back(fillMC);
  }
  fill = BandPolygon(g, false, glue);
  fill->SetFillColorAlpha(kBandColor[colorIndex], 0.75);
  fill->SetLineColor(kBandColor[colorIndex]);
  fill->Draw("F same");
  keep.push_back(fill);
}

// the model curves on top of the bands
void DrawCurves(TGraph* sci, TGraph* csm) {
  sci->SetLineColor(kGreen + 2);
  sci->SetLineStyle(2);
  sci->SetLineWidth(3);
  sci->Draw("L same");
  csm->SetLineColor(kRed + 1);
  csm->SetLineWidth(3);
  csm->Draw("L same");
}

// labels at the top left of the pad, and the generator above the frame; call after lb0::SpaceTitles, which sets the
// final left margin: the labels start a fixed distance inside the frame
void DrawLabels(double lumi, const char* label, const TString& geometryText) {
  const double x0 = gPad->GetLeftMargin() + 0.035;
  TLatex t;
  t.SetNDC();
  t.SetTextFont(62);
  t.SetTextSize(0.041);
  t.DrawLatex(x0, 0.86, "ePIC B0 study (simulation)");
  t.SetTextFont(42);
  t.SetTextSize(0.036);
  t.DrawLatex(x0, 0.81, "e+p 9#times130 GeV, #sqrt{s} = 68 GeV");
  t.DrawLatex(x0, 0.765, TString::Format("L_{proj} = %g fb^{-1}, %s", lumi, geometryText.Data()));
  t.DrawLatex(x0, 0.72, "#Lambda#rightarrowp#pi^{-} in the B0, x_{L} > 0.6");
  if (label && *label) {
    t.DrawLatex(x0, 0.675, label);
  }
  t.SetTextSize(0.034);
  t.DrawLatex(gPad->GetLeftMargin(), 0.935, "Sullivan: eic_mesonsf_generator v1.0.0 (reweighted)");
}

// pad margins used by every panel
void SetMargins() {
  gPad->SetLeftMargin(0.15);
  gPad->SetRightMargin(0.05);
  gPad->SetBottomMargin(0.13);
  gPad->SetTopMargin(0.08);
}

// one geometry: left valence, right glue (linear x_K, as on the slide)
void PlotGeometry(const Geometry& g, int colorIndex, const char* label, double p2p, bool drawNominal,
                  const TString& png) {
  TCanvas c("c", "", 1600, 650);
  c.Divide(2, 1);
  std::vector<TObject*> keep;
  for (int panel = 0; panel < 2; ++panel) {
    c.cd(panel + 1);
    SetMargins();
    TGraph* sci = nullptr;
    TGraph* csm = nullptr;
    TGraph* fill = nullptr;
    TGraph* fillMC = nullptr;
    const bool glue = panel == 1;
    DrawFrame(glue, keep, sci, csm);
    DrawBand(g, glue, colorIndex, true, keep, fill, fillMC);
    DrawCurves(sci, csm);
    TGraph* nominal = nullptr;
    if (drawNominal) {
      nominal = NominalLine({&g}, glue);
      nominal->Draw("L same");
      keep.push_back(nominal);
    }
    gPad->RedrawAxis();
    TLegend* lg = new TLegend(0.615, drawNominal ? 0.62 : 0.66, 0.95, 0.9);   // x1 0.62, text 0.034 until 2026-12-27
    lg->SetBorderSize(0);
    lg->SetFillStyle(0);
    lg->SetTextSize(0.033);
    lg->SetMargin(0.2);   // (default 0.25: the MC entry reached the frame)
    lg->SetHeader("DSE at #zeta = 5.2 GeV:");
    lg->AddEntry(sci, "DSE-SCI", "l");
    lg->AddEntry(csm, "DSE-CSM", "l");
    lg->AddEntry(fill, TString::Format("EIC %g fb^{-1}: stat #oplus %g%%", g.lumi, 100 * p2p), "f");
    lg->AddEntry(fillMC, "#oplus MC stat (" + EventsText(g.nGen) + ")", "f");
    if (nominal) {
      lg->AddEntry(nominal, "(SCI+CSM)/2 per bin", "l");
    }
    lg->Draw();
    keep.push_back(lg);
  }
  lb0::SpaceTitles(&c);
  for (int panel = 0; panel < 2; ++panel) {
    c.cd(panel + 1);
    DrawLabels(g.lumi, label, g.name);
  }
  c.SaveAs(png);
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(png(0, png.Length() - 4)) + ".pdf");   // the same plot as vector graphics
  for (auto* o : keep) {
    delete o;
  }
}

// both geometries on one plot (main band only), left valence, right glue
void PlotBoth(const std::vector<Geometry>& geos, const char* label, double p2p, bool drawNominal, const TString& png) {
  TCanvas c("c", "", 1600, 650);
  c.Divide(2, 1);
  std::vector<TObject*> keep;
  for (int panel = 0; panel < 2; ++panel) {
    c.cd(panel + 1);
    SetMargins();
    TGraph* sci = nullptr;
    TGraph* csm = nullptr;
    const bool glue = panel == 1;
    DrawFrame(glue, keep, sci, csm);
    // the new B0 (wider band) first, so that the old B0 band stays visible on top of it
    std::vector<TGraph*> fills(geos.size(), nullptr);
    for (int i = geos.size() - 1; i >= 0; --i) {
      TGraph* fillMC = nullptr;
      DrawBand(geos[i], glue, geos[i].name.Contains("new") ? 1 : 0, false, keep, fills[i], fillMC);
    }
    DrawCurves(sci, csm);
    TGraph* nominal = nullptr;
    if (drawNominal) {
      std::vector<const Geometry*> all;
      for (const auto& g : geos) {
        all.push_back(&g);
      }
      nominal = NominalLine(all, glue);
      nominal->Draw("L same");
      keep.push_back(nominal);
    }
    gPad->RedrawAxis();
    TLegend* lg = new TLegend(0.615, drawNominal ? 0.62 : 0.66, 0.95, 0.9);   // x1 0.62, text 0.034 until 2026-12-27
    lg->SetBorderSize(0);
    lg->SetFillStyle(0);
    lg->SetTextSize(0.033);
    lg->SetMargin(0.2);
    lg->SetHeader("DSE at #zeta = 5.2 GeV:");
    lg->AddEntry(sci, "DSE-SCI", "l");
    lg->AddEntry(csm, "DSE-CSM", "l");
    for (size_t i = 0; i < geos.size(); ++i) {
      lg->AddEntry(fills[i], TString::Format("%s: stat #oplus %g%%", geos[i].name.Data(), 100 * p2p), "f");
    }
    if (nominal) {
      lg->AddEntry(nominal, "(SCI+CSM)/2 per bin", "l");
    }
    lg->Draw();
    keep.push_back(lg);
  }
  lb0::SpaceTitles(&c);
  for (int panel = 0; panel < 2; ++panel) {
    c.cd(panel + 1);
    DrawLabels(geos[0].lumi, label, "old and new B0");
  }
  c.SaveAs(png);
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(png(0, png.Length() - 4)) + ".pdf");   // the same plot as vector graphics
  for (auto* o : keep) {
    delete o;
  }
}

// ===== Table =====
void WriteTable(const std::vector<Geometry>& geos, double p2p, double minMC, const TString& txt) {
  FILE* out = fopen(txt.Data(), "w");
  for (const auto& g : geos) {
    for (FILE* f : {stdout, out}) {
      fprintf(f, "# %s: %g fb^-1, simulation %.3f pb^-1; band = (SCI + CSM)/2 x (1 +- sqrt(1/S + %g^2)); "
                 "with MC: + 1/S_MC; * = not drawn (S_MC < %g); glue = x g (10 x)^2\n", g.name.Data(), g.lumi, g.lumiMC, p2p, minMC);
      fprintf(f, "#  x_K bin      x_c     S_MC   S_exp    | stat%%   MC%%   | band%%  +MC%%  | central  low     high   | glue: central low  high\n");
      for (const auto& b : g.bins) {
        fprintf(f, "%c %5.3f-%5.3f  %6.4f  %5.0f  %8.4g | %6.2f %6.2f | %6.2f %6.2f | %6.4f  %6.4f  %6.4f | %6.4f %6.4f %6.4f\n",
                b.drawn ? ' ' : '*', b.xLow, b.xHigh, b.xc, b.sMC, b.sExp, 100 * b.relStat, 100 * b.relMC, 100 * b.relMain,
                100 * b.relWithMC, b.central, b.central * (1 - b.relMain), b.central * (1 + b.relMain),
                b.centralG, b.centralG * (1 - b.relMain), b.centralG * (1 + b.relMain));
      }
    }
  }
  fclose(out);
}

}  // namespace

void kaon_pdf_band(const char* oldTxt, const char* newTxt, const char* outbase, const char* label = "",
                   double p2p = 0.025, double minMC = 3, bool drawNominal = false)
{
  gStyle->SetOptStat(0);

  // ===== Read the printouts =====
  std::vector<Geometry> geos;
  const char* files[2] = {oldTxt, newTxt};
  const char* names[2] = {"old B0", "new B0"};
  for (int i = 0; i < 2; ++i) {
    if (!files[i] || !*files[i]) {
      continue;
    }
    Geometry g;
    g.name = names[i];
    if (!ReadPrintout(files[i], g)) {
      continue;
    }
    ComputeBand(g, p2p, minMC);
    geos.push_back(g);
  }
  if (geos.empty()) {
    printf("kaon_pdf_band: nothing to draw\n");
    return;
  }

  // ===== Outputs =====
  WriteTable(geos, p2p, minMC, TString(outbase) + ".txt");
  for (size_t i = 0; i < geos.size(); ++i) {
    const int colorIndex = geos[i].name.Contains("new") ? 1 : 0;
    const TString tag = geos[i].name.Contains("new") ? "new" : "old";
    PlotGeometry(geos[i], colorIndex, label, p2p, drawNominal, TString(outbase) + "_" + tag + ".png");
  }
  if (geos.size() == 2) {
    PlotBoth(geos, label, p2p, drawNominal, TString(outbase) + "_both.png");
  }
}
