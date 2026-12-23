// The voice sound path, several voices at a time. The same formulas as always, written for 4 lanes (every computer) and 8 lanes (AVX2, picked while running).
// The engine fills one Job per voice and per 16 samples; jobs with the same Shape run side by side.
#pragma once
#include "mywaves.h"
#include "rack/Fx.h"
#include "rack/Filters.h"
#if defined (__x86_64__) || defined (_M_X64) || defined (__i386__)
 #define PURR_X86 1
 #include <cpuid.h>
#endif
namespace purr
{
inline int gLanes = 0;   // tests set 4 to try the path of older processors
struct Shape   // what must be equal for voices to run side by side
{
    u8 run = 0, calc = 0, used = 0, pm = 0, ring = 0, noise = 0, nch = 1, vc = 0, dark = 0, drv = 0, os = 2, fon = 0, inter = 0, fm = 0; signed char ty[4] {}, wv[4] {}, sb[4] {}, syn[4] {}, fms[4] {}, fty[2] {}, ffs = -1, pad = 0;
    bool operator== (const Shape& o) const { return ! memcmp (this, &o, sizeof (Shape)); }
};
struct JobF    // numbers only: a block of floats, gathered lane by lane
{
    float inc[4], dinc[4], sh[4], dsh[4], tn[4], dtn[4], fm[4], mg[4], dmg[4], fx[4][4], dfx[4][4], g0[6][4], dg[6][4], fg[2], dfg[2], res[2], mor[2], fdrv[2], cmp[2], rt, bA, bB, ffa, al, ar, dal, dar, ad, adg, adc, na, nc;
};
struct Job { Shape s; int slot = 0; bool first = false; int init = -1; JobF f; int mip[4] {}; const UTab* mine[4] {}; float hz[2] {}; int fs = 96000; };
struct Init { float p[4], p2[4], sw[4][6]; u32 seed; };
struct alignas (32) AState   // what a voice remembers between blocks, audio side only
{
    struct F { float p[4], p2[4], sw[4][6], out[4], opv[4], pend[4], pq[4], fbm[4][2], nz, z[2][2][4]; } f; u32 seed = 1;
};
struct VBuf { float l[BLK_ * 2], r[BLK_ * 2]; };
#if defined (PURR_X86)
inline bool hasAvx2() { static const bool ok = [] { unsigned a = 0, b = 0, c = 0, d = 0; if (! __get_cpuid (1, &a, &b, &c, &d) || ! (c >> 27 & 1) || ! (c >> 28 & 1) || ! (c >> 12 & 1)) return false; unsigned lo = 0, hi = 0; __asm__ __volatile__ ("xgetbv" : "=a" (lo), "=d" (hi) : "c" (0)); if ((lo & 6) != 6) return false; return __get_cpuid_count (7, 0, &a, &b, &c, &d) && (b >> 5 & 1); }(); return ok; }
#else
inline bool hasAvx2() { return false; }
#endif
}
#define KNS k4
#define KW 4
#include "kern.inc"
#undef KNS
#undef KW
#if defined (PURR_X86)
 #if defined (__clang__)
  #pragma clang attribute push (__attribute__ ((target ("avx2,fma"))), apply_to = function)
 #else
  #pragma GCC push_options
  #pragma GCC target ("avx2,fma")
 #endif
 #define KNS k8
 #define KW 8
 #include "kern.inc"
 #undef KNS
 #undef KW
 #if defined (__clang__)
  #pragma clang attribute pop
 #else
  #pragma GCC pop_options
 #endif
#endif
