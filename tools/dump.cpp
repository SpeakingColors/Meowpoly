// Lists controls, effects and sounds as text for the manual.
#define PURR_IMPL
#include "../core/ui.h"
#include <cstdio>
using namespace purr;
int main()
{
    static Patch P; P.init(); for (int i = 0; i < NP + G_N; ++i) { if (i >= P_INS && i < NP && (i > P_INS + 1)) continue; const int g = i - NP; if (g >= G_RK && g > G_RK + 1) continue; if (i >= NP && g >= G_EQ + QN_ && g < G_RK) continue; const int k = i < NP ? i : GB + g; const PDef& d = def (k); if (d.unit == U_RACK) continue; Str<28> a, b, c; if (d.ch) { a.i (cnt (d.ch)).a (" choices"); } else { valText (k, d.lo, P.p, a); valText (k, d.hi, P.p, b); } valText (k, d.def, P.p, c); printf ("%s\t%s\t%s%s%s\t%s\t%s\n", N_GRP[d.grp], d.name.s, a.s, d.ch ? "" : " to ", b.s, c.s, d.tip); }
    for (int i = 1; i <= mods().n; ++i) { const auto& s = modSpec (i); printf ("@\t%s\t%s\t%s\n", s.cat, s.name, s.tip); } for (int i = 0; i < NFACT; ++i) { Str<40> n; Str<16> c; Ui::nameCat (FACT[i], n, c); printf ("#\t%s\t%s\n", c.s, n.s); }
}
