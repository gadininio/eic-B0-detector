// SampleTitle.h
//
// Pieces of plot titles derived from the input file names, so that a title always describes the sample that was read
// (used by kaon_kinematics.C, kaon_sensitivity.C and electron_id.C).
//
//   kaontitle::Generator(files)  "#Lambda-tagged DIS (Pythia8)", or "Sullivan (eic_mesonsf_generator, reweighted)" for
//                                file names with "msf_"; ", afterburner" is appended when the names contain "_ab_" or "_ab/"
//                                (msf_9x130_ab_..., msf_9x130_xl55_ab_...).
//   kaontitle::Beam(files, Ep)   "ep 9#times130 GeV" from the first "<Ee>x<Ep>" in the file names (9x130, 10x100, ...);
//                                without it (the 18x275 Pythia files in lambda_dis/ have no energies in their names):
//                                "ep 18#times275 GeV" for Ep = 275, otherwise "E_{p} = <Ep> GeV".
#ifndef KAON_SAMPLE_TITLE_H
#define KAON_SAMPLE_TITLE_H

#include "TPRegexp.h"
#include "TObjArray.h"
#include "TObjString.h"
#include "TString.h"

namespace kaontitle {

inline TString Generator(const TString& files) {
  TString generator = "#Lambda-tagged DIS (Pythia8)";
  if (files.Contains("msf_")) {
    generator = "Sullivan (eic_mesonsf_generator, reweighted)";
  }
  if (files.Contains("_ab_") || files.Contains("_ab/")) {
    generator += ", afterburner";
  }
  return generator;
}

inline TString Beam(const TString& files, double Ep) {
  TPRegexp energies("(\\d+)x(\\d+)");
  TObjArray* match = energies.MatchS(files);
  TString beam;
  if (match->GetEntriesFast() == 3) {
    const TString electronEnergy = ((TObjString*)match->At(1))->GetString();
    const TString protonEnergy = ((TObjString*)match->At(2))->GetString();
    beam = "ep " + electronEnergy + "#times" + protonEnergy + " GeV";
  } else if (Ep == 275) {
    beam = "ep 18#times275 GeV";
  } else {
    beam = TString::Format("E_{p} = %.0f GeV", Ep);
  }
  delete match;
  return beam;
}

}  // namespace kaontitle

#endif
