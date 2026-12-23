// MeowPoly engine: 4 layers, per voice 4 oscillators, noise, ring, 2 filters, 4 envelopes, 5 LFOs, motion lanes, 12 mod slots.
#pragma once
#include "tables.h"
#include "mywaves.h"
#include "kern.h"
#include "fx.h"
#include "rack.h"
#include "master.h"
#include "rack/Filters.h"
namespace purr
{
enum { BLK = BLK_, POOL = 320, CHK = 8, SCN = 8192, TPN = 4096, NSL = NRK + NL * NINS };
struct Patch { float p[NT]; float st[NL][NLANE][NSTEP]; Str<40> name; Str<16> cat; Str<48> uw[NL][NOSC];
    void init() { for (int i = 0; i < NT; ++i) p[i] = def (i).def; for (int l = 0; l < NL; ++l) { if (l) p[l * NP + P_LON] = 0; for (int a = 0; a < NLANE; ++a) for (int s = 0; s < NSTEP; ++s) st[l][a][s] = a == 0 ? 1.f : 0.f; } for (auto& l : uw) for (auto& o : l) o.clr(); name.clr().a ("Init"); cat.clr().a ("Init"); } };
struct Tele { float pk[2], rm[2], gr, padX, padY, env[NL][NENV], lfo[NL][NLFO], cut[NL][2], step[NL], lay[NL], bpm, load; int voices, held, rot, scopeW; float scope[SCN], scopeR[SCN], sgr[NRK], eqd[EQN], bsl[4]; u8 keys[128]; int mpe; signed char stp[NL][NLANE]; float lph[NL][NLFO], lra[NL][NLFO][2], beat, sio[NSL][2], svb[NSL][8], sgi[NSL]; float tap[2][4][TPN]; int tapW, tapS[2]; };   // tap: what goes into and comes out of the two effect slots the window shows

struct Crew { virtual ~Crew() {} virtual void run (void (*f) (void*, int), void* c, int n) = 0; };   // helpers that share the work of one block between processor cores
struct FS { float z[6] {}; };
struct FC { float g = 0, dg = 0, res = 0, mor = 0, drv = 1, cmp = 1; int ty = 0; bool on = false; float hz = 1000; };
inline float soft (float x) { const float a = fab (x); return a < 1 ? x : (x > 0 ? 1.f : -1.f) * (1 + th ((a - 1) * .5f) * 2); }
inline float svf (FS& s, int o, float x, float g, float R, float& hp, float& bp, bool hard)
{
    float& a = s.z[o]; float& b = s.z[o + 1]; const float h = (x - (R + g) * a - b) / (1 + g * (g + R)), v = g * h, bnd = v + a; a = bnd + v; const float w = g * bnd, lp = w + b; b = lp + w;
    if (hard) { a = th (a * .8f) * 1.25f; } else if (fab (a) > 1) a = soft (a); hp = h; bp = bnd; return lp;
}
inline float filt (int ty, FS& s, float x, float g, float r, float m)
{
    float h, b;
    if (ty <= 2)
    {
        const float G = g / (1 + g), i1 = 1 / (1 + g), k = r * (ty == 2 ? 4.35f : 4.2f); const float S = ((s.z[0] * G + s.z[1]) * G + s.z[2]) * G * i1 + s.z[3] * i1; const float G4 = G * G * G * G;
        if (ty == 1) x *= 1 + k * .75f; else if (ty == 2) x *= 1 + k * .3f; float u = (x - k * S) / (1 + k * G4); u = ty == 2 ? th (u * .85f) * 1.1765f : th (u + .04f) - .04f;
        for (int i = 0; i < 4; ++i) { const float v = (u - s.z[i]) * G, y = v + s.z[i]; s.z[i] = y + v; u = ty == 2 && i < 3 ? y - y * y * y * .06f * (fab (y) < 1.5f) : y; } return u;
    }
    if (ty <= 4) { const float l = svf (s, 0, th (x * 1.2f + .06f) - .06f, g, 2 - r * 2.14f, h, b, true); return ty == 3 ? th (l) : th (h * .8f) * 1.25f; }
    if (ty <= 6) { const float l = svf (s, 0, th (x * .7f) * 1.43f, g, 2 - r * 1.95f, h, b, false); if (ty == 6) return b * (1 + r); return m < .5f ? l + h * m * 2 : l * (2 - m * 2) + h; }
    if (ty <= 10 || ty == 15) { const float R = 2 - r * 1.985f, l = svf (s, 0, x, g, R, h, b, false); switch (ty) { case 7: return l; case 8: return h; case 9: return b * mx (R, .35f); case 10: return l + h; default: { const float q = m * 3; if (q < 1) return lerp (l, b * 1.2f, q); if (q < 2) return lerp (b * 1.2f, h, q - 1); return lerp (h, x, q - 2); } } }
    const float R1 = 1.848f - r * .5f, R2 = .765f * (1 - r * .985f); float h2, b2; const float l = svf (s, 0, x, g, R1, h, b, false);
    switch (ty) { case 11: return svf (s, 2, l, g, R2, h2, b2, false); case 12: svf (s, 2, h, g, R2, h2, b2, false); return h2; case 13: { const float q = 1.4f - r * 1.36f; svf (s, 2, b * R1, g, q, h2, b2, false); return b2 * mx (q, .3f) * 1.3f; } default: { const float n1 = l + h; return svf (s, 2, n1, g * (1.12f - .1f * r), 2 - r * 1.9f, h2, b2, false) + h2; } }
}
// response for the displays: probes the same shapes with simple maths
inline float respDb (int ty, float ratio, float r, float m)
{
    const float w = ratio, w2 = w * w; auto two = [&] (float R, float a, float b, float c) { const float dr = 1 - w2, di = R * w; const float nr = a - c * w2, ni = b * w; return (nr * nr + ni * ni) / (dr * dr + di * di + 1e-9f); };
    float p = 1; if (ty <= 2) { const float k = r * 4.1f; const float re = 1 - 6 * w2 + w2 * w2 + k, im = 4 * w - 4 * w * w2; const float c = ty == 1 ? 1 + k * .75f : ty == 2 ? 1 + k * .3f : 1.f; p = c * c / (re * re + im * im + 1e-9f); }
    else if (ty <= 4) p = two (mx (.02f, 2 - r * 2.14f), ty == 3, 0, ty == 4); else if (ty == 5) { const float a = m < .5f ? 1.f : 2 - m * 2, c = m < .5f ? m * 2 : 1.f; p = two (2 - r * 1.95f, a, 0, c); } else if (ty == 6) p = two (2 - r * 1.95f, 0, 1 + r, 0);
    else if (ty == 7) p = two (2 - r * 1.985f, 1, 0, 0); else if (ty == 8) p = two (2 - r * 1.985f, 0, 0, 1); else if (ty == 9) { const float R = 2 - r * 1.985f; p = two (R, 0, mx (R, .35f), 0); } else if (ty == 10) p = two (2 - r * 1.985f, 1, 0, 1);
    else if (ty == 15) { const float R = 2 - r * 1.985f, q = m * 3; if (q < 1) p = two (R, 1 - q, 1.2f * q, 0); else if (q < 2) p = two (R, 0, 1.2f * (2 - q), q - 1); else p = two (R, q - 2, R * (q - 2), 1); }
    else { const float R1 = 1.848f - r * .5f, R2 = .765f * (1 - r * .985f); if (ty == 11) p = two (R1, 1, 0, 0) * two (R2, 1, 0, 0); else if (ty == 12) p = two (R1, 0, 0, 1) * two (R2, 0, 0, 1); else if (ty == 13) { const float q = 1.4f - r * 1.36f; p = two (R1, 0, R1, 0) * two (q, 0, mx (q, .3f) * 1.3f, 0); } else p = two (R1, 1, 0, 1) * two (2 - r * 1.9f, 1, 0, 1); }
    return 3.0103f * lg2 (p + 1e-9f);
}
struct Env
{
    int st = 6; float v = 0, s0 = 0, t = 0, lc = -1, ik = 1; void trig() { st = 0; t = 0; s0 = v; } void off() { if (st < 5) { st = 5; t = 0; s0 = v; } }
    static float bend (float t, float c) { return c < .02f ? t : (1 - ex (-c * t)) / (1 - ex (-c)); }
    float curve_ (float x, float c) { if (c < .02f) return x; if (c != lc) { lc = c; ik = 1 / (1 - ex (-c)); } return (1 - ex (-c * x)) * ik; }
    float go (const float* e, float dt, bool gate, bool amp)
    {
        const float c = e[E_CRV] * 6; const int lp = rnd (e[E_LOOP]); int guard = 0;
        while (guard++ < 6)
        {
            const float len = st == 0 ? e[E_DLY] : st == 1 ? mx (.0006f, e[E_ATT]) : st == 2 ? e[E_HLD] : st == 3 ? mx (.001f, e[E_DEC]) : st == 5 ? mx (.004f, e[E_REL]) : 0;
            if (st == 4) { if (lp && (gate || (lp == 2 && ! amp))) { st = 0; t = 0; s0 = v; if (e[E_ATT] + e[E_DEC] + e[E_HLD] + e[E_DLY] < .004f) break; continue; } v += (e[E_SUS] - v) * .06f; break; }
            if (st == 6) { v = 0; break; }
            if (t + dt < len) { t += dt; const float x = t / len; if (st == 1) v = lerp (s0, 1, len < .012f ? x * x * (3 - 2 * x) : curve_ (x, c * .4f)); else if (st == 2) v = 1; else if (st == 3) v = lerp (1, e[E_SUS], curve_ (x, c)); else if (st == 5) v = lerp (s0, 0, curve_ (x, c)); break; }
            dt -= mx (0, len - t); t = 0; if (st == 1) v = 1; if (st == 3) v = e[E_SUS]; if (st == 5) { v = 0; if (lp == 2 && ! amp) { st = 0; s0 = 0; continue; } } ++st; if (st == 1) s0 = v;
        }
        return v;
    }
};
struct Lfo { float ph = 0, a = 0, b = 0, t = 0; bool done = false; };
struct Voice
{
    bool on = false, gate = false, steal = false, first = true, mg = true; int lay = 0, key = 60, uni = 0, un = 1, card = 0; float vel = 1, age = 0, pit = 60, tgt = 60, from = 60, gt = 1, rnd = 0, upos = 0, upan = 0; u32 id = 0;
    float p[4] {}, p2[4] {}, sw[4][6] {}, dr[4] {}, drT[4] {}; Env e[4]; Lfo l[5]; float fade = 1; float chs[43] {}; u32 csk = 0; bool fmz = false; u8 gnz = 0; float fmg[4] {}, fmx[NOSC][NOSC] {}, tg = 0; int est = 9;
    float inc[4] {}, shp[4] {}, ton[4] {}, gn[6][4] {}, aL = 0, aR = 0, g[2] {}, src[NSRC] {}, prc[NPROC] {}; int mIdx = -1, mStart = 0; float mb = 0; float lane[NLANE] {}; bool tie = false; float amp = 0; int ch = 0; bool live = true, xf = true; float xb = 0, xa = 0, xs = 0, pa = 0;   // MPE: channel, still under the finger, bend, press, slide, key pressure
};

struct LayK { int sb[4], syn[4], fms[4], ffs, vc, ring, gt, fty[2], lkey[NLFO], lshp[NLFO]; bool fon[2], lsyn[NLFO]; float lrate[NLFO], lhz[NLFO]; int prc, nm, ma[NSLOT], md[NSLOT], mv[NSLOT], ty[4], wv[4]; bool on[4]; float rat[4]; u32 lfo; };   // the lists of a layer, read once per block for all its voices
struct Voices { Voice a[POOL]; int top = 0; Voice* begin() { return a; } Voice* end() { return a + top; } const Voice* begin() const { return a; } const Voice* end() const { return a + top; } Voice& operator[] (int i) { return a[i]; } };   // everything from top on is silent
struct Rec { float pf[NL][NPV - P_PRET], ia[NL][NINS * RN], gm[G_N]; u32 ihit[NL]; bool any[NL], gmo; float bpm, dt; double beat, pitch; int j0, os; };   // what the effects need to know about one tick
struct Engine
{
    int view[2] { -1, -1 }; RSlot rk[NRK], ins[NL][NINS], tub[NL], rvx; whisker::FxEnv env, envL[NL]; whisker::Engine we, weL[NL]; MasterEq meq; BandSat bsat; whisker::VFilt vfl[POOL][2]; std::atomic<const UTab*> ut[NL][NOSC] {}; float tp[NL][RN] {}, rvp[RN] {};
    float sr = 48000; Patch P; float S[NL][NP], G[G_N]; Voices V; int stp_[NP + G_N]; int lq[NL]; LayK lk[NL]; u32 newest[NL] {}; u8 slot_[NL][NSLOT]; AState as[POOL]; Rec rec[CHK]; Job jobs[POOL * CHK]; Init inits[POOL * CHK]; short jat[CHK][POOL]; u8 jlay[POOL * CHK]; float lvl[NL][CHK][3]; int nj = 0, ni = 0; float lay_[NL][2][CHK * BLK]; struct Bun { short s[8]; int n; bool on[NL]; float o[NL][2][CHK * BLK * 2]; } bun[POOL]; int nb = 0, nt_ = 1; Crew* crew = nullptr; int crewMin = 16; LayerFx fx[NL]; Reverb rev; Limiter lim; Tele T; Rng rng; float hb[24]; float hist[NL][2][96] {}; float dcx[NL][2] {}, dcy[NL][2] {}; float gl[NL][2] {}, gs[NL] {}, gvol = 0;
    u32 idc = 0; int rotC = 0, adv[NL] {}; float lph[NL][NLFO] {}; float lsrc[NL][NSRC] {}; float gof[G_N] {}, gtar[G_N] {}; bool gon[G_N] {}; short gix[G_N] {}; int ngx = 0; int nmx[NL] { NSLOT, NSLOT, NSLOT, NSLOT };   // how many matrix slots are in use
    float mw = 0, at = 0, pb = 0, mwz = 0, atz = 0, pbz = 0, sldz = 0, mac[8] {}; double song = 0; float hostBpm = 0; bool hostPlay = false; bool ped = false; float oL[BLK * CHK], oR[BLK * CHK]; int oPos = 0, oLen = 0;
    struct Key { int n; float v; bool down, sus; int ch, raw; } keys[64]; int nk = 0; int mono[NL][32], nm[NL] {}; float px = .5f, py = .5f, pvx = 0, pvy = 0; bool pdrag = false; int arpPos = 0, arpNotes[4] { -1, -1, -1, -1 }; double arpT = 0; float arpOff = 0; bool arpRun = false; int arpDir = 1; float loadA = 0;

    // MPE: every note sits on its own channel and brings its own bend, press and slide. Channel 0 here means "not MPE"
    float cb[16] {}, ca[16] {}, cs74[16] { .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f }, sld = 0, mbr = 48, mbp = 48; u8 cfl[16] {}, rl[16] {}, rm_[16] {}; bool seen = false; int mst = 0; bool uAt[NL] {}, uSl[NL] {};
    bool mpeOn() const { const int m = rnd (P.p[GB + G_MPE]); return m == 2 || (m == 1 && seen); } bool member (int c) const { return mpeOn() && c != mst; }
    void midi (int st, int a, int b)
    {
        const int t = st & 0xf0, c = st & 15; a &= 127; b &= 127; if (t == 0x90 && b == 0) t_off (a, c); else if (t == 0x80) t_off (a, c);
        else if (t == 0x90) { if (c && ! seen) { bool o = false; for (int i = 0; i < nk; ++i) o |= keys[i].down && keys[i].raw && keys[i].raw != c; if ((cfl[c] & 3) == 3 || o) seen = true; } rawCh = c; noteOn (a, (float) b / 127.f, member (c) ? c : 0); }
        else if (t == 0xe0) { cb[c] = cl (((float) (b * 128 + a) - 8192) / 8191.f, -1, 1); cfl[c] |= 1; if (! member (c)) pb = cb[c]; }
        else if (t == 0xd0) { ca[c] = (float) a / 127.f; cfl[c] |= 2; if (! member (c)) at = ca[c]; }
        else if (t == 0xa0) { const int k = member (c) ? c : 0; for (int i = 0; i < nf; ++i) if (fin[i].n == a && fin[i].ch == k) for (auto& v : V) if (v.on && v.gate && v.ch == k) for (int j = 0; j < fin[i].no; ++j) if (v.key == fin[i].out[j]) v.pa = (float) b / 127.f; }
        else if (t == 0xb0) switch (a)
        {
            case 1: mw = (float) b / 127.f; break; case 74: cs74[c] = (float) b / 127.f; cfl[c] |= 2; if (! member (c)) sld = cs74[c] * 2 - 1; break; case 64: pedal (b >= 64); break; case 120: case 123: panic(); break;
            case 101: rm_[c] = (u8) b; break; case 100: rl[c] = (u8) b; break; case 98: case 99: rm_[c] = rl[c] = 127; break;
            case 6: if (rm_[c] == 0 && rl[c] == 6 && (c == 0 || c == 15)) { seen = b > 0; mst = b > 0 ? c : 0; } else if (rm_[c] == 0 && rl[c] == 0 && member (c) && b > 0) mbr = (float) imn (b, 96); break;
            default: break;
        }
    }
    void t_off (int n, int c) { const int k = member (c) ? c : 0; bool f = false; for (int i = 0; i < nf; ++i) f |= fin[i].n == n && fin[i].ch == k; noteOff (n, f ? k : 0); }
    void init (float rate)
    {
        tab(); waves().init(); sr = rate; for (int i = 0; i < NP + G_N; ++i) stp_[i] = i < NP + G_SMO && stepped (tab().d[i]); for (int& x : lq) x = 1 << 20; memset (&T, 0, sizeof (T)); for (auto& f : fx) f.init (sr); env.sr = sr; env.eng = &we; for (int l = 0; l < NL; ++l) { envL[l].sr = sr; envL[l].eng = &weL[l]; } memset (as, 0, sizeof (as)); meq.init (sr); bsat.init (sr); rev.init (sr); lim.init (sr); for (auto& v : V.a) v = Voice(); V.top = 0; nk = nf = np = 0; memset (cnt, 0, sizeof (cnt)); mwz = pbz = atz = sldz = 0; for (int& x : nm) x = 0; memset (hist, 0, sizeof (hist));
        float s = 0; for (int i = 0; i < 24; ++i) { const float k = (float) (2 * i + 1), w = .42f + .5f * cs (k / 96) + .08f * cs (k / 48); hb[i] = w * (i & 1 ? -1.f : 1.f) / (PI * k); s += 2 * hb[i]; } for (float& h : hb) h *= .5f / s; P.init(); sync(); oPos = oLen = 0; }
    // one effect slot, with the measurements its picture needs
    void slotRun (RSlot& s, int id, const float* p, float* L, float* R, int t)
    {
        float* tp_[2] {}; for (int v = 0; v < 2; ++v) if (view[v] == id) { tp_[v] = T.tap[v][0] + ((T.tapW + t * BLK) & (TPN - 1)); if (T.tapS[v] != id) { T.tapS[v] = id; memset (T.tap[v], 0, sizeof (T.tap[v])); } memcpy (tp_[v], L, sizeof (float) * BLK); memcpy (tp_[v] + TPN, R, sizeof (float) * BLK); }
        s.run (p, L, R, BLK); for (float* t : tp_) if (t) { memcpy (t + 2 * TPN, L, sizeof (float) * BLK); memcpy (t + 3 * TPN, R, sizeof (float) * BLK); }
        T.sio[id][0] = mx (s.pin, T.sio[id][0] * .997f); T.sio[id][1] = mx (s.pout, T.sio[id][1] * .997f); T.sgi[id] = s.gr; const bool on = s.cur && s.cur->i && p[R_ON] > .5f; for (int k = 0; k < 8; ++k) T.svb[id][k] = on ? s.cur->i->vb[k] : 0;
    }
    void sync() { for (int l = 0; l < NL; ++l) memcpy (S[l], P.p + l * NP, sizeof (float) * NP); memcpy (G, P.p + GB, sizeof (float) * G_N); for (int i = 0; i < 8; ++i) mac[i] = G[G_MAC + i]; px = G[G_PX]; py = G[G_PY]; pvx = pvy = 0; }
    void load (const Patch& q) { for (auto& v : V) if (v.on) kill (v); const float keep = P.p[GB + G_BPM]; P = q; P.p[GB + G_BPM] = keep; for (int l = 0; l < NL; ++l) nm[l] = 0, vmw[l] = -1; sync(); }
    // window thread (or before audio starts): makes the effect modules the sound asks for
    template <class F> void service (F val) { auto g = [&] (int i) { return rnd (val (i)); }; for (int i = 0; i < NRK; ++i) rk[i].want (g (GB + G_RK + i * RN), &env); const int vb = mods().back[whisker::FX_verb], tb = mods().back[whisker::FX_purrvc]; for (int l = 0; l < NL; ++l) { const bool on = g (l * NP + P_LON); for (int i = 0; i < NINS; ++i) ins[l][i].want (on ? g (l * NP + P_INS + i * RN) : 0, &envL[l]); tub[l].want (on && g (l * NP + P_PRET) > 7 ? tb : 0, &envL[l]); } rvx.want (g (GB + G_REVT) > 3 ? vb : 0, &env); }
    void service() { service ([this] (int i) { return P.p[i]; }); }
    void set (int i, float v) { if (i >= 0 && i < NT) { P.p[i] = v; if (i == GB + G_ARPL && v < .5f) unlatch(); if (i == GB + G_ARP) { arpKill(); arpRun = false; if (v >= .5f) { for (int& x : nm) x = 0; for (auto& w : V) if (w.on && w.gate) rel (w); if (nk) { arpRun = true; arpT = 0; arpPos = 0; arpDir = 1; } } } } }
    void kill (Voice& v) { v.steal = true; v.gate = false; }
    void rel (Voice& v) { v.gate = false; for (auto& e : v.e) e.off(); }
    void panic() { nk = nf = np = 0; memset (cnt, 0, sizeof (cnt)); ped = false; for (int& x : nm) x = 0; arpRun = false; for (int& a : arpNotes) a = -1; for (auto& v : V) if (v.on) kill (v); }

    // ----- keys -----
    // What a finger plays goes through scale and chord first. Every key remembers the notes it started, so changing the chord while holding leaves nothing hanging.
    struct Fin { int n, ch, no, out[NCHN + 1]; } fin[64]; int nf = 0; u8 cnt[16][128] {}; struct Pend { int n, ch, of; float v, t; } pnd[64]; int np = 0; int rawCh = 0, vmw[NL] { -1, -1, -1, -1 };
    int build (int n, int* o) const
    {
        const float* g = P.p + GB; const int sc = rnd (g[G_SCL]), key = rnd (g[G_KEY]), cd = icl (rnd (g[G_CHD]), 0, C_MINE); int k = 0; auto add = [&] (int x) { if (k > NCHN) return; for (int i = 0; i < k; ++i) if (o[i] == x) return; o[k++] = x; }; const int r = toScale (sc, key, n); add (r);
        if (cd == C_KEY3 || cd == C_KEY4) { const int s = sc ? sc : 1; int x = toScale (s, key, r); o[0] = x; for (int i = 1; i < (cd == C_KEY3 ? 3 : 4); ++i) { for (int st = 0; st < 2; ++st) do ++x; while (! inScale (s, key, x)); add (x); } }
        else if (cd == C_MINE) { for (int i = 0; i < NCHN; ++i) if (const int d = rnd (g[G_CN + i])) add (toScale (sc, key, r + d)); }
        else for (const char* c = CHORD[cd]; *c; ++c) add (toScale (sc, key, r + hexD (*c)));
        auto sort = [&] { for (int i = 1; i < k; ++i) for (int j = i; j > 0 && o[j] < o[j - 1]; --j) { const int t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; } };
        if (k > 1) { sort(); const int iv = imn (rnd (g[G_CINV]), k - 1); for (int i = 0; i < iv; ++i) { int x = o[0] + 12; bool dup = false; for (int j = 1; j < k; ++j) dup |= o[j] == x; if (dup) x += 12; o[0] = x; sort(); } }
        int w = 0; for (int i = 0; i < k; ++i) if (o[i] >= 0 && o[i] < 128) o[w++] = o[i]; return w;
    }
    void modes() { for (int l = 0; l < NL; ++l) if (const int m = rnd (P.p[l * NP + P_VMODE]); m != vmw[l]) { if (vmw[l] >= 0) { nm[l] = 0; for (auto& v : V) if (v.on && v.gate && v.lay == l) rel (v); } vmw[l] = m; } }
    void noteOn (int n, float vel, int ch = 0)
    {
        modes();
        for (int i = 0; i < nf; ++i) if (fin[i].n == n && fin[i].ch == ch) { lift (i, true); break; } if (nf == 64) return; Fin& f = fin[nf++]; f.n = n; f.ch = ch; f.no = build (n, f.out); const float st = f.no > 1 ? P.p[GB + G_STR] : 0;
        for (int i = 0; i < f.no; ++i) if (i && st > .0005f && np < 64) pnd[np++] = { f.out[i], ch, n, vel, st * (float) i }; else { ++cnt[ch & 15][f.out[i]]; rawOn (f.out[i], vel, ch); }
    }
    void lift (int i, bool again = false)
    {
        const Fin f = fin[i]; fin[i] = fin[--nf]; bool wait[NCHN + 1] {}; const bool keep = ! again && (ped || P.p[GB + G_ARPL] > .5f);   // notes of a strum that did not sound yet
        for (int k = 0; k < f.no; ++k) for (int j = 0; j < np; ++j) if (pnd[j].of == f.n && pnd[j].ch == f.ch && pnd[j].n == f.out[k]) { const Pend p = pnd[j]; for (int z = j; z < np - 1; ++z) pnd[z] = pnd[z + 1]; --np; if (keep) { ++cnt[f.ch & 15][p.n]; rawOn (p.n, p.v, p.ch); } else wait[k] = true; break; }
        int o[NCHN + 1]; const int m = again ? build (f.n, o) : 0;
        for (int k = 0; k < f.no; ++k) { if (wait[k]) continue; u8& c = cnt[f.ch & 15][f.out[k]]; if (c) --c; bool on = c; for (int j = 0; j < m; ++j) on |= o[j] == f.out[k] && (j == 0 || P.p[GB + G_STR] <= .0005f); if (! on) rawOff (f.out[k], f.ch); }
    }
    void noteOff (int n, int ch = 0) { for (int i = 0; i < nf; ++i) if (fin[i].n == n && fin[i].ch == ch) { lift (i); return; } rawOff (n, ch); }
    void strum (float dt) { for (int i = 0; i < np;) { pnd[i].t -= dt; if (pnd[i].t > 0) { ++i; continue; } const Pend p = pnd[i]; for (int z = i; z < np - 1; ++z) pnd[z] = pnd[z + 1]; --np; ++cnt[p.ch & 15][p.n]; rawOn (p.n, p.v, p.ch); } }
    void rawOn (int n, float vel, int ch = 0)
    {
        const bool latch = P.p[GB + G_ARPL] > .5f; if (latch) { bool any = false; for (int i = 0; i < nk; ++i) any |= keys[i].down; if (! any) { for (int i = 0; i < nk; ++i) if (P.p[GB + G_ARP] < .5f) voiceOff (keys[i].n, keys[i].ch); nk = 0; } }
        int k = -1; for (int i = 0; i < nk; ++i) if (keys[i].n == n && keys[i].ch == ch) k = i; if (k < 0) { if (nk == 64) return; k = nk++; } keys[k] = { n, vel, true, false, ch, rawCh };
        if (rnd (P.p[GB + G_ARP])) { if (! arpRun) { arpRun = true; arpT = 0; arpPos = 0; arpDir = 1; } } else voiceOn (n, vel, ch);
        if (P.p[GB + G_PLON] > .5f) launch();
    }
    void rawOff (int n, int ch = 0) { if (ch) for (auto& v : V) if (v.on && v.key == n && v.ch == ch) v.live = false; for (int i = 0; i < nk; ++i) if (keys[i].n == n && keys[i].ch == ch) { keys[i].down = false; if (P.p[GB + G_ARPL] > .5f) return; if (ped) { keys[i].sus = true; return; } drop (i); return; } }
    void drop (int i) { const int n = keys[i].n, c = keys[i].ch; for (int j = i; j < nk - 1; ++j) keys[j] = keys[j + 1]; --nk; if (P.p[GB + G_ARP] < .5f) voiceOff (n, c); else if (! nk) { arpKill(); arpRun = false; } }
    void pedal (bool d) { ped = d; if (! d) for (int i = nk; --i >= 0;) if (! keys[i].down && P.p[GB + G_ARPL] < .5f) drop (i); }
    void unlatch() { for (int i = nk; --i >= 0;) if (! keys[i].down) { const int n = keys[i].n, c = keys[i].ch; for (int j = i; j < nk - 1; ++j) keys[j] = keys[j + 1]; --nk; voiceOff (n, c); } if (! nk) { arpKill(); arpRun = false; } }
    void launch() { px = P.p[GB + G_PX]; py = P.p[GB + G_PY]; const float a = P.p[GB + G_PLDIR], f = P.p[GB + G_PLF] * 3; pvx = cs (a) * f; pvy = sn (a) * f; }
    void padThrow (float vx, float vy) { pvx = cl (vx, -6, 6); pvy = cl (vy, -6, 6); }

    void voiceOn (int n, float vel, int ch = 0)
    {
        int en[NL], ne = 0; const int iv = rnd (vel * 127); for (int l = 0; l < NL; ++l) if (P.p[l * NP + P_LON] > .5f) en[ne++] = l; if (! ne) return;
        const int rot = rnd (P.p[GB + G_ROT]); int a = 0, b = ne; if (rot) { a = rot == 2 ? (int) (rng.n() % (u32) ne) : rotC % ne; b = 1; ++rotC; if (rot == 3) b = imn (2, ne); T.rot = en[a]; }
        for (int i = 0; i < b; ++i) { const int l = en[(a + i) % ne]; const float* q = P.p + l * NP; if (n < rnd (q[P_KLO]) || n > rnd (q[P_KHI]) || iv < rnd (q[P_VLO]) || iv > rnd (q[P_VHI])) continue; layOn (l, n, vel, ch); }
    }
    void layOn (int l, int n, float vel, int ch)
    {
        const float* q = P.p + l * NP; const int un = icl (rnd (q[P_UNI]), 1, 8), vm = rnd (q[P_VMODE]); float last = lastPit[l]; const bool any = nHeld (l) > 0; const float tg = (float) (n + rnd (q[P_TRN]));
        if (vm) { if (nm[l] < 32) mono[l][nm[l]++] = n + (ch << 8); bool f = false; for (auto& v : V) if (v.on && v.lay == l && v.gate && ! v.steal) { f = true; v.key = n; v.ch = ch; v.live = true; v.pa = 0; glide (v, tg, true); if (vm == 1) { v.vel = vel; for (auto& e : v.e) e.trig(); for (auto& o : v.l) o.t = 0; } } if (f) { lastPit[l] = tg; return; } }
        const int start = rnd (q[P_MSYNC]) == 2 ? adv[l]++ : 0; const float rn = rng.b();
        for (int u = 0; u < un; ++u)
        {
            Voice& v = alloc(); const u32 id = ++idc; float ph[4]; for (int o = 0; o < 4; ++o) ph[o] = rng.u(); v = Voice(); v.on = v.gate = true; v.id = id; v.lay = l; v.key = n; v.ch = ch; v.vel = vel; v.uni = u; v.un = un; v.card = (int) (id % 24u); v.rnd = rn; v.mStart = start;
            const float c0 = un > 1 ? rng.u() : 0; bool pmx = false; for (int i = 0; i < NOSC * NOSC; ++i) pmx |= q[P_FMX + i] > 1e-5f; if (pmx) for (int o = 0; o < 4; ++o) { const int ra = rnd (q[P_OSC + o * ON_ + O_RAT]); ph[o] = fr (c0 * (ra ? RATIO[ra] : 1.f)); }
            for (int o = 0; o < 4; ++o) { const float sp = q[P_OSC + o * ON_ + O_PHASE]; v.p[o] = sp < .003f ? ph[o] : fr (sp); v.p2[o] = sp < .003f ? rng.u() : fr (sp + .37f); for (float& s : v.sw[o]) s = rng.u(); v.dr[o] = rng.b(); v.drT[o] = rng.b(); }
            const float po = un > 1 ? (float) u / (float) (un - 1) * 2 - 1 : 0; v.upos = po; v.upan = un > 1 ? ((u & 1) ? po : -po) * (un == 2 ? -1.f : 1.f) : 0; if (un == 2) v.upan = po;
            v.pit = v.from = v.tgt = tg; if (last > 0 && q[P_GTIME] > .001f && (rnd (q[P_GLEG]) == 0 || any)) { v.pit = last; glide (v, tg, true); }
            for (auto& e : v.e) e.trig(); for (int i = 0; i < NLFO; ++i) { v.l[i].a = rng.b(); v.l[i].b = rng.b(); }
        }
        lastPit[l] = tg;
    }
    float lastPit[NL] {};
    int nHeld (int l) { int c = 0; for (auto& v : V) if (v.on && v.gate && v.lay == l && ! v.steal) ++c; return c; }
    void glide (Voice& v, float t, bool) { v.from = v.pit; v.tgt = t; v.gt = 0; }
    Voice& alloc()
    {
        int act = 0; for (auto& v : V) if (v.on && ! v.steal) ++act; const int cap = icl (rnd (P.p[GB + G_POLY]), 4, 256);
        if (act >= cap) { Voice* b = nullptr; float bs = -1; for (auto& v : V) if (v.on && ! v.steal) { const float s = (v.gate ? 0.f : 1000.f - v.amp * 900) + mn (v.age, 60); if (s > bs) { bs = s; b = &v; } } if (b) kill (*b); }
        for (auto& v : V) if (! v.on) return v; if (V.top < POOL) return V[V.top++]; Voice* b = &V[0]; for (auto& v : V) if (v.steal && v.fade < b->fade) b = &v; return *b;
    }
    void voiceOff (int n, int ch = 0)
    {
        for (int l = 0; l < NL; ++l)
        {
            if (rnd (P.p[l * NP + P_VMODE])) { bool was = nm[l] && mono[l][nm[l] - 1] == n + (ch << 8); int w = 0; for (int i = 0; i < nm[l]; ++i) if (mono[l][i] != n + (ch << 8)) mono[l][w++] = mono[l][i]; nm[l] = w; if (was && w) { const int m = mono[l][w - 1] & 255, mc = mono[l][w - 1] >> 8; for (auto& v : V) if (v.on && v.lay == l && v.gate && ! v.steal) { v.key = m; v.ch = mc; v.live = true; glide (v, (float) (m + rnd (P.p[l * NP + P_TRN])), true); if (rnd (P.p[l * NP + P_VMODE]) == 1) for (auto& e : v.e) e.trig(); } lastPit[l] = (float) (m + rnd (P.p[l * NP + P_TRN])); continue; } if (w) continue; }
            for (auto& v : V) if (v.on && v.gate && v.lay == l && v.key == n && v.ch == ch) rel (v);
        }
    }
    void arpKill() { for (int& a : arpNotes) if (a >= 0) { voiceOff (a); a = -1; } }
    void arp (float bpm, float dt)
    {
        if (P.p[GB + G_ARP] < .5f || ! arpRun || ! nk) return; const double bs = bpm / 60.0 * dt; if (arpOff > 0) { arpOff -= (float) bs; if (arpOff <= 0) arpKill(); } arpT -= bs; if (arpT > 0) return;
        const float len = DIVB[rnd (P.p[GB + G_ARPR])], sw = P.p[GB + G_ARPS] * .5f; const float step = len * ((arpPos & 1) ? 1 - sw : 1 + sw); arpT += step; arpKill();
        int o[64]; for (int i = 0; i < nk; ++i) o[i] = i; const int m = rnd (P.p[GB + G_ARPM]), oc = rnd (P.p[GB + G_ARPO]); if (m != 4) for (int i = 1; i < nk; ++i) for (int j = i; j > 0 && keys[o[j]].n < keys[o[j - 1]].n; --j) { const int t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; }
        const int tot = nk * oc; int k = arpPos; ++arpPos; if (m == 5) { const int q = k % oc; for (int i = 0; i < imn (nk, 4); ++i) { arpNotes[i] = keys[o[i]].n + 12 * q; voiceOn (arpNotes[i], keys[o[i]].v); } }
        else { if (m == 0 || m == 4) k %= tot; else if (m == 1) k = tot - 1 - k % tot; else if (m == 2) { const int per = imx (1, tot * 2 - 2); k %= per; if (k >= tot) k = per - k; } else k = (int) (rng.n() % (u32) tot); arpNotes[0] = imn (127, keys[o[k % nk]].n + 12 * (k / nk)); voiceOn (arpNotes[0], keys[o[k % nk]].v); }
        arpOff = mx (.01f, step * P.p[GB + G_ARPG] - .004f);
    }
    void pad (float dt)
    {
        const float* g = P.p + GB; const float d = dt * g[G_PSPD]; if (pdrag) { pvx = pvy = 0; return; }
        const float dx = px - .5f, dy = py - .5f, r2 = dx * dx + dy * dy, bf = g[G_PBUMP] * 14 * ex (-r2 * 14); float ax = g[G_PTX] * 2.5f + dx * bf, ay = g[G_PTY] * 2.5f + dy * bf; const float sp = pvx * pvx + pvy * pvy;
        if (g[G_PHOLD] < .5f) { ax += (g[G_PX] - px) * 9; ay += (g[G_PY] - py) * 9; } if (sp < 1e-7f && fab (ax) + fab (ay) < .02f) { if (g[G_PHOLD] > .5f && nk == 0 && false) {} return; }
        pvx += ax * d; pvy += ay * d; const float f = ex (-d * g[G_PFR] * g[G_PFR] * 14); pvx *= f; pvy *= f; px += pvx * d; py += pvy * d; const float b = g[G_PBNC];
        if (px < 0) { px = -px * b; pvx = fab (pvx) * b; } if (px > 1) { px = 1 - (px - 1) * b; pvx = -fab (pvx) * b; } if (py < 0) { py = -py * b; pvy = fab (pvy) * b; } if (py > 1) { py = 1 - (py - 1) * b; pvy = -fab (pvy) * b; } px = cl (px, 0, 1); py = cl (py, 0, 1);
    }
    static float lshape (int k, float p, float skew, const Lfo& l)
    {
        const float m = cl (skew, .02f, .98f); if (k < 6 || k > 6) p = p < m ? p * .5f / m : .5f + (p - m) * .5f / (1 - m);
        switch (k) { case 0: return p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4; case 1: return sn (p); case 2: return 1 - 2 * p; case 3: return 2 * p - 1; case 4: { const float w = .01f; return p < w ? p / w * 2 - 1 : p < .5f ? 1.f : p < .5f + w ? 1 - (p - .5f) / w * 2 : -1.f; } case 5: return l.b; case 6: { const float t = p * p * (3 - 2 * p); return lerp (l.a, l.b, t); }
            case 7: { const float t = p < .5f ? p * 2 : 2 - p * 2; return t * t * t * 2 - 1; } case 8: { const float t = 1 - p; return t * t * t * 2 - 1; } default: { const float t = sn (p * .5f); return t * t; } }
    }

    // everything about one voice that moves slowly, once per 16 samples. The sound itself is made in kern.inc
    void prep (Voice& v, float dt, float bpm, int os, Job& jb)
    {
        const int L = v.lay; float q[P_PROC]; memcpy (q, S[L], sizeof (q)); const int vi = (int) (&v - V.a); float* s = v.src; const float beats = bpm / 60 * dt;
        const float va = S[L][P_VARI]; const u32 cs_ = (u32) rnd (S[L][P_CARD]) * 977u + (u32) v.card * 131u; if (v.first || cs_ != v.csk) { v.csk = cs_; for (int k = 0; k < 41; ++k) v.chs[k] = hash01 (cs_ + (u32) k * 7919u) * 2 - 1; v.chs[41] = hash01 (cs_ + 5) * 2 - 1; v.chs[42] = hash01 (cs_ + 99) * 2 - 1; } auto card = [&] (int k) { return v.chs[k] * va; }; const LayK& K = lk[L];
        // motion lanes
        const bool mot = S[L][P_MON] > .5f;
        if (mot)
        {
            const float len = DIVB[rnd (S[L][P_MRATE])]; const double ps = (rnd (S[L][P_MSYNC]) == 1 ? song : (double) v.mb) / len; v.mb += beats; const double pr = __builtin_floor (ps * .5); const float w = (float) (ps - pr * 2), sw = 1 + S[L][P_MSWG] * .66f; const int idx = (int) pr * 2 + (w >= sw) + v.mStart; const float f = w < sw ? w / sw : (w - sw) / (2 - sw); const int dir = rnd (S[L][P_MDIR]);
            auto ix = [&] (int a, int i) { const int n0 = icl (rnd (S[L][P_MLEN + a]), 1, NSTEP), fr0 = icl (rnd (S[L][P_MFR + a]) - 1, 0, n0 - 1); if (fr0 && i >= 0 && i < fr0) return i; const int n = n0 - fr0; i -= fr0; int k = i % n; if (k < 0) k += n; if (dir == 1) k = n - 1 - k; else if (dir == 2 && n > 1) { const int per = 2 * n - 2; k = i % per; if (k >= n) k = per - k; } else if (dir == 3) k = (int) (hash01 ((u32) i * 31u + (u32) v.id * 977u) * (float) n) % n; return fr0 + k; }; auto at_ = [&] (int a, int i) { return P.st[L][a][ix (a, i)]; };
            const float g = at_ (0, idx); if (idx != v.mIdx) { if (v.mIdx != -1 && g > .004f && ! v.tie && v.gate) for (auto& e : v.e) e.trig(); if (v.mIdx == -1 && g <= .004f) for (auto& e : v.e) { e.st = 6; } v.mIdx = idx; v.tie = g > .995f; T.step[L] = (float) idx; for (int a = 0; a < NLANE; ++a) T.stp[L][a] = (signed char) ix (a, idx); }
            const bool mg = g > .995f || f < g; if (! mg && v.mg) for (auto& e : v.e) e.off(); v.mg = mg; const float sm = S[L][P_MSMO]; for (int a = 1; a < NLANE; ++a) { float x = at_ (a, idx); if (a > 1 && sm > .01f && f > 1 - sm) { const float t = (f - (1 - sm)) / sm; x = lerp (x, at_ (a, idx + 1), t * t * (3 - 2 * t)); } v.lane[a] = x; }
        }
        else { for (float& x : v.lane) x = 0; v.mg = true; }
        // sources
        s[S_VEL] = v.vel; s[S_KEY] = cl ((v.pit - 60) / 60, -1, 1); if (v.live) { const bool m = v.ch > 0; const float tb = m ? cb[v.ch] : 0, ta = mx (v.pa, m ? ca[v.ch] : 0), ts = m ? cs74[v.ch] * 2 - 1 : 0, k = v.xf ? 1 : 1 - ex (-dt / .006f); v.xf = false; v.xb += k * (tb - v.xb); v.xa += k * (ta - v.xa); v.xs += k * (ts - v.xs); }
        s[S_MW] = mwz; s[S_AT] = mx (atz, v.xa); s[S_PB] = cl (pbz + v.xb, -1, 1); s[S_SLD] = v.ch ? v.xs : sldz; s[S_RND] = v.rnd; s[S_CARD] = v.chs[41]; s[S_UNI] = v.upos; for (int i = 0; i < 4; ++i) s[S_LA + i] = v.lane[2 + i];
        s[S_PX] = px * 2 - 1; s[S_PY] = py * 2 - 1; { const float dx = px * 2 - 1, dy = py * 2 - 1; s[S_PD] = mn (1, sq (dx * dx + dy * dy)); const float ax = fab (dx), ay = fab (dy), r = ax + ay < 1e-5f ? 0 : ay / (ax + ay); float a = r * .25f; if (dx < 0) a = .5f - a; if (dy < 0) a = 1 - a; s[S_PA] = fr (a); } for (int i = 0; i < 8; ++i) s[S_M1 + i] = mac[i]; s[S_ONE] = 1;
        for (int i = 0; i < NPROC; ++i)
        {
            if (! (K.prc >> i & 1)) { s[S_P1 + i] = 0; continue; } const float* r = S[L] + P_PROC + i * 4; const int k = rnd (r[0]); const float a = s[icl (rnd (r[1]), 0, NSRC - 1)], b = s[icl (rnd (r[2]), 0, NSRC - 1)], m = r[3]; float o = 0;
            switch (k) { case 1: o = a * m * 2; break; case 2: o = a + m * 2 - 1; break; case 3: { const float n = 1 + flo (m * 15); o = flo (a * n + .5f) / n; break; } case 4: { const float t = 1 - ex (-dt / (.002f + m * m * 2)); v.prc[i] += t * (a - v.prc[i]); o = v.prc[i]; break; } case 5: { const float x = fab (a); o = (a < 0 ? -1.f : 1.f) * pw (x, ex2 (m * 6 - 3)); break; } case 6: { v.prc[i] += .3f * ((b > m ? a : 0) - v.prc[i]); o = v.prc[i]; break; } case 7: o = a + b * m * 2; break; case 8: o = a * b; break; default: break; } s[S_P1 + i] = cl (o, -2, 2);
        }
        { int dst[NSLOT]; float acc[NSLOT]; int nd = 0; for (int i = 0; i < K.nm; ++i) { const int a = K.ma[i], d = K.md[i], via = K.mv[i]; if (d >= P_PROC) continue; const float x = s[a] * S[L][P_MTX + slot_[L][i] * 4 + 2] * (via ? s[via] : 1.f); int k = 0; while (k < nd && dst[k] != d) ++k; if (k == nd) { dst[nd] = d; acc[nd++] = 0; } acc[k] += x; } for (int k = 0; k < nd; ++k) { const int d = dst[k]; const PDef& D = tab().d[d]; const int of = d < P_NLVL ? d % ON_ : -1; if (of == O_SEMI || of == O_OCT) q[d] = cl (q[d] + acc[k] * (D.hi - D.lo), D.lo, D.hi); else q[d] = toV (D, toN (D, q[d]) + acc[k]); } }
        if (v.ch) { const float pr = uAt[L] ? 0 : v.xa * G[G_MPP], sl = uSl[L] ? 0 : v.xs * G[G_MPS]; if (pr > 0 || sl != 0) { for (int k = 0; k < 2; ++k) { float& c = q[P_FLT + k * FN_ + F_CUT]; const int ty = rnd (q[P_FLT + k * FN_ + F_TYPE]); if (ty != 4 && ty != 8 && ty != 12 && ! (ty >= 20 && ty <= 22) && ty != 32) c = cl (c + pr * 36 + sl * 36, 10, 136); } q[P_ALVL] = mn (1, q[P_ALVL] * (1 + .35f * pr)); } }
        // envelopes and LFOs
        const bool gt = v.gate && v.mg; for (int e = 0; e < NENV; ++e) { const float* E = q + P_ENV + e * EN_; const float x = v.e[e].go (E, dt * (1 + .12f * card (20 + e)), gt, e == 2); s[S_E1 + e] = x * (1 - E[E_VEL] * (1 - v.vel)); }
        const bool nw = v.id == newest[L]; const u32 lu = nw ? 31u : K.lfo | (q[P_FLT + F_LFO] != 0 ? 1u : 0u) | (q[P_FLT + FN_ + F_LFO] != 0 ? 2u : 0u) | (q[P_LAMP] != 0 ? 4u : 0u) | (q[P_LPIT] != 0 || q[P_LPITW] != 0 ? 8u : 0u) | (q[P_LSHP] != 0 ? 16u : 0u);   // the window shows the newest voice, the others only work out what is heard
        for (int l = 0; l < NLFO; ++l)
        {
            const float* E = q + P_LFO + l * LN_; Lfo& f = v.l[l]; const int k = K.lkey[l]; const float hz = E[L_RATE] == K.lrate[l] ? K.lhz[l] : K.lsyn[l] ? bpm / 60 / DIVB[divIdx (E[L_RATE])] : lfoHz (E[L_RATE]); f.t += dt; float o; const int sh = K.lshp[l];
            if (! f.done) f.ph += hz * dt * (K.lsyn[l] ? 1 : 1 + .06f * card (30 + l)); if (f.ph >= 1) { f.ph -= flo (f.ph); f.a = f.b; f.b = rng.b(); if (k == 2) { f.done = true; f.ph = .9999f; } }
            const float ph = k == 0 ? lph[L][l] : f.done ? .99999f : f.ph; o = lu >> l & 1 ? lshape (sh, fr (ph + E[L_PHS]), E[L_SKEW], f) : 0; const float fd = E[L_FADE]; if (fd > .001f && f.t < fd) o *= f.t / fd; s[S_L1 + l] = o;
        }
        // pitch
        v.age += dt; if (v.gt < 1) { const float tm = q[P_GTIME]; const int ty = K.gt; const float d = fab (v.tgt - v.from); const float len = mx (.001f, ty == 1 ? tm * d / 12 : tm) * (1 + .1f * card (40)); v.gt = mn (1, v.gt + dt / len); const float x = ty == 2 ? (1 - ex (-5 * v.gt)) * 1.00678f : v.gt; v.pit = v.gt >= 1 ? v.tgt : lerp (v.from, v.tgt, x); } else v.pit = v.tgt;
        const float vib = q[P_LPIT] + mwz * q[P_LPITW]; const float th_ = q[P_UTHK]; const float up = v.un > 1 ? (v.upos < 0 ? -1.f : 1.f) * lerp (fab (v.upos), fab (v.upos) * fab (v.upos), th_) + th_ * .12f * v.chs[42] : 0;
        float lp = flo (v.lane[1] * 24 + .5f); if (const int sc = rnd (P.p[GB + G_SCL]); sc && lp != 0) lp = (float) (toScale (sc, rnd (P.p[GB + G_KEY]), v.key + (int) lp) - v.key);
        const float base = v.pit + pbz * q[P_BEND] + v.xb * mbr + lp + s[S_E4] * q[P_E4P] * 60 + s[S_L4] * vib * 60 + G[G_TUNE] * .01f + up * q[P_UDET] * .005f * 1.f + .06f * card (1);
        const float fs = sr * (float) os, ifs = 1 / fs; const int N = BLK * os; const float iN = 1.f / (float) N; const bool fst = v.first;
        { const int st_ = v.e[2].st; if (st_ <= 1 && v.est > 1) v.tg = 0; v.est = st_; } float mg[4], dmg[4]; for (int o = 0; o < 4; ++o) { const float* O = q + P_OSC + o * ON_; const float x = 1 - O[O_FEG] * (1 - ex (-3 * v.tg / mx (.004f, O[O_FDC]))); mg[o] = fst ? x : v.fmg[o]; dmg[o] = (x - mg[o]) * iN; v.fmg[o] = x; } v.tg += dt;
        float fx_[4][4], dfx[4][4]; bool pm[4] {}; bool srcm[4] {}; bool fmz = false; for (int i = 0; i < 16; ++i) fmz |= q[P_FMX + i] != 0; if (fmz || v.fmz) for (int a = 0; a < 4; ++a) for (int b = 0; b < 4; ++b) { const float x = K.on[a] ? q[P_FMX + a * 4 + b] * (a == b ? .5f : 1.6f) : 0; fx_[a][b] = fst ? x : v.fmx[a][b]; dfx[a][b] = (x - fx_[a][b]) * iN; if (x > 1e-6f || fx_[a][b] > 1e-6f) { pm[b] = true; if (K.on[b]) srcm[a] = true; } v.fmx[a][b] = x; } v.fmz = fmz;
        const UTab* mine[4]; for (int o = 0; o < 4; ++o) mine[o] = ut[L][o].load (std::memory_order_acquire);
        float inc[4], dinc[4], sh[4], dsh[4], tn[4], dtn[4], fm[4]; int ty[4], wv[4], sb[4], syn[4], fms[4]; bool run[4]; bool stereo = false; float g0[6][4], dg[6][4]; int used = 0;
        k4::F ni4; for (int o = 0; o < 4; ++o) { const float* O = q + P_OSC + o * ON_; v.drT[o] += .0012f * rng.b(); v.drT[o] = cl (v.drT[o] * .9998f, -1, 1); v.dr[o] += .003f * (v.drT[o] - v.dr[o]); ni4[o] = base + (K.rat[o] > -999 ? K.rat[o] : O[O_OCT] * 12 + O[O_SEMI]) + O[O_FINE] * .01f + q[P_DRIFT] * .1f * v.dr[o] + .03f * card (2 + o); } ni4 = k4::mn (440.f * ifs * k4::ex2 ((ni4 - 69.f) * .083333333f), .45f);
        for (int o = 0; o < 4; ++o)
        {
            const float* O = q + P_OSC + o * ON_; run[o] = K.on[o]; 
            const float ni = ni4[o]; if (fst) { v.inc[o] = ni; v.shp[o] = O[O_SHAPE]; v.ton[o] = O[O_TONE]; }
            const float ns = cl (O[O_SHAPE] + s[S_L5] * q[P_LSHP] * .5f + .015f * card (8 + o), 0, 1), nt = O[O_TONE]; inc[o] = v.inc[o]; dinc[o] = (ni - inc[o]) * iN; v.inc[o] = ni; sh[o] = fst ? ns : v.shp[o]; dsh[o] = (ns - sh[o]) * iN; v.shp[o] = ns; tn[o] = fst ? nt : v.ton[o]; dtn[o] = (nt - tn[o]) * iN; v.ton[o] = nt;
            ty[o] = K.ty[o]; wv[o] = K.wv[o]; if (fst && ty[o] == 3) for (int k = 0; k < 4; ++k) v.sw[o][k] = fr (v.p[o] * FMA[wv[o] & 15].r[k]); sb[o] = K.sb[o]; syn[o] = K.syn[o]; fms[o] = K.fms[o]; fm[o] = fms[o] < 0 ? 0 : O[O_FMA] * (fms[o] == o ? 1.2f : 9.f);
        }
        const float lv[6] = { run[0] ? q[P_OSC + O_LVL] : 0, run[1] ? q[P_OSC + ON_ + O_LVL] : 0, run[2] ? q[P_OSC + 2 * ON_ + O_LVL] : 0, run[3] ? q[P_OSC + 3 * ON_ + O_LVL] : 0, q[P_NLVL], q[P_RLVL] }; const float pn[6] = { q[P_OSC + O_PAN], q[P_OSC + ON_ + O_PAN], q[P_OSC + 2 * ON_ + O_PAN], q[P_OSC + 3 * ON_ + O_PAN], q[P_NPAN], q[P_RPAN] }, ab[6] = { q[P_OSC + O_AB], q[P_OSC + ON_ + O_AB], q[P_OSC + 2 * ON_ + O_AB], q[P_OSC + 3 * ON_ + O_AB], q[P_NAB], q[P_RAB] };
        for (int i = 0; i < 6; ++i) { if (lv[i] == 0 && ! (v.gnz >> i & 1)) continue; if (fab (pn[i]) > .004f && lv[i] > 0) stereo = true; const float l = mn (1, 1 - pn[i]), r = mn (1, 1 + pn[i]), x[4] = { lv[i] * (1 - ab[i]) * l, lv[i] * (1 - ab[i]) * r, lv[i] * ab[i] * l, lv[i] * ab[i] * r }; bool u = false; for (int k = 0; k < 4; ++k) { g0[i][k] = fst ? x[k] : v.gn[i][k]; dg[i][k] = (x[k] - g0[i][k]) * iN; v.gn[i][k] = x[k]; u |= g0[i][k] + x[k] > 1e-6f; } if (u) used |= 1 << i; v.gnz = (u8) ((v.gnz & ~(1 << i)) | (lv[i] != 0 ? 1 << i : 0)); }
        const int nch = stereo ? 2 : 1; const int rp = K.ring; static const int RA[6] = { 0, 2, 0, 1, 0, 1 }, RB[6] = { 1, 3, 2, 3, 3, 2 }; const bool ring = used & 32, noise = (used & 16) || fms[0] == 4 || fms[1] == 4 || fms[2] == 4 || fms[3] == 4 || K.ffs == 4;
        bool calc[4]; for (int o = 0; o < 4; ++o) { bool u = ((used >> o) & 1) || srcm[o]; if (ring && (RA[rp] == o || RB[rp] == o)) u = true; for (int k = 0; k < 4; ++k) if (run[k] && fms[k] == o && fm[k] > 1e-5f) u = true; if (K.ffs == o && q[P_FFMA] > 1e-5f) u = true; calc[o] = run[o] && u; }
        FC F[2]; for (int k = 0; k < 2; ++k)
        {
            const float* Q = q + P_FLT + k * FN_; F[k].on = K.fon[k]; F[k].ty = K.fty[k]; float c = Q[F_CUT] + (v.pit - 60) * Q[F_KEY] + s[S_E1 + k] * Q[F_ENV] * 120 + v.vel * Q[F_VEL] * 120 + s[S_L1 + k] * Q[F_LFO] * 60 + 3.f * card (12 + k); if (v.un > 1) c += v.upos * th_ * 2; c = cl (c, 8, 136.5f); T.cut[L][k] = c;
            if (! F[k].on) { v.g[k] = -1; continue; } const float g = tnp (mn (nhz (c), sr * (os > 1 ? .7f : .44f)) * ifs * .5f); F[k].g = fst || v.g[k] < 0 ? g : v.g[k]; F[k].dg = (g - F[k].g) * iN; v.g[k] = g; F[k].res = Q[F_RES]; F[k].mor = Q[F_MORPH]; const float d = Q[F_DRV]; F[k].drv = .35f + d * d * 4.5f + d * .6f; F[k].cmp = 1 / (.35f + d * .6f + d * d * 1.7f); if (F[k].ty > 15 && F[k].on) { F[k].drv = mx (0, (d - .15f) / .85f); F[k].hz = nhz (c); }
        }
        const float rt = q[P_FROUTE], bA = mn (1, 2 * (1 - q[P_FBAL])) * (1 - rt), bB = mn (1, 2 * q[P_FBAL]); const int ffs = K.ffs; const float ffa = q[P_FFMA] * 5;
        const float ev = s[S_E3]; float e = ev; const int vc = K.vc; if (vc == 1) e = pw (ev, 1.6f); else if (vc == 2) e = ev * (1.5f - .5f * ev * ev); const float trem = 1 - q[P_LAMP] * (.5f - .5f * s[S_L3]);
        if (v.steal) { v.fade -= dt / .006f; if (v.fade < 0) v.fade = 0; } const float pa = cl (q[P_APAN] + v.upan * q[P_USPR], -1, 1), amp = e * trem * (1 - q[P_AVEL] * (1 - v.vel * v.vel)) * q[P_ALVL] * v.fade * v.fade * (3 - 2 * v.fade) * .8f / sq ((float) v.un); v.amp = ev * v.fade;
        const float aL = amp * mn (1, 1 - pa) , aR = amp * mn (1, 1 + pa); float al = v.aL, ar = v.aR; const float dal = (aL - al) * iN, dar = (aR - ar) * iN; v.aL = aL; v.aR = aR; const float ad = q[P_ADRV], adg = 1 + ad * ad * 14, adc = 1 / (1 + ad * ad * 5.5f), nc = q[P_NCOL], na = nc < 0 ? opA (12000 * ex2 (nc * 6), fs) : opA (30 * ex2 (nc * 8), fs);
        int mip[4]; for (int o = 0; o < 4; ++o) { const float fi = mx (inc[o], v.inc[o]) * ((ty[o] == 1 || ty[o] == 4) && sb[o] ? 1 + tn[o] * 2.5f : 1.f); int m = 0; while (m < Waves::NMIP - 1 && (float) Waves::harm (m) * fi > .55f) ++m; mip[o] = m; }
        // hand over to the sound path
        Shape& h = jb.s; h = Shape(); JobF& f = jb.f; jb.slot = vi; jb.first = fst; jb.init = -1; jb.fs = (int) fs; h.os = (u8) os; h.nch = (u8) nch; h.vc = (u8) (vc == 3 ? 3 : 0); h.used = (u8) (used & (48 | (run[0] ? 1 : 0) | (run[1] ? 2 : 0) | (run[2] ? 4 : 0) | (run[3] ? 8 : 0)));   // an oscillator that is off gives nothing, also while its level still glides
         h.noise = noise; h.dark = nc < 0; h.drv = ad > .003f; h.ring = (u8) (ring ? rp : 0);
        for (int o = 0; o < 4; ++o)
        {
            f.inc[o] = inc[o]; f.dinc[o] = dinc[o]; f.sh[o] = sh[o]; f.dsh[o] = dsh[o]; f.tn[o] = tn[o]; f.dtn[o] = dtn[o]; f.fm[o] = fm[o]; f.mg[o] = mg[o]; f.dmg[o] = dmg[o]; jb.mip[o] = mip[o]; jb.mine[o] = mine[o]; if (! run[o]) continue; h.run |= (u8) (1 << o); h.ty[o] = (signed char) ty[o]; h.wv[o] = (signed char) wv[o]; if (ty[o] != 0 && ty[o] != 3) h.sb[o] = (signed char) sb[o];
            if (calc[o]) h.calc |= (u8) (1 << o); if (pm[o]) h.pm |= (u8) (1 << o); if (fm[o] > 1e-5f) { h.fm |= (u8) (1 << o); h.fms[o] = (signed char) fms[o]; } h.syn[o] = (signed char) syn[o]; h.inter |= pm[o] || fm[o] > 1e-5f || syn[o] >= 0;
        } for (int o = 0; o < 4; ++o) if (! run[o]) h.syn[o] = -1;
        if (h.pm) { memcpy (f.fx, fx_, sizeof (f.fx)); memcpy (f.dfx, dfx, sizeof (f.dfx)); } for (int i = 0; i < 6; ++i) if (used >> i & 1) { memcpy (f.g0[i], g0[i], sizeof (g0[i])); memcpy (f.dg[i], dg[i], sizeof (dg[i])); }
        for (int k = 0; k < 2; ++k) { if (F[k].on) { h.fon |= (u8) (1 << k); h.fty[k] = (signed char) F[k].ty; } f.fg[k] = F[k].g; f.dfg[k] = F[k].dg; f.res[k] = F[k].res; f.mor[k] = F[k].mor; f.fdrv[k] = F[k].drv; f.cmp[k] = F[k].cmp; jb.hz[k] = F[k].hz; }
        h.ffs = (signed char) (ffa > 1e-4f && ffs >= 0 && (ffs == 4 || run[ffs]) ? ffs : -1); f.rt = rt; f.bA = bA; f.bB = bB; f.ffa = ffa; f.al = al; f.ar = ar; f.dal = dal; f.dar = dar; f.ad = ad; f.adg = adg; f.adc = adc; f.na = na; f.nc = nc;
        if (fst) { jb.init = ni; Init& z = inits[ni++]; memcpy (z.p, v.p, sizeof (z.p)); memcpy (z.p2, v.p2, sizeof (z.p2)); memcpy (z.sw, v.sw, sizeof (z.sw)); z.seed = (v.id * 2654435761u) | 1u; }
        v.first = false; if (nw) for (int k = 0; k < NENV; ++k) T.env[L][k] = s[S_E1 + k]; if (nw) for (int k = 0; k < NLFO; ++k) { const Lfo& f = v.l[k]; T.lfo[L][k] = s[S_L1 + k]; T.lph[L][k] = rnd (S[L][P_LFO + k * LN_ + L_KEY]) == 0 ? lph[L][k] : f.done ? .9999f : f.ph; T.lra[L][k][0] = f.a; T.lra[L][k][1] = f.b; }
        if ((v.steal && v.fade <= 0) || (! v.gate && v.e[2].st == 6)) v.on = false;
    }

    static void glide (float* s, const float* p, const int* st, int i, int n, float a) { for (; i < n; ++i) { const float g = s[i] + a * (p[i] - s[i]); s[i] = st[i] ? p[i] : g; } }   // knobs glide, choices switch
    void lists (int l)
    {
        LayK& k = lk[l]; const float* q = S[l]; k.prc = 0; k.nm = 0; k.lfo = 0; auto uses = [&] (int s) { if (s >= S_L1 && s < S_L1 + NLFO) k.lfo |= 1u << (s - S_L1); };
        for (int i = 0; i < NPROC; ++i) { const float* r = q + P_PROC + i * 4; const int t = rnd (r[0]); if (t > 0 && t < 9) { k.prc |= 1 << i; uses (rnd (r[1])); uses (rnd (r[2])); } }
        for (int i = 0; i < nmx[l]; ++i) { const float* r = q + P_MTX + i * 4; const int a = rnd (r[0]), d = rnd (r[1]) - 1, via = rnd (r[3]); if (! a || d < 0 || d >= NPV || ! tab().d[d].mod) continue; k.ma[k.nm] = icl (a, 0, NSRC - 1); k.md[k.nm] = d; k.mv[k.nm] = icl (via, 0, NSRC - 1); slot_[l][k.nm++] = (u8) i; uses (a); uses (via); }
        for (int o = 0; o < 4; ++o) { const float* O = q + P_OSC + o * ON_; k.on[o] = O[O_ON] > .5f; k.ty[o] = rnd (O[O_TYPE]); k.wv[o] = rnd (O[O_WAVE]); const int ra = rnd (O[O_RAT]); k.rat[o] = ra ? 12 * lg2 (RATIO[icl (ra, 1, 34)]) : -1000; k.sb[o] = rnd (O[O_SUB]); k.syn[o] = rnd (O[O_HSYN]) - 1; k.fms[o] = rnd (O[O_FMS]) - 1; if (k.fms[o] == 5) k.fms[o] = o; }
        for (int o = 0; o < 4; ++o) if (k.syn[o] == o || (k.syn[o] >= 0 && ! k.on[k.syn[o]])) k.syn[o] = -1;
        k.ffs = rnd (q[P_FFMS]) - 1; k.vc = rnd (q[P_AVCA]); k.ring = rnd (q[P_RSRC]); k.gt = rnd (q[P_GTYPE]); for (int f = 0; f < 2; ++f) { const float* Q = q + P_FLT + f * FN_; k.fon[f] = Q[F_ON] > .5f; k.fty[f] = rnd (Q[F_TYPE]); }
        for (int i = 0; i < NLFO; ++i) { const float* E = q + P_LFO + i * LN_; k.lkey[i] = rnd (E[L_KEY]); k.lshp[i] = rnd (E[L_SHP]); k.lsyn[i] = E[L_SYNC] > .5f; k.lrate[i] = E[L_RATE]; k.lhz[i] = k.lsyn[i] ? T.bpm / 60 / DIVB[divIdx (E[L_RATE])] : lfoHz (E[L_RATE]); }
    }
    // the control side of 16 samples: smoothing, arp, notes, envelopes, matrix. t is the place in the block
    void control (int t)
    {
        Rec& K = rec[t];
        const float dt = (float) BLK / sr, bpm = hostBpm > 1 ? hostBpm : P.p[GB + G_BPM]; const float a = 1 - ex (-dt / .010f); T.bpm = bpm; modes();   // poly, mono and legato keep different lists: start clean
        { const float k = 1 - ex (-dt / .008f); mwz += k * (mw - mwz); atz += k * (at - atz); pbz += k * (pb - pbz); sldz += k * (sld - sldz); if (fab (pb - pbz) < 1e-5f) pbz = pb; if (np) strum (dt); }
        if (P.p[GB + G_MPB] != mbp) mbr = mbp = P.p[GB + G_MPB]; T.mpe = mpeOn() ? seen ? 2 : 1 : 0; for (int l = 0; l < NL; ++l) { uAt[l] = uSl[l] = false; for (int i = 0; i < NSLOT; ++i) { const float* m = P.p + l * NP + P_MTX + i * 4; if (m[1] > .5f && fab (m[2]) > .001f) { uAt[l] |= rnd (m[0]) == S_AT; uSl[l] |= rnd (m[0]) == S_SLD; } } }
        for (int l = 0; l < NL; ++l) { const float* p = P.p + l * NP; int hi = NSLOT; while (hi && p[P_MTX + hi * 4 - 4] < .5f) --hi; const int was = nmx[l]; nmx[l] = hi; const int skip = P_MTX + (hi > was ? hi : was) * 4; glide (S[l], p, stp_, 0, imn (skip, P_PRET), a); glide (S[l], p, stp_, P_PRET, NPV, a); for (int k = 0; k < NLFO; ++k) { const float* E = S[l] + P_LFO + k * LN_; lph[l][k] = E[L_SYNC] > .5f && hostPlay ? fr ((float) (song / DIVB[divIdx (E[L_RATE])] - __builtin_floor (song / DIVB[divIdx (E[L_RATE])]))) : fr (lph[l][k] + dt * (E[L_SYNC] > .5f ? bpm / 60 / DIVB[divIdx (E[L_RATE])] : lfoHz (E[L_RATE]))); } }
        glide (G, P.p + GB, stp_ + NP, 0, G_SMO, a); for (int i = 0; i < 8; ++i) mac[i] = G[G_MAC + i];
        pad (dt); arp (bpm, dt); env.bpm = bpm; env.beat = song; { u32 b = 0; for (auto& v : V) if (v.on && v.gate && v.id >= b) { b = v.id; we.curPitch = v.pit; } } const int os = G[G_HQ] > .5f ? 2 : 1; K.os = os; K.bpm = bpm; K.dt = dt; K.beat = song; K.pitch = we.curPitch; K.j0 = nj; memset (jat[t], -1, sizeof (jat[t])); int cnt_ = 0;
        for (int l = 0; l < NL; ++l)
        {
            K.any[l] = false; lists (l); newest[l] = 0; for (auto& v : V) if (v.on && v.lay == l && v.id > newest[l]) newest[l] = v.id; for (auto& v : V) if (v.on && v.lay == l) { jat[t][&v - V.a] = (short) nj; jlay[nj] = (u8) l; prep (v, dt, bpm, os, jobs[nj++]); K.any[l] = true; ++cnt_; }
            // effect knobs can be modulated too: they follow the newest note of the layer, and macros, wheel and pad at any time
            float* const ia = K.ia[l]; u32& ihit = K.ihit[l]; ihit = 0; float pf[NPV]; memcpy (pf + P_PRET, P.p + l * NP + P_PRET, sizeof (float) * (P_RSND - P_PRET + 1)); pf[P_RSND] = S[l][P_RSND]; pf[P_LVOL] = S[l][P_LVOL]; pf[P_LPAN] = S[l][P_LPAN]; { const Voice* nv = nullptr; for (auto& v : V) if (v.on && v.lay == l && (! nv || v.id > nv->id)) nv = &v; if (nv) memcpy (lsrc[l], nv->src, sizeof (lsrc[l])); else { for (int i = 0; i < 8; ++i) lsrc[l][S_M1 + i] = mac[i]; lsrc[l][S_MW] = mwz; lsrc[l][S_AT] = atz; lsrc[l][S_SLD] = sldz; lsrc[l][S_PX] = px * 2 - 1; lsrc[l][S_PY] = py * 2 - 1; } float ac[P_LPAN - P_PRET + 1] {}; u32 hit = 0; const bool lon = P.p[l * NP + P_LON] > .5f; for (int i = 0; i < nmx[l]; ++i) { const float* r = S[l] + P_MTX + i * 4; const int src = rnd (r[0]), d = rnd (r[1]) - 1; if (! src || d < P_PRET || d >= NP + G_N || ! tab().d[d].mod) continue; const int via = rnd (r[3]); const float x = lsrc[l][icl (src, 0, NSRC - 1)] * r[2] * (via ? lsrc[l][icl (via, 0, NSRC - 1)] : 1.f);
                if (d <= P_LPAN) { ac[d - P_PRET] += x; hit |= 1u << (d - P_PRET); }
                else if (d >= NP) { const int g = d - NP; if (! lon || (g >= G_RK && ! slotMod (rnd (P.p[GB + g - (g - G_RK) % RN]), (g - G_RK) % RN - R_P))) continue; if (! gon[g]) { gon[g] = true; gix[ngx++] = (short) g; } gtar[g] += x; }
                else { const int g = d - P_INS, s_ = g / RN; if (! slotMod (rnd (P.p[l * NP + P_INS + s_ * RN]), g % RN - R_P)) continue; if (! (ihit >> s_ & 1)) { ihit |= 1u << s_; memset (ia + s_ * RN, 0, sizeof (float) * RN); } ia[g] += x; } } for (int d = P_PRET; d <= P_LPAN; ++d) if (hit >> (d - P_PRET) & 1) pf[d] = toV (tab().d[d], toN (tab().d[d], pf[d]) + ac[d - P_PRET]); }
            memcpy (K.pf[l], pf + P_PRET, sizeof (K.pf[l]));
        }
        while (V.top && ! V[V.top - 1].on) --V.top;
        T.voices = cnt_; T.held = nk; memset (T.keys, 0, 128); for (auto& v : V) if (v.on && v.gate) T.keys[icl (v.key, 0, 127)] |= (u8) (1 << v.lay);
        // master controls moved by the matrix of any layer, all contributions added, 10 ms smooth
        const float* PG = P.p + GB; float* const gm = K.gm; K.gmo = ngx > 0; memcpy (gm, G, sizeof (float) * G_SMO); if (ngx) { memcpy (gm, G, sizeof (float) * G_SMO); memcpy (gm + G_SMO, PG + G_SMO, sizeof (float) * (G_N - G_SMO)); int k = 0; for (int i = 0; i < ngx; ++i) { const int g = gix[i]; gof[g] += a * (gtar[g] - gof[g]); if (gtar[g] == 0 && fab (gof[g]) < 1e-5f) { gof[g] = 0; gon[g] = false; continue; } gtar[g] = 0; const PDef& D = tab().d[NP + g]; if (g < G_RK || slotMod (rnd (PG[g - (g - G_RK) % RN]), (g - G_RK) % RN - R_P)) gm[g] = toV (D, toN (D, gm[g]) + gof[g]); gix[k++] = (short) g; } ngx = k; }
        const float dk = ex (-dt / .35f); T.pk[0] *= dk; T.pk[1] *= dk; T.padX = px; T.padY = py; song += bpm / 60.0 * dt;
    }

    // ----- the sound path: voices in bundles of up to eight, then the layers, then the master -----
    static void grp (const Job* const* j, AState* const* a, whisker::VFilt (*const* z)[2], int n, float* L, float* R)
    {
       #if defined (PURR_X86)
        if (n > 4 && gLanes != 4 && hasAvx2()) { k8::run (j, a, z, n, L, R); return; }
       #endif
        for (int i = 0; i < n; i += 4) k4::run (j + i, a + i, z + i, imn (4, n - i), L, R);
    }
    void bundle (int b)
    {
        Bun& B = bun[b]; for (bool& x : B.on) x = false; const Job* j[8]; AState* a[8]; whisker::VFilt (*z[8])[2]; float dt[1]; (void) dt;
        for (int t = 0; t < nt_; ++t)
        {
            short jb[8]; int n = 0; for (int i = 0; i < B.n; ++i) if (const short k = jat[t][B.s[i]]; k >= 0) { jb[n++] = k; const Job& J = jobs[k]; if (J.init >= 0) { AState& A = as[J.slot]; const Init& I = inits[J.init]; memset (&A, 0, sizeof (A)); memcpy (A.f.p, I.p, sizeof (I.p)); memcpy (A.f.p2, I.p2, sizeof (I.p2)); memcpy (A.f.sw, I.sw, sizeof (I.sw)); A.seed = I.seed; } }
            while (n)
            {   // voices of the same layer and shape go together
                const Job& f = jobs[jb[0]]; const int l = jlay[jb[0]]; int m = 0, w = 0; for (int i = 0; i < n; ++i) { const Job& q = jobs[jb[i]]; if (i == 0 || (jlay[jb[i]] == l && q.s == f.s)) { j[m] = &q; a[m] = &as[q.slot]; z[m++] = &vfl[q.slot]; } else jb[w++] = jb[i]; } n = w;
                if (! B.on[l]) { B.on[l] = true; memset (B.o[l], 0, sizeof (B.o[l])); } grp (j, a, z, m, B.o[l][0] + t * BLK * 2, B.o[l][1] + t * BLK * 2);
            }
        }
    }
    void layer (int l, int t)
    {
        const Rec& K = rec[t]; const float bpm = K.bpm; const int os = K.os; const float* const ia = K.ia[l]; const u32 ihit = K.ihit[l]; const float* const pf = K.pf[l] - P_PRET; envL[l].bpm = K.bpm; envL[l].beat = K.beat; weL[l].curPitch = K.pitch; float (&LV)[CHK][3] = lvl[l]; bool has = false; for (int k = 0; k < nb; ++k) has |= bun[k].on[l]; float b[2][BLK * 2], o[2][BLK]; if (has || lq[l] <= 6000) for (int c = 0; c < 2; ++c) { memset (b[c], 0, sizeof (b[c])); for (int k = 0; k < nb; ++k) if (bun[k].on[l]) { const float* x = bun[k].o[l][c] + t * BLK * 2; for (int i = 0; i < BLK * 2; ++i) b[c][i] += x[i]; } }
            // back from double rate, then rid of any DC. A layer that has been silent for a while costs nothing
            if (has) lq[l] = 0; else if (lq[l] < 1 << 20) ++lq[l];
            if (lq[l] > 6000) { memset (o, 0, sizeof (o)); if (lq[l] == 6001) { memset (hist[l], 0, sizeof (hist[l])); memset (dcx[l], 0, sizeof (dcx[l])); memset (dcy[l], 0, sizeof (dcy[l])); } }
            else for (int c = 0; c < 2; ++c)
            {
                if (os == 1) memcpy (o[c], b[c], sizeof (float) * BLK); else { float* h = hist[l][c]; float ev[48 + BLK], od[48 + BLK]; memcpy (ev, h, sizeof (float) * 48); memcpy (od, h + 48, sizeof (float) * 48); for (int i = 0; i < BLK; ++i) { ev[48 + i] = b[c][2 * i]; od[48 + i] = b[c][2 * i + 1]; } float y[BLK]; for (int i = 0; i < BLK; ++i) y[i] = .5f * od[24 + i]; for (int k = 0; k < 24; ++k) { const float w = hb[k]; const float* e = ev + 25 + k; const float* f = ev + 24 - k; for (int i = 0; i < BLK; ++i) y[i] += w * (e[i] + f[i]); } memcpy (o[c], y, sizeof (y)); memcpy (h, ev + BLK, sizeof (float) * 48); memcpy (h + 48, od + BLK, sizeof (float) * 48); }
                for (int i = 0; i < BLK; ++i) { const float x = o[c][i], y = x - dcx[l][c] + .9993f * dcy[l][c]; dcx[l][c] = x; dcy[l][c] = fab (y) < 1e-15f ? 0 : y; o[c][i] = y; }
            }
            { const float* q = pf; const int pt = rnd (q[P_PRET]); if (pt > 7 || tub[l].fade > 0) { const auto& sp = whisker::kFx[whisker::FX_purrvc]; namespace z = whisker::fxp::purrvc; if (! tp[l][R_ON]) { tp[l][0] = (float) mods().back[whisker::FX_purrvc]; modDefaults (tp[l]); tp[l][R_ON] = 1; } tp[l][R_TYPE] = pt > 7 ? (float) mods().back[whisker::FX_purrvc] : 0.f; auto T_ = [&] (int k, float x) { tp[l][R_P + k] = specN (sp.ps[k], x); }; if (pt > 7) T_ (z::p_tube, (float) (pt - 8)); T_ (z::p_gain, 6 + q[P_PREA] * 74); T_ (z::p_colour, 10 + q[P_PREC] * 90); T_ (z::p_match, 1); T_ (z::p_mix, q[P_PREM]); tub[l].run (tp[l], o[0], o[1], BLK); } else if (tub[l].pend.load (std::memory_order_relaxed)) { static float z_[RN] {}; tub[l].run (z_, o[0], o[1], BLK); } }
            fx[l].run (o[0], o[1], BLK, pf, bpm); for (int i = 0; i < NINS; ++i) { const float* ip = P.p + l * NP + P_INS + i * RN; float x[RN]; if (ihit >> i & 1) { for (int k = 0; k < RN; ++k) x[k] = k < R_P || ia[i * RN + k] == 0 ? ip[k] : cl (ip[k] + ia[i * RN + k], 0, 1); ip = x; } slotRun (ins[l][i], NRK + l * NINS + i, ip, o[0], o[1], t); } memcpy (lay_[l][0] + t * BLK, o[0], sizeof (o[0])); memcpy (lay_[l][1] + t * BLK, o[1], sizeof (o[1])); const float vol = pf[P_LVOL] * (P.p[l * NP + P_LON] > .5f ? 1.f : 0.f), tl = vol * mn (1, 1 - pf[P_LPAN]), tr = vol * mn (1, 1 + pf[P_LPAN]), ts = pf[P_RSND] * pf[P_RSND]; float pk = 0; for (int i = 0; i < BLK; ++i) pk = mx (pk, mx (fab (o[0][i]), fab (o[1][i]))); T.lay[l] = mx (pk * mx (fab (tl), fab (tr)), T.lay[l] * .995f); LV[t][0] = tl; LV[t][1] = tr; LV[t][2] = ts;
    }
    void master (int t)
    {
        const Rec& K = rec[t]; const float dt = K.dt; const float* GM = K.gm; const float* PG = K.gmo ? K.gm : P.p + GB; env.bpm = K.bpm; env.beat = K.beat; we.curPitch = K.pitch; float mxL[BLK] {}, mxR[BLK] {}, sL[BLK] {}, sR[BLK] {};
        for (int l = 0; l < NL; ++l) { const float* x_ = lay_[l][0] + t * BLK; const float* y_ = lay_[l][1] + t * BLK; memcpy (we.S.tk[l].l, x_, sizeof (float) * BLK); memcpy (we.S.tk[l].r, y_, sizeof (float) * BLK); const float* v = lvl[l][t]; for (int i = 0; i < BLK; ++i) { const float u = (float) (i + 1) / BLK, x = x_[i] * lerp (gl[l][0], v[0], u), y = y_[i] * lerp (gl[l][1], v[1], u), s = lerp (gs[l], v[2], u); mxL[i] += x; mxR[i] += y; sL[i] += x * s; sR[i] += y * s; } gl[l][0] = v[0]; gl[l][1] = v[1]; gs[l] = v[2]; }
        float rL[BLK], rR[BLK]; { const int rt = rnd (GM[G_REVT]); if (rt < 4) rev.run (sL, sR, rL, rR, BLK, PG); else memset (rL, 0, sizeof (rL)), memset (rR, 0, sizeof (rR));
          if (rt > 3 || rvx.fade > 0 || rvx.pend.load (std::memory_order_relaxed)) { const auto& sp = whisker::kFx[whisker::FX_verb]; namespace z = whisker::fxp::verb; const float vb = (float) mods().back[whisker::FX_verb]; if (! rvp[R_ON]) { rvp[0] = vb; modDefaults (rvp); rvp[R_ON] = 1; } rvp[R_TYPE] = rt > 3 ? vb : 0.f; auto T_ = [&] (int k, float x) { rvp[R_P + k] = specN (sp.ps[k], x); }; if (rt > 3) T_ (z::p_type, (float) (rt - 4)); T_ (z::p_decay, .2f * ex2 (GM[G_REVS] * 6.64f)); T_ (z::p_damp, 800 * ex2 (GM[G_REVD] * 4.64f)); T_ (z::p_pre, GM[G_REVP] * 1000); T_ (z::p_mod, GM[G_REVMOD]); T_ (z::p_size, .3f + .6f * GM[G_REVS]); rvx.run (rvp, sL, sR, BLK, true); for (int i = 0; i < BLK; ++i) { rL[i] += sL[i] * .8f; rR[i] += sR[i] * .8f; } } } 
        const float rm = GM[G_REVM] * GM[G_REVM] * 1.6f, vt = GM[G_VOL]; const bool lm = GM[G_LIM] > .5f; float pl = 0, pr = 0, q0 = 0, q1 = 0;
        for (int i = 0; i < BLK; ++i) { mxL[i] += rL[i] * rm; mxR[i] += rR[i] * rm; }
        auto tone = [&] { meq.run (mxL, mxR, BLK, GM, T.eqd); bsat.run (mxL, mxR, BLK, GM); }; const bool aft = GM[G_EQPOS] > .5f; if (! aft) tone(); for (int k = 0; k < NRK; ++k) { slotRun (rk[k], k, PG + G_RK + k * RN, mxL, mxR, t); T.sgr[k] = rk[k].gr; } if (aft) tone(); for (int k = 0; k < 4; ++k) T.bsl[k] = GM[G_BSON] > .5f ? bsat.lev[k] : 0;
        for (int i = 0; i < BLK; ++i) { const float g = lerp (gvol, vt, (float) (i + 1) / BLK); float x = mxL[i] * g, y = mxR[i] * g; if (lm) lim.run (x, y); if (! (x > -100 && x < 100)) x = 0; if (! (y > -100 && y < 100)) y = 0; oL[t * BLK + i] = x; oR[t * BLK + i] = y; pl = mx (pl, fab (x)); pr = mx (pr, fab (y)); q0 += x * x; q1 += y * y; T.scope[T.scopeW] = x; T.scopeR[T.scopeW] = y; T.scopeW = (T.scopeW + 1) & (SCN - 1); } T.beat = (float) (env.beat - 64 * __builtin_floor (env.beat / 64));
        gvol = vt; T.pk[0] = mx (pl, T.pk[0]); T.pk[1] = mx (pr, T.pk[1]); T.rm[0] += (dt / .3f) * (q0 / BLK - T.rm[0]); T.rm[1] += (dt / .3f) * (q1 / BLK - T.rm[1]); T.gr = lm ? lim.gr : 1;
    }
    static void doB (void* e, int i) { ((Engine*) e)->bundle (i); } static void doL (void* e, int l) { auto& E = *(Engine*) e; for (int t = 0; t < E.nt_; ++t) E.layer (l, t); }
    void block (int k)
    {
        if (V.top > 96) k = imn (k, 4); nt_ = k; nj = ni = 0; for (int t = 0; t < k; ++t) control (t);
        // who runs with whom
        nb = 0; bool seen_[POOL] {}; short order[POOL]; int no = 0; for (int i = 0; i < nj; ++i) if (! seen_[jobs[i].slot]) { seen_[jobs[i].slot] = true; order[no++] = (short) i; }
        for (int i = 0; i < no; ++i) { const int a = order[i]; if (a < 0) continue; Bun& B = bun[nb++]; B.n = 0; B.s[B.n++] = (short) jobs[a].slot; for (int q = i + 1; q < no && B.n < 8; ++q) if (order[q] >= 0 && jlay[order[q]] == jlay[a] && jobs[order[q]].s == jobs[a].s) { B.s[B.n++] = (short) jobs[order[q]].slot; order[q] = -1; } }
        const bool share = crew && no >= crewMin; if (share && nb > 1) crew->run (doB, this, nb); else for (int b = 0; b < nb; ++b) bundle (b);
        bool voc = false; for (int l = 0; l < NL; ++l) for (int i = 0; i < NINS; ++i) { const int ty = rnd (P.p[l * NP + P_INS + i * RN]); voc |= ty > 0 && modType (ty) == whisker::FX_voc; }   // the vocoder can listen to other layers: keep strict order
        if (voc) { for (int t = 0; t < k; ++t) for (int l = 0; l < NL; ++l) { layer (l, t); for (int q = 0; q < NL; ++q) { memcpy (weL[q].S.tk[l].l, lay_[l][0] + t * BLK, sizeof (float) * BLK); memcpy (weL[q].S.tk[l].r, lay_[l][1] + t * BLK, sizeof (float) * BLK); } } }
        else if (share) crew->run (doL, this, NL); else for (int l = 0; l < NL; ++l) doL (this, l);
        for (int t = 0; t < k; ++t) master (t); T.tapW = (T.tapW + k * BLK) & (TPN - 1); oPos = 0; oLen = k * BLK;
    }
    int latency() const { return P.p[GB + G_LIM] > .5f ? lim.la : 0; }
void render (float* L, float* R, int n) { while (n > 0) { if (oPos == oLen) block (icl ((n + BLK - 1) / BLK, 1, CHK)); const int m = imn (n, oLen - oPos); memcpy (L, oL + oPos, sizeof (float) * (usize) m); memcpy (R, oR + oPos, sizeof (float) * (usize) m); L += m; R += m; n -= m; oPos += m; } }
};
}
