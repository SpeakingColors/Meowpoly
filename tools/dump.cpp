#define PURR_IMPL
#include "../core/ui.h"
#include <cstdio>
using namespace purr; int main () { static float a[NT]; for (int i = 0; i < NT; ++i) a[i] = def (i).def; for (int i = 0; i < NP + G_N; ++i) { if (i > P_NLVL - ON_ * 3 - 1 && i < P_NLVL) continue; const int k = i < NP ? i : GB + i - NP; const PDef& d = tab().d[i]; Str<28> x, y, z; valText (k, d.lo, a, x); valText (k, d.hi, a, y); valText (k, d.def, a, z); printf ("%s\t%s\t%s to %s\t%s\t%s\n", N_GRP[d.grp], d.name.s, x.s, y.s, z.s, d.tip); } for (auto f : FACT) { Str<40> n; Str<16> c; Ui::nameCat (f, n, c); printf ("#\t%s\t%s\n", c.s, n.s); } }
