// Layer effects, shared reverb, EQ and limiter.
#pragma once
#include "params.h"
namespace purr
{
struct DL { float* b = nullptr; int mask = 0, w = 0; void init (float* m, int n) { b = m; mask = n - 1; w = 0; memset (m, 0, sizeof (float) * (usize) n); } void put (float x) { w = (w + 1) & mask; b[w] = x; } float at (int d) const { return b[(w - d) & mask]; } float rd (float d) const { const int i = (int) d; const float f = d - (float) i; const float a = at (i - 1 < 0 ? 0 : i - 1), x = at (i), y = at (i + 1), z = at (i + 2); const float c1 = .5f * (y - a), c2 = a - 2.5f * x + 2 * y - .5f * z, c3 = .5f * (z - a) + 1.5f * (x - y); return ((c3 * f + c2) * f + c1) * f + x; } };
struct OP { float z = 0; float lp (float x, float a) { z += a * (x - z); return z; } };
inline float opA (float hz, float sr) { return 1 - ex (-6.2831853f * mn (hz, sr * .45f) / sr); }
struct BQ { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] {}; float p (float x, int c) { const float y = b0 * x + z[c][0]; z[c][0] = b1 * x - a1 * y + z[c][1]; z[c][1] = b2 * x - a2 * y; return y; }
    void set (int t, float hz, float q, float db, float sr) { const float w = mn (hz, sr * .45f) / sr, c = cs (w), s = sn (w), al = s / (2 * q), A = db2g (db * .5f); float a0;
        if (t == 0) { b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A; }
        else { const float r = 2 * sq (A) * al, m = t == 1 ? 1.f : -1.f; b0 = A * ((A + 1) - m * (A - 1) * c + r); b1 = m * 2 * A * ((A - 1) - m * (A + 1) * c); b2 = A * ((A + 1) - m * (A - 1) * c - r); a0 = (A + 1) + m * (A - 1) * c + r; a1 = -m * 2 * ((A - 1) + m * (A + 1) * c); a2 = (A + 1) + m * (A - 1) * c - r; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0; }
    float mag (float hz, float sr) const { const float w = hz / sr, c = cs (w), s = sn (w), c2 = cs (2 * w), s2 = sn (2 * w); const float nr = b0 + b1 * c + b2 * c2, ni = b1 * s + b2 * s2, dr = 1 + a1 * c + a2 * c2, di = a1 * s + a2 * s2; return sq ((nr * nr + ni * ni) / (dr * dr + di * di)); } };
struct Sm { float v = 0; bool f = true; float go (float t, float a) { if (f) { v = t; f = false; } v += a * (t - v); return v; } };

struct LayerFx
{
    enum { DN = 1 << 17, CN = 1 << 13 };
    float dm[2][DN], cm[2][CN]; DL d[2], c[2]; OP t1[2], t2[2], ta[2], tb_[2]; float twob = 0, lph = 0, rph = 0, cr[2] {}, crp = 0, env = 0, ap[2][8] {}, fbk[2] {}, sr = 48000, wahz[2][2] {}, rv = 0, prevX[2] {}; Sm sA, sC, sM, mR, mD, mF, mM, dT, dF, dC, dM; int lastPre = 0, lastMod = 0, lastDly = 0; float fade[3] { 1, 1, 1 }; bool idle = true; int quiet = 0;
    void init (float s) { sr = s; for (int i = 0; i < 2; ++i) { d[i].init (dm[i], DN); c[i].init (cm[i], CN); } }
    // L, R: n samples in place
    void run (float* L, float* R, int n, const float* P, float bpm)
    {
        const float a = 1 - ex (-1.f / (.012f * sr)); const int pt = P[P_PRET] > 7.5f ? 0 : rnd (P[P_PRET]), mt = rnd (P[P_MODT]), dt = rnd (P[P_DT]);
        float in = 0; for (int i = 0; i < n; ++i) in = mx (in, mx (fab (L[i]), fab (R[i]))); if (in > 1e-6f) quiet = 0; else if (quiet < (int) (sr * 12)) quiet += n; if (quiet >= (int) (sr * 12)) return;
        if (pt != lastPre) { lastPre = pt; fade[0] = 0; } if (mt != lastMod) { lastMod = mt; fade[1] = 0; } if (dt != lastDly) { lastDly = dt; fade[2] = 0; }
        const float tm = P[P_DSYNC] > .5f ? DIVB[divIdx (P[P_DTIME])] * 60 / bpm : .01f * ex2 (P[P_DTIME] * 7.644f); const float tgt = mn (tm * sr, (float) DN - 8), slow = 1 - ex (-1.f / (.12f * sr));
        const float rate = .03f * ex2 (P[P_MODR] * 8.f);
        for (int i = 0; i < n; ++i)
        {
            float x[2] = { L[i], R[i] };
            if (pt)
            {
                fade[0] = mn (1, fade[0] + a * .2f); const float am = sA.go (P[P_PREA], a), tc = sC.go (P[P_PREC], a), mi = sM.go (P[P_PREM], a) * fade[0]; const float la = pt == 5 || pt == 6 ? 1.f : opA (300 * ex2 (tc * 6), sr);
                if (pt == 5) { rph = fr (rph + 20 * ex2 (tc * 7.6f) / sr); } else if (pt == 6) rph = fr (rph + .5f * ex2 (tc * 5) / sr); if (pt == 7) { const float e = mx (fab (x[0]), fab (x[1])); env += (e > env ? .02f : .0004f) * (e - env); }
                crp += 1; const float hold = 1 + am * am * 40; const bool tk = crp >= hold; if (tk) crp -= hold;
                for (int k = 0; k < 2; ++k)
                {
                    const float dry = x[k]; float y = dry; const float g = 1 + am * am * 30, mk = 1 / sq (1 + am * am * 8);
                    auto mid = [&] (auto f) { const float h = (dry + prevX[k]) * .5f; return .5f * (f (dry) + f (h)); };   // light 2x smoothing of the curve
                    if (pt == 1) y = mid ([&] (float v) { return th (v * g + .15f * am) - th (.15f * am); }) * mk * 1.3f; else if (pt == 2) y = mid ([&] (float v) { return shapef2 (v * g * 3); }) * mk; else if (pt == 3) y = mid ([&] (float v) { return sn (v * g * .25f); }) * mk * 1.4f;
                    else if (pt == 4) { if (tk) cr[k] = dry; const float q = ex2 (16 - am * 12); y = flo (cr[k] * q + .5f) / q; } else if (pt == 5) y = lerp (dry, dry * sn (rph) * 1.4f, am); else if (pt == 6) y = dry * (1 - am * (.5f + .5f * sn (rph + (k ? .25f : 0)))); else if (pt == 7) { const float t = .5f - am * .45f; y = dry * (env > t ? pw (env / t, -(.4f + am * .5f)) : 1) * (1 + am * 1.8f); }
                    prevX[k] = dry; if (la < 1) y = t1[k].lp (y, la); x[k] = lerp (dry, y, mi);
                }
            }
            if (mt)
            {
                fade[1] = mn (1, fade[1] + a * .2f); lph = fr (lph + rate / sr); const float de = mD.go (P[P_MODD], a), fb = mF.go (P[P_MODF], a) * .92f, mi = mM.go (P[P_MODM], a) * fade[1]; const float ms = sr * .001f; float w[2];
                if (mt <= 3)
                {
                    c[0].put (x[0] + fbk[0] * (mt == 3 ? fb : fb * .5f)); c[1].put (x[1] + fbk[1] * (mt == 3 ? fb : fb * .5f));
                    if (mt == 1) for (int k = 0; k < 2; ++k) w[k] = .7f * (c[k].rd (ms * (9 + 6 * de * sn (lph + k * .25f))) + c[k].rd (ms * (14 + 6 * de * sn (lph * 1.f + .5f + k * .25f))));
                    else if (mt == 2) { const float m = (c[0].rd (ms * (8 + de * (4 * sn (lph) + .6f * sn (lph * 9)))) + c[1].rd (ms * (8 + de * (4 * sn (lph) + .6f * sn (lph * 9))))) * .5f, p2 = c[0].rd (ms * (10 + de * (4 * sn (lph + .333f) + .6f * sn (lph * 9 + .333f)))), p3 = c[1].rd (ms * (12 + de * (4 * sn (lph + .667f) + .6f * sn (lph * 9 + .667f)))); w[0] = m * .7f + p2 * .8f + p3 * .15f; w[1] = m * .7f + p3 * .8f + p2 * .15f; }
                    else for (int k = 0; k < 2; ++k) { const float s = .5f + .5f * sn (lph + k * .2f); w[k] = c[k].rd (ms * (.35f + 7 * de * s * s)); }
                    fbk[0] = th (w[0]); fbk[1] = th (w[1]);
                }
                else if (mt == 4) for (int k = 0; k < 2; ++k) { const float f = 200 * ex2 ((.5f + .5f * sn (lph + k * .25f)) * 5 * de + 1), g0 = tnp (mn (f, sr * .2f) / sr * .5f), co = (g0 - 1) / (g0 + 1); float y = x[k] + fbk[k] * fb; for (int s = 0; s < 6; ++s) { const float o = co * y + ap[k][s]; ap[k][s] = y - co * o; y = o; } fbk[k] = y; w[k] = y; }
                else if (mt == 5) { const float m = (x[0] + x[1]) * .5f, lo = ta[0].lp (m, opA (800, sr)); rv = fr (rv + rate * 1.7f / sr); c[0].put (m - lo); c[1].put (lo); for (int k = 0; k < 2; ++k) { const float p = rv + k * .5f; const float h = c[0].rd (ms * (2 + .9f * de * sn (p))) * (.65f + .35f * cs (p) * de), l = c[1].rd (ms * (2 + .4f * de * sn (lph + k * .5f))) * (.8f + .2f * cs (lph + k * .5f) * de); w[k] = (h + l) * 1.25f; } }
                else for (int k = 0; k < 2; ++k) { const float f = 250 * ex2 (3.2f * (.5f + .5f * sn (lph)) * de + .6f), g = tnp (f / sr * .5f), kk = 1.1f - fb; const float h = (x[k] - (kk + g) * wahz[k][0] - wahz[k][1]) / (1 + g * (g + kk)), b = g * h + wahz[k][0], l = g * b + wahz[k][1]; wahz[k][0] = th ((g * h + b) * .5f) * 2; wahz[k][1] = g * b + l; w[k] = b * 1.3f; }
                for (int k = 0; k < 2; ++k) x[k] = mt == 4 || mt <= 3 ? x[k] * (1 - .35f * mi) + w[k] * mi * .8f : lerp (x[k], w[k], mi);
            }
            if (dt)
            {
                fade[2] = mn (1, fade[2] + a * .1f); if (dT.f) dT.v = tgt, dT.f = false; dT.v += slow * (tgt - dT.v); const float fb = dF.go (P[P_DFB], a) * .97f, mi = dM.go (P[P_DMIX], a) * fade[2], la = opA (500 * ex2 (dC.go (P[P_DTONE], a) * 5), sr), ha = opA (90, sr); float w[2];
                if (dt == 4) { const float len = mx (64, dT.v); rv = fr (rv + 1.f / len); for (int k = 0; k < 2; ++k) { float s = 0; for (int q = 0; q < 2; ++q) { const float p = fr (rv + q * .5f); s += d[k].rd (mn (p * len * 2 + 1, (float) DN - 6)) * (.5f - .5f * cs (p)); } w[k] = s; } }
                else { const float wob = dt == 3 ? (sn (twob = fr (twob + .7f / sr)) * .0004f + sn (twob * 7) * .00005f) * sr : 0; w[0] = d[0].rd (mx (2, dT.v + wob)); w[1] = d[1].rd (mx (2, dT.v * (dt == 1 ? 1.007f : 1.f) + wob)); w[1] = dt == 1 ? w[1] : w[1]; }
                float f[2]; for (int k = 0; k < 2; ++k) { f[k] = t2[k].lp (w[k], la); f[k] -= tb_[k].lp (f[k], ha); if (dt == 3) f[k] = th (f[k] * 1.3f) / 1.3f; }
                if (dt == 2) { d[0].put ((x[0] + x[1]) * .5f + f[1] * fb); d[1].put (f[0]); } else { d[0].put (x[0] + th (f[0] * fb * .5f) * 2); d[1].put (x[1] + th (f[1] * fb * .5f) * 2); }
                x[0] += w[0] * mi; x[1] += w[1] * mi;
            }
            L[i] = x[0]; R[i] = x[1];
        }
    }
    static float shapef2 (float x) { return .8f * (x > 0 ? 1 - ex (-x) : -.75f * (1 - ex (x))) ; }
};

struct Reverb
{
    enum { N = 8, SZ = 1 << 14 }; float m[N][SZ], am[2][4][2048], pm[2][1 << 15]; DL l[N], ap[2][4], pd[2]; OP sh; float ph = 0, sr = 48000, sp = 0, gm[SZ]; DL g; Sm sz, tn, mo, pre; int quiet = 1 << 28; k4::F zl[2] {}, zh[2] {};
    void init (float s) { sr = s; for (int i = 0; i < N; ++i) l[i].init (m[i], SZ); for (int k = 0; k < 2; ++k) { for (int i = 0; i < 4; ++i) ap[k][i].init (am[k][i], 2048); pd[k].init (pm[k], 1 << 15); } g.init (gm, SZ); }
    void run (const float* iL, const float* iR, float* oL, float* oR, int n, const float* G)
    {
        float in = 0; for (int i = 0; i < n; ++i) in = mx (in, mx (fab (iL[i]), fab (iR[i]))); if (in > 1e-7f) quiet = 0; if (quiet > (int) (sr * 12)) { for (int i = 0; i < n; ++i) oL[i] = oR[i] = 0; return; } float pk = 0;   // asleep until something is sent here
        const int ty = rnd (G[G_REVT]); static const float base[4] = { 1.f, .62f, .34f, 1.12f }, len[N] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f }; static const float al[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
        const float r = sr / 1000 * base[ty], rt = (ty == 2 ? .12f : .2f) * ex2 (G[G_REVS] * (ty == 2 ? 4.f : 6.64f)), a = opA (900 * ex2 (G[G_REVD] * 4.2f), sr), ha = opA (ty == 2 ? 180.f : 120.f, sr), k1 = 1 - ex (-1.f / (.05f * sr)); k4::F gv[2], ln[2]; for (int i = 0; i < N; ++i) { ln[i / 4][i & 3] = len[i]; gv[i / 4][i & 3] = db2g (-60 * len[i] * base[ty] * .001f / rt); }
        for (int i = 0; i < n; ++i)
        {
            const float pdl = pre.go (G[G_REVP] * sr + 1, k1 * .3f), md = mo.go (G[G_REVMOD], k1); pd[0].put (iL[i]); pd[1].put (iR[i]); float x[2] = { pd[0].rd (pdl), pd[1].rd (pdl) };
            const float df = ty == 1 ? .7f : .62f; for (int k = 0; k < 2; ++k) for (int j = 0; j < 4; ++j) { const float d = ap[k][j].at (imn (2040, (int) (al[j] * sr / 1000 * (k ? 1.07f : 1) * (ty == 2 ? .6f : 1)))); const float v = x[k] - d * df; ap[k][j].put (v); x[k] = v * df + d; }
            ph = fr (ph + .37f / sr); float s = 0, v[N]; const float mm = md * sr * .0006f;
            for (int q = 0; q < 2; ++q)
            {   // four lines at a time
                const int j = q * 4; static const k4::F mu[2] = { { 1, 2, 3, 1 }, { 2, 3, 1, 2 } }, of[2] = { { 0, .13f, .26f, .39f }, { .52f, .65f, .78f, .91f } }; const k4::F d = k4::mn (ln[q] * r + mm * k4::sn (ph * mu[q] + of[q]), SZ - 8.f); const k4::I di = k4::toI (d); const k4::F f = d - k4::toF (di); k4::F y[4];
                for (int e = 0; e < 4; ++e) { const DL& D = l[j + e]; const int p = D.w - di[e]; for (int z = 0; z < 4; ++z) y[z][e] = D.b[(p + 1 - z) & D.mask]; }
                const k4::F x = k4::rd4 (y, f); zl[q] += a * (x - zl[q]); zh[q] += ha * (zl[q] - zh[q]); const k4::F o = (zl[q] - zh[q]) * gv[q]; for (int e = 0; e < 4; ++e) { v[j + e] = o[e]; s += o[e]; }
            }
            s *= .25f;
            float add = 0; if (ty == 3) { g.put (s * 2); const float L = sr * .06f; sp = fr (sp + 1.f / L); for (int q = 0; q < 2; ++q) { const float p = fr (sp + q * .5f); add += g.rd ((1 - p) * L + 4) * (.5f - .5f * cs (p)); } add = th (add * .3f); }
            for (int j = 0; j < N; ++j) l[j].put (v[j] - s + ((j & 1) ? x[1] : x[0]) * .35f + add * .5f);
            oL[i] = (v[0] - v[2] + v[4] - v[6]) * .9f; oR[i] = (v[1] - v[3] + v[5] - v[7]) * .9f; for (int j = 0; j < N; ++j) pk = mx (pk, fab (v[j]));
        }
        if (in <= 1e-7f && pk < 1e-7f) quiet += n; else quiet = 0;
    }
};
struct Limiter
{   // 1.5 ms look-ahead, smooth gain, ceiling -0.3 dB
    enum { M = 512 }; float b[2][M] {}, hold[M] {}; int w = 0, la = 72; float gn = 1, z = 1, rel = 0, gr = 0; int dq[M], dh = 0, dt = 0, now = 0; void init (float sr) { la = imn (M - 1, (int) (sr * .0015f)); rel = 1 - ex (-1.f / (.09f * sr)); for (float& h : hold) h = 1; gn = z = 1; w = dh = dt = now = 0; }
    float s = 0; void run (float& l, float& r) { const float p = mx (fab (l), fab (r)), t = p > .92f ? .92f / p : 1.f; b[0][w] = l; b[1][w] = r; hold[w] = t; while (dt != dh && hold[dq[(dt - 1) & (M - 1)] & (M - 1)] >= t) --dt; dq[dt++ & (M - 1)] = now; while (now - dq[dh & (M - 1)] > la) ++dh; if (dh >= M) { dh -= M; dt -= M; } const float m = hold[dq[dh & (M - 1)] & (M - 1)]; if (++now >= 1 << 30) { for (int i = dh; i != dt; ++i) dq[i & (M - 1)] -= 1 << 29; now -= 1 << 29; } gn = m < gn ? m : gn + rel * (m - gn); z += (3.5f / (float) la) * (gn - z); const int q = (w - la) & (M - 1); l = lim (b[0][q] * z); r = lim (b[1][q] * z); w = (w + 1) & (M - 1); gr = z; }
    static float lim (float x) { const float a = fab (x); if (a < .9f) return x; const float y = .9f + .066f * th ((a - .9f) / .066f); return x < 0 ? -y : y; }
};
}
