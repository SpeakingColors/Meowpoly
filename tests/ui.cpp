// The window without a screen: every effect draws in both sizes, every handle moves what it says, every control the search offers can be found, junk input is survived.
#define PURR_IMPL
#include "../core/ui.h"
#include <cstdio>
#include <vector>
#include <cmath>
using namespace purr;
struct H0 : Host { int gest = 0; void param (int, float) override {} void gesture (int, bool o) override { gest += o ? 1 : -1; } void step (int, int, int, float) override {} void patch() override {} void note (int, float) override {} void wheel (int, float) override {} void pad (int, float, float) override {} void panic() override {} void url (int) override {} void copy (const char*) override {} void paste() override {} void saveUser (int) override {} void saveFx (int) override {} void prefs() override {} void resetSize() override {} void waves() override {} void waveAdd (int) override {} bool folders() override { return true; } };
static Ui U; static Engine E; static H0 host; static u32 cmd[400000]; static char txt[200000]; static int bad = 0; static double tm_ = 1; static float ob[2][4096];
static int frame() { E.view[0] = U.vs[0]; E.view[1] = U.vs[1]; for (int i = 0; i < NT; ++i) if (E.P.p[i] != U.P.p[i]) E.set (i, U.P.p[i]); E.service(); E.render (ob[0], ob[1], 1600); U.T = E.T; const int n = U.draw (tm_ += .033); for (int i = 0; i < n && cmd[i];) { const float* d = (const float*) (cmd + i); int l = 0; switch (cmd[i]) { case C_FILL: l = 7; break; case C_STROKE: l = 8; break; case C_POLY: l = 5 + 2 * (int) cmd[i + 1]; break; case C_TEXT: l = 10; break; case C_CIRC: l = 6; break; case C_ARC: l = 8; break; case C_IMG: l = 6; break; case C_CLIP: l = 5; break; case C_UNCLIP: l = 1; break; case C_GRAD: l = 8; break; default: printf ("bad command %u at %d\n", cmd[i], i); ++bad; return n; } const int a = cmd[i] == C_POLY ? 5 : 1, b = cmd[i] == C_POLY ? l : cmd[i] == C_UNCLIP ? 1 : cmd[i] == C_CIRC ? 4 : 5; for (int k = a; k < b; ++k) if (! (d[k] > -20000 && d[k] < 20000)) { if (cmd[i] == C_IMG && k == 1) continue; printf ("wild number %g in command %u\n", d[k], cmd[i]); ++bad; return n; } i += l; } return n; }
int main()
{
    U.host = &host; U.cmd = cmd; U.ccap = 399000; U.txt = txt; U.tcap = 199000; U.init(); E.init (48000); E.load (U.P); E.service(); E.noteOn (57, .8f); E.noteOn (61, .8f); U.page = 4; U.sub = 3; int most = 0, grips = 0;
    for (int t = 1; t <= mods().n; ++t) for (int where = 0; where < 3; ++where)
    {
        U.sub = where ? 0 : 3; U.insBig = where == 2 ? 0 : -1; const int b = where ? P_INS : GB + G_RK; U.tap (b, (float) t); for (int k = 0; k < 4; ++k) most = imx (most, frame());
        const int before = bad; for (int s = 0; s < 6; ++s) { for (int i = 0; i < modSpec (t).np; ++i) U.tap (b + R_P + i, s == 0 ? 0.f : s == 1 ? 1.f : U.rng.u()); most = imx (most, frame()); frame(); } if (bad != before) printf ("  in %s, place %d\n", modSpec (t).name, where);
        U.tap (b, 0); U.tap (b, (float) t); frame(); std::vector<Hit> hs; for (int i = 0; i < U.nh; ++i) if (U.hits[i].k == H_FV && (U.hits[i].p == -1 || (U.hits[i].p >= b && U.hits[i].p < b + RN)) && (U.hits[i].a == -1 || (U.hits[i].a >= b && U.hits[i].a < b + RN))) hs.push_back (U.hits[i]);
        if (hs.empty() && t != mods().back[whisker::FX_tune]) { printf ("no handle: %s, place %d\n", modSpec (t).name, where); ++bad; } for (auto& h : hs) { const float cx = h.x + h.w / 2, cy = h.y + h.h / 2; const float p0 = h.p >= 0 ? U.v (h.p) : 0, a0 = h.a >= 0 ? U.v (h.a) : 0; U.down (cx, cy, 0); const bool mine = U.drag.k == H_FV && U.drag.p == h.p && U.drag.a == h.a; U.move (cx - 40, cy + 40, 0); frame(); const float p1 = h.p >= 0 ? U.v (h.p) : 0, a1 = h.a >= 0 ? U.v (h.a) : 0; U.move (cx + 40, cy - 40, 0); frame(); const float p2 = h.p >= 0 ? U.v (h.p) : 0, a2 = h.a >= 0 ? U.v (h.a) : 0; U.up (cx, cy); if (mine) { ++grips; if (h.p >= 0 && p1 == p0 && p2 == p0) { printf ("handle does not move %s: %s\n", modSpec (t).name, modSpec (t).ps[h.p - b - R_P].label); ++bad; } if (h.a >= 0 && a1 == a0 && a2 == a0) { printf ("handle does not move %s: %s\n", modSpec (t).name, modSpec (t).ps[h.a - b - R_P].label); ++bad; } } U.dbl (cx, cy); U.wheel (cx, cy, 1, 0); if (mine) U.undo (-1); U.menu = M_NONE; frame(); }
        U.tap (b, 0);
    }
    if (host.gest) { printf ("gestures left open: %d\n", host.gest); ++bad; }
    // search: every control that can be offered leads somewhere
    int miss = 0, all = 0; Str<60> n, g; for (int j = 0; j < NP + G_N; ++j) { const int p = j < G_N ? GB + j : j - G_N; const auto& d = def (p); if (d.unit == U_RACK) continue; const int m = p < GB ? p : -1; if (m >= P_MTX && m < P_MTX + NSLOT * 4) continue; ++all; U.locP = -1; U.locate (p); if (U.locP != p && (U.locP < 0 || U.locP != Ui::near_ (p))) { U.nameOf (p, n, g); if (miss++ < 30) printf ("  not on any page: %s (%s)\n", n.s, g.s); } U.dlg = 0; } printf ("%d controls searched, %d are not on a page as a knob\n", all, miss);
    for (const char* q : { "unison", "glide", "cutoff", "saw", "slope", "voices", "zzzz" }) { U.press (B_SEARCH); for (const char* c = q; *c; ++c) U.key (*c); frame(); printf ("search %s: %d results\n", q, U.srN); U.key (13); frame(); U.dlg = 0; }
    // random clicks and drags over the whole window
    Rng r; for (int k = 0; k < 30000; ++k) { const float x = r.u() * UW, y = r.u() * UH; const int w = (int) (r.u() * 8); if (w < 3) U.down (x, y, w == 2 ? 2 : 0); else if (w < 5) U.move (x, y, 0); else if (w == 5) U.up (x, y); else if (w == 6) U.wheel (x, y, r.u() < .5f ? 1.f : -1.f, 0); else if (r.u() < .2f) U.dbl (x, y); else U.key ((int) (r.u() * 128)); if (k % 8 == 0) frame(); if (bad > 20) break; } U.up (0, 0);
    printf ("%d handles tried, largest frame %d words\nproblems: %d\n", grips, most, bad); return bad > 0;
}
