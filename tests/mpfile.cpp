// Reads multi/poly files and prints what became of them. The files are private and stay out of the repo; without one it checks that broken data is refused.
#define PURR_IMPL
#include "../core/mpimport.h"
#include <cstdio>
#include <vector>
#include <cmath>
using namespace purr; static Engine E; static Patch P; static Str<28000> t;
int main (int c, char** v)
{
    int bad = 0; E.init (48000); for (int i = 1; i < c; ++i)
    {
        FILE* f = fopen (v[i], "rb"); if (! f) return 1; std::vector<u8> d (1 << 20); d.resize (fread (d.data(), 1, d.size(), f)); fclose (f); Report R; if (auto* e = readMultiPoly (d.data(), (int) d.size(), P, R)) { printf ("%s\n", e); ++bad; continue; } write (P, t); printf ("%s\n", t.s); for (int k = 0; k < R.n; ++k) printf (" - %s\n", R.l[k].s);
        E.load (P); E.service(); static float L[96000], S[96000]; E.render (L, S, 4800); for (int n : { 57, 60, 64 }) E.noteOn (n, .8f); E.render (L, S, 96000); double s = 0, pk = 0; for (int k = 0; k < 96000; ++k) { s += L[k] * L[k] + S[k] * S[k]; pk = fmax (pk, fmax (fabs (L[k]), fabs (S[k]))); } printf (" voices %d, level %.1f dB, peak %.2f\n\n", E.T.voices, 10 * log10 (s / 192000), pk); E.panic(); E.render (L, S, 48000);
        // damaged copies must never crash
        Rng r; for (int k = 0; k < 3000; ++k) { auto x = d; const int m = 1 + (int) (r.n() % 12u); for (int j = 0; j < m; ++j) x[r.n() % (u32) x.size()] = (u8) r.n(); if (k % 3 == 0) x.resize (r.n() % (u32) x.size() + 1); Report q; static Patch z; if (! readMultiPoly (x.data(), (int) x.size(), z, q)) for (int j = 0; j < NT; ++j) if (! (z.p[j] >= def (j).lo && z.p[j] <= def (j).hi)) { ++bad; printf ("out of range %d\n", j); break; } }
    }
    { Report R; const u8 z[12] = { 'K', 'o', 'r', 'g', 255, 255, 255, 255, 1, 2, 3, 4 }; if (! readMultiPoly (z, 12, P, R) || ! readMultiPoly (z, 0, P, R)) ++bad; } printf ("problems: %d\n", bad); return bad;
}
