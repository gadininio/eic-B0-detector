// q2_eacc.C
//
// Q2 distribution of ep events at 9x130 with geometric cuts on the true scattered electron that follow the ePIC
// detector (study of 2026-12-31, results/19), made in two steps.
//
//   fill: reads the generator-level trees of scripts/gen/pythia8_dis_q2.cc (photoproduction for Q2 < 1 GeV^2, NC DIS
//     for Q2 >= 1 GeV^2; the mode of each file is in its "settings"), keeps W > wMin, weights every event with
//     sigma / nGenerated of its kind (pb), fills the histograms below and saves them to <output>.root; prints the cross
//     section per Q2 range for all events and for the two electron cuts, and the two kinds at the join Q2 = 1.
//   plot: from <output>.root, <output>.png / .pdf, six panels:
//     (a) dsigma/dQ2 [pb/GeV^2]: all events, |eta_e| < 3.5, -3.5 < eta_e < 1.3
//     (b) the accepted fraction of the two cuts against Q2
//     (c) the accepted fraction of |eta_e| < 3.5 against Q2 in ranges of y
//     (d) eta_e against Q2 (cross section per bin), with the eta edges of the ePIC detectors
//     (e) x against Q2 and (f) y against Q2 (cross section per bin), with the lines of constant eta_e = -3.5 and 1.3
//         (and y = 1, W = wMin)
//
// Electron cuts (from the ePIC compact files of epic ec774d8, front faces; definitions.xml, ecal/bic/bic.xml):
//   A: |eta_e| < 3.5: the tracker (silicon disks to about -3.8) with an ECal behind it (EcalEndcapN -3.66 to -1.75,
//      barrel ECal -1.86 to +1.50, EcalEndcapP from +1.26)
//   B: -3.5 < eta_e < 1.3: only the backward and barrel ECal (the electron regions used for the electron finding)
// Photoproduction (Pythia's photon flux) treats the photon as real: its cross section does not fall with Q2 and is too
// large near Q2 ~ 1 GeV^2. suppressM02 > 0 multiplies the photoproduction weights by (1 + Q2/m0^2)^(-suppressPower)
// (a vector-meson-dominance-like fall-off; off by default); the accepted fractions do not depend on it.
// The DIS sample lacks y > 1 - 0.25 GeV^2 / Q2 (pTHatMinDiverge = 0.5 GeV, Pythia's lowest): at Q2 = 1-3 GeV^2 the high-y
// electrons at eta_e > -2 (the empty wedge in (d)); all of them would be inside |eta_e| < 3.5.
//
// Creates
//   fill: <output>.root (and the printout, on the screen)
//   plot: <output>.png, <output>.pdf
// Usage (from the repository top; normally run through scripts/make_results.sh, section 19):
//   root -l -b -q 'macros/dis/q2_eacc.C+("fill","<dis.root>,<photo1.root>,...","<output>")'
//   root -l -b -q 'macros/dis/q2_eacc.C+("plot","<output>.root","<output>")'
// Arguments
//   mode           "fill" or "plot"
//   input          fill: comma-separated trees of pythia8_dis_q2.cc or shell patterns (any mix of the two kinds);
//                  plot: the .root of fill
//   output         output name without extension
//   wMin           W cut [GeV] (photoproduction is generated with W > 5 GeV)
//   suppressM02    m0^2 [GeV^2] of the photoproduction fall-off with Q2; 0 = off
//   suppressPower  its power
#include "../common/LambdaB0.h"
#include "TCanvas.h"
#include "TChain.h"
#include "TEfficiency.h"
#include "TFile.h"
#include "TGraph.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TLine.h"
#include "TNamed.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TParameter.h"
#include "TStyle.h"
#include "TSystem.h"
#include "TTree.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace {

// ===== Settings =====
const double kEe = 9;                   // electron beam energy [GeV]
const double kEp = 130;                 // proton beam energy [GeV]
const double kS = 4 * kEe * kEp;        // s [GeV^2] (masses neglected)
const double kMp = 0.938272;            // proton mass [GeV]
const double kQ2Join = 1;               // photoproduction below, DIS above [GeV^2]
const double kEtaTracker = 3.5;         // cut A: |eta_e| < 3.5
const double kEtaBarrelForward = 1.3;   // cut B: -3.5 < eta_e < 1.3
const int kNSources = 2;                // 0 photoproduction, 1 DIS
const char* kSourceName[kNSources] = {"photo", "dis"};
const int kNCuts = 3;                   // 0 all, 1 cut A, 2 cut B
const char* kCutName[kNCuts] = {"all", "A", "B"};
const char* kCutLabel[kNCuts] = {"all events", "|#eta_{e}| < 3.5", "-3.5 < #eta_{e} < 1.3"};
const int kNY = 3;                      // y ranges of panel (c)
const double kYEdges[kNY + 1] = {0.01, 0.1, 0.5, 0.95};
// Q2 ranges of the printout [GeV^2]
const std::vector<double> kQ2Table = {0.05, 0.1, 0.2, 0.3, 0.5, 1, 2, 10, 100, 1000, 5000};

// Q2 binning: 12 bins per decade from 10^-1.5 to 10^4, so that Q2 = 1 is a bin edge
const int kNQ2 = 66;
const double kLogQ2Min = -1.5;
const double kLogQ2Max = 4;

// ===== Helpers =====
// n + 1 edges equally spaced in log10 from 10^lo to 10^hi
std::vector<double> LogEdges(int n, double lo, double hi)
{
  std::vector<double> edges(n + 1);
  for (int i = 0; i <= n; ++i) {
    edges[i] = std::pow(10, lo + (hi - lo) * i / n);
  }
  return edges;
}

// Comma-separated file names or shell patterns -> the files (patterns expanded with ls)
std::vector<TString> ExpandList(const char* list)
{
  std::vector<TString> out;
  for (auto* o : *TString(list).Tokenize(",")) {
    const TString item = ((TObjString*)o)->GetString();
    if (!item.Contains("*") && !item.Contains("?")) {
      out.push_back(item);
      continue;
    }
    const TString found = gSystem->GetFromPipe(Form("ls %s 2>/dev/null", item.Data()));
    for (auto* f : *found.Tokenize("\n")) {
      out.push_back(((TObjString*)f)->GetString());
    }
  }
  return out;
}

// Which electron cuts an electron at eta passes (index 0 = all events, always true)
std::vector<bool> PassCuts(double eta)
{
  const bool a = std::fabs(eta) < kEtaTracker;
  const bool b = eta > -kEtaTracker && eta < kEtaBarrelForward;
  return {true, a, b};
}

// Electron of energy E' at angle theta to +z: Q2 and y (head-on beams, masses neglected)
void ElectronKinematics(double ePrime, double theta, double& q2, double& y)
{
  q2 = 2 * kEe * ePrime * (1 + std::cos(theta));
  y = 1 - ePrime * (1 - std::cos(theta)) / (2 * kEe);
}

// Line of constant electron eta: (Q2, x) if xAxis, else (Q2, y), for E' from 0.01 GeV up to where y = 0
TGraph* EtaLine(double eta, bool xAxis)
{
  const double theta = 2 * std::atan(std::exp(-eta));
  const double ePrimeMax = 2 * kEe / (1 - std::cos(theta));
  TGraph* g = new TGraph();
  const int nPoints = 400;
  for (int i = 0; i < nPoints; ++i) {
    // log spacing in E' up to just below the y = 0 limit
    const double ePrime = 0.01 * std::pow(ePrimeMax * 0.9999 / 0.01, double(i) / (nPoints - 1));
    double q2 = 0;
    double y = 0;
    ElectronKinematics(ePrime, theta, q2, y);
    if (y <= 0 || y > 1) {
      continue;
    }
    g->SetPoint(g->GetN(), q2, xAxis ? q2 / (kS * y) : y);
  }
  return g;
}

// ===== Fill =====
void Fill(const char* input, const char* output, double wMin, double suppressM02, double suppressPower)
{
  // --- 1. Files: kind, cross section and number of generated events of each
  std::vector<TString> files[kNSources];
  double sigmaTimesN[kNSources] = {0, 0};
  double nGenerated[kNSources] = {0, 0};
  for (const TString& name : ExpandList(input)) {
    TFile f(name);
    const TString settings = ((TNamed*)f.Get("settings"))->GetTitle();
    const int source = settings.Contains("mode=photo") ? 0 : 1;
    const double sigma = ((TParameter<double>*)f.Get("sigma_pb"))->GetVal();
    const double n = ((TParameter<double>*)f.Get("nGenerated"))->GetVal();
    files[source].push_back(name);
    sigmaTimesN[source] += sigma * n;
    nGenerated[source] += n;
    printf("%-6s %s: sigma %.6g pb, %.0f generated (%s)\n", kSourceName[source], name.Data(), sigma, n,
           settings.Data());
  }
  // weight per event (pb): the cross section (average of the files, weighted by their events) / all generated events
  double weight[kNSources];
  for (int s = 0; s < kNSources; ++s) {
    const double sigma = nGenerated[s] > 0 ? sigmaTimesN[s] / nGenerated[s] : 0;
    weight[s] = nGenerated[s] > 0 ? sigma / nGenerated[s] : 0;
    printf("%-6s: %zu files, sigma %.6g pb (all generated, before Q2keep), %.0f generated, %.6g pb/event\n",
           kSourceName[s], files[s].size(), sigma, nGenerated[s], weight[s]);
  }

  // --- 2. Histograms
  const std::vector<double> q2Edges = LogEdges(kNQ2, kLogQ2Min, kLogQ2Max);
  const std::vector<double> xEdges = LogEdges(70, -6, 0);
  const std::vector<double> yEdges = LogEdges(45, -3, 0);
  TH1D* hQ2[kNSources][kNCuts];
  TH1D* nQ2[kNCuts];
  for (int c = 0; c < kNCuts; ++c) {
    for (int s = 0; s < kNSources; ++s) {
      hQ2[s][c] = new TH1D(Form("hQ2_%s_%s", kSourceName[s], kCutName[c]),
                           Form("%s;Q^{2} [GeV^{2}];#sigma per bin [pb]", kCutLabel[c]), kNQ2, q2Edges.data());
      hQ2[s][c]->Sumw2();
    }
    nQ2[c] = new TH1D(Form("nQ2_%s", kCutName[c]), Form("%s;Q^{2} [GeV^{2}];events", kCutLabel[c]), kNQ2,
                      q2Edges.data());
  }
  TH1D* nQ2y[kNY][2];
  for (int j = 0; j < kNY; ++j) {
    nQ2y[j][0] = new TH1D(Form("nQ2y%d_all", j), ";Q^{2} [GeV^{2}];events", kNQ2, q2Edges.data());
    nQ2y[j][1] = new TH1D(Form("nQ2y%d_A", j), ";Q^{2} [GeV^{2}];events", kNQ2, q2Edges.data());
  }
  TH2D hEtaQ2("hEtaQ2", ";Q^{2} [GeV^{2}];#eta_{e}", kNQ2, q2Edges.data(), 110, -7, 4);
  TH2D hXQ2("hXQ2", ";Q^{2} [GeV^{2}];x", kNQ2, q2Edges.data(), 70, xEdges.data());
  TH2D hYQ2("hYQ2", ";Q^{2} [GeV^{2}];y", kNQ2, q2Edges.data(), 45, yEdges.data());

  // printout accumulators: cross section per Q2 range and cut
  const int nTable = kQ2Table.size() - 1;
  std::vector<std::vector<double>> table(nTable, std::vector<double>(kNCuts, 0));
  long nRead[kNSources] = {0, 0};
  long nUsed[kNSources] = {0, 0};

  // --- 3. Events
  for (int s = 0; s < kNSources; ++s) {
    TChain chain("dis");
    for (const TString& name : files[s]) {
      chain.Add(name);
    }
    float q2 = 0;
    float x = 0;
    float y = 0;
    float w2 = 0;
    float eta = 0;
    chain.SetBranchAddress("Q2", &q2);
    chain.SetBranchAddress("x", &x);
    chain.SetBranchAddress("y", &y);
    chain.SetBranchAddress("W2", &w2);
    chain.SetBranchAddress("etaE", &eta);
    const long n = chain.GetEntries();
    for (long i = 0; i < n; ++i) {
      chain.GetEntry(i);
      ++nRead[s];
      // each kind on its side of the join, W cut
      const bool sideOk = s == 0 ? q2 < kQ2Join : q2 >= kQ2Join;
      if (!sideOk || w2 < wMin * wMin) {
        continue;
      }
      ++nUsed[s];
      double w = weight[s];
      if (s == 0 && suppressM02 > 0) {
        w *= std::pow(1 + q2 / suppressM02, -suppressPower);
      }
      const std::vector<bool> pass = PassCuts(eta);
      for (int c = 0; c < kNCuts; ++c) {
        if (!pass[c]) {
          continue;
        }
        hQ2[s][c]->Fill(q2, w);
        nQ2[c]->Fill(q2);
      }
      for (int j = 0; j < kNY; ++j) {
        if (y < kYEdges[j] || y >= kYEdges[j + 1]) {
          continue;
        }
        nQ2y[j][0]->Fill(q2);
        if (pass[1]) {
          nQ2y[j][1]->Fill(q2);
        }
      }
      hEtaQ2.Fill(q2, eta, w);
      hXQ2.Fill(q2, x, w);
      hYQ2.Fill(q2, y, w);
      for (int t = 0; t < nTable; ++t) {
        if (q2 < kQ2Table[t] || q2 >= kQ2Table[t + 1]) {
          continue;
        }
        for (int c = 0; c < kNCuts; ++c) {
          if (pass[c]) {
            table[t][c] += w;
          }
        }
      }
    }
    printf("%-6s: %ld events read, %ld used (its Q2 side of the join, W > %g GeV)\n", kSourceName[s], nRead[s], nUsed[s],
           wMin);
  }

  // --- 4. Printout: cross section per Q2 range
  printf("\nCross section per Q2 range (W > %g GeV; photoproduction below Q2 = 1, DIS above%s)\n", wMin,
         suppressM02 > 0 ? Form("; photoproduction x (1 + Q2/%g)^-%g", suppressM02, suppressPower) : "");
  printf("%-16s %13s %13s %8s %13s %8s\n", "Q2 [GeV^2]", "all [pb]", "|eta|<3.5", "frac", "-3.5<eta<1.3", "frac");
  for (int t = 0; t < nTable; ++t) {
    const double all = table[t][0];
    printf("%6.2f - %-7.6g %13.5g %13.5g %8.4f %13.5g %8.4f\n", kQ2Table[t], kQ2Table[t + 1], all, table[t][1],
           all > 0 ? table[t][1] / all : 0, table[t][2], all > 0 ? table[t][2] / all : 0);
  }
  // the join: dsigma/dQ2 in the bins just below and above Q2 = 1
  const int binBelow = hQ2[0][0]->FindBin(0.99);
  const int binAbove = hQ2[1][0]->FindBin(1.01);
  const double below = hQ2[0][0]->GetBinContent(binBelow) / hQ2[0][0]->GetBinWidth(binBelow);
  const double above = hQ2[1][0]->GetBinContent(binAbove) / hQ2[1][0]->GetBinWidth(binAbove);
  printf("\nJoin at Q2 = 1: dsigma/dQ2 photoproduction (%.3f-%.3f) %.4g pb/GeV^2, DIS (%.3f-%.3f) %.4g pb/GeV^2, "
         "ratio photo/DIS %.2f\n", hQ2[0][0]->GetBinLowEdge(binBelow), hQ2[0][0]->GetXaxis()->GetBinUpEdge(binBelow),
         below, hQ2[1][0]->GetBinLowEdge(binAbove), hQ2[1][0]->GetXaxis()->GetBinUpEdge(binAbove), above,
         above > 0 ? below / above : 0);

  // --- 5. Save
  TFile file(TString(output) + ".root", "RECREATE");
  for (int c = 0; c < kNCuts; ++c) {
    for (int s = 0; s < kNSources; ++s) {
      hQ2[s][c]->Write();
    }
    nQ2[c]->Write();
  }
  for (int j = 0; j < kNY; ++j) {
    nQ2y[j][0]->Write();
    nQ2y[j][1]->Write();
  }
  hEtaQ2.Write();
  hXQ2.Write();
  hYQ2.Write();
  TParameter<double>("wMin", wMin).Write();
  TParameter<double>("suppressM02", suppressM02).Write();
  TParameter<double>("suppressPower", suppressPower).Write();
  file.Close();
}

// ===== Plot =====
// dsigma/dQ2 [pb/GeV^2] of both kinds and one cut (bin contents / widths), as one histogram
TH1D* Density(TFile& f, int cut)
{
  TH1D* h = (TH1D*)f.Get(Form("hQ2_photo_%s", kCutName[cut]))->Clone(Form("density_%s", kCutName[cut]));
  h->Add((TH1D*)f.Get(Form("hQ2_dis_%s", kCutName[cut])));
  h->Scale(1, "width");
  h->GetYaxis()->SetTitle("d#sigma/dQ^{2} [pb/GeV^{2}]");
  return h;
}

// Accepted fraction pass / all (unweighted events: all events of a Q2 bin come from one kind with one weight, unless
// the photoproduction fall-off is on, where the fraction is that of the events)
TEfficiency* Fraction(TH1D* pass, TH1D* all, int color, int marker)
{
  TEfficiency* e = new TEfficiency(*pass, *all);
  e->SetStatisticOption(TEfficiency::kFCP);
  lb0::Style(*e, color, marker);
  e->SetMarkerSize(0.8);
  return e;
}

// Empty frame for log-x panels over the plotted Q2 range
void Frame(const char* title, double yMin, double yMax, bool logY)
{
  // DrawFrame draws the title too (an "axis" draw does not); log scales first
  gPad->SetLogx();
  if (logY) {
    gPad->SetLogy();
  }
  gPad->DrawFrame(0.05, yMin, 1e4, yMax, title);
}

// Vertical dashed line at the join Q2 = 1 with the two kinds named
void JoinLine(double yLow, double yHigh, bool label)
{
  TLine* l = new TLine(kQ2Join, yLow, kQ2Join, yHigh);
  l->SetLineStyle(2);
  l->SetLineColor(kGray + 2);
  l->Draw();
  if (!label) {
    return;
  }
  TLatex t;
  t.SetTextSize(0.035);
  t.SetTextColor(kGray + 2);
  t.SetNDC();
  t.DrawLatex(0.15, 0.40, "#gammap (Pythia,");
  t.DrawLatex(0.15, 0.35, "real #gamma: too high");
  t.DrawLatex(0.15, 0.30, "near Q^{2} = 1)");
  t.DrawLatex(0.40, 0.35, "DIS (Pythia)");
}

// Draws a 2D cross-section map (log z) over the plotted Q2 range
void Map(TFile& f, const char* name, const char* title, bool logY)
{
  TH2D* h = (TH2D*)f.Get(name);
  h->SetTitle(title);
  h->SetStats(0);
  h->GetXaxis()->SetRangeUser(0.05, 1e4);
  h->GetZaxis()->SetTitle("#sigma per bin [pb]");
  h->GetZaxis()->SetTitleOffset(1.3);
  h->Draw("colz");
  gPad->SetLogx();
  gPad->SetLogz();
  if (logY) {
    gPad->SetLogy();
  }
  gPad->SetRightMargin(0.17);
}

// Lines of constant eta_e (-3.5 solid, 1.3 dashed) in the (Q2, x) or (Q2, y) plane
void EtaLines(bool xAxis, TLegend* leg)
{
  TGraph* back = EtaLine(-kEtaTracker, xAxis);
  TGraph* forward = EtaLine(kEtaBarrelForward, xAxis);
  back->SetLineColor(kRed + 1);
  back->SetLineWidth(3);
  forward->SetLineColor(kMagenta + 1);
  forward->SetLineWidth(3);
  forward->SetLineStyle(2);
  back->Draw("L same");
  forward->Draw("L same");
  if (leg) {
    leg->AddEntry(back, "#eta_{e} = -3.5", "l");
    leg->AddEntry(forward, "#eta_{e} = 1.3", "l");
  }
}

void Plot(const char* input, const char* output)
{
  TFile f(input);
  const double wMin = ((TParameter<double>*)f.Get("wMin"))->GetVal();
  const double suppressM02 = ((TParameter<double>*)f.Get("suppressM02"))->GetVal();
  gStyle->SetOptStat(0);
  gStyle->SetOptTitle(1);
  gStyle->SetTitleFontSize(0.05);
  gStyle->SetPalette(kBird);
  TCanvas canvas("cQ2", "", 1800, 1100);
  canvas.Divide(3, 2);
  const char* norm = suppressM02 > 0 ? Form(", #gammap #times (1+Q^{2}/%g)^{-n}", suppressM02) : "";
  const int colors[kNCuts] = {kBlack, kRed + 1, kBlue + 1};
  const int markers[kNCuts] = {20, 21, 24};

  // --- (a) dsigma/dQ2
  canvas.cd(1);
  TH1D* density[kNCuts];
  double yMax = 0;
  double yMin = 1e30;
  for (int c = 0; c < kNCuts; ++c) {
    density[c] = Density(f, c);
    yMax = std::max(yMax, density[c]->GetMaximum());
    for (int b = 1; b <= density[c]->GetNbinsX(); ++b) {
      if (density[c]->GetBinContent(b) > 0) {
        yMin = std::min(yMin, density[c]->GetBinContent(b));
      }
    }
  }
  Frame(Form("(a) ep 9#times130, W > %g GeV%s;Q^{2} [GeV^{2}];d#sigma/dQ^{2} [pb/GeV^{2}]", wMin, norm), yMin * 0.3,
        yMax * 5, true);
  TLegend* legA = new TLegend(0.55, 0.68, 0.88, 0.88);
  for (int c = 0; c < kNCuts; ++c) {
    density[c]->SetLineColor(colors[c]);
    density[c]->SetMarkerColor(colors[c]);
    density[c]->SetMarkerStyle(markers[c]);
    density[c]->SetMarkerSize(0.7);
    density[c]->Draw("E1 same");
    legA->AddEntry(density[c], kCutLabel[c], "lp");
  }
  JoinLine(yMin * 0.3, yMax * 5, true);
  legA->Draw();

  // --- (b) accepted fraction
  canvas.cd(2);
  Frame("(b) accepted fraction;Q^{2} [GeV^{2}];accepted fraction", 0, 1.1, false);
  TH1D* nAll = (TH1D*)f.Get("nQ2_all");
  TLegend* legB = new TLegend(0.5, 0.2, 0.88, 0.35);
  for (int c = 1; c < kNCuts; ++c) {
    TEfficiency* e = Fraction((TH1D*)f.Get(Form("nQ2_%s", kCutName[c])), nAll, colors[c], markers[c]);
    e->Draw("P same");
    legB->AddEntry(e, kCutLabel[c], "p");
  }
  JoinLine(0, 1.1, false);
  legB->Draw();

  // --- (c) accepted fraction of cut A in y ranges
  canvas.cd(3);
  Frame("(c) |#eta_{e}| < 3.5, by y;Q^{2} [GeV^{2}];accepted fraction", 0, 1.1, false);
  const int yColors[kNY] = {kGreen + 2, kOrange + 7, kViolet + 1};
  TLegend* legC = new TLegend(0.5, 0.2, 0.88, 0.38);
  for (int j = 0; j < kNY; ++j) {
    TEfficiency* e = Fraction((TH1D*)f.Get(Form("nQ2y%d_A", j)), (TH1D*)f.Get(Form("nQ2y%d_all", j)), yColors[j],
                              20 + j);
    e->Draw("P same");
    legC->AddEntry(e, Form("%g < y < %g", kYEdges[j], kYEdges[j + 1]), "p");
  }
  JoinLine(0, 1.1, false);
  legC->Draw();

  // --- (d) eta_e against Q2, with the detector edges
  canvas.cd(4);
  Map(f, "hEtaQ2", "(d) scattered electron #eta_{e}", false);
  struct Edge {
    double eta;
    int color;
    int style;
    const char* label;
  };
  const std::vector<Edge> edges = {{-3.5, kRed + 1, 1, "tracker |#eta| = 3.5"},
                                   {3.5, kRed + 1, 1, ""},
                                   {-3.66, kGray + 2, 2, "EcalEndcapN -3.66 / -1.75"},
                                   {-1.75, kGray + 2, 2, ""},
                                   {1.3, kMagenta + 1, 2, "#eta_{e} = 1.3"}};
  TLegend* legD = new TLegend(0.14, 0.76, 0.62, 0.89);
  legD->SetFillStyle(1001);
  for (const Edge& e : edges) {
    TLine* l = new TLine(0.05, e.eta, 1e4, e.eta);
    l->SetLineColor(e.color);
    l->SetLineStyle(e.style);
    l->SetLineWidth(2);
    l->Draw();
    if (e.label[0]) {
      legD->AddEntry(l, e.label, "l");
    }
  }
  legD->Draw();

  // --- (e) x against Q2, (f) y against Q2, with lines of constant eta_e
  canvas.cd(5);
  Map(f, "hXQ2", "(e) x vs Q^{2}", true);
  TLegend* legE = new TLegend(0.14, 0.74, 0.5, 0.89);
  legE->SetFillStyle(1001);
  EtaLines(true, legE);
  // y = 1 and W = wMin
  TGraph* yOne = new TGraph();
  TGraph* wLine = new TGraph();
  for (int i = 0; i <= 200; ++i) {
    const double q2 = std::pow(10, -1.3 + 5.3 * i / 200.);
    yOne->SetPoint(i, q2, q2 / kS);
    wLine->SetPoint(i, q2, q2 / (q2 + wMin * wMin - kMp * kMp));
  }
  yOne->SetLineStyle(3);
  yOne->SetLineWidth(2);
  wLine->SetLineStyle(7);
  wLine->SetLineWidth(2);
  wLine->SetLineColor(kGray + 2);
  yOne->Draw("L same");
  wLine->Draw("L same");
  legE->AddEntry(yOne, "y = 1", "l");
  legE->AddEntry(wLine, Form("W = %g GeV", wMin), "l");
  legE->Draw();
  canvas.cd(6);
  Map(f, "hYQ2", "(f) y vs Q^{2}", true);
  TLegend* legF = new TLegend(0.6, 0.18, 0.82, 0.32);
  legF->SetFillStyle(1001);
  EtaLines(false, legF);
  legF->Draw();

  lb0::SpaceTitles(&canvas);
  canvas.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  canvas.SaveAs(TString(output) + ".pdf");
}

}  // namespace

// ===== Main =====
void q2_eacc(const char* mode, const char* input, const char* output, double wMin = 5, double suppressM02 = 0,
             double suppressPower = 2)
{
  if (TString(mode) == "fill") {
    Fill(input, output, wMin, suppressM02, suppressPower);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be fill or plot\n");
  }
}
