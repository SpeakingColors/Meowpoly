// The helpers must give exactly the same sound as one core, and never lose or repeat a piece.
#define PURR_IMPL
#include "../core/ui.h"
#include "../src/Crew.h"
#include <cstdio>
#include <thread>
#include <vector>
#include <chrono>
using namespace purr;
static std::atomic<int> hits[64]; static int bad = 0;
static void one (void*, int i) { hits[i].fetch_add (1); }
int main (int argc, char** argv)
{
    const int rounds = argc > 1 ? atoi (argv[1]) : 200000, W = 3; CrewPool c; std::vector<std::thread> th; c.open (W); for (int i = 0; i < W; ++i) th.emplace_back ([&c, i] { c.work (i); });
    for (int r = 0; r < rounds; ++r) { const int n = 1 + r % 40; for (int i = 0; i < 64; ++i) hits[i].store (0, std::memory_order_relaxed); c.run (one, nullptr, n); for (int i = 0; i < 64; ++i) if (hits[i] != (i < n)) ++bad; if (r % 5000 == 0) std::this_thread::sleep_for (std::chrono::milliseconds (1)); }
    printf ("%d rounds, %d wrong pieces\n", rounds, bad);
    static Engine A, B; static Patch P; static float a[2][4800], b[2][4800]; int diff = 0; waves(); const int step = argc > 2 ? atoi (argv[2]) : 6;
    for (int s = 0; s < NFACT; s += step)
    {
        for (Engine* e : { &A, &B }) { e->~Engine(); new (e) Engine; e->init (48000); loadFactory (s, P); for (int l = 0; l < NL; ++l) P.p[l * NP + P_LON] = 1; P.p[GB + G_POLY] = 128; e->load (P); e->service(); e->sync(); }
        B.crew = &c; B.crewMin = 2; for (Engine* e : { &A, &B }) for (int k = 0; k < 8; ++k) e->noteOn (45 + k * 4, .8f);
        A.render (a[0], a[1], 4800); for (int p = 0, n; p < 4800; p += n) { n = imn (4800 - p, 4800); B.render (b[0] + p, b[1] + p, n); }
        bool rnd_ = false; for (int l = 0; l < NL; ++l) for (int i = 0; i < NINS; ++i) rnd_ |= rnd (P.p[l * NP + P_INS + i * RN]) > 0; if (memcmp (a, b, sizeof (a)) && ! rnd_) { ++diff; printf ("  %s differs\n", FACT[s]); }
    }
    c.quit(); for (auto& t : th) t.join(); printf ("%d sounds differ with helpers\n", diff); return bad || diff;
}
