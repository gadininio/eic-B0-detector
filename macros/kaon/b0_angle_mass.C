// b0_angle_mass.C
//
// Two plots comparing the old and new B0 for the Sullivan sample, made in two steps.
//
//   fill: for one geometry, fill histograms and save them to <output>.root:
//     - the angle of the true Lambda -> p pi- (true x_L > xLMin) to the proton beam (beam frame), for all such Lambdas and
//       for those with both daughters accepted (own simulated hits in >= 3 B0 layers);
//     - M(p pi-) of the truth-matched signal pairs (hit seeding; forward pair within 30 mrad, p(+)/p(-) > minRatio,
//       x_L(pair) > xLMin), as in lambda_dis.C.
//   plot: from the two files (old, new), <output>_angle.png: the Lambda angle distribution (of the generated events,
//     i.e. after the generator filter, 5-21 mrad in all Sullivan productions) with the old and new acceptance
//     vs angle overlaid (acceptance on the left axis, the distribution on the right axis), and <output>_mass.png: the two
//     mass peaks normalized to unit area, each with a Gaussian fit within +-15 MeV of the Lambda mass and its sigma.
//
// Creates
//   fill: <output>.root (and a one-line printout, on the screen)
//   plot: <output>_angle.png, <output>_angle.pdf, <output>_mass.png, <output>_mass.pdf (and the printout of the two
//         Gaussian fits, on the screen)
// Usage (from the repository top; normally run through scripts/make_results.sh, section 13):
//   root -l -b -q 'macros/kaon/b0_angle_mass.C+("fill","<files>","<out_old>","old B0")'
//   root -l -b -q 'macros/kaon/b0_angle_mass.C+("fill","<files>","<out_new>","new B0")'
//   root -l -b -q 'macros/kaon/b0_angle_mass.C+("plot","<out_old>.root,<out_new>.root","<outbase>","<title>")'
// Arguments
//   mode       "fill" or "plot"
//   input      fill: comma-separated EICrecon output files or patterns; plot: the two .root files of fill (old, new)
//   output     fill: output name without .root; plot: output name without _angle / _mass and extension
//   label      fill: the geometry label stored in the file ("old B0", "new B0"); plot: the title of the plots
//   xLMin      x_L cut (true for the angle plot, reconstructed pair for the mass plot)
//   minRatio   p(+)/p(-) cut of the pair
//   Ep         proton beam momentum [GeV]
#include "../common/LambdaB0.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TF1.h"
#include "TFile.h"
#include "TNamed.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TGaxis.h"
#include "TGraphAsymmErrors.h"
#include "TLine.h"
#include "TLorentzVector.h"
#include <cstdio>

namespace {

const double kForwardMrad = 30;   // forward (B0) tracks: beam-frame angle below this

// ===== Fill =====
void Fill(const char* input, const char* output, const char* label, double xLMin, double minRatio, double Ep) {
  TChain* chain = new TChain("events");
  for (auto* o : *TString(input).Tokenize(",")) {
    chain->Add(((TObjString*)o)->GetString());
  }
  TTreeReader r(chain);
  lb0::MCEvent ev(r);
  lb0::RecoEvent reco(r, lb0::Seeding("hit"));

  TH1D hAngle("hAngle", ";#Lambda angle to the proton beam [mrad];#Lambda #rightarrow p#pi^{-}", 40, 4, 14);
  TH1D hAngleAccepted("hAngleAccepted", ";#Lambda angle to the proton beam [mrad];both daughters accepted", 40, 4, 14);
  TH1D hMass("hMass", ";M(p#pi^{-}) [GeV];pairs / 2 MeV", 55, 1.06, 1.17);
  long nEvents = 0;

  while (r.Next()) {
    ++nEvents;
    // --- 1. True Lambdas: angle, and acceptance
    for (auto& L : ev.Lambdas()) {
      if (L.fate != lb0::MCEvent::kPPi) {
        continue;
      }
      const TVector3 pBeamFrame = lb0::BeamFrame(ev.P(L.idx));
      if (pBeamFrame.Z() / Ep < xLMin) {
        continue;
      }
      const double thetaMrad = pBeamFrame.Theta() * 1000;
      hAngle.Fill(thetaMrad);
      const bool accepted = ev.SimLayers(L.p) >= lb0::kMinLayers && ev.SimLayers(L.pi) >= lb0::kMinLayers;
      if (accepted) {
        hAngleAccepted.Fill(thetaMrad);
      }
    }
    // --- 2. Mass of the truth-matched signal pairs (hit seeding)
    std::vector<int> mc = reco.BestMC();
    std::vector<int> forward;
    for (int k = 0; k < reco.N(); ++k) {
      if (lb0::BeamFrame(reco.P(k)).Theta() * 1000 < kForwardMrad) {
        forward.push_back(k);
      }
    }
    for (int a : forward) {
      for (int b : forward) {
        if (!(reco.q[a] > 0 && reco.q[b] < 0)) {
          continue;
        }
        TLorentzVector proton;
        TLorentzVector pion;
        proton.SetVectM(reco.P(a), lb0::kMassProton);
        pion.SetVectM(reco.P(b), lb0::kMassPion);
        if (proton.P() / pion.P() <= minRatio) {
          continue;
        }
        if (lb0::BeamFrame(proton.Vect() + pion.Vect()).Z() / Ep < xLMin) {
          continue;
        }
        const int lambdaOfP = ev.LambdaOf(mc[a], 2212);
        const int lambdaOfPi = ev.LambdaOf(mc[b], -211);
        if (lambdaOfP >= 0 && lambdaOfP == lambdaOfPi) {
          hMass.Fill((proton + pion).M());
        }
      }
    }
  }

  TFile file(TString(output) + ".root", "RECREATE");
  hAngle.Write();
  hAngleAccepted.Write();
  hMass.Write();
  TNamed("label", label).Write();
  file.Close();
  printf("%s: %ld events; true Lambda -> p pi- with x_L > %.2g: %.0f (5.5-20 mrad: %.0f), both daughters accepted %.0f; "
         "truth-matched signal pairs %.0f -> %s.root\n",
         label, nEvents, xLMin, hAngle.GetEntries(), hAngle.Integral(hAngle.FindBin(5.5 + 1e-6), hAngle.FindBin(20 - 1e-6)),
         hAngleAccepted.GetEntries(), hMass.GetEntries(), output);
}

// ===== Plot =====
void Plot(const char* input, const char* output, const char* title) {
  TObjArray* names = TString(input).Tokenize(",");
  if (names->GetEntriesFast() != 2) {
    printf("plot needs two files (old, new)\n");
    return;
  }
  TFile* files[2];
  TString labels[2];
  TH1D* angle[2];
  TH1D* accepted[2];
  TH1D* mass[2];
  for (int i = 0; i < 2; ++i) {
    files[i] = TFile::Open(((TObjString*)names->At(i))->GetString());
    labels[i] = files[i]->Get<TNamed>("label")->GetTitle();
    angle[i] = files[i]->Get<TH1D>("hAngle");
    accepted[i] = files[i]->Get<TH1D>("hAngleAccepted");
    mass[i] = files[i]->Get<TH1D>("hMass");
  }
  gStyle->SetOptStat(0);
  const int colour[2] = {kBlack, kRed + 1};
  const int marker[2] = {20, 24};

  // --- 1. Angle distribution and acceptance vs angle
  {
    TCanvas canvas("cAngle", "", 1100, 750);
    canvas.SetRightMargin(0.16);   // room for the right axis: 5-digit labels and its title (0.82 M sample)
    TH1D frame("frame", TString(title) + ";#Lambda angle to the proton beam [mrad];acceptance (both daughters in #geq 3 B0 layers)",
               40, 4, 14);
    frame.SetMinimum(0);
    frame.SetMaximum(1.05);
    frame.Draw();
    // the distribution (the same generated Lambdas in both files), scaled so that its maximum is at 1
    TH1D* distribution = (TH1D*)angle[0]->Clone("distribution");
    const double scale = 1. / distribution->GetMaximum();
    distribution->Scale(scale);
    distribution->SetFillColorAlpha(kAzure - 9, 0.6);
    distribution->SetLineColor(kAzure - 9);
    distribution->Draw("hist same");
    TGaxis* rightAxis = new TGaxis(14, 0, 14, 1.05, 0, 1.05 / scale, 510, "+L");
    rightAxis->SetTitle("#Lambda #rightarrow p#pi^{-} per 0.25 mrad (x_{L} > 0.6)");
    rightAxis->SetTitleOffset(1.65);
    rightAxis->SetLabelSize(0.035);
    rightAxis->SetTitleSize(0.035);
    rightAxis->SetLineColor(kAzure - 6);
    rightAxis->SetLabelColor(kAzure - 6);
    rightAxis->SetTitleColor(kAzure - 6);
    rightAxis->Draw();
    // the analysis region starts at 5.5 mrad
    TLine edge(5.5, 0, 5.5, 1.05);
    edge.SetLineStyle(2);
    edge.SetLineColor(kGray + 2);
    edge.Draw();
    TLegend legend(0.39, 0.14, 0.83, 0.36);   // inside the frame (right margin 0.16)
    legend.SetBorderSize(0);
    legend.SetFillStyle(0);
    // the simulated Lambdas: the generator filter (5-21 mrad, x_L > 0.55, head-on frame) shapes the distribution
    legend.AddEntry(distribution, "generated #Lambda angles, filter 5-21 mrad (right axis)", "f");
    legend.AddEntry(&edge, "analysis region starts at 5.5 mrad", "l");
    TGraphAsymmErrors* acceptance[2];
    for (int i = 0; i < 2; ++i) {
      acceptance[i] = new TGraphAsymmErrors();
      acceptance[i]->Divide(accepted[i], angle[i], "cl=0.683 b(1,1) mode");
      acceptance[i]->SetMarkerStyle(marker[i]);
      acceptance[i]->SetMarkerColor(colour[i]);
      acceptance[i]->SetLineColor(colour[i]);
      acceptance[i]->Draw("P same");
      // overall acceptance in the analysis region 5.5-20 mrad
      const int b1 = angle[i]->FindBin(5.5 + 1e-6);
      const int b2 = angle[i]->FindBin(20 - 1e-6);
      const double total = angle[i]->Integral(b1, b2);
      const double inAcceptance = accepted[i]->Integral(b1, b2);
      legend.AddEntry(acceptance[i], labels[i] + TString::Format(" acceptance (%.1f %% at 5.5-20 mrad)", 100 * inAcceptance / total), "p");
    }
    legend.Draw();
    lb0::SpaceTitles(&canvas);
    canvas.SaveAs(TString(output) + "_angle.png");
    gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
    canvas.SaveAs(TString(output) + "_angle.pdf");
  }

  // --- 2. Mass peaks, normalized, with Gaussian fits
  {
    TCanvas canvas("cMass", "", 1000, 750);
    TLegend legend(0.13, 0.66, 0.5, 0.88);
    legend.SetBorderSize(0);
    double maximum = 0;
    TF1* gaussian[2];
    for (int i = 0; i < 2; ++i) {
      const double entries = mass[i]->Integral();
      if (entries > 0) {
        mass[i]->Scale(1. / entries);
      }
      gaussian[i] = new TF1(TString::Format("gaus%d", i), "gaus", lb0::kMassLambda - 0.015, lb0::kMassLambda + 0.015);
      gaussian[i]->SetLineColor(colour[i]);
      gaussian[i]->SetLineWidth(2);
      mass[i]->Fit(gaussian[i], "QR0");
      maximum = std::max(maximum, mass[i]->GetMaximum());
      printf("%s: %.0f truth-matched signal pairs; Gaussian fit (+-15 MeV): mean %.4f +- %.4f GeV  sigma %.4f +- %.4f GeV\n",
             labels[i].Data(), entries, gaussian[i]->GetParameter(1), gaussian[i]->GetParError(1),
             gaussian[i]->GetParameter(2), gaussian[i]->GetParError(2));
    }
    for (int i = 0; i < 2; ++i) {
      mass[i]->SetTitle(TString(title) + ";M(p#pi^{-}) [GeV];fraction of pairs / 2 MeV");
      mass[i]->SetLineColor(colour[i]);
      mass[i]->SetMarkerColor(colour[i]);
      mass[i]->SetMarkerStyle(marker[i]);
      mass[i]->SetMaximum(1.25 * maximum);
      mass[i]->SetMinimum(0);
      mass[i]->Draw(i == 0 ? "E1" : "E1 same");
      gaussian[i]->Draw("same");
      legend.AddEntry(mass[i], labels[i] + TString::Format(": #sigma = %.1f #pm %.1f MeV", 1000 * gaussian[i]->GetParameter(2),
                                                         1000 * gaussian[i]->GetParError(2)), "lp");
    }
    legend.Draw();
    lb0::SpaceTitles(&canvas);
    canvas.SaveAs(TString(output) + "_mass.png");
    gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
    canvas.SaveAs(TString(output) + "_mass.pdf");
  }
}

}  // namespace

void b0_angle_mass(const char* mode, const char* input, const char* output, const char* label, double xLMin = 0.6,
                   double minRatio = 2.5, double Ep = 130)
{
  if (TString(mode) == "fill") {
    Fill(input, output, label, xLMin, minRatio, Ep);
  } else if (TString(mode) == "plot") {
    Plot(input, output, label);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
