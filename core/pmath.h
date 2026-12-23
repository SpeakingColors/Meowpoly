// MeowPoly core maths, shared by the page and the plugin.
#pragma once
#include <string.h>
typedef unsigned int u32; typedef int i32; typedef unsigned char u8; typedef size_t usize;
namespace purr
{
static constexpr float PI = 3.14159265358979f;
inline float mn (float a, float b) { return a < b ? a : b; }
inline float mx (float a, float b) { return a > b ? a : b; }
inline int   imn (int a, int b) { return a < b ? a : b; }
inline int   imx (int a, int b) { return a > b ? a : b; }
inline float cl (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline int   icl (int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
inline float fab (float x) { return __builtin_fabsf (x); }
#if defined (__SSE2__) && ! defined (__SSE4_1__)
inline float flo (float x) { if (! (__builtin_fabsf (x) < 8388608.f)) return x; const float t = (float) (int) x; return t - (t > x ? 1.f : 0.f); }   // the plain PC build has no floor instruction, a library call is slow
#else
inline float flo (float x) { return __builtin_floorf (x); }
#endif
inline float sq (float x) { return __builtin_sqrtf (x); }
inline float fr (float x) { return x - flo (x); }
inline int   rnd (float x) { return (int) flo (x + 0.5f); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }
// 2^x, about 1e-7 relative
inline float ex2 (float x)
{
    x = cl (x, -100.f, 100.f); const float f0 = flo (x); const float f = x - f0;
    const float p = 1.f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * (0.00133336f + f * 0.00015403f)))));
    union { u32 i; float f; } u; u.i = (u32) ((int) f0 + 127) << 23; return p * u.f;
}
inline float ex (float x) { return ex2 (x * 1.44269504f); }
inline float lg2 (float x)
{
    if (x < 1e-30f) return -100.f;
    union { float f; u32 i; } u; u.f = x; int e = (int) (u.i >> 23) - 127; u.i = (u.i & 0x7fffffu) | 0x3f800000u; float m = u.f;
    if (m > 1.41421356f) { m *= 0.5f; ++e; }
    const float t = (m - 1) / (m + 1), t2 = t * t;
    return (float) e + 2.88539008f * t * (1 + t2 * (0.33333333f + t2 * (0.2f + t2 * (0.14285714f + t2 * 0.11111111f))));
}
inline float pw (float a, float b) { return a <= 0 ? 0.f : ex2 (b * lg2 (a)); }
inline float db2g (float d) { return ex2 (d * 0.16609640f); }
inline float g2db (float g) { return 6.0205999f * lg2 (mx (g, 1e-10f)); }
// sin of x cycles
inline float sn (float x)
{
    x -= flo (x + 0.5f); if (x > 0.25f) x = 0.5f - x; else if (x < -0.25f) x = -0.5f - x;
    const float t = x * 6.28318531f, t2 = t * t;
    return t * (1 + t2 * (-0.16666667f + t2 * (0.0083333310f + t2 * (-0.00019840874f + t2 * 2.7525562e-6f))));
}
inline float cs (float x) { return sn (x + 0.25f); }
inline float tnp (float x) { return sn (x) / mx (1e-6f, cs (x)); }   // tan (2 pi x)
inline float th (float x) { x = cl (x, -3.f, 3.f); const float x2 = x * x; return x * (27 + x2) / (27 + 9 * x2); }
struct Rng { u32 s = 0x9e3779b9u; u32 n() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float u() { return (float) (n() >> 8) * (1.f / 16777216.f); } float b() { return u() * 2 - 1; } };
inline float hash01 (u32 a) { a ^= a >> 16; a *= 0x7feb352dU; a ^= a >> 15; a *= 0x846ca68bU; a ^= a >> 16; return (float) (a >> 8) * (1.f / 16777216.f); }

// tiny strings
inline int slen (const char* s) { int n = 0; while (s && s[n]) ++n; return n; }
inline bool seq (const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
inline char low (char c) { return c >= 'A' && c <= 'Z' ? (char) (c + 32) : c; }
inline bool has (const char* h, const char* n) { if (! *n) return true; for (; *h; ++h) { int i = 0; while (n[i] && low (h[i]) == low (n[i])) ++i; if (! n[i]) return true; } return false; }
template <int N> struct Str
{
    char s[N] {}; int n = 0;
    Str() = default; Str (const char* c) { a (c); }
    Str& clr() { n = 0; s[0] = 0; return *this; }
    Str& c (char ch) { if (n < N - 1) { s[n++] = ch; s[n] = 0; } return *this; }
    Str& a (const char* t) { while (t && *t) c (*t++); return *this; }
    Str& i (int v) { if (v < 0) { c ('-'); v = -v; } char b[12]; int k = 0; do { b[k++] = (char) ('0' + v % 10); v /= 10; } while (v); while (k) c (b[--k]); return *this; }
    Str& f (float v, int dec)
    {
        if (v != v) return a ("0"); if (v < 0) { v = -v; float p = 1; for (int k = 0; k < dec; ++k) p *= 10; if (flo (v * p + 0.5f) > 0) c ('-'); }
        float p = 1; for (int k = 0; k < dec; ++k) p *= 10; double q = __builtin_floor ((double) v * p + 0.5); const int ip = (int) (q / p); int fp = (int) (q - (double) ip * p); i (ip);
        if (dec) { c ('.'); char b[8]; for (int k = dec - 1; k >= 0; --k) { b[k] = (char) ('0' + fp % 10); fp /= 10; } for (int k = 0; k < dec; ++k) c (b[k]); }
        return *this;
    }
};
inline float toF (const char*& s)
{
    bool neg = false; if (*s == '-') { neg = true; ++s; } float v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + (float) (*s++ - '0');
    if (*s == '.') { ++s; float p = 0.1f; while (*s >= '0' && *s <= '9') { v += p * (float) (*s++ - '0'); p *= 0.1f; } } return neg ? -v : v;
}
}
