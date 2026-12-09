// msf_reweight.C
//
// Turns flat phase-space events of eic_mesonsf_generator (e p -> e' Lambda K+, v1.0.0, our patched copy) into an
// unweighted Sullivan-process sample.
//
// Steps
//   1. Weight:   every event gets  w = (Sullivan cross section) / (generator sampling density)          [Weight()]
//   2. Totals:   sigma   = V / nTrials * sum(w)          cross section of the whole generated phase space
//                sigma_F = the same sum over the events that pass the selection                     [PassesSelection()]
//   3. Unweight: keep an event with probability w / wmax; every kept event then represents sigma_F / nKept
//   4. Write:    the kept events, unchanged, to a HepMC3 file; print a summary (last line MSF_SUMMARY, read by scripts)
//
// Physics (formula and kaon F2 as in github.com/rong-wang-impcas/tagged-Lambda-DIS, Xie et al., Chin. Phys. C 46 (2022) 064107)
//   d4sigma / (dx dQ2 dx_L dt) = C * 4 pi alpha^2 / (x Q2^2) * (1 - y + y^2/2) * F2K(x_K, Q2) * f(x_L, t)   [nb / GeV^4]
//   kaon flux  f(x_L, t) = 1/(2 pi) * 14.688 * (1 - x_L) (-t) / (mK^2 - t)^2 * exp(-(mK^2 - t) / (1 - x_L))
//              (s-exponential form factor, Lambda^2 = 1 GeV^2);  x_K = x / (1 - x_L)
//   C = 3.881e5 nb GeV^2, the value used in tagged-Lambda-DIS (the usual (hbar c)^2 = 3.894e5 nb GeV^2, 0.3 % higher)
//
// Generator sampling (what the weight divides by)
//   ln x uniform in [xmin, xmax]; ln Q2 uniform (logQ2 = true, our patch) or Q2 uniform in [Q2min, Q2max];
//   Lambda momentum uniform inside a sphere of radius pSMax in the proton rest frame (|t| < 2 GeV^2).
//   Phase-space volume V = ln(Q2max/Q2min) [or Q2max - Q2min] * ln(xmax/xmin) * 4/3 pi pSMax^3.
//   In the proton rest frame d3p = (E_rest / 2) dt dx_L dphi, and the Sullivan formula is already integrated over phi, so
//     d sigma / (d ln x  d ln Q2  d3p) = d4sigma/(dx dQ2 dx_L dt) * x * Q2 * 2 / E_rest / (2 pi).
//   nTrials = ALL generator attempts, including rejected ones (TRIALS_ALL, printed by the patched generator).
//
// Selection of generated events: Lambda angle to the proton beam in [thMin, thMax] mrad (head-on generator frame) and
//   x_L > xLMin, on the true (generated) quantities. It is NOT inside the generator: the generator produces every event in
//   its full phase space; events outside the selection get weight 0 here and are never kept (so never simulated). This
//   costs only generation time (cheap); sigma_F accounts for it, so the kept events are an unbiased sample of the selected
//   region. (The printout and MSF_SUMMARY call it "filter" / sigmaF.)
// wmax: the largest weight of this run, or wmaxFix if > 0. Chunks of one sample generated with different seeds must use the
//   same wmaxFix so that all their kept events have the same weight (combined with scripts/gen/msf_combine.py). Weights above
//   wmaxFix would be under-represented; their share of sigma_F is printed (should be 0).
//
// Usage (in a folder with links to the four grid_*.dat files of tagged-Lambda-DIS, whose folder is on the include path):
//   root -l -b -q -e 'gSystem->AddIncludePath("-I<tagged-Lambda-DIS>");' -e 'gROOT->ProcessLine(".L msf_reweight.C+");' \
//        -e 'msf_reweight("in_hepmc.dat", "out.hepmc", nTrials, nOut)'
//   Normally run through scripts/gen/msf_sullivan.sh.
// Arguments
//   in, out           generator HepMC3 file (OUTPUTS/..._hepmc.dat), output HepMC3 file
//   nTrials           all generator attempts (TRIALS_ALL)
//   nOut              number of events to keep (< 0: all accepted)
//   seed              random seed of the unweighting
//   Ep, Ee            beam energies [GeV] (only for the record; the kinematics come from the event's beam particles)
//   Q2min, Q2max, xmin, xmax, logQ2   generator ranges and Q2 sampling (must match the generator run)
//   thMin, thMax      Lambda angle selection [mrad];  xLMin  x_L selection (0 = none);  wmaxFix  fixed wmax (0 = largest weight)
#include "TLorentzVector.h"
#include "TRandom3.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "piIMParton.cpp"

namespace {

// ---------------------------------------------------------------- constants
const double kMassProton  = 0.938272;   // GeV
const double kMassNeutron = 0.939565;
const double kMassKaon    = 0.493677;
const double kMassLambda  = 1.115683;
const double kAlpha       = 1 / 137.036;
const double kNbGeV2      = 3.881e5;    // GeV^-2 -> nb, as in tagged-Lambda-DIS

// Radius of the generator's Lambda-momentum sphere in the proton rest frame (fixed in the generator code)
double GeneratorPSMax() {
  const double e = (kMassProton * kMassProton + kMassNeutron * kMassNeutron + 2.) / (2 * kMassProton);
  return std::sqrt(e * e - kMassNeutron * kMassNeutron);
}

// ---------------------------------------------------------------- reading HepMC3 events
// Reads one event at a time (its lines from "E ..." up to the next "E ...", without the HepMC:: header/footer lines).
class HepMCReader {
 public:
  explicit HepMCReader(const char* file) : in_(file) {}

  bool Next(std::vector<std::string>& lines) {
    lines.clear();
    // the "E" line of this event was already read at the end of the previous call
    if (!pending_.empty()) {
      lines.push_back(pending_);
      pending_.clear();
    }
    std::string line;
    while (std::getline(in_, line)) {
      if (line.rfind("HepMC::", 0) == 0) {
        continue;
      }
      const bool newEvent = line.rfind("E ", 0) == 0;
      if (newEvent && !lines.empty()) {
        // start of the next event: keep its line for the next call
        pending_ = line;
        return true;
      }
      if (newEvent || !lines.empty()) {
        lines.push_back(line);
      }
    }
    return !lines.empty();
  }

 private:
  std::ifstream in_;
  std::string pending_;
};

// ---------------------------------------------------------------- event kinematics
// All from the event's four-vectors (Lorentz invariants, so valid in any frame):
//   q = k - k', Q2 = -q^2, x = Q2 / 2P.q, y = P.q / P.k, t = (P - p_Lambda)^2, x_L = p_Lambda.k / P.k,
//   E_rest = P.p_Lambda / M (Lambda energy in the proton rest frame), theta = Lambda angle to the beam axis (head-on frame).
struct Kinematics {
  double x = 0;
  double Q2 = 0;          // GeV^2
  double y = 0;
  double t = 0;           // GeV^2 (negative)
  double xL = 0;
  double Erest = 0;       // Lambda energy in the proton rest frame [GeV]
  double pRest = 0;       // Lambda momentum in the proton rest frame [GeV]
  double thetaMrad = 0;   // Lambda angle to the proton beam [mrad]
  bool valid = false;     // inside the physical region (else the event gets no weight)
};

Kinematics EventKinematics(const std::vector<std::string>& lines) {
  TLorentzVector k;        // beam electron
  TLorentzVector P;        // beam proton
  TLorentzVector kPrime;   // scattered electron
  TLorentzVector lambda;
  for (const auto& line : lines) {
    // particle line: P id parent pdg px py pz E m status
    if (line.rfind("P ", 0) != 0) {
      continue;
    }
    std::istringstream is(line.substr(2));
    int id, parent, pdg, status;
    double px, py, pz, E, m;
    is >> id >> parent >> pdg >> px >> py >> pz >> E >> m >> status;
    const TLorentzVector v(px, py, pz, E);
    if (status == 4 && pdg == 11) {
      k = v;
    } else if (status == 4 && pdg == 2212) {
      P = v;
    } else if (status == 1 && pdg == 11) {
      kPrime = v;
    } else if (status == 1 && pdg == 3122) {
      lambda = v;
    }
  }

  Kinematics K;
  const TLorentzVector q = k - kPrime;
  K.Q2 = -q.M2();
  K.x = K.Q2 / (2 * P.Dot(q));
  K.y = P.Dot(q) / P.Dot(k);
  K.t = (P - lambda).M2();
  K.xL = lambda.Dot(k) / P.Dot(k);
  K.Erest = P.Dot(lambda) / kMassProton;
  K.pRest = std::sqrt(std::max(0., K.Erest * K.Erest - kMassLambda * kMassLambda));
  K.thetaMrad = 1000 * lambda.Vect().Theta();
  K.valid = K.Q2 > 0 && K.x > 0 && K.x < 1 && K.y > 0 && K.y < 1 && K.xL > 0 && K.xL < 1 && K.t < 0;
  return K;
}

// ---------------------------------------------------------------- Sullivan cross section
// Kaon structure function F2K(x_K, Q2) = x_K * sum_q e_q^2 (q + qbar), IMParton global fit (u, d, s quarks)
double KaonF2(piIMParton& kaon, double xK, double Q2) {
  if (xK <= 1e-6 || xK >= 0.999) {
    return 0;
  }
  const double up = kaon.getPDF(2, xK, Q2) + kaon.getPDF(-2, xK, Q2);
  const double down = kaon.getPDF(1, xK, Q2) + kaon.getPDF(-1, xK, Q2);
  const double strange = kaon.getPDF(3, xK, Q2) + kaon.getPDF(-3, xK, Q2);
  return xK * (4. / 9. * up + 1. / 9. * (down + strange));
}

// Kaon flux in the proton, f(x_L, t), s-exponential form factor with Lambda^2 = 1 GeV^2
double KaonFlux(double xL, double t) {
  const double mK2 = kMassKaon * kMassKaon;
  return 1. / (2 * M_PI) * 14.688 * (1 - xL) * (-t) / std::pow(mK2 - t, 2) * std::exp(-(mK2 - t) / (1 - xL));
}

// d4sigma / (dx dQ2 dx_L dt) in nb / GeV^4
double SullivanCrossSection(const Kinematics& K, double F2K) {
  const double y = K.y;
  return kNbGeV2 * 4 * M_PI * kAlpha * kAlpha / (K.x * K.Q2 * K.Q2) * (1 - y + y * y / 2) * F2K * KaonFlux(K.xL, K.t);
}

// Event weight = Sullivan cross section per unit of the generator's sampling variables (ln x, ln Q2 or Q2, d3p).
// Returns -1 if the event is outside the physical region or the weight is not a finite number (counted as invalid).
double Weight(const Kinematics& K, piIMParton& kaon, bool logQ2) {
  if (!K.valid) {
    return -1;
  }
  const double xK = K.x / (1 - K.xL);
  const double sigma4 = SullivanCrossSection(K, KaonF2(kaon, xK, K.Q2));
  // Jacobian: dx -> d ln x (x), dQ2 -> d ln Q2 (Q2), dt dx_L dphi -> d3p (2 / E_rest), integrated azimuth (1 / 2 pi)
  const double jacobian = K.x * (logQ2 ? K.Q2 : 1.) * (2 / K.Erest) / (2 * M_PI);
  const double w = sigma4 * jacobian;
  if (w >= 0 && std::isfinite(w)) {
    return w;
  }
  return -1;
}

// ---------------------------------------------------------------- selection and printout helpers
// Selection of the generated events (true quantities)
struct Selection {
  double thMin;   // Lambda angle to the proton beam [mrad]
  double thMax;
  double xLMin;
};

bool PassesSelection(const Kinematics& K, const Selection& sel) {
  return K.thetaMrad >= sel.thMin && K.thetaMrad <= sel.thMax && K.xL >= sel.xLMin;
}

double Quantile(std::vector<double> v, double f) {
  if (v.empty()) {
    return 0;
  }
  std::sort(v.begin(), v.end());
  return v[(size_t)(f * (v.size() - 1))];
}

// What is kept per event between the two passes (the event text is read again in pass 2)
struct EventInfo {
  double w;           // weight (0 = outside the selection or invalid)
  double xL;
  double minusT;      // |t| [GeV^2]
  double thetaMrad;
};

}  // namespace

void msf_reweight(const char* in, const char* out, double nTrials, long nOut, int seed = 1,
                  double Ep = 130, double Ee = 9, double Q2min = 1, double Q2max = 500, double xmin = 1e-4, double xmax = 1,
                  bool logQ2 = true, double thMin = 3, double thMax = 25, double xLMin = 0, double wmaxFix = 0)
{
  piIMParton kaon;
  kaon.setDataSet(321);   // IMParton kaon PDFs (reads grid_kaon_global_fit.dat)
  const Selection selection{thMin, thMax, xLMin};
  const double pSMax = GeneratorPSMax();
  const double rangeQ2 = logQ2 ? std::log(Q2max / Q2min) : Q2max - Q2min;
  const double volume = rangeQ2 * std::log(xmax / xmin) * 4. / 3. * M_PI * std::pow(pSMax, 3);

  // ---- 1. pass 1: weight of every event (0 if invalid or outside the selection)
  std::vector<EventInfo> events;
  long nInvalid = 0;
  long pRestDeciles[10] = {0};   // check of the generator's sampling: (p_rest / pSMax)^3 should be uniform
  double sumW = 0;
  double sumWSelected = 0;
  {
    HepMCReader reader(in);
    std::vector<std::string> lines;
    while (reader.Next(lines)) {
      const Kinematics K = EventKinematics(lines);
      const int decile = std::min(9, (int)(10 * std::pow(K.pRest / pSMax, 3)));
      pRestDeciles[decile]++;

      double w = Weight(K, kaon, logQ2);
      if (w < 0) {
        ++nInvalid;
        w = 0;
      }
      sumW += w;
      if (!PassesSelection(K, selection)) {
        w = 0;
      }
      sumWSelected += w;
      events.push_back({w, K.xL, -K.t, K.thetaMrad});
    }
  }
  const size_t nEvents = events.size();

  // ---- 2. cross sections and wmax
  const double sigma = volume / nTrials * sumW;                  // nb, whole generated phase space
  const double sigmaSelected = volume / nTrials * sumWSelected;  // nb, the selected events = what the kept events represent

  std::vector<double> weights;
  for (const auto& e : events) {
    if (e.w > 0) {
      weights.push_back(e.w);
    }
  }
  std::sort(weights.begin(), weights.end());
  const double wmaxSeen = weights.empty() ? 0 : weights.back();
  const double wmax = wmaxFix > 0 ? wmaxFix : wmaxSeen;

  // weights above a fixed wmax are under-represented after unweighting: count them and their excess
  long nAboveWmax = 0;
  double excessAboveWmax = 0;
  for (double w : weights) {
    if (w > wmax) {
      ++nAboveWmax;
      excessAboveWmax += w - wmax;
    }
  }

  printf("read %zu events (nTrials %.0f), invalid %ld; pSMax %.3f GeV, V %.4g\n", nEvents, nTrials, nInvalid, pSMax, volume);
  printf("check of the generator sampling: (p_rest/pSMax)^3 deciles (uniform = 10.0 %% each):");
  for (long n : pRestDeciles) {
    printf(" %.1f", 100. * n / nEvents);
  }
  printf("\n");
  printf("Sullivan cross section of the generated phase space: %.4g nb; with the Lambda at %.1f-%.1f mrad and x_L > %.2f: %.4g nb (%.1f %%)\n",
         sigma, thMin, thMax, xLMin, sigmaSelected, 100 * sigmaSelected / sigma);
  if (weights.empty()) {
    return;
  }
  printf("weights: max %.3g, 99.9%% %.3g, 99%% %.3g, median %.3g; expected unweighting efficiency mean/max = %.3g\n",
         wmaxSeen, Quantile(weights, 0.999), Quantile(weights, 0.99), weights[weights.size() / 2], sumWSelected / nEvents / wmax);
  if (wmaxFix > 0) {
    printf("fixed wmax %.4g: %ld events above it, their excess = %.3g %% of the filtered cross section (bias)\n",
           wmaxFix, nAboveWmax, 100 * excessAboveWmax / sumWSelected);
  }

  // ---- 3. + 4. pass 2: unweighting, write the kept events (renumbered from 0)
  TRandom3 random(seed);
  std::ofstream fout(out);
  fout << "HepMC::Version 3.02.02\nHepMC::Asciiv3-START_EVENT_LISTING\n";
  long nKept = 0;
  long nKeptB0 = 0;          // kept events with the Lambda at 5.5-20 mrad
  long nKeptB0HighXL = 0;    // ... and x_L > 0.6
  std::vector<double> keptXL;
  std::vector<double> keptMinusT;
  std::vector<double> keptTheta;

  HepMCReader reader(in);
  std::vector<std::string> lines;
  for (size_t i = 0; i < nEvents && reader.Next(lines); ++i) {
    if (nOut >= 0 && nKept >= nOut) {
      break;
    }
    const EventInfo& e = events[i];
    // outside the selection or weight 0: no random number is drawn
    if (e.w <= 0) {
      continue;
    }
    // keep with probability w / wmax
    if (random.Uniform() * wmax > e.w) {
      continue;
    }

    // header line "E <number> <vertices> <particles>": renumber, then copy the rest of the event unchanged
    std::istringstream header(lines[0].substr(2));
    long number, nVertices, nParticles;
    header >> number >> nVertices >> nParticles;
    fout << "E " << nKept << " " << nVertices << " " << nParticles << "\n";
    for (size_t l = 1; l < lines.size(); ++l) {
      fout << lines[l] << "\n";
    }
    ++nKept;

    keptXL.push_back(e.xL);
    keptMinusT.push_back(e.minusT);
    keptTheta.push_back(e.thetaMrad);
    if (e.thetaMrad >= 5.5 && e.thetaMrad <= 20) {
      ++nKeptB0;
      if (e.xL > 0.6) {
        ++nKeptB0HighXL;
      }
    }
  }
  fout << "HepMC::Asciiv3-END_EVENT_LISTING\n";
  fout.close();

  printf("kept %ld events (requested %ld) -> %s; equivalent luminosity %.4g pb^-1 (filtered cross section)\n",
         nKept, nOut, out, nKept / (sigmaSelected * 1e3));
  printf("kept events: x_L 10/50/90%% %.2f %.2f %.2f; |t| %.2f %.2f %.2f GeV2; Lambda angle %.1f %.1f %.1f mrad\n",
         Quantile(keptXL, .1), Quantile(keptXL, .5), Quantile(keptXL, .9),
         Quantile(keptMinusT, .1), Quantile(keptMinusT, .5), Quantile(keptMinusT, .9),
         Quantile(keptTheta, .1), Quantile(keptTheta, .5), Quantile(keptTheta, .9));
  const double keptDenominator = std::max(1L, nKept);
  printf("kept events with the Lambda at 5.5-20 mrad: %ld (%.1f %%), and x_L > 0.6: %ld (%.1f %%)\n",
         nKeptB0, 100. * nKeptB0 / keptDenominator, nKeptB0HighXL, 100. * nKeptB0HighXL / keptDenominator);
  const double excessFraction = sumWSelected > 0 ? excessAboveWmax / sumWSelected : 0.;
  printf("MSF_SUMMARY sigma_nb %.6g sigmaF_nb %.6g nTrials %.0f nRead %zu nKept %ld wmax %.6g nAboveWmax %ld excessFrac %.4g\n",
         sigma, sigmaSelected, nTrials, nEvents, nKept, wmax, nAboveWmax, excessFraction);
}
