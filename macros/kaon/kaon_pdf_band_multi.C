// kaon_pdf_band_multi.C
//
// Several projected bands of kaon_pdf_band.C overlaid, per B0 geometry (left: old B0, right: new B0), with the DSE-SCI
// and DSE-CSM curves: one figure for the valence x_K u_v^K and one for the glue x_K g^K (10 x_K)^2. Each band is a
// kaon_sensitivity.C printout with its own label, smallest number of simulated signal events per drawn bin (minMC) and
// colour; the bands are drawn in the order given (the first one behind), so the widest goes first. Used for
// (2026-12-24, user) the bins drawn with minMC 10 and with minMC 3 (same printout twice: the band is the same in the
// bins both draw, the minMC 3 band reaches further), and the ways of finding the scattered electron (true, reco, fixed
// reco with two E/p windows) on the same events. Method and assumptions as in kaon_pdf_band.C (whose functions this
// file uses); main band only (sqrt(1/S + p2p^2)), without the simulation-statistics variant.
//
// Creates: <outbase>_uv.png/.pdf, <outbase>_glue.png/.pdf and <outbase>.txt (per geometry and x_K bin, for each band:
//   simulated signal S_MC, expected signal S at the projected luminosity, band width; * = not drawn; also printed).
// Usage (from the repository top; normally run through scripts/make_results.sh, section 17):
//   root -l -b -q 'macros/kaon/kaon_pdf_band_multi.C+("<bands>","<outbase>","<title>")'
// Arguments
//   bands     the bands, separated by ";", each "label|minMC|colour|old.txt|new.txt": legend label (ROOT latex),
//             minMC, ROOT colour number, kaon_sensitivity.C printouts (pdf-band x_K bins) of the old and the new B0
//   outbase   output name without extension
//   title     extra line on the plots, e.g. "true scattered e^{-}: minMC 10 vs 3"
//   p2p       point-to-point systematic (0.025)
#include "kaon_pdf_band.C"
#include "TObjArray.h"
#include "TObjString.h"
#include <map>

namespace {

// one band: its label, minMC, colour and the two geometries read and computed
struct MultiBand {
  TString label;
  double minMC = 3;
  int color = kBlue;
  Geometry geo[2];   // old B0, new B0
};

// Parse "label|minMC|colour|old|new;..." and read the printouts; false if one cannot be used
bool ReadBands(const char* spec, double p2p, std::vector<MultiBand>& bands) {
  TObjArray* entries = TString(spec).Tokenize(";");
  bool ok = true;
  for (int i = 0; i < entries->GetEntries(); ++i) {
    const TString entry = ((TObjString*)entries->At(i))->GetString();
    TObjArray* fields = entry.Tokenize("|");
    if (fields->GetEntries() != 5) {
      printf("kaon_pdf_band_multi: need label|minMC|colour|old|new, got \"%s\"\n", entry.Data());
      ok = false;
      delete fields;
      continue;
    }
    MultiBand b;
    b.label = ((TObjString*)fields->At(0))->GetString();
    b.minMC = ((TObjString*)fields->At(1))->GetString().Atof();
    b.color = ((TObjString*)fields->At(2))->GetString().Atoi();
    const char* geometryName[2] = {"old B0", "new B0"};
    for (int k = 0; k < 2; ++k) {
      const TString file = ((TObjString*)fields->At(3 + k))->GetString();
      b.geo[k].name = geometryName[k];
      if (!ReadPrintout(file, b.geo[k])) {
        printf("kaon_pdf_band_multi: cannot use %s\n", file.Data());
        ok = false;
        continue;
      }
      ComputeBand(b.geo[k], p2p, b.minMC);
    }
    bands.push_back(b);
    delete fields;
  }
  delete entries;
  return ok && !bands.empty();
}

// Table: per geometry and x_K bin (all bins of any band), S_MC, S and band width of each band
void WriteMultiTable(const std::vector<MultiBand>& bands, double p2p, const TString& txt) {
  FILE* out = fopen(txt.Data(), "w");
  for (int k = 0; k < 2; ++k) {
    std::map<double, double> upper;   // lower edge -> upper edge, all bins of any band
    for (const auto& b : bands) {
      for (const auto& bin : b.geo[k].bins) {
        upper[bin.xLow] = bin.xHigh;
      }
    }
    for (FILE* f : {stdout, out}) {
      fprintf(f, "# %s: %g fb^-1, simulation %s; per band: S_MC, S_exp, band%% = sqrt(1/S + %g^2); "
                 "* = not drawn (S_MC < minMC); - = no simulated signal\n",
              bands[0].geo[k].name.Data(), bands[0].geo[k].lumi, EventsText(bands[0].geo[k].nGen).Data(), p2p);
      for (size_t i = 0; i < bands.size(); ++i) {
        fprintf(f, "#   band %zu: %-40s minMC %g\n", i + 1, bands[i].label.Data(), bands[i].minMC);
      }
      fprintf(f, "#  x_K bin    ");
      for (size_t i = 0; i < bands.size(); ++i) {
        fprintf(f, " | band %zu: S_MC   S_exp   band%%", i + 1);
      }
      fprintf(f, "\n");
      for (const auto& edge : upper) {
        fprintf(f, "  %5.3f-%5.3f", edge.first, edge.second);
        for (const auto& b : bands) {
          const BandBin* found = nullptr;
          for (const auto& bin : b.geo[k].bins) {
            if (bin.xLow == edge.first) {
              found = &bin;
            }
          }
          if (!found) {
            fprintf(f, " | %13s %7s %7s", "-", "-", "-");
            continue;
          }
          fprintf(f, " | %12.0f%c %7.4g %7.2f", found->sMC, found->drawn ? ' ' : '*', found->sExp,
                  100 * found->relMain);
        }
        fprintf(f, "\n");
      }
    }
  }
  fclose(out);
}

// one figure (valence or glue): left old B0, right new B0, the bands in the order given
void PlotMulti(const std::vector<MultiBand>& bands, bool glue, const char* title, double p2p, const TString& png) {
  TCanvas c("c", "", 1600, 650);
  c.Divide(2, 1);
  std::vector<TObject*> keep;
  for (int panel = 0; panel < 2; ++panel) {
    c.cd(panel + 1);
    SetMargins();
    TGraph* sci = nullptr;
    TGraph* csm = nullptr;
    DrawFrame(glue, keep, sci, csm, 1.35);   // y axis 35 % higher: room for the labels above the widest band
    std::vector<TGraph*> fills;
    for (const auto& b : bands) {
      TGraph* fill = BandPolygon(b.geo[panel], false, glue);
      fill->SetFillColorAlpha(b.color, 0.85);
      fill->SetLineColor(b.color);
      fill->Draw("F same");
      keep.push_back(fill);
      fills.push_back(fill);
    }
    DrawCurves(sci, csm);
    gPad->RedrawAxis();
    const double top = 0.9;
    const double bottom = top - 0.043 * (3 + bands.size());
    TLegend* lg = new TLegend(0.62, bottom, 0.95, top);
    lg->SetBorderSize(0);
    lg->SetFillStyle(0);
    lg->SetTextSize(0.034);
    lg->SetHeader("DSE at #zeta = 5.2 GeV:");
    lg->AddEntry(sci, "DSE-SCI", "l");
    lg->AddEntry(csm, "DSE-CSM", "l");
    for (int i = bands.size() - 1; i >= 0; --i) {   // front band first
      lg->AddEntry(fills[i], bands[i].label, "f");
    }
    lg->Draw();
    keep.push_back(lg);
  }
  lb0::SpaceTitles(&c);
  const char* geometryText[2] = {"old B0", "new B0"};
  for (int panel = 0; panel < 2; ++panel) {
    c.cd(panel + 1);
    const Geometry& g = bands[0].geo[panel];
    DrawLabels(g.lumi, title, geometryText[panel]);
    TLatex t;
    t.SetNDC();
    t.SetTextFont(42);
    t.SetTextSize(0.036);
    t.DrawLatex(gPad->GetLeftMargin() + 0.035, 0.63,
                TString::Format("bands: stat #oplus %g%%; MC: %s", 100 * p2p, EventsText(g.nGen).Data()));
  }
  c.SaveAs(png);
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(png(0, png.Length() - 4)) + ".pdf");   // the same plot as vector graphics
  for (auto* o : keep) {
    delete o;
  }
}

}  // namespace

void kaon_pdf_band_multi(const char* bandSpec, const char* outbase, const char* title, double p2p = 0.025)
{
  gStyle->SetOptStat(0);

  // ===== Read the printouts =====
  std::vector<MultiBand> bands;
  if (!ReadBands(bandSpec, p2p, bands)) {
    return;
  }

  // ===== Outputs =====
  WriteMultiTable(bands, p2p, TString(outbase) + ".txt");
  PlotMulti(bands, false, title, p2p, TString(outbase) + "_uv.png");
  PlotMulti(bands, true, title, p2p, TString(outbase) + "_glue.png");
}
