// kaon_electron_id.C
//
// The scattered-electron identification of the Sullivan sample with three ways of attaching an ECal cluster to a track
// (2026-12-23; the baseline before any change to the identification):
//   true e        the truth-matched track (ScatteredElectronsTruth), no calorimeter requirement
//   reco e        EICrecon ReconstructedElectrons: cluster attached by MC truth (MatchClusters), first cluster,
//                 0.9 <= E/p <= 1.2; KaonKin.h PickElectron (largest-pT negative candidate)
//   realistic e   no truth: EICrecon's stored position matches (<Calo>TrackClusterMatches: track projected on the
//                 calorimeter face, nearest cluster within dR(eta, phi) < 0.5), first match in the order EcalEndcapN,
//                 EcalBarrel, EcalEndcapP, the same E/p window and PickElectron. Every piece is EICrecon's; EICrecon
//                 itself does not build electrons from these matches (they feed particle flow only). ElectronMatch.h.
// Signal events only: a true B0-direction Lambda -> p pi- at 5.5-20 mrad with true x_L > xLMin (as kaon_band_diagnostics.C).
//
// (a) E/p by scheme. For four track samples (the true electron's track; the track chosen as reco e; the track chosen as
//   realistic e; the other negative central tracks), in slices of the track eta (head-on frame, electron beam along -z),
//   E/p with E from:
//     EICrecon truth      the first cluster EICrecon attached (what reco e uses)
//     EICrecon position   the stored position match (what realistic e uses)
//     ScFi (truth)        the sum of the EcalBarrelScFiClusters of the track's MC particle (their MC associations)
//     imaging (truth)     the same with EcalBarrelImagingClusters
//     ScFi + imaging      the two summed
//   and the fraction of the tracks with a cluster in each scheme. (EcalBarrelClusters, used by both EICrecon schemes in
//   the barrel, is the imaging + ScFi merge of BEMC.cc.)
// (b) Efficiency: signal events with the true electron's track; reco e or realistic e chosen = that track; chosen but
//   another track (wrong pick); vs the true electron eta, true Q2 and true x_K (true x from the beams and
//   MCScatteredElectrons, true x_L of the signal Lambda).
//
// Two steps (mode):
//   fill: reads the events once, prints the tables and saves every histogram of the figures to <output>.root;
//   plot: draws the figures from that .root file only (seconds).
// Creates
//   fill: <output>.root (and the printout, on the screen; saved as <output>.txt by the command line below)
//   plot: <output>_ep.png/.pdf (E/p by scheme) and <output>_eff.png/.pdf (efficiency)
// Usage (from the repository top):
//   root -l -b -q 'macros/kaon/kaon_electron_id.C+("fill","<files>","<outbase>")' > <outbase>.txt
//   root -l -b -q 'macros/kaon/kaon_electron_id.C+("plot","<outbase>.root","<outbase>")'
// Arguments
//   mode               "fill" or "plot"
//   input              fill: comma-separated list of EICrecon output files or patterns, with the calorimeter
//                      collections (the 111k sample; 9x130 from the names); plot: the .root file of the fill
//   output             output name without extension
//   (fill only) xLMin  true x_L of the signal Lambda (0.6)
// Do not load in the same ROOT session as kaon_sensitivity.C, kaon_kinematics.C or kaon_band_diagnostics.C.
#include "../common/LambdaB0.h"
#include "ElectronMatch.h"
#include "KaonKin.h"
#include "SampleTitle.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TH1D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TLine.h"
#include "TNamed.h"
#include "TObjString.h"
#include "TParameter.h"
#include "TStyle.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <vector>

namespace {

// ===== Constants =====
const double kEpMin = 0.9;   // EICrecon ReconstructedElectrons window
const double kEpMax = 1.2;
const std::vector<double> kXKEdges = {0.001, 0.002, 0.004, 0.01, 0.02, 0.04, 0.1, 0.2, 0.4, 1};   // the band's

// E/p schemes (see the header)
enum EScheme { kTruth, kGeo, kScFi, kImaging, kScFiImaging, kNScheme };
const char* kSchemeName[kNScheme] = {"EICrecon truth", "EICrecon position", "ScFi (truth)", "imaging (truth)",
                                     "ScFi + imaging"};
const char* kSchemeShort[kNScheme] = {"truth", "position", "ScFi", "imaging", "ScFi+imag."};   // pad legends
const int kSchemeColor[kNScheme] = {kBlue + 1, kRed + 1, kGreen + 2, kMagenta + 1, kGray + 2};
const int kSchemeStyle[kNScheme] = {1, 1, 2, 3, 9};

// track samples
enum ETrackSample { kTrueTrack, kRecoPick, kRealPick, kOther, kNTrackSample };
const char* kTrackSampleName[kNTrackSample] = {"true e^{-} track", "track chosen as reco e^{-}",
                                               "track chosen as realistic e^{-}", "other negative central tracks"};

// eta slices of the track (head-on frame)
const int kNSlice = 4;
const double kSliceEdges[kNSlice + 1] = {-4.0, -2.0, -1.5, -0.5, 1.3};
const char* kSliceName[kNSlice] = {"-4.0 < #eta < -2.0", "-2.0 < #eta < -1.5", "-1.5 < #eta < -0.5",
                                   "-0.5 < #eta < 1.3"};

// efficiency counters (signal events)
enum EEff { kAll, kHasTrue, kRecoRight, kRealRight, kRecoWrong, kRealWrong, kNEff };
const char* kEffName[kNEff] = {"signal events", "true e^{-} track", "reco e^{-} = true track",
                               "realistic e^{-} = true track", "reco e^{-}, another track",
                               "realistic e^{-}, another track"};
enum EVar { kVarEta, kVarQ2, kVarXK, kNVar };
const char* kVarName[kNVar] = {"Eta", "Q2", "XK"};

// ===== Selection helpers (copies of kaon_sensitivity.C) =====
int FindBin(const std::vector<double>& edges, double v) {
  for (size_t i = 0; i + 1 < edges.size(); ++i) {
    if (v >= edges[i] && v < edges[i + 1]) {
      return (int)i;
    }
  }
  return -1;
}

bool InTrueRegion(lb0::MCEvent& ev, int lambdaIndex, double Ep, double xLMin) {
  const TVector3 pBeamFrame = lb0::BeamFrame(ev.P(lambdaIndex));
  const double thetaMrad = pBeamFrame.Theta() * 1000;
  return thetaMrad >= 5.5 && thetaMrad <= 20 && pBeamFrame.Z() / Ep >= xLMin;
}

int SliceOf(double eta) {
  return FindBin(std::vector<double>(kSliceEdges, kSliceEdges + kNSlice + 1), eta);
}

std::vector<double> LogEdges(double lo, double hi, int n) {
  std::vector<double> e;
  for (int i = 0; i <= n; ++i) {
    e.push_back(lo * std::pow(hi / lo, double(i) / n));
  }
  return e;
}

// ===== Histograms =====
struct Histos {
  TH1D* ep[kNTrackSample][kNScheme][kNSlice];   // E/p per sample, scheme, eta slice
  TH1D* nTrk[kNTrackSample];                    // tracks per eta slice (bin = slice)
  TH1D* withCl[kNTrackSample][kNScheme];        // tracks with a cluster in the scheme, per eta slice
  TH1D* inWin[kNTrackSample][kNScheme];         // tracks with E/p in 0.9-1.2, per eta slice
  TH1D* clEtaAll;                               // true e track vs eta (fine bins)
  TH1D* clEta[kNScheme];                        // true e track with a cluster in the scheme vs eta
  TH1D* eff[kNVar][kNEff];                      // efficiency counters vs the true variable

  Histos() {
    TH1::AddDirectory(false);
    for (int t = 0; t < kNTrackSample; ++t) {
      nTrk[t] = new TH1D(TString::Format("nTrk%d", t), "", kNSlice, 0, kNSlice);
      for (int s = 0; s < kNScheme; ++s) {
        withCl[t][s] = new TH1D(TString::Format("withCl%d_%d", t, s), "", kNSlice, 0, kNSlice);
        inWin[t][s] = new TH1D(TString::Format("inWin%d_%d", t, s), "", kNSlice, 0, kNSlice);
        for (int k = 0; k < kNSlice; ++k) {
          ep[t][s][k] = new TH1D(TString::Format("ep%d_%d_%d", t, s, k), ";E_{cluster} / p_{track};fraction of the tracks",
                                 100, 0, 2.5);
        }
      }
    }
    clEtaAll = new TH1D("clEtaAll", "", 30, -4, 2);
    for (int s = 0; s < kNScheme; ++s) {
      clEta[s] = new TH1D(TString::Format("clEta%d", s), "", 30, -4, 2);
    }
    const std::vector<double> q2 = LogEdges(1, 500, 14);
    for (int c = 0; c < kNEff; ++c) {
      eff[kVarEta][c] = new TH1D(TString::Format("effEta%d", c), "", 30, -4, 2);
      eff[kVarQ2][c] = new TH1D(TString::Format("effQ2%d", c), "", q2.size() - 1, q2.data());
      eff[kVarXK][c] = new TH1D(TString::Format("effXK%d", c), "", kXKEdges.size() - 1, kXKEdges.data());
    }
  }

  void Write() {
    for (int t = 0; t < kNTrackSample; ++t) {
      nTrk[t]->Write();
      for (int s = 0; s < kNScheme; ++s) {
        withCl[t][s]->Write();
        inWin[t][s]->Write();
        for (int k = 0; k < kNSlice; ++k) {
          ep[t][s][k]->Write();
        }
      }
    }
    clEtaAll->Write();
    for (int s = 0; s < kNScheme; ++s) {
      clEta[s]->Write();
    }
    for (int v = 0; v < kNVar; ++v) {
      for (int c = 0; c < kNEff; ++c) {
        eff[v][c]->Write();
      }
    }
  }
};

// ===== Barrel ScFi / imaging clusters of an MC particle (truth associations) =====
// sum of the energies of the clusters associated with each MC particle (each cluster counted once per particle)
std::map<int, double> EnergyByMC(const TTreeReaderArray<float>& energy, const TTreeReaderArray<int>& rec,
                                 const TTreeReaderArray<int>& sim) {
  std::map<int, double> out;
  std::set<std::pair<int, int>> seen;
  for (size_t j = 0; j < rec.GetSize() && j < sim.GetSize(); ++j) {
    const int ic = rec[j];
    const int im = sim[j];
    if (ic < 0 || ic >= (int)energy.GetSize() || im < 0) {
      continue;
    }
    if (!seen.insert({im, ic}).second) {
      continue;
    }
    out[im] += energy[ic];
  }
  return out;
}

double Lookup(const std::map<int, double>& m, int key) {
  auto it = m.find(key);
  return it == m.end() ? 0. : it->second;
}

// ===== Fill =====
// E (0 = no cluster) of particle k in each scheme; mc = its MC particle (-1 unknown)
void SchemeEnergies(const em::ClusterMatcher& cm, int k, int mc, const std::map<int, double>& scfi,
                    const std::map<int, double>& imaging, double e[kNScheme]) {
  int calo = -1;
  e[kTruth] = cm.TruthEnergy(k, calo);
  if (calo < 0) {
    e[kTruth] = 0;
  }
  e[kGeo] = cm.GeometricEnergy(k, calo);
  if (calo < 0) {
    e[kGeo] = 0;
  }
  e[kScFi] = mc >= 0 ? Lookup(scfi, mc) : 0;
  e[kImaging] = mc >= 0 ? Lookup(imaging, mc) : 0;
  e[kScFiImaging] = e[kScFi] + e[kImaging];
}

// fill the E/p histograms of one track of a sample
void FillTrack(Histos& h, int sample, double eta, double p, const double e[kNScheme]) {
  const int slice = SliceOf(eta);
  if (slice < 0) {
    return;
  }
  h.nTrk[sample]->Fill(slice + 0.5);
  for (int s = 0; s < kNScheme; ++s) {
    if (e[s] <= 0) {
      continue;
    }
    const double ep = e[s] / p;
    h.withCl[sample][s]->Fill(slice + 0.5);
    h.ep[sample][s][slice]->Fill(std::min(ep, 2.499));
    if (ep >= kEpMin && ep <= kEpMax) {
      h.inWin[sample][s]->Fill(slice + 0.5);
    }
  }
}

void Fill(const char* files, const char* outbase, double xLMin)
{
  using namespace lb0;
  using namespace kk;
  TString fsn(files);
  const double Ep = fsn.Contains("9x130") ? 130 : 275;

  // ===== Input =====
  TChain* ch = new TChain("events");
  for (auto* o : *fsn.Tokenize(",")) {
    ch->Add(((TObjString*)o)->GetString());
  }
  TTreeReader r(ch);
  MCEvent ev(r);
  RecoEvent reco(r, Seeding("hit"));
  em::ClusterMatcher cm(r);
  TTreeReaderArray<int> mcScat(r, "MCScatteredElectrons_objIdx.index");
  TTreeReaderArray<int> scatIdx(r, "_InclusiveKinematicsElectron_scat.index");
  TTreeReaderArray<unsigned int> scatCol(r, "_InclusiveKinematicsElectron_scat.collectionID");
  TTreeReaderArray<int> eleIdx(r, "ReconstructedElectrons_objIdx.index");
  TTreeReaderArray<float> eScFi(r, "EcalBarrelScFiClusters.energy");
  TTreeReaderArray<int> aScFiRec(r, "_EcalBarrelScFiClusterAssociations_rec.index");
  TTreeReaderArray<int> aScFiSim(r, "_EcalBarrelScFiClusterAssociations_sim.index");
  TTreeReaderArray<float> eImg(r, "EcalBarrelImagingClusters.energy");
  TTreeReaderArray<int> aImgRec(r, "_EcalBarrelImagingClusterAssociations_rec.index");
  TTreeReaderArray<int> aImgSim(r, "_EcalBarrelImagingClusterAssociations_sim.index");

  Histos h;
  long nEv = 0;
  long nSignal = 0;
  long nNoRp = 0;               // truth-matched track not found in ReconstructedParticles
  long nPickAgree = 0;          // reco e and realistic e chose the same track
  long nPickBoth = 0;           // both chose a track
  long geoCalo[em::kNCalo] = {0};   // calorimeter of the true e track's position match

  // ===== Event loop =====
  while (r.Next()) {
    ++nEv;
    // --- 0. Signal event, true kinematics
    int trueLambda = -1;
    for (auto& L : ev.Lambdas()) {
      if (L.fate == MCEvent::kPPi && InTrueRegion(ev, L.idx, Ep, xLMin)) {
        trueLambda = L.idx;
        break;
      }
    }
    if (trueLambda < 0 || !mcScat.GetSize() || mcScat[0] < 0) {
      continue;
    }
    TLorentzVector eb;
    TLorentzVector pb;
    TrueBeams(ev, kMassProton, eb, pb);
    const int im = mcScat[0];
    TLorentzVector et;
    et.SetXYZM(ev.px[im], ev.py[im], ev.pz[im], kMassElectron);
    Kin kinTrue = Invariant(eb, pb, et);
    if (!kinTrue.ok) {
      continue;
    }
    ++nSignal;
    const TLorentzRotation toHeadOn = HeadOnFrame(eb, pb);
    TLorentzVector etHeadOn = et;
    etHeadOn.Transform(toHeadOn);
    const double etaTrue = etHeadOn.Eta();
    const double xKTrue = kinTrue.x / (1 - BeamFrame(ev.P(trueLambda)).Z() / Ep);
    const double var[kNVar] = {etaTrue, kinTrue.Q2, xKTrue};
    auto count = [&](int c) {
      for (int v = 0; v < kNVar; ++v) {
        h.eff[v][c]->Fill(var[v]);
      }
    };
    count(kAll);

    // --- 1. MC particle of every ReconstructedParticle (through ReconstructedChargedParticles, matched by momentum)
    std::vector<int> mcOfReco = reco.BestMC();
    std::vector<int> mcOfRp(cm.N(), -1);
    std::vector<int> rcOfRp(cm.N(), -1);
    for (int k = 0; k < cm.N(); ++k) {
      const TVector3 p = cm.P(k);
      for (int j = 0; j < reco.N(); ++j) {
        if ((reco.P(j) - p).Mag() < 1e-4 * p.Mag()) {
          rcOfRp[k] = j;
          mcOfRp[k] = j < (int)mcOfReco.size() ? mcOfReco[j] : -1;
        }
      }
    }
    // the true electron's particle
    int kTrue = -1;
    if (scatIdx.GetSize() && scatIdx[0] >= 0 && scatIdx[0] < reco.N() && scatCol[0] == kColRecoCharged) {
      for (int k = 0; k < cm.N(); ++k) {
        if (rcOfRp[k] == scatIdx[0]) {
          kTrue = k;
        }
      }
      if (kTrue < 0) {
        ++nNoRp;
      }
    }
    // the picks
    const int kReco = PickElectron(eleIdx, cm.Px(), cm.Py(), cm.Pz(), cm.Q(), toHeadOn);
    const em::IndexList geoCand = cm.GeometricCandidates(kEpMin, kEpMax);
    const int kReal = PickElectron(geoCand, cm.Px(), cm.Py(), cm.Pz(), cm.Q(), toHeadOn);
    if (kReco >= 0 && kReal >= 0) {
      ++nPickBoth;
      if (kReco == kReal) {
        ++nPickAgree;
      }
    }

    // --- 2. Efficiency counters
    if (kTrue >= 0) {
      count(kHasTrue);
    }
    if (kReco >= 0) {
      count(kTrue >= 0 && kReco == kTrue ? kRecoRight : kRecoWrong);
    }
    if (kReal >= 0) {
      count(kTrue >= 0 && kReal == kTrue ? kRealRight : kRealWrong);
    }

    // --- 3. E/p by scheme for the track samples
    const std::map<int, double> scfi = EnergyByMC(eScFi, aScFiRec, aScFiSim);
    const std::map<int, double> imaging = EnergyByMC(eImg, aImgRec, aImgSim);
    auto etaOf = [&](int k) {
      TLorentzVector v;
      v.SetVectM(cm.P(k), kMassElectron);
      v.Transform(toHeadOn);
      return v.Eta();
    };
    const int picks[kNTrackSample - 1] = {kTrue, kReco, kReal};
    for (int t = 0; t < kNTrackSample - 1; ++t) {
      const int k = picks[t];
      if (k < 0) {
        continue;
      }
      double e[kNScheme];
      SchemeEnergies(cm, k, mcOfRp[k], scfi, imaging, e);
      FillTrack(h, t, etaOf(k), cm.P(k).Mag(), e);
      if (t != kTrueTrack) {
        continue;
      }
      h.clEtaAll->Fill(etaTrue);
      for (int s = 0; s < kNScheme; ++s) {
        if (e[s] > 0) {
          h.clEta[s]->Fill(etaTrue);
        }
      }
      int calo = -1;
      cm.GeometricEnergy(k, calo);
      if (calo >= 0) {
        ++geoCalo[calo];
      }
    }
    for (int k = 0; k < cm.N(); ++k) {
      if (k == kTrue || cm.Q()[k] >= 0 || cm.Track(k) < 0) {
        continue;
      }
      double e[kNScheme];
      SchemeEnergies(cm, k, mcOfRp[k], scfi, imaging, e);
      FillTrack(h, kOther, etaOf(k), cm.P(k).Mag(), e);
    }
  }

  // ===== Printout =====
  printf("%s\n", files);
  printf("events %ld; signal events (true Lambda -> p pi-, 5.5-20 mrad, x_L > %.2g) %ld\n", nEv, xLMin, nSignal);
  printf("checks: truth-matched track not in ReconstructedParticles %ld; reco e and realistic e both chosen %ld, the same "
         "track %ld\n", nNoRp, nPickBoth, nPickAgree);
  printf("true e track, position match by calorimeter: EcalEndcapN %ld, EcalBarrel %ld, EcalEndcapP %ld\n", geoCalo[0],
         geoCalo[1], geoCalo[2]);
  printf("\n(a) E/p by scheme: tracks, fraction with a cluster, fraction with 0.9 <= E/p <= 1.2, E/p median [16%%, 84%%]\n");
  for (int t = 0; t < kNTrackSample; ++t) {
    printf("\n  %s\n", kTrackSampleName[t]);
    for (int k = 0; k < kNSlice; ++k) {
      const double n = h.nTrk[t]->GetBinContent(k + 1);
      printf("    %-20s tracks %7.0f\n", kSliceName[k], n);
      if (n == 0) {
        continue;
      }
      for (int s = 0; s < kNScheme; ++s) {
        double q[3] = {0, 0, 0};
        double probs[3] = {0.5, 0.16, 0.84};
        if (h.ep[t][s][k]->GetEntries() > 0) {
          h.ep[t][s][k]->GetQuantiles(3, q, probs);
        }
        printf("      %-18s cluster %5.1f%%  in window %5.1f%%  E/p %.2f [%.2f, %.2f]\n", kSchemeName[s],
               100 * h.withCl[t][s]->GetBinContent(k + 1) / n, 100 * h.inWin[t][s]->GetBinContent(k + 1) / n, q[0],
               q[1], q[2]);
      }
    }
  }
  printf("\n(b) efficiency per TRUE x_K bin (fractions of the signal events)\n  %-12s %8s", "x_K bin", "events");
  for (int c = 1; c < kNEff; ++c) {
    printf(" | %-28s", kEffName[c]);
  }
  printf("\n");
  for (int b = 1; b <= h.eff[kVarXK][kAll]->GetNbinsX(); ++b) {
    const double n = h.eff[kVarXK][kAll]->GetBinContent(b);
    printf("  %5.3g-%-6.3g %8.0f", h.eff[kVarXK][kAll]->GetXaxis()->GetBinLowEdge(b),
           h.eff[kVarXK][kAll]->GetXaxis()->GetBinUpEdge(b), n);
    for (int c = 1; c < kNEff; ++c) {
      printf(" | %27.1f%%", n > 0 ? 100 * h.eff[kVarXK][c]->GetBinContent(b) / n : 0.);
    }
    printf("\n");
  }

  // ===== Output file =====
  const TString geometry = fsn.Contains("_old_") ? "old B0" : fsn.Contains("_new_") ? "new B0" : "";
  const TString title = TString::Format("%s, %s, %s, signal events (true #Lambda in the B0, x_{L} > %.2g)",
                                        kaontitle::Generator(fsn).Data(), kaontitle::Beam(fsn, Ep).Data(),
                                        geometry.Data(), xLMin);
  TFile file(TString(outbase) + ".root", "RECREATE");
  h.Write();
  TNamed("title", title.Data()).Write();
  TParameter<double>("nEvents", nEv).Write();
  TParameter<double>("nSignal", nSignal).Write();
  file.Close();
}

// ===== Plot =====
// one pad: E/p of one track sample in one eta slice, a curve per scheme, normalized to the tracks of the slice
void DrawEpPad(TFile* f, int t, int k, std::vector<TObject*>& keep) {
  const double n = f->Get<TH1D>(TString::Format("nTrk%d", t))->GetBinContent(k + 1);
  gPad->SetLogy();
  gPad->SetLeftMargin(0.16);
  gPad->SetRightMargin(0.03);
  TLegend* lg = new TLegend(0.50, 0.62, 0.97, 0.90);
  lg->SetBorderSize(0);
  lg->SetFillStyle(0);
  lg->SetTextSize(0.042);
  keep.push_back(lg);
  std::vector<TH1D*> hs;
  double yMax = 0;
  for (int s = 0; s < kNScheme; ++s) {
    TH1D* e = f->Get<TH1D>(TString::Format("ep%d_%d_%d", t, s, k));
    if (n > 0) {
      e->Scale(1. / n);
    }
    yMax = std::max(yMax, e->GetMaximum());
    hs.push_back(e);
  }
  for (int s = 0; s < kNScheme; ++s) {
    TH1D* e = hs[s];
    e->SetTitle(TString::Format("%s, %s (%.0f)", kTrackSampleName[t], kSliceName[k], n));
    e->SetLineColor(kSchemeColor[s]);
    e->SetLineStyle(kSchemeStyle[s]);
    e->SetLineWidth(2);
    e->SetMinimum(1e-4);
    e->SetMaximum(yMax > 0 ? 40 * yMax : 1);   // room for the legend above the curves
    e->GetXaxis()->SetTitleSize(0.05);
    e->GetYaxis()->SetTitleSize(0.05);
    e->GetYaxis()->SetTitleOffset(1.5);
    e->Draw(s == 0 ? "HIST" : "HIST same");
    const double withCl = f->Get<TH1D>(TString::Format("withCl%d_%d", t, s))->GetBinContent(k + 1);
    lg->AddEntry(e, TString::Format("%s: no cl. %.0f%%", kSchemeShort[s], n > 0 ? 100 * (1 - withCl / n) : 0.), "l");
  }
  lg->Draw();
  for (double cut : {kEpMin, kEpMax}) {
    TLine* l = new TLine(cut, 1e-4, cut, yMax > 0 ? 3 * yMax : 1);   // up to the curves, below the legend
    l->SetLineStyle(2);
    l->Draw();
    keep.push_back(l);
  }
}

// fraction of the signal events vs a true variable, one curve per efficiency counter
void DrawEff(TFile* f, int v, const char* xTitle, bool logX, bool legend, std::vector<TObject*>& keep) {
  TH1D* all = f->Get<TH1D>(TString::Format("eff%s%d", kVarName[v], kAll));
  if (logX) {
    gPad->SetLogx();
  }
  gPad->SetGridy();
  TLegend* lg = new TLegend(0.35, 0.2, 0.88, 0.55);
  lg->SetBorderSize(0);
  lg->SetFillColorAlpha(kWhite, 0.85);
  lg->SetTextSize(0.04);
  keep.push_back(lg);
  const int color[kNEff] = {kBlack, kBlack, kBlue + 1, kRed + 1, kBlue + 1, kRed + 1};
  const int style[kNEff] = {1, 1, 1, 1, 2, 2};
  for (int c = kHasTrue; c < kNEff; ++c) {
    TH1D* fr = (TH1D*)f->Get<TH1D>(TString::Format("eff%s%d", kVarName[v], c))->Clone(
        TString::Format("fr%s%d", kVarName[v], c));
    fr->Divide(fr, all, 1, 1, "B");
    fr->SetTitle(TString::Format(";%s;fraction of the signal events", xTitle));
    fr->SetMinimum(0);
    fr->SetMaximum(1.05);
    fr->SetLineColor(color[c]);
    fr->SetMarkerColor(color[c]);
    fr->SetLineStyle(style[c]);
    fr->SetMarkerStyle(c < kRecoWrong ? 20 : 24);
    fr->SetMarkerSize(0.8);
    fr->SetLineWidth(2);
    fr->GetXaxis()->SetTitleSize(0.05);
    fr->GetYaxis()->SetTitleSize(0.05);
    fr->Draw(c == kHasTrue ? "E1" : "E1 same");
    keep.push_back(fr);
    lg->AddEntry(fr, kEffName[c], "lp");
  }
  if (legend) {
    lg->Draw();
  }
}

// fraction of the true electron tracks with a cluster in each scheme vs the true eta
void DrawClusterFraction(TFile* f, std::vector<TObject*>& keep) {
  TH1D* all = f->Get<TH1D>("clEtaAll");
  gPad->SetGridy();
  TLegend* lg = new TLegend(0.15, 0.15, 0.6, 0.42);
  lg->SetBorderSize(0);
  lg->SetFillColorAlpha(kWhite, 0.85);
  lg->SetTextSize(0.04);
  keep.push_back(lg);
  for (int s = 0; s < kNScheme; ++s) {
    TH1D* fr = (TH1D*)f->Get<TH1D>(TString::Format("clEta%d", s))->Clone(TString::Format("clfr%d", s));
    fr->Divide(fr, all, 1, 1, "B");
    fr->SetTitle("true e^{-} track with a cluster;#eta of the true scattered e^{-};fraction of the tracks");
    fr->SetMinimum(0);
    fr->SetMaximum(1.05);
    fr->SetLineColor(kSchemeColor[s]);
    fr->SetLineStyle(kSchemeStyle[s]);
    fr->SetLineWidth(2);
    fr->GetXaxis()->SetTitleSize(0.05);
    fr->GetYaxis()->SetTitleSize(0.05);
    fr->Draw(s == 0 ? "HIST" : "HIST same");
    keep.push_back(fr);
    lg->AddEntry(fr, kSchemeName[s], "l");
  }
  lg->Draw();
}

void Plot(const char* input, const char* output)
{
  TFile* f = TFile::Open(input);
  if (!f || f->IsZombie()) {
    printf("cannot open %s (run the fill step first)\n", input);
    return;
  }
  gStyle->SetOptStat(0);
  gStyle->SetTitleFontSize(0.05);
  const TString title = f->Get<TNamed>("title")->GetTitle();
  std::vector<TObject*> keep;
  TLatex tl;
  tl.SetNDC();
  tl.SetTextAlign(22);
  tl.SetTextSize(0.014);
  tl.SetTextFont(62);

  // ===== Figure 1: E/p by scheme =====
  {
    TCanvas c("c1", "", 2200, 2000);
    tl.DrawLatex(0.5, 0.985, title + ": E/p by cluster scheme (dashed: 0.9, 1.2)");
    TPad pm("pm1", "", 0, 0, 1, 0.97);
    pm.Draw();
    pm.Divide(kNSlice, kNTrackSample);
    for (int t = 0; t < kNTrackSample; ++t) {
      for (int k = 0; k < kNSlice; ++k) {
        pm.cd(t * kNSlice + k + 1);
        DrawEpPad(f, t, k, keep);
      }
    }
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_ep.png");
    gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG
    c.SaveAs(TString(output) + "_ep.pdf");
  }

  // ===== Figure 2: efficiency =====
  {
    TCanvas c("c2", "", 1600, 1200);
    tl.SetTextSize(0.02);
    tl.DrawLatex(0.5, 0.975, title + ": scattered-electron efficiency");
    TPad pm("pm2", "", 0, 0, 1, 0.95);
    pm.Draw();
    pm.Divide(2, 2);
    pm.cd(1);
    DrawEff(f, kVarEta, "#eta of the true scattered e^{-}", false, false, keep);
    pm.cd(2);
    DrawEff(f, kVarQ2, "Q^{2} (true) [GeV^{2}]", true, false, keep);
    pm.cd(3);
    DrawEff(f, kVarXK, "x_{K} (true)", true, true, keep);   // the legend where the pad is empty
    pm.cd(4);
    DrawClusterFraction(f, keep);
    lb0::SpaceTitles(&c);
    c.SaveAs(TString(output) + "_eff.png");
    gStyle->SetLineScalePS(1.5);
    c.SaveAs(TString(output) + "_eff.pdf");
  }
  for (auto* o : keep) {
    delete o;
  }
}

}  // namespace

// ===== Main: fill or plot =====
void kaon_electron_id(const char* mode, const char* input, const char* output, double xLMin = 0.6)
{
  if (TString(mode) == "fill") {
    Fill(input, output, xLMin);
  } else if (TString(mode) == "plot") {
    Plot(input, output);
  } else {
    printf("mode must be \"fill\" or \"plot\"\n");
  }
}
