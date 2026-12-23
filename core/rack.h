// Effect rack: hosts the Studio 87 effect modules. Modules are made on the window thread and handed to the audio thread, so nothing is allocated while audio runs.
#pragma once
#include "params.h"
#include "rack/FxFactory.h"
namespace purr
{
struct RSlot
{
    struct Box { std::unique_ptr<whisker::FxInst> i; int ty = 0; }; std::atomic<Box*> pend { nullptr }, trash { nullptr }; Box* cur = nullptr; int made = 0; whisker::FxNode node; float sm[RPN] {}, val[RPN] {}, fade = 0, gr = 0, pin = 0, pout = 0; bool ini = true; int quiet = 0;
    ~RSlot() { delete pend.load(); delete trash.load(); delete cur; }
    // window thread: makes the module for a type (0 is empty)
    void want (int ty, whisker::FxEnv* env) { delete trash.exchange (nullptr); if (ty == made) return; made = ty; auto* b = new Box; b->ty = ty; if (ty) { b->i = whisker::makeFxInst (modType (ty), env); if (b->i) b->i->prepare (env->sr); } delete pend.exchange (b); }
    // audio thread. p: type, on, then the module values 0..1
    void run (const float* p, float* L, float* R, int n, bool wet = false)
    {
        if (fade <= 0 || ! cur || ! cur->i) if (! trash.load()) if (Box* b = pend.exchange (nullptr)) { trash = cur; cur = b; ini = true; fade = 0; quiet = 0; }
        const int ty = rnd (p[R_TYPE]); const bool on = p[R_ON] > .5f && cur && cur->i && cur->ty == ty && ! pend.load (std::memory_order_relaxed); if (! cur || ! cur->i || (! on && fade <= 0)) { gr = 0; pin = pout = 0; if (! wet) { for (int i = 0; i < n; ++i) pin = mx (pin, mx (fab (L[i]), fab (R[i]))); pout = pin; } if (wet) for (int i = 0; i < n; ++i) L[i] = R[i] = 0; return; }
        const whisker::FxSpec& sp = whisker::kFx[modType (cur->ty)]; if (on) { const float a = 1 - ex (-(float) n / 480); for (int i = 0; i < sp.np; ++i) { const float t = p[R_P + i]; const auto k = sp.ps[i].kind; if (ini || k == whisker::PK::List || k == whisker::PK::Int || fab (t - sm[i]) < 1e-5f) { if (ini || sm[i] != t) { sm[i] = t; val[i] = (float) whisker::fxV (sp.ps[i], t); } } else { sm[i] += a * (t - sm[i]); val[i] = (float) whisker::fxV (sp.ps[i], sm[i]); } } ini = false; }
        float in = 0; for (int i = 0; i < n; ++i) in = mx (in, mx (fab (L[i]), fab (R[i]))); pin = in; pout = 0; if (in < 1e-6f && quiet > 24000) { if (wet) for (int i = 0; i < n; ++i) L[i] = R[i] = 0; return; }
        float dl[32], dr[32], ol[32], orr[32]; memcpy (dl, L, sizeof (float) * (usize) n); memcpy (dr, R, sizeof (float) * (usize) n); memcpy (ol, L, sizeof (float) * (usize) n); memcpy (orr, R, sizeof (float) * (usize) n); whisker::FxInst& q = *cur->i; whisker::FxPar P { val }; q.proc (L, R, n, P, node, 0);
        if (sp.mixIdx >= 0 && ! wet)
        {
            const float mix = val[sp.mixIdx], pm = q.pm < 0 ? mix : (float) q.pm, wv = val[sp.mixIdx + 1], sv = val[sp.mixIdx + 2], wm = mn (wv, 1), ws = mn (sv, 1), bm = wv > 1 ? db2g ((wv - 1) * 12) : 1.f, bs = sv > 1 ? db2g ((sv - 1) * 12) : 1.f; q.pm = mix;   // past the middle: louder
            if (mix < .999f || pm < .999f || wm < .999f || ws < .999f) { q.alignDry (dl, dr, n); for (int i = 0; i < n; ++i) { const float a = pm + (mix - pm) * (float) (i + 1) / (float) n, m0 = (dl[i] + dr[i]) * .5f, s0 = (dl[i] - dr[i]) * .5f, m = m0 + ((L[i] + R[i]) * .5f - m0) * a * wm, s = s0 + ((L[i] - R[i]) * .5f - s0) * a * ws; L[i] = m + s; R[i] = m - s; } } if (bm > 1 || bs > 1) for (int i = 0; i < n; ++i) { const float m = (L[i] + R[i]) * .5f * bm, s = (L[i] - R[i]) * .5f * bs; L[i] = m + s; R[i] = m - s; }
        }
        gr = q.hasGr ? (float) q.gr : 0; bool bad = false; float out = 0; for (int i = 0; i < n; ++i) { if (! (L[i] > -16 && L[i] < 16) || ! (R[i] > -16 && R[i] < 16)) bad = true; out = mx (out, mx (fab (L[i]), fab (R[i]))); } if (bad) { q.reset(); for (int i = 0; i < n; ++i) { L[i] = ol[i]; R[i] = orr[i]; } }
        pout = out; if (in < 1e-6f && out < 1e-6f) quiet += n; else quiet = 0;
        if (fade < 1 || ! on) for (int i = 0; i < n; ++i) { fade = cl (fade + (on ? 1.f : -1.f) / 480, 0, 1); L[i] = wet ? L[i] * fade : lerp (ol[i], L[i], fade); R[i] = wet ? R[i] * fade : lerp (orr[i], R[i], fade); }
    }
};
}
