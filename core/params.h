// Every parameter of MeowPoly: 4 layers with the same set, plus globals. One table feeds the engine, the window, the host and the manual.
#pragma once
#include "pmath.h"
#include "rack/FxTable.h"
#include "rack/FilterInfo.h"
namespace purr
{
enum Curve : u8 { LIN, CHOICE, SQR, CUBE, INT };
enum Unit : u8 { U_NONE, U_PCT, U_BIP, U_NOTEHZ, U_TIME, U_RATE, U_ST, U_CT, U_DB, U_CH, U_DEG, U_KEY, U_INT, U_PAN, U_AB, U_CTR, U_RACK, U_RATIO, U_NUM };
struct PDef { Str<14> id; Str<30> name; const char* tip = ""; const char* ch = nullptr; float lo = 0, hi = 1, def = 0; u8 curve = LIN, unit = U_PCT, grp = 0; bool mod = false; };

enum { NL = 4, NOSC = 4, NENV = 4, NLFO = 5, NSLOT = 48, NPROC = 4, NLANE = 6, NSTEP = 64, NCHN = 6, EQN = 8, NRK = 8, NINS = 2, RPN = 38, RN = RPN + 2 };
enum RackF { R_TYPE, R_ON, R_P };
enum EqF { Q_ON, Q_TY, Q_F, Q_G, Q_Q, Q_DY, Q_TH, Q_DG, Q_SA, Q_AM, Q_SL, QN_ };
enum OscF { O_ON, O_TYPE, O_WAVE, O_SUB, O_OCT, O_SEMI, O_FINE, O_SHAPE, O_TONE, O_PHASE, O_HSYN, O_FMS, O_FMA, O_LVL, O_PAN, O_AB, O_RAT, O_FEG, O_FDC, ON_ };
enum FltF { F_ON, F_TYPE, F_CUT, F_RES, F_DRV, F_MORPH, F_KEY, F_ENV, F_VEL, F_LFO, FN_ };
enum EnvF { E_DLY, E_ATT, E_HLD, E_DEC, E_SUS, E_REL, E_CRV, E_LOOP, E_VEL, EN_ };
enum LfoF { L_SHP, L_RATE, L_SYNC, L_FADE, L_PHS, L_KEY, L_SKEW, LN_ };
enum LayerP
{
    P_OSC = 0, P_NLVL = P_OSC + NOSC * ON_, P_NCOL, P_NPAN, P_NAB, P_RSRC, P_RLVL, P_RPAN, P_RAB,
    P_FLT, P_FROUTE = P_FLT + 2 * FN_, P_FBAL, P_FFMS, P_FFMA, P_FMX,
    P_ENV = P_FMX + NOSC * NOSC, P_E4P = P_ENV + NENV * EN_,
    P_LFO, P_LAMP = P_LFO + NLFO * LN_, P_LPIT, P_LPITW, P_LSHP,
    P_ALVL, P_APAN, P_AVEL, P_ADRV, P_AVCA,
    P_VMODE, P_UNI, P_UDET, P_USPR, P_UTHK, P_GTIME, P_GTYPE, P_GLEG, P_DRIFT, P_VARI, P_CARD, P_BEND,
    P_MON, P_MRATE, P_MSWG, P_MDIR, P_MSMO, P_MSYNC, P_MLEN, 
    P_MFR = P_MLEN + NLANE, P_PROC = P_MFR + NLANE, P_MTX = P_PROC + NPROC * 4,
    P_PRET = P_MTX + NSLOT * 4, P_PREA, P_PREC, P_PREM, P_MODT, P_MODR, P_MODD, P_MODF, P_MODM, P_DT, P_DTIME, P_DSYNC, P_DFB, P_DTONE, P_DMIX, P_RSND,
    P_LON, P_KLO, P_KHI, P_VLO, P_VHI, P_TRN, P_LVOL, P_LPAN, NPV, P_INS = NPV, NP = P_INS + NINS * RN   // up to NPV: used by the voices
};
enum GlobP
{
    G_VOL = 0, G_POLY, G_ROT, G_TUNE, G_HQ, G_REVT, G_REVS, G_REVD, G_REVP, G_REVM, G_REVMOD, G_LIM,
    G_ARP, G_ARPM, G_ARPO, G_ARPR, G_ARPG, G_ARPS, G_ARPL, G_BPM,
    G_PX, G_PY, G_PFR, G_PTX, G_PTY, G_PBUMP, G_PBNC, G_PSPD, G_PLDIR, G_PLF, G_PLON, G_PHOLD, G_MAC, G_MPE = G_MAC + 8, G_MPB, G_MPP, G_MPS, G_KEY, G_SCL, G_CHD, G_CINV, G_STR, G_CN, G_EQON = G_CN + NCHN, G_EQPOS, G_BSON, G_BSM, G_BSX, G_BST = G_BSX + 3, G_BSD = G_BST + 4, G_BSL = G_BSD + 4, G_EQ = G_BSL + 4, G_RK = G_EQ + EQN * QN_, G_N = G_RK + NRK * RN, G_SMO = G_RK
};
enum { NT = NL * NP + G_N, GB = NL * NP };

static const char* const N_OTYPE = "Wave|Table|Shape|FM|Mine";
static const char* const N_CWAVE = "Saw|Pulse|Triangle|Saw + Pulse|Saw + Triangle|Pulse + Triangle|Twin Saw|Rub Saw|Shark|Sine|Supersaw 7";
static const char* const N_TABLE = "Purr Morph|Pulse Walk|Vowel Choir|Glass Bells|Drawbars|Odd to Even|Comb Teeth|Sync Sweep|Brass Bloom|Hollow Reed|Digital Dust|Metal Rail|Octave Stack|Fifth Stack|Formant Slide|Nasal Lead|Soft Keys|Saw Sweep|Square Sweep|Chime Drift|Growl|Hoover Bed|Whisper|Laser";
static const char* const N_SHAPER = "Warm|Hard|Sine Fold|Tri Fold|Tube|Diode|Third|Fifth|Rectify|Stairs|Fuzz|Twist";
static const char* const N_FMOP = "Soft Two|E-Piano|Bell|Brass|Slap Bass|Glass|Organ|Growl|Metal|Wood|Hollow Reed|Laser|Rave Donk|Choir Glow|Screamer|Sub Punch";
static const char* const N_WARP = "None|Bend|Mirror|Sync|Squeeze|Self PM|Skew|Window";
static const char* const N_SHIN = "Sine|Triangle";
static const char* const N_FTYPE = "Ladder 24|Ladder Full 24|Prowl 24|Claw LP 12|Claw HP 12|Cream Morph 12|Cream BP 12|Clean LP 12|Clean HP 12|Clean BP 12|Clean Notch 12|Clean LP 24|Clean HP 24|Clean BP 24|Clean Notch 24|Multi Morph";
// rest of the filter list: models from our Whiskerwave plugin, then the steeper slopes
inline const char* ftypes() { static Str<2000> t; if (! t.n) { t.a (N_FTYPE); for (int i = 1; i < whisker::kNumFilterTypes; ++i) { t.c ('|').a (whisker::kFilterNames[i]); } } return t.s; }
enum { NFT = 16 + whisker::kNumFilterTypes - 1 };
static const char* const N_LSHP = "Triangle|Sine|Saw|Ramp|Square|Step Random|Smooth Random|Exp Triangle|Exp Saw|Bump";
static const char* const N_DIV = "8 bar|4 bar|2 bar|1 bar|1/2 D|1/2|1/2 T|1/4 D|1/4|1/4 T|1/8 D|1/8|1/8 T|1/16 D|1/16|1/16 T|1/32|1/64";
static const char* const N_SRC = "None|Env Filter A|Env Filter B|Env Amp|Env Free|LFO Filter A|LFO Filter B|LFO Amp|LFO Pitch|LFO Shape|Velocity|Key|Mod wheel|Aftertouch|Pitch bend|Random|Voice card|Unison place|Lane A|Lane B|Lane C|Lane D|Pad X|Pad Y|Pad distance|Pad angle|Macro 1|Macro 2|Macro 3|Macro 4|Macro 5|Macro 6|Macro 7|Macro 8|Processor 1|Processor 2|Processor 3|Processor 4|Full on|Slide";
enum Src { S_NONE, S_E1, S_E2, S_E3, S_E4, S_L1, S_L2, S_L3, S_L4, S_L5, S_VEL, S_KEY, S_MW, S_AT, S_PB, S_RND, S_CARD, S_UNI, S_LA, S_LB, S_LC, S_LD, S_PX, S_PY, S_PD, S_PA, S_M1, S_P1 = S_M1 + 8, S_ONE = S_P1 + 4, S_SLD, NSRC };
// scales and chords, as distances from the root
enum { NSCALE = 17, C_KEY3 = 15, C_KEY4, C_MINE };
static const char* const N_SCALE = "Off|Major|Minor|Harmonic minor|Melodic minor|Dorian|Phrygian|Lydian|Mixolydian|Locrian|Phrygian dominant|Major pentatonic|Minor pentatonic|Blues|Whole tone|Hungarian minor|Hirajoshi|Double harmonic";
static const char* const SCALE[NSCALE + 1] = { "0123456789ab", "024579b", "023578a", "023578b", "023579b", "023579a", "013578a", "024679b", "024579a", "013568a", "014578a", "02479", "0357a", "03567a", "02468a", "023678b", "02378", "014578b" };
static const char* const N_CHORD = "Off|Octave|Power|Major|Minor|Sus 2|Sus 4|Major 7|Minor 7|Dominant 7|Major 9|Minor 9|Add 9|Diminished|Augmented|In key, 3 notes|In key, 4 notes|My chord";
static const char* const CHORD[C_KEY3] = { "", "c", "7", "47", "37", "27", "57", "47b", "37a", "47a", "47be", "37ae", "47e", "36", "48" };
inline int hexD (char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
inline bool inScale (int sc, int key, int n) { const int d = ((n - key) % 12 + 12) % 12; for (const char* c = SCALE[sc]; *c; ++c) if (hexD (*c) == d) return true; return false; }
inline int toScale (int sc, int key, int n) { if (! sc) return n; for (int i = 0; i < 12; ++i) { if (inScale (sc, key, n - i)) return n - i; if (inScale (sc, key, n + i)) return n + i; } return n; }
static const char* const N_PROC = "Off|Scale|Offset|Quantize|Smooth|Curve|Gate|Sum|Multiply";
static const char* const N_GRP[] = { "Osc 1", "Osc 2", "Osc 3", "Osc 4", "Noise and ring", "Filter A", "Filter B", "Env Filter A", "Env Filter B", "Env Amp", "Env Free", "LFO Filter A", "LFO Filter B", "LFO Amp", "LFO Pitch", "LFO Shape", "Amp", "Voice", "Motion", "Processors", "Matrix", "Layer FX", "Layer", "Master", "Arp", "Pad", "Macros", "FM", "Master EQ", "Band saturator", "Rack", "Key and chord" };
enum Grp { GR_O1, GR_NR = 4, GR_FA, GR_FB, GR_E1, GR_L1 = 11, GR_AMP = 16, GR_VOICE, GR_MOTION, GR_PROC, GR_MTX, GR_FX, GR_LAYER, GR_MASTER, GR_ARP, GR_PAD, GR_MAC, GR_FM, GR_EQ, GR_BS, GR_RK, GR_KEYS, NGRP };
static const char* const N_RATIO = "Off|1/8|1/4|1/3|1/2|2/3|3/4|1|1.01|1.25|1.33|1.41|1.5|1.73|2|2.5|2.76|3|3.5|4|5|5.4|6|7|8|9|10|11|12|13|14|15|16|20|24";
static const float RATIO[35] = { 0, .125f, .25f, .33333333f, .5f, .66666667f, .75f, 1, 1.01f, 1.25f, 1.33333333f, 1.41421356f, 1.5f, 1.7320508f, 2, 2.5f, 2.76f, 3, 3.5f, 4, 5, 5.4f, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20, 24 };
static const char* const N_EQTY = "Bell|Low shelf|High shelf|High pass|Low pass|Notch|Formant";
static const char* const N_SLOPE = "6 dB|12 dB|18 dB|24 dB|36 dB|48 dB|60 dB|72 dB|84 dB|96 dB";
static const char* const N_SAT = "Off|Warm|Tube|Transistor|Hard|Soft|Fat Cat";
// rack modules in menu order: grouped by what they do. 0 is empty.
struct Mods { int t[64], n = 0, back[64]; Str<1200> list; Mods() { static const char* const c[] = { "EQ", "Dynamics", "Drive", "Filter", "Modulation", "Delay", "Reverb", "Width", "Pitch and texture", "Rhythm", "Voice", "Tools" }; for (int& b : back) b = 0; list.a ("Empty"); t[0] = 0; for (auto* k : c) for (int i = 0; i < whisker::kNumFxTypes; ++i) if (seq (whisker::kFx[i].cat, k) && i != whisker::FX_split && i != whisker::FX_tgate) { t[++n] = i; back[i] = n; list.c ('|').a (whisker::kFx[i].name); } } };
inline const Mods& mods() { static const Mods m; return m; }
inline int modType (int k) { return mods().t[icl (k, 1, mods().n)]; }
inline const whisker::FxSpec& modSpec (int k) { return whisker::kFx[modType (k)]; }
inline float specN (const whisker::FxParamSpec& s, float v) { return cl (s.kind == whisker::PK::Exp ? lg2 (mx (v, s.mn) / s.mn) / lg2 (s.mx / s.mn) : (v - s.mn) / mx (1e-9f, s.mx - s.mn), 0, 1); }
inline float specV (const whisker::FxParamSpec& s, float n) { n = cl (n, 0, 1); if (s.kind == whisker::PK::Exp) return s.mn * ex2 (n * lg2 (s.mx / s.mn)); const float v = s.mn + n * (s.mx - s.mn); return s.kind == whisker::PK::Lin ? v : flo (v + .5f); }
inline void modDefaults (float* p) { const int k = rnd (p[R_TYPE]); for (int i = 0; i < RPN; ++i) p[R_P + i] = 0; if (k > 0) { const auto& s = modSpec (k); for (int i = 0; i < s.np; ++i) p[R_P + i] = specN (s.ps[i], s.ps[i].def); } }

inline const char* colorList() { return "Off|Drive|Fuzz|Fold|Crush|Ring|Tremolo|Squeeze|Tube Kit Cat 12AU7|Tube Tabby Tom 12AU7 aged|Tube Tuxedo 12AT7|Tube Old Tux 12AT7 aged|Tube Gold Cat 12AX7|Tube Meowlard 12AX7|Tube Bengal 12AX7|Tube Black Cat 12AX7|Tube Snowy 12AX7|Tube Alley Cat 12AX7 aged"; }
struct Table
{
    void slot (int b, const char* pre, const char* nm_, int n, u8 g)
    {
        auto I = [&] (const char* e, int k) { Str<14> s (pre); s.i (n + 1).a (e); if (k >= 0) s.i (k + 1); return s; }; auto N = [&] (const char* e, int k) { Str<30> s (nm_); s.i (n + 1).a (e); if (k >= 0) s.i (k + 1); return s; };
        set (b + R_TYPE, I ("t", -1).s, N (" Module", -1).s, 0, (float) mods().n, 0, CHOICE, U_CH, g, false, "Which effect sits in this slot. The effects are grouped: EQ, dynamics, drive, filter, modulation, delay, reverb, width, pitch, rhythm, voice, tools.", mods().list.s);
        set (b + R_ON, I ("o", -1).s, N (" On", -1).s, 0, 1, 1, CHOICE, U_CH, g, false, "Turns this effect on or off without a click.", "Off|On"); for (int i = 0; i < RPN; ++i) set (b + R_P + i, I ("p", i).s, N (" Knob ", i).s, 0, 1, 0, LIN, U_RACK, g, true, "A control of the effect in this slot.");
    }
    PDef d[NP + G_N]; bool ok = false;
    PDef& set (int i, const char* id, const char* nm, float lo, float hi, float def, u8 cv, u8 un, u8 grp, bool mod, const char* tip, const char* ch = nullptr)
    { PDef& p = d[i]; p.id.clr().a (id); p.name.clr().a (nm); p.lo = lo; p.hi = hi; p.def = def; p.curve = cv; p.unit = un; p.grp = grp; p.mod = mod; p.tip = tip; p.ch = ch; return p; }
    void init()
    {
        if (ok) return;
        auto id = [] (const char* a, int n, const char* b) { Str<14> s (a); if (n >= 0) s.i (n + 1); s.a (b); return s; };
        auto nm = [] (const char* a, int n, const char* b) { Str<30> s (a); if (n >= 0) { s.i (n + 1); } s.c (' ').a (b); return s; };
        for (int o = 0; o < NOSC; ++o)
        {
            const int b = P_OSC + o * ON_; const u8 g = (u8) (GR_O1 + o); auto S = [&] (int f, const char* i, const char* n, float lo, float hi, float df, u8 cv, u8 un, bool m, const char* t, const char* ch = nullptr) { set (b + f, id ("o", o, i).s, nm ("Osc ", o, n).s, lo, hi, df, cv, un, g, m, t, ch); };
            S (O_ON, "on", "On", 0, 1, o == 0, CHOICE, U_CH, false, "Turns this oscillator on. It can still be a source for sync, FM and ring when its level is 0.", "Off|On");
            S (O_TYPE, "typ", "Type", 0, 4, 0, CHOICE, U_CH, false, "Wave: analog style waves, with the seven voice supersaw. Table: moving digital waves. Shape: a sine or triangle pushed through a bending curve. FM: four operators in one oscillator. Mine: your own waves, from any WAV file.", N_OTYPE);
            S (O_WAVE, "wav", "Wave", 0, 23, 0, CHOICE, U_CH, false, "The wave, wavetable or shaper curve. The list follows the oscillator type.", N_CWAVE);
            S (O_SUB, "sub", "Warp", 0, 7, 0, CHOICE, U_CH, false, "Table: how Tone bends the wave. Shaper: which wave goes into the curve.", N_WARP);
            S (O_OCT, "oct", "Octave", -3, 3, 0, INT, U_INT, true, "Octave.");
            S (O_SEMI, "sem", "Semi", -12, 12, 0, INT, U_ST, true, "Transpose in semitones.");
            S (O_FINE, "fin", "Fine", -100, 100, 0, LIN, U_CT, true, "Fine tune in cents. Small differences between oscillators make the sound thick.");
            S (O_SHAPE, "shp", "Shape", 0, 1, 0, LIN, U_PCT, true, "Wave: pulse width or wave morph. Table and Mine: position in the table. Shape: how hard the curve is driven. FM: how strong the operators modulate. Drag the display sideways too.");
            S (O_TONE, "ton", "Tone", 0, 1, 0.5f, LIN, U_PCT, true, "Wave: blend of the two waves, or detune for Twin, Rub and Supersaw. Table and Mine: warp amount. Shape: offset, adds even harmonics. FM: feedback, from smooth to rough. Drag the display up and down too.");
            S (O_PHASE, "pha", "Phase", 0, 1, 0, LIN, U_DEG, false, "Start phase. All the way left runs free like analog, anything above restarts the wave at that point on every note.");
            S (O_HSYN, "syn", "Sync to", 0, 4, 0, CHOICE, U_CH, false, "Hard sync: this wave restarts each time the chosen oscillator completes a cycle.", "Off|Osc 1|Osc 2|Osc 3|Osc 4");
            S (O_FMS, "fms", "FM from", 0, 6, 0, CHOICE, U_CH, false, "Cross modulation: which source bends this oscillator's pitch at audio speed.", "Off|Osc 1|Osc 2|Osc 3|Osc 4|Noise|Self");
            S (O_FMA, "fma", "FM amount", 0, 1, 0, SQR, U_PCT, true, "Cross modulation depth. It goes through zero, so the note stays in tune.");
            S (O_LVL, "lvl", "Level", 0, 1, 0.75f, SQR, U_DB, true, "Level into the filters.");
            S (O_PAN, "pan", "Pan", -1, 1, 0, LIN, U_PAN, true, "Position of this oscillator. Panned sources run the filters in stereo.");
            S (O_AB, "ab", "Filter A/B", 0, 1, 0, LIN, U_AB, true, "Which filter this oscillator feeds: left is filter A, right is filter B.");
            S (O_RAT, "rat", "Ratio", 0, 34, 0, CHOICE, U_CH, false, "FM ratio: the pitch of this oscillator as a multiple of the note. Whole numbers sound tuned, the others like bells and metal. Off uses Octave and Semi.", N_RATIO);
            S (O_FEG, "feg", "FM fade", 0, 1, 0, LIN, U_PCT, true, "How much this oscillator's FM fades after the key is hit. 100% gives plucks, e-pianos and donks: bright at first, then soft."); S (O_FDC, "fdc", "FM fade time", 0.005f, 8, 0.35f, CUBE, U_TIME, true, "How long that fade takes.");
        }
        for (int a = 0; a < NOSC; ++a) for (int b = 0; b < NOSC; ++b) { Str<14> i ("x"); i.i (a + 1).i (b + 1); Str<30> n ("FM "); if (a == b) n.i (a + 1).a (" Feedback"); else n.i (a + 1).a (" to ").i (b + 1); set (P_FMX + a * NOSC + b, i.s, n.s, 0, 1, 0, SQR, U_PCT, GR_FM, true, a == b ? "This oscillator modulates itself. A little makes a sine into a saw, a lot makes noise." : "How strongly the row oscillator modulates the phase of the column oscillator. The modulator does not need any level in the mixer."); }
        set (P_NLVL, "nlv", "Noise Level", 0, 1, 0, SQR, U_DB, GR_NR, true, "Noise level."); set (P_NCOL, "nco", "Noise Color", -1, 1, 0, LIN, U_BIP, GR_NR, true, "Noise color: left is dark, centre is white, right is thin.");
        set (P_NPAN, "npa", "Noise Pan", -1, 1, 0, LIN, U_PAN, GR_NR, true, "Noise position."); set (P_NAB, "nab", "Noise Filter A/B", 0, 1, 0, LIN, U_AB, GR_NR, true, "Which filter the noise feeds.");
        set (P_RSRC, "rsr", "Ring Pair", 0, 5, 0, CHOICE, U_CH, GR_NR, false, "Which two oscillators are multiplied.", "1 x 2|3 x 4|1 x 3|2 x 4|1 x 4|2 x 3"); set (P_RLVL, "rlv", "Ring Level", 0, 1, 0, SQR, U_DB, GR_NR, true, "Ring modulator level.");
        set (P_RPAN, "rpa", "Ring Pan", -1, 1, 0, LIN, U_PAN, GR_NR, true, "Ring modulator position."); set (P_RAB, "rab", "Ring Filter A/B", 0, 1, 0, LIN, U_AB, GR_NR, true, "Which filter the ring modulator feeds.");
        for (int f = 0; f < 2; ++f)
        {
            const int b = P_FLT + f * FN_; const u8 g = (u8) (GR_FA + f); const char* pre = f ? "Filter B" : "Filter A"; const char* pi = f ? "fb" : "fa";
            auto S = [&] (int k, const char* i, const char* n, float lo, float hi, float df, u8 cv, u8 un, bool m, const char* t, const char* ch = nullptr) { set (b + k, id (pi, -1, i).s, nm (pre, -1, n).s, lo, hi, df, cv, un, g, m, t, ch); };
            S (F_ON, "on", "On", 0, 1, f == 0, CHOICE, U_CH, false, "Turns the filter on. Off lets the sound pass.", "Off|On");
            S (F_TYPE, "ty", "Type", 0, NFT - 1, f ? 8 : 0, CHOICE, U_CH, false, "Filter model. Ladder and Prowl are 24 dB with analog style saturation, Claw screams, Cream and Multi Morph blend modes, Clean stays neutral. Further down: Moog, MS, Jupiter, SEM and Prophet style models, acid, scream, combs, vowels, phasers and more.", ftypes());
            S (F_CUT, "cu", "Cutoff", 10, 136, f ? 10 : 136, LIN, U_NOTEHZ, true, "Cutoff frequency. Drag the dot in the display sideways too.");
            S (F_RES, "re", "Resonance", 0, 1, 0, LIN, U_PCT, true, "Boost at the cutoff. Near the top most models sing on their own. Drag the dot up and down too.");
            S (F_DRV, "dr", "Drive", 0, 1, 0.15f, LIN, U_PCT, true, "Input drive into the filter, level matched.");
            S (F_MORPH, "mo", "Morph", 0, 1, 0, LIN, U_PCT, true, "Cream Morph: low pass, notch, high pass. Multi Morph: low pass, band pass, high pass, dry. Vocal: A E I O U. Combs, phasers and dual peaks: damping, spread or gap.");
            S (F_KEY, "ke", "Key track", -1, 1, 0.3f, LIN, U_BIP, true, "How much the cutoff follows the keyboard. 100% follows the note exactly.");
            S (F_ENV, "en", "Env amount", -1, 1, 0, CUBE, U_CTR, true, "How far this filter's envelope moves the cutoff, up to 10 octaves each way.");
            S (F_VEL, "ve", "Velocity", -1, 1, 0, CUBE, U_CTR, true, "How far velocity moves the cutoff.");
            S (F_LFO, "lf", "LFO amount", -1, 1, 0, CUBE, U_CTR, true, "How far this filter's LFO moves the cutoff.");
        }
        set (P_FROUTE, "frt", "Filter Routing", 0, 1, 0, LIN, U_AB, GR_FA, true, "Left: side by side. Right: A runs into B. In between blends both."); d[P_FROUTE].unit = U_PCT;
        set (P_FBAL, "fbl", "Filter Balance", 0, 1, 0.5f, LIN, U_AB, GR_FA, true, "Balance between the two filter outputs. At full series only B is heard.");
        set (P_FFMS, "ffs", "Filter FM From", 0, 5, 0, CHOICE, U_CH, GR_FA, false, "Moves both cutoffs at audio speed for bubbling, fizzy tones.", "Off|Osc 1|Osc 2|Osc 3|Osc 4|Noise"); set (P_FFMA, "ffa", "Filter FM", 0, 1, 0, SQR, U_PCT, GR_FA, true, "Depth of the audio speed cutoff movement.");
        const char* en[] = { "Env Filter A", "Env Filter B", "Env Amp", "Env Free" };
        for (int e = 0; e < NENV; ++e)
        {
            const int b = P_ENV + e * EN_; const u8 g = (u8) (GR_E1 + e);
            auto S = [&] (int k, const char* i, const char* n, float lo, float hi, float df, u8 cv, u8 un, bool m, const char* t, const char* ch = nullptr) { set (b + k, id ("e", e, i).s, nm (en[e], -1, n).s, lo, hi, df, cv, un, g, m, t, ch); };
            S (E_DLY, "dl", "Delay", 0, 10, 0, CUBE, U_TIME, true, "Wait before the attack."); S (E_ATT, "at", "Attack", 0, 20, 0.002f, CUBE, U_TIME, true, "Time to reach the top.");
            S (E_HLD, "ho", "Hold", 0, 10, 0, CUBE, U_TIME, true, "Time to stay at the top."); S (E_DEC, "de", "Decay", 0, 30, 0.4f, CUBE, U_TIME, true, "Time to fall to the sustain level.");
            S (E_SUS, "su", "Sustain", 0, 1, e == 2 ? 0.8f : 0.f, LIN, U_PCT, true, "Level while the key is held."); S (E_REL, "rl", "Release", 0, 30, e == 2 ? 0.15f : 0.2f, CUBE, U_TIME, true, "Time to fade after the key is let go.");
            S (E_CRV, "cv", "Curve", 0, 1, 0.6f, LIN, U_PCT, true, "Left is straight lines, right is a strong analog bend."); S (E_LOOP, "lp", "Loop", 0, 2, 0, CHOICE, U_CH, false, "Off: normal. Held: repeats while the key is down. Always: repeats through the release.", "Off|Held|Always");
            S (E_VEL, "vl", "Velocity", 0, 1, 0, LIN, U_PCT, true, "How much velocity scales this envelope.");
        }
        set (P_E4P, "e4p", "Env Free to Pitch", -1, 1, 0, CUBE, U_CTR, GR_E1 + 3, true, "How far the free envelope bends the pitch, up to 5 octaves each way.");
        const char* ln[] = { "LFO Filter A", "LFO Filter B", "LFO Amp", "LFO Pitch", "LFO Shape" };
        for (int l = 0; l < NLFO; ++l)
        {
            const int b = P_LFO + l * LN_; const u8 g = (u8) (GR_L1 + l);
            auto S = [&] (int k, const char* i, const char* n, float lo, float hi, float df, u8 cv, u8 un, bool m, const char* t, const char* ch = nullptr) { set (b + k, id ("l", l, i).s, nm (ln[l], -1, n).s, lo, hi, df, cv, un, g, m, t, ch); };
            S (L_SHP, "sh", "Shape", 0, 9, 0, CHOICE, U_CH, false, "LFO shape.", N_LSHP); S (L_RATE, "rt", "Rate", 0, 1, l == 3 ? 0.55f : 0.3f, LIN, U_RATE, true, "Speed: 0.02 Hz to 60 Hz, or note lengths when Sync is on.");
            S (L_SYNC, "sy", "Sync", 0, 1, 0, CHOICE, U_CH, false, "Locks the speed to the song tempo.", "Off|On"); S (L_FADE, "fd", "Fade in", 0, 10, 0, CUBE, U_TIME, true, "Time for the LFO to grow after a note starts.");
            S (L_PHS, "ph", "Phase", 0, 1, 0, LIN, U_DEG, true, "Where in its cycle the LFO starts."); S (L_KEY, "ky", "Start", 0, 2, 1, CHOICE, U_CH, false, "Free: never restarts. Key: restarts on each note. Once: one cycle, then stays.", "Free|Key|Once");
            S (L_SKEW, "sk", "Skew", 0, 1, 0.5f, LIN, U_PCT, true, "Leans the shape left or right.");
        }
        set (P_LAMP, "lam", "LFO to Amp", 0, 1, 0, LIN, U_PCT, GR_L1 + 2, true, "Tremolo depth."); set (P_LPIT, "lpi", "LFO to Pitch", -1, 1, 0, CUBE, U_CTR, GR_L1 + 3, true, "Vibrato depth, up to 5 octaves for effects.");
        set (P_LPITW, "lpw", "Wheel to Vibrato", 0, 1, 0.12f, CUBE, U_CTR, GR_L1 + 3, true, "How much vibrato the mod wheel adds."); set (P_LSHP, "lsh", "LFO to Shape", -1, 1, 0, LIN, U_BIP, GR_L1 + 4, true, "Moves Shape on all four oscillators: pulse width, table position or shaper drive.");
        set (P_ALVL, "alv", "Amp Level", 0, 1, 0.8f, SQR, U_DB, GR_AMP, true, "Program level."); set (P_APAN, "apa", "Amp Pan", -1, 1, 0, LIN, U_PAN, GR_AMP, true, "Program position.");
        set (P_AVEL, "ave", "Amp Velocity", 0, 1, 0.4f, LIN, U_PCT, GR_AMP, true, "How much velocity changes the loudness."); set (P_ADRV, "adr", "Amp Drive", 0, 1, 0, LIN, U_PCT, GR_AMP, true, "Warm drive per voice after the filters, level matched. Chords stay clean of each other.");
        set (P_AVCA, "avc", "Amp Model", 0, 3, 0, CHOICE, U_CH, GR_AMP, false, "How the amplifier follows its envelope: Clean is even, Punch is snappier, Round is softer, Grit adds even harmonics.", "Clean|Punch|Round|Grit");
        set (P_VMODE, "vmo", "Voice Mode", 0, 2, 0, CHOICE, U_CH, GR_VOICE, false, "Poly, Mono (each key restarts) or Legato (tied keys do not restart).", "Poly|Mono|Legato"); set (P_UNI, "uni", "Unison", 1, 8, 1, INT, U_INT, GR_VOICE, false, "Voices per note.");
        set (P_UDET, "ude", "Unison Detune", 0, 200, 18, SQR, U_CT, GR_VOICE, true, "Distance between unison voices."); set (P_USPR, "usp", "Unison Spread", 0, 1, 0.7f, LIN, U_PCT, GR_VOICE, true, "Stereo width of the unison voices.");
        set (P_UTHK, "uth", "Unison Thickness", 0, 1, 0.3f, LIN, U_PCT, GR_VOICE, true, "Makes the unison spacing uneven for a denser sound."); set (P_GTIME, "gti", "Glide Time", 0, 5, 0, CUBE, U_TIME, GR_VOICE, true, "Slide time between notes.");
        set (P_GTYPE, "gty", "Glide Type", 0, 2, 0, CHOICE, U_CH, GR_VOICE, false, "Even: same time for any distance. Rate: far notes take longer. Rubber: fast start, slow landing.", "Even|Rate|Rubber"); set (P_GLEG, "gle", "Glide When", 0, 1, 0, CHOICE, U_CH, GR_VOICE, false, "Always, or only when notes overlap.", "Always|Tied");
        set (P_DRIFT, "dri", "Drift", 0, 1, 0.2f, LIN, U_PCT, GR_VOICE, true, "Slow random pitch movement of every oscillator, up to 10 cents."); set (P_VARI, "var", "Voice Variation", 0, 2, 0.6f, LIN, U_PCT, GR_VOICE, true, "How different the virtual voice cards are: pitch, cutoff, width, envelope and LFO speed.");
        set (P_CARD, "crd", "Card Set", 0, 255, 87, INT, U_INT, GR_VOICE, false, "Picks one of 256 sets of voice cards. Each has its own small flaws."); set (P_BEND, "bnd", "Bend Range", 0, 24, 2, INT, U_ST, GR_VOICE, false, "Pitch wheel range.");
        set (P_MON, "mon", "Motion On", 0, 1, 0, CHOICE, U_CH, GR_MOTION, false, "Turns the motion sequence on for this layer.", "Off|On"); set (P_MRATE, "mra", "Motion Rate", 0, 17, 14, CHOICE, U_CH, GR_MOTION, false, "Length of one step.", N_DIV);
        set (P_MSWG, "msw", "Motion Swing", 0, 1, 0, LIN, U_PCT, GR_MOTION, true, "Delays every second step."); set (P_MDIR, "mdi", "Motion Direction", 0, 3, 0, CHOICE, U_CH, GR_MOTION, false, "Playing direction.", "Forward|Backward|Back and forth|Random");
        set (P_MSMO, "msm", "Motion Smooth", 0, 1, 0, LIN, U_PCT, GR_MOTION, true, "Slides between the steps of lanes A to D."); set (P_MSYNC, "msy", "Motion Start", 0, 2, 0, CHOICE, U_CH, GR_MOTION, false, "Note: every note runs its own copy from step 1. Song: all notes share the song position. Advance: each new note begins one step further.", "Note|Song|Advance");
        const char* lan[] = { "Lane Gate", "Lane Pitch", "Lane A", "Lane B", "Lane C", "Lane D" }; for (int i = 0; i < NLANE; ++i) set (P_MLEN + i, id ("ml", i, "").s, nm (lan[i], -1, "Length").s, 1, NSTEP, 16, INT, U_INT, GR_MOTION, false, "Number of steps in this lane. Different lengths drift against each other.");
        for (int i = 0; i < NLANE; ++i) set (P_MFR + i, id ("mf", i, "").s, nm (lan[i], -1, "Loop From").s, 1, NSTEP, 1, INT, U_INT, GR_MOTION, false, "The lane plays once from step 1, then repeats from this step. Good for an opening that comes only once per note.");
        for (int i = 0; i < NPROC; ++i) { const int b = P_PROC + i * 4; set (b, id ("pr", i, "t").s, nm ("Processor ", i, "Type").s, 0, 8, 0, CHOICE, U_CH, GR_PROC, false, "What this processor does with its sources. Pick Processor 1 to 4 as a source in the matrix.", N_PROC); set (b + 1, id ("pr", i, "a").s, nm ("Processor ", i, "Source A").s, 0, NSRC - 1, 0, CHOICE, U_CH, GR_PROC, false, "Main input.", N_SRC); set (b + 2, id ("pr", i, "b").s, nm ("Processor ", i, "Source B").s, 0, NSRC - 1, 0, CHOICE, U_CH, GR_PROC, false, "Second input for Gate, Sum and Multiply.", N_SRC); set (b + 3, id ("pr", i, "m").s, nm ("Processor ", i, "Amount").s, 0, 1, 0.5f, LIN, U_PCT, GR_PROC, true, "Scale: gain. Offset: shift. Quantize: number of steps. Smooth: slide time. Curve: bend. Gate: threshold."); }
        for (int i = 0; i < NSLOT; ++i) { const int b = P_MTX + i * 4; set (b, id ("m", i, "s").s, nm ("Slot ", i, "Source").s, 0, NSRC - 1, 0, CHOICE, U_CH, GR_MTX, false, "What moves the target.", N_SRC); set (b + 1, id ("m", i, "d").s, nm ("Slot ", i, "Target").s, 0, NP + G_N, 0, INT, U_INT, GR_MTX, false, "Which control is moved."); set (b + 2, id ("m", i, "a").s, nm ("Slot ", i, "Amount").s, -1, 1, 0, LIN, U_BIP, GR_MTX, true, "How far. 100% covers the whole range of the target."); set (b + 3, id ("m", i, "v").s, nm ("Slot ", i, "Via").s, 0, NSRC - 1, 0, CHOICE, U_CH, GR_MTX, false, "A second source that scales the amount.", N_SRC); }
        set (P_PRET, "xpt", "Color Type", 0, 17, 0, CHOICE, U_CH, GR_FX, false, "First effect of the layer.", colorList()); set (P_PREA, "xpa", "Color Amount", 0, 1, 0.4f, LIN, U_PCT, GR_FX, true, "Amount or depth. For tubes: how hard the tube is driven, level matched."); set (P_PREC, "xpc", "Color Tone", 0, 1, 0.6f, LIN, U_PCT, GR_FX, true, "Brightness, or speed for Ring and Tremolo."); set (P_PREM, "xpm", "Color Mix", 0, 1, 1, LIN, U_PCT, GR_FX, true, "Dry on the left, wet on the right.");
        set (P_MODT, "xmt", "Movement Type", 0, 6, 0, CHOICE, U_CH, GR_FX, false, "Second effect of the layer.", "Off|Chorus|Ensemble|Flanger|Phaser|Rotor|Wah"); set (P_MODR, "xmr", "Movement Rate", 0, 1, 0.3f, LIN, U_PCT, GR_FX, true, "Speed."); set (P_MODD, "xmd", "Movement Depth", 0, 1, 0.5f, LIN, U_PCT, GR_FX, true, "Depth."); set (P_MODF, "xmf", "Movement Feedback", 0, 1, 0.2f, LIN, U_PCT, GR_FX, true, "Feedback or resonance."); set (P_MODM, "xmm", "Movement Mix", 0, 1, 0.5f, LIN, U_PCT, GR_FX, true, "Dry on the left, wet on the right.");
        set (P_DT, "xdt", "Delay Type", 0, 4, 0, CHOICE, U_CH, GR_FX, false, "Third effect of the layer.", "Off|Stereo|Ping pong|Tape|Reverse"); set (P_DTIME, "xdl", "Delay Time", 0, 1, 0.5f, LIN, U_RATE, GR_FX, false, "Echo time: 10 ms to 2 s, or note lengths with Sync."); set (P_DSYNC, "xds", "Delay Sync", 0, 1, 1, CHOICE, U_CH, GR_FX, false, "Locks the echo to the song tempo.", "Off|On"); set (P_DFB, "xdf", "Delay Feedback", 0, 1, 0.4f, LIN, U_PCT, GR_FX, true, "How many repeats."); set (P_DTONE, "xdc", "Delay Tone", 0, 1, 0.6f, LIN, U_PCT, GR_FX, true, "Brightness of the repeats."); set (P_DMIX, "xdm", "Delay Mix", 0, 1, 0.25f, LIN, U_PCT, GR_FX, true, "Echo level.");
        set (P_RSND, "xrs", "Reverb Send", 0, 1, 0.3f, LIN, U_PCT, GR_FX, true, "How much of this layer goes to the shared reverb.");
        set (P_LON, "lon", "Layer On", 0, 1, 1, CHOICE, U_CH, GR_LAYER, false, "Turns the layer on.", "Off|On"); set (P_KLO, "klo", "Lowest Key", 0, 127, 0, INT, U_KEY, GR_LAYER, false, "Lowest key that plays this layer."); set (P_KHI, "khi", "Highest Key", 0, 127, 127, INT, U_KEY, GR_LAYER, false, "Highest key that plays this layer.");
        set (P_VLO, "vlo", "Softest Hit", 1, 127, 1, INT, U_INT, GR_LAYER, false, "Softest velocity that plays this layer."); set (P_VHI, "vhi", "Hardest Hit", 1, 127, 127, INT, U_INT, GR_LAYER, false, "Hardest velocity that plays this layer."); set (P_TRN, "trn", "Transpose", -36, 36, 0, INT, U_ST, GR_LAYER, false, "Transpose of this layer.");
        set (P_LVOL, "lvo", "Layer Volume", 0, 1, 0.8f, SQR, U_DB, GR_LAYER, true, "Layer volume in the mix."); set (P_LPAN, "lpa", "Layer Pan", -1, 1, 0, LIN, U_PAN, GR_LAYER, true, "Layer position in the mix.");
        const int G = NP;
        set (G + G_VOL, "vol", "Volume", 0, 1, 0.75f, SQR, U_DB, GR_MASTER, true, "Master volume."); set (G + G_POLY, "pol", "Polyphony", 4, 256, 24, INT, U_INT, GR_MASTER, false, "Most voices at once, all layers together. Lower it if the computer struggles."); set (G + G_ROT, "rot", "Layer Rotate", 0, 3, 0, CHOICE, U_CH, GR_MASTER, false, "Off: layers stack. Turn: each key plays the next layer. Dice: a random layer. Turn 2: pairs of layers.", "Off|Turn|Dice|Turn 2"); set (G + G_TUNE, "tun", "Master Tune", -100, 100, 0, LIN, U_CT, GR_MASTER, false, "Fine tune of the whole instrument.");
        set (G + G_HQ, "hq", "Quality", 0, 1, 1, CHOICE, U_CH, GR_MASTER, false, "Light uses less computer power, High is cleaner on bright sounds.", "Light|High");
        set (G + G_REVT, "rvt", "Reverb Type", 0, 27, 0, CHOICE, U_CH, GR_MASTER, false, "Character of the shared reverb.", "Paw Hall|Paw Plate|Paw Room|Paw Shimmer|Room|Plate|Hall|Cathedral|Chamber|Spring|Shimmer|Gated|Bloom|Ambient|Purrr Plate|Purrr Hall|Velvet|Purrr Room|Purrr Chamber|Arena|Purrr Spring|Purrr Gated|Reverse|Lexicat Hall|Lexicat Random Hall|Lexicat Plate|Lexicat Chamber|Lexicat Room"); set (G + G_REVS, "rvs", "Reverb Time", 0, 1, 0.5f, LIN, U_PCT, GR_MASTER, true, "How long it rings, 0.2 to 20 seconds."); set (G + G_REVD, "rvd", "Reverb Tone", 0, 1, 0.55f, LIN, U_PCT, GR_MASTER, true, "Brightness of the tail."); set (G + G_REVP, "rvp", "Reverb Pre-delay", 0, 0.25f, 0.015f, SQR, U_TIME, GR_MASTER, true, "Gap before the reverb starts."); set (G + G_REVM, "rvm", "Reverb Level", 0, 1, 0.5f, LIN, U_PCT, GR_MASTER, true, "Reverb level."); set (G + G_REVMOD, "rvo", "Reverb Motion", 0, 1, 0.4f, LIN, U_PCT, GR_MASTER, true, "Slow movement in the tail, keeps it from ringing.");
        set (G + G_LIM, "lim", "Limiter", 0, 1, 1, CHOICE, U_CH, GR_MASTER, false, "Smooth limiter that keeps the output below 0 dB.", "Off|On");
        set (G + G_ARP, "aon", "Arp On", 0, 1, 0, CHOICE, U_CH, GR_ARP, false, "Turns the arpeggiator on.", "Off|On"); set (G + G_ARPM, "amo", "Arp Pattern", 0, 5, 0, CHOICE, U_CH, GR_ARP, false, "Order of the notes.", "Up|Down|Up and down|Random|As played|Chord"); set (G + G_ARPO, "aoc", "Arp Octaves", 1, 4, 1, INT, U_INT, GR_ARP, false, "Octave range."); set (G + G_ARPR, "ara", "Arp Rate", 0, 17, 14, CHOICE, U_CH, GR_ARP, false, "Speed.", N_DIV); set (G + G_ARPG, "aga", "Arp Gate", 0.05f, 1, 0.6f, LIN, U_PCT, GR_ARP, false, "Note length."); set (G + G_ARPS, "asw", "Arp Swing", 0, 1, 0, LIN, U_PCT, GR_ARP, false, "Delays every second note."); set (G + G_ARPL, "ala", "Latch", 0, 1, 0, CHOICE, U_CH, GR_ARP, false, "Keeps notes going after you let go. Works with and without the arp.", "Off|On"); set (G + G_BPM, "bpm", "Tempo", 40, 240, 140, LIN, U_INT, GR_ARP, false, "Tempo used when the host gives none.");
        set (G + G_KEY, "key", "Key", 0, 11, 0, CHOICE, U_CH, GR_KEYS, false, "Root note of the scale and of the chords that stay in key.", "C|C#|D|D#|E|F|F#|G|G#|A|A#|B");
        set (G + G_SCL, "scl", "Scale", 0, NSCALE, 0, CHOICE, U_CH, GR_KEYS, false, "Moves every played note to the nearest note of this scale, so no key sounds wrong. Chords, arp and the pitch lane follow too.", N_SCALE);
        set (G + G_CHD, "chd", "Chord", 0, C_MINE, 0, CHOICE, U_CH, GR_KEYS, false, "One key plays a whole chord. In key 3 and 4 build the right chord for every key of the scale. My chord is the one you teach with LEARN.", N_CHORD);
        set (G + G_CINV, "civ", "Chord Inversion", 0, 3, 0, INT, U_INT, GR_KEYS, false, "Moves the lowest notes of the chord up an octave.");
        set (G + G_STR, "str", "Chord Strum", 0, .12f, 0, SQR, U_TIME, GR_KEYS, false, "Time between the notes of a chord, like a hand over strings.");
        for (int i = 0; i < NCHN; ++i) set (G + G_CN + i, id ("cn", i, "").s, nm ("My Chord Note ", i, "").s, -24, 24, 0, INT, U_ST, GR_KEYS, false, "Distance from the key you play. Zero is not used.");
        set (G + G_PX, "pdx", "Pad X", 0, 1, 0.5f, LIN, U_PCT, GR_PAD, false, "Resting place, left to right."); set (G + G_PY, "pdy", "Pad Y", 0, 1, 0.5f, LIN, U_PCT, GR_PAD, false, "Resting place, bottom to top."); set (G + G_PFR, "pfr", "Friction", 0, 1, 0.25f, LIN, U_PCT, GR_PAD, false, "How fast the ball slows down."); set (G + G_PTX, "ptx", "Tilt X", -1, 1, 0, LIN, U_BIP, GR_PAD, false, "Leans the floor left or right."); set (G + G_PTY, "pty", "Tilt Y", -1, 1, 0, LIN, U_BIP, GR_PAD, false, "Leans the floor down or up."); set (G + G_PBUMP, "pbu", "Hill", -1, 1, 0, LIN, U_BIP, GR_PAD, false, "Right: a hill in the middle pushes the ball away. Left: a bowl pulls it in, so it circles."); set (G + G_PBNC, "pbo", "Bounce", 0, 1, 0.8f, LIN, U_PCT, GR_PAD, false, "How lively the walls are."); set (G + G_PSPD, "psp", "Time", 0.1f, 4, 1, SQR, U_NONE, GR_PAD, false, "Slow motion or fast forward."); set (G + G_PLDIR, "pld", "Launch Angle", 0, 1, 0.12f, LIN, U_DEG, GR_PAD, false, "Direction of the automatic launch."); set (G + G_PLF, "plf", "Launch Force", 0, 1, 0.5f, LIN, U_PCT, GR_PAD, false, "Strength of the automatic launch."); set (G + G_PLON, "plo", "Launch On Note", 0, 1, 0, CHOICE, U_CH, GR_PAD, false, "Throws the ball from its resting place on every new note.", "Off|On"); set (G + G_PHOLD, "pho", "Stay", 0, 1, 1, CHOICE, U_CH, GR_PAD, false, "On: the ball stays where it stops. Off: it returns to its resting place.", "Off|On");
        for (int i = 0; i < 8; ++i) set (G + G_MAC + i, id ("mac", i, "").s, nm ("Macro ", i, "").s, 0, 1, 0, LIN, U_PCT, GR_MAC, false, "One knob for many targets. Pick Macro as a source in the matrix, or right click any knob.");
        for (int i = 0; i < 8; ++i) { auto& n = d[NP + G_MAC + i].name; if (n.n && n.s[n.n - 1] == ' ') n.s[--n.n] = 0; }
        set (G + G_MPE, "mpe", "MPE", 0, 2, 1, CHOICE, U_CH, GR_MASTER, false, "For controllers that bend, press and slide every note on its own. Auto notices one by itself. On also works for controllers it does not recognise.", "Off|Auto|On"); set (G + G_MPB, "mpb", "MPE Bend Range", 1, 96, 48, INT, U_ST, GR_MASTER, false, "How far a full bend of one note goes. 48 is what nearly every MPE controller and DAW uses.");
        set (G + G_MPP, "mpp", "MPE Press", 0, 1, .4f, LIN, U_PCT, GR_MASTER, false, "How much pressing a key opens the filters and lifts the level of that note. Layers that use Aftertouch as a source on the MOD page keep their own setup."); set (G + G_MPS, "mps", "MPE Slide", 0, 1, .4f, LIN, U_PCT, GR_MASTER, false, "How much sliding along a key opens or closes the filters of that note. Layers that use Slide as a source on the MOD page keep their own setup.");
        { const auto g = GR_EQ; set (G + G_EQON, "qon", "EQ On", 0, 1, 1, CHOICE, U_CH, g, false, "Turns the whole master EQ on or off.", "Off|On"); set (G + G_EQPOS, "qps", "EQ Place", 0, 1, 0, CHOICE, U_CH, g, false, "Where the EQ and the band saturator sit: before or after the effect rack.", "Before rack|After rack");
          static const float fq[EQN] = { 45, 59, 74, 86, 99, 111, 121, 119.2f }; for (int i = 0; i < EQN; ++i) { const int b = G + G_EQ + i * QN_; auto S = [&] (int f, const char* e, const char* n, float lo, float hi, float df, u8 cv, u8 un, const char* t, const char* ch = nullptr) { Str<14> a ("q"); a.i (i + 1).a (e); Str<30> m ("EQ "); m.i (i + 1).c (' ').a (n); set (b + f, a.s, m.s, lo, hi, df, cv, un, g, cv != CHOICE, t, ch); };
            S (Q_ON, "on", "On", 0, 1, i == 0 || i == 3 || i == 7, CHOICE, U_CH, "Turns this band on.", "Off|On"); S (Q_TY, "ty", "Type", 0, 6, i == 0 ? 1.f : i == 7 ? 2.f : 0.f, CHOICE, U_CH, "Shape of this band.", N_EQTY); S (Q_F, "f", "Freq", 16, 136, fq[i], LIN, U_NOTEHZ, "Frequency of this band."); S (Q_G, "g", "Gain", -18, 18, 0, LIN, U_DB, "Boost or cut."); S (Q_Q, "q", "Width", .2f, 12, i == 3 ? .8f : 1.f, CUBE, U_NUM, "Width. Higher is narrower.");
            S (Q_DY, "dy", "Dynamic", 0, 1, 0, CHOICE, U_CH, "Dynamic EQ: the gain moves to the second gain when this band gets louder than the threshold.", "Off|On"); S (Q_TH, "th", "Threshold", -60, 0, -24, LIN, U_DB, "Level where the band starts to move."); S (Q_DG, "dg", "Loud gain", -18, 18, -6, LIN, U_DB, "The gain the band moves to when it is loud. Lower than Gain tames harsh moments, higher makes it bite."); S (Q_SA, "sa", "Saturation", 0, 6, 0, CHOICE, U_CH, "Saturates only the range of this band. Level matched, so it adds harmonics and not volume.", N_SAT); S (Q_AM, "am", "Sat amount", 0, 1, .3f, LIN, U_PCT, "How hard this band is saturated."); S (Q_SL, "sl", "Slope", 0, 9, 1, CHOICE, U_CH, "High pass and low pass: how steep the cut is, in dB per octave. 6 is gentle, 96 is a wall.", N_SLOPE); } }
        { const auto g = GR_BS; set (G + G_BSON, "bso", "Band Sat On", 0, 1, 0, CHOICE, U_CH, g, false, "Splits the sound into four bands and saturates each one on its own.", "Off|On"); set (G + G_BSM, "bsm", "Band Sat Mix", 0, 1, 1, LIN, U_PCT, g, true, "Dry on the left, saturated on the right. No phase trouble in between."); static const float xf[3] = { 43, 74, 103 }; for (int i = 0; i < 3; ++i) { Str<14> a ("bx"); a.i (i + 1); Str<30> m ("Band Split "); m.i (i + 1); set (G + G_BSX + i, a.s, m.s, 28, 128, xf[i], LIN, U_NOTEHZ, g, true, "Where the bands are split. Drag the line in the picture too."); }
          for (int i = 0; i < 4; ++i) { auto Q = [&] (const char* e) { Str<14> a (e); a.i (i + 1); return a; }; auto M = [&] (const char* e) { Str<30> m ("Band "); m.i (i + 1).a (e); return m; }; set (G + G_BST + i, Q ("bt").s, M (" Type").s, 0, 6, i ? 1.f : 0.f, CHOICE, U_CH, g, false, "Kind of saturation in this band.", N_SAT); set (G + G_BSD + i, Q ("bd").s, M (" Drive").s, 0, 1, .3f, LIN, U_PCT, g, true, "How hard this band is driven. Level matched."); set (G + G_BSL + i, Q ("bl").s, M (" Level").s, -12, 12, 0, LIN, U_DB, g, true, "Volume of this band."); } }
        for (int i = 0; i < NRK; ++i) slot (G + G_RK + i * RN, "k", "Rack ", i, GR_RK); for (int i = 0; i < NINS; ++i) slot (P_INS + i * RN, "i", "Insert ", i, GR_FX);
        ok = true;
    }
};
inline Table& tab() { static Table t; if (! t.ok) t.init(); return t; }
inline const PDef& def (int i) { return i < GB ? tab().d[i % NP] : tab().d[NP + i - GB]; }
inline float toN (const PDef& p, float v) { float t = cl ((v - p.lo) / (p.hi - p.lo), 0, 1); if (p.curve == SQR) return sq (t); if (p.curve == CUBE) { if (p.lo < 0) { t = t * 2 - 1; const float a = t < 0 ? -pw (-t, 1.f / 3) : pw (t, 1.f / 3); return a * 0.5f + 0.5f; } return pw (t, 1.f / 3); } return t; }
inline float toV (const PDef& p, float n) { n = cl (n, 0, 1); float t = n; if (p.curve == SQR) t = n * n; else if (p.curve == CUBE) { if (p.lo < 0) { const float a = n * 2 - 1; t = a * a * a * 0.5f + 0.5f; } else t = n * n * n; } float v = p.lo + t * (p.hi - p.lo); if (p.curve == CHOICE || p.curve == INT) v = flo (v + 0.5f); return v; }
inline bool stepped (const PDef& p) { return p.curve == CHOICE || p.curve == INT; }
inline const char* nth (const char* list, int k, Str<28>& o) { o.clr(); while (k > 0 && *list) { if (*list == '|') --k; ++list; } while (*list && *list != '|') o.c (*list++); return o.s; }
inline int cnt (const char* list) { int n = 1; for (; *list; ++list) if (*list == '|') ++n; return n; }
static constexpr float DIVB[18] = { 32, 16, 8, 4, 3, 2, 1.33333333f, 1.5f, 1, 0.66666667f, 0.75f, 0.5f, 0.33333333f, 0.375f, 0.25f, 0.16666667f, 0.125f, 0.0625f };   // beats
inline float lfoHz (float r) { return 0.02f * ex2 (r * 11.5507f); }
inline float nhz (float n) { return 440.f * ex2 ((n - 69.f) / 12.f); }
inline int divIdx (float r) { return icl (rnd (r * 17), 0, 17); }
// list that the Wave control shows depends on the oscillator type
inline const char* waveList (int type) { return type == 0 ? N_CWAVE : type == 1 ? N_TABLE : type == 2 ? N_SHAPER : type == 3 ? N_FMOP : "Your wave"; }

inline void noteName (int n, Str<28>& o) { static const char* const k[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; o.a (k[((n % 12) + 12) % 12]).i (n / 12 - 1); }
// can the matrix move knob j of a module? Lists stay still, switches and whole numbers move in steps
inline bool slotMod (int ty, int j) { if (ty < 1 || j < 0 || j >= modSpec (ty).np) return false; const auto& s = modSpec (ty).ps[j]; return ! s.items && s.kind != whisker::PK::List; }
// value as text; `all` is the full parameter array so linked values (type, sync) read right
inline void valText (int i, float v, const float* all, Str<28>& o)
{
    const PDef& p = def (i); o.clr(); const int k = i < GB ? i % NP : -1; const float* L = i < GB ? all + (i / NP) * NP : all;
    if (k >= 0 && k < P_NLVL) { const int f = k % ON_, b = k - f; if (f == O_WAVE) { const char* l = waveList (rnd (L[b + O_TYPE])); nth (l, imn (rnd (v), cnt (l) - 1), o); return; } if (f == O_SUB) { { const bool sh = rnd (L[b + O_TYPE]) == 2; nth (sh ? N_SHIN : N_WARP, sh ? imn (1, rnd (v)) : rnd (v), o); } return; } if (f == O_PHASE && v < 0.003f) { o.a ("Free"); return; } }
    if (k == P_DTIME) { if (L[P_DSYNC] > 0.5f) nth (N_DIV, divIdx (v), o); else { const float ms = 10 * ex2 (v * 7.644f); if (ms < 1000) o.f (ms, 0).a (" ms"); else o.f (ms / 1000, 2).a (" s"); } return; }
    if (k >= P_LFO && k < P_LAMP && (k - P_LFO) % LN_ == L_RATE) { if (L[k - L_RATE + L_SYNC] > 0.5f) nth (N_DIV, divIdx (v), o); else { const float h = lfoHz (v); o.f (h, h < 10 ? 2 : 1).a (" Hz"); } return; }
    if (k >= P_MTX && k < P_PRET && (k - P_MTX) % 4 == 1) { const int t = rnd (v); if (t < 1 || t > NP + G_N) { o.a ("None"); return; } if (tab().d[t - 1].unit == U_RACK)
        { const int m = t - 1, r = m < NP ? m - P_INS : m - NP - G_RK, j = r % RN - R_P, ty = rnd (m < NP ? L[P_INS + r / RN * RN] : all[GB + G_RK + r / RN * RN]); o.a (m < NP ? "Ins " : "Rack ").i (r / RN + 1).c (' ').a (slotMod (ty, j) ? modSpec (ty).ps[j].label : "-"); return; } o.a (tab().d[t - 1].name.s); return; }
    if (p.unit == U_RACK)
    {
        const int g = i < GB ? P_INS + (k - P_INS) / RN * RN : i - (i - GB - G_RK) % RN, j = i < GB ? (k - P_INS) % RN - R_P : (i - GB - G_RK) % RN - R_P; const int ty = rnd (L[g]); if (ty < 1 || j >= modSpec (ty).np) { o.a ("-"); return; } const auto& s = modSpec (ty).ps[j]; const float x = specV (s, v);
        if (seq (s.key, "wmid") || seq (s.key, "wside")) { if (x > 1.004f) o.c ('+').f ((x - 1) * 12, 1).a (" dB"); else if (x < .004f) o.a ("Off"); else o.f (x * 100, 0).a ("%"); return; }
        if (seq (s.unit, " ms") && s.mn == .5f && x < .6f) { o.a ("Auto"); return; }
        if (s.items) { o.a (s.items[icl (rnd (x - s.mn), 0, s.nItems - 1)]); return; } if (s.kind == whisker::PK::Int) { if (s.mn == 0 && s.mx == 1) o.a (x > .5f ? "On" : "Off"); else o.i (rnd (x)).a (s.unit); return; }
        if (! *s.unit && s.mx <= 1.001f && s.mx > .5f && s.mn >= -1.001f) { o.f (x * 100, 0).a ("%"); return; } if (seq (s.unit, " Hz") && x >= 1000) { o.f (x / 1000, 2).a (" kHz"); return; } const float a = fab (x); o.f (x, a >= 100 ? 0 : a >= 10 ? 1 : 2).a (s.unit); return;
    }
    switch (p.unit)
    {
        case U_CH: nth (p.ch, rnd (v), o); break;
        case U_PCT: o.f (v * 100, 0).a ("%"); break; case U_BIP: if (v > 0.0004f) o.c ('+'); o.f (v * 100, 0).a ("%"); break;
        case U_CTR: if (v > 0.00004f) o.c ('+'); { const float a = fab (v) * 100; o.f (v * 100, a < 1 ? 2 : a < 10 ? 1 : 0).a ("%"); } break;
        case U_NOTEHZ: { const float h = nhz (v); if (h < 1000) o.f (h, h < 100 ? 1 : 0).a (" Hz"); else o.f (h / 1000, 2).a (" kHz"); break; }
        case U_TIME: if (v < 1) o.f (v * 1000, v < 0.01f ? 1 : 0).a (" ms"); else o.f (v, 2).a (" s"); break;
        case U_RATE: o.f (v * 100, 0).a ("%"); break;
        case U_ST: if (v > 0) o.c ('+'); o.i (rnd (v)).a (" st"); break; case U_CT: if (v > 0.04f && p.lo < 0) o.c ('+'); o.f (v, 1).a (" ct"); break;
        case U_DB: if (p.lo < 0) { if (v > 0.04f) o.c ('+'); o.f (v, 1).a (" dB"); } else if (v < 0.0005f) o.a ("-inf dB"); else o.f (g2db (v), 1).a (" dB"); break;
        case U_DEG: o.f (v * 360, 0).a ("\xC2\xB0"); break; case U_KEY: noteName (rnd (v), o); break;
        case U_PAN: if (fab (v) < 0.005f) o.a ("Centre"); else o.i (rnd (fab (v) * 100)).a (v < 0 ? " L" : " R"); break;
        case U_AB: if (v < 0.005f) o.a ("A"); else if (v > 0.995f) o.a ("B"); else o.i (100 - rnd (v * 100)).a ("/").i (rnd (v * 100)); break;
        case U_INT: o.i (rnd (v)); break; case U_NUM: o.f (v, 2); break; default: o.f (v, 2); break;
    }
}
}
