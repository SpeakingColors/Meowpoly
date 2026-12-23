// Master section: eight band EQ (dynamic, with saturation per band) and a four band saturator. The maths comes from our Pawphet-800 plugin.
#pragma once
#include "params.h"
#include <algorithm>
#include <cmath>
namespace purr
{
namespace fxd
{
constexpr double PI_ = 3.14159265358979323846;
inline double sstep (double t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
// ---------- EQ ----------
struct BQ { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
enum class RT { hp, lp, nt, bp, pk, ls, hs };
inline BQ rbj (RT type, double f, double q, double g, double sr)
{
    const double w = 2 * PI_ * std::min (f, 0.45 * sr) / sr, c = std::cos (w), s = std::sin (w); double b0, b1, b2, a0, a1, a2;
    if (type == RT::hp) { const double al = s / (2 * q); b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; }
    else if (type == RT::lp) { const double al = s / (2 * q); b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; }
    else if (type == RT::nt) { const double al = s / (2 * q); b0 = 1; b1 = -2 * c; b2 = 1; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; }
    else if (type == RT::bp) { const double al = s / (2 * q); b0 = al; b1 = 0; b2 = -al; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; }
    else if (type == RT::pk) { const double A = std::pow (10.0, g / 40), al = s / (2 * q); b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A; }
    else
    {
        const double A = std::pow (10.0, g / 40), al = s / 2 * std::sqrt (2.0), t = 2 * std::sqrt (A) * al;
        if (type == RT::ls) { b0 = A * ((A + 1) - (A - 1) * c + t); b1 = 2 * A * ((A - 1) - (A + 1) * c); b2 = A * ((A + 1) - (A - 1) * c - t); a0 = (A + 1) + (A - 1) * c + t; a1 = -2 * ((A - 1) + (A + 1) * c); a2 = (A + 1) + (A - 1) * c - t; }
        else { b0 = A * ((A + 1) + (A - 1) * c + t); b1 = -2 * A * ((A - 1) + (A + 1) * c); b2 = A * ((A + 1) + (A - 1) * c - t); a0 = (A + 1) - (A - 1) * c + t; a1 = 2 * ((A - 1) - (A + 1) * c); a2 = (A + 1) - (A - 1) * c - t; }
    }
    return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
}
// one band: up to 8 sections. type 0 peak, 1 low shelf, 2 high shelf, 3 HPF, 4 LPF, 5 notch, 6 formant
// high and low pass of any order: Butterworth sections, the width knob works on the sharpest one
inline int eqCut (RT ty, double f, double q, int N, double sr, BQ* out)
{
    if (N == 2) { out[0] = rbj (ty, f, q, 0, sr); return 1; } int n = 0;
    if (N & 1) { const double k = std::tan (PI_ * std::min (f, .45 * sr) / sr), a0 = 1 + k; BQ& b = out[n++]; if (ty == RT::hp) { b.b0 = 1 / a0; b.b1 = -1 / a0; } else b.b0 = b.b1 = k / a0; b.b2 = 0; b.a1 = (k - 1) / a0; b.a2 = 0; }
    for (int i = N & 1; i < (N + 1) / 2; ++i) { const double c = N & 1 ? std::cos (PI_ * i / N) : std::cos (PI_ * (2 * i + 1) / (2 * N)); double k = 1 / (2 * c); if (i == (N + 1) / 2 - 1) k *= q; out[n++] = rbj (ty, f, k, 0, sr); }
    return n;
}
inline int eqCoefs (int type, double f, double q, double g, double sr, BQ* out, int poles = 2)
{
    q = std::max (0.2, q);
    switch (type)
    {
        case 1: out[0] = rbj (RT::ls, f, 1, g, sr); return 1;
        case 2: out[0] = rbj (RT::hs, f, 1, g, sr); return 1;
        case 3: return eqCut (RT::hp, f, q, poles, sr, out);
        case 4: return eqCut (RT::lp, f, q, poles, sr, out);
        case 5: out[0] = rbj (RT::nt, f, q, 0, sr); return 1;
        case 6: out[0] = rbj (RT::pk, f, q, g, sr); out[1] = rbj (RT::pk, std::min (f * 2.3, 0.45 * sr), q * 1.4, g * 0.6, sr); return 2;
        default: out[0] = rbj (RT::pk, f, q, g, sr); return 1;
    }
}
inline double eqSecDb (const BQ* secs, int n, double f, double sr)
{
    const double w = 2 * PI_ * f / sr, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w); double db = 0;
    for (int i = 0; i < n; ++i)
    {
        const BQ& k = secs[i];
        const double nr = k.b0 + k.b1 * c1 + k.b2 * c2, ni = -(k.b1 * s1 + k.b2 * s2), dr = 1 + k.a1 * c1 + k.a2 * c2, di = -(k.a1 * s1 + k.a2 * s2);
        db += 10 * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di) + 1e-30);
    }
    return db;
}
inline double bqz (const BQ& k, double x, double* Z) { const double y = k.b0 * x + Z[0]; Z[0] = k.b1 * x - k.a1 * y + Z[1]; Z[1] = k.b2 * x - k.a2 * y; return y; }
inline double lnc (double x) { const double a = std::fabs (x); return a + std::log1p (std::exp (-2 * a)) - 0.6931471805599453; }
// band saturators (function and antiderivative) for ADAA: 1 warm, 2 tube, 3 transistor, 4 distortion, 5 saturation, 6 fat cat
inline double satF (int t, double x)
{
    switch (t)
    {
        case 1: return std::tanh (0.7 * x) / 0.7;
        case 2: return std::tanh (x + 0.3) - std::tanh (0.3);
        case 3: return x / (1 + std::fabs (x));
        case 4: return x > 1 ? 1 : x < -1 ? -1 : x;
        case 5: { const double a = std::fabs (x); return a >= 1 ? (x > 0 ? 1 : -1) : 1.5 * x - 0.5 * x * x * x; }
        default: { const double t2 = std::tanh (x); return t2 + 0.18 * t2 * t2; }
    }
}
inline double satA (int t, double x)
{
    switch (t)
    {
        case 1: return lnc (0.7 * x) / 0.49;
        case 2: return lnc (x + 0.3) - std::tanh (0.3) * x;
        case 3: return std::fabs (x) - std::log1p (std::fabs (x));
        case 4: { const double a = std::fabs (x); return a <= 1 ? 0.5 * x * x : a - 0.5; }
        case 5: { const double a = std::fabs (x); return a <= 1 ? 0.75 * x * x - 0.125 * x * x * x * x : a - 0.375; }
        default: return lnc (x) + 0.18 * (x - std::tanh (x));
    }
}
// Linkwitz-Riley 4th order section pair
struct LR { double b0, b1, b2, a1, a2; double z[4][2] {}; };
inline LR mkLR (double f, double sr, bool high)
{
    const double w = 2 * PI_ * f / sr, c = std::cos (w), s = std::sin (w), a = s / std::sqrt (2.0), a0 = 1 + a;
    LR r {};
    if (high) { r.b0 = (1 + c) / 2 / a0; r.b1 = -(1 + c) / a0; r.b2 = (1 + c) / 2 / a0; }
    else      { r.b0 = (1 - c) / 2 / a0; r.b1 = (1 - c) / a0;  r.b2 = (1 - c) / 2 / a0; }
    r.a1 = -2 * c / a0; r.a2 = (1 - a) / a0; return r;
}
inline double bq (LR& f, double x, int ch, int st) { double* z = f.z[ch * 2 + st]; const double y = f.b0 * x + z[0]; z[0] = f.b1 * x - f.a1 * y + z[1]; z[1] = f.b2 * x - f.a2 * y; return y; }
struct LRP { LR f1, f2; };
inline LRP mkP (double f, double sr, bool h) { return { mkLR (f, sr, h), mkLR (f, sr, h) }; }
inline double lr4 (LRP& p, double x, int c) { return bq (p.f1, bq (p.f2, x, c, 1), c, 0); }
}
// one band as the window and the engine both see it: x points at the ten values of a band
inline int eqBand (const float* x, double sr, double gain, fxd::BQ* out) { return fxd::eqCoefs (rnd (x[Q_TY]), std::min ((double) nhz (x[Q_F]), .45 * sr), x[Q_Q], gain, sr, out, whisker::kSlopePoles[icl (rnd (x[Q_SL]), 0, whisker::kNumSlopes - 1)]); }
inline bool eqDynOk (const float* x) { const int t = rnd (x[Q_TY]); return x[Q_DY] > .5f && (t <= 2 || t == 6); }

struct MasterEq
{
    struct Band { double z[8][2][2] {}, dz[2][2] {}, sz[2][2] {}, xp[2] {}, dc[2] {}, pi[2] {}, po[2] {}, mg[2] { 1, 1 }, env = 0, kd = 0; fxd::BQ sec[8], det, bps, cur[9], stp[9]; int n = 0, cn = -1; float last[5] { -1, -1, -1, -1, -1 }; double fade = 0; } b[EQN]; double sr = 48000;
    void init (double s) { sr = s; for (auto& q : b) q = Band(); }
    void run (float* L, float* R, int n, const float* G, float* dyn)
    {
        using namespace fxd; const double aA = 1 - std::exp (-1 / (.004 * sr)), aR = 1 - std::exp (-1 / (.06 * sr)), dcK = 1 - std::exp (-6.2831853 * 15 / sr), pk = 1 - std::exp (-1 / (.25 * sr)), gk = 1 - std::exp (-1 / (.1 * sr)), fs = 1 / (.008 * sr);
        for (int k = 0; k < EQN; ++k)
        {
            const float* x = G + G_EQ + k * QN_; Band& q = b[k]; const int ty = rnd (x[Q_TY]); const bool on = x[Q_ON] > .5f && G[G_EQON] > .5f, dy = eqDynOk (x); const double g = dy ? x[Q_G] + (x[Q_DG] - x[Q_G]) * q.kd : x[Q_G]; const int st = rnd (x[Q_SA]); const bool sat = st > 0 && x[Q_AM] > .001f && ty != 3 && ty != 4; const bool need = (ty >= 3 && ty <= 5) || std::fabs (g) > .01 || dy || sat;
            if ((! on || ! need) && q.fade <= 0) { dyn[k] = 0; q.kd = 0; if (q.last[0] >= 0) { const float ls = -1; q = Band(); q.last[0] = ls; } continue; }
            const bool turn = q.fade > 0 && q.last[0] >= 0 && (q.last[0] != x[Q_TY] || q.last[4] != x[Q_SL]);   // another shape: fade the old one out first
            if (turn) {} else if (q.last[0] != x[Q_TY] || q.last[1] != x[Q_F] || q.last[2] != x[Q_Q] || q.last[3] != (float) g || q.last[4] != x[Q_SL]) { q.last[4] = x[Q_SL]; q.last[0] = x[Q_TY]; q.last[1] = x[Q_F]; q.last[2] = x[Q_Q]; q.last[3] = (float) g; q.n = eqBand (x, sr, g, q.sec); const double f = std::min ((double) nhz (x[Q_F]), .45 * sr); q.det = rbj (RT::bp, f, std::max (.7f, x[Q_Q]), 0, sr); q.bps = rbj (RT::bp, f, ty == 1 || ty == 2 ? .5 : std::min (8.f, std::max (.5f, x[Q_Q])), 0, sr); }
            const double d = 1 + 8 * x[Q_AM], am = x[Q_AM], tg = on && need && ! turn ? 1 : 0;
            // the filters glide to their new shape sample by sample, so a moving band does not tick
            fxd::BQ to[9]; const int nt = q.n + 1; for (int j = 0; j < q.n; ++j) to[j] = q.sec[j]; to[q.n] = q.bps; const int bi = q.n; bool mv = false; if (q.cn != q.n || q.fade <= 0) { for (int j = 0; j < nt; ++j) q.cur[j] = to[j]; q.cn = q.n; } else for (int j = 0; j < nt; ++j) { auto& a = q.cur[j]; const auto& b_ = to[j]; auto& s = q.stp[j]; s = { (b_.b0 - a.b0) / n, (b_.b1 - a.b1) / n, (b_.b2 - a.b2) / n, (b_.a1 - a.a1) / n, (b_.a2 - a.a2) / n }; mv |= s.b0 != 0 || s.a1 != 0 || s.a2 != 0; }
            for (int i = 0; i < n; ++i)
            {
                if (mv) for (int j = 0; j < nt; ++j) { auto& a = q.cur[j]; const auto& s = q.stp[j]; a.b0 += s.b0; a.b1 += s.b1; a.b2 += s.b2; a.a1 += s.a1; a.a2 += s.a2; }
                double v[2] = { L[i], R[i] }; const double in[2] = { v[0], v[1] }; q.fade += q.fade < tg ? fs : q.fade > tg ? -fs : 0; q.fade = q.fade < 0 ? 0 : q.fade > 1 ? 1 : q.fade;
                if (dy) { const double e = std::max (std::fabs (bqz (q.det, v[0], q.dz[0])), std::fabs (bqz (q.det, v[1], q.dz[1]))); q.env += (e - q.env) * (e > q.env ? aA : aR); }
                for (int c = 0; c < 2; ++c)
                {
                    for (int s = 0; s < q.n; ++s) v[c] = bqz (q.cur[s], v[c], q.z[s][c]);
                    if (sat)
                    {
                        const double bp = bqz (q.cur[bi], v[c], q.sz[c]), u = bp * d, xp = q.xp[c], dx = u - xp; q.xp[c] = u; const double y = std::fabs (dx) > 1e-5 ? (satA (st, u) - satA (st, xp)) / dx : satF (st, .5 * (u + xp)), ys = y / d;
                        q.pi[c] += pk * (bp * bp - q.pi[c]); q.po[c] += pk * (ys * ys - q.po[c]); const double gt = q.po[c] > 1e-12 ? std::min (4.0, std::max (.5, std::sqrt (q.pi[c] / q.po[c]))) : 1; q.mg[c] += gk * (gt - q.mg[c]); double e = am * (q.mg[c] * ys - bp); q.dc[c] += dcK * (e - q.dc[c]); v[c] += e - q.dc[c];
                    }
                    v[c] = in[c] + (v[c] - in[c]) * q.fade;
                }
                L[i] = (float) v[0]; R[i] = (float) v[1];
            }
            if (mv) for (int j = 0; j < nt; ++j) q.cur[j] = to[j];
            q.kd = dy ? sstep ((20 * std::log10 (q.env + 1e-9) - x[Q_TH]) / 6 + .5) : 0; dyn[k] = (float) q.kd;
            if (! (q.z[0][0][0] > -1e6 && q.z[0][0][0] < 1e6)) { q = Band(); }
        }
    }
};
struct BandSat
{
    fxd::LRP lo[3], hi[3], al[3], ah[3]; double sr = 48000, xp[4][2] {}, pi[4][2] {}, po[4][2] {}, mg[4][2] {}, dc[4][2] {}, fade = 0; double was[9] {}; float lx[3] { -1, -1, -1 }; float lev[4] {};
    void init (double s) { sr = s; *this = BandSat(); sr = s; for (auto& a : mg) a[0] = a[1] = 1; }
    static void keep (fxd::LRP& p, const fxd::LRP& q) { auto k = [] (fxd::LR& a, const fxd::LR& b) { a.b0 = b.b0; a.b1 = b.b1; a.b2 = b.b2; a.a1 = b.a1; a.a2 = b.a2; }; k (p.f1, q.f1); k (p.f2, q.f2); }
    void run (float* L, float* R, int n, const float* G)
    {
        using namespace fxd; const bool on = G[G_BSON] > .5f; if (! on && fade <= 0) return; float x[3] = { G[G_BSX], G[G_BSX + 1], G[G_BSX + 2] }; x[1] = mx (x[1], x[0] + 4); x[2] = mx (x[2], x[1] + 4);
        for (int i = 0; i < 3; ++i) if (x[i] != lx[i]) { lx[i] = x[i]; const double f = std::min ((double) nhz (x[i]), .45 * sr); keep (lo[i], mkP (f, sr, false)); keep (hi[i], mkP (f, sr, true)); if (i) { keep (al[i - 1], mkP (f, sr, false)); keep (ah[i - 1], mkP (f, sr, true)); } if (i == 2) { keep (al[2], mkP (f, sr, false)); keep (ah[2], mkP (f, sr, true)); } }
        const double pk = 1 - std::exp (-1 / (.25 * sr)), gk = 1 - std::exp (-1 / (.1 * sr)), dcK = 1 - std::exp (-6.2831853 * 10 / sr), fs = 1 / (.01 * sr); double d[4], lv[4]; int ty[4]; for (int b = 0; b < 4; ++b) { const double a = G[G_BSD + b]; d[b] = 1 + a * a * 24; lv[b] = db2g (G[G_BSL + b]); ty[b] = rnd (G[G_BST + b]); }
        // knobs glide sample by sample
        double now[9], add[9]; for (int j = 0; j < 9; ++j) { const double t = j < 4 ? d[j] : j < 8 ? lv[j - 4] : (double) G[G_BSM]; now[j] = fade <= 0 ? t : was[j]; add[j] = (t - now[j]) / n; was[j] = t; }
        for (int i = 0; i < n; ++i)
        {
            for (int j = 0; j < 9; ++j) now[j] += add[j]; const double mix = now[8]; for (int j = 0; j < 4; ++j) { d[j] = now[j]; lv[j] = now[j + 4]; }
            const double in[2] = { L[i], R[i] }; double out[2]; fade += on ? fs : -fs; fade = fade < 0 ? 0 : fade > 1 ? 1 : fade;
            for (int c = 0; c < 2; ++c)
            {
                double b[4]; const double r1 = lr4 (hi[0], in[c], c), l1 = lr4 (lo[0], in[c], c), r2 = lr4 (hi[1], r1, c), l2 = lr4 (lo[1], r1, c); b[2] = lr4 (lo[2], r2, c); b[3] = lr4 (hi[2], r2, c); const double t = lr4 (al[0], l1, c) + lr4 (ah[0], l1, c); b[0] = lr4 (al[1], t, c) + lr4 (ah[1], t, c); b[1] = lr4 (al[2], l2, c) + lr4 (ah[2], l2, c); double s = 0, dry = 0;
                for (int k = 0; k < 4; ++k) { double v = b[k]; dry += v; if (ty[k]) { const double u = v * d[k], q = xp[k][c], dx = u - q; xp[k][c] = u; const double y = (std::fabs (dx) > 1e-5 ? (satA (ty[k], u) - satA (ty[k], q)) / dx : satF (ty[k], .5 * (u + q))) / d[k]; pi[k][c] += pk * (v * v - pi[k][c]); po[k][c] += pk * (y * y - po[k][c]); const double gt = po[k][c] > 1e-12 ? std::min (8.0, std::max (.5, std::sqrt (pi[k][c] / po[k][c]))) : 1; mg[k][c] += gk * (gt - mg[k][c]); v = y * mg[k][c]; dc[k][c] += dcK * (v - dc[k][c]); v -= dc[k][c]; } v *= lv[k]; lev[k] = mx (lev[k] * .9998f, (float) std::fabs (v)); s += v; }
                { const double wet = dry + (s - dry) * mix; out[c] = in[c] + (wet - in[c]) * fade; } if (! (out[c] > -50 && out[c] < 50)) { out[c] = 0; init (sr); }
            }
            L[i] = (float) out[0]; R[i] = (float) out[1];
        }
    }
};
}
