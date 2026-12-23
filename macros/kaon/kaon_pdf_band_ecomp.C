// kaon_pdf_band_ecomp.C
//
// The projected band of kaon_pdf_band.C, comparing the two ways of finding the scattered electron: per B0 geometry
// (left: old B0, right: new B0) the band with the truth-matched electron track ("true e") and the band with the
// electron found without truth ("reco e", EICrecon electron ID: ECal cluster with 0.9 < E/p < 1.2), with the
// DSE-SCI and DSE-CSM curves. One figure for the valence x_K u_v^K and one for the glue x_K g^K (10 x_K)^2.
// Method, assumptions and bin selection as in kaon_pdf_band.C (whose functions this file uses); main band only
// (sqrt(1/S + p2p^2)), without the simulation-statistics variant.
//
// Creates: <outbase>_uv.png/.pdf, <outbase>_glue.png/.pdf and <outbase>.txt (the band per bin of the four inputs,
//   also printed).
// Usage (from the repository top; normally run through scripts/make_results.sh):
//   root -l -b -q 'macros/kaon/kaon_pdf_band_ecomp.C+("<old_truth.txt>","<old_reco.txt>","<new_truth.txt>",
//                  "<new_reco.txt>","<outbase>")'
// Arguments
//   oldTruth, oldReco   kaon_sensitivity.C printouts (pdf-band x_K bins) of the old B0, true and reco electron
//   newTruth, newReco   the same for the new B0
//   outbase             output name without extension
//   p2p                 point-to-point systematic (0.025)
//   minMC               smallest number of simulated signal events for a bin to be drawn (3)
//   drawNominal         also draw the band's centre line: (SCI + CSM)/2 at the drawn bin centres, joined linearly
//                       like the band edges (dotted; false)
#include "kaon_pdf_band.C"

namespace {

// band colours per geometry (old, new): true e darker on top, reco e lighter behind
const int kTrueColor[2] = {kBlue - 7, kOrange + 1};
const int kRecoColor[2] = {kBlue - 10, kOrange - 9};

// one band of a geometry with the given colour
TGraph* DrawEcompBand(const Geometry& g, bool glue, int color, double alpha, std::vector<TObject*>& keep) {
  TGraph* fill = BandPolygon(g, false, glue);
  fill->SetFillColorAlpha(color, alpha);
  fill->SetLineColor(color);
  fill->Draw("F same");
  keep.push_back(fill);
  return fill;
}

// the band's centre line: (SCI + CSM)/2 at the centres of the bins drawn for the true or the reco electron, in x_K order
TGraph* NominalLine(const Geometry& truth, const Geometry& reco, bool glue) {
  std::map<double, double> points;   // x_c -> central value
  for (const Geometry* g : {&truth, &reco}) {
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

// one figure (valence or glue): left old B0, right new B0, each with the reco-e and the true-e band
void PlotEcomp(const Geometry* truth[2], const Geometry* reco[2], bool glue, double p2p, bool drawNominal,
               const TString& png) {
  TCanvas c("c", "", 1600, 650);
  c.Divide(2, 1);
  std::vector<TObject*> keep;
  for (int panel = 0; panel < 2; ++panel) {
    c.cd(panel + 1);
    SetMargins();
    TGraph* sci = nullptr;
    TGraph* csm = nullptr;
    DrawFrame(glue, keep, sci, csm);
    TGraph* fillReco = DrawEcompBand(*reco[panel], glue, kRecoColor[panel], 0.9, keep);
    TGraph* fillTrue = DrawEcompBand(*truth[panel], glue, kTrueColor[panel], 0.75, keep);
    DrawCurves(sci, csm);
    TGraph* nominal = nullptr;
    if (drawNominal) {
      nominal = NominalLine(*truth[panel], *reco[panel], glue);
      nominal->Draw("L same");
      keep.push_back(nominal);
    }
    gPad->RedrawAxis();
    TLegend* lg = new TLegend(0.62, drawNominal ? 0.62 : 0.66, 0.95, 0.9);
    lg->SetBorderSize(0);
    lg->SetFillStyle(0);
    lg->SetTextSize(0.034);
    lg->SetHeader("DSE at #zeta = 5.2 GeV:");
    lg->AddEntry(sci, "DSE-SCI", "l");
    lg->AddEntry(csm, "DSE-CSM", "l");
    lg->AddEntry(fillTrue, TString::Format("true e^{-}: stat #oplus %g%%", 100 * p2p), "f");
    lg->AddEntry(fillReco, TString::Format("reco e^{-}: stat #oplus %g%%", 100 * p2p), "f");
    if (nominal) {
      lg->AddEntry(nominal, "(SCI+CSM)/2 per bin", "l");
    }
    lg->Draw();
    keep.push_back(lg);
  }
  lb0::SpaceTitles(&c);
  const char* geometryText[2] = {"old B0", "new B0"};
  for (int panel = 0; panel < 2; ++panel) {
    c.cd(panel + 1);
    DrawLabels(truth[panel]->lumi, "true vs reconstructed scattered e^{-}", geometryText[panel]);
  }
  c.SaveAs(png);
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(png(0, png.Length() - 4)) + ".pdf");   // the same plot as vector graphics
  for (auto* o : keep) {
    delete o;
  }
}

}  // namespace

void kaon_pdf_band_ecomp(const char* oldTruth, const char* oldReco, const char* newTruth, const char* newReco,
                         const char* outbase, double p2p = 0.025, double minMC = 3, bool drawNominal = false)
{
  gStyle->SetOptStat(0);

  // ===== Read the four printouts =====
  const char* files[4] = {oldTruth, oldReco, newTruth, newReco};
  const char* names[4] = {"old B0, true e", "old B0, reco e", "new B0, true e", "new B0, reco e"};
  std::vector<Geometry> geos(4);
  for (int i = 0; i < 4; ++i) {
    geos[i].name = names[i];
    if (!ReadPrintout(files[i], geos[i])) {
      printf("kaon_pdf_band_ecomp: cannot use %s\n", files[i]);
      return;
    }
    ComputeBand(geos[i], p2p, minMC);
  }

  // ===== Outputs =====
  WriteTable(geos, p2p, minMC, TString(outbase) + ".txt");
  const Geometry* truth[2] = {&geos[0], &geos[2]};
  const Geometry* reco[2] = {&geos[1], &geos[3]};
  PlotEcomp(truth, reco, false, p2p, drawNominal, TString(outbase) + "_uv.png");
  PlotEcomp(truth, reco, true, p2p, drawNominal, TString(outbase) + "_glue.png");
}
