// Your own waves: reads WAV files (single cycles or wavetables) and builds the same alias-free copies as the factory tables.
#pragma once
#include "tables.h"
#include <vector>
namespace purr
{
struct RawWave { std::vector<float> s; int cycle = 0; };   // samples, and the length of one cycle in samples
inline u32 le (const u8* p, int n) { u32 v = 0; for (int i = 0; i < n; ++i) v |= (u32) p[i] << (8 * i); return v; }
inline bool readWav (const u8* d, usize n, RawWave& o)
{
    if (n < 44 || memcmp (d, "RIFF", 4) || memcmp (d + 8, "WAVE", 4)) return false; int fmt = 0, ch = 0, bits = 0, cyc = 0; const u8* data = nullptr; usize dn = 0;
    for (usize p = 12; p + 8 <= n;) { const usize len = le (d + p + 4, 4); const u8* c = d + p + 8; const usize av = std::min (len, n - p - 8); if (! memcmp (d + p, "fmt ", 4) && av >= 16) { fmt = (int) le (c, 2); ch = (int) le (c + 2, 2); bits = (int) le (c + 14, 2); if (fmt == 0xfffe && av >= 26) fmt = (int) le (c + 24, 2); } else if (! memcmp (d + p, "data", 4)) { data = c; dn = av; } else if (! memcmp (d + p, "clm ", 4) && av > 7 && c[0] == '<' && c[1] == '!') { cyc = 0; for (usize i = 3; i < av && c[i] >= '0' && c[i] <= '9'; ++i) cyc = cyc * 10 + (c[i] - '0'); } p += 8 + len + (len & 1); if (len > n) break; }
    const int by = bits / 8; if (! data || ch < 1 || ch > 8 || by < 1 || by > 4 || (fmt != 1 && fmt != 3) || (fmt == 3 && by != 4)) return false; const usize fr_ = dn / (usize) (by * ch); if (fr_ < 8) return false; const usize top = std::min (fr_, (usize) 1 << 21); o.s.resize (top);
    for (usize i = 0; i < top; ++i) { float s = 0; for (int c = 0; c < ch; ++c) { const u8* q = data + (i * (usize) ch + (usize) c) * (usize) by; float v; if (fmt == 3) { memcpy (&v, q, 4); if (! (v > -100 && v < 100)) v = 0; } else if (by == 1) v = ((float) q[0] - 128) / 128; else { i32 x = (i32) (le (q, by) << (32 - bits)); v = (float) x / 2147483648.f; } s += v; } o.s[i] = s / (float) ch; }
    const int L = (int) top; if (cyc < 16 || cyc > 8192) cyc = L > 2048 && L % 2048 == 0 ? 2048 : L <= 4096 ? L : L % 1024 == 0 && L <= 65536 ? 1024 : 2048; o.cycle = std::min (cyc, L); return true;
}
struct UTab
{
    enum { MAXF = 64 }; int nf = 0; std::vector<float> d; Str<48> name;
    float get (float pos, float ph, int m) const { const auto& w = waves(); const float q = cl (pos, 0, 1) * (float) (nf - 1); const int i = imn ((int) q, imx (0, nf - 2)); const float f = q - (float) i; const int N = Waves::size (m); const float x = ph * (float) N; const float* a = d.data() + i * w.off[Waves::NMIP] + w.off[m]; const float y = Waves::rd (a, N - 1, x); return nf < 2 ? y : lerp (y, Waves::rd (a + w.off[Waves::NMIP], N - 1, x), f); }
    static UTab* make (const RawWave& r, const char* nm)
    {
        const int L = r.cycle, tot = L ? (int) r.s.size() / L : 0; if (tot < 1) return nullptr; auto* t = new UTab; t->name.a (nm); t->nf = imn (tot, MAXF); const auto& w = waves(); const int st = w.off[Waves::NMIP]; t->d.assign ((usize) (t->nf * st), 0.f); std::vector<float> re (4096), im (4096), A (257), B (257); float pk = 0, best = 0;
        for (int f = 0; f < t->nf; ++f)
        {
            const float* s = r.s.data() + (usize) L * (usize) (t->nf > 1 ? (long long) f * (tot - 1) / (t->nf - 1) : 0); const int H = imn (256, (L - 1) / 2); double mean = 0; for (int i = 0; i < L; ++i) mean += s[i]; mean /= L; float e = 0;
            for (int n = 1; n <= 256; ++n) { A[(usize) n] = B[(usize) n] = 0; if (n > H) continue; const double wd = 6.283185307179586 * n / L, c = __builtin_cos (wd), z = __builtin_sin (wd); double cr = 1, ci = 0, a = 0, b = 0; for (int i = 0; i < L; ++i) { const double v = s[i] - mean; a += v * cr; b += v * ci; const double q = cr * c - ci * z; ci = cr * z + ci * c; cr = q; } A[(usize) n] = (float) (2 * a / L); B[(usize) n] = (float) (2 * b / L); e += A[(usize) n] * A[(usize) n] + B[(usize) n] * B[(usize) n]; }
            best = mx (best, e);
            for (int m = 0; m < Waves::NMIP; ++m) { const int N = Waves::size (m), Hm = imn (Waves::harm (m), N / 2 - 1); memset (re.data(), 0, sizeof (float) * (usize) N); memset (im.data(), 0, sizeof (float) * (usize) N); for (int n = 1; n <= Hm; ++n) { re[(usize) n] = A[(usize) n]; im[(usize) n] = -B[(usize) n]; } Waves::fft (re.data(), im.data(), N); float* o = t->d.data() + f * st + w.off[m]; for (int i = 0; i < N; ++i) { o[i] = re[(usize) i]; if (! m) pk = mx (pk, fab (o[i])); } }
        }
        if (best < 1e-10f) { delete t; return nullptr; } const float g = mn (.46f / sq (best * .5f), 1.6f / mx (pk, 1e-6f)); for (float& x : t->d) x *= g; return t;
    }
};
inline float utGet (const UTab* t, float pos, float ph, int m) { return t->get (pos, ph, m); }
}
