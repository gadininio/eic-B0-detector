// DSEKaon.h
//
// Kaon valence u-quark distribution x u_v^K(x) and gluon distribution of two Dyson-Schwinger-equation (DSE)
// calculations, as analytic fits:
//   DSE-CSM  continuum Schwinger function methods, realistic effective interaction
//            (Z.-F. Cui, C. D. Roberts et al., Eur. Phys. J. C 80 (2020) 1064)
//   DSE-SCI  symmetry-preserving contact interaction (a non-realistic, momentum-independent interaction)
//
// Source of the numbers: the ePIC meson-structure group's analysis code, github.com/JeffersonLab/meson-structure,
//   commit 5e8cfe680ce7 (2026-12-09), analysis/common/model_dse.py, PARAMETERS[('kaon', 'valence')] and
//   PARAMETERS[('kaon', 'glue')]. These are the curves of B. Fraisse et al., 3rd ePIC physics readiness workshop,
//   Lehigh 2026, slides 19-20 (left: valence, right: glue).
//
// Form of the fits: f(x) = A x^a (1 - x)^b exp(c1 x + c2 x^2 + c3 x^3 + c4 x^4), where
//   valence:  f = x u_v^K(x)
//   glue:     f = x g^K(x; zeta_5) x (10 x)^2, the quantity plotted by the group (model_plotting.py plot_dse, y axis
//             "x_K g^K(x;zeta_5) x (10 x_K)^2", 0-1.9); the (10 x)^2 factor suppresses the small-x rise for display.
// Scale: not stated in model_dse.py; the companion glue curves are at zeta_5 = 5.2 GeV and the CSM fit agrees with
//   Cui et al. Table 5 (zeta_5) to 1-3 % at 0.05 < x < 0.5, so the curves are taken to be at zeta = 5.2 GeV
//   (Q^2 = 27 GeV^2).
// Checks: valence SCI peaks at 0.3205 (x = 0.265), CSM at 0.3762 (x = 0.255); integral of u_v^K = 0.99 (SCI), 0.97
//   (CSM). Glue SCI peaks at 1.676 (x = 0.306), CSM at 1.547 (x = 0.268); the CSM gluon momentum fraction
//   <x>_g = 0.42 (Cui et al.: 0.44(2) at zeta_5).
//
// Functions (namespace dsekaon): XUvSCI(x), XUvCSM(x), XUvMean(x) = (SCI + CSM) / 2 for the valence, and
// XGSCI(x), XGCSM(x), XGMean(x) for the glue (x g (10 x)^2); the means are the central values of the projected bands
// in the meson-structure group's plots.
#ifndef DSE_KAON_H
#define DSE_KAON_H

#include <cmath>

namespace dsekaon {

// parameters of one fit
struct Fit {
  double logA;    // ln of the normalization A
  double a;       // exponent of x
  double b;       // exponent of (1 - x)
  double c[4];    // coefficients of x, x^2, x^3, x^4 in the exponential
};

// DSE-SCI kaon valence (model_dse.py, first entry)
const Fit kSCI = {0.34178409, 0.65570682, 2.06317399, {-0.31769991, 2.52734638, -4.57612513, 3.68841809}};

// DSE-CSM kaon valence (model_dse.py, second entry)
const Fit kCSM = {1.00371903, 0.87228618, 5.32960474, {2.19958339, 4.54166333, -6.53284156, 7.48602113}};

// DSE-SCI kaon glue, x g (10 x)^2 (model_dse.py, first entry)
const Fit kSCIGlue = {1.34369499, 0.71136305, 2.28073064, {5.47288434, -12.33487604, 13.41377199, -6.34889462}};

// DSE-CSM kaon glue, x g (10 x)^2 (model_dse.py, second entry)
const Fit kCSMGlue = {2.90666107, 1.28147620, -0.74394435, {-0.52070446, -18.69048583, 30.88826911, -24.79239594}};

// f(x) of one fit; 0 outside 0 < x < 1
inline double Evaluate(const Fit& f, double x) {
  if (x <= 0 || x >= 1) {
    return 0;
  }
  double polynomial = 0;
  double xPower = x;
  for (int k = 0; k < 4; ++k) {
    polynomial += f.c[k] * xPower;
    xPower *= x;
  }
  return std::exp(f.logA) * std::pow(x, f.a) * std::pow(1 - x, f.b) * std::exp(polynomial);
}

// DSE-SCI: x u_v^K(x)
inline double XUvSCI(double x) {
  return Evaluate(kSCI, x);
}

// DSE-CSM: x u_v^K(x)
inline double XUvCSM(double x) {
  return Evaluate(kCSM, x);
}

// central value of the projected bands: the mean of the two models
inline double XUvMean(double x) {
  return 0.5 * (XUvSCI(x) + XUvCSM(x));
}

// DSE-SCI: x g^K(x) (10 x)^2
inline double XGSCI(double x) {
  return Evaluate(kSCIGlue, x);
}

// DSE-CSM: x g^K(x) (10 x)^2
inline double XGCSM(double x) {
  return Evaluate(kCSMGlue, x);
}

// central value of the projected glue band: the mean of the two models
inline double XGMean(double x) {
  return 0.5 * (XGSCI(x) + XGCSM(x));
}

}  // namespace dsekaon

#endif
