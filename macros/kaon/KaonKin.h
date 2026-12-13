// KaonKin.h
//
// DIS kinematics shared by the kaon structure function macros (macros/kaon/), namespace kk.
//
// Frame: the samples are either head-on events boosted by ddsim --crossingAngleBoost -0.025 (both beams tilted alike) or
//   afterburner samples (abconv: electron beam along -z, only the proton tilted by -25 mrad, plus divergence).
//   HeadOnFrame() gives the Lorentz transformation to the head-on frame from the event's beams (MCParticles,
//   generatorStatus 4) for both cases; after it both beams are along z.
// Contents
//   Kin, Invariant()   kinematics (Q2, x, y) from beams and scattered electron, Lorentz-invariant (any frame)
//   HeadOnFrame()      Lorentz transformation from the lab to the head-on frame (any beams)
//   Methods()          electron, JB, DA, Sigma, eSigma and the hybrid (DA if y_DA < yHybrid, else electron), all in the
//                      head-on frame (proton +z, electron -z): e = scattered electron, S = Sigma_h = sum(E - pz),
//                      pt = |sum pT| of the hadronic final state; x = Q2 / (s y).
//                      Same formulas as macros/kaon/kaon_kinematics.C.
//   TrueBeams()        beam four-vectors of the event (MCParticles, generatorStatus 4)
//   HadronicSums()     Sigma_h and sum pT of the hadronic final state (ReconstructedParticles without the electron)
//   PickElectron()     scattered electron without truth
//   Spread()           "median [16%, 84%]" of a sample
#pragma once
#include "TLorentzVector.h"
#include "TLorentzRotation.h"
#include "TString.h"
#include <cmath>
#include <vector>
#include <algorithm>

namespace kk {

// ===== Constants =====
const double kMassElectron = 0.000511;             // GeV
const unsigned int kColRecoCharged = 0x538857ff;   // podio collection ID of ReconstructedChargedParticles

// reconstruction methods (index into Kin[kNM])
enum { kE, kJB, kDA, kSig, kESig, kHyb, kNM };
const char* const kMName[kNM] = {"electron", "JB", "DA", "Sigma", "eSigma", "hybrid"};

// ===== Kinematics =====
struct Kin {
  double Q2 = -1;    // GeV^2
  double x = -1;
  double y = -1;
  bool ok = false;   // valid result
};

// Lorentz-invariant kinematics from beams and scattered electron (any frame)
inline Kin Invariant(const TLorentzVector& eb, const TLorentzVector& pb, const TLorentzVector& es) {
  TLorentzVector q = eb - es;
  Kin k;
  k.Q2 = -q.M2();
  double pq = pb.Dot(q);
  if (pq <= 0 || k.Q2 <= 0) {
    return k;
  }
  k.x = k.Q2 / (2 * pq);
  k.y = pq / pb.Dot(eb);
  k.ok = true;
  return k;
}

// boost from the lab (ddsim-boosted) frame to the head-on frame of the beams
// Lorentz transformation from the lab to the head-on frame (proton beam along +z, electron beam along -z), for any beams:
// boost to the e-p centre-of-mass frame, rotate the proton direction onto +z (the electron is then along -z), boost back
// along z with the longitudinal velocity of the beam system (energies close to the lab ones). Apply with v.Transform().
// (Until 2026-12-13: a pure x boost, HeadOnBoost(), which is head-on only when both beams are tilted alike, as in the
// ddsim-boosted samples; with the afterburner only the proton is tilted, and it tilted the electron beam by ~23 mrad,
// which spoiled the electron method: Q2 resolution +-22 % instead of a few %.)
inline TLorentzRotation HeadOnFrame(const TLorentzVector& eb, const TLorentzVector& pb) {
  const TLorentzVector total = eb + pb;
  TLorentzRotation frame;
  frame.Boost(-total.BoostVector());
  const TVector3 proton = (frame * pb).Vect();
  const TVector3 zAxis(0, 0, 1);
  const TVector3 rotationAxis = proton.Cross(zAxis);
  if (rotationAxis.Mag() > 0) {
    frame.Rotate(proton.Angle(zAxis), rotationAxis);
  }
  frame.Boost(0, 0, total.Pz() / total.E());
  return frame;
}

// ===== Reconstruction methods =====
// All methods (head-on frame); e = scattered electron, S = Sigma_h, pt = pT_h; Ee = beam-electron energy, s of the beams.
// Results in k[kE] ... k[kHyb].
inline void Methods(const TLorentzVector& e, double S, double pt, double Ee, double s, double yHybrid, Kin k[kNM]) {
  for (int m = 0; m < kNM; ++m) {
    k[m] = Kin();
  }
  double ePrime = e.E();   // scattered-electron energy
  double cosTh = std::cos(e.Theta());
  double sinTh = std::sin(e.Theta());
  // common final step: validity and x = Q2 / (s y)
  auto finish = [&](Kin& q) {
    q.ok = q.ok && q.y > 0 && q.y < 1 && q.Q2 > 0;
    if (q.ok) {
      q.x = q.Q2 / (s * q.y);
    }
  };

  // electron
  k[kE].Q2 = 2 * Ee * ePrime * (1 + cosTh);
  k[kE].y = 1 - ePrime * (1 - cosTh) / (2 * Ee);
  k[kE].ok = true;
  finish(k[kE]);

  if (S > 0 && pt > 0) {
    // Jacquet-Blondel
    k[kJB].y = S / (2 * Ee);
    k[kJB].Q2 = pt * pt / (1 - k[kJB].y);
    k[kJB].ok = k[kJB].y < 1;
    finish(k[kJB]);

    // double angle: hadron angle gamma from (pT_h, Sigma_h), electron angle theta
    double tanHalfGamma = std::tan(0.5 * std::acos((pt * pt - S * S) / (pt * pt + S * S)));
    double tanHalfTheta = std::tan(0.5 * e.Theta());
    k[kDA].y = tanHalfGamma / (tanHalfGamma + tanHalfTheta);
    k[kDA].Q2 = 4 * Ee * Ee / tanHalfTheta / (tanHalfGamma + tanHalfTheta);
    k[kDA].ok = true;
    finish(k[kDA]);

    // Sigma
    k[kSig].y = S / (S + ePrime * (1 - cosTh));
    k[kSig].Q2 = ePrime * ePrime * sinTh * sinTh / (1 - k[kSig].y);
    k[kSig].ok = true;
    finish(k[kSig]);

    // eSigma: Q2 from the electron, x from Sigma
    if (k[kSig].ok && k[kE].Q2 > 0) {
      k[kESig].Q2 = k[kE].Q2;
      k[kESig].x = k[kSig].x;
      k[kESig].y = k[kE].Q2 / (s * k[kSig].x);
      k[kESig].ok = true;
    }
  }

  // hybrid: DA at low y, else electron
  k[kHyb] = (k[kDA].ok && k[kDA].y < yHybrid) ? k[kDA] : k[kE];
}

// ===== Event inputs =====
// True beams: MCParticles with generatorStatus 4 (beam electron eb, beam proton pb; unchanged if absent).
// MC = lb0::MCEvent (../common/LambdaB0.h); massProton = lb0::kMassProton.
template <class MC>
inline void TrueBeams(MC& ev, double massProton, TLorentzVector& eb, TLorentzVector& pb) {
  for (size_t i = 0; i < ev.pdg.GetSize(); ++i) {
    if (ev.status[i] != 4) {
      continue;
    }
    if (ev.pdg[i] == 11) {
      eb.SetXYZM(ev.px[i], ev.py[i], ev.pz[i], kMassElectron);
    }
    if (ev.pdg[i] == 2212) {
      pb.SetXYZM(ev.px[i], ev.py[i], ev.pz[i], massProton);
    }
  }
}

// Hadronic final state in the head-on frame: all ReconstructedParticles (px, py, pz, E) except the scattered electron
// (the particle with momentum e3, within 1e-4 relative); adds sum(E - pz) to S and sum px, sum py to sumPx, sumPy.
template <class F>
inline void HadronicSums(const F& px, const F& py, const F& pz, const F& E, const TVector3& e3, const TLorentzRotation& toHeadOn,
                         double& S, double& sumPx, double& sumPy) {
  for (size_t k = 0; k < px.GetSize(); ++k) {
    TVector3 p3(px[k], py[k], pz[k]);
    // the scattered electron (same track)
    if ((p3 - e3).Mag() < 1e-4 * e3.Mag()) {
      continue;
    }
    TLorentzVector v(p3, E[k]);
    v.Transform(toHeadOn);
    S += v.E() - v.Pz();
    sumPx += v.Px();
    sumPy += v.Py();
  }
}

// ===== Electron finding =====
// Scattered electron without truth: among EICrecon ReconstructedElectrons (charged ReconstructedParticles with an ECal
// cluster and 0.9 < E/p < 1.2) with negative charge, the one with the largest pT in the head-on frame.
// Returns the index in ReconstructedParticles, or -1. (The true electron is a candidate in ~86 % of events; when there is
// a candidate in the kaon-SF sample (y < 0.2) it is the true electron in > 99 %.)
template <class I, class F>
inline int PickElectron(const I& eleIdx, const F& px, const F& py, const F& pz, const F& q, const TLorentzRotation& toHeadOn) {
  int best = -1;
  double bestPt = -1;
  for (size_t j = 0; j < eleIdx.GetSize(); ++j) {
    int k = eleIdx[j];
    if (k < 0 || k >= (int)px.GetSize() || q[k] >= 0) {
      continue;
    }
    TLorentzVector v;
    v.SetXYZM(px[k], py[k], pz[k], kMassElectron);
    v.Transform(toHeadOn);
    if (v.Pt() > bestPt) {
      bestPt = v.Pt();
      best = k;
    }
  }
  return best;
}

// ===== Printout helper =====
// "median [16%, 84%]" of a sample ("n=<size>" if fewer than 3 values)
inline TString Spread(std::vector<double> v) {
  if (v.size() < 3) {
    return TString::Format("n=%zu", v.size());
  }
  std::sort(v.begin(), v.end());
  auto quantile = [&](double f) {
    return v[(size_t)(f * (v.size() - 1))];
  };
  return TString::Format("%+.2f [%+.2f, %+.2f]", quantile(0.5), quantile(0.16), quantile(0.84));
}

}  // namespace kk
