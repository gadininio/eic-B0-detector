// resim_check.C
//
// Check of a re-simulated file (scripts/production/msf_resim_calo.sh) against the original one:
//   (1) same number of events; every numeric leaf of the original file has the same sum over all events in the new
//       file (the events are the original ones);
//   (2) the added collections are there, with their size per event;
//   (3) the ScFi truth associations: per event, ScFi clusters, associations, and clusters with >= 1 association.
// Usage
//   root -l -b -q 'resim_check.C+("<original>.edm4eic.root","<new>.edm4eic.root")'
#include "TBranch.h"
#include "TFile.h"
#include "TLeaf.h"
#include "TString.h"
#include "TTree.h"
#include "TTreeFormula.h"
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>

namespace {

// sum over all events of the sum of a leaf's values ("Sum$(leaf)")
double LeafSum(TTree* t, const char* leaf)
{
  TTreeFormula f("f", TString::Format("Sum$(%s)", leaf), t);
  double s = 0;
  for (Long64_t i = 0; i < t->GetEntries(); ++i) {
    t->LoadTree(i);
    f.UpdateFormulaLeaves();
    s += f.EvalInstance();
  }
  return s;
}

// compressed size per event of the branches of collection c ("c", "c.*", "_c_*")
double CollectionKB(TTree* t, const TString& c)
{
  double bytes = 0;
  for (auto* o : *t->GetListOfBranches()) {
    TBranch* b = (TBranch*)o;
    const TString bn = b->GetName();
    if (bn == c || bn == c + "_" || bn.BeginsWith(c + ".") || bn.BeginsWith("_" + c + "_")) {
      bytes += b->GetZipBytes("*");
    }
  }
  return bytes / t->GetEntries() / 1024;
}

}  // namespace

void resim_check(const char* original, const char* resim)
{
  TFile* fo = TFile::Open(original);
  TFile* fn = TFile::Open(resim);
  TTree* to = fo->Get<TTree>("events");
  TTree* tn = fn->Get<TTree>("events");
  printf("events: original %lld, new %lld\n", to->GetEntries(), tn->GetEntries());

  // (1) leaf sums
  int nLeaves = 0;
  int nDiff = 0;
  int nMissing = 0;
  for (auto* o : *to->GetListOfLeaves()) {
    TLeaf* l = (TLeaf*)o;
    const TString type = l->GetTypeName();
    if (!(type.Contains("Float") || type.Contains("Double") || type.Contains("Int") || type.Contains("Long") ||
          type.Contains("Short") || type.Contains("Char") || type == "float" || type == "double" || type == "int")) {
      continue;
    }
    if (!tn->GetLeaf(l->GetName())) {
      ++nMissing;
      printf("  missing in the new file: %s\n", l->GetName());
      continue;
    }
    const double a = LeafSum(to, l->GetName());
    const double b = LeafSum(tn, l->GetName());
    ++nLeaves;
    if (std::fabs(a - b) > 1e-6 * std::max(1.0, std::fabs(a))) {
      ++nDiff;
      if (nDiff <= 20) {
        printf("  differs: %-70s %.6g vs %.6g\n", l->GetName(), a, b);
      }
    }
  }
  printf("(1) numeric leaves of the original compared: %d, different sums: %d, missing: %d\n", nLeaves, nDiff,
         nMissing);

  // (2) added collections
  const std::vector<TString> added = {
      "EcalEndcapNClusters", "EcalBarrelClusters", "EcalEndcapPClusters", "EcalBarrelScFiClusters",
      "EcalBarrelImagingClusters", "EcalEndcapNClusterAssociations", "EcalBarrelClusterAssociations",
      "EcalEndcapPClusterAssociations", "EcalBarrelScFiClusterAssociations", "EcalBarrelImagingClusterAssociations",
      "CalorimeterTrackProjections", "EcalEndcapNTrackClusterMatches", "EcalBarrelTrackClusterMatches",
      "EcalEndcapPTrackClusterMatches"};
  double sum = 0;
  printf("(2) added collections (kB/event):\n");
  for (const TString& c : added) {
    const double kb = CollectionKB(tn, c);
    sum += kb;
    printf("  %-40s %s %6.2f\n", c.Data(), tn->GetBranch(c) ? "present" : "MISSING", kb);
  }
  printf("  total added %.1f kB/event; whole file: original %.1f, new %.1f kB/event\n", sum,
         to->GetZipBytes() / 1024. / to->GetEntries(), tn->GetZipBytes() / 1024. / tn->GetEntries());

  // (3) ScFi truth associations
  const double nCl = LeafSum(tn, "EcalBarrelScFiClusters.energy") >= 0 ? tn->Draw("EcalBarrelScFiClusters.energy", "", "goff") : 0;
  const double nAs = tn->Draw("_EcalBarrelScFiClusterAssociations_rec.index", "", "goff");
  const double nAsMC = tn->Draw("_EcalBarrelScFiClusterAssociations_sim.index", "_EcalBarrelScFiClusterAssociations_sim.index >= 0", "goff");
  printf("(3) ScFi clusters %.0f, associations %.0f (with an MC particle %.0f); per event %.2f clusters\n", nCl, nAs,
         nAsMC, nCl / tn->GetEntries());
}
