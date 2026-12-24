// ElectronMatch.h
//
// The ECal clusters of a ReconstructedParticles track, by three schemes, for the electron-identification studies
// (kaon_electron_id.C), the "real" electron mode of kaon_sensitivity.C (since 2026-12-23) and its "fix" modes
// (FixedElectron, since 2026-12-24):
//   truth      the clusters EICrecon attached to the particle (MatchClusters: same MC particle; the
//              _ReconstructedParticles_clusters link): what ReconstructedElectrons uses (first cluster, 0.9 <= E/p <= 1.2)
//   geometric  EICrecon's own position matching, stored as <Calo>TrackClusterMatches (TrackClusterMatch: the track
//              projected on the calorimeter face, nearest cluster within dR(eta, phi) < 0.5), for EcalEndcapN,
//              EcalBarrel and EcalEndcapP; EICrecon uses it only for particle flow, not for ReconstructedElectrons
//   (kaon_electron_id.C also reads the barrel ScFi and imaging clusters through their MC associations)
// Needs files with the calorimeter collections (the 111k Sullivan sample; batches 2 and 3 since their re-simulation of
// 2026-12-23/24, except batch 3 old s2288).
//
// Contents
//   collection IDs     podio IDs (MurmurHash3 x86_32 of the names) of the collections used
//   IndexList          a list of indices with GetSize(), for KaonKin.h PickElectron
//   ClusterMatcher     per event: track of a particle, cluster energy by the truth and the geometric scheme,
//                      the "realistic" electron candidates (geometric cluster, E/p in a window)
//   ScFiTruth          (since 2026-12-23, "fixed reco e" of kaon_band_diagnostics.C) the largest EcalBarrelScFiClusters
//                      cluster of an MC particle, through EcalBarrelScFiClusterAssociations: the rule of EICrecon's
//                      MatchClusters (same MC particle), applied to the ScFi clusters instead of the merged barrel ones
//   ScFiPosition       (since 2026-12-23, "realistic fix") the EcalBarrelScFiClusters cluster nearest in (eta, phi) to
//                      the projection of a particle's CentralCKFTracks track on the barrel ECal front face
//                      (CalorimeterTrackProjections, system 101, surface 1, r = 825 mm), within dR < dRMax: no truth;
//                      our copy of the idea of EICrecon's TrackClusterMatch, applied to the ScFi clusters
//   FixedElectron      (since 2026-12-24, "fix" electron modes of kaon_sensitivity.C) the electron candidates with the
//                      cluster EICrecon attached (first one) if the track has one, else the ScFiTruth cluster of the
//                      track's MC particle; E/p in a window ("inclusive" of kaon_ep_windows.C); without the ScFi
//                      clusters the "recoNN" modes (2026-12-25); EicEp(k): E/p with EICrecon's cluster
#pragma once
#include "TTreeReader.h"
#include "TTreeReaderArray.h"
#include "TVector3.h"
#include "TVector2.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace em {

// ===== Collection IDs =====
const unsigned int kColCKF = 530999115u;          // CentralCKFTracks
const unsigned int kColEcalN = 2005297276u;       // EcalEndcapNClusters
const unsigned int kColEcalB = 2985794360u;       // EcalBarrelClusters (imaging + ScFi merged, BEMC.cc)
const unsigned int kColEcalP = 2822405817u;       // EcalEndcapPClusters
const unsigned int kColScFi = 979112201u;         // EcalBarrelScFiClusters
const unsigned int kColImaging = 1383887708u;     // EcalBarrelImagingClusters
const unsigned int kColMC = 2714477136u;          // MCParticles

// calorimeters in the order of EICrecon's cluster lists (MatchClusters: EcalEndcapN, EcalBarrel, EcalEndcapP)
enum ECalo { kCaloN, kCaloB, kCaloP, kNCalo };
const char* const kCaloName[kNCalo] = {"EcalEndcapN", "EcalBarrel", "EcalEndcapP"};

// ===== IndexList =====
struct IndexList {
  std::vector<int> v;
  size_t GetSize() const
  {
    return v.size();
  }
  int operator[](size_t i) const
  {
    return v[i];
  }
};

// ===== ClusterMatcher =====
class ClusterMatcher {
 public:
  explicit ClusterMatcher(TTreeReader& r)
      : rpx_(r, "ReconstructedParticles.momentum.x"),
        rpy_(r, "ReconstructedParticles.momentum.y"),
        rpz_(r, "ReconstructedParticles.momentum.z"),
        rq_(r, "ReconstructedParticles.charge"),
        trBeg_(r, "ReconstructedParticles.tracks_begin"),
        trEnd_(r, "ReconstructedParticles.tracks_end"),
        trIdx_(r, "_ReconstructedParticles_tracks.index"),
        trCol_(r, "_ReconstructedParticles_tracks.collectionID"),
        clBeg_(r, "ReconstructedParticles.clusters_begin"),
        clEnd_(r, "ReconstructedParticles.clusters_end"),
        clIdx_(r, "_ReconstructedParticles_clusters.index"),
        clCol_(r, "_ReconstructedParticles_clusters.collectionID"),
        eN_(r, "EcalEndcapNClusters.energy"),
        eB_(r, "EcalBarrelClusters.energy"),
        eP_(r, "EcalEndcapPClusters.energy"),
        mN_(r, "_EcalEndcapNTrackClusterMatches_track.index"),
        mB_(r, "_EcalBarrelTrackClusterMatches_track.index"),
        mP_(r, "_EcalEndcapPTrackClusterMatches_track.index"),
        mNc_(r, "_EcalEndcapNTrackClusterMatches_cluster.index"),
        mBc_(r, "_EcalBarrelTrackClusterMatches_cluster.index"),
        mPc_(r, "_EcalEndcapPTrackClusterMatches_cluster.index")
  {
  }

  // number of ReconstructedParticles in the event
  int N() const
  {
    return rpx_.GetSize();
  }

  TVector3 P(int k) const
  {
    return TVector3(rpx_[k], rpy_[k], rpz_[k]);
  }

  // index in CentralCKFTracks of particle k's track (-1: no central track, e.g. a B0 track or a neutral)
  int Track(int k) const
  {
    if (trEnd_[k] <= trBeg_[k] || trCol_[trBeg_[k]] != kColCKF) {
      return -1;
    }
    return trIdx_[trBeg_[k]];
  }

  // truth scheme: energy of the first cluster EICrecon attached to particle k; calo = its calorimeter (-1: none)
  double TruthEnergy(int k, int& calo) const
  {
    calo = -1;
    if (clEnd_[k] <= clBeg_[k]) {
      return 0;
    }
    return Energy(clCol_[clBeg_[k]], clIdx_[clBeg_[k]], calo);
  }

  // geometric scheme: energy of the first stored position match of particle k's track, in the order EcalEndcapN,
  // EcalBarrel, EcalEndcapP (as the cluster lists of the truth scheme); calo = its calorimeter (-1: none)
  double GeometricEnergy(int k, int& calo) const
  {
    calo = -1;
    const int t = Track(k);
    if (t < 0) {
      return 0;
    }
    const TTreeReaderArray<int>* tracks[kNCalo] = {&mN_, &mB_, &mP_};
    const TTreeReaderArray<int>* clusters[kNCalo] = {&mNc_, &mBc_, &mPc_};
    const TTreeReaderArray<float>* energies[kNCalo] = {&eN_, &eB_, &eP_};
    for (int c = 0; c < kNCalo; ++c) {
      for (size_t j = 0; j < tracks[c]->GetSize(); ++j) {
        if ((*tracks[c])[j] != t) {
          continue;
        }
        const int ic = (*clusters[c])[j];
        if (ic < 0 || ic >= (int)energies[c]->GetSize()) {
          continue;
        }
        calo = c;
        return (*energies[c])[ic];
      }
    }
    return 0;
  }

  // the realistic electron candidates: negative particles with a central track and a geometric cluster with
  // epMin <= E/p <= epMax (EICrecon's ElectronReconstruction rule applied to the geometric match)
  IndexList GeometricCandidates(double epMin, double epMax) const
  {
    IndexList out;
    for (int k = 0; k < N(); ++k) {
      if (rq_[k] >= 0) {
        continue;
      }
      int calo = -1;
      const double e = GeometricEnergy(k, calo);
      if (calo < 0) {
        continue;
      }
      const double ep = e / P(k).Mag();
      if (ep >= epMin && ep <= epMax) {
        out.v.push_back(k);
      }
    }
    return out;
  }

  // the arrays PickElectron needs
  const TTreeReaderArray<float>& Px() const
  {
    return rpx_;
  }
  const TTreeReaderArray<float>& Py() const
  {
    return rpy_;
  }
  const TTreeReaderArray<float>& Pz() const
  {
    return rpz_;
  }
  const TTreeReaderArray<float>& Q() const
  {
    return rq_;
  }

 private:
  // energy of cluster idx of collection col (calo set; 0 and calo -1 for another collection)
  double Energy(unsigned int col, int idx, int& calo) const
  {
    if (col == kColEcalN && idx < (int)eN_.GetSize()) {
      calo = kCaloN;
      return eN_[idx];
    }
    if (col == kColEcalB && idx < (int)eB_.GetSize()) {
      calo = kCaloB;
      return eB_[idx];
    }
    if (col == kColEcalP && idx < (int)eP_.GetSize()) {
      calo = kCaloP;
      return eP_[idx];
    }
    calo = -1;
    return 0;
  }

  TTreeReaderArray<float> rpx_;
  TTreeReaderArray<float> rpy_;
  TTreeReaderArray<float> rpz_;
  TTreeReaderArray<float> rq_;
  TTreeReaderArray<unsigned int> trBeg_;
  TTreeReaderArray<unsigned int> trEnd_;
  TTreeReaderArray<int> trIdx_;
  TTreeReaderArray<unsigned int> trCol_;
  TTreeReaderArray<unsigned int> clBeg_;
  TTreeReaderArray<unsigned int> clEnd_;
  TTreeReaderArray<int> clIdx_;
  TTreeReaderArray<unsigned int> clCol_;
  TTreeReaderArray<float> eN_;
  TTreeReaderArray<float> eB_;
  TTreeReaderArray<float> eP_;
  TTreeReaderArray<int> mN_;
  TTreeReaderArray<int> mB_;
  TTreeReaderArray<int> mP_;
  TTreeReaderArray<int> mNc_;
  TTreeReaderArray<int> mBc_;
  TTreeReaderArray<int> mPc_;
};

// ===== ScFiTruth =====
class ScFiTruth {
 public:
  explicit ScFiTruth(TTreeReader& r)
      : e_(r, "EcalBarrelScFiClusters.energy"),
        rec_(r, "_EcalBarrelScFiClusterAssociations_rec.index"),
        sim_(r, "_EcalBarrelScFiClusterAssociations_sim.index")
  {
  }

  // index of the largest ScFi cluster associated with MC particle mc (-1: none)
  int Cluster(int mc) const
  {
    int best = -1;
    if (mc < 0) {
      return best;
    }
    const size_t n = std::min(rec_.GetSize(), sim_.GetSize());
    for (size_t j = 0; j < n; ++j) {
      const int ic = rec_[j];
      if (sim_[j] != mc || ic < 0 || ic >= (int)e_.GetSize()) {
        continue;
      }
      if (best < 0 || e_[ic] > e_[best]) {
        best = ic;
      }
    }
    return best;
  }

  // energy of the largest ScFi cluster associated with MC particle mc (0: none)
  double Energy(int mc) const
  {
    const int ic = Cluster(mc);
    return ic >= 0 ? e_[ic] : 0.;
  }

 private:
  TTreeReaderArray<float> e_;
  TTreeReaderArray<int> rec_;
  TTreeReaderArray<int> sim_;
};

// ===== ScFiPosition =====
class ScFiPosition {
 public:
  explicit ScFiPosition(TTreeReader& r)
      : trBeg_(r, "ReconstructedParticles.tracks_begin"),
        trEnd_(r, "ReconstructedParticles.tracks_end"),
        trIdx_(r, "_ReconstructedParticles_tracks.index"),
        trCol_(r, "_ReconstructedParticles_tracks.collectionID"),
        prTrack_(r, "_CalorimeterTrackProjections_track.index"),
        prBeg_(r, "CalorimeterTrackProjections.points_begin"),
        prEnd_(r, "CalorimeterTrackProjections.points_end"),
        ptSys_(r, "_CalorimeterTrackProjections_points.system"),
        ptSurf_(r, "_CalorimeterTrackProjections_points.surface"),
        ptX_(r, "_CalorimeterTrackProjections_points.position.x"),
        ptY_(r, "_CalorimeterTrackProjections_points.position.y"),
        ptZ_(r, "_CalorimeterTrackProjections_points.position.z"),
        e_(r, "EcalBarrelScFiClusters.energy"),
        x_(r, "EcalBarrelScFiClusters.position.x"),
        y_(r, "EcalBarrelScFiClusters.position.y"),
        z_(r, "EcalBarrelScFiClusters.position.z")
  {
  }

  // nearest ScFi cluster (index, -1: none) to the barrel-ECal projection of ReconstructedParticles particle k, with its
  // dR (eta, phi from the origin; set to -1 if the track has no barrel projection or the event no ScFi cluster);
  // returned only if dR < dRMax
  int Cluster(int k, double dRMax, double& dR) const
  {
    dR = -1;
    TVector3 proj;
    if (!Projection(k, proj)) {
      return -1;
    }
    int best = -1;
    for (size_t i = 0; i < e_.GetSize(); ++i) {
      const TVector3 c(x_[i], y_[i], z_[i]);
      const double d = std::hypot(c.Eta() - proj.Eta(), TVector2::Phi_mpi_pi(c.Phi() - proj.Phi()));
      if (best < 0 || d < dR) {
        best = (int)i;
        dR = d;
      }
    }
    return dR >= 0 && dR < dRMax ? best : -1;
  }

  // energy of ScFi cluster i (0 if i < 0)
  double Energy(int i) const
  {
    return i >= 0 ? e_[i] : 0.;
  }

 private:
  static const int kSystemEcalBarrel = 101;   // DD4hep system ID of the barrel ECal
  static const int kSurfaceFront = 1;         // front face (r = 825 mm)

  // the barrel-ECal front-face projection point of particle k's CentralCKFTracks track
  bool Projection(int k, TVector3& p) const
  {
    if (k < 0 || trEnd_[k] <= trBeg_[k] || trCol_[trBeg_[k]] != kColCKF) {
      return false;
    }
    const int track = trIdx_[trBeg_[k]];
    for (size_t j = 0; j < prTrack_.GetSize(); ++j) {
      if (prTrack_[j] != track) {
        continue;
      }
      for (unsigned int q = prBeg_[j]; q < prEnd_[j]; ++q) {
        if (ptSys_[q] == kSystemEcalBarrel && ptSurf_[q] == kSurfaceFront) {
          p.SetXYZ(ptX_[q], ptY_[q], ptZ_[q]);
          return true;
        }
      }
    }
    return false;
  }

  TTreeReaderArray<unsigned int> trBeg_;
  TTreeReaderArray<unsigned int> trEnd_;
  TTreeReaderArray<int> trIdx_;
  TTreeReaderArray<unsigned int> trCol_;
  TTreeReaderArray<int> prTrack_;
  TTreeReaderArray<unsigned int> prBeg_;
  TTreeReaderArray<unsigned int> prEnd_;
  TTreeReaderArray<unsigned int> ptSys_;
  TTreeReaderArray<unsigned long> ptSurf_;
  TTreeReaderArray<float> ptX_;
  TTreeReaderArray<float> ptY_;
  TTreeReaderArray<float> ptZ_;
  TTreeReaderArray<float> e_;
  TTreeReaderArray<float> x_;
  TTreeReaderArray<float> y_;
  TTreeReaderArray<float> z_;
};

// ===== FixedElectron =====
class FixedElectron {
 public:
  explicit FixedElectron(TTreeReader& r)
      : rpx_(r, "ReconstructedParticles.momentum.x"),
        rpy_(r, "ReconstructedParticles.momentum.y"),
        rpz_(r, "ReconstructedParticles.momentum.z"),
        rq_(r, "ReconstructedParticles.charge"),
        clBeg_(r, "ReconstructedParticles.clusters_begin"),
        clEnd_(r, "ReconstructedParticles.clusters_end"),
        clIdx_(r, "_ReconstructedParticles_clusters.index"),
        clCol_(r, "_ReconstructedParticles_clusters.collectionID"),
        eN_(r, "EcalEndcapNClusters.energy"),
        eB_(r, "EcalBarrelClusters.energy"),
        eP_(r, "EcalEndcapPClusters.energy"),
        scfi_(r)
  {
  }

  // the electron candidates: negative ReconstructedParticles with epMin <= E/p <= epMax. Cluster: the first one EICrecon
  // attached; for a track without one (and withScFi) the largest ScFi cluster of its MC particle. MC particle: that of
  // the charged particle with the same momentum (chargedP, chargedMC: the charged particles and their best MC
  // association, e.g. lb0::RecoEvent P() and BestMC()). withScFi = false: EICrecon's ReconstructedElectrons rule.
  IndexList Candidates(double epMin, double epMax, bool withScFi, const std::vector<TVector3>& chargedP,
                       const std::vector<int>& chargedMC) const
  {
    IndexList out;
    for (int k = 0; k < (int)rpx_.GetSize(); ++k) {
      if (rq_[k] >= 0) {
        continue;
      }
      const TVector3 p(rpx_[k], rpy_[k], rpz_[k]);
      double e = EicEnergy(k);
      if (e < 0 && withScFi) {
        e = scfi_.Energy(McOf(p, chargedP, chargedMC));
      }
      if (e <= 0) {
        continue;
      }
      const double ep = e / p.Mag();
      if (ep >= epMin && ep <= epMax) {
        out.v.push_back(k);
      }
    }
    return out;
  }

  // E/p of particle k with the first cluster EICrecon attached (-1: none)
  double EicEp(int k) const
  {
    const double e = EicEnergy(k);
    if (e < 0) {
      return -1;
    }
    return e / TVector3(rpx_[k], rpy_[k], rpz_[k]).Mag();
  }

 private:
  // energy of the first cluster EICrecon attached to particle k (-1: none, or another collection)
  double EicEnergy(int k) const
  {
    if (clEnd_[k] <= clBeg_[k]) {
      return -1;
    }
    const unsigned int col = clCol_[clBeg_[k]];
    const int idx = clIdx_[clBeg_[k]];
    if (col == kColEcalN && idx >= 0 && idx < (int)eN_.GetSize()) {
      return eN_[idx];
    }
    if (col == kColEcalB && idx >= 0 && idx < (int)eB_.GetSize()) {
      return eB_[idx];
    }
    if (col == kColEcalP && idx >= 0 && idx < (int)eP_.GetSize()) {
      return eP_[idx];
    }
    return -1;
  }

  // MC particle of the charged particle with momentum p (-1: none found)
  static int McOf(const TVector3& p, const std::vector<TVector3>& chargedP, const std::vector<int>& chargedMC)
  {
    for (size_t c = 0; c < chargedP.size() && c < chargedMC.size(); ++c) {
      if ((chargedP[c] - p).Mag() < 1e-4 * p.Mag()) {
        return chargedMC[c];
      }
    }
    return -1;
  }

  TTreeReaderArray<float> rpx_;
  TTreeReaderArray<float> rpy_;
  TTreeReaderArray<float> rpz_;
  TTreeReaderArray<float> rq_;
  TTreeReaderArray<unsigned int> clBeg_;
  TTreeReaderArray<unsigned int> clEnd_;
  TTreeReaderArray<int> clIdx_;
  TTreeReaderArray<unsigned int> clCol_;
  TTreeReaderArray<float> eN_;
  TTreeReaderArray<float> eB_;
  TTreeReaderArray<float> eP_;
  ScFiTruth scfi_;
};

}  // namespace em
