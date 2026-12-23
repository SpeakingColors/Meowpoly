// Wavetables are computed from formulas at start-up: 24 tables, 16 frames, one version per octave so nothing aliases.
#pragma once
#include "params.h"
namespace purr
{
enum { BLK_ = 16 };   // samples per control step
struct Waves
{
    enum { NTAB = 24, NFR = 16, NMIP = 9, SZ0 = 4096 };
    static constexpr int size (int m) { return m < 5 ? SZ0 >> m : m == 5 ? 128 : 64; }
    static constexpr int harm (int m) { return 256 >> m; }
    int off[NMIP + 1]; float* data = nullptr; bool ok = false;
    static float store[NTAB * NFR * (4096 + 2048 + 1024 + 512 + 256 + 128 + 64 * 3)];
    static float vow (float f, float t)
    {   // smooth path through five open vowels, formants in Hz for a 110 Hz base
        static const float F[5][3] = { { 710, 1150, 2500 }, { 420, 1950, 2600 }, { 300, 2250, 3000 }, { 430, 850, 2400 }, { 320, 760, 2250 } };
        t = cl (t, 0, 0.9999f) * 4; const int i = (int) t; const float x = t - (float) i; float a = 0.02f; const float bw[3] = { 90, 120, 180 }, g[3] = { 1, 0.6f, 0.35f };
        for (int k = 0; k < 3; ++k) { const float c = lerp (F[i][k], F[i + 1][k], x), d = (f - c) / bw[k]; a += g[k] / (1 + d * d); } return a;
    }
    static void spec (int tb, float t, int n, float& a, float& p)
    {
        const float h = (float) n, saw = 1 / h, odd = n & 1 ? 1.f : 0.f; a = 0; p = 0;
        auto bell = [] (float x, float c, float w) { const float d = (x - c) / w; return ex (-d * d); };
        auto lp = [] (float x, float c) { return 1 / (1 + (x / c) * (x / c) * (x / c) * (x / c)); };
        switch (tb)
        {
            case 0: { const float sine = n == 1, tri = odd / (h * h) * (((n >> 1) & 1) ? -1.f : 1.f), sqr = odd / h; if (t < .33f) a = lerp (sine, tri, t * 3); else if (t < .66f) a = lerp (tri, saw, (t - .33f) * 3); else a = lerp (saw, sqr * 1.2f, (t - .66f) * 2.94f); break; }
            case 1: a = saw * sn (h * lerp (.25f, .02f, t)) * 1.4f; p = .25f; break;
            case 2: a = saw * vow (h * 110, t) * 3; p = hash01 ((u32) n * 7) * .3f; break;
            case 3: { const float c[6] = { 1, 3, 4, 7, 9, 13 }; for (int k = 0; k < 6; ++k) if ((float) n == flo (c[k] * (1 + t * (float) k * .35f) + .5f)) a += 1 / (1 + (float) k * .7f * (1.2f - t)); break; }
            case 4: { const int d[9] = { 1, 2, 3, 4, 6, 8, 10, 12, 16 }; for (int k = 0; k < 9; ++k) if (n == d[k]) a = mx (0, 1 - fab (t * 9 - (float) k) * .22f) * .8f + .08f; break; }
            case 5: a = saw * (odd * (1 - t) + (1 - odd) * t * 1.2f + (n == 1 ? .4f : 0)); break;
            case 6: { const float c = .5f + .5f * cs (h * (.03f + t * .22f)); a = saw * c * c; break; }
            case 7: { const float r = 1 + t * 7; const float x = h - r * flo (h / r + .5f); a = 1 / (1 + fab (h - r * 1.5f) * .5f) * (.35f + ex (-x * x * 2)); p = fr (h * r * .13f); break; }
            case 8: a = saw * lp (h, 1.5f + t * t * 60) * (1 + 1.6f * bell (h, 2 + t * 14, 3)); break;
            case 9: a = odd * pw (h, -1.2f) * (1 + 3 * bell (h, 3 + t * 16, 2.5f)) + (1 - odd) * saw * .12f * t; break;
            case 10: a = hash01 ((u32) n * 131 + (u32) (t * 15) * 977) * pw (h, -.7f) * (n < 48); p = hash01 ((u32) n * 57 + (u32) (t * 15) * 31); break;
            case 11: { const float x = h * h * .021f * (1 + t); a = (n > 1 ? .7f : 1.f) * pw (h, -.55f) * (cs (x) > .55f - t * .3f) * lp (h, 40); p = fr (x); break; }
            case 12: { for (int k = 0, o = 1; k < 8; ++k, o *= 2) if (n == o) a = bell ((float) k, t * 6, 1.7f); break; }
            case 13: { for (int k = 0; k < 6; ++k) { const int o = 2 << k, q = 3 << k; if (n == o) a = bell ((float) k, t * 4, 1.6f); if (n == q) a = .8f * bell ((float) k, t * 4 + .5f, 1.6f); } if (n == 1) a = .5f; break; }
            case 14: a = saw * .15f + bell (h, 2 + t * 30, 1.6f + t * 3) + .4f * bell (h, 5 + t * 44, 3); break;
            case 15: a = saw * (.25f + 2 * bell (h, 9 + t * 9, 4) + bell (h, 24 + t * 20, 5)); break;
            case 16: a = (n == 1 ? 1.f : 0) + (n == 2 ? .35f : 0) + .5f * t * bell (h, 7, 1.2f) + .3f * t * bell (h, 14, 1.4f) + (n < 6 ? .12f / h : 0); break;
            case 17: a = saw * lp (h, 1 + t * t * 220); break;
            case 18: a = odd * saw * lp (h, 1 + t * t * 220); break;
            case 19: { const float c[7] = { 1, 5, 6, 11, 14, 19, 26 }; for (int k = 0; k < 7; ++k) if (n == (int) c[k]) a = pw (.75f, (float) k) * (.5f + .5f * cs (t * (float) (k + 1) * .5f)); break; }
            case 20: a = pw (h, -.8f) * (.3f + fab (sn (h * .07f + t * .8f))) * lp (h, 30 + t * 60); p = t * fr (h * h * .017f); break;
            case 21: a = saw * (1 + .9f * cs (h * .25f * (1 + t))) * (n == 1 ? 1.6f : 1.f); p = fr (h * h * .009f * t); break;
            case 22: a = vow (h * 110, 1 - t) * pw (h, -.45f) * .6f; p = hash01 ((u32) n * 911); break;
            default: a = bell (h, 1 + t * 60, 1 + t * 5) + .2f * saw; p = fr (h * .31f * t); break;
        }
    }
    void init()
    {
        if (ok) return; data = store; int o = 0; for (int m = 0; m < NMIP; ++m) { off[m] = o; o += size (m); } off[NMIP] = o;
        static float re[SZ0], im[SZ0], A[513], B[513];
        for (int tb = 0; tb < NTAB; ++tb) for (int f = 0; f < NFR; ++f)
        {
            float e = 0; for (int n = 1; n <= 512; ++n) { float a, p; spec (tb, (float) f / (NFR - 1), n, a, p); A[n] = a * sn (p); B[n] = a * cs (p); e += a * a; }
            const float g = .46f / sq (e * .5f + 1e-9f); float pk = 0;
            for (int m = 0; m < NMIP; ++m)
            {
                const int N = size (m), H = imn (harm (m), N / 2 - 1); memset (re, 0, sizeof (re)); memset (im, 0, sizeof (im));
                for (int n = 1; n <= H; ++n) { re[n] = A[n]; im[n] = -B[n]; }      // real part of sum gives A cos + B sin
                fft (re, im, N); float* d = at (tb, f, m); for (int i = 0; i < N; ++i) { d[i] = re[i] * g; if (m == 0) pk = mx (pk, fab (d[i])); }
            }
            if (pk > 1.6f) { const float k = 1.6f / pk; float* d = at (tb, f, 0); for (int i = 0; i < off[NMIP]; ++i) d[i] *= k; }
        }
        ok = true;
    }
    float* at (int tb, int fr_, int m) { return data + (tb * NFR + fr_) * off[NMIP] + off[m]; }
    static void fft (float* re, float* im, int n)
    {   // e^(+i), in place
        for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
        for (int len = 2; len <= n; len <<= 1)
        {
            const int h = len / 2; static float wr[4096], wi[4096]; for (int k = 0; k < h; ++k) { wr[k] = cs ((float) k / (float) len); wi[k] = sn ((float) k / (float) len); }
            for (int i = 0; i < n; i += len) for (int k = 0; k < h; ++k) { const float xr = re[i + k + h] * wr[k] - im[i + k + h] * wi[k], xi = re[i + k + h] * wi[k] + im[i + k + h] * wr[k]; re[i + k + h] = re[i + k] - xr; im[i + k + h] = im[i + k] - xi; re[i + k] += xr; im[i + k] += xi; }
        }
    }
    static inline float rd (const float* d, int mask, float x) { const int i = (int) x; const float f = x - (float) i; const float a = d[(i - 1) & mask], b = d[i & mask], c = d[(i + 1) & mask], e = d[(i + 2) & mask]; const float c1 = .5f * (c - a), c2 = a - 2.5f * b + 2 * c - .5f * e, c3 = .5f * (e - a) + 1.5f * (b - c); return ((c3 * f + c2) * f + c1) * f + b; }
    float get (int tb, float pos, float ph, int m)
    {
        const float q = cl (pos, 0, 1) * (NFR - 1); const int i = imn ((int) q, NFR - 2); const float f = q - (float) i; const int N = size (m); const float x = ph * (float) N; const float* d = at (tb, i, m);
        return lerp (rd (d, N - 1, x), rd (d + off[NMIP], N - 1, x), f);
    }
};
inline Waves& waves() { static Waves w; return w; }
#ifdef PURR_IMPL
float Waves::store[NTAB * NFR * (4096 + 2048 + 1024 + 512 + 256 + 128 + 64 * 3)];
#endif

// ---------- waves computed on the fly ----------
inline float blep (float t, float dt) { if (t < dt) { const float x = t / dt; return x + x - x * x - 1; } if (t > 1 - dt) { const float x = (t - 1) / dt; return x * x + x + x + 1; } return 0; }
inline float blamp (float t, float dt) { if (t < dt) { const float x = 1 - t / dt; return x * x * x * dt * .33333333f; } if (t > 1 - dt) { const float x = 1 - (1 - t) / dt; return x * x * x * dt * .33333333f; } return 0; }
inline float wsaw (float p, float dt) { return 2 * p - 1 - blep (p, dt); }
inline float wpul (float p, float dt, float w) { const float q = fr (p - w); return wsaw (p, dt) - wsaw (q, dt); }
inline float wtri (float p, float dt, float w) { const float v = p < w ? 2 * p / w - 1 : 1 - 2 * (p - w) / (1 - w); const float m = 2 / w + 2 / (1 - w); return v + .5f * m * (blamp (p, dt) - blamp (fr (p - w), dt)); }
inline float classic (int w, float p, float p2, const float* sw, float dt, float shp, float ton)
{
    const float pwm = .5f - .47f * shp; const float a = 1 - ton, k = 1 / mx (.5f, sq (a * a + ton * ton));
    switch (w)
    {
        case 0: { if (shp < .002f) return wsaw (p, dt); const float q = fr (p + .5f * shp); return (wsaw (p, dt) + wsaw (q, dt) * shp) / (1 + shp * .5f); }
        case 1: return wpul (p, dt, pwm) * .85f;
        case 2: return wtri (p, dt, mx (.5f - .485f * shp, 2 * dt < .4f ? 2 * dt : .4f)) * 1.2f;
        case 3: return (wsaw (p, dt) * a + wpul (p, dt, pwm) * .85f * ton) * k;
        case 4: return (wsaw (p, dt) * a + wtri (p, dt, .5f) * 1.2f * ton) * k;
        case 5: return (wpul (p, dt, pwm) * .85f * a + wtri (p, dt, .5f) * 1.2f * ton) * k;
        case 6: return (wsaw (p, dt) + wsaw (fr (p2 + shp), dt)) * .72f;
        case 7: { const float s = wsaw (p, dt), q = wsaw (fr (p2 + .5f), dt); return s * .72f - q * .72f * (1 - shp * 2); }
        case 8: { const float s = wsaw (p, dt), t = wtri (p, dt, .5f - .3f * shp); return lerp (t * 1.2f, s, .35f + .5f * ton) * 1.05f; }
        case 9: { const float s = sn (p + shp * .35f * sn (p)); return lerp (s, sn (2 * p), mx (0, ton - .5f)) * 1.1f; }
        default: { float s = wsaw (p, dt) * 1.1f; for (int i = 0; i < 6; ++i) s += wsaw (sw[i], dt) * (.25f + .6f * shp); return s * .45f; }
    }
}
// ---------- four operator FM in one oscillator ----------
struct FmAlg { u8 al; float r[4], dep[3], fb; };   // routing, ratios, strength of 2, 3 and 4, own feedback
static const FmAlg FMA[16] = {
    { 5, { 1, 1, 2, 1 }, { 1, .4f, .5f }, .1f }, { 2, { 1, 1, 1, 14 }, { .8f, 0, .35f }, .1f }, { 2, { 1, 3.5f, 1.01f, 2.76f }, { 1, 0, .8f }, 0 }, { 0, { 1, 1, 1, 1 }, { .9f, .5f, .5f }, .5f },
    { 1, { 1, 1, 3, .5f }, { .9f, .5f, .8f }, .4f }, { 2, { 1, 7, 2, 11 }, { .45f, 0, .35f }, 0 }, { 4, { 1, 2, 3, 4 }, { .2f, .2f, .2f }, .5f }, { 0, { 1, .5f, 1, 2 }, { 1.1f, .8f, .7f }, .7f },
    { 3, { 1, 1.41f, 2.76f, 5.4f }, { 0, 0, 1 }, .3f }, { 5, { 1, 2.4f, 3.9f, .5f }, { .6f, .4f, .4f }, 0 }, { 5, { 1, 2, 4, 6 }, { .9f, .35f, .2f }, 0 }, { 0, { 1, 9, 3, 1 }, { .8f, .6f, .6f }, .3f },
    { 1, { 1, 1.5f, 1, 2 }, { 1, .7f, .5f }, .3f }, { 3, { 1, 1.005f, 2, 1 }, { 0, 0, .7f }, .2f }, { 0, { 1, 3, 5, 1 }, { 1.2f, .9f, .9f }, .9f }, { 5, { .5f, 1, .5f, 1 }, { .7f, .5f, .3f }, .2f } };
inline float fmOsc (int k, const float* ph, float* fb, float dep, float ton, float inc)
{   // ph: four phases, fb: two memories for the operator that feeds itself
    const FmAlg& a = FMA[k & 15]; float top = 0; for (float r : a.r) top = mx (top, r); const float lim_ = mn (1, (a.al < 2 ? .022f : .05f) / mx (inc * top, 1e-5f)), lim = lim_ * lim_, d = dep * dep * 1.1f * lim; const float f = (a.fb * .14f + ton * ton * .3f) * lim; const float o4 = sn (ph[3] + f * .5f * (fb[0] + fb[1])); fb[1] = fb[0]; fb[0] = o4; const float m2 = a.dep[0] * d, m3 = a.dep[1] * d, m4 = a.dep[2] * d;
    switch (a.al)
    {
        case 0: { const float o3 = sn (ph[2] + m4 * o4), o2 = sn (ph[1] + m3 * o3); return sn (ph[0] + m2 * o2); }                        // 4 > 3 > 2 > 1
        case 1: { const float o3 = sn (ph[2] + m4 * o4), o2 = sn (ph[1]); return sn (ph[0] + m2 * o2 + m3 * o3); }                      // 4 > 3 > 1, 2 > 1
        case 2: return .62f * (sn (ph[0] + m2 * sn (ph[1])) + sn (ph[2] + m4 * o4));                                                  // 2 > 1, 4 > 3
        case 3: return .45f * (sn (ph[0] + m4 * o4) + sn (ph[1] + m4 * o4) + sn (ph[2] + m4 * o4));                                  // 4 > 1, 2, 3
        case 4: return .42f * (sn (ph[0]) + sn (ph[1] + m2 * o4) * .8f + sn (ph[2]) * .65f + o4 * .5f * (.4f + dep));                  // side by side
        default: return sn (ph[0] + m2 * sn (ph[1]) + m3 * sn (ph[2]) + m4 * o4);                                                      // 2, 3, 4 > 1
    }
}
inline float shapef (int k, float x)
{
    switch (k)
    {
        case 0: return th (x); case 1: { const float a = fab (x); return a < .66f ? x : (x > 0 ? 1.f : -1.f) * (1 - .34f * ex (-(a - .66f) * 2.94f)); }
        case 2: return sn (x * .25f); case 3: { const float q = fr (x * .25f + .25f); return q < .5f ? 4 * q - 1 : 3 - 4 * q; }
        case 4: return x > 0 ? th (x) : .7f * th (x * .6f); case 5: return x > 0 ? 1 - ex (-x * 1.4f) : -.25f * (1 - ex (x * 3)); case 6: { x = 1.15f * th (x * .87f); return .8f * (4 * x * x * x - 3 * x) * .85f; } case 7: { x = 1.04f * th (x * .96f); const float q = x * x; return .8f * x * (16 * q * q - 20 * q + 5) * .9f; }
        case 8: return th (sq (x * x + .02f)) * 2 - 1; case 9: { const float s = x * 3, f = flo (s), r = s - f; const float e = r * r * r * (r * (r * 6 - 15) + 10); return th ((f + e * e) / 3); }
        case 10: return th (x * 2.5f) * .85f + .15f * th (x * 12); default: return sn (x * .16f + .11f * sn (x * .5f));
    }
}
inline float warp (int k, float p, float a)
{
    switch (k)
    {
        case 1: { const float m = .5f - .46f * a; return p < m ? p * .5f / m : .5f + (p - m) * .5f / (1 - m); }
        case 2: { const float q = p < .5f ? p * 2 : 2 - p * 2; return lerp (p, q * .9999f, a); }
        case 3: return fr (p * (1 + a * 5)); case 4: return mn (.9999f, p * (1 + a * 6)); case 5: return fr (p + a * .3f * sn (p) + 1); case 6: return pw (p + 1e-6f, 1 + a * 2.5f) * .9999f;
        default: return p;
    }
}
// one cycle for the displays
struct UTab; inline float utGet (const UTab* t, float pos, float ph, int m);
inline float preview (const float* o, float p, const UTab* ut = nullptr)
{
    const int ty = rnd (o[O_TYPE]), w = rnd (o[O_WAVE]); const float s = o[O_SHAPE], t = o[O_TONE];
    if (ty == 0) { float sw[6]; for (int i = 0; i < 6; ++i) sw[i] = fr (p + .13f * (float) (i + 1) + t * .1f * (float) i); return classic (imn (w, 10), p, fr (p + .18f + t * .2f), sw, .004f, s, t); }
    if (ty == 3) { float ph[4], fb[2] {}; const float c = p * 2; for (int k = 3; k >= 0; --k) { const float d = .004f; for (int i = 0; i < 4; ++i) ph[i] = (c - d * (float) k) * FMA[w & 15].r[i]; fmOsc (w, ph, fb, s, t, .002f); } for (int i = 0; i < 4; ++i) ph[i] = c * FMA[w & 15].r[i]; return fmOsc (w, ph, fb, s, t, .002f) * 1.2f; }
    if (ty == 4) { if (! ut) return 0; const int k = rnd (o[O_SUB]); float q = warp (k, p, t), g = 1; if (k == 7) g = lerp (1, .5f - .5f * cs (p), t); return utGet (ut, s, q, 1) * g; }
    if (ty == 1) { const int k = rnd (o[O_SUB]); float q = warp (k, p, t), g = 1; if (k == 7) g = lerp (1, .5f - .5f * cs (p), t); if (k == 3) g = 1 - p * t * .3f; return waves().get (imn (w, 23), s, q, 1) * g; }
    const float in = rnd (o[O_SUB]) ? (p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4) : sn (p); return shapef (imn (w, 11), in * (.3f + s * s * 14) + (t - .5f) * 2.4f) * .9f;
}
}
