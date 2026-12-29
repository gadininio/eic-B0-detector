// kaon_ep_windows.C
//
// Which E/p window for scattered-electron candidates whose cluster comes from the barrel ScFi ("ScFi fix"), next to
// EICrecon's own clusters (2026-12-24, user: maybe a different window for the ScFi-fix clusters; look at the E/p per
// region and per kind of track-cluster association before choosing).
//
// Events: the band selection with the true e (as part (d) of kaon_band_diagnostics.C): a Lambda candidate (no truth)
// whose two tracks come from one true Lambda in the signal region, and 0.05 < y_e < 0.95 with the truth-matched
// scattered-electron track (InclusiveKinematicsElectron / ScatteredElectronsTruth, as "true e" of the band).
// Cluster of a negative ReconstructedParticles track, three kinds of association:
//   EICrecon   the first cluster EICrecon attached (by MC truth, MatchClusters: EcalEndcapN, the merged EcalBarrel or
//              EcalEndcapP clusters), as for EICrecon's ReconstructedElectrons
//   ScFi fix   tracks without an EICrecon cluster: the largest EcalBarrelScFiClusters cluster of the track's MC particle
//              (em::ScFiTruth of ElectronMatch.h; MC particle of the truth-matched track: MCScatteredElectrons, of the
//              others: ReconstructedChargedParticleAssociations, highest weight)
//   inclusive  the EICrecon cluster if there is one, else the ScFi-fix cluster
//   ScFi all   (since 2026-12-24, user: is the ScFi cluster better even where EICrecon attached one?) the largest
//              EcalBarrelScFiClusters cluster of the track's MC particle, for every track
//   sum        (the same date) EcalEndcapN + ScFi: the energy of the EICrecon cluster if it is an EcalEndcapN cluster,
//              plus that of the ScFi-all cluster (the merged barrel cluster is left out, as it holds the ScFi energy)
// Eta regions (head-on frame, electron beam along -z): endcap -4 < eta < -2, transition -2 < eta < -1.5, barrel
// -1.5 < eta < 1.3 (outside: only in "all").
// (1) E/p (E of the cluster, p = |track|) of the truth-matched track and of the other negative tracks of the same
//     events (each with a cluster of that kind), per association and per region of the track.
// (2) Window scan. Electron candidates: negative tracks with an EICrecon cluster and 0.9 <= E/p <= 1.2 (EICrecon's rule)
//     or with a ScFi-fix cluster and lo <= E/p <= hi; among them the one with the largest pT in the head-on frame
//     (PickElectron of KaonKin.h). lo = 0.8, 0.9; hi = 1.20-2.00 in steps of 0.05, 2.5, 3.0 (tables: 1.2, 1.4, ...,
//     2.0, 2.5, 3.0). The window is applied to the
//     ScFi-fix tracks of all regions ("all regions") or of one region only (the others keep 0.9-1.2). Outcome per event:
//     the truth-matched track picked, another track picked ("wrong"), none picked; per true-electron eta region and
//     per reconstructed x_K bin (band's bins, true e). Reference: no fix (EICrecon clusters only, = reco e).
//     Also (since 2026-12-24) the same scan of the EICrecon-cluster window without the ScFi fix, and of one common window
//     for the EICrecon and the ScFi-fix clusters (all regions; per true-electron region).
//     And two variants of the common window (same date): "ScFi in transition + barrel" (tracks of these regions use
//     their ScFi-all cluster, the inclusive one if they have none) and "sum in transition" (transition tracks use the
//     sum, barrel tracks the ScFi-all cluster, each the inclusive one if missing); endcap tracks keep the inclusive one.
// (3) (since 2026-12-27, user: the electron-identification figure of kaon_band_diagnostics.C for the large sample, with
//     the tracks without an EICrecon cluster split by whether a ScFi cluster exists) Fate of the truth-matched track
//     with EICrecon's reco e: picked; E/p in 0.9-1.2 but another track picked; EICrecon cluster with E/p < 0.9 or
//     > 1.2; no EICrecon cluster but a ScFi cluster; no cluster at all; track not among the negative tracks. Vs the
//     true electron eta, the true Q2 and the reconstructed x_K (true e, the slides' bins); table (e5) per region.
//     Association names since that date: "ScFi cluster only" (was "ScFi fix"), "fixed e" (was "inclusive").
// The selection functions (FindBin, BestLambdaPair, InTrueRegion) are copies of those of kaon_band_diagnostics.C.
//
// Two steps (mode):
//   fill: reads the events once, prints checks and saves the histograms to <output>.root (several fills of parts of the
//         sample can be added with hadd);
//   plot: draws the figures and prints the tables from that .root file only (seconds).
// Creates
//   fill: <output>.root
//   plot: <output>_ep.png/.pdf (E/p per association and region; mean E/p of the truth-matched track in each panel),
//         <output>_scan.png/.pdf (ScFi-fix window scan),
//         <output>_scaneic.png/.pdf (EICrecon-cluster window, no ScFi fix), <output>_scanboth.png/.pdf (one window
//         for both kinds of cluster), <output>_scanscfiall.png/.pdf (common window, ScFi cluster in transition +
//         barrel), <output>_scansum.png/.pdf (common window, sum in the transition), <output>_epkinds.png/.pdf (E/p of
//         the truth-matched track, EICrecon cluster / ScFi cluster only / fixed e overlaid, per region) and, for fills
//         since 2026-12-27, <output>_fate.png/.pdf (fate of the truth-matched track with EICrecon's reco e vs true eta,
//         true Q2 and reconstructed x_K); tables (e1)-(e5)
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/kaon_ep_windows.C+("fill","<files>","<outbase>")' > <outbase>.txt
//   root -l -b -q 'macros/kaon/kaon_ep_windows.C+("plot","<outbase>.root","<outbase>")'
// Arguments
//   mode               "fill" or "plot"
//   input              fill: comma-separated EICrecon output files or patterns, or "@<list>" = a text file with one
//                      file name per line (9x130 and old/new B0 from the file names); plot: the .root file of the fill
//   output             output name without extension
//   (fill only) xLMin, yMin, yMax, mWin, minRatio: as kaon_sensitivity.C (0.6, 0.05, 0.95, 0.010 GeV, 2.5)
// Needs the calorimeter collections (111k sample; batches 2 and 3 since their re-simulation of 2026-12-23).
// Do not load in the same ROOT session as kaon_sensitivity.C, kaon_kinematics.C or kaon_band_diagnostics.C.
#include "../common/LambdaB0.h"
#include "ElectronMatch.h"
#include "KaonKin.h"
#include "SampleTitle.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TGraph.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TH3D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TLine.h"
#include "TNamed.h"
#include "TObjString.h"
#include "TStyle.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {

// ===== Bins, regions, windows =====
const std::vector<double> kXKEdges = {0.001, 0.002, 0.004, 0.01, 0.02, 0.04, 0.1, 0.2, 0.4, 1};   // the band's
const int kNX = 9;           // x_K bins; index kNX = outside the bins
const double kQ2Min = 1;     // GeV2
const double kQ2Max = 500;   // GeV2
const double kEpMin = 0.9;   // EICrecon's electron window
const double kEpMax = 1.2;
const double kEpHistMax = 3;   // E/p histogram range (above: overflow)
const int kNEpBins = 150;

// eta regions (head-on frame); kOutside: eta < -4 or eta >= 1.3
enum ERegion { kEndcap, kTransition, kBarrel, kOutside, kNRegion };
const double kRegionEdges[kOutside + 1] = {-4.0, -2.0, -1.5, 1.3};
const char* const kRegionName[kNRegion + 1] = {"endcap, -4 < #eta < -2", "transition, -2 < #eta < -1.5",
                                               "barrel, -1.5 < #eta < 1.3", "outside", "all #eta"};
const char* const kRegionText[kNRegion + 1] = {"endcap", "transition", "barrel", "outside", "all eta"};

// kinds of track-cluster association
enum EAssoc { kAssocEICrecon, kAssocScFi, kAssocInclusive, kAssocScFiAll, kAssocSum, kNAssoc };
const char* const kAssocName[kNAssoc] = {"EICrecon cluster", "ScFi cluster only", "fixed e", "ScFi, all tracks",
                                         "EcalEndcapN + ScFi"};   // "ScFi fix", "inclusive" before 2026-12-27

// x_K bins of the slides (B. Fraisse et al., Lehigh 2026, slide 19) for the electron-fate figure
const std::vector<double> kXKSlide = {0.001, 0.002, 0.004, 0.01, 0.02, 0.04, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8,
                                      0.9, 1};

// fate of the truth-matched electron track with EICrecon's reco e (band-selected events; since 2026-12-27)
enum EFate { kFateNoTrack, kFateNoCluster, kFateScFiOnly, kFateLow, kFateHigh, kFateNotPicked, kFatePicked, kNFate };
const char* const kFateName[kNFate] = {"track not among the negative tracks", "no cluster at all",
                                       "no EICrecon cluster, ScFi cluster", "EICrecon cluster, E/p < 0.9",
                                       "EICrecon cluster, E/p > 1.2", "E/p in 0.9-1.2, not picked",
                                       "picked (reco e^{-})"};
const char* const kFateText[kNFate] = {"no track", "no cluster", "ScFi only", "E/p<0.9", "E/p>1.2", "not picked",
                                       "picked"};
const int kFateColor[kNFate] = {kGray + 2, kRed + 1, kOrange + 3, kOrange + 1, kMagenta + 1, kGreen + 2, kBlue + 1};
const int kNFateEta = 22;   // true-electron eta bins of 0.25 in -4 to 1.5
const double kFateEtaMin = -4;
const double kFateEtaMax = 1.5;
const int kNFateQ2 = 18;    // true Q2 bins, logarithmic in kQ2Min-kQ2Max

// windows of the ScFi-fix clusters
const int kNLo = 2;
const double kLo[kNLo] = {0.8, 0.9};
const int kNUp = 19;   // 1.20-2.00 in steps of 0.05, then 2.5 and 3.0 (since 2026-12-24; before: 1.2, 1.4, ..., 2.0, 2.5, 3.0)
const double kUp[kNUp] = {1.20, 1.25, 1.30, 1.35, 1.40, 1.45, 1.50, 1.55, 1.60, 1.65,
                          1.70, 1.75, 1.80, 1.85, 1.90, 1.95, 2.00, 2.5, 3.0};

// upper edges shown in the tables (all of them in Figure 2)
bool InTable(int u)
{
  const double table[7] = {1.2, 1.4, 1.6, 1.8, 2.0, 2.5, 3.0};
  for (double t : table) {
    if (std::fabs(kUp[u] - t) < 1e-6) {
      return true;
    }
  }
  return false;
}

// scans: the ScFi-fix window in all regions, or in one region (the others keep kEpMin-kEpMax)
const int kNScan = 4;
const char* const kScanName[kNScan] = {"all regions", "endcap only", "transition only", "barrel only"};

// kinds of window scan (Figures 2-6; since 2026-12-24): the ScFi-fix window (EICrecon clusters keep kEpMin-kEpMax),
// the EICrecon-cluster window (no ScFi fix), one common window for both kinds of cluster, and the common window with
// the ScFi cluster in the transition and barrel or with the sum in the transition ("all regions" each)
enum EScanKind { kKindScFi, kKindEic, kKindBoth, kKindScFiAll, kKindSum, kNKind };
const char* const kKindHist[kNKind] = {"scan_0", "scanEic", "scanBoth", "scanScFiAll", "scanSum"};
const char* const kKindAxis[kNKind] = {"upper edge of the ScFi-fix E/p window",
                                       "upper edge of the EICrecon-cluster E/p window",
                                       "upper edge of the common E/p window",
                                       "upper edge of the common E/p window",
                                       "upper edge of the common E/p window"};
const char* const kKindTitle[kNKind] = {
    "ScFi-fix E/p window (all regions; EICrecon clusters keep 0.9-1.2)",
    "EICrecon-cluster E/p window (no ScFi fix)",
    "one E/p window for the EICrecon and the ScFi-fix clusters",
    "one E/p window; transition and barrel tracks use their ScFi cluster (else EICrecon)",
    "one E/p window; transition: EcalEndcapN + ScFi energy, barrel: ScFi cluster (else EICrecon)"};
const char* const kKindSuffix[kNKind] = {"_scan", "_scaneic", "_scanboth", "_scanscfiall", "_scansum"};
const char* const kKindName[kNKind] = {"ScFi-fix window (EICrecon 0.9-1.2)", "EICrecon window (no ScFi fix)",
                                       "common window (EICrecon + ScFi fix)",
                                       "common window, ScFi cluster in transition + barrel",
                                       "common window, EcalEndcapN + ScFi in transition, ScFi in barrel"};

// outcome of the electron pick
enum EOutcome { kRight, kWrong, kNone, kNOutcome };
const char* const kOutcomeName[kNOutcome] = {"electron picked", "wrong track picked", "nothing picked"};

// ===== Selection (copies of kaon_band_diagnostics.C) =====
// index of the bin of v between the edges, -1 outside
int FindBin(const std::vector<double>& edges, double v)
{
  for (size_t i = 0; i + 1 < edges.size(); ++i) {
    if (v >= edges[i] && v < edges[i + 1]) {
      return (int)i;
    }
  }
  return -1;
}

// Lambda candidate without truth: the forward (+,-) pair closest to the Lambda mass (see kaon_sensitivity.C)
void BestLambdaPair(lb0::RecoEvent& reco, double thFwd, double Ep, double xLMin, double minRatio, double mWin,
                    int& iProton, int& iPion)
{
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
      const double dm = std::fabs((vp + vpi).M() - lb0::kMassLambda);
      if (dm < bestDm) {
        bestDm = dm;
        iProton = a;
        iPion = b;
      }
    }
  }
}

// True region of the signal: a Lambda generated at 5.5-20 mrad from the proton beam with true x_L > xLMin
bool InTrueRegion(lb0::MCEvent& ev, int lambdaIndex, double Ep, double xLMin)
{
  const TVector3 pBeamFrame = lb0::BeamFrame(ev.P(lambdaIndex));
  const double thetaMrad = pBeamFrame.Theta() * 1000;
  return thetaMrad >= 5.5 && thetaMrad <= 20 && pBeamFrame.Z() / Ep >= xLMin;
}

// ===== Tracks and the electron pick =====
// eta region of a track (head-on frame)
int Region(double eta)
{
  for (int k = 0; k < kOutside; ++k) {
    if (eta >= kRegionEdges[k] && eta < kRegionEdges[k + 1]) {
      return k;
    }
  }
  return kOutside;
}

// a negative ReconstructedParticles track of a selected event
struct Track {
  bool truth = false;    // the truth-matched scattered-electron track
  int region = kOutside;
  double pt = 0;         // pT in the head-on frame (the pick's ordering)
  double epEic = -1;     // E/p with the EICrecon cluster (-1: none)
  double epScFi = -1;    // E/p with the ScFi-fix cluster (-1: none, or the track has an EICrecon cluster)
  double epScFiAll = -1; // E/p with the largest ScFi cluster of the track's MC particle (-1: none)
  double epSum = -1;     // E/p with EcalEndcapN (if that is the EICrecon cluster) + ScFi-all energy (-1: neither)
};

// E/p of the track for association a (-1: no cluster of that kind)
double TrackEp(const Track& t, int a)
{
  if (a == kAssocEICrecon) {
    return t.epEic;
  }
  if (a == kAssocScFi) {
    return t.epScFi;
  }
  if (a == kAssocScFiAll) {
    return t.epScFiAll;
  }
  if (a == kAssocSum) {
    return t.epSum;
  }
  return t.epEic >= 0 ? t.epEic : t.epScFi;
}

// is the track an electron candidate? EICrecon cluster: kEpMin-kEpMax; ScFi-fix cluster (only if withFix): [lo, hi] in
// the regions of the scan, kEpMin-kEpMax elsewhere
bool IsCandidate(const Track& t, bool withFix, int scan, double lo, double hi)
{
  if (t.epEic >= 0) {
    return t.epEic >= kEpMin && t.epEic <= kEpMax;
  }
  if (!withFix || t.epScFi < 0) {
    return false;
  }
  const bool scanned = scan == 0 || t.region == scan - 1;
  if (!scanned) {
    return t.epScFi >= kEpMin && t.epScFi <= kEpMax;
  }
  return t.epScFi >= lo && t.epScFi <= hi;
}

// index (in tracks) of the picked electron: the candidate with the largest head-on pT; -1 if none
int Pick(const std::vector<Track>& tracks, bool withFix, int scan, double lo, double hi)
{
  int best = -1;
  for (size_t i = 0; i < tracks.size(); ++i) {
    if (!IsCandidate(tracks[i], withFix, scan, lo, hi)) {
      continue;
    }
    if (best < 0 || tracks[i].pt > tracks[best].pt) {
      best = (int)i;
    }
  }
  return best;
}

// E/p used by the scans kKindEic-kKindSum (-1: no cluster): kKindEic the EICrecon cluster; kKindBoth the inclusive
// one; kKindScFiAll the ScFi-all cluster in the transition and barrel; kKindSum the sum in the transition and the
// ScFi-all cluster in the barrel; otherwise, or if that cluster is missing, the inclusive one
double KindEp(const Track& t, int kind)
{
  if (kind == kKindEic) {
    return t.epEic;
  }
  const bool transition = t.region == kTransition;
  const bool barrel = t.region == kBarrel;
  if (kind == kKindScFiAll && (transition || barrel) && t.epScFiAll >= 0) {
    return t.epScFiAll;
  }
  if (kind == kKindSum && transition && t.epSum >= 0) {
    return t.epSum;
  }
  if (kind == kKindSum && barrel && t.epScFiAll >= 0) {
    return t.epScFiAll;
  }
  return TrackEp(t, kAssocInclusive);
}

// candidate of the scans kKindEic-kKindSum: its E/p of that kind in [lo, hi]
bool IsCandidateKind(const Track& t, int kind, double lo, double hi)
{
  const double ep = KindEp(t, kind);
  return ep >= 0 && ep >= lo && ep <= hi;
}

// the pick of those scans: the candidate with the largest head-on pT; -1 if none
int PickKind(const std::vector<Track>& tracks, int kind, double lo, double hi)
{
  int best = -1;
  for (size_t i = 0; i < tracks.size(); ++i) {
    if (!IsCandidateKind(tracks[i], kind, lo, hi)) {
      continue;
    }
    if (best < 0 || tracks[i].pt > tracks[best].pt) {
      best = (int)i;
    }
  }
  return best;
}

int Outcome(const std::vector<Track>& tracks, int picked)
{
  if (picked < 0) {
    return kNone;
  }
  return tracks[picked].truth ? kRight : kWrong;
}

// fate (EFate) of the truth-matched track with EICrecon's reco e; eicPicked: EICrecon's pick is that track
int Fate(const std::vector<Track>& tracks, bool eicPicked)
{
  if (eicPicked) {
    return kFatePicked;
  }
  for (const Track& t : tracks) {
    if (!t.truth) {
      continue;
    }
    if (t.epEic < 0) {
      return t.epScFiAll >= 0 ? kFateScFiOnly : kFateNoCluster;
    }
    if (t.epEic < kEpMin) {
      return kFateLow;
    }
    if (t.epEic > kEpMax) {
      return kFateHigh;
    }
    return kFateNotPicked;
  }
  return kFateNoTrack;
}

// logarithmic bin edges from lo to hi
std::vector<double> LogEdges(int n, double lo, double hi)
{
  std::vector<double> edges;
  for (int i = 0; i <= n; ++i) {
    edges.push_back(lo * std::pow(hi / lo, (double)i / n));
  }
  return edges;
}

// energy of cluster idx of collection col (-1: another collection or out of range)
double ClusterEnergy(unsigned int col, int idx, const TTreeReaderArray<float>& eN, const TTreeReaderArray<float>& eB,
                     const TTreeReaderArray<float>& eP)
{
  if (col == em::kColEcalN && idx >= 0 && idx < (int)eN.GetSize()) {
    return eN[idx];
  }
  if (col == em::kColEcalB && idx >= 0 && idx < (int)eB.GetSize()) {
    return eB[idx];
  }
  if (col == em::kColEcalP && idx >= 0 && idx < (int)eP.GetSize()) {
    return eP[idx];
  }
  return -1;
}

// input files: comma-separated names or patterns; "@<list>" = one name per line in the text file <list>
std::vector<TString> ExpandInputs(const TString& input)
{
  std::vector<TString> out;
  for (auto* o : *input.Tokenize(",")) {
    const TString tok = ((TObjString*)o)->GetString();
    if (!tok.BeginsWith("@")) {
      out.push_back(tok);
      continue;
    }
    std::ifstream list(TString(tok(1, tok.Length() - 1)).Data());
    std::string line;
    while (std::getline(list, line)) {
      if (!line.empty()) {
        out.push_back(line.c_str());
      }
    }
  }
  return out;
}

// ===== Histograms of the fill =====
struct Histos {
  TH2D* ep[kNAssoc][2];       // E/p (x) vs track region (y); [a][0] truth-matched track, [a][1] other negative tracks
  TH3D* scan[kNScan][kNLo];   // upper edge index (x) x true-electron region (y) x outcome (z)
  TH3D* scanXK[kNLo];         // "all regions" scan: upper edge index x reconstructed x_K bin (kNX = outside) x outcome
  TH3D* scanKind[kNKind][kNLo];   // scans kKindEic-kKindSum ([kKindScFi]: unused, = scan[0]): upper edge index x
                                  // true-electron region x outcome
  TH2D* base;                 // no fix: true-electron region x outcome
  TH2D* baseXK;               // no fix: reconstructed x_K bin x outcome
  TH1D* counts;               // bin 1: events read, 2: band-selected events, 3: pick without fix = EICrecon's reco e
  TH2D* fateEta;              // fate of the truth-matched track (y) vs true electron eta (head-on frame)
  TH2D* fateQ2;               // the same vs true Q2
  TH2D* fateXK;               // the same vs reconstructed x_K (true e, slide bins; Q2 in kQ2Min-kQ2Max)

  Histos()
  {
    TH1::AddDirectory(false);
    const std::vector<double> q2Edges = LogEdges(kNFateQ2, kQ2Min, kQ2Max);
    fateEta = new TH2D("fateEta", ";#eta of the true scattered e^{-};fate", kNFateEta, kFateEtaMin, kFateEtaMax, kNFate,
                       0, kNFate);
    fateQ2 = new TH2D("fateQ2", ";Q^{2} (true) [GeV^{2}];fate", kNFateQ2, q2Edges.data(), kNFate, 0, kNFate);
    fateXK = new TH2D("fateXK", ";x_{K} (reconstructed, true e^{-});fate", (int)kXKSlide.size() - 1, kXKSlide.data(),
                      kNFate, 0, kNFate);
    for (int a = 0; a < kNAssoc; ++a) {
      for (int w = 0; w < 2; ++w) {
        ep[a][w] = new TH2D(TString::Format("ep_%d_%d", a, w), ";E_{cluster} / p_{track};region", kNEpBins, 0,
                            kEpHistMax, kNRegion, 0, kNRegion);
      }
    }
    for (int s = 0; s < kNScan; ++s) {
      for (int l = 0; l < kNLo; ++l) {
        scan[s][l] = new TH3D(TString::Format("scan_%d_%d", s, l), "", kNUp, 0, kNUp, kNRegion, 0, kNRegion,
                              kNOutcome, 0, kNOutcome);
      }
    }
    for (int l = 0; l < kNLo; ++l) {
      scanXK[l] = new TH3D(TString::Format("scanXK_%d", l), "", kNUp, 0, kNUp, kNX + 1, 0, kNX + 1, kNOutcome, 0,
                           kNOutcome);
      scanKind[kKindScFi][l] = nullptr;
      for (int kind = kKindEic; kind < kNKind; ++kind) {
        scanKind[kind][l] = new TH3D(TString::Format("%s_%d", kKindHist[kind], l), "", kNUp, 0, kNUp, kNRegion, 0,
                                     kNRegion, kNOutcome, 0, kNOutcome);
      }
    }
    base = new TH2D("base", "", kNRegion, 0, kNRegion, kNOutcome, 0, kNOutcome);
    baseXK = new TH2D("baseXK", "", kNX + 1, 0, kNX + 1, kNOutcome, 0, kNOutcome);
    counts = new TH1D("counts", "", 3, 0, 3);
  }

  void Write()
  {
    for (int a = 0; a < kNAssoc; ++a) {
      ep[a][0]->Write();
      ep[a][1]->Write();
    }
    for (int s = 0; s < kNScan; ++s) {
      for (int l = 0; l < kNLo; ++l) {
        scan[s][l]->Write();
      }
    }
    for (int l = 0; l < kNLo; ++l) {
      scanXK[l]->Write();
      for (int kind = kKindEic; kind < kNKind; ++kind) {
        scanKind[kind][l]->Write();
      }
    }
    base->Write();
    baseXK->Write();
    counts->Write();
    fateEta->Write();
    fateQ2->Write();
    fateXK->Write();
  }
};

// ===== Fill =====
void Fill(const char* input, const char* outbase, double xLMin, double yMin, double yMax, double mWin, double minRatio)
{
  using namespace lb0;
  using namespace kk;
  const double thFwd = 30;   // mrad
  const std::vector<TString> files = ExpandInputs(input);
  if (files.empty()) {
    printf("no input files in %s\n", input);
    return;
  }
  const TString first = files[0];
  const double Ep = first.Contains("9x130") ? 130 : 275;
  auto XL = [&](const TVector3& p) {
    return BeamFrame(p).Z() / Ep;
  };
  const std::vector<double> q2b = {kQ2Min, kQ2Max};

  // ===== Input =====
  TChain* ch = new TChain("events");
  for (const TString& f : files) {
    ch->Add(f);
  }
  printf("%zu input entries (%s ...), %d files\n", files.size(), first.Data(), ch->GetListOfFiles()->GetEntries());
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
  TTreeReaderArray<unsigned int> clBeg(r, "ReconstructedParticles.clusters_begin");
  TTreeReaderArray<unsigned int> clEnd(r, "ReconstructedParticles.clusters_end");
  TTreeReaderArray<int> clIdx(r, "_ReconstructedParticles_clusters.index");
  TTreeReaderArray<unsigned int> clCol(r, "_ReconstructedParticles_clusters.collectionID");
  TTreeReaderArray<float> eEcalN(r, "EcalEndcapNClusters.energy");
  TTreeReaderArray<float> eEcalB(r, "EcalBarrelClusters.energy");
  TTreeReaderArray<float> eEcalP(r, "EcalEndcapPClusters.energy");
  TTreeReaderArray<int> eleIdx(r, "ReconstructedElectrons_objIdx.index");
  em::ScFiTruth scfi(r);

  Histos h;
  long nEv = 0;
  long nSel = 0;
  long nNoRpMatch = 0;     // truth-matched track not found in ReconstructedParticles
  long nBaseSame = 0;      // pick without fix = EICrecon's PickElectron on ReconstructedElectrons
  long nTracks[kNAssoc][kNRegion] = {};

  // ===== Event loop =====
  while (r.Next()) {
    ++nEv;
    // --- 0. True kinematics
    TLorentzVector eb;
    TLorentzVector pb;
    TrueBeams(ev, kMassProton, eb, pb);
    if (!mcScat.GetSize() || mcScat[0] < 0) {
      continue;
    }
    const int im = mcScat[0];
    TLorentzVector et;
    et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kMassElectron);
    const Kin kinTrue = Invariant(eb, pb, et);
    if (!kinTrue.ok) {
      continue;
    }
    const TLorentzRotation toHeadOn = HeadOnFrame(eb, pb);
    TLorentzVector ebHeadOn = eb;
    ebHeadOn.Transform(toHeadOn);
    const double Ee = ebHeadOn.E();
    const double s = (eb + pb).M2();
    TLorentzVector etHeadOn = et;
    etHeadOn.Transform(toHeadOn);
    const int regionTrue = Region(etHeadOn.Eta());

    // --- 1. Truth-matched electron track
    const bool hasTruthTrack = scatIdx.GetSize() && scatIdx[0] >= 0 && scatIdx[0] < reco.N() &&
                               scatCol[0] == kColRecoCharged;
    if (!hasTruthTrack) {
      continue;
    }
    const TVector3 eTruth = reco.P(scatIdx[0]);

    // --- 2. Lambda candidate (no truth) from one true Lambda in the signal region
    const std::vector<int> mc = reco.BestMC();
    int iProton;
    int iPion;
    BestLambdaPair(reco, thFwd, Ep, xLMin, minRatio, mWin, iProton, iPion);
    if (iProton < 0) {
      continue;
    }
    const int lambdaOfP = ev.LambdaOf(mc[iProton], 2212);
    const int lambdaOfPi = ev.LambdaOf(mc[iPion], -211);
    if (!(lambdaOfP >= 0 && lambdaOfP == lambdaOfPi && InTrueRegion(ev, lambdaOfP, Ep, xLMin))) {
      continue;
    }
    const double xLReco = XL(reco.P(iProton) + reco.P(iPion));

    // --- 3. Band selection with the true e
    double sigmaH = 0;
    double sumPx = 0;
    double sumPy = 0;
    HadronicSums(rpx, rpy, rpz, rpE, eTruth, toHeadOn, sigmaH, sumPx, sumPy);
    TLorentzVector er;
    er.SetVectM(eTruth, kMassElectron);
    er.Transform(toHeadOn);
    Kin kinReco[kNM];
    Methods(er, sigmaH, std::hypot(sumPx, sumPy), Ee, s, 0.05, kinReco);
    if (!kinReco[kE].ok || kinReco[kE].y < yMin || kinReco[kE].y > yMax) {
      continue;
    }
    ++nSel;
    const double xKReco = kinReco[kE].x / (1 - xLReco);
    const int ix = FindBin(kXKEdges, xKReco);
    const int iq = FindBin(q2b, kinReco[kE].Q2);
    const int col = (ix >= 0 && iq >= 0) ? ix : kNX;

    // --- 4. Negative tracks with their clusters
    std::vector<Track> tracks;
    bool foundTruth = false;
    for (int k = 0; k < (int)rpx.GetSize(); ++k) {
      if (rq[k] >= 0) {
        continue;
      }
      const TVector3 p(rpx[k], rpy[k], rpz[k]);
      Track t;
      t.truth = (p - eTruth).Mag() < 1e-4 * eTruth.Mag();
      foundTruth = foundTruth || t.truth;
      TLorentzVector v;
      v.SetVectM(p, kMassElectron);
      v.Transform(toHeadOn);
      t.region = Region(v.Eta());
      t.pt = v.Pt();
      double eEic = -1;
      bool eicIsEndcapN = false;
      if (clEnd[k] > clBeg[k]) {
        eEic = ClusterEnergy(clCol[clBeg[k]], clIdx[clBeg[k]], eEcalN, eEcalB, eEcalP);
        eicIsEndcapN = clCol[clBeg[k]] == em::kColEcalN && eEic >= 0;
        t.epEic = eEic >= 0 ? eEic / p.Mag() : -1;
      }
      // MC particle of the track: the scattered electron for the truth-matched track, else the charged particle's
      // best association (matched by momentum)
      int mck = t.truth ? im : -1;
      for (int c = 0; c < reco.N() && mck < 0; ++c) {
        if ((reco.P(c) - p).Mag() < 1e-4 * p.Mag()) {
          mck = mc[c];
        }
      }
      const double eScFi = scfi.Energy(mck);
      t.epScFiAll = eScFi > 0 ? eScFi / p.Mag() : -1;
      if (t.epEic < 0) {
        t.epScFi = t.epScFiAll;
      }
      const double eSum = (eicIsEndcapN ? eEic : 0) + (eScFi > 0 ? eScFi : 0);
      t.epSum = eSum > 0 ? eSum / p.Mag() : -1;
      tracks.push_back(t);
    }
    if (!foundTruth) {
      ++nNoRpMatch;
    }

    // --- 5. (1) E/p per association and track region
    for (const Track& t : tracks) {
      for (int a = 0; a < kNAssoc; ++a) {
        const double ep = TrackEp(t, a);
        if (ep < 0) {
          continue;
        }
        h.ep[a][t.truth ? 0 : 1]->Fill(ep, t.region + 0.5);
        if (t.truth) {
          ++nTracks[a][t.region];
        }
      }
    }

    // --- 6. (2) Electron pick: no fix (reference) and the window scans
    const int basePick = Pick(tracks, false, 0, 0, 0);
    const int baseOut = Outcome(tracks, basePick);
    h.base->Fill(regionTrue + 0.5, baseOut + 0.5);
    h.baseXK->Fill(col + 0.5, baseOut + 0.5);
    const int eicPick = PickElectron(eleIdx, rpx, rpy, rpz, rq, toHeadOn);
    const bool eicTruth = eicPick >= 0 && (TVector3(rpx[eicPick], rpy[eicPick], rpz[eicPick]) - eTruth).Mag() <
                                              1e-4 * eTruth.Mag();
    const int eicOut = eicPick < 0 ? kNone : eicTruth ? kRight : kWrong;
    if (eicOut == baseOut) {
      ++nBaseSame;
    }
    const int fate = Fate(tracks, eicTruth);
    h.fateEta->Fill(etHeadOn.Eta(), fate + 0.5);
    h.fateQ2->Fill(kinTrue.Q2, fate + 0.5);
    if (iq >= 0) {
      h.fateXK->Fill(xKReco, fate + 0.5);
    }
    for (int sc = 0; sc < kNScan; ++sc) {
      for (int l = 0; l < kNLo; ++l) {
        for (int u = 0; u < kNUp; ++u) {
          const int out = Outcome(tracks, Pick(tracks, true, sc, kLo[l], kUp[u]));
          h.scan[sc][l]->Fill(u + 0.5, regionTrue + 0.5, out + 0.5);
          if (sc == 0) {
            h.scanXK[l]->Fill(u + 0.5, col + 0.5, out + 0.5);
            for (int kind = kKindEic; kind < kNKind; ++kind) {
              const int outKind = Outcome(tracks, PickKind(tracks, kind, kLo[l], kUp[u]));
              h.scanKind[kind][l]->Fill(u + 0.5, regionTrue + 0.5, outKind + 0.5);
            }
          }
        }
      }
    }
  }

  // ===== Printout =====
  printf("events %ld; band-selected with the true e %ld\n", nEv, nSel);
  printf("checks: truth-matched track not among the negative ReconstructedParticles %ld; pick without fix = EICrecon's "
         "reco e (same outcome) in %ld of %ld events\n", nNoRpMatch, nBaseSame, nSel);
  printf("truth-matched tracks with a cluster, per association and track region:\n");
  for (int a = 0; a < kNAssoc; ++a) {
    printf("  %-18s", kAssocName[a]);
    for (int k = 0; k < kNRegion; ++k) {
      printf("  %s %ld", kRegionText[k], nTracks[a][k]);
    }
    printf("\n");
  }

  // ===== Output file =====
  h.counts->SetBinContent(1, nEv);
  h.counts->SetBinContent(2, nSel);
  h.counts->SetBinContent(3, nBaseSame);
  const TString geometry = first.Contains("_old_") ? "old B0" : first.Contains("_new_") ? "new B0" : "";
  const TString title = TString::Format("%s, %s, %s, x_{L} > %.2g, %.2g < y_{e} < %.2g",
                                        kaontitle::Generator(first).Data(), kaontitle::Beam(first, Ep).Data(),
                                        geometry.Data(), xLMin, yMin, yMax);
  TFile file(TString(outbase) + ".root", "RECREATE");
  h.Write();
  TNamed("title", title.Data()).Write();
  file.Close();
}

// ===== Plot =====
// projection of an E/p histogram on one region (kNRegion: all), with the overflow
TH1D* EpProjection(TH2D* h, int region, const char* name)
{
  const int b1 = region < kNRegion ? region + 1 : 1;
  const int b2 = region < kNRegion ? region + 1 : kNRegion;
  return h->ProjectionX(name, b1, b2);
}

// fraction (0-1) of the window [lo, hi] in an E/p projection, with the overflow in the total
double EpFraction(TH1D* p, double lo, double hi)
{
  const double total = p->Integral(0, p->GetNbinsX() + 1);
  if (total <= 0) {
    return 0;
  }
  const int b1 = p->GetXaxis()->FindBin(lo + 1e-6);
  const int b2 = hi >= kEpHistMax ? p->GetNbinsX() : p->GetXaxis()->FindBin(hi - 1e-6);
  return p->Integral(b1, b2) / total;
}

// Figure 1 panel: E/p of the truth-matched and of the other negative tracks, association a, region (kNRegion: all)
void DrawEpPanel(TFile* f, int a, int region, std::vector<TObject*>& keep)
{
  TH1D* pt = EpProjection(f->Get<TH2D>(TString::Format("ep_%d_0", a)), region,
                          TString::Format("ept_%d_%d", a, region));
  TH1D* po = EpProjection(f->Get<TH2D>(TString::Format("ep_%d_1", a)), region,
                          TString::Format("epo_%d_%d", a, region));
  keep.push_back(pt);
  keep.push_back(po);
  const double nT = pt->Integral(0, pt->GetNbinsX() + 1);
  const double nO = po->Integral(0, po->GetNbinsX() + 1);
  const double meanT = pt->GetMean();   // within 0-kEpHistMax (overflow left out)
  pt->Rebin(2);
  po->Rebin(2);
  gPad->SetLogy();
  gPad->SetLeftMargin(0.14);
  gPad->SetRightMargin(0.03);
  const double yMax = std::max(1.0, std::max(pt->GetMaximum(), po->GetMaximum())) * 5;
  pt->SetTitle(TString::Format("%s, %s;E_{cluster} / p_{track};tracks / 0.04", kAssocName[a], kRegionName[region]));
  pt->SetMinimum(0.5);
  pt->SetMaximum(yMax);
  pt->SetLineColor(kBlack);
  pt->SetLineWidth(2);
  pt->GetXaxis()->SetTitleSize(0.05);
  pt->GetYaxis()->SetTitleSize(0.05);
  pt->Draw("HIST");
  po->SetLineColor(kRed + 1);
  po->SetLineWidth(2);
  po->Draw("HIST same");
  for (double cut : {kEpMin, kEpMax}) {
    TLine* l = new TLine(cut, 0.5, cut, yMax);
    l->SetLineStyle(2);
    l->SetLineColor(kGray + 2);
    l->Draw();
    keep.push_back(l);
  }
  TLegend* lg = new TLegend(0.36, 0.74, 0.99, 0.89);
  lg->SetBorderSize(0);
  lg->SetFillStyle(0);
  lg->SetTextSize(0.038);
  lg->AddEntry(pt, TString::Format("truth-matched e^{-} track (%.0f)", nT), "l");
  lg->AddEntry(po, TString::Format("other negative tracks (%.0f)", nO), "l");
  lg->Draw();
  keep.push_back(lg);
  if (nT > 0) {
    TLatex* tm = new TLatex(0.62, 0.66, TString::Format("#LT E/p #GT = %.2f", meanT));
    tm->SetNDC();
    tm->SetTextSize(0.05);
    tm->Draw();
    keep.push_back(tm);
  }
}

// Figure 7 panel: E/p of the truth-matched track per association (EICrecon cluster, ScFi cluster only, fixed e),
// region (kNRegion: all), overlaid; mean within 0-kEpHistMax in the legend
void DrawEpKindsPanel(TFile* f, int region, std::vector<TObject*>& keep)
{
  const int assoc[3] = {kAssocEICrecon, kAssocScFi, kAssocInclusive};
  const int color[3] = {kBlue + 1, kRed + 1, kBlack};
  const int width[3] = {2, 2, 3};
  const int style[3] = {1, 1, 2};
  std::vector<TH1D*> hs;
  double yMax = 1;
  for (int i = 0; i < 3; ++i) {
    TH1D* p = EpProjection(f->Get<TH2D>(TString::Format("ep_%d_0", assoc[i])), region,
                           TString::Format("epk_%d_%d", assoc[i], region));
    p->Rebin(2);
    yMax = std::max(yMax, p->GetMaximum());
    hs.push_back(p);
    keep.push_back(p);
  }
  gPad->SetLogy();
  gPad->SetLeftMargin(0.14);
  gPad->SetRightMargin(0.03);
  TLegend* lg = new TLegend(0.27, 0.66, 0.99, 0.89);
  lg->SetBorderSize(0);
  lg->SetFillStyle(0);
  lg->SetTextSize(0.042);
  lg->SetHeader("cluster (tracks; mean E/p)");
  keep.push_back(lg);
  for (int i = 0; i < 3; ++i) {
    TH1D* p = hs[i];
    const double n = p->Integral(0, p->GetNbinsX() + 1);
    if (i == 0) {
      p->SetTitle(TString::Format("%s;E_{cluster} / p_{track};tracks / 0.04", kRegionName[region]));
      p->SetMinimum(0.5);
      p->SetMaximum(yMax * 40);
      p->GetXaxis()->SetTitleSize(0.055);
      p->GetYaxis()->SetTitleSize(0.055);
    }
    p->SetLineColor(color[i]);
    p->SetLineWidth(width[i]);
    p->SetLineStyle(style[i]);
    p->Draw(i == 0 ? "HIST" : "HIST same");
    const TString mean = n > 0 ? TString::Format("; %.2f", p->GetMean()) : TString("");
    lg->AddEntry(p, TString::Format("%s (%.0f%s)", kAssocName[assoc[i]], n, mean.Data()), "l");
  }
  for (double cut : {kEpMin, kEpMax, 1.6}) {
    TLine* l = new TLine(cut, 0.5, cut, yMax * 2);
    l->SetLineStyle(cut > kEpMax + 0.1 ? 3 : 2);
    l->SetLineColor(kGray + 2);
    l->Draw();
    keep.push_back(l);
  }
  lg->Draw();
}

// Figure 8 panel: fate of the truth-matched track (fractions of the band-selected events per bin) vs the x variable of
// the fate histogram; logX for Q2 and x_K; eta: region edges drawn (dashed; the slides add the names)
void DrawFatePanel(TH2D* h, bool logX, bool etaRegions, std::vector<TObject*>& keep)
{
  gPad->SetLeftMargin(0.13);
  gPad->SetRightMargin(0.03);
  gPad->SetBottomMargin(0.14);
  gPad->SetLogx(logX);
  const int nx = h->GetNbinsX();
  TH1D* frame = h->ProjectionX(TString::Format("%s_frame", h->GetName()));
  frame->Reset();
  frame->SetTitle(TString::Format(";%s;fraction of the events", h->GetXaxis()->GetTitle()));
  frame->SetMinimum(0);
  frame->SetMaximum(1.08);
  frame->GetXaxis()->SetTitleSize(0.055);
  frame->GetYaxis()->SetTitleSize(0.055);
  frame->GetXaxis()->SetLabelSize(0.045);
  frame->GetYaxis()->SetLabelSize(0.045);
  frame->SetLineColor(0);
  if (etaRegions) {
    frame->GetXaxis()->SetRangeUser(-3.25, 0.75);   // where the band-selected electrons are
  }
  frame->Draw("HIST");   // (not "AXIS": that draws no title)
  keep.push_back(frame);
  for (int c = 0; c < kNFate; ++c) {
    TGraph* g = new TGraph();
    for (int i = 1; i <= nx; ++i) {
      const double total = h->Integral(i, i, 1, kNFate);
      if (total < 20) {   // too few events for a fraction
        continue;
      }
      const double x = logX ? std::sqrt(h->GetXaxis()->GetBinLowEdge(i) * h->GetXaxis()->GetBinUpEdge(i))
                            : h->GetXaxis()->GetBinCenter(i);
      g->SetPoint(g->GetN(), x, h->GetBinContent(i, c + 1) / total);
    }
    g->SetLineColor(kFateColor[c]);
    g->SetMarkerColor(kFateColor[c]);
    g->SetMarkerStyle(20);
    g->SetMarkerSize(0.9);
    g->SetLineWidth(2);
    if (g->GetN() > 0) {
      g->Draw("LP same");
    }
    keep.push_back(g);
  }
  if (!etaRegions) {
    return;
  }
  const double edges[2] = {-2.0, -1.5};
  for (double e : edges) {
    TLine* l = new TLine(e, 0, e, 1.08);
    l->SetLineStyle(2);
    l->SetLineColor(kGray + 1);
    l->Draw();
    keep.push_back(l);
  }
}

// is the fate histogram in the file? (fills since 2026-12-27)
bool FateInFile(TFile* f)
{
  return f->Get<TH2D>("fateEta") != nullptr;
}

// table (e5): fate of the truth-matched track per true-electron region (events and %)
void PrintFate(TFile* f)
{
  TH2D* h = f->Get<TH2D>("fateEta");
  printf("\n(e5) fate of the truth-matched electron track with EICrecon's reco e, per true-electron region "
         "(band-selected events, %% of the region)\n");
  printf("  %-11s %8s", "region", "events");
  for (int c = 0; c < kNFate; ++c) {
    printf(" | %10s", kFateText[c]);
  }
  printf("\n");
  const double lo[4] = {-4.0, -2.0, -1.5, -4.0};
  const double hi[4] = {-2.0, -1.5, 1.5, 1.5};   // (the histogram's bins end at 1.25 and 1.5, not at 1.3)
  const char* name[4] = {"endcap", "transition", "barrel*", "all eta*"};
  for (int k = 0; k < 4; ++k) {
    const int b1 = h->GetXaxis()->FindBin(lo[k] + 1e-6);
    const int b2 = h->GetXaxis()->FindBin(hi[k] - 1e-6);
    const double total = h->Integral(b1, b2, 1, kNFate);
    printf("  %-11s %8.0f", name[k], total);
    for (int c = 0; c < kNFate; ++c) {
      printf(" | %9.1f%%", total > 0 ? 100 * h->Integral(b1, b2, c + 1, c + 1) / total : 0.);
    }
    printf("\n");
  }
  printf("  * barrel: -1.5 < eta < 1.5 here (the histogram's eta bins), all eta: -4 < eta < 1.5\n");
}

// fraction (0-1) of the events of a true-electron region (kNRegion: all) with outcome o: scan histogram, upper edge u
double ScanFraction(TH3D* h, int u, int region, int o)
{
  const int y1 = region < kNRegion ? region + 1 : 1;
  const int y2 = region < kNRegion ? region + 1 : kNRegion;
  const double total = h->Integral(u + 1, u + 1, y1, y2, 1, kNOutcome);
  return total > 0 ? h->Integral(u + 1, u + 1, y1, y2, o + 1, o + 1) / total : 0;
}

// the same without fix (TH2D: region x outcome, or x_K bin x outcome); bin = region / x_K bin (-1: all)
double BaseFraction(TH2D* h, int bin, int o)
{
  const int x1 = bin >= 0 ? bin + 1 : 1;
  const int x2 = bin >= 0 ? bin + 1 : h->GetNbinsX();
  const double total = h->Integral(x1, x2, 1, kNOutcome);
  return total > 0 ? h->Integral(x1, x2, o + 1, o + 1) / total : 0;
}

// events of a true-electron region (kNRegion: all)
double RegionEvents(TH2D* base, int region)
{
  const int x1 = region < kNRegion ? region + 1 : 1;
  const int x2 = region < kNRegion ? region + 1 : kNRegion;
  return base->Integral(x1, x2, 1, kNOutcome);
}

// Figures 2-4 panel: outcome fractions vs the upper edge of the window of scan kind (EScanKind), true-electron region
// (kNRegion: all); top: electron picked and nothing picked, bottom (wrongRow): wrong track picked
void DrawScanPanel(TFile* f, int kind, int region, bool wrongRow, bool legend, std::vector<TObject*>& keep)
{
  TH2D* base = f->Get<TH2D>("base");
  const int baseBin = region < kNRegion ? region : -1;
  std::vector<int> outcomes = wrongRow ? std::vector<int>{kWrong} : std::vector<int>{kRight, kNone};
  const int color[kNOutcome] = {kBlue + 1, kRed + 1, kGray + 2};
  double yTop = wrongRow ? 0 : 1.05;
  std::vector<TGraph*> graphs;
  std::vector<int> graphOutcome;
  std::vector<int> graphLo;
  for (int o : outcomes) {
    for (int l = 0; l < kNLo; ++l) {
      TGraph* g = new TGraph();
      TH3D* h = f->Get<TH3D>(TString::Format("%s_%d", kKindHist[kind], l));
      for (int u = 0; u < kNUp; ++u) {
        const double fr = ScanFraction(h, u, region, o);
        g->SetPoint(u, kUp[u], wrongRow ? 100 * fr : fr);
        yTop = wrongRow ? std::max(yTop, 100 * fr) : yTop;
      }
      graphs.push_back(g);
      graphOutcome.push_back(o);
      graphLo.push_back(l);
      keep.push_back(g);
    }
    if (wrongRow) {
      yTop = std::max(yTop, 100 * BaseFraction(base, baseBin, o));
    }
  }
  if (wrongRow) {
    yTop = std::max(0.5, 1.3 * yTop);
  }
  gPad->SetLeftMargin(wrongRow ? 0.17 : 0.14);   // lower row: wider labels (0.45), the y title needs room
  gPad->SetRightMargin(0.03);
  TH1D* frame = new TH1D(TString::Format("frame_%d_%d_%d", kind, region, wrongRow), "", 10, 1.1, 3.1);
  keep.push_back(frame);
  frame->SetTitle(TString::Format("%s (%.0f events);%s;%s", kRegionName[region], RegionEvents(base, region),
                                  kKindAxis[kind],
                                  wrongRow ? "wrong track picked [%]" : "fraction of the events"));
  frame->SetMinimum(0);
  frame->SetMaximum(yTop);
  frame->GetXaxis()->SetTitleSize(0.055);
  frame->GetYaxis()->SetTitleSize(0.055);
  frame->GetXaxis()->SetLabelSize(0.045);
  frame->GetYaxis()->SetLabelSize(0.045);
  frame->SetLineColor(0);
  frame->Draw("HIST");   // (not "AXIS": that draws no title)
  TLegend* lg = new TLegend(wrongRow ? 0.22 : 0.3, wrongRow ? 0.62 : 0.26, 0.97, wrongRow ? 0.88 : 0.72);
  lg->SetBorderSize(0);
  lg->SetFillColorAlpha(kWhite, 0.85);
  lg->SetTextSize(0.042);
  keep.push_back(lg);
  for (size_t i = 0; i < graphs.size(); ++i) {
    const int o = graphOutcome[i];
    const bool lo09 = graphLo[i] == kNLo - 1;
    graphs[i]->SetLineColor(color[o]);
    graphs[i]->SetMarkerColor(color[o]);
    graphs[i]->SetLineWidth(2);
    graphs[i]->SetLineStyle(lo09 ? 1 : 2);
    graphs[i]->SetMarkerStyle(lo09 ? 20 : 24);
    graphs[i]->SetMarkerSize(0.7);
    graphs[i]->Draw("LP same");
    lg->AddEntry(graphs[i], TString::Format("%s, lower edge %.1f", kOutcomeName[o], kLo[graphLo[i]]), "lp");
  }
  for (int o : outcomes) {
    const double fb = BaseFraction(base, baseBin, o);
    TLine* l = new TLine(1.1, wrongRow ? 100 * fb : fb, 3.1, wrongRow ? 100 * fb : fb);
    l->SetLineColor(color[o]);
    l->SetLineStyle(3);
    l->SetLineWidth(2);
    l->Draw();
    keep.push_back(l);
    lg->AddEntry(l, TString::Format("reco e^{-}: %s", kOutcomeName[o]), "l");   // one entry per dotted line
  }
  if (legend) {
    lg->Draw();
  }
}

// number of associations in the file (fills before 2026-12-24 have the first three)
int AssocInFile(TFile* f)
{
  int n = 0;
  while (n < kNAssoc && f->Get<TH2D>(TString::Format("ep_%d_0", n))) {
    ++n;
  }
  return n;
}

// is the scan kind in the file? (kKindEic/kKindBoth since 2026-12-24, kKindScFiAll/kKindSum later that day)
bool KindInFile(TFile* f, int kind)
{
  return f->Get<TH3D>(TString::Format("%s_0", kKindHist[kind])) != nullptr;
}

// table (e1): E/p of the truth-matched track (fractions in windows) and other tracks per event, per association/region
void PrintEp(TFile* f)
{
  const double nSel = f->Get<TH1D>("counts")->GetBinContent(2);
  const double win[5][2] = {{0.9, 1.2}, {0.9, 1.6}, {0.9, 2.0}, {0.8, 2.0}, {0.9, 3.0}};
  printf("\n(e1) E/p per association and track region: truth-matched e track (tracks; fraction in the windows; above 3) "
         "and other negative tracks with such a cluster (per band-selected event, in the windows)\n");
  printf("  %-17s %-11s | %8s %7s %7s %7s %7s %7s %6s | %7s %7s %7s %7s %7s\n", "association", "region", "tracks",
         "0.9-1.2", "0.9-1.6", "0.9-2.0", "0.8-2.0", "0.9-3.0", ">3", "0.9-1.2", "0.9-1.6", "0.9-2.0", "0.8-2.0",
         "0.9-3.0");
  for (int a = 0; a < AssocInFile(f); ++a) {
    for (int k = 0; k <= kNRegion; ++k) {
      if (k == kOutside) {
        continue;
      }
      TH1D* pt = EpProjection(f->Get<TH2D>(TString::Format("ep_%d_0", a)), k, "e1t");
      TH1D* po = EpProjection(f->Get<TH2D>(TString::Format("ep_%d_1", a)), k, "e1o");
      const double nT = pt->Integral(0, pt->GetNbinsX() + 1);
      const double nO = po->Integral(0, po->GetNbinsX() + 1);
      printf("  %-17s %-11s | %8.0f", kAssocName[a], kRegionText[k], nT);
      for (int w = 0; w < 5; ++w) {
        printf(" %6.1f%%", 100 * EpFraction(pt, win[w][0], win[w][1]));
      }
      const double over = nT > 0 ? pt->GetBinContent(pt->GetNbinsX() + 1) / nT : 0;
      printf(" %5.1f%% |", 100 * over);
      for (int w = 0; w < 5; ++w) {
        printf(" %7.4f", nSel > 0 ? nO * EpFraction(po, win[w][0], win[w][1]) / nSel : 0.);
      }
      printf("\n");
      delete pt;
      delete po;
    }
  }
}

// table (e2): window scans, per true-electron region: electron picked / wrong track picked [%]
void PrintScan(TFile* f)
{
  TH2D* base = f->Get<TH2D>("base");
  printf("\n(e2) window scan of the ScFi-fix clusters (EICrecon clusters keep 0.9-1.2), per true-electron region: "
         "electron picked %% / wrong track picked %% of the band-selected events (no fix = EICrecon reco e)\n");
  printf("  %-16s %-5s %-11s %8s | %-13s", "scan", "lower", "region", "events", "no fix");
  for (int u = 0; u < kNUp; ++u) {
    if (InTable(u)) {
      printf(" | %-13s", TString::Format("hi %.1f", kUp[u]).Data());
    }
  }
  printf("\n");
  for (int sc = 0; sc < kNScan; ++sc) {
    for (int l = 0; l < kNLo; ++l) {
      TH3D* h = f->Get<TH3D>(TString::Format("scan_%d_%d", sc, l));
      for (int k = 0; k <= kNRegion; ++k) {
        if (k == kOutside) {
          continue;
        }
        const int bb = k < kNRegion ? k : -1;
        printf("  %-16s %-5.1f %-11s %8.0f | %5.1f / %5.2f", kScanName[sc], kLo[l], kRegionText[k],
               RegionEvents(base, k), 100 * BaseFraction(base, bb, kRight), 100 * BaseFraction(base, bb, kWrong));
        for (int u = 0; u < kNUp; ++u) {
          if (InTable(u)) {
            printf(" | %5.1f / %5.2f", 100 * ScanFraction(h, u, k, kRight), 100 * ScanFraction(h, u, k, kWrong));
          }
        }
        printf("\n");
      }
    }
  }
}

// table (e3): "all regions" scan per reconstructed x_K bin: electron picked / wrong track picked [%]
void PrintScanXK(TFile* f, int l)
{
  TH2D* baseXK = f->Get<TH2D>("baseXK");
  TH3D* h = f->Get<TH3D>(TString::Format("scanXK_%d", l));
  printf("\n(e3) window scan (all regions, lower edge %.1f) per RECONSTRUCTED x_K bin (true e): electron picked %% / "
         "wrong track picked %%\n", kLo[l]);
  printf("  %-12s %8s | %-13s", "x_K", "events", "no fix");
  for (int u = 0; u < kNUp; ++u) {
    if (InTable(u)) {
      printf(" | %-13s", TString::Format("hi %.1f", kUp[u]).Data());
    }
  }
  printf("\n");
  for (int i = 0; i <= kNX; ++i) {
    const double n = baseXK->Integral(i + 1, i + 1, 1, kNOutcome);
    const TString label = i < kNX ? TString::Format("%g-%g", kXKEdges[i], kXKEdges[i + 1]) : TString("out");
    printf("  %-12s %8.0f | %5.1f / %5.2f", label.Data(), n, 100 * BaseFraction(baseXK, i, kRight),
           100 * BaseFraction(baseXK, i, kWrong));
    for (int u = 0; u < kNUp; ++u) {
      if (!InTable(u)) {
        continue;
      }
      const double total = h->Integral(u + 1, u + 1, i + 1, i + 1, 1, kNOutcome);
      const double right = h->Integral(u + 1, u + 1, i + 1, i + 1, kRight + 1, kRight + 1);
      const double wrong = h->Integral(u + 1, u + 1, i + 1, i + 1, kWrong + 1, kWrong + 1);
      printf(" | %5.1f / %5.2f", total > 0 ? 100 * right / total : 0., total > 0 ? 100 * wrong / total : 0.);
    }
    printf("\n");
  }
}

// table (e4): every upper edge (lower edge kLo[l]) of the kinds of scan in the file: electron picked [%] per
// true-electron region, wrong track picked [%] of all events
void PrintAllEdges(TFile* f, int l)
{
  TH2D* base = f->Get<TH2D>("base");
  printf("\n(e4) electron picked %% per true-electron region and wrong track picked %% (all eta), every upper edge, "
         "lower edge %.1f\n", kLo[l]);
  for (int kind = 0; kind < kNKind; ++kind) {
    if (!KindInFile(f, kind)) {
      continue;
    }
    TH3D* h = f->Get<TH3D>(TString::Format("%s_%d", kKindHist[kind], l));
    printf("  %s\n", kKindName[kind]);
    printf("    %-8s | %8s %10s %8s %8s | %8s\n", "upper", "endcap", "transition", "barrel", "all eta", "wrong");
    printf("    %-8s | %7.1f%% %9.1f%% %7.1f%% %7.1f%% | %7.2f%%\n", "no fix", 100 * BaseFraction(base, kEndcap, kRight),
           100 * BaseFraction(base, kTransition, kRight), 100 * BaseFraction(base, kBarrel, kRight),
           100 * BaseFraction(base, -1, kRight), 100 * BaseFraction(base, -1, kWrong));
    for (int u = 0; u < kNUp; ++u) {
      printf("    %-8.2f | %7.1f%% %9.1f%% %7.1f%% %7.1f%% | %7.2f%%\n", kUp[u], 100 * ScanFraction(h, u, kEndcap, kRight),
             100 * ScanFraction(h, u, kTransition, kRight), 100 * ScanFraction(h, u, kBarrel, kRight),
             100 * ScanFraction(h, u, kNRegion, kRight), 100 * ScanFraction(h, u, kNRegion, kWrong));
    }
  }
}

void Plot(const char* input, const char* output)
{
  TFile* f = TFile::Open(input);
  if (!f || f->IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  gStyle->SetOptStat(0);
  TH1D* counts = f->Get<TH1D>("counts");
  const TString title = TString::Format("%s (%.0f events, %.0f band-selected)", f->Get<TNamed>("title")->GetTitle(),
                                        counts->GetBinContent(1), counts->GetBinContent(2));
  std::vector<TObject*> keep;
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.017);
  tl.SetTextFont(62);
  const int regions[4] = {kEndcap, kTransition, kBarrel, kNRegion};

  // ===== Figure 1: E/p per association and region =====
  {
    const int nAssoc = AssocInFile(f);
    TCanvas c("c1", "", 2200, 500 * nAssoc);
    tl.SetTextSize(0.051 / nAssoc);   // the same size as 0.017 on the 3-row canvas
    tl.DrawLatex(0.5, 1 - 0.06 / nAssoc, title + ": E/p of the band-selected events (true e^{-})");
    TPad pm("pm1", "", 0, 0, 1, 1 - 0.12 / nAssoc);
    pm.Draw();
    pm.Divide(4, nAssoc);
    for (int a = 0; a < nAssoc; ++a) {
      for (int j = 0; j < 4; ++j) {
        pm.cd(a * 4 + j + 1);
        DrawEpPanel(f, a, regions[j], keep);
      }
    }
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_ep.png");
    gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
    c.SaveAs(TString(output) + "_ep.pdf");
  }

  // ===== Tables =====
  PrintEp(f);
  PrintScan(f);
  PrintScanXK(f, kNLo - 1);
  PrintScanXK(f, 0);
  if (KindInFile(f, kKindEic)) {
    PrintAllEdges(f, kNLo - 1);
    PrintAllEdges(f, 0);
  }
  if (FateInFile(f)) {
    PrintFate(f);
  }
  fflush(stdout);   // the tables before ROOT's own messages of SaveAs (stderr) in the .txt

  // ===== Figures 2-6: window scans (ScFi-fix window; EICrecon window; common window and its two variants) =====
  tl.SetTextSize(0.017);
  for (int kind = 0; kind < kNKind; ++kind) {
    if (!KindInFile(f, kind)) {
      continue;
    }
    TCanvas c(TString::Format("c2_%d", kind), "", 2200, 1100);
    tl.DrawLatex(0.5, 0.975, title + ": " + kKindTitle[kind]);
    TPad pm(TString::Format("pm2_%d", kind), "", 0, 0, 1, 0.95);
    pm.Draw();
    pm.Divide(4, 2);
    for (int j = 0; j < 4; ++j) {
      pm.cd(j + 1);
      DrawScanPanel(f, kind, regions[j], false, j == 0, keep);
      pm.cd(j + 5);
      DrawScanPanel(f, kind, regions[j], true, j == 0, keep);
    }
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + kKindSuffix[kind] + ".png");
    gStyle->SetLineScalePS(1.5);
    c.SaveAs(TString(output) + kKindSuffix[kind] + ".pdf");
  }

  // ===== Figure 7: E/p of the truth-matched track, the three associations overlaid, per region =====
  {
    TCanvas c("c7", "", 2200, 560);
    tl.SetTextSize(0.033);
    tl.DrawLatex(0.5, 0.96, title + ": E/p of the truth-matched e^{-} track per kind of cluster");
    TPad pm("pm7", "", 0, 0, 1, 0.91);
    pm.Draw();
    pm.Divide(4, 1);
    for (int j = 0; j < 4; ++j) {
      pm.cd(j + 1);
      DrawEpKindsPanel(f, regions[j], keep);
    }
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_epkinds.png");
    gStyle->SetLineScalePS(1.5);
    c.SaveAs(TString(output) + "_epkinds.pdf");
  }

  // ===== Figure 8: fate of the truth-matched electron track with EICrecon's reco e (fills since 2026-12-27) =====
  if (FateInFile(f)) {
    TCanvas c("c8", "", 2200, 620);
    tl.SetTextSize(0.03);
    tl.DrawLatex(0.5, 0.965, title + ": fate of the true e^{-} track with EICrecon's reco e^{-}");
    TPad pm("pm8", "", 0, 0, 0.8, 0.92);
    pm.Draw();
    pm.Divide(3, 1);
    pm.cd(1);
    DrawFatePanel(f->Get<TH2D>("fateEta"), false, true, keep);
    pm.cd(2);
    DrawFatePanel(f->Get<TH2D>("fateQ2"), true, false, keep);
    pm.cd(3);
    DrawFatePanel(f->Get<TH2D>("fateXK"), true, false, keep);
    c.cd();
    TPad pl("pl8", "", 0.8, 0, 1, 0.92);
    pl.Draw();
    pl.cd();
    TLegend* lg = new TLegend(0.0, 0.3, 1.0, 0.8);
    lg->SetBorderSize(0);
    lg->SetFillStyle(0);
    lg->SetTextSize(0.042);
    lg->SetHeader("true e^{-} track (bins with #geq 20 events):");
    keep.push_back(lg);
    for (int k = kNFate - 1; k >= 0; --k) {
      TGraph* g = new TGraph();
      g->SetLineColor(kFateColor[k]);
      g->SetMarkerColor(kFateColor[k]);
      g->SetMarkerStyle(20);
      g->SetLineWidth(2);
      keep.push_back(g);
      lg->AddEntry(g, kFateName[k], "lp");
    }
    lg->Draw();
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_fate.png");
    gStyle->SetLineScalePS(1.5);
    c.SaveAs(TString(output) + "_fate.pdf");
  }
  for (auto* o : keep) {
    delete o;
  }
}

}  // namespace

// ===== Main: fill or plot =====
void kaon_ep_windows(const char* mode, const char* input, const char* output, double xLMin = 0.6, double yMin = 0.05,
                     double yMax = 0.95, double mWin = 0.010, double minRatio = 2.5)
{
  if (TString(mode) == "fill") {
    Fill(input, output, xLMin, yMin, yMax, mWin, minRatio);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
