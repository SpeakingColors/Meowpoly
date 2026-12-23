// Included by kern.h once per lane count. No lambdas: they would not get the wider instructions with every compiler.
namespace purr { namespace KNS
{
#define AI static inline __attribute__ ((always_inline))
typedef float F __attribute__ ((vector_size (KW * 4))); typedef int I __attribute__ ((vector_size (KW * 4))); typedef unsigned int U __attribute__ ((vector_size (KW * 4)));
AI F sp (float x) { return x - (F) {}; } AI I si (int x) { return x - (I) {}; }
AI F sel (I m, F a, F b) { return (F) ((m & (I) a) | (~m & (I) b)); } AI F mn (F a, F b) { return sel (a < b, a, b); } AI F mx (F a, F b) { return sel (a > b, a, b); } AI F mn (F a, float b) { return mn (a, sp (b)); } AI F mx (F a, float b) { return mx (a, sp (b)); } AI F cl (F x, float a, float b) { return mn (mx (x, a), b); }
AI F fab (F x) { return (F) ((I) x & 0x7fffffff); } AI I toI (F x) { return __builtin_convertvector (x, I); } AI F toF (I x) { return __builtin_convertvector (x, F); }
AI F flo (F x) { const F t = toF (toI (x)); return t + toF (t > x); } AI F fr (F x) { return x - flo (x); } AI F lerp (F a, F b, F t) { return a + (b - a) * t; } AI F sq (F x) { F r; for (int l = 0; l < KW; ++l) r[l] = __builtin_sqrtf (x[l]); return r; }
AI bool any (I m) { int r = 0; for (int l = 0; l < KW; ++l) r |= m[l]; return r != 0; }
AI F ex2 (F x) { x = cl (x, -100.f, 100.f); const F f0 = flo (x), f = x - f0; const F p = 1.f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * (0.00133336f + f * 0.00015403f))))); return p * (F) ((toI (f0) + 127) << 23); } AI F ex (F x) { return ex2 (x * 1.44269504f); }
AI F lg2 (F x) { const I u = (I) x; I e = (I) ((U) u >> 23) - 127; F m = (F) ((u & 0x7fffff) | 0x3f800000); const I b = m > 1.41421356f; m = sel (b, m * .5f, m); e -= b; const F t = (m - 1) / (m + 1), t2 = t * t; return toF (e) + 2.88539008f * t * (1 + t2 * (0.33333333f + t2 * (0.2f + t2 * (0.14285714f + t2 * 0.11111111f)))); }
AI F pw (F a, F b) { return sel (a <= 0, sp (0), ex2 (b * lg2 (a))); }
AI F sn (F x) { x -= flo (x + 0.5f); x = sel (x > 0.25f, 0.5f - x, sel (x < -0.25f, -0.5f - x, x)); const F t = x * 6.28318531f, t2 = t * t; return t * (1 + t2 * (-0.16666667f + t2 * (0.0083333310f + t2 * (-0.00019840874f + t2 * 2.7525562e-6f)))); }
AI F cs (F x) { return sn (x + 0.25f); } AI F th (F x) { x = cl (x, -3.f, 3.f); const F x2 = x * x; return x * (27 + x2) / (27 + 9 * x2); }
// ----- waves -----
AI F blep (F t, F dt, F id) { const F a = t * id, b = (t - 1) * id; return sel (t < dt, a + a - a * a - 1, sel (t > 1 - dt, b * b + b + b + 1, sp (0))); }
AI F blamp (F t, F dt, F id) { const F a = 1 - t * id, b = 1 - (1 - t) * id; return dt * .33333333f * sel (t < dt, a * a * a, sel (t > 1 - dt, b * b * b, sp (0))); }
AI F wsaw (F p, F dt, F id) { return 2 * p - 1 - blep (p, dt, id); } AI F wpul (F p, F dt, F id, F w) { return wsaw (p, dt, id) - wsaw (fr (p - w), dt, id); }
AI F wtri (F p, F dt, F id, F w) { const F v = sel (p < w, 2 * p / w - 1, 1 - 2 * (p - w) / (1 - w)), m = 2 / w + 2 / (1 - w); return v + .5f * m * (blamp (p, dt, id) - blamp (fr (p - w), dt, id)); }
AI F classic (int w, F p, F p2, const F* sw, F dt, F shp, F ton)
{
    const F id = 1 / dt, a = 1 - ton;
    switch (w)
    {
        case 0: { const F s = wsaw (p, dt, id); return sel (shp < .002f, s, (s + wsaw (fr (p + .5f * shp), dt, id) * shp) / (1 + shp * .5f)); }
        case 1: return wpul (p, dt, id, .5f - .47f * shp) * .85f; case 2: return wtri (p, dt, id, mx (.5f - .485f * shp, mn (2 * dt, .4f))) * 1.2f;
        case 3: return (wsaw (p, dt, id) * a + wpul (p, dt, id, .5f - .47f * shp) * .85f * ton) / mx (sq (a * a + ton * ton), .5f);
        case 4: return (wsaw (p, dt, id) * a + wtri (p, dt, id, sp (.5f)) * 1.2f * ton) / mx (sq (a * a + ton * ton), .5f);
        case 5: return (wpul (p, dt, id, .5f - .47f * shp) * .85f * a + wtri (p, dt, id, sp (.5f)) * 1.2f * ton) / mx (sq (a * a + ton * ton), .5f);
        case 6: return (wsaw (p, dt, id) + wsaw (fr (p2 + shp), dt, id)) * .72f; case 7: return wsaw (p, dt, id) * .72f - wsaw (fr (p2 + .5f), dt, id) * .72f * (1 - shp * 2);
        case 8: { const F s = wsaw (p, dt, id), t = wtri (p, dt, id, .5f - .3f * shp); return lerp (t * 1.2f, s, .35f + .5f * ton) * 1.05f; }
        case 9: { const F s = sn (p + shp * .35f * sn (p)); return lerp (s, sn (2 * p), mx (ton - .5f, 0)) * 1.1f; }
        default: { F s = sp (0); for (int i = 0; i < 6; ++i) s += wsaw (sw[i], dt, id); return (wsaw (p, dt, id) * 1.1f + s * (.25f + .6f * shp)) * .45f; }
    }
}
AI F fmOsc (int k, const F* ph, F* fb, F dep, F ton, F inc, I keep)
{
    const FmAlg& a = FMA[k & 15]; float top = 0; for (float r : a.r) top = purr::mx (top, r); const F l1 = mn ((a.al < 2 ? .022f : .05f) / mx (inc * top, 1e-5f), 1), lim = l1 * l1, d = dep * dep * 1.1f * lim; const F f = (a.fb * .14f + ton * ton * .3f) * lim, o4 = sn (ph[3] + f * .5f * (fb[0] + fb[1])); fb[1] = sel (keep, fb[0], fb[1]); fb[0] = sel (keep, o4, fb[0]); const F m2 = a.dep[0] * d, m3 = a.dep[1] * d, m4 = a.dep[2] * d;
    switch (a.al)
    {
        case 0: { const F o3 = sn (ph[2] + m4 * o4), o2 = sn (ph[1] + m3 * o3); return sn (ph[0] + m2 * o2); } case 1: { const F o3 = sn (ph[2] + m4 * o4), o2 = sn (ph[1]); return sn (ph[0] + m2 * o2 + m3 * o3); }
        case 2: return .62f * (sn (ph[0] + m2 * sn (ph[1])) + sn (ph[2] + m4 * o4)); case 3: return .45f * (sn (ph[0] + m4 * o4) + sn (ph[1] + m4 * o4) + sn (ph[2] + m4 * o4));
        case 4: return .42f * (sn (ph[0]) + sn (ph[1] + m2 * o4) * .8f + sn (ph[2]) * .65f + o4 * .5f * (.4f + dep)); default: return sn (ph[0] + m2 * sn (ph[1]) + m3 * sn (ph[2]) + m4 * o4);
    }
}
AI F shapef (int k, F x)
{
    switch (k)
    {
        case 0: return th (x); case 1: { const F a = fab (x); return sel (a < .66f, x, sel (x > 0, sp (1), sp (-1)) * (1 - .34f * ex (-(a - .66f) * 2.94f))); }
        case 2: return sn (x * .25f); case 3: { const F q = fr (x * .25f + .25f); return sel (q < .5f, 4 * q - 1, 3 - 4 * q); }
        case 4: return sel (x > 0, th (x), .7f * th (x * .6f)); case 5: return sel (x > 0, 1 - ex (-x * 1.4f), -.25f * (1 - ex (x * 3))); case 6: { x = 1.15f * th (x * .87f); return .8f * (4 * x * x * x - 3 * x) * .85f; } case 7: { x = 1.04f * th (x * .96f); const F q = x * x; return .8f * x * (16 * q * q - 20 * q + 5) * .9f; }
        case 8: return th (sq (x * x + .02f)) * 2 - 1; case 9: { const F s = x * 3, f = flo (s), r = s - f; const F e = r * r * r * (r * (r * 6 - 15) + 10); return th ((f + e * e) / 3); }
        case 10: return th (x * 2.5f) * .85f + .15f * th (x * 12); default: return sn (x * .16f + .11f * sn (x * .5f));
    }
}
AI F warp (int k, F p, F a)
{
    switch (k)
    {
        case 1: { const F m = .5f - .46f * a; return sel (p < m, p * .5f / m, .5f + (p - m) * .5f / (1 - m)); } case 2: { const F q = sel (p < .5f, p * 2, 2 - p * 2); return lerp (p, q * .9999f, a); }
        case 3: return fr (p * (1 + a * 5)); case 4: return mn (p * (1 + a * 6), .9999f); case 5: return fr (p + a * .3f * sn (p) + 1); case 6: return pw (p + 1e-6f, 1 + a * 2.5f) * .9999f; default: return p;
    }
}
// tables: every lane reads its own spot, the smooth curve through the points is worked out together
struct Tab { const float* d[KW]; F top, size; I mask; int step; };   // first frame, frames - 1, points per cycle
AI F rd4 (const F* q, F f) { const F c1 = .5f * (q[2] - q[0]), c2 = q[0] - 2.5f * q[1] + 2 * q[2] - .5f * q[3], c3 = .5f * (q[3] - q[0]) + 1.5f * (q[1] - q[2]); return ((c3 * f + c2) * f + c1) * f + q[1]; }
AI F tget (const Tab& t, F pos, F ph)
{
    const F q = cl (pos, 0, 1) * t.top; const I i = toI (mn (toF (toI (q)), mx (t.top - 1, 0))); const F f = q - toF (i), x = ph * t.size; const I n = toI (x); const F g = x - toF (n); const I n0 = (n - 1) & t.mask, n1 = n & t.mask, n2 = (n + 1) & t.mask, n3 = (n + 2) & t.mask; F a[4], b[4]; const F more = toF (t.top > 0) * -1.f;
    for (int l = 0; l < KW; ++l) { const float* p = t.d[l] + i[l] * t.step; const float* r = t.top[l] > 0 ? p + t.step : p; a[0][l] = p[n0[l]]; a[1][l] = p[n1[l]]; a[2][l] = p[n2[l]]; a[3][l] = p[n3[l]]; b[0][l] = r[n0[l]]; b[1][l] = r[n1[l]]; b[2][l] = r[n2[l]]; b[3][l] = r[n3[l]]; }
    return lerp (rd4 (a, g), rd4 (b, g), f * more);
}
// ----- filters -----
AI F soft (F x) { const F a = fab (x); return sel (a < 1, x, sel (x > 0, sp (1), sp (-1)) * (1 + th ((a - 1) * .5f) * 2)); }
AI F svf (F* z, F x, F g, F R, F& hp, F& bp, bool hard) { const F h = (x - (R + g) * z[0] - z[1]) / (1 + g * (g + R)), v = g * h, bnd = v + z[0], a = bnd + v, w = g * bnd, lp = w + z[1]; z[1] = lp + w; z[0] = hard ? th (a * .8f) * 1.25f : soft (a); hp = h; bp = bnd; return lp; }
AI F filt (int ty, F* z, F x, F g, F r, F m)
{
    F h, b;
    if (ty <= 2)
    {
        const F i1 = 1 / (1 + g), G = g * i1, k = r * (ty == 2 ? 4.35f : 4.2f), S = ((z[0] * G + z[1]) * G + z[2]) * G * i1 + z[3] * i1, G4 = G * G * G * G; if (ty == 1) x *= 1 + k * .75f; else if (ty == 2) x *= 1 + k * .3f; F u = (x - k * S) / (1 + k * G4); u = ty == 2 ? th (u * .85f) * 1.1765f : th (u + .04f) - .04f;
        for (int i = 0; i < 4; ++i) { const F v = (u - z[i]) * G, y = v + z[i]; z[i] = y + v; u = ty == 2 && i < 3 ? sel (fab (y) < 1.5f, y - y * y * y * .06f, y) : y; } return u;
    }
    if (ty <= 4) { const F l = svf (z, th (x * 1.2f + .06f) - .06f, g, 2 - r * 2.14f, h, b, true); return ty == 3 ? th (l) : th (h * .8f) * 1.25f; }
    if (ty <= 6) { const F l = svf (z, th (x * .7f) * 1.43f, g, 2 - r * 1.95f, h, b, false); if (ty == 6) return b * (1 + r); return sel (m < .5f, l + h * m * 2, l * (2 - m * 2) + h); }
    if (ty <= 10 || ty == 15) { const F R = 2 - r * 1.985f, l = svf (z, x, g, R, h, b, false); switch (ty) { case 7: return l; case 8: return h; case 9: return b * mx (R, .35f); case 10: return l + h; default: { const F q = m * 3; return sel (q < 1, lerp (l, b * 1.2f, q), sel (q < 2, lerp (b * 1.2f, h, q - 1), lerp (h, x, q - 2))); } } }
    const F R1 = 1.848f - r * .5f, R2 = .765f * (1 - r * .985f); F h2, b2; const F l = svf (z, x, g, R1, h, b, false);
    switch (ty) { case 11: return svf (z + 2, l, g, R2, h2, b2, false); case 12: svf (z + 2, h, g, R2, h2, b2, false); return h2; case 13: { const F q = 1.4f - r * 1.36f; svf (z + 2, b * R1, g, q, h2, b2, false); return b2 * mx (q, .3f) * 1.3f; } default: { const F n1 = l + h; const F y = svf (z + 2, n1, g * (1.12f - .1f * r), 2 - r * 1.9f, h2, b2, false); return y + h2; } }
}
struct Osc { int ty, w, sb; F sh, dsh, tn, dtn; Tab tab; bool none; };
AI F wave (const Osc& o, F p, F p2, const F* sw, F* fbm, F& pq, F dt, F pmo, bool pm, I keep)
{
    if (pm && o.ty != 3) { p = fr (p + pmo); F dq = fab (p - pq); dq = mn (dq, 1 - dq); const I k = dt > 2e-6f; dt = sel (k, mn (mx (dq, dt), .45f), dt); pq = sel (k & keep, p, pq); }
    switch (o.ty)
    {
        case 0: return classic (o.w, p, p2, sw, dt, o.sh, o.tn); case 3: { const F f4[4] = { sw[0] + pmo, sw[1], sw[2], sw[3] }; return fmOsc (o.w, f4, fbm, o.sh, o.tn, dt, keep) * 1.1f; }
        case 1: case 4: { if (o.none) return sp (0); if (! o.sb) return tget (o.tab, o.sh, p); F a = sp (1); if (o.sb == 7) a = lerp (a, .5f - .5f * cs (p), o.tn); else if (o.sb == 3 || o.sb == 4) a = lerp (a, mn ((1 - p) * 12, 1), mn (o.tn * 6, 1)); return tget (o.tab, o.sh, warp (o.sb, p, o.tn)) * a; }
        default: { const F in = o.sb ? sel (p < .25f, 4 * p, sel (p < .75f, 2 - 4 * p, 4 * p - 4)) : sn (p), lim = mn (.006f / dt + .03f, 1), dv = .3f + o.sh * o.sh * 14 * lim, of = (o.tn - .5f) * 2.4f; return shapef (o.w, in * dv + of) - shapef (o.w, of) * .6f; }
    }
}
struct Ph { F p, p2, sw[6]; };
AI void go (int ty, int w, Ph& h, F d, F tn)
{
    if (ty == 0) { if (w == 6 || w == 7) h.p2 = fr (h.p2 + d * (1 + tn * tn * .03f)); else if (w == 10) { static const float D[6] = { -.11002313f, -.06288439f, -.01952356f, .01991221f, .06216538f, .10745242f }; const F t = tn * tn; for (int k = 0; k < 6; ++k) h.sw[k] = fr (h.sw[k] + d * (1 + D[k] * t)); } } else if (ty == 3) { const float* r = FMA[w & 15].r; for (int k = 0; k < 4; ++k) h.sw[k] = fr (h.sw[k] + d * r[k]); }
}
// one oscillator on its own, a whole block. T and WV are fixed so the loop holds nothing but arithmetic
template <int T, int WV> static __attribute__ ((noinline)) void solo (Osc& o, Ph& h, F* fbm, F inc, F dinc, int N, F* out)
{
    Osc q = o; q.ty = T; if (T == 0) q.w = WV; F pq = sp (0); const I all = si (-1); Ph s = h; F fb[2] = { fbm[0], fbm[1] };
    for (int i = 0; i < N; ++i) { const F d = inc; inc += dinc; q.sh += q.dsh; q.tn += q.dtn; s.p += d; s.p = sel (s.p >= 1, s.p - 1, s.p); go (T, q.w, s, d, q.tn); out[i] = wave (q, s.p, s.p2, s.sw, fb, pq, mx (d, 1e-6f), sp (0), false, all); } h = s; fbm[0] = fb[0]; fbm[1] = fb[1];
}
template <int TY> static __attribute__ ((noinline)) void fblock (F* z, const F* x, F* y, F g, F dg, const F* gm, F drv, F r, F m, F cmp, int N) { F s[4] = { z[0], z[1], z[2], z[3] }; for (int i = 0; i < N; ++i) { g += dg; const F G = gm ? mn (g * gm[i], 6) : g; y[i] = filt (TY, s, x[i] * drv, G, r, m) * cmp; } for (int k = 0; k < 4; ++k) z[k] = s[k]; }
static void frun (int ty, F* z, const F* x, F* y, F g, F dg, const F* gm, F drv, F r, F m, F cmp, int N)
{
    switch (ty) {
#define C(K) case K: fblock<K> (z, x, y, g, dg, gm, drv, r, m, cmp, N); break;
        C (0) C (1) C (2) C (3) C (4) C (5) C (6) C (7) C (8) C (9) C (10) C (11) C (12) C (13) C (14) C (15)
#undef C
        default: break; }
}
AI F ld (const Job* const* j, usize off) { F r; for (int l = 0; l < KW; ++l) r[l] = *(const float*) ((const char*) &j[l]->f + off); return r; }
AI F la (AState* const* a, usize off) { F r; for (int l = 0; l < KW; ++l) r[l] = *(const float*) ((const char*) &a[l]->f + off); return r; }
AI void sa (AState* const* a, usize off, F x, int n) { for (int l = 0; l < n; ++l) *(float*) ((char*) &a[l]->f + off) = x[l]; }
#define J(M) ld (j, __builtin_offsetof (JobF, M))
#define A(M) la (a, __builtin_offsetof (AState::F, M))
#define PUT(M, X) sa (a, __builtin_offsetof (AState::F, M), X, n)
// n voices (1 to KW). Empty lanes repeat the first voice, silent
static __attribute__ ((noinline)) void run (const Job* const* jin, AState* const* ain, whisker::VFilt (*const* vin)[2], int n, float* bL, float* bR)
{
    const Job* j[KW]; AState* a[KW]; for (int l = 0; l < KW; ++l) { j[l] = jin[l < n ? l : 0]; a[l] = ain[l < n ? l : 0]; } const Shape& s = j[0]->s; const int N = BLK_ * s.os; enum { M = BLK_ * 2 }; const I all = si (-1);
    F noise[M]; if (s.noise) { U sd; for (int l = 0; l < KW; ++l) sd[l] = a[l]->seed; F nz = A (nz); const F na = J (na), nc = J (nc), hi = toF (nc > .01f) * -1.f; for (int i = 0; i < N; ++i) { sd ^= sd << 13; sd ^= sd >> 17; sd ^= sd << 5; const F w = toF ((I) (sd >> 8)) * (2.f / 16777216.f) - 1; nz += na * (w - nz); noise[i] = s.dark ? nz * (1 - nc * 2.2f) : w - nz * hi; } PUT (nz, nz); for (int l = 0; l < n; ++l) a[l]->seed = sd[l]; }
    F out[4][M]; Osc o[4]; Ph h[4]; F fbm[4][2], inc[4], dinc[4]; const Waves& W = waves();
    for (int k = 0; k < 4; ++k)
    {
        if (! (s.run >> k & 1)) continue; Osc& q = o[k]; q.ty = s.ty[k]; q.w = s.wv[k]; q.sb = s.sb[k]; q.none = false; h[k].p = la (a, __builtin_offsetof (AState::F, p) + 4 * (usize) k); h[k].p2 = la (a, __builtin_offsetof (AState::F, p2) + 4 * (usize) k); for (int i = 0; i < 6; ++i) h[k].sw[i] = la (a, __builtin_offsetof (AState::F, sw) + 24 * (usize) k + 4 * (usize) i); for (int i = 0; i < 2; ++i) fbm[k][i] = la (a, __builtin_offsetof (AState::F, fbm) + 8 * (usize) k + 4 * (usize) i);
#define JK(X) ld (j, __builtin_offsetof (JobF, X) + 4 * (usize) k)
        inc[k] = JK (inc); dinc[k] = JK (dinc); q.sh = JK (sh); q.dsh = JK (dsh); q.tn = JK (tn); q.dtn = JK (dtn);
        if (q.ty == 1 || q.ty == 4) { q.tab.step = W.off[Waves::NMIP]; for (int l = 0; l < KW; ++l) { const int m = j[l]->mip[k]; const UTab* u = j[l]->mine[k]; if (q.ty == 4 && ! u) { q.none = true; break; } q.tab.d[l] = (q.ty == 1 ? W.data + purr::imn (q.w, Waves::NTAB - 1) * Waves::NFR * q.tab.step : u->d.data()) + W.off[m]; q.tab.top[l] = (float) ((q.ty == 1 ? (int) Waves::NFR : u->nf) - 1); q.tab.size[l] = (float) Waves::size (m); q.tab.mask[l] = Waves::size (m) - 1; } }
    }
    if (! s.inter)
    {   // the oscillators do not touch each other: one after the other
        for (int k = 0; k < 4; ++k)
        {
            if (! (s.run >> k & 1)) continue; Osc& q = o[k]; Ph& p = h[k];
            if (! (s.calc >> k & 1)) { F d = inc[k], t = q.tn; for (int i = 0; i < N; ++i) { t += q.dtn; p.p += d; p.p = sel (p.p >= 1, p.p - 1, p.p); go (q.ty, q.w, p, d, t); d += dinc[k]; } for (int i = 0; i < N; ++i) out[k][i] = sp (0); continue; }
            switch (q.ty) {
                case 0: switch (q.w) {
#define C(K) case K: solo<0, K> (q, p, fbm[k], inc[k], dinc[k], N, out[k]); break;
                    C (0) C (1) C (2) C (3) C (4) C (5) C (6) C (7) C (8) C (9)
#undef C
                    default: solo<0, 10> (q, p, fbm[k], inc[k], dinc[k], N, out[k]); break; } break;
                case 1: solo<1, 0> (q, p, fbm[k], inc[k], dinc[k], N, out[k]); break; case 2: solo<2, 0> (q, p, fbm[k], inc[k], dinc[k], N, out[k]); break; case 3: solo<3, 0> (q, p, fbm[k], inc[k], dinc[k], N, out[k]); break; default: solo<4, 0> (q, p, fbm[k], inc[k], dinc[k], N, out[k]); break; }
            sa (a, __builtin_offsetof (AState::F, out) + 4 * (usize) k, out[k][N - 1], n); sa (a, __builtin_offsetof (AState::F, opv) + 4 * (usize) k, out[k][N - 2], n);
        }
    }
    else
    {   // sync and FM: sample by sample, all four together
        F ot[4], ov[4], pend[4], pq[4], fm[4], mg[4], dmg[4], fx[4][4], dfx[4][4]; for (int k = 0; k < 4; ++k) { ot[k] = la (a, __builtin_offsetof (AState::F, out) + 4 * (usize) k); ov[k] = la (a, __builtin_offsetof (AState::F, opv) + 4 * (usize) k); pend[k] = la (a, __builtin_offsetof (AState::F, pend) + 4 * (usize) k); pq[k] = la (a, __builtin_offsetof (AState::F, pq) + 4 * (usize) k); fm[k] = JK (fm); mg[k] = JK (mg); dmg[k] = JK (dmg); for (int b = 0; b < 4; ++b) { fx[k][b] = ld (j, __builtin_offsetof (JobF, fx) + 16 * (usize) k + 4 * (usize) b); dfx[k][b] = ld (j, __builtin_offsetof (JobF, dfx) + 16 * (usize) k + 4 * (usize) b); } }
        for (int i = 0; i < N; ++i)
        {
            F wrap[4], dd[4]; for (int k = 0; k < 4; ++k)
            {
                wrap[k] = sp (-1); if (! (s.run >> k & 1)) continue; Osc& q = o[k]; F d = inc[k]; inc[k] += dinc[k]; q.sh += q.dsh; q.tn += q.dtn; if (s.fm >> k & 1) { const int f = s.fms[k]; d *= 1 + fm[k] * (f == 4 ? noise[i] * .4f : ot[f] * mg[f]); } d = cl (d, -.45f, .45f);
                h[k].p += d; const I up = h[k].p >= 1; const F m1 = h[k].p - 1; wrap[k] = sel (up, m1 / mx (d, 1e-6f), wrap[k]); h[k].p = sel (up, m1, sel (h[k].p < 0, h[k].p + 1, h[k].p)); dd[k] = mx (fab (d), 1e-6f); go (q.ty, q.w, h[k], d, q.tn);
            }
            for (int k = 0; k < 4; ++k)
            {
                if (! (s.run >> k & 1)) continue; Osc& q = o[k]; Ph& p = h[k]; const F ad = dd[k]; const bool sy = s.syn[k] >= 0; F r = sp (-1); if (sy) r = sel (wrap[s.syn[k]] >= 0, mn (wrap[s.syn[k]], .9999f), r); const I hit = r >= 0; if (! (s.calc >> k & 1)) { p.p = sel (hit, r * ad, p.p); continue; }
                const bool pm = s.pm >> k & 1; F pmo = sp (0); if (pm) for (int b = 0; b < 4; ++b) { fx[b][k] += dfx[b][k]; if (s.run >> b & 1) pmo += fx[b][k] * (b == k ? .5f * (ot[b] + ov[b]) : ot[b]) * mg[b]; } ov[k] = ot[k];
                if (! sy) { ot[k] = wave (q, p.p, p.p2, p.sw, fbm[k], pq[k], ad, pmo, pm, all); continue; }
                F x = wave (q, p.p, p.p2, p.sw, fbm[k], pq[k], ad, pmo, pm, ~hit);
                if (any (hit))
                {
                    const F tiny = sp (1e-6f), bf = wave (q, p.p, p.p2, p.sw, fbm[k], pq[k], tiny, pmo, pm, hit); p.p = sel (hit, r * ad, p.p); if (q.ty == 0) for (F& z : p.sw) z = sel (hit, p.p, z); else if (q.ty == 3) for (int e = 0; e < 4; ++e) p.sw[e] = sel (hit, p.p * FMA[q.w & 15].r[e], p.sw[e]); if (q.ty == 0 && (q.w == 6 || q.w == 7)) p.p2 = sel (hit, p.p, p.p2);
                    const F af = wave (q, p.p + 2e-6f, p.p2, p.sw, fbm[k], pq[k], tiny, pmo, pm, hit), jm = .5f * (af - bf); pend[k] = sel (hit, pend[k] + jm * r * r, pend[k]); x = sel (hit, af - jm * (1 - r) * (1 - r), x);
                }
                ot[k] = pend[k]; pend[k] = x;
            }
            for (int k = 0; k < 4; ++k) { mg[k] += dmg[k]; out[k][i] = ot[k]; }
        }
        for (int k = 0; k < 4; ++k) { sa (a, __builtin_offsetof (AState::F, out) + 4 * (usize) k, ot[k], n); sa (a, __builtin_offsetof (AState::F, opv) + 4 * (usize) k, ov[k], n); sa (a, __builtin_offsetof (AState::F, pend) + 4 * (usize) k, pend[k], n); sa (a, __builtin_offsetof (AState::F, pq) + 4 * (usize) k, pq[k], n); }
    }
    for (int k = 0; k < 4; ++k) if (s.run >> k & 1) { sa (a, __builtin_offsetof (AState::F, p) + 4 * (usize) k, h[k].p, n); sa (a, __builtin_offsetof (AState::F, p2) + 4 * (usize) k, h[k].p2, n); for (int i = 0; i < 6; ++i) sa (a, __builtin_offsetof (AState::F, sw) + 24 * (usize) k + 4 * (usize) i, h[k].sw[i], n); for (int i = 0; i < 2; ++i) sa (a, __builtin_offsetof (AState::F, fbm) + 8 * (usize) k + 4 * (usize) i, fbm[k][i], n); }
    // mixer
    F rg[M]; if (s.used & 32) { static const int RA[6] = { 0, 2, 0, 1, 0, 1 }, RB[6] = { 1, 3, 2, 3, 3, 2 }; const F* x = out[RA[s.ring]]; const F* y = out[RB[s.ring]]; const F z = sp (0); const bool bo = (s.run >> RA[s.ring] & 1) && (s.run >> RB[s.ring] & 1); for (int i = 0; i < N; ++i) rg[i] = bo ? x[i] * y[i] * 1.3f : z; }
    const int nch = s.nch; F in[2][2][M]; for (int b = 0; b < 2; ++b) for (int c = 0; c < nch; ++c)
    {
        F* d = in[b][c]; for (int i = 0; i < N; ++i) d[i] = sp (0);
        for (int k = 0; k < 6; ++k) if (s.used >> k & 1) { const usize at = 16 * (usize) k + 4 * (usize) (b * 2 + c); F g = ld (j, __builtin_offsetof (JobF, g0) + at); const F dg = ld (j, __builtin_offsetof (JobF, dg) + at); const F* x = k < 4 ? out[k] : k == 4 ? noise : rg; for (int i = 0; i < N; ++i) { g += dg; d[i] += x[i] * g; } }
    }
    // filters
    F gm[M]; const bool fmf = s.ffs >= 0; if (fmf) { const F q = J (ffa); const F* x = s.ffs == 4 ? noise : out[(int) s.ffs]; for (int i = 0; i < N; ++i) gm[i] = ex2 (q * x[i]); }
    const F rt = J (rt), bA = J (bA), bB = J (bB); F y[2][M];
    for (int f = 0; f < 2; ++f)
    {
        const usize fo = 4 * (usize) f; if (f) for (int c = 0; c < nch; ++c) for (int i = 0; i < N; ++i) in[1][c][i] += in[0][c][i] * rt; if (! (s.fon >> f & 1)) continue;
        if (s.fty[f] <= 15) { const F g = ld (j, __builtin_offsetof (JobF, fg) + fo), dg = ld (j, __builtin_offsetof (JobF, dfg) + fo), dr = ld (j, __builtin_offsetof (JobF, fdrv) + fo), re = ld (j, __builtin_offsetof (JobF, res) + fo), mo = ld (j, __builtin_offsetof (JobF, mor) + fo), cm = ld (j, __builtin_offsetof (JobF, cmp) + fo); for (int c = 0; c < nch; ++c) { const usize zo = __builtin_offsetof (AState::F, z) + 32 * (usize) f + 16 * (usize) c; F z[4]; for (int e = 0; e < 4; ++e) z[e] = la (a, zo + 4 * (usize) e); frun (s.fty[f], z, in[f][c], in[f][c], g, dg, fmf ? gm : nullptr, dr, re, mo, cm, N); for (int e = 0; e < 4; ++e) { const I okz = (z[e] > -1e6f) & (z[e] < 1e6f); sa (a, zo + 4 * (usize) e, sel (okz, z[e], sp (0)), n); } } }
        else for (int l = 0; l < n; ++l)
        {   // the other models, one voice at a time
            auto& z = (*vin[l])[f]; const float dr = j[l]->f.fdrv[f], re = j[l]->f.res[f], mo = j[l]->f.mor[f]; if (j[l]->first) z.reset(); z.set (s.fty[f] - 15, j[l]->hz[f], re, dr, 1, j[l]->fs, mo, 0, N);
            for (int i = 0; i < N; ++i) { if (fmf && ! (i & 3)) z.set (s.fty[f] - 15, j[l]->hz[f] * gm[i][l], re, dr, 1, j[l]->fs, mo, 0, 4); for (int c = 0; c < nch; ++c) { if (c == 0 && z.rs > 0) z.ramp(); float r = (float) z.one (c, in[f][c][i][l]); if (z.type == 26) r *= purr::pw ((float) (1 - z.fb), -.6f); if (c == nch - 1 && z.type >= 23 && z.type <= 28) z.ci = (z.ci + 1) & 2047; if (! (r > -40 && r < 40)) { z.reset(); r = 0; } in[f][c][i][l] = r; } }
        }
    }
    // level, drive and place
    const F ad = J (ad), adg = J (adg), adc = J (adc), t0 = th (.12f * ad), dk = adc * (1 + ad * .9f); for (int c = 0; c < nch; ++c) for (int i = 0; i < N; ++i) { F x = in[0][c][i] * bA + in[1][c][i] * bB; if (s.drv) x = (th (x * adg + .12f * ad) - t0) * dk; if (s.vc == 3) x = sel (fab (x) < 2, x + .18f * x * x - .05f * x * x * x, x); y[c][i] = x; }
    F al = J (al), ar = J (ar), dal = J (dal), dar = J (dar); for (int l = n; l < KW; ++l) al[l] = ar[l] = dal[l] = dar[l] = 0; const F* yr = nch == 1 ? y[0] : y[1]; for (int i = 0; i < N; ++i) { al += dal; ar += dar; const F x = y[0][i] * al, z = yr[i] * ar; float p = 0, q = 0; for (int l = 0; l < KW; ++l) { p += x[l]; q += z[l]; } bL[i] += p; bR[i] += q; }
}
#undef J
#undef A
#undef JK
#undef PUT
#undef AI
} }
