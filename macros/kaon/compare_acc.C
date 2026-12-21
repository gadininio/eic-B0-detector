// compare_acc.C
//
// Why the Lambda acceptance x efficiency differs between two samples (e.g. Pythia Lambda-tagged DIS and the Sullivan
// sample): for B0-direction Lambdas (5.5-20 mrad from the proton beam) with x_L > xLMin that decay to p pi-, compare
//   <output>.png        row 1: the distributions NORMALIZED TO UNITY (shapes) of the Lambda angle, |t|, momentum, decay z,
//                       row 2: the acceptance (both daughters with own simulated hits in >= 3 B0 layers) vs each variable,
//                       row 3: A x eff (both daughters reconstructed, hit seeding) vs each variable;
//   <output>_xsec.png   (if both luminosities are given) the same variables NORMALIZED TO THE CROSS SECTION, d sigma / dX
//                       in pb per unit of X: row 1 all such Lambda -> p pi- decays, row 2 those with both daughters
//                       reconstructed. Each event weighs 1 / L, L = equivalent luminosity of the sample in pb^-1
//                       (number of generated events / cross section).
// If the curves in rows 2-3 agree but the distributions differ, the difference in the totals comes from where the
// Lambdas are, not from how well the B0 sees a given Lambda.
// t = (P_beam - p_Lambda)^2 with the event's beam proton (MCParticles, generatorStatus 4).
//
// Two steps (mode):
//   fill: reads both samples once, prints, and saves every histogram, efficiency and number of the plots to
//     <output>.root;
//   plot: reads only that .root file and draws the plots (seconds).
//
// Creates
//   fill: <output>.root (and the printout, on the screen)
//   plot: <output>.png, <output>.pdf and, if both luminosities are given, <output>_xsec.png, <output>_xsec.pdf
//         (sample A black, sample B red)
// Usage (from the repository top; normally run through scripts/make_results.sh, sections 12 and 13):
//   root -l -b -q 'macros/kaon/compare_acc.C+("fill","<filesA>","<labelA>","<filesB>","<labelB>","<outbase>","<title>",0.6,130,<lumiA_pb>,<lumiB_pb>)' > <outbase>.txt
//   root -l -b -q 'macros/kaon/compare_acc.C+("plot","<outbase>.root","","","","<outbase>")'
//   9x130: Pythia 20k lumi = 307297 / 482800 = 0.6365 pb^-1; Sullivan 10k lumi = 10000 / 2389.41 = 4.185 pb^-1
// Arguments
//   mode               "fill" or "plot"
//   filesA, filesB     fill: comma-separated lists of EICrecon output files or patterns;
//                      plot: filesA = the .root file of the fill, filesB unused ("")
//   labelA, labelB     fill: legend labels (plot: unused, "")
//   output             output name without extension
//   title              fill: title prefix
//   xLMin              fill: x_L cut;  Ep  proton beam energy [GeV] (x_L = p_z(beam frame) / Ep)
//   lumiA, lumiB       fill: equivalent luminosities [pb^-1] (0: no cross-section figure)
#include "../common/LambdaB0.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TLorentzVector.h"
#include "TH1D.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TFile.h"
#include "TNamed.h"
#include "TParameter.h"
#include <cstdio>

namespace {

// ===== Variables and samples =====
// variables: Lambda angle, |t|, momentum, decay z
const char* kVar[4] = {"#Lambda angle from the proton beam [mrad]", "|t| [GeV^{2}]", "p_{#Lambda} [GeV]", "#Lambda decay z [m]"};
const char* kUnit[4] = {"pb/mrad", "pb/GeV^{2}", "pb/GeV", "pb/m"};
const int kNb[4] = {15, 12, 12, 12};
const double kLo[4] = {5, 0, 75, 0};
const double kHi[4] = {20, 3, 135, 6};

struct Sample {
  TString label;
  TH1D h[4];                      // per variable: normalized to unity later
  TH1D hx[4];                     // all decays (counts)
  TH1D hr[4];                     // both reconstructed (counts)
  std::vector<TEfficiency> acc;   // both daughters accepted
  std::vector<TEfficiency> axe;   // both daughters reconstructed
  long n = 0;                     // Lambda -> p pi- decays
  long nAcc = 0;                  // both accepted
  long nRec = 0;                  // both reconstructed
};

// histograms and efficiencies of sample s (index in the object names)
void Book(Sample& S, int s) {
  S.acc.reserve(4);   // no reallocation (TEfficiency copies get a [copy] title)
  S.axe.reserve(4);
  for (int k = 0; k < 4; ++k) {
    S.h[k] = TH1D(Form("h%d%d", s, k), Form(";%s;fraction of p#pi^{-} decays", kVar[k]), kNb[k], kLo[k], kHi[k]);
    S.hx[k] = TH1D(Form("hx%d%d", s, k), Form("all B0-direction #Lambda #rightarrow p#pi^{-};%s;d#sigma/dX [%s]", kVar[k], kUnit[k]), kNb[k], kLo[k], kHi[k]);
    S.hr[k] = TH1D(Form("hr%d%d", s, k), Form("both daughters reconstructed;%s;d#sigma/dX [%s]", kVar[k], kUnit[k]), kNb[k], kLo[k], kHi[k]);
    S.acc.emplace_back(Form("a%d%d", s, k), Form("both daughters accepted;%s;fraction", kVar[k]), kNb[k], kLo[k], kHi[k]);
    S.axe.emplace_back(Form("x%d%d", s, k), Form("both reconstructed (A#times#varepsilon);%s;fraction", kVar[k]), kNb[k], kLo[k], kHi[k]);
  }
}

// ===== Reading a sample =====
void ReadSample(Sample& S, const char* files, double xLMin, double Ep) {
  TChain* ch = new TChain("events");
  for (auto* o : *TString(files).Tokenize(",")) {
    ch->Add(((TObjString*)o)->GetString());
  }
  TTreeReader r(ch);
  lb0::MCEvent ev(r);
  lb0::RecoEvent reco(r, lb0::Seeding("hit"));
  while (r.Next()) {
    // beam proton
    TLorentzVector pb;
    for (size_t i = 0; i < ev.pdg.GetSize(); ++i) {
      if (ev.status[i] == 4 && ev.pdg[i] == 2212) {
        pb.SetXYZM(ev.px[i], ev.py[i], ev.pz[i], lb0::kMassProton);
      }
    }
    std::vector<int> recoOf = reco.RecoOfMC(ev.pdg.GetSize());
    for (auto& L : ev.Lambdas()) {
      TVector3 p = ev.P(L.idx);
      TVector3 pBeamFrame = lb0::BeamFrame(p);
      double th = pBeamFrame.Theta() * 1000;
      if (th < 5.5 || th > 20 || pBeamFrame.Z() / Ep < xLMin || L.fate != lb0::MCEvent::kPPi) {
        continue;
      }
      TLorentzVector lv;
      lv.SetVectM(p, lb0::kMassLambda);
      double v[4] = {th, -(pb - lv).M2(), p.Mag(), ev.ez[L.idx] / 1000.};
      bool acc = ev.SimLayers(L.p) >= lb0::kMinLayers && ev.SimLayers(L.pi) >= lb0::kMinLayers;
      bool rec = recoOf[L.p] >= 0 && recoOf[L.pi] >= 0;
      ++S.n;
      S.nAcc += acc;
      S.nRec += rec;
      for (int k = 0; k < 4; ++k) {
        S.h[k].Fill(v[k]);
        S.hx[k].Fill(v[k]);
        if (rec) {
          S.hr[k].Fill(v[k]);
        }
        S.acc[k].Fill(acc, v[k]);
        S.axe[k].Fill(rec, v[k]);
      }
    }
  }
}

// ===== Saving and reading a sample (<outbase>.root) =====
// sample s to the current directory: histograms and efficiencies (names with the sample index), label and counters
void Save(const Sample& S, int s) {
  for (int k = 0; k < 4; ++k) {
    S.h[k].Write();
    S.hx[k].Write();
    S.hr[k].Write();
    S.acc[k].Write();
    S.axe[k].Write();
  }
  TNamed(Form("label%d", s), S.label.Data()).Write();
  TParameter<Long64_t>(Form("n%d", s), S.n).Write();
  TParameter<Long64_t>(Form("nAcc%d", s), S.nAcc).Write();
  TParameter<Long64_t>(Form("nRec%d", s), S.nRec).Write();
}

// a sample as read back for the plots (objects owned by the file)
struct SavedSample {
  TString label;
  TH1D* h[4];            // per variable: normalized to unity in the plot
  TH1D* hx[4];           // all decays (counts)
  TH1D* hr[4];           // both reconstructed (counts)
  TEfficiency* acc[4];   // both daughters accepted
  TEfficiency* axe[4];   // both daughters reconstructed
  long n = 0;            // Lambda -> p pi- decays
  long nAcc = 0;         // both accepted
  long nRec = 0;         // both reconstructed
};

void Read(TFile& file, SavedSample& S, int s) {
  for (int k = 0; k < 4; ++k) {
    S.h[k] = file.Get<TH1D>(Form("h%d%d", s, k));
    S.hx[k] = file.Get<TH1D>(Form("hx%d%d", s, k));
    S.hr[k] = file.Get<TH1D>(Form("hr%d%d", s, k));
    S.acc[k] = file.Get<TEfficiency>(Form("a%d%d", s, k));
    S.axe[k] = file.Get<TEfficiency>(Form("x%d%d", s, k));
  }
  S.label = file.Get<TNamed>(Form("label%d", s))->GetTitle();
  S.n = (long)file.Get<TParameter<Long64_t>>(Form("n%d", s))->GetVal();
  S.nAcc = (long)file.Get<TParameter<Long64_t>>(Form("nAcc%d", s))->GetVal();
  S.nRec = (long)file.Get<TParameter<Long64_t>>(Form("nRec%d", s))->GetVal();
}

// ===== Plot: the two figures from the .root file of the fill (input); output = name without extension =====
void Plot(const char* input, const char* output)
{
  gStyle->SetOptStat(0);

  // --- Objects and numbers saved by the fill step
  TFile file(input);
  if (file.IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  SavedSample S[2];
  for (int s = 0; s < 2; ++s) {
    Read(file, S[s], s);
  }
  const TString title = file.Get<TNamed>("title")->GetTitle();
  const double xLMin = file.Get<TParameter<double>>("xLMin")->GetVal();
  const double lumiA = file.Get<TParameter<double>>("lumiA")->GetVal();
  const double lumiB = file.Get<TParameter<double>>("lumiB")->GetVal();
  const double lumi[2] = {lumiA, lumiB};

  const int col[2] = {kBlack, kRed + 1};
  const int mk[2] = {20, 24};
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.022);
  tl.SetTextFont(62);

  // ===== Figure 1: shapes (unit-normalized) and acceptance / A x eff =====
  {
    TCanvas c("c", "", 2400, 1650);
    tl.DrawLatex(0.5, 0.975, TString(title) + Form(": B0-direction #Lambda #rightarrow p#pi^{-}, x_{L} > %.2g (distributions normalized to unity)", xLMin));
    TPad pm("pm", "", 0, 0, 1, 0.95);
    pm.Draw();
    pm.Divide(4, 3);
    for (int k = 0; k < 4; ++k) {
      // --- 1. Row 1: distributions normalized to unity
      pm.cd(1 + k);
      double mx = 0;
      for (int s = 0; s < 2; ++s) {
        if (S[s].h[k]->Integral() > 0) {
          S[s].h[k]->Scale(1. / S[s].h[k]->Integral());
        }
        mx = std::max(mx, S[s].h[k]->GetMaximum());
      }
      for (int s = 0; s < 2; ++s) {
        S[s].h[k]->SetLineColor(col[s]);
        S[s].h[k]->SetLineWidth(2);
        S[s].h[k]->SetMaximum(1.25 * mx);
        S[s].h[k]->SetMinimum(0);
        S[s].h[k]->Draw(s ? "hist same" : "hist");
      }
      TLegend* lg = new TLegend(0.45, 0.75, 0.88, 0.88);
      lg->SetBorderSize(0);
      for (int s = 0; s < 2; ++s) {
        lg->AddEntry(S[s].h[k], S[s].label, "l");
      }
      lg->Draw();

      // --- 2. Rows 2 and 3: acceptance, A x eff
      for (int row = 0; row < 2; ++row) {
        pm.cd(5 + 4 * row + k);
        std::vector<TEfficiency*> e;
        for (int s = 0; s < 2; ++s) {
          TEfficiency& t = row ? *S[s].axe[k] : *S[s].acc[k];
          lb0::Style(t, col[s], mk[s]);
          e.push_back(&t);
        }
        lb0::DrawEff(e);
        TLegend* l2 = new TLegend(0.15, 0.75, 0.6, 0.88);
        l2->SetBorderSize(0);
        for (int s = 0; s < 2; ++s) {
          l2->AddEntry(e[s], S[s].label + Form(" (%.1f %%)", 100. * (row ? S[s].nRec : S[s].nAcc) / S[s].n), "p");
        }
        l2->Draw();
      }
    }
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + ".png");
    gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
    c.SaveAs(TString(output) + ".pdf");
  }

  // ===== Figure 2: normalized to the cross section =====
  if (lumiA > 0 && lumiB > 0) {
    TCanvas c("c2", "", 2400, 1150);
    tl.DrawLatex(0.5, 0.97, TString(title) + Form(": B0-direction #Lambda #rightarrow p#pi^{-}, x_{L} > %.2g (normalized to the cross section)", xLMin));
    TPad pm("pm2", "", 0, 0, 1, 0.94);
    pm.Draw();
    pm.Divide(4, 2);
    // row 0: all decays, row 1: both reconstructed
    for (int row = 0; row < 2; ++row) {
      for (int k = 0; k < 4; ++k) {
        pm.cd(1 + 4 * row + k);
        gPad->SetLogy();   // log scale: the two samples differ by ~10x
        gPad->SetLeftMargin(0.15);
        double mx = 0;
        double mn = 1e30;
        for (int s = 0; s < 2; ++s) {
          TH1D& h = row ? *S[s].hr[k] : *S[s].hx[k];
          h.Sumw2();
          h.Scale(1. / lumi[s], "width");   // pb per unit of X
          mx = std::max(mx, h.GetMaximum() + h.GetBinError(h.GetMaximumBin()));
          for (int b = 1; b <= h.GetNbinsX(); ++b) {
            if (h.GetBinContent(b) > 0) {
              mn = std::min(mn, h.GetBinContent(b));
            }
          }
        }
        for (int s = 0; s < 2; ++s) {
          TH1D& h = row ? *S[s].hr[k] : *S[s].hx[k];
          h.SetLineColor(col[s]);
          h.SetMarkerColor(col[s]);
          h.SetMarkerStyle(mk[s]);
          h.SetLineWidth(2);
          h.SetMaximum(10 * mx);
          h.SetMinimum(0.5 * mn);
          h.GetYaxis()->SetTitleOffset(1.5);
          h.Draw(s ? "E1 same" : "E1");
        }
        TLegend* lg = new TLegend(0.45, 0.72, 0.88, 0.88);
        lg->SetBorderSize(0);
        for (int s = 0; s < 2; ++s) {
          lg->AddEntry(row ? S[s].hr[k] : S[s].hx[k], S[s].label + Form(" (%.3g pb)", (row ? S[s].nRec : S[s].n) / lumi[s]), "lp");
        }
        lg->Draw();
      }
    }
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_xsec.png");
    gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
    c.SaveAs(TString(output) + "_xsec.pdf");
  }
}

// ===== Fill: printout and output file =====
void Fill(const char* filesA, const char* labelA, const char* filesB, const char* labelB, const char* outbase,
          const char* title, double xLMin, double Ep, double lumiA, double lumiB)
{
  // ===== Samples =====
  Sample S[2];
  const char* lab[2] = {labelA, labelB};
  for (int s = 0; s < 2; ++s) {
    S[s].label = lab[s];
    Book(S[s], s);
  }
  ReadSample(S[0], filesA, xLMin, Ep);
  ReadSample(S[1], filesB, xLMin, Ep);

  // ===== Printout =====
  const double lumi[2] = {lumiA, lumiB};
  for (int s = 0; s < 2; ++s) {
    printf("%-30s p pi- decays %6ld: both accepted %.1f %%, both reconstructed %.1f %%; mean angle %.1f mrad, |t| %.2f GeV2, p %.0f GeV, decay z %.2f m\n",
           S[s].label.Data(), S[s].n, 100. * S[s].nAcc / S[s].n, 100. * S[s].nRec / S[s].n,
           S[s].h[0].GetMean(), S[s].h[1].GetMean(), S[s].h[2].GetMean(), S[s].h[3].GetMean());
    if (lumi[s] > 0) {
      printf("%-30s   cross section (lumi %.4g pb^-1): all p pi- decays %.4g pb, both reconstructed %.4g pb\n",
             S[s].label.Data(), lumi[s], S[s].n / lumi[s], S[s].nRec / lumi[s]);
    }
  }

  // ===== Save (<outbase>.root) =====
  TFile out(TString(outbase) + ".root", "RECREATE");
  for (int s = 0; s < 2; ++s) {
    Save(S[s], s);
  }
  TNamed("title", title).Write();
  TParameter<double>("xLMin", xLMin).Write();
  TParameter<double>("lumiA", lumiA).Write();
  TParameter<double>("lumiB", lumiB).Write();
  out.Close();
}

}  // namespace

// ===== Main: fill or plot =====
void compare_acc(const char* mode, const char* filesA, const char* labelA, const char* filesB, const char* labelB,
                 const char* output, const char* title = "", double xLMin = 0.6, double Ep = 130, double lumiA = 0,
                 double lumiB = 0)
{
  if (TString(mode) == "fill") {
    Fill(filesA, labelA, filesB, labelB, output, title, xLMin, Ep, lumiA, lumiB);
  } else if (TString(mode) == "plot") {
    Plot(filesA, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
