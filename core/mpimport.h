// Reads sound files saved by the KORG multi/poly native plugin (.mpperf) and rebuilds them with MeowPoly's own oscillators, filters and effects.
// The files hold plain numbers in Hz, seconds, cents and percent, stored as protocol buffer messages. Nothing from KORG is included here:
// their wavetables and effects are replaced by ours, and everything that has no match is written to the report.
#pragma once
#include "presets.h"
namespace purr
{
struct Report { Str<100> l[26]; int n = 0; void a (const char* t, const char* u = nullptr) { Str<100> s (t); if (u) s.a (u); for (int i = 0; i < n; ++i) if (seq (l[i].s, s.s)) return; if (n < 26) l[n++] = s; } };
struct Pb   // a message: field numbers with values
{
    const u8* p = nullptr; const u8* e = nullptr;
    explicit operator bool() const { return p != nullptr; }
    static bool vi (const u8*& p, const u8* e, unsigned long long& v) { v = 0; for (int s = 0; s < 64 && p < e; s += 7) { const u8 b = *p++; v |= (unsigned long long) (b & 127) << s; if (! (b & 128)) return true; } return false; }
    // walks one field: number, kind, contents
    static bool step (const u8*& q, const u8* e, int& f, int& w, Pb& s, unsigned long long& v)
    {
        unsigned long long t; if (q >= e || ! vi (q, e, t)) return false; f = (int) (t >> 3); w = (int) (t & 7); v = 0; if (f < 1) return false;
        if (w == 0) return vi (q, e, v); if (w == 1) { if (e - q < 8) return false; s.p = q; s.e = q + 8; q += 8; return true; } if (w == 5) { if (e - q < 4) return false; s.p = q; s.e = q + 4; q += 4; return true; }
        if (w == 2) { if (! vi (q, e, v) || v > (unsigned long long) (e - q)) return false; s.p = q; s.e = q + v; q += v; return true; } return false;
    }
    Pb at (int n, int idx = 0) const { const u8* q = p; int f, w; Pb s; unsigned long long v; if (p) while (step (q, e, f, w, s, v)) if (f == n && w == 2 && ! idx--) return s; return Pb(); }
    int count (int n) const { const u8* q = p; int f, w, c = 0; Pb s; unsigned long long v; if (p) while (step (q, e, f, w, s, v)) c += f == n && w == 2; return c; }
    unsigned long long raw (int n) const { const u8* q = p; int f, w; Pb s; unsigned long long v, r = 0; if (p) while (step (q, e, f, w, s, v)) if (f == n && w == 0) r = v; return r; }
    float flt (int n) const { const u8* q = p; int f, w; Pb s; unsigned long long v; float r = 0; if (p) while (step (q, e, f, w, s, v)) if (f == n && w == 5) memcpy (&r, s.p, 4); return r > -1e9f && r < 1e9f ? r : 0; }
    int zz (int n) const { const unsigned long long v = raw (n); return (int) ((v >> 1) ^ (0ull - (v & 1))); }
    // parameters are small messages with the value in field 1 and modulation in field 2
    float F (int n) const { return at (n).flt (1); } int I (int n) const { return at (n).zz (1); } bool B (int n) const { return at (n).raw (1) != 0; } Pb mods (int n) const { return at (n).at (2); }
    template <int N> void str (int n, Str<N>& o) const { const Pb s = at (n); o.clr(); for (const u8* q = s.p; q && q < s.e; ++q) if (*q > 31 && *q < 127 && *q != '|' && *q != '"') o.c ((char) *q); }
};

struct MpIn
{
    Patch& P; Report& R; float mk[4] {}; int slot[NL] {};
    // sources. Returns -1 when MeowPoly has nothing like it
    static int src (const Pb& s) { const int t = (int) s.raw (1), o = (int) s.raw (2); if (! t) return 0; if (t == 1 || t == 128) return S_MW; if (t == 258) return S_PB; if (t == 259 || t == 260) return S_AT; if (t == 266) return S_KEY; if (t == 267 || t == 268) return S_VEL; if (t == 275 || t == 276 || t == 273 || t == 274) return S_RND; if (t == 277) return S_ONE; if (t == 314 || t == 315) return o == 0 ? S_PX : o == 1 ? S_PY : -1; if (t >= 403 && t <= 406) return S_M1 + t - 403;
        if (t >= 20000 && t < 20003) return S_KEY; if (t == 20003) return S_E1; if (t == 20004) return S_E2; if (t == 20005) return S_E4; if (t >= 20006 && t <= 20010) return S_L1 + t - 20006; if (t >= 20011 && t <= 20014) return S_P1 + t - 20011; return -1; }
    void put (int l, int s, int tgt, float am, int via) { if (fab (am) < .003f) return; float* m = P.p + l * NP + P_MTX; if (slot[l] >= NSLOT) { R.a ("More than 48 modulation routes on one layer, the rest is left out"); return; } float* r = m + 4 * slot[l]++; r[0] = (float) s; r[1] = (float) (tgt + 1); r[2] = cl (am, -1, 1); r[3] = (float) via; }
    // all routes of one control. unit turns their amount into our value. The control itself must be set first
    void route (int l, int k, const Pb& list, float unit, const char* nm)
    {
        const PDef& D = tab().d[k]; const float v = P.p[l * NP + k], n0 = toN (D, v); for (int i = 0; i < list.count (1); ++i)
        {
            const Pb m = list.at (1, i), a = m.at (2); const float in = (a.flt (4) + (float) a.zz (2)) * unit; if (fab (in) < 1e-6f) continue; const int s = src (m.at (1)), via = src (m.at (3)); if (s == 0) continue; if (s < 0 || via < 0) { R.a ("Modulation source without a match, route left out: ", nm); continue; }
            float am = D.curve == LIN || D.curve == INT ? in / (D.hi - D.lo) : toN (D, cl (v + in, D.lo, D.hi)) - n0; if (s >= S_M1 && s < S_M1 + 8 && n0 > .97f && am >= 0) { am = -in / (D.hi - D.lo); R.a ("Turning this macro up closes the control, as the other way had no room: ", nm); } put (l, s, k, am, via);
        }
    }
    static float beats (int n) { static const float b[26] = { 4, 2, 1.33333f, 1, .66667f, .5f, .33333f, .25f, .16667f, .125f, .375f, .75f, 0, 1.5f, 3, 2.66667f, 6, 8, 16, .08333f, 0, .1875f, 12, 5.33333f, 10.66667f, .09375f }; return n >= 0 && n < 26 ? b[n] : 1; }
    static int div (float b) { int k = 8; float d = 1e9f; for (int i = 0; i < 18; ++i) { const float x = fab (lg2 (mx (b, 1e-4f) / DIVB[i])); if (x < d) { d = x; k = i; } } return k; }
    void knob (float* r, const char* key, float v) { const auto& s = modSpec (rnd (r[0])); for (int i = 0; i < s.np; ++i) if (seq (s.ps[i].key, key)) r[R_P + i] = specN (s.ps[i], cl (v, s.ps[i].mn, s.ps[i].mx)); }
    float* module (int l, int i, const char* ty) { float* r = P.p + l * NP + P_INS + i * RN; for (int k = 1; k <= mods().n; ++k) if (seq (modSpec (k).type, ty)) { r[R_TYPE] = (float) k; r[R_ON] = 1; modDefaults (r); return r; } return nullptr; }

    void osc (int l, int o, const Pb& O, float cents)
    {
        float* q = P.p + l * NP + P_OSC + o * ON_; const int b = P_OSC + o * ON_; const Pb C = O.at (6), pt = O.at (2); q[O_ON] = C.B (1); q[O_LVL] = cl (C.F (2) / 100, 0, 1); q[O_PAN] = cl (C.F (5) / 100, -1, 1); q[O_AB] = cl (C.F (6) / 100, 0, 1);
        float ct = pt.F (3) + cents; float mul = 1.f / 100, det = 0; const int ty = O.I (1); q[O_SHAPE] = 0; q[O_TONE] = .5f;
        if (ty <= 1)
        {
            const Pb V = O.at (3); const int w = V.I (1); static const int W[11] = { 0, 1, 3, 6, 6, 7, 2, 5, 4, 5, 8 }; const float m = V.F (2) / 100, bl = V.F (3) / 100, lv = V.F (6) / 100; q[O_TYPE] = 0; q[O_WAVE] = (float) W[icl (w, 0, 10)];
            if (w == 1 || w == 2 || w == 9) { q[O_SHAPE] = cl (fab (.5f - m) / .47f, 0, 1); mul = (m < .5f ? -1.f : 1.f) / 47; } else if (w == 6) { q[O_SHAPE] = cl (fab (.5f - m) / .485f, 0, 1); mul = (m < .5f ? -1.f : 1.f) / 48.5f; }
            if (w == 2 || (w >= 7 && w <= 9)) q[O_TONE] = cl (bl, 0, 1); if (w == 3) { q[O_SHAPE] = cl (m, 0, 1); q[O_TONE] = 0; }
            if (w == 4 || w == 5) { det = V.F (5); q[O_TONE] = tone (det); ct -= det * .5f; if (w == 5) q[O_SHAPE] = cl ((1 - lv) * .5f, 0, 1); else if (lv < .5f) q[O_WAVE] = 0; const Pb ml = V.mods (5); for (int i = 0; i < ml.count (1); ++i) { const Pb x = ml.at (1, i); const int s = src (x.at (1)); if (s > 0) put (l, s, b + O_TONE, tone (cl (det + x.at (2).flt (4), 0, 25)) - tone (det), imx (0, src (x.at (3)))); } }
            if (w != 4 && w != 5 && w && w != 10) route (l, b + O_SHAPE, V.mods (2), mul, "wave shape"); if (w == 2 || (w >= 7 && w <= 9)) route (l, b + O_TONE, V.mods (3), .01f, "wave blend");
        }
        else if (ty == 2) { const Pb D = O.at (4), T = D.at (1); q[O_TYPE] = 1; q[O_WAVE] = 0; q[O_SHAPE] = cl (T.F (3) / 100, 0, 1); route (l, b + O_SHAPE, T.mods (3), .01f, "table position"); const int m = D.I (11); q[O_SUB] = m == 1 || m == 2 ? 3 : m == 3 ? 1 : m == 5 || m == 14 ? 2 : m == 6 || m == 7 || m == 15 || m == 16 ? 4 : 0; q[O_TONE] = cl (D.F (12) / 100, 0, 1); if (C.B (1)) R.a ("KORG wavetables are not copied: pick one of ours, or load your own WAV, in the oscillators set to Table"); }
        else { const Pb S = O.at (5); const int s = S.I (1); q[O_TYPE] = 2; q[O_WAVE] = (float) (s == 29 ? 4 : s == 30 || s == 31 ? 5 : s >= 7 && s <= 9 ? 0 : s >= 36 && s <= 38 ? 10 : s == 2 ? 2 : s == 99 ? 3 : s == 21 || s == 22 ? 2 : 11); q[O_SUB] = S.I (6) == 1; q[O_SHAPE] = cl (S.F (2) / 100, 0, 1); route (l, b + O_SHAPE, S.mods (2), .01f, "shaper gain"); if (C.B (1) && s != 29 && s != 99 && S.F (2) >= .5f) R.a ("Shaper curves are ours, the closest one was picked"); if (s >= 7 && s <= 9 && S.I (6) == 0 && S.F (2) < .5f && ! S.mods (2).count (1)) { q[O_TYPE] = 0; q[O_WAVE] = 9; q[O_SHAPE] = 0; } }
        ct += (float) pt.I (2) * 100; float oc = (float) pt.I (1); while (ct > 1250) { ct -= 1200; ++oc; } while (ct < -1250) { ct += 1200; --oc; } if (oc < -3 || oc > 3) R.a ("An oscillator is more than 3 octaves away, moved closer"); q[O_OCT] = cl (oc, -3, 3); const float se = flo (ct / 100 + .5f); q[O_SEMI] = cl (se, -12, 12); q[O_FINE] = cl (ct - se * 100, -100, 100);
        route (l, b + O_LVL, C.mods (2), .01f, "oscillator level"); route (l, b + O_PAN, C.mods (5), .01f, "oscillator pan"); route (l, b + O_AB, C.mods (6), .01f, "filter A/B");
        const Pb pm = pt.mods (3); for (int i = 0; i < pm.count (1); ++i) { const Pb m = pm.at (1, i); const float c = m.at (2).flt (4); if (fab (c) < .01f) continue; const int s = src (m.at (1)), v = src (m.at (3)); if (s <= 0 || v < 0) { R.a ("Modulation source without a match, route left out: ", "oscillator pitch"); continue; } if (fab (c) <= 200) put (l, s, b + O_FINE, c / 200, v); else put (l, s, b + O_SEMI, c / 2400, v); }
    }
    static float tone (float cents) { return cl (sq (mx (0, (ex2 (cents / 1200) - 1) / .03f)), 0, 1); }
    void filter (int l, int k, const Pb& F)
    {
        float* q = P.p + l * NP + P_FLT + k * FN_; const int b = P_FLT + k * FN_; q[F_ON] = F.B (2); int f = 0, w; { const u8* c = F.p; int n; Pb s; unsigned long long v; if (c) while (Pb::step (c, F.e, n, w, s, v)) if (n >= 10) f = n; } if (! f) { q[F_ON] = 0; return; } const Pb X = F.at (f);
        static const signed char M[49] = { 0,0,0,0,0,0,0,0,0,0, 7,11,7,8,9,10,11,12,13,14,15,4,3,1, 0,0,1,5,3,4,1,12,13,7,8,9,10,11,12,13,14,15,0,2, 0,0,0,0,15 }; q[F_TYPE] = (float) M[icl (f, 0, 48)]; if (f == 27 && X.B (3)) q[F_TYPE] = 6; if ((f == 31 || f == 32) && F.B (2)) R.a ("Ladder high and band pass filters became our clean 24 dB ones");
        const bool deep = f >= 33 && f != 42 && f != 43; const Pb C = deep ? X.at (1).at (1) : X.at (1); q[F_CUT] = cl (C.F (2), tab().d[b + F_CUT].lo, tab().d[b + F_CUT].hi); q[F_RES] = cl (C.F (3) / 100, 0, 1); q[F_DRV] = .15f * cl (C.F (1) / 100, 0, 1); if (f == 27) q[F_MORPH] = cl (X.F (2) / 100, 0, 1); else if (f == 41 || f == 48) { q[F_MORPH] = cl (X.at (1).F (2) / 100, 0, 1); if (F.B (2)) R.a ("The multi filter mix became our Multi Morph filter"); }
        auto amt = [&] (int n) { return C.at (n).at (1).at (2).flt (4); }; q[F_KEY] = cl (amt (6) / 60, tab().d[b + F_KEY].lo, tab().d[b + F_KEY].hi); q[F_LFO] = cl (amt (7) / 60, -1, 1); if (fab (amt (7)) > 60) R.a ("Filter LFO amount is over 5 octaves, limited"); q[F_ENV] = cl (amt (8) / 120, -1, 1); const Pb vl = C.at (8).at (2); for (int i = 0; i < vl.count (1); ++i) { const Pb m = vl.at (1, i); const int s = src (m.at (1)); if (s > 0) put (l, S_E1 + k, b + F_CUT, m.at (2).flt (4) / (tab().d[b + F_CUT].hi - tab().d[b + F_CUT].lo), s); }
        if (q[F_ON] > .5f) { route (l, b + F_CUT, C.mods (2), 1, "filter cutoff"); route (l, b + F_RES, C.mods (3), .01f, "filter resonance"); }
    }
    void env (int l, int k, const Pb& A) { float* q = P.p + l * NP + P_ENV + k * EN_; q[E_ATT] = cl (A.F (1), 0, 20); q[E_DEC] = cl (A.F (2), 0, 30); q[E_SUS] = cl (A.F (3) / 100, 0, 1); q[E_REL] = cl (A.F (4), 0, 30); q[E_CRV] = cl (A.F (6) * .08f, 0, 1); q[E_DLY] = cl (A.F (11), 0, 10); q[E_HLD] = cl (A.F (12), 0, 10); q[E_LOOP] = A.B (14); q[E_VEL] = 0; for (int f : { 1, 2, 3, 4 }) if (A.mods (f).count (1)) R.a ("Velocity or other sources moving envelope times were left out"); }
    void lfo (int l, int k, const Pb& A)
    {
        float* q = P.p + l * NP + P_LFO + k * LN_; static const u8 S[19] = { 0, 2, 3, 4, 1, 9, 7, 8, 3, 0, 0, 2, 2, 5, 5, 5, 6, 6, 6 }; const int w = icl (A.I (1), 0, 18); q[L_SHP] = S[w]; if (A.at (10).B (1)) { q[L_SYNC] = 1; q[L_RATE] = (float) div (beats (A.at (10).I (2)) * (float) imx (1, A.at (10).I (3))) / 17; } else { q[L_SYNC] = 0; q[L_RATE] = cl (lg2 (mx (.02f, A.F (2)) / .02f) / 11.5507f, 0, 1); }
        q[L_FADE] = cl (A.F (8) + A.F (7), 0, 10); q[L_PHS] = fr (A.F (6) / 360 + 1); q[L_KEY] = A.B (11) && A.I (13) == 1 ? 0.f : 1.f; q[L_SKEW] = .5f;
    }
    void fx (int l, const Pb& rack, float bpm)
    {
        float* q = P.p + l * NP; for (int i = 0; i < rack.count (1); ++i)
        {
            const Pb E = rack.at (1, i), id = E.at (3), D = E.at (4); const Pb C = D.at (1); const float wet = fab (C.F (2)) / 100; if (! C.B (1) || wet < .005f || ! id.p || id.e - id.p != 16) continue; Str<40> nm; E.str (1, nm);
            auto tm = [&] (float sec, bool syn, int base, float times) { return syn ? beats (base) * mx (times, .25f) : -mx (sec, .001f); };   // beats, or minus seconds
            auto echo = [&] (float a, float b, float fb, float hd, float ld, float sat, int mode)
            {
                float* r = module (l, 1, "delay"); if (! r) return; auto one = [&] (float t, const char* sy, const char* ms) { static const char* const L_ = "Hz|1/1|1/2|1/2D|1/2T|1/4|1/4D|1/4T|1/8|1/8D|1/8T|1/16|1/32"; (void) L_; const auto& s = modSpec (rnd (r[0])); if (t > 0) { int hit = 0; for (int j = 0; j < s.np; ++j) if (seq (s.ps[j].key, sy) && s.ps[j].items) for (int z = 1; z < s.ps[j].nItems; ++z) { const float w = word (s.ps[j].items[z]); if (w > 0 && fab (w / t - 1) < .02f) hit = z; } if (hit) { knob (r, sy, (float) hit); return; } R.a ("A delay time has no note length here, set in milliseconds at the tempo of the file"); t = -t * 60 / bpm; } knob (r, sy, 0); knob (r, ms, -t * 1000); if (-t > 2) R.a ("A delay is longer than 2 seconds, shortened"); };
                knob (r, "mode", (float) mode); one (a, "syncl", "timel"); one (b, "syncr", "timer"); knob (r, "fb", fb / 100); knob (r, "hc", 20000 * ex2 (-hd / 100 * 4)); knob (r, "lc", 20 * ex2 (ld / 100 * 5)); knob (r, "sat", sat / 100); knob (r, "wow", mode == 2 ? .15f : 0); knob (r, "mix", wet);
            };
            switch (id.p[12])
            {
                case 0x0e: if (float* r = module (l, 0, "comp")) { knob (r, "thr", D.F (9)); knob (r, "ratio", D.F (8)); knob (r, "att", D.F (11)); knob (r, "rel", D.F (12)); knob (r, "knee", D.F (10)); knob (r, "makeup", D.F (14)); knob (r, "mix", wet); } break;
                case 0x0d: { const float hz = D.at (10).at (1).at (1).at (1).F (1); q[P_MODT] = 1; q[P_MODR] = cl (lg2 (mx (hz, .03f) / .03f) / 8, 0, 1); q[P_MODD] = cl (D.F (9) / 100, 0, 1); q[P_MODF] = 0; q[P_MODM] = cl (wet, 0, 1); break; }
                case 0x3c: q[P_MODT] = 2; q[P_MODR] = .55f; q[P_MODD] = cl (D.F (2) / 100, 0, 1); q[P_MODF] = 0; q[P_MODM] = cl (wet, 0, 1); break;
                case 0x4c: { const Pb T = D.at (12); const float t = tm (T.F (1), T.I (2) != 0, T.I (4), T.F (5)); echo (t, t, D.F (11) * D.at (13).F (3) / 100, D.F (8), D.F (9), D.F (10) * .5f, 2); if (D.at (14).F (1) > -60 || D.at (15).F (1) > -60) R.a ("Only the first head of the tape echo is copied"); break; }
                case 0x48: { const Pb A = D.at (9), B_ = D.at (10); const bool s = D.I (7) != 0; echo (tm (A.F (1), s, A.I (3), A.F (4)), tm (B_.F (1), s, B_.I (3), B_.F (4)), .5f * (A.F (2) + B_.F (2)), D.F (4), D.F (5), 0, D.I (3) == 1 ? 1 : 3); break; }
                case 0x2e: { const Pb A = D.at (5), B_ = D.at (6); const bool s = D.I (10) != 0; echo (tm (A.F (4), s, A.I (11), A.F (12)), tm (B_.F (4), s, B_.I (11), B_.F (12)), .5f * (A.F (3) + B_.F (3)), .5f * (A.F (6) + B_.F (6)), .5f * (A.F (7) + B_.F (7)), 0, 3); R.a ("The four band delay became a two sided delay (bands 2 and 3)"); break; }
                default: R.a ("Effect without a match yet, left out: ", nm.s);
            }
        }
        const Pb eq = rack.at (2); if (eq.B (1) && (fab (eq.F (3)) + fab (eq.F (5)) + fab (eq.F (6)) > .1f)) R.a ("The small three band EQ of a layer was left out");
    }
    static float word (const char* t) { float a = 0, b = 0; while (*t >= '0' && *t <= '9') a = a * 10 + (float) (*t++ - '0'); if (*t != '/') return 0; ++t; while (*t >= '0' && *t <= '9') b = b * 10 + (float) (*t++ - '0'); if (b < 1) return 0; float w = 4 * a / b; while (*t == ' ') ++t; if (*t == 'D' || *t == 'd' || *t == '.') w *= 1.5f; else if (*t == 'T' || *t == 't') w *= 2.f / 3; return w; }
    void motion (int l, const Pb& Q)
    {
        float* q = P.p + l * NP; if (! Q.B (7)) return; const Pb G = Q.at (4), T = G.at (21), S = T.at (1); q[P_MON] = 1; q[P_MSYNC] = 0; const int en = icl (S.I (3) + 1, 1, NSTEP); const Pb s0 = T.at (2, 0); q[P_MRATE] = (float) div (beats (s0.I (2)) * (float) imx (1, s0.I (3))); bool same = true, rest = false; for (int i = 0; i < en; ++i) { const Pb s = T.at (2, i); same &= s.I (2) == s0.I (2) && s.I (3) == s0.I (3); rest |= s.I (1) != 0; } if (! same) R.a ("Motion steps of different lengths: all steps use the length of the first one"); if (rest) R.a ("Rest and gate steps of the motion sequence play as normal steps");
        q[P_MLEN] = 1; P.st[l][0][0] = 1; int abc = 2; for (int i = 0; i < G.count (22); ++i)
        {
            const Pb V = G.at (22, i), c = V.at (1); const int n = icl (c.I (3) + 1, 1, NSTEP), lp = icl (c.I (4) + 1, 1, n); Pb L_; int a = -1; if ((L_ = V.at (56))) a = 1; else if ((L_ = V.at (57))) { if (abc < NLANE) a = abc++; } else if (V.at (61)) { R.a ("The shape lane of the motion sequence was left out"); continue; } if (a < 0) continue;
            q[P_MLEN + a] = (float) n; q[P_MFR + a] = (float) lp; for (int s = 0; s < n; ++s) { const Pb t = L_.at (1, s); P.st[l][a][s] = a == 1 ? cl (flo ((float) t.I (1) + t.F (2) / 100 + .5f) / 24, -1, 1) : cl (t.F (2) / 100, -1, 1); } if (c.I (7)) R.a ("A motion lane plays back and forth: check Direction on the MOTION page");
        }
    }
    void layer (int l, const Pb& T, float bpm)
    {
        float* q = P.p + l * NP; const Pb I = T.at (10), C = I.at (1), G = I.at (2), M = G.at (3).at (3); q[P_LON] = C.B (10) && ! C.B (1); { const Pb o = C.at (5); q[P_LVOL] = ex2 (cl (o.F (1), -100, 6) / 6.0206f); q[P_LPAN] = cl (o.F (2) / 100, -1, 1); const Pb kz = C.at (13).at (1), vz = C.at (14).at (1); if (kz) { q[P_KLO] = (float) icl (kz.I (1), 0, 127); q[P_KHI] = (float) icl (kz.I (2), 0, 127); } if (vz) { q[P_VLO] = (float) icl (vz.I (1), 1, 127); q[P_VHI] = (float) icl (vz.I (2), 1, 127); } }
        if (q[P_LON] < .5f) return; if (! M) { q[P_LON] = 0; return; }
        { const Pb s = C.at (6, 0); float db = mx (-100, s.F (1)); const Pb ml = s.mods (1); for (int i = 0; i < ml.count (1); ++i) { const int k = (int) ml.at (1, i).at (1).raw (1) - 403; if (k >= 0 && k < 4) db += ml.at (1, i).at (2).flt (4) * mk[k]; } q[P_RSND] = cl (sq (ex2 (mn (db, 0) / 6.0206f)), 0, 1); if (db < -90) q[P_RSND] = 0; }
        const Pb pi = M.at (11), os = M.at (12), fl = M.at (13), am = M.at (15), co = M.at (1); q[P_TRN] = (float) icl (I.I (5) * 12 + G.I (16) * 12 + G.I (11) + pi.I (1) * 12 + pi.I (2) + co.I (3), -36, 36); const float cents = I.F (6) + pi.F (3) + os.F (24); for (int o = 0; o < NOSC; ++o) osc (l, o, os.at (1, o), cents);
        { const Pb n = os.at (2), c = n.at (1); q[P_NLVL] = c.B (1) ? cl (c.F (2) / 100, 0, 1) : 0; q[P_NPAN] = cl (c.F (5) / 100, -1, 1); q[P_NAB] = cl (c.F (6) / 100, 0, 1); const float hz = n.F (4); q[P_NCOL] = hz > 0 && hz < 12000 ? cl (lg2 (mx (hz, 20) / 12000) / 6, -1, 0) : 0; if (c.B (1)) route (l, P_NLVL, c.mods (2), .01f, "noise level"); }
        { const Pb r = os.at (3), c = r.at (1); q[P_RLVL] = c.B (1) ? cl (c.F (2) / 100, 0, 1) : 0; q[P_RPAN] = cl (c.F (5) / 100, -1, 1); q[P_RAB] = cl (c.F (6) / 100, 0, 1); const int a = r.I (5), b = r.I (6); static const u8 A[6] = { 0, 2, 0, 1, 0, 1 }, B_[6] = { 1, 3, 2, 3, 3, 2 }; for (int i = 0; i < 6; ++i) if ((A[i] == a && B_[i] == b) || (A[i] == b && B_[i] == a)) q[P_RSRC] = (float) i; if (c.B (1)) route (l, P_RLVL, c.mods (2), .01f, "ring level"); }
        { const Pb s = os.at (11); if (s.B (1)) { auto y = [&] (int o, int m) { q[P_OSC + o * ON_ + O_HSYN] = (float) (m + 1); }; if (s.I (2) == 0) { y (1, 0); y (2, 0); y (3, 0); } else { if (s.B (3)) y (1, 0); if (s.B (4)) y (3, 2); } } const Pb x = os.at (12); if (x.B (1)) { auto y = [&] (int o, int m, float c) { const int b = P_OSC + o * ON_; q[b + O_FMS] = (float) (m + 1); q[b + O_FMA] = cl ((ex2 (c / 1200) - 1) / 9, 0, 1); }; const float a = x.F (4), b = x.F (6); if (x.I (2) == 0) { y (1, 0, a); y (2, 0, a); y (3, 0, a); } else { y (1, 0, a); y (3, 2, b); } R.a ("Cross modulation bends in a different curve here, check its depth"); } }
        q[P_DRIFT] = cl (os.F (25) / 10, 0, 1); { const Pb v = co.at (13); q[P_VARI] = cl ((v ? v.F (11) : 100.f) / 100 * .6f, 0, 2); }
        q[P_FROUTE] = fl.raw (1) == 1 ? 1.f : 0.f; q[P_FBAL] = .5f; if (fl.raw (1) > 2) R.a ("Special filter routing became side by side"); for (int k = 0; k < 2; ++k) filter (l, k, fl.at (2, k)); { const Pb m = M.at (16); for (int k = 0; k < m.count (1); ++k) if (fab (m.at (1, k).F (3)) > 1) { q[P_FFMS] = (float) icl (m.at (1, k).I (1) + 1, 1, 4); q[P_FFMA] = cl (m.at (1, k).F (3) / 7200, 0, 1); R.a ("Audio speed filter movement is scaled by feel, check its depth"); } }
        for (int i = 0; i < co.count (1); ++i) { const Pb m = co.at (1, i); if (m.at (23)) { const int k = i - 3; if (k >= 0 && k < 3) env (l, k == 2 ? 3 : k, m.at (23)); } else if (m.at (10)) { const int k = i - 6; if (k >= 0 && k < 5) lfo (l, k, m.at (10)); } else if (m.at (60).at (2).p && m.at (60).at (1).raw (1)) R.a ("Mod processors were left out"); }
        env (l, 2, M.at (14)); q[P_ALVL] = cl (am.F (1) / 100, 0, 1) * .8f; q[P_AVEL] = cl (am.F (2) / 100, 0, 1); q[P_LAMP] = cl (fab (am.at (4).at (1).at (2).flt (4)) / 100, 0, 1); { const float k = am.at (3).at (1).at (2).flt (4); if (fab (k) > .5f) put (l, S_KEY, P_ALVL, k / 200, 0); } route (l, P_ALVL, am.mods (1), .008f, "amp level"); q[P_ADRV] = cl (M.at (17).F (1) / 100 * .6f, 0, 1); { const Pb po = co.at (21).at (1); q[P_APAN] = cl (po.F (2) / 100, -1, 1); if (po.B (1)) put (l, S_RND, P_APAN, .5f, 0); }
        q[P_BEND] = (float) icl (pi.I (7), 0, 24); { const Pb a = pi.at (5), b = pi.at (6); q[P_LPIT] = cl (a.at (1).at (2).flt (4) / 6000, -1, 1); q[P_LPITW] = 0; const Pb ml = a.at (2); for (int i = 0; i < ml.count (1); ++i) { const Pb m = ml.at (1, i); if (src (m.at (1)) == S_MW) q[P_LPITW] = cl (m.at (2).flt (4) / 6000, 0, 1); } q[P_E4P] = cl (b.at (1).at (2).flt (4) / 6000, -1, 1); const Pb mb = b.at (2); for (int i = 0; i < mb.count (1); ++i) if (src (mb.at (1, i).at (1)) == S_VEL && fab (mb.at (1, i).at (2).flt (4)) > 1) put (l, S_VEL, P_E4P, .5f * mb.at (1, i).at (2).flt (4) / 6000, 0); }
        { const Pb p = pi.at (9); q[P_GTIME] = p.B (1) ? cl (p.F (5), 0, 5) : 0; const int t = p.I (3); q[P_GTYPE] = t == 0 ? 1.f : t == 1 ? 0.f : 2.f; q[P_GLEG] = p.B (2); }
        { const Pb v = G.at (5); const int m = v.I (1); q[P_VMODE] = m == 1 ? (v.B (21) ? 2.f : 1.f) : 0.f; if (m == 2) R.a ("Duo mode plays as Poly"); const int u = imx (1, v.I (31)); if (u > 8) R.a ("Unison of more than 8 voices is limited to 8"); q[P_UNI] = (float) imn (u, 8); q[P_UDET] = cl (v.F (32), 0, tab().d[P_UDET].hi); q[P_UTHK] = cl (v.F (35) / 100, 0, 1); q[P_USPR] = cl (v.F (34) / 100, 0, 1);
          if (v.B (42) && P.p[GB + G_CHD] < .5f) { int lo = 999, n[8], k = 0; const Pb c = v.at (41); for (int i = 0; i < c.count (4) && i < 8; ++i) { const int x = c.at (4, i).I (1); if (x >= 0) { n[k++] = x; lo = imn (lo, x); } } int j = 0; for (int i = 0; i < k; ++i) if (n[i] > lo && n[i] - lo <= 24 && j < NCHN) P.p[GB + G_CN + j++] = (float) (n[i] - lo); if (j) { P.p[GB + G_CHD] = C_MINE; R.a ("The chord of a layer now plays on all layers"); } } }
        motion (l, M.at (19)); fx (l, G.at (4), bpm); q[P_LVOL] *= ex2 (cl (G.F (14), -60, 12) / 6.0206f);
    }
    void global (const Pb& F)
    {
        float* g = P.p + GB; const float bpm = F.F (11); if (bpm >= 20) g[G_BPM] = cl (bpm, def (GB + G_BPM).lo, def (GB + G_BPM).hi);
        for (int i = 0; i < 4; ++i) { mk[i] = F.at (20, i + 3).F (2) / 100; g[G_MAC + i] = cl (mk[i], 0, 1); if (mk[i] < -.01f) R.a ("A mod knob stood below the middle: macros here start at zero"); }
        const int nt = F.count (2); bool solo = false; for (int i = 0; i < imn (nt, 4); ++i) solo |= F.at (2, i).at (10).at (1).B (2); for (int l = 0; l < NL; ++l) { if (l < nt && F.at (2, l).at (10)) layer (l, F.at (2, l), mx (bpm, 20)); else P.p[l * NP + P_LON] = 0; if (solo && ! F.at (2, l).at (10).at (1).B (2)) P.p[l * NP + P_LON] = 0; }
        // shared reverb
        g[G_REVM] = 0; for (int i = 0; i < nt; ++i) { const Pb a = F.at (2, i).at (13); if (! a || g[G_REVM] > 0) continue; const Pb e = a.at (3).at (1, 0), D = e.at (4), id = e.at (3); if (! id.p || id.e - id.p != 16 || ! D.at (1).B (1)) continue; g[G_REVT] = 6; g[G_REVM] = .5f; if (id.p[12] == 0x34) { g[G_REVP] = cl (D.F (4), 0, .25f); g[G_REVS] = cl (D.F (8) / 100, 0, 1); g[G_REVD] = cl (1 - D.F (9) / 100, .1f, 1); g[G_REVMOD] = cl (D.F (13) / 100, 0, 1); } R.a ("The reverb is ours, set to the same size, damping and gap"); }
        for (int k = 0; k < EQN; ++k) g[G_EQ + k * QN_ + Q_ON] = 0; { const Pb a = F.at (10, 0); g[G_VOL] = cl (.75f * ex2 (cl (a.F (3), -60, 2.4f) / 6.0206f), 0, 1); const Pb r = a.at (4); for (int i = 0; i < r.count (1); ++i) { const Pb e = r.at (1, i), id = e.at (3), D = e.at (4); if (! id.p || id.e - id.p != 16 || ! D.at (1).B (1)) continue; if (id.p[12] != 0x36) { Str<40> nm; e.str (1, nm); R.a ("Effect without a match yet, left out: ", nm.s); continue; } g[G_EQON] = 1; g[G_VOL] = cl (g[G_VOL] * ex2 (cl (D.F (2), -24, 6) / 6.0206f), 0, 1); for (int k = 0; k < imn (4, D.count (3)); ++k) { const Pb b = D.at (3, k); float* q = g + G_EQ + k * QN_; static const u8 T[5] = { 0, 1, 2, 3, 4 }; const int t = icl (b.I (3), 0, 4); if (! b.B (2) || (t < 3 && fab (b.F (6)) < .05f)) continue; q[Q_ON] = 1; q[Q_TY] = T[t]; q[Q_F] = cl (69 + 12 * lg2 (mx (b.F (4), 20) / 440), def (GB + G_EQ + Q_F).lo, def (GB + G_EQ + Q_F).hi); q[Q_G] = t < 3 ? cl (b.F (6), -18, 18) : 0; q[Q_Q] = cl (b.F (5), def (GB + G_EQ + Q_Q).lo, def (GB + G_EQ + Q_Q).hi); q[Q_DY] = 0; } } }
        // physics pad
        { const Pb k = F.at (21); if (k.B (19)) { const bool cn = k.at (22).B (1); g[G_PTX] = cl (k.F (2) / 100, -1, 1); g[G_PTY] = cl (k.F (3) / 100, -1, 1); g[G_PX] = cl (k.F (cn ? 15 : 4), 0, 1); g[G_PY] = cl (k.F (cn ? 16 : 5), 0, 1); g[G_PBUMP] = cl (k.F (6) / 100, -1, 1); g[G_PFR] = cl (k.F (7) / 100, 0, 1); g[G_PLDIR] = fr (k.F (17) / 360); g[G_PLF] = cl (k.F (18) / 100, 0, 1); g[G_PLON] = cn; g[G_PHOLD] = k.B (21); } }
        { const Pb r = F.at (24); if (r.B (1)) g[G_ROT] = r.I (2) == 3 ? 2.f : r.I (3) >= 2 ? 3.f : 1.f; const Pb a = F.at (25).at (10); if (a.B (2)) { static const u8 M[8] = { 0, 1, 2, 2, 3, 5, 0, 4 }, T[8] = { 8, 11, 12, 14, 15, 16, 16, 9 }; const int m = icl (a.I (18), 0, 7); g[G_ARP] = 1; g[G_ARPM] = M[m]; g[G_ARPO] = (float) icl (a.I (13) + 1, 1, 4); g[G_ARPG] = cl (a.F (7) / 100, .05f, 1); g[G_ARPL] = a.B (4); g[G_ARPR] = T[icl (a.I (20), 0, 7)]; if (m == 6) R.a ("The arp pattern was left out, it plays Up"); } }
        // both synths sum differently: bring the whole sound to a sane level, keeping the balance between layers
        float top = .2f; int on = 0; for (int l = 0; l < NL; ++l) { const float* q = P.p + l * NP; if (q[P_LON] < .5f) continue; ++on; float s = 0; for (int o = 0; o < NOSC; ++o) if (q[P_OSC + o * ON_] > .5f) s += q[P_OSC + o * ON_ + O_LVL] * q[P_OSC + o * ON_ + O_LVL]; top = mx (top, sq (s) * q[P_ALVL] * q[P_LVOL]); } const float k = .75f / (top * sq ((float) imx (1, on))); for (int l = 0; l < NL; ++l) { float& v = P.p[l * NP + P_LVOL]; v = cl (v * k, 0, 1); }
        int vo = 0; for (int l = 0; l < NL; ++l) if (P.p[l * NP + P_LON] > .5f) vo += rnd (P.p[l * NP + P_UNI]); g[G_POLY] = cl ((float) (vo * 6), 24, def (GB + G_POLY).hi); if (vo > 10) { Str<20> s; s.i (vo); R.a ("This sound is heavy. Voices for one key: ", s.s); }
    }
};
// reads a file. Returns nullptr when it worked, or a sentence that says what is wrong
inline const char* readMultiPoly (const u8* d, int n, Patch& P, Report& R)
{
    auto u32_ = [] (const u8* q) { return (unsigned) q[0] | (unsigned) q[1] << 8 | (unsigned) q[2] << 16 | (unsigned) q[3] << 24; };
    auto parts = [&] (Pb b, Pb* o, int m) { int k = 0; if (! b || b.e - b.p < 8 || b.p[0] != 'K' || b.p[1] != 'o' || b.p[2] != 'r' || b.p[3] != 'g') return 0; const u8* q = b.p + 4; while (b.e - q >= 4 && k < m) { const unsigned s = u32_ (q); q += 4; if (s > (unsigned) (b.e - q)) break; o[k++] = { q, q + s }; q += s; } return k; };
    Pb a[8], b[8]; const int na = parts ({ d, d + n }, a, 8); if (na < 1) return "This is not a multi/poly file"; int nb = 0; for (int i = 1; i < na && ! nb; ++i) nb = parts (a[i], b, 8); if (nb < 2) return "This multi/poly file holds no single sound"; Str<30> ty; b[0].at (2, 0).str (1, ty); if (! seq (ty.s, "Performance")) return "Only multi/poly Performance files can be opened for now";
    const Pb F = b[1]; if (! F.count (2)) return "This multi/poly file is empty"; P.init(); F.str (1, P.name); if (P.name.n > 28) P.name.s[P.name.n = 28] = 0; if (! P.name.n) P.name.a ("multi poly sound"); P.cat.clr().a ("Lead");
    static const char* const in[] = { "Bass", "Lead", "Pad", "String", "Brass", "Key", "Piano", "Bell", "Vo", "Choir", "Arp", "Motion", "Seq", "Pluck", "SFX", "Effect", "Hit", "Organ" }; static const char* const out[] = { "Bass", "Lead", "Pad", "Strings", "Brass", "Keys", "Keys", "Bell", "Vox", "Vox", "Arp", "Sequence", "Sequence", "Pluck", "FX", "FX", "Stab", "Keys" };
    if (nb > 2) { bool ok = false; for (int i = b[2].count (5) - 1; i >= 0 && ! ok; --i) { const Pb s = b[2].at (5, i); for (int k = 0; k < 18 && ! ok; ++k) { const int z = slen (in[k]); if (s.e - s.p >= z && ! memcmp (s.p, in[k], (usize) z)) { P.cat.clr().a (out[k]); ok = true; } } } }
    MpIn m { P, R }; m.global (F); for (int i = 0; i < NT; ++i) { const PDef& D = def (i); float& v = P.p[i]; if (! (v >= D.lo && v <= D.hi)) v = v > D.hi ? D.hi : v < D.lo ? D.lo : D.def; } return nullptr;
}
}
