// Voices side by side: sounds changed while notes ring, random knobs, old and new processors, a full house of 256 voices.
#define PURR_IMPL
#include "../core/ui.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace purr;
static Patch P; static Engine E; static float L[2][48000], R[2][48000];
static bool nan_ (float x) { u32 u; memcpy (&u, &x, 4); return (u & 0x7f800000u) == 0x7f800000u; }
static bool sick() { for (int l = 0; l < NL; ++l) for (int c = 0; c < 2; ++c) if (nan_ (E.dcy[l][c])) return true; return nan_ (E.rev.zl[0][0]); }
static void fresh (int s) { E.~Engine(); new (&E) Engine; E.init (48000); loadFactory (s, P); E.load (P); E.service(); E.sync(); }
int main (int argc, char** argv)
{
    int bad = 0; const int step = argc > 1 ? atoi (argv[1]) : 1; waves(); E.init (48000);
    for (int s = 0; s < NFACT; s += step) { loadFactory (s, P); E.load (P); E.service(); E.noteOn (57, .8f); E.noteOn (64, .7f); E.render (L[0], R[0], 24000); E.noteOff (57); E.noteOff (64); float pk = 0; for (int i = 0; i < 24000; ++i) pk = mx (pk, fab (L[0][i])); if (sick() || pk < .01f || pk > 1.01f) { ++bad; printf ("sound %d after another: peak %g%s\n", s, pk, sick() ? ", broken" : ""); fresh (s); } }
    // random knobs and lists while eight notes play
    Rng r; for (int s = 0; s < NFACT; s += 3 * step) { fresh (s); for (int k = 0; k < 8; ++k) E.noteOn (40 + k * 5, .8f); for (int q = 0; q < 60; ++q) { for (int i = 0; i < 6; ++i) { const int d = (int) (r.n() % (u32) P_PRET), l = (int) (r.n() % NL); const PDef& D = tab().d[d]; E.set (l * NP + d, toV (D, r.u())); } if (q % 7 == 0) E.set ((int) (r.n() % NL) * NP + P_LON, 1); E.render (L[0], R[0], 300 + (int) (r.n() % 300)); if (sick()) { ++bad; printf ("random knobs broke sound %d at %d\n", s, q); break; } } }
    // four lanes and eight lanes give the same sound (they round a little differently)
    for (int s = 0; s < NFACT; s += 5 * step) { for (int w = 0; w < 2; ++w) { gLanes = w ? 4 : 0; fresh (s); for (int l = 0; l < NL; ++l) E.P.p[l * NP + P_NLVL] = 0; E.sync(); for (int k = 0; k < 8; ++k) E.noteOn (40 + k * 5, .8f); E.render (L[w], R[w], 9600); } gLanes = 0; double e = 0, p = 0; for (int i = 0; i < 9600; ++i) { const double d = L[0][i] - L[1][i]; e += d * d; p += (double) L[0][i] * L[0][i]; } const double db = 10 * std::log10 ((e + 1e-12) / (p + 1e-9)); if (db > -36) { ++bad; printf ("lanes: sound %d differs by %.0f dB\n", s, db); } }
    // full house
    fresh (0); E.P.p[GB + G_POLY] = 256; for (int l = 0; l < NL; ++l) { if (l) memcpy (E.P.p + l * NP, E.P.p, sizeof (float) * NP); E.P.p[l * NP + P_UNI] = 16; } E.sync(); for (int k = 0; k < 10; ++k) E.noteOn (40 + k * 5, .8f); E.render (L[0], R[0], 4800); int n = 0; for (auto& v : E.V) n += v.on && ! v.steal; if (n != 256 || sick()) { ++bad; printf ("full house: %d voices\n", n); } E.panic(); E.render (L[0], R[0], 24000); if (E.V.top) { ++bad; printf ("voices left behind: %d\n", E.V.top); }
    printf ("voices: %d problems\n", bad); return bad;
}
