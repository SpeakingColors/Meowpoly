// Writes a MeowPoly sound into a KORG multi/poly native sound file (.mpperf).
// A frame is needed: any file saved by the person's own multi/poly plugin. Its settings are overwritten with ours, everything we do not
// know stays as it was. Nothing from KORG is included here, and what multi/poly cannot do is written to the report.
#pragma once
#include "mpimport.h"
#include <memory>
#include <string>
#include <vector>
namespace purr
{
// a message that can be changed and written again. Parts nobody touched keep their exact bytes
struct Pm
{
    struct Fd { int f = 0, w = 0; unsigned long long v = 0; std::string b; std::unique_ptr<Pm> m; }; std::vector<Fd> k;
    bool read (const u8* p, const u8* e) { k.clear(); while (p < e) { int f, w; Pb s; unsigned long long v; if (! Pb::step (p, e, f, w, s, v)) return false; Fd x; x.f = f; x.w = w; x.v = v; if (w != 0) x.b.assign ((const char*) s.p, (size_t) (s.e - s.p)); k.push_back (std::move (x)); } return true; }
    static void vi (std::string& o, unsigned long long v) { while (v > 127) { o.push_back ((char) (v & 127 | 128)); v >>= 7; } o.push_back ((char) v); }
    std::string text() const { std::string o; for (auto& x : k) { vi (o, (unsigned long long) x.f << 3 | (unsigned) x.w); if (x.w == 0) vi (o, x.v); else if (x.w == 2) { const std::string t = x.m ? x.m->text() : x.b; vi (o, t.size()); o += t; } else o += x.b; } return o; }
    int count (int n) const { int c = 0; for (auto& x : k) c += x.f == n && x.w == 2; return c; }
    Fd& add (int n, int w) { size_t i = 0; while (i < k.size() && k[i].f <= n) ++i; k.insert (k.begin() + (std::ptrdiff_t) i, Fd()); k[i].f = n; k[i].w = w; return k[i]; }
    static Pm& open (Fd& x) { if (! x.m) { x.m = std::make_unique<Pm>(); const auto* p = (const u8*) x.b.data(); if (! x.m->read (p, p + x.b.size())) x.m->k.clear(); x.b.clear(); } return *x.m; }
    Pm* find (int n, int idx = 0) { for (auto& x : k) if (x.f == n && x.w == 2 && ! idx--) return &open (x); return nullptr; }
    Pm& at (int n, int idx = 0) { if (Pm* q = find (n, idx)) return *q; Fd& x = add (n, 2); x.m = std::make_unique<Pm>(); return *x.m; }
    void drop (int n) { for (size_t i = k.size(); i-- > 0;) if (k[i].f == n) k.erase (k.begin() + (std::ptrdiff_t) i); }
    void raw (int n, unsigned long long v) { drop (n); add (n, 0).v = v; } void flt (int n, float v) { drop (n); Fd& x = add (n, 5); x.b.assign ((const char*) &v, 4); } void zz (int n, int v) { raw (n, ((unsigned long long) (long long) v << 1) ^ (unsigned long long) ((long long) v >> 63)); } void str (int n, const char* s) { drop (n); add (n, 2).b = s; }
    void F (int n, float v) { at (n).flt (1, v); } void I (int n, int v) { at (n).zz (1, v); } void B (int n, bool v) { at (n).raw (1, v); }
    void still (int n) { if (Pm* q = find (n)) if (Pm* m = q->find (2)) m->k.clear(); }   // no modulation on this control
};

struct MpOut
{
    const Patch& P; Report& R; std::vector<int> used[NL];
    static float db (float g) { return g < 1e-5f ? -100.f : 6.0205999f * lg2 (g); }
    static bool src (int s, int& t, int& o) { o = 0; switch (s) { case 0: t = 0; return true; case S_MW: t = 1; return true; case S_PB: t = 258; return true; case S_AT: t = 259; return true; case S_KEY: t = 266; return true; case S_VEL: t = 267; return true; case S_RND: t = 275; return true; case S_ONE: t = 277; return true; case S_PX: t = 314; return true; case S_PY: t = 314; o = 1; return true; case S_E1: t = 20003; return true; case S_E2: t = 20004; return true; case S_E4: t = 20005; return true; default: break; } if (s >= S_M1 && s < S_M1 + 4) { t = 403 + s - S_M1; return true; } if (s >= S_L1 && s < S_L1 + NLFO) { t = 20006 + s - S_L1; return true; } return false; }
    static void mod (Pm& list, int t, int o, float am, int vt = 0, int vo = 0, int at = -1) { Pm& m = at < 0 ? list.at (1, list.count (1)) : list.at (1, at); Pm& s = m.at (1); s.k.clear(); if (t) s.raw (1, (unsigned) t); if (o) s.raw (2, (unsigned) o); Pm& a = m.at (2); a.k.clear(); a.flt (4, am); Pm& v = m.at (3); v.k.clear(); if (vt) v.raw (1, (unsigned) vt); if (vo) v.raw (2, (unsigned) vo); }
    static void built (Pm& c, int n, int t, float am) { Pm& b = c.at (n); Pm& m = b.at (1); Pm& s = m.at (1); s.k.clear(); s.raw (1, (unsigned) t); Pm& a = m.at (2); a.k.clear(); a.flt (4, am); b.at (2).k.clear(); }
    // all routes of one of our controls, onto theirs. unit: how much of their value is one of ours
    void route (int l, int d, Pm& par, float unit, const char* nm)
    {
        Pm& list = par.at (2); const PDef& D = tab().d[d]; const float* q = P.p + l * NP; const float v = q[d];
        for (int i = 0; i < NSLOT; ++i) { const float* r = q + P_MTX + i * 4; if (rnd (r[0]) == 0 || rnd (r[1]) - 1 != d) continue; used[l].push_back (i); int t, o, vt, vo; if (! src (rnd (r[0]), t, o) || ! src (rnd (r[3]), vt, vo)) { R.a ("Modulation source without a match, route left out: ", nm); continue; } const float in = D.curve == LIN || D.curve == INT ? r[2] * (D.hi - D.lo) : toV (D, cl (toN (D, v) + r[2], 0, 1)) - v; mod (list, t, o, in * unit, vt, vo); }
    }
    void shape (int l, int d, Pm& par, float unit, const char* nm) { route (l, d + O_SHAPE, par, unit, nm); const float x = P.p[l * NP + P_LSHP]; if (fab (x) > .003f) mod (par.at (2), 20010, 0, x * .5f * unit); }   // the shape LFO moves every oscillator
    static int base (float b, int& times) { int k = 0; float d = 1e9f; times = 1; for (int t = 1; t < 9; ++t) for (int i = 0; i < 26; ++i) { if (i == 12 || i == 20) continue; const float x = fab (lg2 (MpIn::beats (i) * (float) t / b)) + .0001f * (float) t; if (x < d) { d = x; k = i; times = t; } } return k; }
    void osc (int l, int o, Pm& O)
    {
        const int b = P_OSC + o * ON_; const float* q = P.p + l * NP + b; Pm& C = O.at (6); Pm& pt = O.at (2); C.B (1, q[O_ON] > .5f); C.F (2, q[O_LVL] * 100); C.F (5, q[O_PAN] * 100); C.F (6, q[O_AB] * 100); for (int n : { 1, 2, 5, 6 }) C.still (n); for (int n : { 1, 2, 3 }) pt.still (n); if (q[O_ON] < .5f) return;
        float ct = q[O_FINE] + q[O_SEMI] * 100, oc = q[O_OCT]; const int ty = rnd (q[O_TYPE]), w = rnd (q[O_WAVE]); const float sh = q[O_SHAPE], tn = q[O_TONE]; if (const int ra = rnd (q[O_RAT])) { ct = q[O_FINE] + 1200 * lg2 (RATIO[icl (ra, 1, 34)]); oc = 0; }
        for (int n : { 1, 2, 3, 5, 6 }) O.at (3).still (n); if (Pm* T = O.find (4)) if (Pm* W = T->find (1)) W->still (3); O.at (5).still (2);
        if (ty == 0 && w != 9)
        {
            Pm& V = O.at (3); O.I (1, 0); static const u8 W[11] = { 0, 1, 6, 2, 8, 7, 4, 5, 10, 0, 4 }; int k = W[icl (w, 0, 10)]; const float det = 1200 * lg2 (1 + tn * tn * .03f); float m = 50; if (w == 1 || w == 3 || w == 5) m = 50 - 47 * sh; else if (w == 2) m = 50 - 48.5f * sh; if (w == 6 && sh > .002f) { k = 3; m = sh * 100; }
            V.F (2, m); V.F (3, tn * 100); V.F (6, w == 7 ? (1 - 2 * sh) * 100 : 100); V.F (5, w == 10 ? 16 * tn : det); if (w == 6 || w == 7 || w == 10) if (k != 3) ct += .5f * (w == 10 ? 0 : det); V.I (1, k); if (w == 10) R.a ("Supersaw 7 became their two saws. Raise unison there for the full width"); if (w == 0 && sh > .002f) R.a ("The extra saw inside a Saw oscillator was left out");
            if (w == 1 || w == 2 || w == 3 || w == 5 || k == 3) shape (l, b, V.at (2), k == 3 ? 100.f : w == 2 ? -48.5f : -47.f, "wave shape"); if (w == 3 || w == 4 || w == 5) route (l, b + O_TONE, V.at (3), 100, "wave blend");
        }
        else if (ty == 1 || ty == 4) { O.I (1, 2); Pm& T = O.at (4).at (1); T.F (3, sh * 100); shape (l, b, T.at (3), 100, "table position"); R.a ("Our wavetables stay here: pick a multi/poly table in the oscillators set to wavetable"); }
        else
        {
            O.I (1, 3); Pm& S = O.at (5); static const short W[12] = { 7, 5, 21, 99, 29, 30, 2, 2, 2, 2, 36, 21 }; const bool sine = ty == 0 || ty == 3; S.I (1, sine ? 7 : W[icl (w, 0, 11)]); S.I (6, sine ? 0 : rnd (q[O_SUB]) == 1); S.F (2, ty == 3 ? 0 : sh * 100); if (ty == 2) shape (l, b, S.at (2), 100, "shaper gain"); if (ty == 3) R.a ("FM oscillators became plain sines: multi/poly has no such oscillator"); if (ty == 2) R.a ("Shaper curves are theirs, the closest one was picked");
        }
        while (ct > 1250) { ct -= 1200; ++oc; } while (ct < -1250) { ct += 1200; --oc; } const float se = flo (ct / 100 + .5f); pt.I (1, (int) oc); pt.I (2, (int) se); pt.F (3, ct - se * 100);
        route (l, b + O_LVL, C.at (2), 100, "oscillator level"); route (l, b + O_PAN, C.at (5), 100, "oscillator pan"); route (l, b + O_AB, C.at (6), 100, "filter A/B"); route (l, b + O_FINE, pt.at (3), 1, "oscillator pitch"); route (l, b + O_SEMI, pt.at (3), 100, "oscillator pitch");
        if (rnd (q[O_SUB]) && ty == 1) R.a ("Warps of a table were left out"); if (q[O_FEG] > .01f) R.a ("Oscillator level envelopes (FM decay) were left out");
    }
    // the part every filter has. The frame may hold another kind of filter: take that part along, so its small print stays
    void filter (int l, int k, Pm& F)
    {
        const int b = P_FLT + k * FN_; const float* q = P.p + l * NP + b; int old = 0; for (auto& x : F.k) if (x.w == 2 && (x.f == 1 || x.f >= 10)) old = x.f; F.B (2, q[F_ON] > .5f); if (q[F_ON] < .5f) return;
        auto common = [] (Pm& X, int f) -> Pm& { return f >= 33 && f != 42 && f != 43 ? X.at (1).at (1) : X.at (1); }; std::string com; if (old >= 10) com = common (F.at (old), old).text();
        int t = rnd (q[F_TYPE]); static const u8 W[16] = { 42, 30, 43, 28, 29, 27, 27, 33, 34, 35, 36, 37, 38, 39, 40, 41 }; int f = 37; if (t < 16) f = W[imx (t, 0)]; else { const char* n = whisker::kFilterNames[imn (t - 15, whisker::kNumFilterTypes - 1)]; f = has (n, "high") || has (n, "HP") ? 38 : has (n, "band") || has (n, "BP") ? 39 : has (n, "notch") || has (n, "BR") ? 40 : has (n, "12") ? 33 : 37; R.a ("Filter without a match, the closest clean one was picked: ", n); }
        if (t == 15) { const float z = q[F_MORPH] * 3; const int m = icl (rnd (z), 0, 3); static const u8 M[4] = { 33, 35, 34, 36 }; f = M[m]; R.a ("Multi Morph became the nearest single filter shape"); }
        if (f != old) { for (size_t i = F.k.size(); i-- > 0;) if (F.k[i].f == 1 || F.k[i].f >= 10) F.k.erase (F.k.begin() + (std::ptrdiff_t) i); } Pm& X = F.at (f); Pm& C = common (X, f); if (f != old) { C.read ((const u8*) com.data(), (const u8*) com.data() + com.size()); if (com.empty()) { C.F (4, 100); C.raw (5, 1); } if (f == 30 || f == 31 || f == 32 || f == 42 || f == 43) X.F (2, 0); }
        const float dr = q[F_DRV]; C.F (1, mn (100, dr / .15f * 100)); if (dr > .16f) R.a ("Filter drive above their range was limited"); C.F (2, q[F_CUT]); C.F (3, q[F_RES] * 100); C.still (1); C.still (2); C.still (3); if (f == 27) { X.F (2, q[F_MORPH] * 100); X.still (2); X.B (3, t == 6); }
        built (C, 6, 20000, q[F_KEY] * 60); built (C, 7, 20006 + (unsigned) k, q[F_LFO] * 60); built (C, 8, 20003 + (unsigned) k, q[F_ENV] * 120); mod (C.at (8).at (2), 267, 0, 0);
        route (l, b + F_CUT, C.at (2), 1, "filter cutoff"); route (l, b + F_RES, C.at (3), 100, "filter resonance"); if (fab (q[F_VEL]) > .003f) mod (C.at (2).at (2), 267, 0, q[F_VEL] * 120);
    }
    void env (int l, int k, Pm& A) { const float* q = P.p + l * NP + P_ENV + k * EN_; A.F (1, q[E_ATT]); A.F (2, q[E_DEC]); A.F (3, q[E_SUS] * 100); A.F (4, q[E_REL]); A.F (6, cl (q[E_CRV] / .08f, 0, 10)); A.F (11, q[E_DLY]); A.F (12, q[E_HLD]); A.B (14, q[E_LOOP] > .5f); for (int n : { 1, 2, 3, 4, 6, 11, 12, 14 }) A.still (n); const int d = P_ENV + k * EN_; route (l, d + E_ATT, A.at (1), 1, "envelope attack"); route (l, d + E_DEC, A.at (2), 1, "envelope decay"); route (l, d + E_SUS, A.at (3), 100, "envelope sustain"); route (l, d + E_REL, A.at (4), 1, "envelope release"); if (q[E_VEL] > .01f && k != 2) R.a ("Velocity of an envelope was left out"); }
    void lfo (int l, int k, Pm& A)
    {
        const float* q = P.p + l * NP + P_LFO + k * LN_; static const u8 S[10] = { 0, 4, 1, 2, 3, 13, 16, 6, 7, 5 }; A.I (1, S[icl (rnd (q[L_SHP]), 0, 9)]); if (rnd (q[L_SHP]) == 9) A.I (1, 5); const bool sy = q[L_SYNC] > .5f; A.at (10).B (1, sy); if (sy) { int t; A.at (10).I (2, base (DIVB[divIdx (q[L_RATE])], t)); A.at (10).I (3, t); } else A.F (2, lfoHz (q[L_RATE]));
        A.F (7, 0); A.F (8, q[L_FADE]); A.F (6, q[L_PHS] * 360); const bool fr_ = rnd (q[L_KEY]) == 0; A.B (11, fr_); A.I (13, fr_ ? 1 : 0); if (rnd (q[L_KEY]) == 2) R.a ("LFO that plays once became a repeating one"); for (int n : { 1, 2, 6, 7, 8 }) A.still (n);
    }
    void motion (int l, Pm& Q)
    {
        const float* q = P.p + l * NP; const bool on = q[P_MON] > .5f; if (! on) { Q.B (7, false); return; } Pm& G = Q.at (4); Pm& T = G.at (21); if (! T.count (2) || ! G.count (22)) { Q.B (7, false); R.a ("The frame file has no motion sequence, motion was left out"); return; } Q.B (7, true); int tm; const int bs = base (DIVB[rnd (q[P_MRATE])], tm); int longest = 1; for (int a = 1; a < NLANE; ++a) longest = imx (longest, rnd (q[P_MLEN + a]));
        auto fill = [] (Pm& L, int n) { const int c = L.count (1); if (! c) return false; const std::string z = L.at (1, c - 1).text(); for (int i = c; i < n; ++i) { Pm::Fd x; x.f = 1; x.w = 2; x.b = z; L.k.push_back (std::move (x)); } return true; };
        { const int c = T.count (2); const std::string z = T.at (2, c - 1).text(); for (int i = c; i < longest; ++i) { Pm::Fd& x = T.add (2, 2); x.b = z; } for (int i = 0; i < imx (c, longest); ++i) { Pm& s = T.at (2, i); s.raw (1, 0); s.I (2, bs); s.I (3, tm); } Pm& S = T.at (1); S.I (2, 0); S.I (3, longest - 1); S.I (4, 0); S.I (5, longest - 1); }
        int abc = 2, did = 0; for (int i = 0; i < G.count (22); ++i)
        {
            Pm& V = G.at (22, i); Pm* L = nullptr; int a = -1; if ((L = V.find (56))) a = 1; else if ((L = V.find (57))) { if (abc < NLANE) a = abc++; } if (a < 0 || ! L) continue; const int n = icl (rnd (q[P_MLEN + a]), 1, NSTEP); if (! fill (*L, n)) continue; ++did; Pm& c = V.at (1); c.I (2, 0); c.I (3, n - 1); c.I (4, icl (rnd (q[P_MFR + a]) - 1, 0, n - 1)); c.I (5, n - 1); c.I (7, 0);
            for (int s = 0; s < n; ++s) { Pm& t = L->at (1, s); const float v = P.st[l][a][s]; if (a == 1) { t.I (1, rnd (v * 24)); t.F (2, 0); } else t.F (2, v * 100); }
        }
        if (did < NLANE - 1) R.a ("Some motion lanes have no place in the frame file"); R.a ("Motion: levels and glides between steps are set on the multi/poly side"); if (rnd (q[P_MDIR])) R.a ("Motion plays forward there: set the direction on the multi/poly side");
    }
    void quiet (Pm* rack) { if (! rack) return; for (int i = 0; i < rack->count (1); ++i) if (Pm* d = rack->at (1, i).find (4)) d->at (1).B (1, false); if (Pm* e = rack->find (2)) e->B (1, false); }
    void layer (int l, Pm& T)
    {
        const float* q = P.p + l * NP; Pm& I = T.at (10); Pm& C = I.at (1); const bool on = q[P_LON] > .5f; C.B (10, on); C.B (1, false); C.B (2, false); for (int n : { 1, 2, 10 }) C.still (n); if (! on) return; Pm& G = I.at (2); Pm& M = G.at (3).at (3);
        { Pm& o = C.at (5); o.F (1, db (q[P_LVOL]) + db (mx (1, q[P_ALVL] / .8f))); o.F (2, q[P_LPAN] * 100); o.still (1); o.still (2); Pm& kz = C.at (13).at (1); kz.I (1, rnd (q[P_KLO])); kz.I (2, rnd (q[P_KHI])); Pm& vz = C.at (14).at (1); vz.I (1, rnd (q[P_VLO])); vz.I (2, rnd (q[P_VHI])); }
        if (Pm* s = C.find (6)) { s->F (1, q[P_RSND] < .004f || P.p[GB + G_REVM] < .004f ? -1000.f : db (q[P_RSND] * q[P_RSND])); s->still (1); }
        Pm& pi = M.at (11); Pm& os = M.at (12); Pm& fl = M.at (13); Pm& am = M.at (15); Pm& co = M.at (1); const int tr = rnd (q[P_TRN]); I.I (5, 0); I.F (6, 0); I.still (5); I.still (6); G.I (16, 0); G.I (11, 0); co.I (3, 0); pi.I (1, tr / 12); pi.I (2, tr % 12); pi.F (3, 0); for (int n : { 1, 2, 3 }) pi.still (n); os.F (24, 0); os.still (24);
        for (int o = 0; o < NOSC; ++o) osc (l, o, os.at (1, o));
        { Pm& n = os.at (2); Pm& c = n.at (1); c.B (1, q[P_NLVL] > .001f); c.F (2, q[P_NLVL] * 100); c.F (5, q[P_NPAN] * 100); c.F (6, q[P_NAB] * 100); for (int x : { 1, 2, 5, 6 }) c.still (x); n.still (4); n.F (4, 12000 * ex2 (mn (q[P_NCOL], 0) * 6)); if (q[P_NCOL] > .05f) R.a ("Thin noise became plain noise"); route (l, P_NLVL, c.at (2), 100, "noise level"); }
        { Pm& r = os.at (3); Pm& c = r.at (1); c.B (1, q[P_RLVL] > .001f); c.F (2, q[P_RLVL] * 100); c.F (5, q[P_RPAN] * 100); c.F (6, q[P_RAB] * 100); for (int x : { 1, 2, 5, 6 }) c.still (x); static const u8 A[6] = { 0, 2, 0, 1, 0, 1 }, B_[6] = { 1, 3, 2, 3, 3, 2 }; const int i = icl (rnd (q[P_RSRC]), 0, 5); r.I (5, A[i]); r.I (6, B_[i]); route (l, P_RLVL, c.at (2), 100, "ring level"); }
        {   // they join oscillators in two fixed ways: 1 leads 2, 3 and 4, or 1 leads 2 and 3 leads 4
            int s[4]; for (int o = 0; o < 4; ++o) s[o] = q[P_OSC + o * ON_] > .5f ? rnd (q[P_OSC + o * ON_ + O_HSYN]) - 1 : -1; Pm& S = os.at (11); const bool any = s[0] >= 0 || s[1] >= 0 || s[2] >= 0 || s[3] >= 0, all = s[1] == 0 && s[2] == 0 && s[3] == 0; S.B (1, any); S.I (2, all ? 0 : 1); S.B (3, s[1] == 0); S.B (4, s[3] == 2); if (any && ! all && (s[0] >= 0 || s[2] >= 0 || (s[1] > 0) || (s[3] >= 0 && s[3] != 2))) R.a ("An oscillator sync pair has no match and was left out");
            Pm& X = os.at (12); int f[4]; float a[4]; for (int o = 0; o < 4; ++o) { const float* O = q + P_OSC + o * ON_; f[o] = O[O_ON] > .5f && O[O_FMA] > .001f ? rnd (O[O_FMS]) - 1 : -1; a[o] = 1200 * lg2 (1 + 9 * O[O_FMA]); } const bool xa = f[1] == 0 && f[2] == 0 && f[3] == 0, xp = f[1] == 0 || f[3] == 2; X.B (1, xa || xp); X.I (2, xa ? 0 : 1); X.F (4, f[1] == 0 ? a[1] : 0); X.F (6, f[3] == 2 ? a[3] : 0); for (int n : { 3, 4, 5, 6 }) X.still (n); if ((f[0] >= 0 || f[2] >= 0 || (f[1] >= 0 && f[1] != 0) || (f[3] >= 0 && f[3] != 2)) && ! xa) R.a ("A cross modulation pair has no match and was left out"); if (xa || xp) R.a ("Cross modulation bends in a different curve there, check its depth");
            bool fm = false; for (int i = 0; i < 16; ++i) fm |= q[P_FMX + i] > .002f; if (fm) R.a ("The FM matrix between oscillators has no match and was left out");
        }
        os.F (25, q[P_DRIFT] * 10); co.at (13).F (11, cl (q[P_VARI] / .6f * 100, 0, 200)); os.still (25);
        fl.raw (1, q[P_FROUTE] > .5f ? 1 : 2); if (q[P_FROUTE] > .05f && q[P_FROUTE] < .95f) R.a ("Filters between side by side and in line became the nearer one"); for (int k = 0; k < 2; ++k) filter (l, k, fl.at (2, k));
        { Pm& m = M.at (16); const int s = rnd (q[P_FFMS]) - 1; for (int k = 0; k < imx (1, m.count (1)); ++k) { Pm& x = m.at (1, k); x.still (3); x.F (3, s >= 0 && s < 4 ? q[P_FFMA] * 7200 : 0); if (s >= 0 && s < 4) x.I (1, s); } }
        int e = 0, f = 0; for (int i = 0; i < co.count (1); ++i) { Pm& m = co.at (1, i); if (Pm* A = m.find (23)) { const int k = i - 3; if (k >= 0 && k < 3) { env (l, k == 2 ? 3 : k, *A); ++e; } } else if (Pm* L = m.find (10)) { const int k = i - 6; if (k >= 0 && k < 5) { lfo (l, k, *L); ++f; } } } if (e < 3 || f < 5) R.a ("The frame file has fewer envelopes or LFOs than usual"); env (l, 2, M.at (14));
        for (int i = 0; i < NPROC; ++i) if (rnd (q[P_PROC + i * 4])) { R.a ("Mod processors were left out"); break; }
        am.F (1, cl (q[P_ALVL] / .8f, 0, 1) * 100); am.F (2, q[P_AVEL] * 100); am.still (1); am.still (2); built (am, 4, 20008, q[P_LAMP] * 100); built (am, 3, 20000, 0); route (l, P_ALVL, am.at (1), 125, "amp level"); M.at (17).F (1, cl (q[P_ADRV] / .6f, 0, 1) * 100); M.at (17).still (1); route (l, P_ADRV, M.at (17).at (1), 100 / .6f, "drive"); { Pm& po = co.at (21).at (1); po.F (2, q[P_APAN] * 100); po.B (1, false); po.still (2); route (l, P_APAN, po.at (2), 100, "pan"); }
        pi.I (7, rnd (q[P_BEND])); pi.I (8, rnd (q[P_BEND])); built (pi, 5, 20009, q[P_LPIT] * 6000); mod (pi.at (5).at (2), 1, 0, q[P_LPITW] * 6000); built (pi, 6, 20005, q[P_E4P] * 6000); mod (pi.at (6).at (2), 267, 0, 0);
        { Pm& p = pi.at (9); p.B (1, q[P_GTIME] > .0005f); p.F (5, q[P_GTIME]); static const u8 G_[3] = { 1, 0, 4 }; p.I (3, G_[icl (rnd (q[P_GTYPE]), 0, 2)]); p.B (2, q[P_GLEG] > .5f); p.still (5); }
        { Pm& v = G.at (5); const int m = rnd (q[P_VMODE]); v.I (1, m ? 1 : 0); v.B (21, m == 2); v.I (31, rnd (q[P_UNI])); v.F (32, q[P_UDET]); v.F (35, q[P_UTHK] * 100); v.F (34, q[P_USPR] * 100); v.B (42, false); for (int n : { 31, 32, 34, 35 }) v.still (n); }
        motion (l, M.at (19)); quiet (G.find (4)); G.F (14, 0); G.still (14); bool fx = q[P_MODT] > .5f || q[P_DT] > .5f || q[P_PRET] > .5f; for (int i = 0; i < NINS; ++i) fx |= q[P_INS + i * RN] > .5f; if (fx) R.a ("Layer effects are ours: add theirs on the multi/poly side");
        for (int i = 0; i < NSLOT; ++i) { const float* r = q + P_MTX + i * 4; if (! rnd (r[0]) || ! rnd (r[1]) || fab (r[2]) < .003f) continue; bool u = false; for (int x : used[l]) u |= x == i; if (! u) { Str<100> s; s.a (tab().d[icl (rnd (r[1]) - 1, 0, NPV - 1)].name.s); R.a ("Route to a control without a match, left out: ", s.s); } }
    }
    void global (Pm& F)
    {
        const float* g = P.p + GB; F.str (1, P.name.s); F.F (11, g[G_BPM]); for (int i = 0; i < 4; ++i) { if (! F.find (20, i + 3)) break; F.at (20, i + 3).F (2, g[G_MAC + i] * 100); } bool m = false; for (int l = 0; l < NL; ++l) for (int i = 0; i < NSLOT; ++i) { const float* r = P.p + l * NP + P_MTX + i * 4; for (int k : { 0, 3 }) m |= rnd (r[k]) >= S_M1 + 4 && rnd (r[k]) < S_M1 + 8; } if (m) R.a ("Macros 5 to 8 have no match there");
        for (int l = 0; l < NL; ++l) if (Pm* T = F.find (2, l)) layer (l, *T);
        if (Pm* a = F.find (10)) { a->F (3, cl (db (g[G_VOL] / .75f), -60, 6)); a->still (3); quiet (a->find (4)); quiet (a->find (5)); } bool fx = g[G_EQON] > .5f || g[G_BSON] > .5f; for (int k = 0; k < NRK; ++k) fx |= g[G_RK + k * RN] > .5f; if (fx) R.a ("Master effects and EQ are ours: add theirs on the multi/poly side");
        bool rv = false; if (g[G_REVM] > .004f) for (int i = 0; i < F.count (2) && ! rv; ++i) if (Pm* a = F.at (2, i).find (13)) if (Pm* r = a->find (3)) if (Pm* e = r->find (1)) if (Pm* D = e->find (4)) { std::string id; for (auto& x : e->k) if (x.f == 3 && x.w == 2) id = x.m ? x.m->text() : x.b; if (id.size() == 16 && (u8) id[12] == 0x34) { D->at (1).B (1, true); D->F (4, g[G_REVP]); D->F (8, g[G_REVS] * 100); D->F (9, (1 - g[G_REVD]) * 100); D->F (13, g[G_REVMOD] * 100); rv = true; R.a ("The reverb is theirs, set to the same size, damping and gap"); } } if (g[G_REVM] > .004f && ! rv) R.a ("The frame file has no reverb of the known kind: check the reverb send");
        if (Pm* k = F.find (21)) { const bool cn = g[G_PLON] > .5f; k->F (2, g[G_PTX] * 100); k->F (3, g[G_PTY] * 100); k->at (22).B (1, cn); k->F (cn ? 15 : 4, g[G_PX]); k->F (cn ? 16 : 5, g[G_PY]); k->F (6, g[G_PBUMP] * 100); k->F (7, g[G_PFR] * 100); k->F (17, g[G_PLDIR] * 360); k->F (18, g[G_PLF] * 100); k->B (21, g[G_PHOLD] > .5f); }
        if (Pm* r = F.find (24)) { const int t = rnd (g[G_ROT]); r->B (1, t > 0); if (t) { r->I (2, t == 2 ? 3 : 0); r->I (3, t == 3 ? 2 : 1); } }
        if (Pm* a0 = F.find (25)) if (Pm* a = a0->find (10)) { const bool on = g[G_ARP] > .5f; a->I (2, on); if (on) { static const u8 W[6] = { 0, 1, 2, 4, 7, 5 }; a->I (18, W[icl (rnd (g[G_ARPM]), 0, 5)]); a->I (13, rnd (g[G_ARPO]) - 1); a->F (7, g[G_ARPG] * 100); a->I (4, g[G_ARPL] > .5f); static const u8 T[8] = { 8, 11, 12, 14, 15, 16, 16, 9 }; int b = 0; for (int i = 1; i < 8; ++i) if (abs (T[i] - rnd (g[G_ARPR])) < abs (T[b] - rnd (g[G_ARPR]))) b = i; a->I (20, b); } }
        if (g[G_CHD] > .5f) R.a ("The chord was left out: set it on the multi/poly side");
    }
};
inline unsigned le32 (const char* q) { const auto* u = (const u8*) q; return (unsigned) u[0] | (unsigned) u[1] << 8 | (unsigned) u[2] << 16 | (unsigned) u[3] << 24; }
// "Korg", then parts with their length in front
inline bool korgParts (const std::string& b, std::vector<std::string>& o) { o.clear(); if (b.size() < 8 || b.compare (0, 4, "Korg") != 0) return false; size_t i = 4; while (b.size() - i >= 4) { const unsigned s = le32 (b.data() + i); i += 4; if (s > b.size() - i) return false; o.push_back (b.substr (i, s)); i += s; } return i == b.size(); }
inline std::string korgJoin (const std::vector<std::string>& p) { std::string o = "Korg"; for (auto& x : p) { const unsigned n = (unsigned) x.size(); for (int i = 0; i < 4; ++i) o.push_back ((char) (n >> (8 * i))); o += x; } return o; }
// frame: a file of the person's own. Returns nullptr when it worked, or a sentence that says what is wrong
inline const char* writeMultiPoly (const Patch& P, const std::string& frame, std::string& out, Report& R, u32 seed)
{
    std::vector<std::string> a, b; if (! korgParts (frame, a)) return "The frame is not a multi/poly file"; size_t w = 0; for (size_t i = 1; i < a.size() && ! w; ++i) if (korgParts (a[i], b) && b.size() >= 2) w = i; if (! w) return "The frame holds no single multi/poly sound";
    Pb h { (const u8*) b[0].data(), (const u8*) b[0].data() + b[0].size() }; Str<30> ty; h.at (2, 0).str (1, ty); if (! seq (ty.s, "Performance")) return "The frame has to be a multi/poly Performance file";
    auto part = [] (Pm& m, const std::string& s) { return m.read ((const u8*) s.data(), (const u8*) s.data() + s.size()); }; Pm F; if (! part (F, b[1]) || F.count (2) < 4) return "The frame file is damaged"; Pm* t = F.find (2, 0); if (! t || ! t->find (10)) return "The frame file has no layers";
    MpOut o { P, R }; o.global (F); b[1] = F.text(); if (b.size() > 2) { Pm I; if (part (I, b[2])) { Rng r; r.s = seed ? seed : 1; std::string id; for (int i = 0; i < 16; ++i) id.push_back ((char) (r.n() >> 11)); id[6] = (char) ((id[6] & 0x0f) | 0x40); id[8] = (char) ((id[8] & 0x3f) | 0x80); for (auto& x : I.k) if (x.f == 1 && x.w == 2) { x.m.reset(); x.b = id; } I.str (2, P.name.s); b[2] = I.text(); } }   // a new id, or multi/poly could take it for the frame sound
    a[w] = korgJoin (b); out = korgJoin (a); return nullptr;
}
}
