// Reads multi/poly files and prints what became of them. The files are private and stay out of the repo; without one it checks that broken data is refused.
#define PURR_IMPL
#include "../core/mpexport.h"
#include <cstdio>
#include <vector>
#include <cmath>
using namespace purr; static Engine E; static Patch P; static Str<28000> t;
// a small made up frame, so the writer can be tested without anyone's file
static std::string frame()
{
    Pm h; { Pm& a = h.at (2, 0); a.str (1, "Performance"); h.at (2, 1).str (1, "ObjectInfo"); } Pm F; F.str (1, "x"); for (int l = 0; l < 4; ++l) { Pm& T = F.at (2, l); T.at (10).at (1).at (6); Pm& M = T.at (10).at (2).at (3).at (3); Pm& co = M.at (1); for (int i = 0; i < 11; ++i) { Pm& m = co.at (1, i); if (i >= 3 && i < 6) m.at (23); else if (i >= 6) m.at (10); else m.at (30); } Pm& os = M.at (12); for (int o = 0; o < 4; ++o) os.at (1, o); for (int k = 0; k < 2; ++k) M.at (13).at (2, k).at (30); Pm& G = M.at (19).at (4); for (int i = 0; i < 2; ++i) G.at (21).at (2, i); for (int i = 0; i < 5; ++i) G.at (22, i).at (i ? 57 : 56).at (1, 0); } for (int i = 0; i < 8; ++i) F.at (20, i); F.at (10); F.at (24); F.at (21).B (19, true); F.at (25).at (10); Pm I; I.at (1); I.str (2, "x");
    return korgJoin ({ "a", korgJoin ({ h.text(), F.text(), I.text() }) });
}
// every sound of ours goes out and comes back
static int there (const std::string& fr)
{
    int bad = 0, all = 0, off = 0; static Patch A, B; for (int s = 0; s < NFACT; ++s)
    {
        loadFactory (s, A); std::string o, o2; Report R, Q; if (auto* e = writeMultiPoly (A, fr, o, R, (u32) s + 1)) { printf ("sound %d: %s\n", s, e); return 1; } if (auto* e = readMultiPoly ((const u8*) o.data(), (int) o.size(), B, Q)) { printf ("sound %d back: %s\n", s, e); return 1; } writeMultiPoly (A, o, o2, Q, (u32) s + 1); if (o != o2) { ++bad; printf ("sound %d: writing twice is not the same\n", s); }
        if (! seq (A.name.s, B.name.s)) ++bad; for (int l = 0; l < NL; ++l) { const float* a = A.p + l * NP; const float* b = B.p + l * NP; if ((a[P_LON] > .5f) != (b[P_LON] > .5f)) { ++bad; printf ("sound %d layer %d on\n", s, l); continue; } if (a[P_LON] < .5f) continue;
            for (int k : { (int) P_FROUTE, (int) P_DRIFT, (int) P_VARI, (int) P_UNI, (int) P_UDET, (int) P_USPR, (int) P_UTHK, (int) P_GTIME, (int) P_VMODE, (int) P_BEND, (int) P_LPIT, (int) P_E4P, (int) P_KLO, (int) P_KHI, (int) P_AVEL, (int) P_LAMP, (int) P_TRN, P_ENV + E_ATT, P_ENV + E_DEC, P_ENV + E_SUS, P_ENV + 2 * EN_ + E_REL, P_ENV + 2 * EN_ + E_SUS, P_LFO + L_RATE, P_LFO + 3 * LN_ + L_RATE, P_LFO + L_SHP }) { ++all; if (fab (toN (tab().d[k], a[k]) - toN (tab().d[k], b[k])) > .012f) { ++off; } }
            for (int o = 0; o < NOSC; ++o) if (a[P_OSC + o * ON_ + O_ON] > .5f) for (int k : { (int) O_LVL, (int) O_PAN, (int) O_AB }) { ++all; if (fab (a[P_OSC + o * ON_ + k] - b[P_OSC + o * ON_ + k]) > .012f) ++off; } for (int f = 0; f < 2; ++f) if (a[P_FLT + f * FN_ + F_ON] > .5f) for (int k : { (int) F_CUT, (int) F_RES, (int) F_ENV, (int) F_LFO, (int) F_KEY }) { ++all; const int d = P_FLT + f * FN_ + k; if (fab (toN (tab().d[d], a[d]) - toN (tab().d[d], b[d])) > .012f) ++off; } }
    }
    printf ("%d controls written and read back, %d came back different\n", all, off); return bad + (off > all / 100);
}
int main (int c, char** v)
{
    waves(); { const std::string fr = frame(); int e = there (fr); static Patch z; loadFactory (3, z); Rng r; for (int k = 0; k < 3000; ++k) { auto x = fr; const int m = 1 + (int) (r.n() % 12u); for (int j = 0; j < m; ++j) x[r.n() % (u32) x.size()] = (char) r.n(); if (k % 3 == 0) x.resize (r.n() % (u32) x.size() + 1); std::string o; Report q; writeMultiPoly (z, x, o, q, 1); } if (e) { printf ("problems: %d\n", e); return e; } }
    for (int i = 1; i < c; ++i) { FILE* f = fopen (v[i], "rb"); if (! f) return 1; std::string d (1 << 20, 0); d.resize (fread (&d[0], 1, d.size(), f)); fclose (f); if (int e = there (d)) return e; }
    int bad = 0; E.init (48000); for (int i = 1; i < c; ++i)
    {
        FILE* f = fopen (v[i], "rb"); if (! f) return 1; std::vector<u8> d (1 << 20); d.resize (fread (d.data(), 1, d.size(), f)); fclose (f); Report R; if (auto* e = readMultiPoly (d.data(), (int) d.size(), P, R)) { printf ("%s\n", e); ++bad; continue; } write (P, t); printf ("%s\n", t.s); for (int k = 0; k < R.n; ++k) printf (" - %s\n", R.l[k].s);
        E.load (P); E.service(); static float L[96000], S[96000]; E.render (L, S, 4800); for (int n : { 57, 60, 64 }) E.noteOn (n, .8f); E.render (L, S, 96000); double s = 0, pk = 0; for (int k = 0; k < 96000; ++k) { s += L[k] * L[k] + S[k] * S[k]; pk = fmax (pk, fmax (fabs (L[k]), fabs (S[k]))); } printf (" voices %d, level %.1f dB, peak %.2f\n\n", E.T.voices, 10 * log10 (s / 192000), pk); E.panic(); E.render (L, S, 48000);
        // damaged copies must never crash
        Rng r; for (int k = 0; k < 3000; ++k) { auto x = d; const int m = 1 + (int) (r.n() % 12u); for (int j = 0; j < m; ++j) x[r.n() % (u32) x.size()] = (u8) r.n(); if (k % 3 == 0) x.resize (r.n() % (u32) x.size() + 1); Report q; static Patch z; if (! readMultiPoly (x.data(), (int) x.size(), z, q)) for (int j = 0; j < NT; ++j) if (! (z.p[j] >= def (j).lo && z.p[j] <= def (j).hi)) { ++bad; printf ("out of range %d\n", j); break; } }
    }
    { Report R; const u8 z[12] = { 'K', 'o', 'r', 'g', 255, 255, 255, 255, 1, 2, 3, 4 }; if (! readMultiPoly (z, 12, P, R) || ! readMultiPoly (z, 0, P, R)) ++bad; } printf ("problems: %d\n", bad); return bad;
}
