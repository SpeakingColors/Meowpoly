// Preset text format, shared by factory sounds, saved sounds, projects and import/export. All sounds are our own.
#pragma once
#include "engine.h"
namespace purr
{
static const char* const SRCC[NSRC] = { "-", "E1", "E2", "E3", "E4", "L1", "L2", "L3", "L4", "L5", "VEL", "KEY", "MW", "AT", "PB", "RND", "CRD", "UNI", "LA", "LB", "LC", "LD", "PX", "PY", "PD", "PA", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "P1", "P2", "P3", "P4", "ONE" };
inline int findL (const char* id) { for (int i = 0; i < NP; ++i) if (seq (tab().d[i].id.s, id)) return i; return -1; }
inline int findG (const char* id) { for (int i = 0; i < G_N; ++i) if (seq (tab().d[NP + i].id.s, id)) return i; static const char* const old[4][2] = { { "eql", "q1g" }, { "eqm", "q4g" }, { "eqf", "q4f" }, { "eqh", "q8g" } }; for (auto& o : old) if (seq (id, o[0])) return findG (o[1]); return -1; }
// "Name|Category|tokens": A: B: C: D: G: choose the target, id=value sets, >SRC,id,amount,VIA adds a mod slot, #lane=v,v,.. sets steps,
// @slot=module;control=value;.. fills an effect slot (1 to 2 inserts of a layer, 1 to 8 in the rack), ~osc="name" picks one of your own waves. Unknown words are skipped.
inline bool parse (const char* t, Patch& P)
{
    P.init(); P.name.clr(); P.cat.clr(); while (*t && *t != '|') P.name.c (*t++); if (*t != '|') return false; ++t; while (*t && *t != '|') P.cat.c (*t++); if (*t != '|') return false; ++t; int L = 0; bool glob = false;
    auto stop = [] (char c) { return ! c || c == ' ' || c == '\n' || c == '\r'; };
    while (*t)
    {
        while (*t == ' ' || *t == '\n' || *t == '\r') ++t; if (! *t) break;
        if (t[1] == ':') { if (*t == 'G') glob = true; else if (*t >= 'A' && *t <= 'D') { glob = false; L = *t - 'A'; P.p[L * NP + P_LON] = 1; } t += 2; continue; }
        if (*t == '>')
        {
            ++t; Str<14> w[4]; int k = 0; while (! stop (*t)) { if (*t == ',') { ++t; if (++k > 3) break; continue; } w[k].c (*t++); } int a = -1, v = 0; for (int i = 0; i < NSRC; ++i) { if (seq (SRCC[i], w[0].s)) a = i; if (seq (SRCC[i], w[3].s)) v = i; } const int d = findL (w[1].s); const char* q = w[2].s; const float am = cl (toF (q), -1, 1);
            if (a > 0 && d >= 0) for (int i = 0; i < NSLOT; ++i) { float* r = P.p + L * NP + P_MTX + i * 4; if (r[0] < .5f) { r[0] = (float) a; r[1] = (float) (d + 1); r[2] = am; r[3] = (float) v; break; } }
        }
        else if (*t == '@')
        {
            ++t; const int k = *t - '1'; if (*t) ++t; if (*t == '=') ++t; Str<14> w; while (*t && *t != ';' && ! stop (*t)) w.c (*t++); int ty = 0; for (int i = 1; i <= mods().n; ++i) if (seq (modSpec (i).type, w.s)) ty = i; const bool ok = k >= 0 && k < (glob ? NRK : NINS) && ty; float* r = P.p + (glob ? GB + G_RK : L * NP + P_INS) + icl (k, 0, 7) * RN; if (ok) { r[R_TYPE] = (float) ty; r[R_ON] = 1; modDefaults (r); }
            while (*t == ';') { ++t; Str<14> n; while (*t && *t != '=' && *t != ';' && ! stop (*t)) n.c (*t++); if (*t != '=') continue; ++t; const float v = toF (t); if (! ok) continue; if (seq (n.s, "off")) r[R_ON] = 0; else { const auto& s = modSpec (ty); for (int i = 0; i < s.np; ++i) if (seq (s.ps[i].key, n.s)) r[R_P + i] = specN (s.ps[i], v); } while (*t && *t != ';' && ! stop (*t)) ++t; }
        }
        else if (*t == '~') { ++t; const int k = *t - '1'; if (*t) ++t; if (*t == '=') ++t; Str<48> n; if (*t == '"') { ++t; while (*t && *t != '"') n.c (*t++); if (*t) ++t; } if (k >= 0 && k < NOSC && ! glob) P.uw[L][k] = n; }
        else if (*t == '#') { ++t; const int a = *t - '0'; if (*t) ++t; if (*t == '=') ++t; if (a >= 0 && a < NLANE) { int n = 0; while (! stop (*t) && n < NSTEP) { const char* b = t; const float v = toF (t); if (t == b) { ++t; continue; } P.st[L][a][n++] = cl (v, a ? -1.f : 0.f, 1); if (*t == ',') ++t; } if (n) P.p[L * NP + P_MLEN + a] = (float) n; } }
        else { Str<14> id; while (*t != '=' && ! stop (*t)) id.c (*t++); if (*t == '=') { ++t; const float v = toF (t); const int i = glob ? findG (id.s) : findL (id.s); if (i >= 0) { const PDef& d = tab().d[glob ? NP + i : i]; P.p[glob ? GB + i : L * NP + i] = cl (stepped (d) ? flo (v + .5f) : v, d.lo, d.hi); } } }
        while (! stop (*t)) ++t;
    }
    return true;
}
template <int N> inline void writeSlot (const float* r, int k, Str<N>& o)
{
    const int ty = rnd (r[R_TYPE]); if (! ty) return; const auto& s = modSpec (ty); float d[RN]; d[0] = r[0]; modDefaults (d); o.a (" @").i (k + 1).c ('=').a (s.type); if (r[R_ON] < .5f) o.a (";off=1");
    for (int i = 0; i < s.np; ++i) if (fab (d[R_P + i] - r[R_P + i]) > 1e-6f) { const float v = specV (s.ps[i], r[R_P + i]); o.c (';').a (s.ps[i].key).c ('=').f (v, fab (v) < 10 ? 6 : 4); }
}
template <int N> inline void write (const Patch& P, Str<N>& o)
{
    o.clr().a (P.name.s).c ('|').a (P.cat.s).c ('|'); auto num = [&] (const PDef& d, float v) { if (stepped (d)) o.i (rnd (v)); else o.f (v, 6); };
    for (int l = 0; l < NL; ++l)
    {
        const float* q = P.p + l * NP; const bool on = q[P_LON] > .5f; bool head = false; auto h = [&] { if (! head) { o.a ("\n").c ((char) ('A' + l)).a (":"); head = true; } }; if (on) h();
        for (int i = 0; i < NPV; ++i) { const PDef& d = tab().d[i]; if (i == P_LON) continue; if (fab (q[i] - d.def) > 1e-6f * (d.hi - d.lo)) { h(); if (i >= P_MTX && i < P_PRET) { if ((i - P_MTX) % 4) { if (q[P_MTX + (i - P_MTX) / 4 * 4] > .5f) continue; } else { const float* r = q + i; const int t = rnd (r[1]); if (t < 1) continue; o.a (" >").a (SRCC[icl (rnd (r[0]), 0, NSRC - 1)]).c (',').a (tab().d[t - 1].id.s).c (',').f (r[2], 4).c (',').a (SRCC[icl (rnd (r[3]), 0, NSRC - 1)]); continue; } } else { o.c (' ').a (d.id.s).c ('='); num (d, q[i]); } } }
        for (int i = 0; i < NINS; ++i) if (q[P_INS + i * RN] > .5f) { h(); writeSlot (q + P_INS + i * RN, i, o); }
        for (int i = 0; i < NOSC; ++i) if (P.uw[l][i].n) { h(); o.a (" ~").i (i + 1).a ("=\"").a (P.uw[l][i].s).c ('"'); }
        for (int a = 0; a < NLANE; ++a) { bool df = false; for (int s = 0; s < NSTEP; ++s) df |= fab (P.st[l][a][s] - (a ? 0.f : 1.f)) > 1e-5f; if (df) { h(); o.a (" #").i (a).c ('='); const int n = rnd (q[P_MLEN + a]); for (int s = 0; s < n; ++s) { if (s) o.c (','); o.f (P.st[l][a][s], 3); } } }
        if (head && ! on) o.a (" lon=0");
    }
    o.a ("\nG:"); for (int i = 0; i < G_RK; ++i) { const PDef& d = tab().d[NP + i]; if (fab (P.p[GB + i] - d.def) > 1e-6f * (d.hi - d.lo)) { o.c (' ').a (d.id.s).c ('='); num (d, P.p[GB + i]); } } for (int i = 0; i < NRK; ++i) writeSlot (P.p + GB + G_RK + i * RN, i, o);
}

// shorthand: 3 oscillators on
#define O2 " o2on=1"
#define O3 " o2on=1 o3on=1"
#define O4 " o2on=1 o3on=1 o4on=1"
static const char* const FACT[] = {
"Init|Init|A:",
"Four Paws Saw|Lead|A:" O4 " o1fin=-11 o2fin=9 o3oct=1 o3fin=-4 o4oct=-1 o4fin=3 o3lvl=.4 o4lvl=.5 facu=112 fare=.12 faen=.06 e1de=.6 uni=3 ude=22 usp=.9 e3rl=.25 e3su=.9 xmt=1 xmm=.3 xdt=2 xdl=.647 xdm=.2 xrs=.45 G: pol=32",
"Sunrise Hands Up|Lead|A: o1wav=10 o1ton=.62 o1shp=.8 o2on=1 o2wav=10 o2oct=1 o2ton=.55 o2shp=.7 o2lvl=.4 o3on=1 o3wav=1 o3oct=-1 o3lvl=.3 facu=122 fbon=1 fbcu=38 frt=1 e3at=.001 e3de=.8 e3su=.7 e3rl=.3 adr=.25 xdt=2 xdl=.588 xdm=.25 xdf=.45 xrs=.55 G: rvs=.55",
"Hardstyle Claw|Lead|A:" O3 " o1wav=0 o2wav=3 o2fin=8 o2ton=.4 o3wav=0 o3oct=1 o3fin=-7 o3lvl=.45 uni=3 ude=26 usp=.8 faty=2 facu=104 fare=.3 fadr=.6 faen=.05 e1de=.2 adr=.7 avc=1 xpt=1 xpa=.55 xpc=.85 xdt=2 xdl=.588 xdm=.22 xrs=.5 e3su=.95 e3rl=.18 gti=.03",
"Screaming Tabby|Lead|A:" O2 " o1syn=2 o1oct=1 o1wav=0 o1shp=.2 o2wav=0 o2lvl=.25 faty=3 facu=96 fare=.55 faen=.1 e1at=.02 e1de=.9 e1su=.4 >E4,o1sem,.5 e4de=.7 e4su=.2 adr=.5 vmo=2 gti=.06 xdt=3 xdl=.647 xdm=.3 xrs=.4 e3su=.9 >MW,o1shp,.6",
"Whistle Tail|Lead|A: o1wav=9 o1ton=.55 o2on=1 o2wav=2 o2lvl=.2 nlv=.03 nco=.6 facu=100 fake=.8 vmo=2 gti=.09 gty=2 lpi=.004 l4fd=.5 l4sh=1 e3at=.03 e3su=.9 e3rl=.25 xdt=3 xdl=.647 xdm=.3 xrs=.6",
"Neon Alley Lead|Lead|A:" O3 " o1wav=3 o1ton=.6 o1shp=.3 o2wav=3 o2fin=12 o2shp=.4 o3wav=1 o3oct=-1 o3lvl=.4 faty=1 facu=98 fare=.2 faen=.08 e1de=1.2 e1su=.3 vmo=1 gti=.05 lpi=.003 l4fd=.4 xmt=2 xmm=.5 xdt=3 xdl=.647 xdm=.3 xrs=.5 e3su=.85 e3rl=.35",
"Laser Pointer|Lead|A: o1typ=1 o1wav=23 o1shp=.3 o2on=1 o2typ=1 o2wav=7 o2shp=.5 o2oct=-1 facu=126 >E4,o1shp,.5 e4de=.5 e4p=.02 vmo=1 gti=.02 xmt=3 xmm=.3 xdt=2 xdl=.588 xdm=.25 xrs=.35 e3su=.8",
"Hoover Cat|Lead|A:" O3 " o1wav=4 o1shp=.5 o2wav=1 o2shp=.5 o2oct=-1 o3wav=0 o3oct=1 o3lvl=.35 l5rt=.42 l5sh=0 lsh=.55 uni=4 ude=34 usp=.85 vmo=2 gti=.12 gty=2 e4at=.001 e4de=.18 e4p=-.12 facu=112 xmt=1 xmr=.55 xmd=.7 xmm=.6 adr=.35 xrs=.4 e3su=.95 e3rl=.2",
"Rave Kitten Stab|Stab|A:" O4 " o1sem=0 o2sem=3 o3sem=7 o4sem=10 o1wav=0 o2wav=0 o3wav=0 o4wav=1 facu=74 fare=.25 faen=.22 e1de=.22 e3de=.35 e3su=0 e3rl=.12 uni=2 ude=14 adr=.4 xpt=1 xpa=.3 xrs=.5 xdt=2 xdl=.588 xdm=.18",
"Pounce Pluck|Pluck|A:" O3 " o1fin=-9 o2fin=9 o3oct=1 o3lvl=.35 facu=58 fare=.22 faen=.38 e1de=.19 e1rl=.15 e3de=.45 e3su=0 e3rl=.25 uni=3 ude=20 xdt=2 xdl=.588 xdf=.5 xdm=.3 xrs=.5 >VEL,faen,.12",
"Glass Whiskers|Pluck|A: o1typ=1 o1wav=3 o1shp=.3 o1lvl=.6 o2on=1 o2typ=1 o2wav=19 o2oct=1 o2shp=.4 o2lvl=.3 facu=118 e3de=1.4 e3su=0 e3rl=1.2 >E4,o1shp,.4 e4de=.5 >RND,o2shp,.2 xmt=1 xmm=.35 xdt=2 xdl=.647 xdm=.25 xrs=.65 G: rvs=.62",
"Pizza Cat Pizz|Pluck|A: o1wav=0 o2on=1 o2wav=1 o2shp=.3 o2oct=1 o2lvl=.35 nlv=.05 facu=62 fake=.6 faen=.3 e1de=.09 e3de=.24 e3su=0 e3rl=.2 uni=2 ude=12 xrs=.6 xdt=1 xdl=.647 xdm=.12",
"Clawed Strings|Pluck|A: o1wav=0 o1pha=.25 o2on=1 o2wav=8 o2fin=6 nlv=.08 nco=.4 facu=70 fake=.7 faen=.32 e1de=.3 e1cv=.9 e3de=1.1 e3su=0 e3rl=.35 e3cv=.85 >VEL,facu,.15 xmt=2 xmm=.35 xrs=.4",
"Trance Gate Purr|Sequence|A:" O3 " o1fin=-10 o2fin=10 o3oct=-1 o3lvl=.4 uni=3 ude=24 usp=1 facu=108 mon=1 mra=14 #0=.55,.55,0,.55,.55,0,.55,.8,.55,.55,0,.55,0,.55,.55,.8 #2=.1,.2,.3,.4,.5,.6,.7,.8,.6,.4,.2,0 >LA,facu,.16 e3at=.001 e3de=.3 e3su=.9 e3rl=.06 xdt=2 xdl=.588 xdm=.3 xrs=.55",
"Night Drive Steps|Sequence|A: o1wav=3 o1shp=.4 o2on=1 o2wav=1 o2oct=-1 o2lvl=.6 faty=1 facu=66 fare=.35 faen=.18 e1de=.14 mon=1 mra=14 #0=.6,.6,.6,.6,.6,.6,.6,.6 #1=0,0,.5,0,0,.5,0,.2917 #2=0,.3,-.2,.5,.1,-.3,.6 >LA,facu,.2 msm=.1 vmo=1 e3de=.2 e3su=.4 e3rl=.05 xdt=2 xdl=.588 xdm=.22 xrs=.25",
"Cat Walk Chords|Sequence|A:" O2 " o1typ=1 o1wav=16 o1shp=.6 o2wav=2 o2oct=1 o2lvl=.3 facu=100 mon=1 mra=11 #0=.7,0,.5,.7,0,.7,.4,0 #2=.2,.7,.4,1,-.2,.5 >LA,o1shp,.4 >LB,o1pan,.7 #3=-.8,.8,-.4,.4 e3de=.4 e3su=.3 e3rl=.3 xdt=2 xdl=.647 xdm=.3 xrs=.5 xmt=1 xmm=.3",
"Metal Paw Pattern|Sequence|A: o1typ=1 o1wav=11 o1shp=.4 o2on=1 o2typ=1 o2wav=10 o2lvl=.4 rlv=.4 facu=110 mon=1 mra=14 mdi=3 #0=.3,.4,.3,0,.6,.3,.3,.4 #2=-.6,.2,.8,-.1,.5,-.8,.3 #3=1,-.5,.3,0,.8 >LA,o1shp,.5 >LB,o2shp,.5 e3de=.18 e3su=.1 e3rl=.1 xdt=2 xdl=.765 xdm=.3 xrs=.4",
"Basement Prowl|Bass|A: o1wav=0 o2on=1 o2wav=1 o2shp=.1 o2oct=-1 o2lvl=.7 o1oct=-1 faty=1 facu=48 fare=.2 faen=.26 fadr=.4 e1de=.24 e1su=.15 vmo=1 adr=.35 e3su=.9 e3rl=.08 dri=.1 xrs=0",
"Offbeat Tomcat|Bass|A:" O2 " o1oct=-1 o1wav=0 o2oct=-1 o2wav=1 o2fin=6 faty=2 facu=56 fare=.18 faen=.24 e1de=.13 e3de=.22 e3su=.5 e3rl=.05 vmo=1 adr=.5 xpt=1 xpa=.25 xrs=0 dri=.08",
"Donk Meow|Bass|A: o1wav=9 o1oct=0 o1shp=0 o2on=1 o2wav=9 o2sem=7 o2oct=1 o2lvl=0 o1fms=2 o1fma=.35 >E4,o1fma,.55 e4de=.09 facu=112 e4p=.05 e3de=.28 e3su=.0 e3rl=.08 vmo=1 adr=.5 xpt=1 xpa=.3 xrs=.08",
"Acid Hairball|Bass|A: o1wav=0 o1oct=-1 faty=2 facu=54 fare=.82 fadr=.55 faen=.28 e1de=.22 e1cv=.8 vmo=2 gti=.06 gty=2 adr=.6 xpt=1 xpa=.45 xpc=.8 e3su=.85 e3rl=.05 >VEL,faen,.1 xdt=2 xdl=.588 xdm=.12 xrs=.1",
"Reese In Boots|Bass|A:" O4 " o1oct=-1 o2oct=-1 o3oct=-2 o4oct=-1 o1fin=-16 o2fin=15 o4fin=3 o3wav=9 o3lvl=.8 faty=1 facu=66 fare=.15 l1rt=.2 falf=.03 fadr=.6 adr=.6 vmo=1 xmt=4 xmr=.12 xmm=.3 xpt=1 xpa=.4 xpc=.6 e3su=1 e3rl=.1 xrs=.05",
"Growl At Dogs|Bass|A: o1typ=1 o1wav=20 o1oct=-1 o1sub=3 o1ton=.3 o2on=1 o2wav=9 o2oct=-2 o2lvl=.8 o2ab=1 faty=15 facu=84 fare=.5 famo=.3 l5sy=1 l5rt=.647 l5sh=1 lsh=.8 >L5,facu,.2 >L5,o1ton,.3 vmo=1 adr=.65 xpt=2 xpa=.3 xpm=.4 e3su=1 e3rl=.1 xrs=.05",
"Rubber Mouse|Bass|A: o1typ=2 o1wav=4 o1shp=.45 o1oct=-1 o2on=1 o2wav=9 o2oct=-2 o2lvl=.5 facu=70 faen=.15 e1de=.3 >E4,o1shp,.4 e4de=.2 vmo=2 gti=.05 e3su=.7 e3rl=.08 xrs=.05",
"Deep Basket Sub|Bass|A: o1wav=9 o1oct=-1 o1shp=.25 facu=90 vmo=2 gti=.04 adr=.3 e3at=.004 e3su=1 e3rl=.1 dri=.05 var=.1 xrs=0",
"FM Scratch Bass|Bass|A: o1wav=9 o1oct=-1 o2on=1 o2wav=9 o2lvl=0 o1fms=2 o1fma=.2 >E4,o1fma,.5 e4de=.16 e4su=.1 o3on=1 o3wav=0 o3oct=-1 o3lvl=.25 facu=94 vmo=1 adr=.4 e3de=.5 e3su=.6 e3rl=.07 xrs=.04",
"Velvet Ceiling|Pad|A:" O4 " o1fin=-8 o2fin=8 o3wav=1 o3shp=.4 o3fin=3 o4oct=-1 o4wav=2 l5rt=.22 lsh=.4 facu=86 fare=.1 l1rt=.12 falf=.03 e3at=.7 e3de=2 e3su=.85 e3rl=1.8 uni=2 ude=16 xmt=2 xmm=.6 xrs=.7 G: rvs=.65 pol=40",
"Aurora Fur|Pad|A: o1typ=1 o1wav=2 o1shp=.2 o1lvl=.6 o2on=1 o2typ=1 o2wav=17 o2shp=.6 o2fin=7 o3on=1 o3oct=1 o3typ=1 o3wav=22 o3lvl=.2 facu=110 l5rt=.08 lsh=.5 e3at=1.2 e3su=.9 e3rl=2.5 uni=2 ude=20 usp=1 xmt=1 xmm=.5 xdt=2 xdl=.471 xdm=.2 xrs=.75 G: rvt=3 rvs=.7 pol=40",
"Dusty Attic Strings|Strings|A:" O3 " o1wav=0 o2wav=0 o2fin=9 o3wav=1 o3oct=1 o3lvl=.25 faty=8 facu=40 fbon=1 fbty=0 fbcu=100 frt=1 l5rt=.45 lsh=.3 e3at=.25 e3su=.95 e3rl=.7 xmt=2 xmd=.7 xmm=.85 xrs=.55 G: pol=40",
"Big Cat Brass|Brass|A:" O3 " o1fin=-7 o2fin=7 o3oct=-1 o3lvl=.5 faty=2 facu=62 fare=.12 faen=.28 e1at=.06 e1de=.9 e1su=.45 e3at=.02 e3su=.9 e3rl=.2 >VEL,faen,.1 e4at=.001 e4de=.09 e4p=-.02 uni=2 ude=12 xmt=1 xmm=.25 xrs=.4",
"Harbour Horns|Brass|A: o1typ=1 o1wav=8 o1shp=.3 >E1,o1shp,.5 e1at=.09 e1de=1.2 e1su=.5 o2on=1 o2wav=0 o2fin=8 o2lvl=.4 facu=92 faen=.08 e3at=.04 e3su=.9 e3rl=.3 uni=2 ude=10 xrs=.55",
"Ladder To The Roof|Keys|A: o1typ=1 o1wav=16 o1shp=.35 o2on=1 o2wav=9 o2oct=1 o2lvl=.15 >VEL,o1shp,.4 facu=106 fave=.1 e3de=2.2 e3su=.0 e3rl=.35 e3cv=.7 ave=.7 xmt=6 xmm=0 xrs=.35 adr=.2",
"House Cat Organ|Keys|A: o1typ=1 o1wav=4 o1shp=.3 o2on=1 o2wav=9 o2oct=-1 o2lvl=.5 nlv=.0 facu=118 e3at=.001 e3de=.3 e3su=.7 e3rl=.06 ave=.1 xmt=5 xmr=.6 xmd=.5 xmm=.6 adr=.3 xrs=.3",
"Clavi Claws|Keys|A: o1wav=1 o1shp=.55 o2on=1 o2wav=1 o2shp=.8 o2fin=4 o2lvl=.5 faty=9 facu=88 fare=.35 famo=0 fbon=1 fbty=7 fbcu=116 frt=.5 faen=.1 e1de=.2 e3de=.9 e3su=.1 e3rl=.08 xmt=6 xmr=.5 xmd=.4 xmm=.35 xrs=.2",
"Church Mouse Bells|Bell|A: o1wav=9 o2on=1 o2wav=9 o2sem=7 o2oct=1 o2fin=12 o2lvl=.1 o1fms=2 o1fma=.18 >E4,o1fma,.35 e4de=1.8 e4cv=.8 o3on=1 o3wav=9 o3oct=2 o3sem=4 o3lvl=.1 facu=130 e3de=3.5 e3su=0 e3rl=3 xrs=.7 xmt=1 xmm=.2 G: rvs=.68",
"Collar Bell|Bell|A: o1typ=1 o1wav=19 o1shp=.2 o2on=1 o2wav=9 o2oct=2 o2lvl=.12 rlv=.25 rsr=0 facu=126 e3de=1.6 e3su=0 e3rl=1.4 >RND,o1shp,.25 xdt=2 xdl=.588 xdm=.25 xrs=.6",
"Choir Of Strays|Vox|A: o1typ=1 o1wav=2 o1shp=.1 o2on=1 o2typ=1 o2wav=2 o2shp=.35 o2fin=11 o3on=1 o3typ=1 o3wav=2 o3oct=1 o3lvl=.25 nlv=.02 nco=.7 facu=114 l5rt=.1 lsh=.15 lpi=.002 l4fd=.8 e3at=.25 e3su=.95 e3rl=.8 uni=3 ude=22 usp=1 xmt=2 xmm=.5 xrs=.7 G: rvs=.62 pol=40",
"Meow Formant|Vox|A: o1typ=1 o1wav=2 o1shp=.6 o2on=1 o2wav=0 o2lvl=.2 >E4,o1shp,-.6 e4at=.12 e4de=.35 e4su=.3 facu=112 vmo=2 gti=.08 e4p=.01 lpi=.004 l4fd=.3 e3at=.02 e3su=.9 e3rl=.2 xrs=.4 xdt=2 xdl=.647 xdm=.2",
"Nine Lives Rotate|Rotate|A:" O2 " o1fin=-9 o2fin=9 facu=62 faen=.33 e1de=.25 e3de=.5 e3su=0 e3rl=.3 xrs=.5 lpa=-.4 B: o1typ=1 o1wav=3 o1shp=.4 facu=120 e3de=1 e3su=0 e3rl=.8 xrs=.6 lpa=.4 lvo=.7 C: o1wav=1 o1shp=.5 o2on=1 o2oct=-1 o2wav=2 facu=78 fare=.4 faen=.2 e1de=.12 e3de=.3 e3su=0 e3rl=.2 xdt=2 xdl=.588 xdm=.3 xrs=.4 D: o1typ=2 o1wav=2 o1shp=.4 >E4,o1shp,.4 e4de=.2 facu=100 e3de=.35 e3su=0 e3rl=.3 xrs=.5 lvo=.6 G: rot=1",
"Dice Litter|Rotate|A: o1wav=0 o1oct=-1 facu=60 faen=.3 e1de=.18 e3de=.3 e3su=0 e3rl=.15 xrs=.3 B: o1typ=1 o1wav=10 o1shp=.5 >RND,o1shp,.5 e3de=.2 e3su=0 e3rl=.2 facu=110 xrs=.5 xdt=2 xdl=.765 xdm=.3 lpa=-.5 C: o1typ=1 o1wav=19 o1oct=1 o1shp=.3 e3de=.7 e3su=0 e3rl=.6 xrs=.7 lpa=.5 lvo=.6 D: nlv=.4 o1on=0 faty=9 facu=100 fare=.6 fake=.5 e3de=.12 e3su=0 e3rl=.1 xrs=.4 lvo=.6 G: rot=2 aon=1 amo=2 aoc=2 ala=0",
"Marble Floor|Physics|A: o1typ=1 o1wav=14 o1shp=.3 o2on=1 o2typ=1 o2wav=14 o2shp=.35 o2fin=9 >PX,o1shp,.5 >PY,facu,.25 >PX,o1pan,.6 >PX,o2pan,-.6 facu=100 fare=.3 e3at=.05 e3su=.9 e3rl=.8 xdt=2 xdl=.647 xdm=.25 xrs=.6 G: plo=1 pfr=.12 plf=.7 pbu=-.5 pbo=.9",
"Yarn Ball Orbit|Physics|A:" O4 " o1fin=-7 o2fin=7 o3wav=1 o3oct=-1 o4typ=1 o4wav=6 o4lvl=.4 >PA,o4shp,.7 >PD,facu,.3 >PX,apa,.6 facu=78 fare=.35 e3at=.4 e3su=.9 e3rl=1.5 xmt=1 xmm=.4 xrs=.65 G: plo=1 pbu=-.9 pfr=.05 plf=.6 pld=.3 rvs=.6",
"Fizzy Fish Bowl|FX|A: o1wav=9 o2on=1 o2wav=9 o2lvl=0 o2sem=5 o2oct=1 faty=11 facu=90 fare=.5 ffs=2 ffa=.5 nlv=.15 l1sh=6 l1rt=.4 falf=.15 >L5,ffa,.4 l5rt=.15 e3at=.3 e3su=.9 e3rl=1 xmt=4 xmm=.5 xdt=4 xdl=.471 xdm=.4 xrs=.7",
"Launch Pad Riser|FX|A:" O2 " o1wav=10 o1ton=.8 nlv=.35 nco=.3 faty=0 facu=50 fare=.35 e1at=7.4 faen=.65 e1su=1 e4at=7.4 e4su=1 e4p=.09 e3at=2 e3su=1 e3rl=.4 e1cv=.1 e4cv=.1 uni=3 ude=40 xmt=3 xmr=.2 xmm=.4 xrs=.7 xdt=2 xdl=.588 xdm=.3",
"Falling Off The Shelf|FX|A: o1wav=9 o1shp=.4 nlv=.3 nco=-.5 facu=96 faen=-.3 e1at=.01 e1de=1.8 e4at=.0 e4de=1.6 e4p=.3 e3de=2.4 e3su=0 e3rl=1.5 adr=.7 xpt=1 xpa=.5 xrs=.85 G: rvs=.72",
"Broken Radio Cat|FX|A: o1typ=1 o1wav=10 o1fms=6 o1fma=.4 nlv=.15 faty=9 facu=88 fare=.5 l1sh=5 l1sy=1 l1rt=.824 falf=.4 >L2,o1shp,.8 l2sh=5 l2sy=1 l2rt=.765 xpt=4 xpa=.5 xdt=4 xdl=.647 xdm=.4 xrs=.5 e3su=.9 e3rl=.3",
"Split Personality|Split|A: o1wav=0 o1oct=-1 o2on=1 o2wav=1 o2oct=-1 faty=1 facu=54 faen=.25 e1de=.25 khi=59 vmo=1 adr=.4 xrs=0 e3rl=.08 B:" O3 " o1fin=-10 o2fin=10 o3oct=1 o3lvl=.3 facu=110 uni=3 ude=22 usp=.9 klo=60 e3su=.85 e3rl=.3 xdt=2 xdl=.588 xdm=.25 xrs=.5",
"Festival Of Fur|Stack|A: o1wav=10 o1ton=.65 o1shp=.85 uni=2 ude=14 usp=1 facu=124 e3su=.9 e3rl=.35 xrs=.5 xdt=2 xdl=.588 xdm=.2 B: o1wav=0 o1oct=1 o2on=1 o2oct=1 o2fin=12 uni=2 ude=26 usp=1 faty=8 facu=70 e3su=.8 e3rl=.35 lvo=.4 xrs=.6 C: o1wav=1 o1oct=-1 facu=92 e3su=.9 e3rl=.2 lvo=.4 xrs=.1 G: pol=48",
"Lunar Litterbox|Stack|A: o1typ=1 o1wav=21 o1shp=.4 l5rt=.1 lsh=.4 facu=100 e3at=1 e3su=.9 e3rl=2.5 uni=2 ude=18 usp=1 xrs=.75 xmt=1 xmm=.4 B: o1typ=1 o1wav=3 o1oct=1 o1shp=.5 e3de=2 e3su=.0 e3rl=2 >RND,o1shp,.4 lvo=.4 xrs=.8 xdt=2 xdl=.647 xdm=.4 G: rvt=3 rvs=.7 pol=40",
"Arp Paw Prints|Arp|A:" O2 " o1wav=0 o2wav=1 o2shp=.4 o2fin=7 facu=64 fare=.3 faen=.3 e1de=.16 e3de=.3 e3su=.1 e3rl=.15 >RND,facu,.08 xdt=2 xdl=.588 xdf=.5 xdm=.32 xrs=.45 G: aon=1 amo=0 aoc=3 ara=14 aga=.55",
"Crystal Stairs Arp|Arp|A: o1typ=1 o1wav=12 o1shp=.3 o2on=1 o2typ=1 o2wav=13 o2shp=.4 o2lvl=.4 >RND,o1shp,.3 facu=116 e3de=.5 e3su=0 e3rl=.4 xmt=1 xmm=.3 xdt=2 xdl=.647 xdf=.55 xdm=.35 xrs=.6 G: aon=1 amo=2 aoc=2 ara=14 aga=.7",
"Mainstage Mane|Lead|A:" O4 " o1fin=-20 o3fin=20 o4wav=1 o4oct=-1 o4lvl=.45 faty=2 facu=124 e4at=0 e4de=.045 e4p=.05 uni=2 ude=16 usp=.9 e3su=.95 e3rl=.22 xmt=2 xmm=.4 xrs=.5 xdt=2 xdl=.588 xdm=.15",
"Stadium Stampede|Stack|A:" O3 " o1fin=-18 o2fin=0 o3fin=17 uni=2 ude=14 facu=122 lpa=-.4 e3su=.95 e3rl=.25 xrs=.5 B:" O3 " o1fin=-13 o2fin=5 o3fin=22 uni=2 ude=18 facu=122 lpa=.4 e3su=.95 e3rl=.25 xrs=.5 C: o1typ=1 o1wav=17 o1shp=.9 o1oct=1 uni=2 ude=20 lvo=.35 e3su=.9 e3rl=.25 xrs=.6 D: o1wav=1 o1oct=-1 facu=80 lvo=.45 e3su=1 e3rl=.12 xrs=0 G: eqm=2.5 eqf=111 pol=56",
"Nineties Hairball Siren|Lead|A:" O4 " o1oct=-1 o3oct=1 o3lvl=.45 o4wav=1 o4shp=.5 o4oct=-1 l5rt=.42 lsh=.5 e4at=.11 e4de=.28 e4p=-.2 vmo=2 gti=.04 uni=3 ude=30 usp=.85 facu=118 xpt=1 xpa=.4 xpc=.85 xmt=3 xmr=.35 xmm=.4 xrs=.35 e3su=.95 e3rl=.18",
"Paws In The Air|Lead|A:" O4 " o1fin=-25 o2fin=-8 o3fin=8 o4fin=25 faty=2 facu=122 fbon=1 fbty=8 fbcu=49 frt=1 uni=2 ude=14 usp=1 xmt=1 xmm=.35 xdt=2 xdl=.588 xdf=.42 xdm=.28 xrs=.55 e3su=.9 e3rl=.28",
"Sizzling Sardine|Lead|A:" O3 " o1fin=-9 o2fin=9 o3wav=9 o3oct=1 o3lvl=0 ffs=3 ffa=.18 faty=2 facu=104 fare=.25 uni=2 ude=18 xpt=7 xpa=.4 xdt=3 xdl=.588 xdm=.25 xrs=.45 e3su=.92 e3rl=.2 adr=.35 >MW,ffa,.4",
"Corrosive Cat|Lead|A:" O2 " o2wav=1 o2oct=-1 o2lvl=.55 faty=3 facu=58 fare=.74 fadr=.5 faen=.32 e1at=0 e1de=.2 e1cv=.8 vmo=2 gti=.04 adr=.5 xpt=1 xpa=.55 xpc=.8 xdt=3 xdl=.647 xdm=.2 xrs=.2 e3su=.9 e3rl=.08",
"Comb Over Tomcat|Lead|A:" O4 " o1typ=1 o1wav=6 o1shp=.3 o2typ=1 o2wav=17 o2shp=.85 o2fin=12 o3fin=-14 o4fin=9 o3lvl=.5 o4lvl=.5 l5rt=.2 lsh=.5 faty=5 facu=120 uni=2 ude=18 usp=1 xmt=1 xmm=.4 xdt=2 xdl=.588 xdm=.25 xrs=.5 e3su=.92 e3rl=.25",
"Square Whiskers|Lead|A:" O4 " o1wav=1 o2wav=1 o3wav=1 o1fin=-18 o3fin=18 o4wav=2 o4oct=1 o4lvl=.4 facu=112 e4at=0 e4de=.035 e4p=.0333 uni=2 ude=14 xmt=3 xmr=.2 xmm=.35 xpt=7 xpa=.4 xrs=.45 e3su=.92 e3rl=.18",
"Eight Bit Kibble|Lead|A:" O3 " o1wav=1 o2wav=1 o1shp=.53 o2shp=.53 o1fin=-12 o2fin=12 o3wav=2 o3oct=1 o3lvl=.4 >E4,nlv,.6 e4at=0 e4de=.03 vmo=1 gti=.025 lpi=.004 l4fd=.25 facu=128 xpt=4 xpa=.3 xpc=1 xdt=1 xdl=.588 xdm=.22 xrs=.25 e3su=.9 e3rl=.08",
"Two Throated Tabby|Vox|A:" O4 " o1fin=-8 o2fin=8 o3fin=-6 o4fin=6 o3oct=1 o4oct=1 o3ab=1 o4ab=1 faty=13 facu=79 fake=0 fare=.35 fbon=1 fbty=13 fbcu=97 fbke=0 fbre=.35 uni=2 ude=16 xpt=7 xpa=.5 xdt=1 xdl=.588 xdm=.22 xrs=.5 e3su=.95 e3rl=.2 >MW,facu,.15 >MW,fbcu,.1",
"Claw Sync Sweep|Lead|A:" O2 " o1syn=2 o2lvl=.35 >E4,o1sem,1 >E4,o1oct,.17 e4at=0 e4de=.18 facu=122 xpt=3 xpa=.12 xmt=1 xmm=.35 uni=2 ude=14 adr=.4 xrs=.5 xdt=2 xdl=.588 xdm=.15 e3su=.92 e3rl=.18",
"Bells On The Mane|Stack|A:" O3 " o1fin=-17 o3fin=17 uni=2 ude=16 facu=116 e3su=.9 e3rl=.25 xrs=.5 xdt=2 xdl=.588 xdm=.15 B: o1typ=1 o1wav=3 o1oct=1 o1shp=.35 o2on=1 o2typ=1 o2wav=19 o2oct=2 o2lvl=.3 e3at=0 e3de=.25 e3su=0 e3rl=.25 lvo=.7 xrs=.6 G: eqh=2",
"Dive Bomb Tabby|Raw|A:" O2 " o2typ=2 o2wav=2 o2shp=.6 o2fin=8 rlv=.5 faty=3 facu=92 fare=.72 fadr=.5 e4at=0 e4de=.34 e4p=.2 vmo=1 adr=.7 xpt=1 xpa=.65 xpc=.8 xrs=.25 e3su=.9 e3rl=.1 G: rvt=2 eqm=3 eqf=96",
"Chainsaw Purr|Raw|A:" O4 " o1fin=-35 o3fin=35 o4typ=2 o4wav=1 o4sub=1 o4shp=.7 o4lvl=.5 faty=4 facu=52 fake=.2 fare=.55 fadr=.5 uni=2 ude=20 vmo=1 xpt=3 xpa=.2 adr=.6 xrs=.2 e3su=1 e3rl=.08 G: eqh=3",
"Gated Growler|Raw|A: o1wav=1 o2on=1 o2typ=1 o2wav=11 o2shp=.6 o2sem=5 rlv=.6 facu=110 adr=.75 xpt=2 xpa=.45 xpc=.8 mon=1 mra=14 #0=.5,.5,0,.5,.5,0,.5,0,.5,.5,0,.5,.3,.3,.5,0 #2=.2,-.3,0,.5,-.1,0,.7 >LA,o2shp,.4 xrs=.2 e3su=1 e3rl=.03 G: rvt=2",
"Yowl Formant|Raw|A:" O3 " o1fin=-10 o2fin=10 o3wav=9 o3lvl=0 ffs=3 ffa=.12 faty=13 facu=72 fake=.2 fare=.75 faen=.22 e1at=.07 e1de=.25 e1su=.3 vmo=2 gti=.05 adr=.7 xpt=1 xpa=.6 xpc=.8 xrs=.3 e3su=.95 e3rl=.1",
"Tail Caught In Door|Raw|A: o1wav=9 o2on=1 o2typ=2 o2wav=1 o2shp=.5 o2lvl=.5 e4at=0 e4de=.03 e4p=.6 >E2,o1sem,1 >E2,o2sem,1 e2at=0 e2de=.14 facu=126 adr=.9 xpt=2 xpa=.6 xpc=.85 vmo=1 e3at=0 e3de=.35 e3su=0 e3rl=.08 xrs=.12 G: eqm=3 eqf=90 eqh=1",
"Red Dot Zap|Raw|A: o1wav=9 o2on=1 o2wav=2 o2lvl=.3 o1fms=2 o1fma=.45 e4at=0 e4de=.13 e4p=.6 adr=.6 xpt=2 xpa=.35 xpc=.9 xdt=2 xdl=.824 xdf=.5 xdm=.3 xrs=.45 e3at=0 e3de=.4 e3su=0 e3rl=.15",
"Dropped Food Bowl|Raw|A: o1typ=1 o1wav=11 o1shp=.5 o1lvl=.45 o2on=1 o2wav=1 o2oct=1 o2sem=7 o2lvl=.2 rlv=.9 facu=124 e3at=0 e3de=.55 e3su=0 e3rl=.5 adr=.6 xpt=1 xpa=.45 xpc=.9 xmt=3 xmr=.15 xmm=.35 xrs=.5",
"Morphing Meow|Raw|A:" O2 " o1fin=-12 o2fin=12 faty=5 facu=80 fare=.8 >E2,famo,1 e2at=.05 e2de=.4 e2su=.1 faen=.1 e1de=.35 vmo=2 gti=.04 adr=.65 xpt=3 xpa=.22 xrs=.35 e3su=.95 e3rl=.12",
"Runaway Ball Screech|Physics|A: o1typ=1 o1wav=20 o1shp=.4 o2on=1 o2typ=2 o2wav=2 o2shp=.4 o2lvl=.5 o1fms=2 o1fma=.1 faty=3 facu=88 fare=.6 >PX,o1shp,.5 >PY,facu,.25 >PD,o1fma,.5 vmo=1 adr=.65 xpt=1 xpa=.55 xpc=.8 xdt=2 xdl=.824 xdm=.2 xrs=.35 e3su=.95 e3rl=.15 G: plo=1 plf=.8 pfr=.1 pbo=.9 pbu=.4",
"Squelchy Paw|Lead|A:" O2 " o1wav=1 o2fin=7 faty=2 facu=48 fare=.8 fadr=.5 faen=.36 e1at=0 e1de=.17 e1cv=.8 vmo=2 gti=.05 gty=2 adr=.55 xpt=2 xpa=.3 xpc=.8 xdt=3 xdl=.588 xdm=.22 xrs=.2 e3su=.85 e3rl=.07 >VEL,faen,.12",
"Vacuum Approaches|FX|A: o1wav=9 >MW,o1sem,1 >MW,o1oct,.17 o2on=1 o2wav=9 o2sem=7 o2lvl=.2 rlv=.5 nlv=.5 faty=4 facu=50 fake=0 fare=.6 faen=.5 e1at=7 e1su=1 e1cv=.2 e4at=7 e4su=1 e4p=.12 e3at=1.5 e3su=1 e3rl=.5 xpt=4 xpa=.25 xpc=.9 xmt=4 xmr=.25 xmm=.5 xrs=.6",
"Off The Fridge|FX|A: o1wav=9 o1oct=-1 o2on=1 o2wav=2 o2oct=-1 o2lvl=.5 >E2,nlv,.6 e2at=0 e2de=.04 e4at=0 e4de=1.6 e4p=.2 e3at=0 e3de=2.2 e3su=0 e3rl=1 adr=.5 xpt=1 xpa=.4 xpc=.6 xrs=.3 facu=100",
"Rave Attic Piano|Keys|A: o1typ=1 o1wav=16 o1shp=.8 o1lvl=.6 o2on=1 o2typ=1 o2wav=3 o2oct=1 o2shp=.2 o2lvl=.15 facu=122 e3at=0 e3de=.35 e3su=0 e3rl=.25 ave=.5 xrs=.35 lvo=.8 B:" O2 " o2wav=2 o2fin=5 faty=2 facu=76 faen=.24 e1de=.5 >VEL,facu,.12 e3at=0 e3de=1.2 e3su=0 e3rl=.2 xpt=7 xpa=.5 xdt=1 xdl=.588 xdm=.1 xrs=.4 G: eqm=2 eqf=100",
"Toy Mouse Piano|Keys|A:" O3 " o1wav=9 o1oct=1 o2typ=1 o2wav=3 o2oct=1 o2shp=.4 o2lvl=0 >E4,o2lvl,.6 e4at=0 e4de=.07 o3wav=2 uni=2 ude=10 facu=118 e3at=0 e3de=.9 e3su=0 e3rl=.3 xmt=1 xmm=.35 xdt=1 xdl=.588 xdm=.15 xrs=.5",
"Euphoric Flick|Pluck|A:" O4 " o1fin=-15 o3fin=15 o4oct=1 o4lvl=.35 faty=2 facu=48 fare=.15 faen=.46 e1at=0 e1de=.17 e3at=0 e3de=.4 e3su=0 e3rl=.3 uni=2 ude=18 xmt=2 xmm=.45 xdt=2 xdl=.588 xdf=.5 xdm=.32 xrs=.55 >VEL,faen,.12",
"Minor Mischief Stab|Stab|A:" O4 " o2sem=3 o3sem=7 o4wav=1 o4oct=-1 o4lvl=.5 faty=2 facu=62 fare=.2 faen=.34 e1at=0 e1de=.15 e3at=0 e3de=.32 e3su=0 e3rl=.12 uni=2 ude=12 xmt=1 xmm=.35 xrs=.4 G: rvt=2",
"Alley Dominance|Stab|A:" O4 " o1fin=-28 o3fin=28 o4wav=1 o4oct=-1 o4lvl=.55 faty=0 facu=96 fare=.25 e4at=.025 e4de=.11 e4p=-.0333 uni=2 ude=26 adr=.5 xpt=2 xpa=.3 xpc=.75 xrs=.4 e3su=.8 e3rl=.1 G: eqm=2 eqf=94",
"Glass Harp Cat|Pluck|A: o1typ=1 o1wav=15 o1shp=.3 o2on=1 o2oct=1 o2lvl=.25 >E4,o1shp,.4 e4de=.1 facu=112 faen=.08 e1de=.15 e3at=0 e3de=.38 e3su=0 e3rl=.2 xmt=1 xmm=.35 xdt=1 xdl=.588 xdm=.2 xrs=.45",
"Sixteenth Gatecrasher|Sequence|A:" O4 " o1fin=-18 o2fin=-6 o3fin=6 o4fin=18 facu=100 uni=2 ude=20 usp=1 mon=1 mra=14 #0=.6,.6,0,.6,0,.6,.6,0,.6,0,.6,.6,0,.6,.6,.6 #2=-.6,.1,0,.5,0,.8,.3,0,-.2,0,.6,1,0,.4,.7,.9 >LA,facu,.18 e3at=.001 e3su=1 e3rl=.05 xmt=4 xmr=.15 xmm=.35 xdt=1 xdl=.588 xdm=.25 xrs=.5",
"Tin Can Marimba|Pluck|A:" O3 " o1wav=9 o2typ=1 o2wav=19 o2oct=1 o2shp=.6 o2lvl=0 >E4,o2lvl,.7 e4at=0 e4de=.04 o3wav=2 o3oct=1 o3lvl=.25 facu=120 e3at=0 e3de=.28 e3su=0 e3rl=.2 xpt=7 xpa=.4 xdt=1 xdl=.588 xdm=.18 xrs=.35 G: rvt=2",
"Bouncy Organ Cat|Bass|A:" O4 " o1wav=9 o2wav=9 o2oct=1 o2lvl=.45 o3wav=9 o3oct=1 o3sem=7 o3lvl=.35 o4wav=1 o4lvl=0 >E4,o4lvl,.6 e4at=0 e4de=.08 e4p=.02 faty=2 facu=108 e3at=0 e3de=.22 e3su=.25 e3rl=.06 adr=.45 xpt=1 xpa=.35 xrs=.1 G: eqm=2.5 eqf=74",
"Teary Eyed Keys|Stack|A: o1typ=1 o1wav=16 o1shp=.7 o2on=1 o2wav=2 o2lvl=.4 facu=112 >VEL,o1shp,.3 e3at=0 e3de=1.4 e3su=0 e3rl=.4 xrs=.5 xdt=2 xdl=.588 xdm=.12 B:" O3 " o1fin=-10 o2fin=10 o3oct=-1 o3lvl=.4 faty=2 facu=78 e3at=.65 e3su=.9 e3rl=2 uni=2 ude=18 xmt=2 xmm=.5 lvo=.45 xrs=.7 G: rvs=.6 pol=40",
"Bubble Bath Pluck|Pluck|A:" O2 " o2wav=9 o2oct=1 o2lvl=.5 faty=3 facu=52 fare=.82 fadr=.45 faen=.42 e1at=0 e1de=.085 e1cv=.8 vmo=1 adr=.45 xpt=2 xpa=.25 xpc=.8 xdt=2 xdl=.824 xdf=.4 xdm=.22 xrs=.2 e3de=.2 e3su=.1 e3rl=.08 G: rvt=2",
"Cat On The Orchestra|Stab|A:" O3 " o1oct=-1 o3sem=7 >E2,nlv,.55 e2at=0 e2de=.07 e4at=0 e4de=.035 e4p=.0667 uni=3 ude=24 facu=92 faen=.12 e1de=.3 e3at=0 e3de=.7 e3su=0 e3rl=.35 xpt=7 xpa=.6 xrs=.6 adr=.35",
"Euphoric Fur Pad|Pad|A:" O4 " o1fin=-22 o3fin=22 o4wav=2 o4oct=1 o4lvl=.35 faty=2 facu=78 >MW,facu,.35 e3at=.5 e3su=.9 e3rl=1.6 uni=2 ude=18 usp=1 var=1 dri=.35 xmt=4 xmr=.1 xmm=.35 xdt=1 xdl=.588 xdm=.15 xrs=.7 G: rvs=.68 pol=40",
"Halo Of Fluff|Stack|A: o2on=1 o1fin=-14 o2fin=4 facu=88 lpa=-.4 e3at=.4 e3su=.9 e3rl=1.8 uni=2 ude=16 xmt=2 xmm=.5 xrs=.7 lvo=.55 B: o2on=1 o1fin=-4 o2fin=14 facu=88 lpa=.4 e3at=.4 e3su=.9 e3rl=1.8 uni=2 ude=16 xmt=2 xmm=.5 xrs=.7 lvo=.55 C: o1typ=1 o1wav=2 o1shp=.15 uni=2 ude=20 l5rt=.1 lsh=.12 e3at=.5 e3su=.95 e3rl=1.8 xrs=.75 D: o1wav=9 o1oct=2 e3at=.8 e3su=.7 e3rl=2.2 lvo=.15 xrs=.9 lam=.4 l3rt=.4 G: rvs=.7 pol=56",
"Basement Boiler Drone|Pad|A: o1oct=-1 o2on=1 o2typ=2 o2wav=11 o2shp=.4 o2oct=-1 o2fin=9 o2lvl=.5 rlv=.35 faty=3 facu=58 fare=.5 falf=.04 l1rt=.12 e3at=.8 e3su=1 e3rl=1.5 uni=2 ude=14 xmt=3 xmr=.1 xmm=.4 xpt=1 xpa=.35 xpc=.5 xrs=.6 G: rvs=.65",
"Crystal Water Bowl|Stack|A:" O2 " o1fin=-9 o2fin=9 faty=2 facu=84 e3at=.6 e3su=.9 e3rl=1.8 uni=2 ude=16 xmt=2 xmm=.5 xrs=.65 lvo=.6 B: o1typ=1 o1wav=3 o1oct=1 o1shp=.4 o2on=1 o2typ=1 o2wav=19 o2oct=1 o2shp=.6 o2lvl=.5 fbon=1 faon=0 fbty=8 fbcu=83 frt=1 >RND,o1shp,.2 e3at=0 e3de=1.8 e3su=.1 e3rl=1.6 xdt=2 xdl=.588 xdm=.35 xrs=.75 G: rvs=.65 pol=40",
"Sunbeam Strings|Strings|A:" O4 " o1fin=-12 o2fin=-4 o3fin=4 o4fin=12 faty=2 facu=86 fare=.25 lpi=.0012 l4rt=.35 dri=.5 var=1 e3at=.3 e3su=.95 e3rl=.9 xmt=2 xmm=.75 xrs=.55 G: pol=40",
"Neon Rooftop Swell|Brass|A:" O4 " o1fin=-18 o3fin=18 o4oct=-1 o4lvl=.6 faty=2 facu=52 fare=.4 faen=.42 e1at=.75 e1de=2.2 e1su=.35 e3at=.08 e3su=.95 e3rl=.9 uni=2 ude=14 xmt=1 xmm=.4 xdt=3 xdl=.471 xdm=.22 xrs=.65 G: rvs=.62 pol=32",
"Frozen Cat Flap|Pad|A: o1typ=1 o1wav=19 o1shp=.3 o2on=1 o2typ=1 o2wav=22 o2shp=.4 o2fin=8 o2lvl=.5 nlv=.03 nco=.6 >L1,o1shp,.35 l1rt=.1 >L2,o2shp,.4 l2rt=.16 facu=124 e3at=.7 e3su=.9 e3rl=2.2 uni=2 ude=16 usp=1 xmt=4 xmr=.08 xmm=.45 xdt=2 xdl=.588 xdm=.25 xrs=.75 G: rvt=3 rvs=.7 pol=40",
"Four Blankets Rotate|Rotate|A:" O2 " o1fin=-10 o2fin=10 faty=2 facu=76 e3at=.35 e3su=.9 e3rl=1.8 uni=2 ude=16 xmt=2 xmm=.5 xrs=.65 B: o1typ=1 o1wav=2 o1shp=.3 uni=2 ude=20 l5rt=.1 lsh=.2 e3at=.35 e3su=.9 e3rl=1.8 xrs=.75 C: o1wav=1 o2on=1 o2wav=1 o2fin=9 l5rt=.25 lsh=.5 faty=5 facu=90 fare=.3 e3at=.35 e3su=.9 e3rl=1.8 xmt=1 xmm=.4 xrs=.65 D: o1typ=1 o1wav=21 o1shp=.4 facu=94 e3at=.35 e3su=.9 e3rl=1.8 uni=2 ude=18 xmt=4 xmm=.4 xrs=.75 G: rot=1 rvs=.66 pol=48",
"Gulping Tomcat|Bass|A: o1wav=9 o1oct=-1 facu=90 e3at=.001 e3su=1 e3rl=.06 vmo=1 xrs=0 dri=.05 lvo=.9 B:" O2 " o1oct=-1 o2typ=2 o2wav=0 o2oct=-1 o2shp=.6 o2fin=7 faty=1 facu=50 fare=.5 faen=.34 e1at=.075 e1de=.2 e1su=.2 e3at=.075 e3su=.9 e3rl=.06 vmo=1 adr=.65 xpt=2 xpa=.35 xpc=.75 xrs=.03 G: eql=1.5 eqm=2 eqf=82",
"Rolling Pounce|Bass|A:" O2 " o1oct=-1 o2oct=-1 o2wav=1 o2lvl=.45 faty=1 facu=46 fare=.35 faen=.26 e1at=0 e1de=.105 e1cv=.7 e3at=0 e3de=.14 e3su=.2 e3rl=.03 vmo=1 dri=.05 adr=.35 xpt=1 xpa=.2 xrs=0 G: eqm=-2 eqf=59",
"Offbeat Trampoline|Bass|A:" O3 " o1wav=9 o1oct=-1 o2wav=1 o2oct=-1 o2lvl=.45 o3oct=-1 o3fin=6 o3lvl=.45 faty=2 facu=52 fare=.2 faen=.3 e1at=0 e1de=.17 e3at=0 e3de=.25 e3su=.4 e3rl=.05 vmo=1 adr=.4 xpt=7 xpa=.5 xmt=1 xmm=.12 xrs=0",
"Gravel Tongue|Bass|A:" O3 " o1oct=-1 o2oct=-1 o1fin=-15 o2fin=15 o3typ=2 o3wav=10 o3oct=-1 o3shp=.6 o3lvl=.5 faty=8 facu=46 fake=0 fbon=1 fbty=3 fbcu=84 fbre=.6 fbdr=.5 frt=1 vmo=1 adr=.8 xpt=1 xpa=.55 xpc=.75 xrs=.03 e3su=1 e3rl=.06",
"Cyber Alley Reese|Bass|A:" O4 " o1oct=-1 o2oct=-1 o3oct=-1 o1fin=-25 o3fin=25 o4wav=9 o4oct=-1 o4lvl=.6 o4ab=1 fbon=1 fbty=7 fbcu=100 faty=1 facu=62 fare=.4 falf=.04 l1rt=.2 vmo=2 gti=.06 adr=.55 xpt=2 xpa=.3 xpc=.6 xmt=3 xmr=.12 xmm=.3 e3su=1 e3rl=.1 xrs=.05",
"Hollow Log Bounce|Bass|A:" O3 " o1wav=9 o1oct=-1 o1ab=1 o2wav=1 o2oct=1 o2lvl=.45 o3typ=2 o3wav=2 o3shp=.35 o3lvl=.4 fbon=1 fbty=7 fbcu=100 faty=13 facu=70 fake=.3 fare=.45 faen=.2 e1at=0 e1de=.14 e4at=0 e4de=.06 e4p=.05 e3at=0 e3de=.2 e3su=.15 e3rl=.05 vmo=1 adr=.5 xpt=2 xpa=.25 xpc=.8 xrs=.06 G: eqm=2.5 eqf=79",
"Seven Lives Supersaw|Lead|A: o1wav=10 o1shp=.8 o1ton=.6 o2on=1 o2wav=10 o2oct=1 o2shp=.75 o2ton=.55 o2lvl=.4 o3on=1 o3wav=10 o3oct=-1 o3shp=.7 o3ton=.5 o3lvl=.35 uni=2 ude=10 usp=1 facu=126 fbon=1 fbty=8 fbcu=40 frt=1 e3at=.001 e3su=.9 e3rl=.3 xdt=2 xdl=.588 xdm=.2 xrs=.4 G: rvt=9 rvs=.45 pol=32 @1=lapcat;mix=.5 @2=squeeze;mix=.25 @3=mbw",
"Silver Tail 303|Bass|A: o1wav=0 o1oct=-1 faty=31 facu=46 fare=.82 fadr=.5 faen=.42 e1at=.001 e1de=.62 e1cv=.6 vmo=2 gti=.06 gty=2 e3su=.9 e3rl=.05 >VEL,faen,.1 adr=.45 dri=.05 xrs=.05 @1=dist;mix=.45 G: @1=lapcat;mix=.4",
"Warehouse Acid|Bass|A: o1wav=1 o1oct=-1 o1shp=.1 faty=73 facu=42 fare=.88 fadr=.75 faen=.46 e1at=.001 e1de=.75 e1cv=.55 vmo=2 gti=.05 gty=2 e3su=.95 e3rl=.05 >VEL,faen,.12 adr=.6 xpt=10 xpa=.55 xdt=2 xdl=.588 xdm=.14 xrs=.12 G: @1=fatcat;mix=.4",
"American Tom Bass|Bass|A:" O2 " o1oct=-1 o2oct=-2 o2wav=1 o2lvl=.6 o1fin=5 faty=62 facu=52 fare=.3 fadr=.5 faen=.32 e1de=.5 e1su=.15 vmo=1 e3su=.9 e3rl=.07 dri=.1 xrs=0 xpt=12 xpa=.4 G: @1=lapcat;mix=.5",
"Two Pole Scream|Lead|A:" O2 " o1fin=-8 o2fin=8 faty=63 facu=74 fare=.78 fadr=.7 faen=.2 e1at=.01 e1de=.7 e1su=.5 vmo=2 gti=.06 adr=.5 lpi=.003 l4fd=.4 e3su=.95 e3rl=.2 xdt=3 xdl=.647 xdm=.25 xrs=.35 G: @1=mbdist;mix=.35",
"Talking Tabby|Vox|A:" O2 " o1fin=-7 o2fin=7 faty=70 facu=83 fare=.72 famo=.1 >L1,famo,.45 l1sy=1 l1rt=.47 uni=2 ude=12 e3at=.02 e3su=.9 e3rl=.25 xmt=2 xmm=.4 xrs=.45 G: rvt=5 rvs=.45",
"Plucked Whisker|Pluck|A: o1wav=0 o1lvl=1 nlv=.6 faty=41 facu=60 fake=1 fare=.6 famo=.6 adr=.5 alv=1 e3at=0 e3de=.9 e3su=.1 e3rl=.6 xrs=.4 xdt=2 xdl=.588 xdm=.2 G: rvt=8 rvs=.5",
"Eighty Key Paws|Keys|A: o1on=1 o1wav=9 o1pha=.004 o1rat=7 o2on=1 o2wav=9 o2pha=.004 o2rat=7 o2lvl=0 o3on=1 o3wav=9 o3pha=.004 o3rat=7 o3fin=5 o3lvl=.6 o4on=1 o4wav=9 o4pha=.004 o4rat=30 o4lvl=0 x21=.42 x43=.28 o2feg=.7 o2fdc=1.2 o4feg=.95 o4fdc=.22 >VEL,x21,.15 >VEL,x43,.2 faon=0 e3at=0 e3de=2.5 e3su=0 e3rl=.3 ave=.6 xmt=1 xmm=.35 xrs=.35 G: rvt=5 rvs=.4 @1=lapcat;mix=.4",
"Church Of The Bell|Bell|A: o1wav=9 o1pha=.004 o1rat=7 o2on=1 o2wav=9 o2pha=.004 o2rat=18 o2lvl=0 o3on=1 o3wav=9 o3pha=.004 o3rat=14 o3lvl=.4 o4on=1 o4wav=9 o4pha=.004 o4rat=21 o4lvl=0 x21=.45 x43=.35 o2feg=.8 o2fdc=2.5 o4feg=.9 o4fdc=1 faon=0 e3at=0 e3de=4 e3su=0 e3rl=2 xdt=2 xdl=.588 xdm=.2 xrs=.6 G: rvt=23 rvs=.6",
"Donk Factory|Bass|A: o1wav=9 o1pha=.004 o1rat=7 o2on=1 o2wav=9 o2pha=.004 o2rat=12 o2lvl=0 o3on=1 o3wav=9 o3pha=.004 o3rat=7 o3lvl=0 x21=.7 x32=.4 o2feg=1 o2fdc=.12 o3feg=.9 o3fdc=.08 faon=0 e4de=.05 e4su=0 e4p=.05 e3at=0 e3de=.32 e3su=0 e3rl=.08 vmo=1 adr=.5 xrs=.06 @1=fat;mix=.5",
"Six Ton Growl|Bass|A: o1typ=3 o1wav=7 o1oct=-1 o1shp=.55 o1ton=.35 o2on=1 o2wav=9 o2oct=-2 o2lvl=.75 o2ab=1 fbon=1 fbty=7 fbcu=90 faty=46 facu=78 fare=.55 l1sy=1 l1rt=.647 falf=.18 >L1,o1shp,.3 vmo=1 adr=.5 e3su=1 e3rl=.08 xrs=.04 G: @1=mbdist;mix=.5 @2=squeeze;mix=.3",
"Brass Cat Section|Brass|A: o1typ=3 o1wav=3 o1shp=.5 o1ton=.25 o2on=1 o2typ=3 o2wav=3 o2shp=.45 o2ton=.2 o2fin=9 >E1,o1shp,.2 >E1,o2shp,.2 e1at=.06 e1de=.8 e1su=.5 facu=112 e3at=.03 e3su=.9 e3rl=.2 uni=2 ude=12 xmt=1 xmm=.3 xrs=.45 G: rvt=10 rvs=.45",
"Lexicat Cathedral|Pad|A:" O4 " o1fin=-12 o2fin=-4 o3fin=5 o4fin=12 o3oct=1 o3lvl=.35 faty=64 facu=80 fare=.15 e3at=.7 e3su=.95 e3rl=2.2 uni=2 ude=14 usp=1 xmt=2 xmm=.5 xrs=.75 G: rvt=24 rvs=.75 rvp=.04 pol=40 @1=mbw",
"Shimmer On The Roof|Pad|A: o1typ=1 o1wav=2 o1shp=.3 o2on=1 o2typ=1 o2wav=22 o2shp=.5 o2fin=7 o2lvl=.5 l5rt=.12 lsh=.2 faty=67 facu=100 adr=.4 alv=1 e3at=.6 e3su=.9 e3rl=2.4 uni=2 ude=16 usp=1 xmt=2 xmm=.45 xrs=.8 G: rvt=10 rvs=.72 pol=40 @1=purr;mix=.25",
"Tube Alley Stab|Stab|A:" O4 " o1sem=0 o2sem=3 o3sem=7 o4sem=10 faty=16 facu=70 fare=.35 faen=.3 e1de=.3 e3at=0 e3de=.4 e3su=0 e3rl=.12 uni=2 ude=16 xpt=17 xpa=.6 xpc=.7 xdt=2 xdl=.588 xdm=.2 xrs=.45 G: rvt=9 rvs=.35 @1=squeeze;mix=.35",
"Comb The Cat|Pluck|A:" O2 " o1fin=-6 o2fin=6 faty=38 facu=72 fake=1 fare=.75 faen=.12 e1de=.6 e3at=0 e3de=.7 e3su=.15 e3rl=.4 uni=2 ude=10 xdt=2 xdl=.588 xdm=.3 xrs=.5 G: rvt=5 rvs=.45",
"Cathode Hoover|Lead|A:" O3 " o1wav=10 o1ton=.8 o1shp=.8 o2wav=1 o2shp=.5 o2oct=-1 o3wav=0 o3oct=1 o3lvl=.3 l5rt=.42 lsh=.55 uni=2 ude=26 usp=.9 vmo=2 gti=.12 gty=2 e4at=.001 e4de=.18 e4p=-.12 facu=118 xpt=14 xpa=.5 xmt=1 xmr=.5 xmd=.7 xmm=.5 xrs=.35 e3su=.95 e3rl=.2 G: rvt=5 rvs=.45 bso=1 bt1=0 bd2=.4 bd3=.45 bd4=.25 @1=lapcat;mix=.5",
};
enum { NFACT = sizeof (FACT) / sizeof (FACT[0]) };
#include "trims.h"
inline void loadFactory (int i, Patch& P)
{
    parse (FACT[icl (i, 0, NFACT - 1)], P); static const int cu = P_FLT + F_CUT;
    static const int mt[6] = { cu, P_FLT + F_RES, P_OSC + O_SHAPE, P_ENV + 2 * EN_ + E_ATT, P_ENV + 2 * EN_ + E_REL, P_ADRV }; static const float ma[6] = { .3f, .5f, .5f, .5f, .4f, .7f };
    for (int l = 0; l < NL; ++l) { float* q = P.p + l * NP; if (l && q[P_LON] < .5f) continue; { const float w = q[P_LVOL] * TRIM[icl (i, 0, NFACT - 1)]; q[P_LVOL] = mn (1, w); if (w > 1) q[P_ALVL] = mn (1, q[P_ALVL] * w); } for (int m = 0; m < 6; ++m) for (int s = 0; s < NSLOT; ++s) { float* r = q + P_MTX + s * 4; if (r[0] < .5f) { r[0] = (float) (S_M1 + m); r[1] = (float) (mt[m] + 1); r[2] = ma[m]; r[3] = 0; break; } } }
}
}
