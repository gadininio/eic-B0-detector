// kaon_sensitivity.C
//
// Expected statistical precision of the kaon structure function measured with a Lambda tag in the B0, from the
// Lambda-tagged DIS simulation (Pythia8, 9x130; or the Sullivan sample), in bins of reconstructed x_K and Q2.
//
// Normalization: the simulated sample corresponds to L_MC = nGen / sigma, where nGen counts ALL generated DIS events
//   (including those rejected by the generator's Lambda filter; sum of GEN_SUMMARY "generated" of the jobs) and
//   sigma = Pythia sigma(Q2 > 1) in nb. Each selected simulated event stands for lumi / L_MC events.
//
// Selection (no truth), as in kaon_kinematics.C:
//   Lambda candidate = best forward (+,-) hit-seeded pair with p(+)/p(-) > minRatio (2.5), x_L(pair) > xLMin,
//     |M - M_Lambda| < mWin (10 MeV);
//   kinematics in the head-on frame, by `method`:
//     "hybrid" (default)  DA if y_DA < yHybrid (0.05), else electron; cut yMin < y_DA and y_hybrid < yMax;
//                         x, Q2 from the hybrid
//     "electron"          cut yMin < y_e < yMax; x, Q2 from the electron method (for samples without a hadronic
//                         final state, e.g. Sullivan)
//   reconstructed x_K = x / (1 - x_L,reco).
// Scattered electron (`electron`): "truth" = the truth-matched scattered-electron track (ScatteredElectronsTruth);
//   "reco" = found without truth (KaonKin.h PickElectron: largest-pT negative ReconstructedElectrons candidate; EICrecon
//   attaches the ECal cluster to the track by MC truth); "real" (since 2026-12-23) = no truth at all: the same rule (first
//   cluster, 0.9 <= E/p <= 1.2, PickElectron) on EICrecon's stored position matches (TrackClusterMatches; ElectronMatch.h;
//   needs files with the calorimeter collections: the 111k sample, not the slimmed batches);
//   "fixNN" (since 2026-12-24, e.g. "fix12", "fix16") = the reco rule (largest-pT negative candidate) with the cluster
//   EICrecon attached if the track has one, else the largest barrel ScFi cluster of the track's MC particle (the same
//   truth link EICrecon uses to attach its clusters; ElectronMatch.h FixedElectron), and 0.9 <= E/p <= NN/10; needs the
//   calorimeter collections (111k sample; batches 2 and 3 since 2026-12-23/24, not batch 3 old s2288). The fill checks
//   that the same rule without the ScFi clusters picks the same track as "reco" (printout "fix check");
//   "recoNN" (since 2026-12-25, e.g. "reco12", "reco16") = the same rule with EICrecon's clusters only (no ScFi
//   fallback) and 0.9 <= E/p <= NN/10: "reco12" is "reco" written out (checked), "reco16" separates the effect of the
//   wider window from that of the ScFi clusters. The first mismatches of the check are printed.
// Truth only labels signal and gives the true bin. Signal (since 2026-12-10) = both tracks from one Lambda -> p pi-
//   generated inside the true region (5.5-20 mrad from the proton beam, true x_L > xLMin); a pair from a Lambda generated
//   outside it (moved in by resolution) is background, like a wrong pairing: both are in the data and are subtracted
//   with the simulation. Before, every Lambda pair counted as signal.
// (The true bin (true x from beams and
//   MCScatteredElectrons, true x_L of that Lambda, true Q2).
//
// Per (x_K, Q2) bin: simulated counts (signal S, background B); expected counts at `lumi` fb^-1; statistical
//   precision sqrt(S + B) / S (background subtracted, e.g. from mass sidebands); purity (selected signal
//   reconstructed in the bin that is also true in the bin) and stability (true-in-bin signal that is also reconstructed
//   in the bin); the simulation's own statistical uncertainty on the bin, 1/sqrt(S_MC).
//   The relative statistical uncertainty of F2^K equals that of the tagged cross section (the flux is a factor).
// Signal cutflow (printed after the bin table): events with a true B0-direction Lambda -> p pi- (5.5-20 mrad from the
//   proton beam, true x_L > xLMin), and how many pass each step in turn: both daughters accepted (own simulated hits in
//   >= 3 B0 layers), both reconstructed (tracking, truth-matched), scattered electron reconstructed, y cut, Lambda
//   reconstructed Lambda (from this Lambda's p and pi-), x_K and Q2 inside the bin range (default 0.001 < x_K < 0.5 and
//   1 < Q2 < 500 GeV2; the printout names the range and the cut values of the run); with the
//   fraction of the previous step and the cross section (count / L_MC). Selected signal from Lambdas outside that true region
//   (migration in) is printed separately.
// Selected events per step (since 2026-12-29; printed after the signal cutflow, read by cutflow_plot.C): among the events
//   that pass the electron and y cuts, those in which some pair passes the Lambda cuts up to each step in turn (6
//   charges, 7 both within 30 mrad, 8 p(+)/p(-), 9 x_L, 10 mass window; BestPairUpTo), then 11 a candidate, 12 its Q2
//   inside the bins, 13 its x_K too. Signal = the selected events that are in the signal cutflow at that step (its
//   true Lambda's own tracks passed every step so far), so the signal per step is the signal cutflow itself (checked
//   in the printout); background = the other selected events. Each selected event counts once.
// Not included: unfolding (low purity inflates the uncertainty), systematics (flux model, normalization, acceptance),
//   the |t| and x_L dependence (integrated over x_L > xLMin and the B0 |t| range).
//
// Two steps (mode):
//   fill: reads the events once, prints the tables and saves to <output>.root everything the figure needs: the bin edges
//     (TVectorD xKEdges, q2Edges), the bins with signal (TVectorD pointXK: x_K bin centre, pointPrecision: expected
//     precision at lumi, pointMCPrecision: 1 / sqrt(S_MC), pointQ2Bin: Q2 bin), the title (TNamed title) and the numbers
//     of the legend and text (TParameter<double> lumi, nEvents, lumiMC [nb^-1], totalSignalMC);
//   plot: draws the figure from that .root file only (seconds).
//
// Creates
//   fill: <output>.root (and the printout, on the screen; its bin table is read by sens_combine.py and kaon_pdf_band.C,
//         so make_results.sh saves it as <output>.txt)
//   plot: <output>.png, <output>.pdf
// Usage (from the repository top; normally run through scripts/make_results.sh, sections 11 to 14):
//   root -l -b -q 'macros/kaon/kaon_sensitivity.C+("fill","<files>","<outbase>",<nGen>,484.)' > <outbase>.txt
//   root -l -b -q 'macros/kaon/kaon_sensitivity.C+("plot","<outbase>.root","<outbase>")'
// Arguments
//   mode               "fill" or "plot"
//   input              fill: comma-separated list of EICrecon output files or patterns, or "@<list>" = a text file
//                      with one file name per line (since 2026-12-24) (E_p from the names: 9x130,
//                      10x100, 5x41, else 275 GeV; title from msf_, _old_, _new_); plot: the .root file of the fill
//   output             output name without extension
//   (fill only)
//   nGen, sigmaNb      all generated events and the generator cross section [nb] (normalization)
//   lumi               projected luminosity [fb^-1]
//   xLMin              x_L cut on the Lambda candidate
//   yMin, yMax         y cut (see method)
//   yHybrid            DA / electron switch of the hybrid method
//   mWin, minRatio     Lambda mass window [GeV] and p(+)/p(-) cut of the candidate pair
//   electron           "truth", "reco", "real", "fixNN" or "recoNN" (see above)
//   method             "hybrid" or "electron" (see above)
//   xKEdges, q2Edges   bin edges, comma-separated (e.g. "0.001,0.01,0.1,1" and "1,500"); "" = the default bins below
// Do not load in the same ROOT session as kaon_kinematics.C (it has local copies of the KaonKin.h names).
#include "../common/LambdaB0.h"
#include "ElectronMatch.h"
#include "KaonKin.h"
#include "SampleTitle.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TH1D.h"
#include "TGraphErrors.h"
#include "TMultiGraph.h"
#include "TStyle.h"
#include "TLatex.h"
#include "TPaveText.h"
#include "TLine.h"
#include "TLegend.h"
#include "TFile.h"
#include "TNamed.h"
#include "TParameter.h"
#include "TVectorD.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>

namespace {

// bin edges from a comma-separated list; the defaults when the list is empty
std::vector<double> ParseEdges(const char* list, const std::vector<double>& defaults) {
  if (!list || !*list) {
    return defaults;
  }
  std::vector<double> edges;
  TObjArray* parts = TString(list).Tokenize(",");
  for (int i = 0; i < parts->GetEntriesFast(); ++i) {
    edges.push_back(((TObjString*)parts->At(i))->GetString().Atof());
  }
  delete parts;
  return edges;
}

// input files as one comma-separated string: each "@<list>" entry replaced by the file names in the text file <list>
// (one per line)
TString ExpandInputs(const char* input)
{
  TString out;
  TObjArray* parts = TString(input).Tokenize(",");
  for (int i = 0; i < parts->GetEntriesFast(); ++i) {
    const TString tok = ((TObjString*)parts->At(i))->GetString();
    if (!tok.BeginsWith("@")) {
      out += (out.Length() ? "," : "") + tok;
      continue;
    }
    std::ifstream list(TString(tok(1, tok.Length() - 1)).Data());
    std::string line;
    while (std::getline(list, line)) {
      if (!line.empty()) {
        out += (out.Length() ? "," : "") + TString(line.c_str());
      }
    }
  }
  delete parts;
  return out;
}

// E/p upper edge of an electron mode <prefix>NN, e.g. "fix16" or "reco16" (NN / 10; 0 if the mode is not one, e.g.
// plain "reco")
double WindowUpperEdge(const char* electron, const char* prefix)
{
  const TString e(electron);
  const int n = strlen(prefix);
  if (!e.BeginsWith(prefix) || e.Length() <= n) {
    return 0;
  }
  const TString digits = e(n, e.Length() - n);
  if (!digits.IsDigit()) {
    return 0;
  }
  return digits.Atof() / 10;
}

// index of the bin of v between the edges, -1 outside
int FindBin(const std::vector<double>& edges, double v) {
  for (size_t i = 0; i + 1 < edges.size(); ++i) {
    if (v >= edges[i] && v < edges[i + 1]) {
      return (int)i;
    }
  }
  return -1;
}

// Lambda candidate without truth: among the forward reconstructed particles (beam-frame theta < thFwd), the (+,-)
// pair (+ as proton, - as pi-) with p(+)/p(-) > minRatio and x_L(pair) > xLMin closest to the Lambda mass, within mWin.
// Sets iProton, iPion (both -1 if none).
void BestLambdaPair(lb0::RecoEvent& reco, double thFwd, double Ep, double xLMin, double minRatio, double mWin,
                    int& iProton, int& iPion) {
  auto XL = [&](const TVector3& p) {
    return lb0::BeamFrame(p).Z() / Ep;
  };
  std::vector<int> fwd;
  for (int k = 0; k < reco.N(); ++k) {
    if (lb0::BeamFrame(reco.P(k)).Theta() * 1000 < thFwd) {
      fwd.push_back(k);
    }
  }
  iProton = -1;
  iPion = -1;
  double bestDm = mWin;
  for (int a : fwd) {
    for (int b : fwd) {
      if (!(reco.q[a] > 0 && reco.q[b] < 0)) {
        continue;
      }
      TLorentzVector vp;
      TLorentzVector vpi;
      vp.SetVectM(reco.P(a), lb0::kMassProton);
      vpi.SetVectM(reco.P(b), lb0::kMassPion);
      if (vp.P() / vpi.P() <= minRatio || XL(vp.Vect() + vpi.Vect()) < xLMin) {
        continue;
      }
      double dm = std::fabs((vp + vpi).M() - lb0::kMassLambda);
      if (dm < bestDm) {
        bestDm = dm;
        iProton = a;
        iPion = b;
      }
    }
  }
}

// ===== Signal region =====
// True region of the signal: a Lambda generated at 5.5-20 mrad from the proton beam with true x_L > xLMin
bool InTrueRegion(lb0::MCEvent& ev, int lambdaIndex, double Ep, double xLMin) {
  const TVector3 pBeamFrame = lb0::BeamFrame(ev.P(lambdaIndex));
  const double thetaMrad = pBeamFrame.Theta() * 1000;
  return thetaMrad >= 5.5 && thetaMrad <= 20 && pBeamFrame.Z() / Ep >= xLMin;
}

// Steps of the selected candidates (see the step list below)
const int kFirstPairStep = 6;   // first step that needs a (+,-) pair: from here on background can be counted
const int kMassStep = 10;       // the mass window: the last of the Lambda cuts

// Best pair after the Lambda cuts up to step lastStep (6 charges: + as proton, - as pi-; 7 both tracks at beam-frame
// theta < thFwd; 8 p(+)/p(-) > minRatio; 9 x_L(pair) >= xLMin; 10 |M - M_Lambda| < mWin), among all reconstructed
// particles: the pair closest to the Lambda mass. With lastStep = kMassStep it is the pair of BestLambdaPair (same
// order, same ties). Sets iProton, iPion (both -1 if none).
void BestPairUpTo(lb0::RecoEvent& reco, int lastStep, double thFwd, double Ep, double xLMin, double minRatio,
                  double mWin, int& iProton, int& iPion) {
  std::vector<bool> forward(reco.N());
  for (int k = 0; k < reco.N(); ++k) {
    forward[k] = lb0::BeamFrame(reco.P(k)).Theta() * 1000 < thFwd;
  }
  iProton = -1;
  iPion = -1;
  double bestDm = 1e30;
  for (int a = 0; a < reco.N(); ++a) {
    for (int b = 0; b < reco.N(); ++b) {
      if (!(reco.q[a] > 0 && reco.q[b] < 0)) {
        continue;
      }
      if (lastStep >= 7 && !(forward[a] && forward[b])) {
        continue;
      }
      TLorentzVector vp;
      TLorentzVector vpi;
      vp.SetVectM(reco.P(a), lb0::kMassProton);
      vpi.SetVectM(reco.P(b), lb0::kMassPion);
      if (lastStep >= 8 && vp.P() / vpi.P() <= minRatio) {
        continue;
      }
      if (lastStep >= 9 && lb0::BeamFrame(vp.Vect() + vpi.Vect()).Z() / Ep < xLMin) {
        continue;
      }
      const double dm = std::fabs((vp + vpi).M() - lb0::kMassLambda);
      if (lastStep >= kMassStep && dm >= mWin) {
        continue;
      }
      if (dm < bestDm) {
        bestDm = dm;
        iProton = a;
        iPion = b;
      }
    }
  }
}

// ===== Signal cutflow =====
// Steps, in order; an event counts in step k if it passed steps 0..k
// Two sequences on the same true signal Lambdas (step 0):
//   detector (truth level, not cuts): 0 -> 1 acceptance -> 2 tracking
//   analysis selection: 0 -> 3 electron -> 4 y -> 5 both daughter tracks reconstructed (= acceptance x tracking, the
//     analysis can only use existing tracks) -> 6-10 the Lambda quality cuts, evaluated on this Lambda's own p and pi-
//     tracks -> 11 this pair chosen as the candidate (closest to the Lambda mass) -> 12 Q2 range -> 13 x_K range; 13 / 0 = total
//     efficiency (= the product of all the step efficiencies of this sequence).
const int kNSteps = 14;

// Names of the steps for the printout, with the cut values and the bin range of this run. Until 2026-12-29 they were
// fixed text, so runs with other values printed the defaults (e.g. the x_K u_v^K band runs, bins 0.001-1 and Q2 1-500,
// printed "1 < Q2 < 100 GeV2" and "0.001 < x_K < 0.5"); the counts were always those of the actual cuts.
std::vector<std::string> StepNames(double minRatio, double xLMin, double mWin, const std::vector<double>& xKEdges,
                                   const std::vector<double>& q2Edges) {
  std::vector<std::string> names;
  names.push_back("true Lambda -> p pi-, 5.5-20 mrad, x_L > cut");
  names.push_back("both daughters accepted (>= 3 B0 layers)");
  names.push_back("both daughters reconstructed (tracking)");
  names.push_back("scattered electron reconstructed");
  names.push_back("y cut");
  names.push_back("both daughter tracks reconstructed (acc x eff)");
  names.push_back("charges: p track +, pi track -");
  names.push_back("both tracks within 30 mrad of the proton beam");
  names.push_back(Form("p(+) / p(-) > %g", minRatio));
  names.push_back(Form("x_L(p + pi) > %g", xLMin));
  names.push_back(Form("|M(p pi) - M_Lambda| < %g MeV", 1000 * mWin));
  names.push_back("chosen as the Lambda candidate");
  names.push_back(Form("%g < Q2 < %g GeV2", q2Edges.front(), q2Edges.back()));
  names.push_back(Form("%g < x_K < %g", xKEdges.front(), xKEdges.back()));
  return names;
}

// The two sequences (step numbers)
const std::vector<int> kDetectorSteps = {0, 1, 2};
const std::vector<int> kAnalysisSteps = {0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};

// Steps passed by one event. Filled while the event is processed; added to the counts when the loop iteration ends
// (the destructor), so that every `continue` of the event loop is counted correctly. counts[k] = events that passed
// step k and all the earlier steps of its sequence.
struct CutflowEvent {
  long* counts;               // counts of the whole sample, one per step
  bool passed[kNSteps] = {};  // steps passed by this event

  explicit CutflowEvent(long* c) : counts(c) {}

  // true if this event passed every step of the sequence `steps` up to and including step `last`
  bool PassedThrough(const std::vector<int>& steps, int last) const {
    for (const int k : steps) {
      if (!passed[k]) {
        return false;
      }
      if (k == last) {
        return true;
      }
    }
    return false;
  }

  void CountSequence(const std::vector<int>& steps) {
    for (size_t i = 0; i < steps.size(); ++i) {
      const int k = steps[i];
      if (!passed[k]) {
        break;
      }
      if (i > 0 || &steps == &kDetectorSteps) {   // step 0 is counted once (with the detector sequence)
        counts[k]++;
      }
    }
  }

  ~CutflowEvent() {
    CountSequence(kDetectorSteps);
    CountSequence(kAnalysisSteps);
  }
};

// one (x_K, Q2) bin with signal, for the figure
struct BinPoint {
  double xc;       // x_K bin centre (geometric)
  double prec;     // expected statistical precision at lumi
  double mcprec;   // 1 / sqrt(S_MC)
  int iq;          // Q2 bin
};

// ===== Plot =====
// The figure from the .root file of the fill (input): statistical precision per bin (lumi and 100 fb^-1), simulation
// statistics; output = name of the figure without extension
void Plot(const char* input, const char* output)
{
  // --- 0. Objects of the figure
  TFile* file = TFile::Open(input);
  if (!file || file->IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  const TVectorD& xKEdges = *file->Get<TVectorD>("xKEdges");
  const TVectorD& q2Edges = *file->Get<TVectorD>("q2Edges");
  const TVectorD& pointXK = *file->Get<TVectorD>("pointXK");
  const TVectorD& pointPrecision = *file->Get<TVectorD>("pointPrecision");
  const TVectorD& pointMCPrecision = *file->Get<TVectorD>("pointMCPrecision");
  const TVectorD& pointQ2Bin = *file->Get<TVectorD>("pointQ2Bin");
  const TString title = file->Get<TNamed>("title")->GetTitle();
  const double lumi = file->Get<TParameter<double>>("lumi")->GetVal();
  const double nEvents = file->Get<TParameter<double>>("nEvents")->GetVal();
  const double lumiMC = file->Get<TParameter<double>>("lumiMC")->GetVal();
  const double totalSignalMC = file->Get<TParameter<double>>("totalSignalMC")->GetVal();
  const std::vector<double> xb(xKEdges.GetMatrixArray(), xKEdges.GetMatrixArray() + xKEdges.GetNrows());
  const std::vector<double> qb(q2Edges.GetMatrixArray(), q2Edges.GetMatrixArray() + q2Edges.GetNrows());
  const int nq = qb.size() - 1;
  std::vector<BinPoint> pts;
  for (int i = 0; i < pointXK.GetNrows(); ++i) {
    pts.push_back({pointXK[i], pointPrecision[i], pointMCPrecision[i], (int)pointQ2Bin[i]});
  }

  gStyle->SetOptStat(0);
  TCanvas c("c", "", 1500, 700);
  // title: sample and beam from the file names (SampleTitle.h), cuts and options (made by kaon_sensitivity)
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.033);
  tl.SetTextFont(62);
  tl.DrawLatex(0.5, 0.965, title);
  TPad pm("pm", "", 0, 0, 1, 0.92);
  pm.Draw();
  pm.Divide(2, 1);
  // one colour and marker per Q2 bin (5 bins since the edges go up to 500 GeV2; repeat beyond kNStyle)
  const int kNStyle = 6;
  const int col[kNStyle] = {kBlue + 1, kRed + 1, kGreen + 2, kMagenta + 1, kOrange + 7, kCyan + 2};
  const int mk[kNStyle] = {20, 21, 22, 23, 33, 34};
  const int mkOpen[kNStyle] = {24, 25, 26, 32, 27, 28};
  std::vector<TGraph*> keep;

  // --- 1. Left: expected precision at lumi (filled) and 100 fb^-1 (open), per Q2 bin
  pm.cd(1);
  gPad->SetLogx();
  gPad->SetLogy();
  gPad->SetGrid();
  TH1D fr("fr", TString::Format("statistical precision of F_{2}^{K} per bin;x_{K} (reconstructed);#deltaF_{2}^{K} / F_{2}^{K} (stat.) [%%]"), 10, xb.front(), xb.back());
  fr.SetMinimum(0.01);
  fr.SetMaximum(10);
  fr.Draw();
  TLegend lg(0.13, 0.62, 0.6, 0.88);
  lg.SetBorderSize(0);
  lg.SetTextSize(0.033);
  for (int iq = 0; iq < nq; ++iq) {
    TGraph* gLumi = new TGraph();
    TGraph* g100 = new TGraph();
    keep.push_back(gLumi);
    keep.push_back(g100);
    for (auto& p : pts) {
      if (p.iq == iq) {
        double off = std::pow(1.08, iq - 0.5 * (nq - 1));   // small x offset per Q2 bin
        gLumi->SetPoint(gLumi->GetN(), p.xc * off, 100 * p.prec);
        g100->SetPoint(g100->GetN(), p.xc * off, 100 * p.prec * std::sqrt(lumi / 100.));
      }
    }
    if (!gLumi->GetN()) {
      continue;
    }
    const int k = iq % kNStyle;
    gLumi->SetMarkerStyle(mk[k]);
    gLumi->SetMarkerColor(col[k]);
    gLumi->SetMarkerSize(1.4);
    gLumi->Draw("P same");
    g100->SetMarkerStyle(mkOpen[k]);
    g100->SetMarkerColor(col[k]);
    g100->SetMarkerSize(1.4);
    g100->Draw("P same");
    lg.AddEntry(gLumi, TString::Format("Q^{2} %.0f-%.0f GeV^{2}, %.0f fb^{-1}", qb[iq], qb[iq + 1], lumi), "p");
  }
  lg.AddEntry((TObject*)0, "open markers: 100 fb^{-1}", "");
  lg.Draw();

  // --- 2. Right: statistical uncertainty of this simulation, per Q2 bin
  pm.cd(2);
  gPad->SetLogx();
  gPad->SetLogy();
  gPad->SetGrid();
  TH1D fr2("fr2", "statistical uncertainty of this simulation per bin;x_{K} (reconstructed);1 / #sqrt{N_{MC}} [%]", 10, xb.front(), xb.back());
  fr2.SetMinimum(1);
  fr2.SetMaximum(200);
  fr2.Draw();
  TLegend lg2(0.55, 0.14, 0.88, 0.34);
  lg2.SetBorderSize(0);
  lg2.SetTextSize(0.033);
  for (int iq = 0; iq < nq; ++iq) {
    TGraph* g = new TGraph();
    keep.push_back(g);
    for (auto& p : pts) {
      if (p.iq == iq) {
        g->SetPoint(g->GetN(), p.xc * std::pow(1.08, iq - 0.5 * (nq - 1)), 100 * p.mcprec);
      }
    }
    if (!g->GetN()) {
      continue;
    }
    g->SetMarkerStyle(mk[iq % kNStyle]);
    g->SetMarkerColor(col[iq % kNStyle]);
    g->SetMarkerSize(1.4);
    g->Draw("P same");
    lg2.AddEntry(g, TString::Format("Q^{2} %.0f-%.0f GeV^{2}", qb[iq], qb[iq + 1]), "p");
  }
  lg2.Draw();
  TLatex t2;
  t2.SetNDC();
  t2.SetTextSize(0.032);
  t2.DrawLatex(0.14, 0.2, TString::Format("simulation: %ld events = %.2f pb^{-1}", (long)nEvents, lumiMC / 1e3));
  t2.DrawLatex(0.14, 0.15, TString::Format("selected signal #sigma = %.3g pb", totalSignalMC / (lumiMC / 1e3)));
  lb0::SpaceTitles(&c);
  c.SaveAs(TString(output) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(output) + ".pdf");
}

// ===== Fill: printout and output file =====
void Fill(const char* files, const char* outbase, double nGen, double sigmaNb, double lumi, double xLMin, double yMin,
          double yMax, double yHybrid, double mWin, double minRatio, const char* electron, const char* method,
          const char* xKEdges, const char* q2Edges)
{
  using namespace lb0;
  using namespace kk;
  const double thFwd = 30;   // mrad
  const TString fsn = ExpandInputs(files);
  const double Ep = fsn.Contains("9x130") ? 130 : fsn.Contains("10x100") ? 100 : fsn.Contains("5x41") ? 41 : 275;
  auto XL = [&](const TVector3& p) {
    return BeamFrame(p).Z() / Ep;
  };
  const double lumiMC = nGen / sigmaNb;          // nb^-1
  const double scale = lumi * 1e6 / lumiMC;      // lumi in fb^-1 = 1e6 nb^-1
  const bool recoE = TString(electron) == "reco";
  const bool realE = TString(electron) == "real";
  const double fixHi = WindowUpperEdge(electron, "fix");
  const bool fixE = fixHi > 0;                  // EICrecon's cluster, else the ScFi cluster
  const double recoHi = WindowUpperEdge(electron, "reco");
  const bool recoWinE = recoHi > 0;             // EICrecon's cluster only
  const bool windowE = fixE || recoWinE;
  const double winHi = fixE ? fixHi : recoHi;   // E/p upper edge of either
  if (windowE && winHi <= 0.9) {
    printf("electron mode %s: the E/p upper edge must be above 0.9\n", electron);
    return;
  }
  const bool useE = TString(method) == "electron";

  // ===== Bins: reconstructed (and true) x_K and Q2 =====
  // x_K edges: down to 0.001 since 2026-12-10 (before: from 0.005; most selected events outside the bins were below it)
  // (other edges through the arguments xKEdges, q2Edges, e.g. for kaon_pdf_band.C)
  const std::vector<double> xb = ParseEdges(xKEdges, {0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5});
  // Q2 edges: up to 500 GeV2 since 2026-12-30 (the generator's Q2 range and the x_K u_v^K band's; before: up to 100)
  const std::vector<double> qb = ParseEdges(q2Edges, {1, 2, 5, 20, 100, 500});
  const int nx = xb.size() - 1;
  const int nq = qb.size() - 1;
  // per bin ix * nq + iq
  std::vector<double> sigMC(nx * nq, 0);       // selected signal, reconstructed in the bin
  std::vector<double> bkgMC(nx * nq, 0);       // selected background, reconstructed in the bin
  std::vector<double> sameBin(nx * nq, 0);     // selected signal reconstructed and true in the bin
  std::vector<double> trueInBin(nx * nq, 0);   // selected signal true in the bin

  // ===== Input =====
  TChain* ch = new TChain("events");
  for (auto* o : *fsn.Tokenize(",")) {
    ch->Add(((TObjString*)o)->GetString());
  }
  TTreeReader r(ch);
  MCEvent ev(r);
  RecoEvent reco(r, Seeding("hit"));
  TTreeReaderArray<int> mcScat(r, "MCScatteredElectrons_objIdx.index");
  TTreeReaderArray<int> scatIdx(r, "_InclusiveKinematicsElectron_scat.index");
  TTreeReaderArray<unsigned int> scatCol(r, "_InclusiveKinematicsElectron_scat.collectionID");
  TTreeReaderArray<float> rpx(r, "ReconstructedParticles.momentum.x");
  TTreeReaderArray<float> rpy(r, "ReconstructedParticles.momentum.y");
  TTreeReaderArray<float> rpz(r, "ReconstructedParticles.momentum.z");
  TTreeReaderArray<float> rpE(r, "ReconstructedParticles.energy");
  TTreeReaderArray<float> rq(r, "ReconstructedParticles.charge");
  TTreeReaderArray<int> eleIdx(r, "ReconstructedElectrons_objIdx.index");
  // calorimeter collections only for the realistic electron (absent from the slimmed files)
  std::unique_ptr<em::ClusterMatcher> matcher;
  if (realE) {
    matcher.reset(new em::ClusterMatcher(r));
  }
  // and for the electron with an E/p window (fixed, recoNN)
  std::unique_ptr<em::FixedElectron> fixer;
  if (windowE) {
    fixer.reset(new em::FixedElectron(r));
  }
  long nFixChecked = 0;   // check: events checked, and those where the rule without ScFi and 0.9-1.2 = "reco"
  long nFixSame = 0;
  const long kMaxMismatchPrint = 5;   // the first mismatches of the check are printed
  long nEv = 0;
  long cutflow[kNSteps] = {0};   // signal cutflow (see CutflowEvent)
  long nSel = 0;
  long nSelSig = 0;
  long nSelOut = 0;
  long bkgWrongPairInBins = 0;   // background in the bins: tracks not from one Lambda
  long bkgOutsideInBins = 0;     // background in the bins: a Lambda generated outside the true region
  long selAll[kNSteps] = {0};      // selected events per step (steps kFirstPairStep-13)
  long selSignal[kNSteps] = {0};   // of them in the signal cutflow at that step

  // ===== Event loop =====
  while (r.Next()) {
    ++nEv;
    // --- 0. Signal cutflow: the true B0-direction Lambda -> p pi- of this event (if any), its acceptance and tracking
    CutflowEvent flow(cutflow);
    int trueLambda = -1;
    std::vector<int> recoOfMC = reco.RecoOfMC(ev.pdg.GetSize());
    for (auto& L : ev.Lambdas()) {
      if (L.fate != MCEvent::kPPi) {
        continue;
      }
      if (!InTrueRegion(ev, L.idx, Ep, xLMin)) {
        continue;
      }
      trueLambda = L.idx;
      flow.passed[0] = true;
      flow.passed[1] = ev.SimLayers(L.p) >= kMinLayers && ev.SimLayers(L.pi) >= kMinLayers;
      flow.passed[2] = recoOfMC[L.p] >= 0 && recoOfMC[L.pi] >= 0;
      // the Lambda quality cuts on this Lambda's own tracks (the same cuts as BestLambdaPair)
      flow.passed[5] = flow.passed[2];
      if (flow.passed[5]) {
        const int kp = recoOfMC[L.p];
        const int kpi = recoOfMC[L.pi];
        TLorentzVector vp;
        TLorentzVector vpi;
        vp.SetVectM(reco.P(kp), kMassProton);
        vpi.SetVectM(reco.P(kpi), kMassPion);
        flow.passed[6] = reco.q[kp] > 0 && reco.q[kpi] < 0;
        flow.passed[7] = BeamFrame(reco.P(kp)).Theta() * 1000 < thFwd && BeamFrame(reco.P(kpi)).Theta() * 1000 < thFwd;
        flow.passed[8] = vp.P() / vpi.P() > minRatio;
        flow.passed[9] = XL(vp.Vect() + vpi.Vect()) >= xLMin;
        flow.passed[10] = std::fabs((vp + vpi).M() - kMassLambda) < mWin;
      }
      break;
    }
    // --- 1. True kinematics (beams and MCScatteredElectrons)
    TLorentzVector eb;
    TLorentzVector pb;
    TrueBeams(ev, kMassProton, eb, pb);
    if (!mcScat.GetSize() || mcScat[0] < 0) {
      continue;
    }
    int im = mcScat[0];
    TLorentzVector et;
    et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kMassElectron);
    Kin kinTrue = Invariant(eb, pb, et);
    if (!kinTrue.ok) {
      continue;
    }
    const TLorentzRotation toHeadOn = HeadOnFrame(eb, pb);
    TLorentzVector ebHeadOn = eb;
    ebHeadOn.Transform(toHeadOn);
    const double Ee = ebHeadOn.E();
    const double s = (eb + pb).M2();

    // --- 2. Reconstructed kinematics: scattered electron, hadronic final state, y cut
    TVector3 e3;
    if (recoE || realE || windowE) {
      int k = -1;
      if (recoE) {
        k = PickElectron(eleIdx, rpx, rpy, rpz, rq, toHeadOn);
      } else if (realE) {
        const em::IndexList candidates = matcher->GeometricCandidates(0.9, 1.2);
        k = PickElectron(candidates, rpx, rpy, rpz, rq, toHeadOn);
      } else {
        std::vector<TVector3> chargedP;
        for (int c = 0; c < reco.N(); ++c) {
          chargedP.push_back(reco.P(c));
        }
        const std::vector<int> chargedMC = reco.BestMC();
        const em::IndexList candidates = fixer->Candidates(0.9, winHi, fixE, chargedP, chargedMC);
        k = PickElectron(candidates, rpx, rpy, rpz, rq, toHeadOn);
        // check: the rule without the ScFi clusters and with 0.9-1.2 is EICrecon's (= "reco")
        const em::IndexList noFix = fixer->Candidates(0.9, 1.2, false, chargedP, chargedMC);
        const int kNoFix = PickElectron(noFix, rpx, rpy, rpz, rq, toHeadOn);
        const int kReco = PickElectron(eleIdx, rpx, rpy, rpz, rq, toHeadOn);
        ++nFixChecked;
        if (kNoFix == kReco) {
          ++nFixSame;
        } else if (nFixChecked - nFixSame <= kMaxMismatchPrint) {
          printf("check mismatch: entry %lld of %s: rule pick %d (E/p %.4f), reco pick %d (E/p %.4f), "
                 "%zu ReconstructedElectrons\n", r.GetCurrentEntry(), ch->GetFile()->GetName(), kNoFix,
                 kNoFix >= 0 ? fixer->EicEp(kNoFix) : -1., kReco, kReco >= 0 ? fixer->EicEp(kReco) : -1.,
                 (size_t)eleIdx.GetSize());
        }
      }
      if (k < 0) {
        continue;
      }
      e3.SetXYZ(rpx[k], rpy[k], rpz[k]);
    } else {
      if (!scatIdx.GetSize() || scatIdx[0] < 0 || scatIdx[0] >= reco.N() || scatCol[0] != kColRecoCharged) {
        continue;
      }
      e3 = reco.P(scatIdx[0]);
    }
    flow.passed[3] = true;
    double sigmaH = 0;
    double sumPx = 0;
    double sumPy = 0;
    HadronicSums(rpx, rpy, rpz, rpE, e3, toHeadOn, sigmaH, sumPx, sumPy);
    TLorentzVector er;
    er.SetVectM(e3, kMassElectron);
    er.Transform(toHeadOn);
    Kin kinReco[kNM];
    Methods(er, sigmaH, std::hypot(sumPx, sumPy), Ee, s, yHybrid, kinReco);
    const int mi = useE ? kE : kHyb;   // method used for x, Q2
    const double ycut = useE ? kinReco[kE].y : (kinReco[kDA].ok ? kinReco[kDA].y : -1);
    if (!kinReco[mi].ok || ycut < yMin || kinReco[mi].y > yMax) {
      continue;
    }
    flow.passed[4] = true;

    // --- 3. Lambda candidate (no truth)
    std::vector<int> mc = reco.BestMC();
    // selected events per step: some pair passes the Lambda cuts up to each step; signal if in the signal cutflow there
    for (int k = kFirstPairStep; k <= kMassStep; ++k) {
      int a;
      int b;
      BestPairUpTo(reco, k, thFwd, Ep, xLMin, minRatio, mWin, a, b);
      if (a < 0) {
        continue;
      }
      ++selAll[k];
      if (flow.PassedThrough(kAnalysisSteps, k)) {
        ++selSignal[k];
      }
    }
    int iProton;
    int iPion;
    BestLambdaPair(reco, thFwd, Ep, xLMin, minRatio, mWin, iProton, iPion);
    if (iProton < 0) {
      continue;
    }

    // --- 4. Reconstructed and true bin; signal label from truth
    double xLReco = XL(reco.P(iProton) + reco.P(iPion));
    double xKReco = kinReco[mi].x / (1 - xLReco);
    int ix = FindBin(xb, xKReco);
    int iq = FindBin(qb, kinReco[mi].Q2);
    ++nSel;
    int lambdaOfP = ev.LambdaOf(mc[iProton], 2212);
    int lambdaOfPi = ev.LambdaOf(mc[iPion], -211);
    const bool samePair = lambdaOfP >= 0 && lambdaOfP == lambdaOfPi;
    const bool sig = samePair && InTrueRegion(ev, lambdaOfP, Ep, xLMin);
    nSelSig += sig;
    flow.passed[11] = sig && lambdaOfP == trueLambda;
    int jx = -1;
    int jq = -1;
    if (sig) {
      jx = FindBin(xb, kinTrue.x / (1 - XL(ev.P(lambdaOfP))));
      jq = FindBin(qb, kinTrue.Q2);
      if (jx >= 0 && jq >= 0) {
        trueInBin[jx * nq + jq] += 1;
      }
    }
    flow.passed[12] = iq >= 0;
    flow.passed[13] = ix >= 0;
    // selected events per step: 11 a candidate, 12 its Q2 inside the bins, 13 its x_K too
    std::vector<int> selectedSteps = {11};
    if (iq >= 0) {
      selectedSteps.push_back(12);
      if (ix >= 0) {
        selectedSteps.push_back(13);
      }
    }
    for (const int k : selectedSteps) {
      ++selAll[k];
      if (flow.PassedThrough(kAnalysisSteps, k)) {
        ++selSignal[k];
      }
    }
    if (ix < 0 || iq < 0) {
      ++nSelOut;
      continue;
    }
    int b = ix * nq + iq;
    (sig ? sigMC : bkgMC)[b] += 1;
    if (!sig) {
      if (samePair) {
        ++bkgOutsideInBins;
      } else {
        ++bkgWrongPairInBins;
      }
    }
    if (sig && jx == ix && jq == iq) {
      sameBin[b] += 1;
    }
  }

  // ===== Printout =====
  printf("%s\n", files);
  printf("method: %s\n", method);
  printf("scattered electron: %s\n", recoE ? "reconstructed without truth (largest-pT ReconstructedElectrons candidate)"
                                     : realE ? "realistic: largest-pT negative track with a position-matched ECal cluster, 0.9 <= E/p <= 1.2"
                                     : fixE ? "fixed reco: largest-pT negative track with E/p in the window, cluster: EICrecon's, else the ScFi cluster of its MC particle"
                                     : recoWinE ? "reco with an E/p window: largest-pT negative track with E/p in the window, EICrecon's cluster only"
                                             : "truth-matched track");
  if (windowE) {
    printf("  E/p window 0.9-%.2f; %s check: without the ScFi clusters and with 0.9-1.2 the same pick as \"reco\" in %ld of %ld events\n",
           winHi, fixE ? "fix" : "reco", nFixSame, nFixChecked);
  }
  printf("events %ld; nGen %.0f, sigma %.1f nb => L_MC = %.3f pb^-1; projection to %.0f fb^-1 (x %.0f)\n",
         nEv, nGen, sigmaNb, lumiMC / 1e3, lumi, scale);
  printf("selected (Lambda candidate, %.2g < y (DA or e, see method), y < %.2g, x_L > %.2g): %ld, signal %ld; outside the bins %ld\n",
         yMin, yMax, xLMin, nSel, nSelSig, nSelOut);
  printf("  x_K bin        Q2 bin      | MC S   B | expected S at %4.0f fb^-1 | stat. prec. | purity stability | MC stat.\n", lumi);
  double totS = 0;
  double totB = 0;
  std::vector<BinPoint> pts;
  for (int ix = 0; ix < nx; ++ix) {
    for (int iq = 0; iq < nq; ++iq) {
      int b = ix * nq + iq;
      totS += sigMC[b];
      totB += bkgMC[b];
      if (sigMC[b] + bkgMC[b] == 0) {
        continue;
      }
      double sigExp = sigMC[b] * scale;
      double bkgExp = bkgMC[b] * scale;
      double prec = sigMC[b] > 0 ? std::sqrt(sigExp + bkgExp) / sigExp : 0;
      double purity = sigMC[b] > 0 ? sameBin[b] / sigMC[b] : 0;
      double stability = trueInBin[b] > 0 ? sameBin[b] / trueInBin[b] : 0;
      double mcPrec = sigMC[b] > 0 ? 1 / std::sqrt(sigMC[b]) : 0;
      printf("  %5.3f-%5.3f  %5.0f-%-5.0f  | %4.0f %3.0f | %12.3g              | %8.3f %%  | %5.2f  %5.2f      | %5.0f %%\n",
             xb[ix], xb[ix + 1], qb[iq], qb[iq + 1], sigMC[b], bkgMC[b], sigExp, 100 * prec, purity, stability, 100 * mcPrec);
      if (sigMC[b] > 0) {
        pts.push_back({std::sqrt(xb[ix] * xb[ix + 1]), prec, mcPrec, iq});
      }
    }
  }
  double precTotal = totS > 0 ? std::sqrt((totS + totB) * scale) / (totS * scale) : 0;
  printf("total in bins: MC S %.0f B %.0f; expected S %.3g at %.0f fb^-1 (%.3g at 100 fb^-1); integrated stat. prec. %.4f %%\n",
         totS, totB, totS * scale, lumi, totS * scale * 100 / lumi, 100 * precTotal);
  printf("expected selected signal cross section: %.3g pb\n", totS / (lumiMC / 1e3));

  // --- Signal cutflow, in two tables on the same true signal Lambdas (step 0): detector (truth level, not cuts) and
  //     analysis selection (the real cuts, no truth; its last step / step 0 = total efficiency)
  auto Ratio = [&](int k, int j) {
    return cutflow[j] > 0 ? 100. * cutflow[k] / cutflow[j] : 0.;
  };
  const std::vector<std::string> stepNames = StepNames(minRatio, xLMin, mWin, xb, qb);
  auto PrintSequence = [&](const std::vector<int>& steps) {
    for (size_t i = 0; i < steps.size(); ++i) {
      const int k = steps[i];
      const double ofPrevious = i > 0 ? Ratio(k, steps[i - 1]) : 100.;
      printf("  %2d %-47s %9ld %8.1f%% %11.4g\n", k, stepNames[k].c_str(), cutflow[k], ofPrevious, cutflow[k] / (lumiMC / 1e3));
    }
  };
  const int last = kNSteps - 1;
  printf("signal cutflow (cross section = count / L_MC); all simulated events %ld = %.4g pb\n", nEv, nEv / (lumiMC / 1e3));
  printf(" detector (truth level, not cuts)                       events  of prev.  sigma [pb]\n");
  PrintSequence(kDetectorSteps);
  printf("    acceptance (1 / 0) %.1f %%, tracking efficiency (2 / 1) %.1f %%, acceptance x efficiency (2 / 0) %.1f %%\n",
         Ratio(1, 0), Ratio(2, 1), Ratio(2, 0));
  printf(" analysis selection (no truth), same true Lambdas        events  of prev.  sigma [pb]\n");
  PrintSequence(kAnalysisSteps);
  printf("    total efficiency (%d / 0) %.1f %%\n", last, Ratio(last, 0));
  printf("  background in the bins: %ld wrong pairings, %ld Lambdas generated outside the true region (moved in by resolution)\n",
         bkgWrongPairInBins, bkgOutsideInBins);
  printf("per-step candidates (events after the electron and y cuts with a pair passing the Lambda cuts so far; signal = the\n"
         "  signal cutflow, background = the other selected events)\n");
  printf("                                                     selected    signal  backgr.  purity\n");
  bool sameSignal = true;
  for (int k = kFirstPairStep; k < kNSteps; ++k) {
    const long background = selAll[k] - selSignal[k];
    const double purity = selAll[k] > 0 ? 100. * selSignal[k] / selAll[k] : 0.;
    printf("  %2d %-47s %9ld %9ld %8ld %6.1f%%\n", k, stepNames[k].c_str(), selAll[k], selSignal[k], background, purity);
    if (selSignal[k] != cutflow[k]) {
      sameSignal = false;
    }
  }
  printf("  check: signal per step = signal cutflow: %s\n", sameSignal ? "yes" : "NO");

  // ===== Output file: everything the figure needs =====
  // title: sample and beam from the file names (SampleTitle.h): Pythia8 or Sullivan, afterburner, beam energies
  const TString sample = kaontitle::Generator(fsn);
  const TString beam = kaontitle::Beam(fsn, Ep);
  TString geometry = fsn.Contains("_old_") ? ", old B0" : fsn.Contains("_new_") ? ", new B0" : "";
  TString options = TString(recoE ? ", reco e^{-}" : "") + (useE ? ", electron method" : "");
  if (fixE) {
    options = TString::Format(", fixed reco e^{-} (E/p 0.9-%.1f)", fixHi) + (useE ? ", electron method" : "");
  }
  if (recoWinE) {
    options = TString::Format(", reco e^{-} (E/p 0.9-%.1f)", recoHi) + (useE ? ", electron method" : "");
  }
  TString title = TString::Format("%s, %s%s, x_{L} > %.2g, %.2g < y_{%s}, y < %.2g%s: expected precision",
                                  sample.Data(), beam.Data(), geometry.Data(), xLMin, yMin, useE ? "e" : "DA", yMax, options.Data());
  // the bins with signal
  const int nPoints = pts.size();
  TVectorD pointXK(nPoints);
  TVectorD pointPrecision(nPoints);
  TVectorD pointMCPrecision(nPoints);
  TVectorD pointQ2Bin(nPoints);
  for (int i = 0; i < nPoints; ++i) {
    pointXK[i] = pts[i].xc;
    pointPrecision[i] = pts[i].prec;
    pointMCPrecision[i] = pts[i].mcprec;
    pointQ2Bin[i] = pts[i].iq;
  }
  TFile file(TString(outbase) + ".root", "RECREATE");
  TVectorD((int)xb.size(), xb.data()).Write("xKEdges");
  TVectorD((int)qb.size(), qb.data()).Write("q2Edges");
  pointXK.Write("pointXK");
  pointPrecision.Write("pointPrecision");
  pointMCPrecision.Write("pointMCPrecision");
  pointQ2Bin.Write("pointQ2Bin");
  TNamed("title", title.Data()).Write();
  TParameter<double>("lumi", lumi).Write();
  TParameter<double>("nEvents", nEv).Write();
  TParameter<double>("lumiMC", lumiMC).Write();
  TParameter<double>("totalSignalMC", totS).Write();
  file.Close();
}

}  // namespace

// ===== Main: fill or plot =====
void kaon_sensitivity(const char* mode, const char* input, const char* output, double nGen = 0, double sigmaNb = 484.,
                      double lumi = 10., double xLMin = 0.6, double yMin = 0.01, double yMax = 0.95,
                      double yHybrid = 0.05, double mWin = 0.010, double minRatio = 2.5,
                      const char* electron = "truth", const char* method = "hybrid",
                      const char* xKEdges = "", const char* q2Edges = "")
{
  if (TString(mode) == "fill") {
    if (nGen <= 0) {
      printf("fill needs nGen > 0 (number of generated events)\n");
      return;
    }
    Fill(input, output, nGen, sigmaNb, lumi, xLMin, yMin, yMax, yHybrid, mWin, minRatio, electron, method, xKEdges,
         q2Edges);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
