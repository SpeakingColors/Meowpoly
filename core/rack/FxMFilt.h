// Master Filter: low pass, high pass, band pass, notch and formant with slopes from 6 to 96 dB per octave.
// The window draws its curve from the same design code the sound runs through.
#pragma once
#include "Fx.h"
namespace whisker {
constexpr int kNumSlopes = 10;
inline const int kSlopePoles[kNumSlopes] = {1, 2, 3, 4, 6, 8, 10, 12, 14, 16};
struct MfDesign {
  struct S { double g = 1, k = 1, m0 = 0, m1 = 0, m2 = 1; bool one = false; };
  S s[20]; int n = 0, stages = 0, key = -1; bool formant = false; double w[3] = {1, .7, .45};
  void add(double f, double sr, double k, double m0, double m1, double m2, bool one = false) { if (n >= 20) return; S& a = s[n++]; a.g = std::tan(kPi * std::clamp(f, 10.0, sr * .47) / sr); a.k = k; a.m0 = m0; a.m1 = m1; a.m2 = m2; a.one = one; }
  void chain(bool hp, double f, int N, double sr) {   // Butterworth of any order
    if (N & 1) { add(f, sr, 0, hp ? 1 : 0, 0, hp ? -1 : 1, true); for (int i = 1; i <= (N - 1) / 2; i++) { const double k = 2 * std::cos(kPi * i / N); hp ? add(f, sr, k, 1, -k, -1) : add(f, sr, k, 0, 0, 1); } }
    else for (int i = 0; i < N / 2; i++) { const double k = 2 * std::cos(kPi * (2 * i + 1) / (2 * N)); hp ? add(f, sr, k, 1, -k, -1) : add(f, sr, k, 0, 0, 1); }
  }
  void bell(double f, double sr, double db, double q) { const double A = std::pow(10.0, db / 40), k = 1 / (q * A); add(f, sr, k, 1, k * (A * A - 1), 0); }
  void make(int mode, double cut, int slope, double res, double width, double vowel, double sr) {
    static const double F[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {270, 2140, 2950}, {450, 830, 2830}, {325, 700, 2530}};
    n = 0; formant = mode == 4; const int N = kSlopePoles[std::clamp(slope, 0, kNumSlopes - 1)]; key = mode * 100 + slope;
    if (mode == 0 || mode == 1) { chain(mode == 1, cut, N, sr); bell(cut, sr, res * 18, 1.2 + res * 3); }
    else if (mode == 2) { const double r = std::pow(2.0, width / 2); chain(true, cut / r, N, sr); chain(false, cut * r, N, sr); bell(cut, sr, res * 18, 1.2 + res * 3); }
    else if (mode == 3) { stages = std::max(1, N / 2); const double q = 1 / (2 * std::sinh(std::log(2.0) / 2 * width)), k = 1 / q; for (int i = 0; i < stages; i++) add(cut * std::pow(2.0, stages > 1 ? ((double)i / (stages - 1) - .5) * width * .5 : 0), sr, k, 1, -k, 0); bell(cut * std::pow(2.0, width), sr, res * 9, 2); bell(cut * std::pow(2.0, -width), sr, res * 9, 2); }
    else { stages = std::clamp(N / 2, 1, 4); const int a = std::clamp((int)vowel, 0, 3); const double t = std::clamp(vowel - a, 0.0, 1.0), q = 3 + res * 14, k = 1 / q; for (int j = 0; j < 3; j++) { const double f = F[a][j] * std::pow(F[a + 1][j] / F[a][j], t); for (int i = 0; i < stages; i++) add(f, sr, k, 0, k, 0); } }
  }
  static void resp(const S& a, double x, double& re, double& im) {   // x = tan(w/2)/g
    if (a.one) { const double d = 1 + x * x, lr = 1 / d, li = -x / d; re = a.m0 + a.m2 * lr; im = a.m2 * li; return; }
    const double dr = 1 - x * x, di = a.k * x, d = dr * dr + di * di + 1e-300, nr = a.m2, ni = a.m1 * x; re = a.m0 + (nr * dr + ni * di) / d; im = (ni * dr - nr * di) / d;
  }
  double db(double f, double sr) const {
    const double t = std::tan(kPi * std::min(f, sr * .49) / sr); double sr_ = 0, si = 0, pr = 1, pi = 0;
    for (int i = 0; i < n; i++) { double a, b; resp(s[i], t / s[i].g, a, b); const double r = pr * a - pi * b; pi = pr * b + pi * a; pr = r; if (formant && (i + 1) % stages == 0) { sr_ += pr * w[i / stages] * 1.6; si += pi * w[i / stages] * 1.6; pr = 1; pi = 0; } }
    if (formant) { pr = sr_; pi = si; } return 10 * std::log10(pr * pr + pi * pi + 1e-20);
  }
};
struct FxMFiltI : FxInst {
  struct Core {
    MfDesign d; double c[20][6] = {}, st[20][6] = {}, z[20][2][2] = {}; bool fresh = true;
    static void coef(const MfDesign::S& s, double* o) { if (s.one) { o[0] = s.g / (1 + s.g); o[1] = o[2] = 0; } else { o[0] = 1 / (1 + s.g * (s.g + s.k)); o[1] = s.g * o[0]; o[2] = s.g * o[1]; } o[3] = s.m0; o[4] = s.m1; o[5] = s.m2; }
    void aim(int n) { for (int i = 0; i < d.n; i++) { double t[6]; coef(d.s[i], t); for (int j = 0; j < 6; j++) { if (fresh) c[i][j] = t[j]; st[i][j] = (t[j] - c[i][j]) / n; } } fresh = false; }
    double sec(int i, int ch, double x) { const double* a = c[i]; double* q = z[i][ch]; if (d.s[i].one) { const double v = (x - q[0]) * a[0], lp = v + q[0]; q[0] = lp + v; return a[3] * x + a[5] * lp; } const double v3 = x - q[1], v1 = a[0] * q[0] + a[1] * v3, v2 = q[1] + a[1] * q[0] + a[2] * v3; q[0] = 2 * v1 - q[0]; q[1] = 2 * v2 - q[1]; return a[3] * x + a[4] * v1 + a[5] * v2; }
    void step() { for (int i = 0; i < d.n; i++) for (int j = 0; j < 6; j++) c[i][j] += st[i][j]; }
    double run(int ch, double x) { if (! d.formant) { for (int i = 0; i < d.n; i++) x = sec(i, ch, x); return x; } double o = 0; for (int f = 0; f < 3; f++) { double y = x; for (int i = 0; i < d.stages; i++) y = sec(f * d.stages + i, ch, y); o += y * d.w[f] * 1.6; } return o; }
  };
  Core a[2]; int cur = 0; double fade = 1, dg = 1, db_ = 0; ShTab::St sh[2]; bool first = true;
  void reset() override { for (auto& q : a) { std::memset(q.z, 0, sizeof q.z); q.fresh = true; } }
  void proc(float* L, float* R, int n, const FxPar& P, const FxNode&, int) override {
    namespace q = fxp::mfilt; const double sr = E->sr; MfDesign d; d.make(P.ix(q::p_mode), P(q::p_cut), P.ix(q::p_slope), P(q::p_res), P(q::p_width), P(q::p_vowel), sr);
    if (first) { a[0].d = d; first = false; } else if (d.key != a[cur].d.key && fade >= 1) { cur ^= 1; a[cur] = Core(); fade = 0; }
    if (d.key == a[cur].d.key || a[cur].fresh) a[cur].d = d;
    a[cur].aim(n); const bool two = fade < 1; Core& o = a[cur ^ 1]; if (two) std::memset(o.st, 0, sizeof o.st);
    const double tg = dbv(P(q::p_drive)), tb = std::min(1.0, P(q::p_drive) / 3), sg = (tg - dg) / n, sb = (tb - db_) / n; const bool dr = tb > 0 || db_ > 0; const ShTab& T = tanhTab();
    for (int i = 0; i < n; i++) {
      a[cur].step(); double x[2] = {L[i], R[i]}; if (dr) { dg += sg; db_ += sb; for (int c = 0; c < 2; c++) x[c] += (T.p(sh[c], x[c] * dg) / std::sqrt(dg) - x[c]) * db_; }
      if (two) fade = std::min(1.0, fade + 1 / (.012 * sr));
      for (int c = 0; c < 2; c++) { double y = a[cur].run(c, x[c]); if (two) y = o.run(c, x[c]) * (1 - fade) + y * fade; (c ? R : L)[i] = (float)y; }
    }
    dg = tg; db_ = tb;
  }
};
} // namespace whisker
