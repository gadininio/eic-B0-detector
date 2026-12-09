// msf_reweight.C: Sullivan-process reweighting and unweighting of eic_mesonsf_generator (K+ Lambda, v1.0.0) events.
//
// The generator samples flat: Q2 uniform in [Q2min, Q2max] (or ln Q2 uniform, logQ2 = true, as in our patched copy), ln x uniform in [xmin, xmax], the Lambda momentum
// uniform inside a sphere of radius pSMax in the proton rest frame (|t| < 2 GeV2); its own weight (typ = 3)
// depends only on x and Q2. Here every event gets instead the Sullivan cross section
//   d4sigma/(dx dQ2 dx_L dt) = 3.881e5 nb GeV2 * 4 pi alpha^2 / (x Q2^2) * (1 - y + y^2/2) * F2K(x_K, Q2) * f(x_L, t),
//   f(x_L, t) = 1/(2 pi) * 14.688 * (1 - x_L) (-t) / (mK^2 - t)^2 * exp(-(mK^2 - t) / (1 - x_L))   [Lambda^2 = 1 GeV2]
// (formula and kaon F2 = IMParton global fit as in github.com/rong-wang-impcas/tagged-Lambda-DIS, Xie et al.,
// Chin. Phys. C 46 (2022) 064107), x_K = x / (1 - x_L), divided by the generator's sampling density:
//   dsigma / (dQ2 d(ln x) d3p) = d4sigma/(dx dQ2 dx_L dt) * x * (2 / E_rest) / (2 pi)
// (in the proton rest frame d3p = (E/2) dt dx_L dphi; the Lambda azimuth is integrated in d4sigma).
// All variables from the event four-vectors (Lorentz invariants): q = k - k', x = Q2 / 2P.q, y = P.q / P.k,
// t = (P - p_Lambda)^2, x_L = p_Lambda.k / P.k, E_rest = P.p_Lambda / M.
// Total cross section of the generated phase space: sigma = V / nTrials * sum(w), V = (Q2max - Q2min) ln(xmax/xmin)
// (4/3) pi pSMax^3; nTrials = all generator attempts including rejected ones (TRIALS_ALL, patched generator).
// Generator-level filter (only these events are kept): Lambda angle thMin-thMax mrad (head-on frame, from the proton beam)
// and x_L > xLMin. sigmaF = the cross section of the filtered events = what the kept events represent.
// Unweighting: keep an event with probability w / wmax, at most nOut events (nOut < 0: all accepted events).
// wmax = the largest weight, or wmaxFix if > 0: a common value for several chunks with different seeds, so that every kept
// event of every chunk has the same weight (chunks are then combined with scripts/gen/msf_combine.py). Weights above wmaxFix
// are counted and their excess printed (it is the relative bias of the unweighted sample; should be ~0).
// The kept events are written unchanged (e', Lambda, and the generator's K+ with momentum -q).
// Two passes over the input (weights, then writing), so memory does not grow with the number of events.
//
// Run in a folder that contains (links to) the four IMParton grid files of tagged-Lambda-DIS:
//   root -l -b -q 'msf_reweight.C+("in_hepmc.dat","out.hepmc",nTrials,nOut,seed,130,9,1,500,1e-4,1,true,3,25,xLMin,wmaxFix)'
#include "TLorentzVector.h"
#include "TRandom3.h"
#include "TString.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include "piIMParton.cpp"

namespace {
struct Ev { std::vector<std::string> lines; double w = 0, xL = 0, t = 0, th = 0, prest = 0, x = 0, Q2 = 0, y = 0; };
// read the next event (its lines, without the HepMC:: header / footer); false at the end of the file
bool NextEvent(std::ifstream& f, std::string& pending, std::vector<std::string>& lines) {
  lines.clear(); std::string line;
  if (!pending.empty()) { lines.push_back(pending); pending.clear(); }
  while (std::getline(f, line)) {
    if (line.rfind("HepMC::", 0) == 0) continue;
    if (line.rfind("E ", 0) == 0) { if (lines.empty()) { lines.push_back(line); continue; } pending = line; return true; }
    if (!lines.empty()) lines.push_back(line);
  }
  return !lines.empty();
}
const double kMp = 0.938272, kMn = 0.939565, kMK = 0.493677, kMLam = 1.115683, kAlpha = 1 / 137.036;
}

void msf_reweight(const char* in, const char* out, double nTrials, long nOut, int seed = 1,
                  double Ep = 130, double Ee = 9, double Q2min = 1, double Q2max = 500, double xmin = 1e-4, double xmax = 1,
                  bool logQ2 = true, double thMin = 3, double thMax = 25, double xLMin = 0, double wmaxFix = 0)
{
  piIMParton kaon; kaon.setDataSet(321);
  auto F2K = [&](double xk, double Q2) {
    if (xk <= 1e-6 || xk >= 0.999) return 0.;
    double s = 4. / 9. * (kaon.getPDF(2, xk, Q2) + kaon.getPDF(-2, xk, Q2))
             + 1. / 9. * (kaon.getPDF(1, xk, Q2) + kaon.getPDF(-1, xk, Q2) + kaon.getPDF(3, xk, Q2) + kaon.getPDF(-3, xk, Q2));
    return xk * s;
  };
  const double pSMax = std::sqrt(std::pow((kMp * kMp + kMn * kMn + 2.) / (2 * kMp), 2) - kMn * kMn);
  const double V = (logQ2 ? std::log(Q2max / Q2min) : Q2max - Q2min) * std::log(xmax / xmin) * 4. / 3. * M_PI * std::pow(pSMax, 3);

  // pass 1: weights (per event: w, and x_L, t, angle for the printout)
  std::vector<double> W; std::vector<float> XL, T, TH;   // weights in double: some are below the float range
  long nBad = 0; double sumW = 0;
  long dec[10] = {0};
  {
  std::ifstream fin(in); std::string pending; Ev e;
  while (NextEvent(fin, pending, e.lines)) {
    e.w = 0; e.xL = e.t = e.th = 0;
    struct Push { Ev& e; std::vector<double>&W; std::vector<float>&XL,&T,&TH; ~Push() { W.push_back(e.w); XL.push_back(e.xL); T.push_back(e.t); TH.push_back(e.th); } } push{e, W, XL, T, TH};
    TLorentzVector k, P, kp, lam;
    for (auto& l : e.lines) {
      if (l.rfind("P ", 0) != 0) continue;
      std::istringstream is(l.substr(2)); int id, par, pdg, st; double px, py, pz, E, m;
      is >> id >> par >> pdg >> px >> py >> pz >> E >> m >> st;
      TLorentzVector v(px, py, pz, E);
      if (st == 4 && pdg == 11) k = v; else if (st == 4 && pdg == 2212) P = v;
      else if (st == 1 && pdg == 11) kp = v; else if (st == 1 && pdg == 3122) lam = v;
    }
    TLorentzVector q = k - kp;
    double Q2 = -q.M2(), Pq = P.Dot(q), x = Q2 / (2 * Pq), y = Pq / P.Dot(k);
    double t = (P - lam).M2(), xL = lam.Dot(k) / P.Dot(k), Erest = P.Dot(lam) / kMp;
    double prest = std::sqrt(std::max(0., Erest * Erest - kMLam * kMLam));
    e.x = x; e.Q2 = Q2; e.y = y; e.t = t; e.xL = xL; e.prest = prest;
    TVector3 pl = lam.Vect(); e.th = 1000 * pl.Theta();   // head-on generator frame: angle to the proton beam
    int b = std::min(9, (int)(10 * std::pow(prest / pSMax, 3))); dec[b]++;
    if (!(Q2 > 0 && x > 0 && x < 1 && y > 0 && y < 1 && xL > 0 && xL < 1 && t < 0)) { ++nBad; continue; }
    double xK = x / (1 - xL);
    double flux = 1. / (2 * M_PI) * 14.688 * (1 - xL) * (-t) / std::pow(kMK * kMK - t, 2) * std::exp(-(kMK * kMK - t) / (1 - xL));
    double s4 = 3.881e5 * 4 * M_PI * kAlpha * kAlpha / (x * Q2 * Q2) * (1 - y + y * y / 2) * F2K(xK, Q2) * flux;   // nb / GeV^4
    double w = s4 * x * (2 / Erest) / (2 * M_PI) * (logQ2 ? Q2 : 1.);   // per d(ln Q2) d(ln x) d3p (or dQ2)
    if (!(w >= 0) || !std::isfinite(w)) { ++nBad; continue; }
    e.w = w; sumW += w;
  }
  }
  const size_t nEv = W.size();
  const double sigma = V / nTrials * sumW;   // nb, whole generated phase space
  // generator-level filter on the Lambda angle (head-on frame, from the proton beam): only these events are kept
  double sumWf = 0;
  for (size_t i = 0; i < nEv; ++i) { if (TH[i] < thMin || TH[i] > thMax || XL[i] < xLMin) W[i] = 0; else sumWf += W[i]; }
  const double sigmaF = V / nTrials * sumWf;
  std::vector<double> ws; for (double w : W) if (w > 0) ws.push_back(w);
  std::sort(ws.begin(), ws.end());
  const double wmaxSeen = ws.empty() ? 0 : ws.back();
  const double wmax = wmaxFix > 0 ? wmaxFix : wmaxSeen;
  long nAbove = 0; double excess = 0;
  for (double w : ws) if (w > wmax) { ++nAbove; excess += w - wmax; }
  printf("read %zu events (nTrials %.0f), invalid %ld; pSMax %.3f GeV, V %.4g\n", nEv, nTrials, nBad, pSMax, V);
  printf("check of the generator sampling: (p_rest/pSMax)^3 deciles (uniform = %.1f %% each):", 100. / 10);
  for (int b = 0; b < 10; ++b) printf(" %.1f", 100. * dec[b] / nEv); printf("\n");
  printf("Sullivan cross section of the generated phase space: %.4g nb; with the Lambda at %.1f-%.1f mrad and x_L > %.2f: %.4g nb (%.1f %%)\n", sigma, thMin, thMax, xLMin, sigmaF, 100 * sigmaF / sigma);
  if (ws.empty()) return;
  printf("weights: max %.3g, 99.9%% %.3g, 99%% %.3g, median %.3g; expected unweighting efficiency mean/max = %.3g\n",
         wmaxSeen, ws[(size_t)(0.999 * (ws.size() - 1))], ws[(size_t)(0.99 * (ws.size() - 1))], ws[ws.size() / 2], sumWf / nEv / wmax);
  if (wmaxFix > 0) printf("fixed wmax %.4g: %ld events above it, their excess = %.3g %% of the filtered cross section (bias)\n",
                          wmaxFix, nAbove, 100 * excess / sumWf);

  // unweight
  TRandom3 rnd(seed);
  std::ofstream fo(out);
  fo << "HepMC::Version 3.02.02\nHepMC::Asciiv3-START_EVENT_LISTING\n";
  long nAcc = 0; std::vector<double> axL, at, ath; long nB0 = 0, nB0x = 0;
  std::ifstream fin2(in); std::string pending2; Ev e;
  for (size_t i = 0; i < nEv && NextEvent(fin2, pending2, e.lines); ++i) {
    if (nOut >= 0 && nAcc >= nOut) break;
    e.w = W[i]; e.xL = XL[i]; e.t = T[i]; e.th = TH[i];
    if (e.w <= 0 || rnd.Uniform() * wmax > e.w) continue;
    ++nAcc;
    for (size_t i = 0; i < e.lines.size(); ++i) {
      if (i == 0) { std::istringstream is(e.lines[0].substr(2)); long id, nv, np; is >> id >> nv >> np; fo << "E " << nAcc - 1 << " " << nv << " " << np << "\n"; }
      else fo << e.lines[i] << "\n";
    }
    axL.push_back(e.xL); at.push_back(-e.t); ath.push_back(e.th);
    if (e.th >= 5.5 && e.th <= 20) { ++nB0; if (e.xL > 0.6) ++nB0x; }
  }
  fo << "HepMC::Asciiv3-END_EVENT_LISTING\n";
  fo.close();
  auto Q = [](std::vector<double> v, double f) { std::sort(v.begin(), v.end()); return v.empty() ? 0. : v[(size_t)(f * (v.size() - 1))]; };
  printf("kept %ld events (requested %ld) -> %s; equivalent luminosity %.4g pb^-1 (filtered cross section)\n", nAcc, nOut, out, nAcc / (sigmaF * 1e3));
  printf("kept events: x_L 10/50/90%% %.2f %.2f %.2f; |t| %.2f %.2f %.2f GeV2; Lambda angle %.1f %.1f %.1f mrad\n",
         Q(axL, .1), Q(axL, .5), Q(axL, .9), Q(at, .1), Q(at, .5), Q(at, .9), Q(ath, .1), Q(ath, .5), Q(ath, .9));
  printf("kept events with the Lambda at 5.5-20 mrad: %ld (%.1f %%), and x_L > 0.6: %ld (%.1f %%)\n",
         nB0, 100. * nB0 / std::max(1L, nAcc), nB0x, 100. * nB0x / std::max(1L, nAcc));
  printf("MSF_SUMMARY sigma_nb %.6g sigmaF_nb %.6g nTrials %.0f nRead %zu nKept %ld wmax %.6g nAboveWmax %ld excessFrac %.4g\n",
         sigma, sigmaF, nTrials, nEv, nAcc, wmax, nAbove, sumWf > 0 ? excess / sumWf : 0.);
}
