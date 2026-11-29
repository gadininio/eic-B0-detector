// KaonKin.h: DIS kinematics for the kaon structure function macros (macros/kaon/).
//
// Our samples are Pythia head-on events boosted by ddsim --crossingAngleBoost -0.025 (a pure x boost that
// also tilts the electron beam). HeadOnBoost() gives the boost back to the head-on frame from the event's
// beams (MCParticles, generatorStatus 4); after it both beams are along z (|px| < 1e-10 GeV).
// Methods(): electron, JB, DA, Sigma, eSigma and the hybrid (DA if y_DA < yHybrid, else electron), all in the
// head-on frame (proton +z, electron -z): e = scattered electron, S = Sigma_h = sum(E - pz), pt = |sum pT| of
// the hadronic final state; x = Q2 / (s y). Same formulas as macros/kaon/kaon_kinematics.C.
#pragma once
#include "TLorentzVector.h"
#include "TString.h"
#include <cmath>
#include <vector>
#include <algorithm>

namespace kk {
const double kMassElectron = 0.000511;
const unsigned int kColRecoCharged = 0x538857ff;   // podio collection ID of ReconstructedChargedParticles
enum { kE, kJB, kDA, kSig, kESig, kHyb, kNM };
const char* const kMName[kNM] = {"electron", "JB", "DA", "Sigma", "eSigma", "hybrid"};

struct Kin { double Q2 = -1, x = -1, y = -1; bool ok = false; };

// Lorentz-invariant kinematics from beams and scattered electron (any frame)
inline Kin Invariant(const TLorentzVector& eb, const TLorentzVector& pb, const TLorentzVector& es) {
  TLorentzVector q = eb - es;
  Kin k; k.Q2 = -q.M2(); double pq = pb.Dot(q);
  if (pq <= 0 || k.Q2 <= 0) return k;
  k.x = k.Q2 / (2 * pq); k.y = pq / pb.Dot(eb); k.ok = true;
  return k;
}
// boost from the lab (ddsim-boosted) frame to the head-on frame of the beams
inline TVector3 HeadOnBoost(const TLorentzVector& eb, const TLorentzVector& pb) {
  TLorentzVector t = eb + pb; return TVector3(-t.Px() / t.E(), 0, 0);
}
inline void Methods(const TLorentzVector& e, double S, double pt, double Ee, double s, double yHybrid, Kin k[kNM]) {
  for (int m = 0; m < kNM; ++m) k[m] = Kin();
  double Ep = e.E(), c = std::cos(e.Theta()), sn = std::sin(e.Theta());
  auto fin = [&](Kin& q) { q.ok = q.ok && q.y > 0 && q.y < 1 && q.Q2 > 0; if (q.ok) q.x = q.Q2 / (s * q.y); };
  k[kE].Q2 = 2 * Ee * Ep * (1 + c); k[kE].y = 1 - Ep * (1 - c) / (2 * Ee); k[kE].ok = true; fin(k[kE]);
  if (S > 0 && pt > 0) {
    k[kJB].y = S / (2 * Ee); k[kJB].Q2 = pt * pt / (1 - k[kJB].y); k[kJB].ok = k[kJB].y < 1; fin(k[kJB]);
    double tg = std::tan(0.5 * std::acos((pt * pt - S * S) / (pt * pt + S * S))), te = std::tan(0.5 * e.Theta());
    k[kDA].y = tg / (tg + te); k[kDA].Q2 = 4 * Ee * Ee / te / (tg + te); k[kDA].ok = true; fin(k[kDA]);
    k[kSig].y = S / (S + Ep * (1 - c)); k[kSig].Q2 = Ep * Ep * sn * sn / (1 - k[kSig].y); k[kSig].ok = true; fin(k[kSig]);
    if (k[kSig].ok && k[kE].Q2 > 0) { k[kESig].Q2 = k[kE].Q2; k[kESig].x = k[kSig].x; k[kESig].y = k[kE].Q2 / (s * k[kSig].x); k[kESig].ok = true; }
  }
  k[kHyb] = (k[kDA].ok && k[kDA].y < yHybrid) ? k[kDA] : k[kE];
}
// scattered electron without truth: among EICrecon ReconstructedElectrons (charged ReconstructedParticles with an
// ECal cluster and 0.9 < E/p < 1.2) with negative charge, the one with the largest pT in the head-on frame.
// Returns the index in ReconstructedParticles, or -1. (The true electron is a candidate in ~86 % of events; when
// there is a candidate in the kaon-SF sample (y < 0.2) it is the true electron in > 99 %.)
template <class I, class F>
inline int PickElectron(const I& eleIdx, const F& px, const F& py, const F& pz, const F& q, const TVector3& toHeadOn) {
  int best = -1; double bestPt = -1;
  for (size_t j = 0; j < eleIdx.GetSize(); ++j) {
    int k = eleIdx[j];
    if (k < 0 || k >= (int)px.GetSize() || q[k] >= 0) continue;
    TLorentzVector v; v.SetXYZM(px[k], py[k], pz[k], kMassElectron); v.Boost(toHeadOn);
    if (v.Pt() > bestPt) { bestPt = v.Pt(); best = k; }
  }
  return best;
}
// "median [16%, 84%]"
inline TString Spread(std::vector<double> v) {
  if (v.size() < 3) return TString::Format("n=%zu", v.size());
  std::sort(v.begin(), v.end());
  auto q = [&](double f) { return v[(size_t)(f * (v.size() - 1))]; };
  return TString::Format("%+.2f [%+.2f, %+.2f]", q(0.5), q(0.16), q(0.84));
}
}  // namespace kk
