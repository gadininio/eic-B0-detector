// lambda_tracking_efficiency.C
//
// TRACKING EFFICIENCY for the Lambda -> p pi- daughters, and where they are lost.
//
//   tracking efficiency = (accepted daughters with a reconstructed particle) / (accepted daughters)
//
// Accepted = the daughter's simulated B0 hits cover >= 3 layers (as in
// ../acceptance/lambda_daughter_acceptance.C), so the geometry cancels in the ratio.
// Reconstructed = a reconstructed charged particle whose best truth match is the daughter:
//   seeding "truth" (default) ReconstructedTruthSeededChargedParticles, B0 tracks seeded from the
//           true vertex and momentum (EICrecon#2901);
//   seeding "hit"             ReconstructedChargedParticles, B0 tracks seeded from triplets of
//           B0 hits (EICrecon#3116). See ../common/LambdaB0.h.
// Total = acceptance x tracking efficiency: ../efficiency/lambda_acceptance_x_efficiency.C.
//
// Step by step, for each accepted daughter:
//   rec hits       its reconstructed hits (B0TrackerRecHits -> raw hit -> B0TrackerRawHitAssociations
//                  -> simulated hit -> MC particle) still cover >= 3 layers after digitization
//                  (threshold, 10 keV by default)
//   seed           truth seeding: a B0TrackerTruthSeedParameters entry with the daughter's charge
//                  and direction (seeds have no MC link; they are made from the true momentum
//                  smeared by 10 %)
//                  hit seeding: a B0TrackerSeeds triplet with >= 2 of its 3 hits made by the
//                  daughter (seeds have no MC link; matched through their hits)
//   CKF track      B0TrackerCKF[TruthSeeded]TrackUnfilteredAssociations links a track to it
//   filtered track B0TrackerCKF[TruthSeeded]TrackAssociations links a track to it (after the
//                  ambiguity solver)
//   reco particle  best truth match of a reconstructed particle (= the numerator above)
//
// Input: EICrecon output files of the Lambda gun (wildcards combine files).
// Output: printout and <outbase>.png: tracking efficiency for proton and pi- vs the daughter's
//   true momentum, its theta w.r.t. the proton beam, the Lambda decay z, and the number of layers
//   with reconstructed hits.
// Usage (from the repository top):
//   root -l -b -q 'macros/efficiency/lambda_tracking_efficiency.C+("/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconmain_5keV.edm4eic.root","results/04_tracking_efficiency/tracking_efficiency_new_5keV")'
//   hit seeding: add the arguments  ,3,"hit"
// Arguments
//   files       input file(s) (wildcards allowed)
//   outbase     output name without extension
//   minLayers   B0 layers needed for an accepted daughter / for "rec hits ok" (default 3)
//   seeding     "truth" or "hit"
#include "../common/LambdaB0.h"
#include "TVector2.h"
#include <memory>
#include <cstdio>

namespace {

// MC indices linked to a track by an association collection (any weight)
struct Links {
  TTreeReaderArray<int> sim;
  Links(TTreeReader& rr, const TString& n) : sim(rr, "_" + n + "_sim.index") {}
};

// Is MC particle i linked to a track?
bool IsLinked(Links& links, int i) {
  for (size_t a = 0; a < links.sim.GetSize(); ++a) {
    if (links.sim[a] == i) {
      return true;
    }
  }
  return false;
}

// Hit seeding: is there a seed with >= 2 of its hits made by MC particle i?
bool HasHitSeed(int i, TTreeReaderArray<int>& seedHit, TTreeReaderArray<unsigned int>& seedHitsBeg,
                TTreeReaderArray<unsigned int>& seedHitsEnd, lb0::RecHitLayers& recHits, lb0::MCEvent& ev) {
  for (size_t s = 0; s < seedHitsBeg.GetSize(); ++s) {
    int nMine = 0;
    for (unsigned int k = seedHitsBeg[s]; k < seedHitsEnd[s]; ++k) {
      nMine += recHits.MadeBy(seedHit[k], i, ev);
    }
    if (nMine >= 2) {
      return true;
    }
  }
  return false;
}

// Truth seeding: is there a seed with the charge sign and direction of MC particle i?
// The seeder smears the momentum by 10 %: match charge sign and direction, q/p only loosely.
bool HasTruthSeed(int i, float charge, TTreeReaderArray<float>& seedQOverP, TTreeReaderArray<float>& seedTheta,
                  TTreeReaderArray<float>& seedPhi, lb0::MCEvent& ev) {
  TVector3 p = ev.P(i);
  double qop = charge / p.Mag();
  for (size_t s = 0; s < seedQOverP.GetSize(); ++s) {
    if (seedQOverP[s] * qop > 0 && fabs(seedQOverP[s] / qop - 1) < 0.5 && fabs(seedTheta[s] - p.Theta()) < 1e-3
        && fabs(TVector2::Phi_mpi_pi(seedPhi[s] - p.Phi())) < 0.05) {
      return true;
    }
  }
  return false;
}

}  // namespace

void lambda_tracking_efficiency(const char* files = "/eos/user/g/gninio/eic/lambda_1000ev/lambda_new_s10?.eicreconmain_5keV.edm4eic.root",
                                const char* outbase = "tracking_efficiency_new_5keV", int minLayers = lb0::kMinLayers,
                                const char* seeding = "truth")
{
  using namespace lb0;

  // ===== Input =====
  TChain* ch = MakeChain(files);
  TTreeReader r(ch);
  MCEvent ev(r);
  Seeding seed(seeding);
  RecoEvent reco(r, seed);
  RecHitLayers recHits(r);
  TTreeReaderArray<float> charge(r, "MCParticles.charge");
  // seeds of the chosen kind (only those readers are created: the other collection may be absent)
  std::unique_ptr<TTreeReaderArray<float>> seedQOverP;
  std::unique_ptr<TTreeReaderArray<float>> seedTheta;
  std::unique_ptr<TTreeReaderArray<float>> seedPhi;
  std::unique_ptr<TTreeReaderArray<int>> seedHit;
  std::unique_ptr<TTreeReaderArray<unsigned int>> seedHitsBeg;
  std::unique_ptr<TTreeReaderArray<unsigned int>> seedHitsEnd;
  if (seed.truth) {
    seedQOverP.reset(new TTreeReaderArray<float>(r, "B0TrackerTruthSeedParameters.qOverP"));
    seedTheta.reset(new TTreeReaderArray<float>(r, "B0TrackerTruthSeedParameters.theta"));
    seedPhi.reset(new TTreeReaderArray<float>(r, "B0TrackerTruthSeedParameters.phi"));
  } else {
    seedHit.reset(new TTreeReaderArray<int>(r, "_B0TrackerSeeds_hits.index"));
    seedHitsBeg.reset(new TTreeReaderArray<unsigned int>(r, "B0TrackerSeeds.hits_begin"));
    seedHitsEnd.reset(new TTreeReaderArray<unsigned int>(r, "B0TrackerSeeds.hits_end"));
  }
  Links linksUnfiltered(r, seed.B0TrackAssociations(true));
  Links linksFiltered(r, seed.B0TrackAssociations(false));

  // ===== Histograms and counters =====
  // [0] proton, [1] pi-
  const char* name[2] = {"proton", "pi-"};
  const char* tag[2] = {"p", "pi"};
  std::vector<TEfficiency> eP;   // vs daughter momentum
  std::vector<TEfficiency> eT;   // vs daughter theta
  std::vector<TEfficiency> eZ;   // vs Lambda decay z
  std::vector<TEfficiency> eL;   // vs layers with reconstructed hits
  for (auto* v : {&eP, &eT, &eZ, &eL}) {
    v->reserve(2);
  }
  for (int t = 0; t < 2; ++t) {
    eP.emplace_back(TString("eP") + tag[t], "tracking efficiency (accepted daughters);daughter true momentum [GeV];efficiency", 20, 0, 100);
    eT.emplace_back(TString("eT") + tag[t], "tracking efficiency (accepted daughters);daughter #theta w.r.t. proton beam [mrad];efficiency", 15, 0, 30);
    eZ.emplace_back(TString("eZ") + tag[t], "tracking efficiency (accepted daughters);#Lambda decay z [m];efficiency", 14, 0, 7);
    eL.emplace_back(TString("eL") + tag[t], "tracking efficiency (accepted daughters);layers with reconstructed hits;efficiency", 5, -0.5, 4.5);
  }
  const int nS = 6;
  const char* stage[nS] = {"accepted", "rec hits ok", "seed", "CKF track", "filtered track", "reco particle"};
  int nStage[2][nS] = {{0}};          // accepted daughters passing each step
  int nRecoGivenHits[2] = {0};        // reco particle among those with "rec hits ok"
  const double pEdges[] = {0, 5, 10, 15, 20, 30, 100};
  const int nPB = 6;
  int piByMomentum[nPB][2] = {{0}};   // accepted pi- per momentum bin: [0] all, [1] reconstructed

  // ===== Event loop =====
  while (r.Next()) {
    recHits.Update();
    std::vector<int> recoOf = reco.RecoOfMC(ev.pdg.GetSize());
    for (auto& L : ev.Lambdas()) {
      if (L.fate != MCEvent::kPPi) {
        continue;
      }
      int daughter[2] = {L.p, L.pi};
      for (int t = 0; t < 2; ++t) {
        int m = daughter[t];
        if (ev.SimLayers(m) < minLayers) {
          continue;
        }
        int recLayers = recHits.Layers(m, ev);
        bool seeded = seed.truth ? HasTruthSeed(m, charge[m], *seedQOverP, *seedTheta, *seedPhi, ev)
                                 : HasHitSeed(m, *seedHit, *seedHitsBeg, *seedHitsEnd, recHits, ev);
        bool passed[nS] = {true, recLayers >= minLayers, seeded, IsLinked(linksUnfiltered, m), IsLinked(linksFiltered, m),
                           recoOf[m] >= 0};
        for (int s = 0; s < nS; ++s) {
          nStage[t][s] += passed[s];
        }
        if (passed[1]) {
          nRecoGivenHits[t] += passed[5];
        }
        double pMag = ev.P(m).Mag();
        eP[t].Fill(passed[5], pMag);
        eT[t].Fill(passed[5], BeamFrame(ev.P(m)).Theta() * 1000);
        eZ[t].Fill(passed[5], ev.ez[L.idx] / 1000);
        eL[t].Fill(passed[5], recLayers);
        if (t == 1) {
          for (int b = 0; b < nPB; ++b) {
            if (pMag >= pEdges[b] && pMag < pEdges[b + 1]) {
              ++piByMomentum[b][0];
              piByMomentum[b][1] += passed[5];
            }
          }
        }
      }
    }
  }

  // ===== Printout =====
  printf("%s  (%lld events, %s)\n", files, ch->GetEntries(), seed.Name());
  printf("accepted daughters (>= %d layers of simulated hits) passing each step:\n", minLayers);
  printf("  %-16s %14s %14s\n", "step", name[0], name[1]);
  for (int s = 0; s < nS; ++s) {
    printf("  %-16s %6d (%3.0f%%)  %6d (%3.0f%%)\n", stage[s],
           nStage[0][s], Pct(nStage[0][s], nStage[0][0]), nStage[1][s], Pct(nStage[1][s], nStage[1][0]));
  }
  printf("TRACKING EFFICIENCY (reco particle / accepted): proton %.1f%%   pi- %.1f%%\n",
         Pct(nStage[0][5], nStage[0][0]), Pct(nStage[1][5], nStage[1][0]));
  printf("tracking efficiency given >= %d layers of reconstructed hits: proton %.1f%%   pi- %.1f%%\n", minLayers,
         Pct(nRecoGivenHits[0], nStage[0][1]), Pct(nRecoGivenHits[1], nStage[1][1]));
  printf("accepted pi-: tracking efficiency vs true momentum [GeV]\n");
  for (int b = 0; b < nPB; ++b) {
    printf("  %3.0f-%3.0f: %4d / %4d (%3.0f%%)\n", pEdges[b], pEdges[b + 1],
           piByMomentum[b][1], piByMomentum[b][0], Pct(piByMomentum[b][1], piByMomentum[b][0]));
  }

  // ===== Plots =====
  for (int t = 0; t < 2; ++t) {
    for (TEfficiency* e : {&eP[t], &eT[t], &eZ[t], &eL[t]}) {
      Style(*e, t == 0 ? kBlue : kRed, t == 0 ? 20 : 21);
    }
  }
  TCanvas c("c", "", 1300, 1000);
  c.Divide(2, 2);
  TLegend leg(0.6, 0.15, 0.85, 0.3);
  leg.AddEntry(&eP[0], "proton", "p");
  leg.AddEntry(&eP[1], "#pi^{-}", "p");
  c.cd(1);
  DrawEff({&eP[0], &eP[1]});
  leg.Draw();
  c.cd(2);
  DrawEff({&eT[0], &eT[1]});
  leg.Draw();
  c.cd(3);
  DrawEff({&eZ[0], &eZ[1]});
  leg.Draw();
  c.cd(4);
  DrawEff({&eL[0], &eL[1]});
  leg.Draw();
  lb0::SpaceTitles(&c);
  c.SaveAs(TString(outbase) + ".png");
  gStyle->SetLineScalePS(1.5);   // PDF line widths as in the PNG (ROOT default 3 is too thick)
  c.SaveAs(TString(outbase) + ".pdf");
}
