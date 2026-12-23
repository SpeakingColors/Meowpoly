// Small host layer for the Studio 87 effect modules (they come from our Whiskerwave plugin). Parameters are plain numbers here:
// the rack in ../rack.h owns the values and calls the modules from the audio thread.
#pragma once
#include "Dsp.h"
#include "FxTable.h"
#include "Limiter.h"
#include <atomic>
#include <memory>
#include <string>
#include <vector>
namespace whisker {
constexpr int kBlock = 32;
inline const double kSyncDiv[13] = {0, 4, 2, 1, .5, .25, .125, 2.0 / 3, 1.0 / 3, 1.0 / 6, 1.5, .75, .375};
struct Rng { uint64_t s = 0x9E3779B97F4A7C15ull; double next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (double)(s >> 11) * (1.0 / 9007199254740992.0); } double bi() { return next() * 2 - 1; } };
inline thread_local Rng gRng;
struct Track { float l[kBlock] = {}, r[kBlock] = {}; };
struct Engine { double curPitch = 60; struct { Track tk[8]; } S; };   // what the voice modules need to know about the synth
inline double fxN(const FxParamSpec& s, double v) { return s.kind == PK::Exp ? std::log(std::max(v, (double)s.mn) / s.mn) / std::log((double)s.mx / s.mn) : (v - s.mn) / ((s.mx - s.mn) != 0 ? (s.mx - s.mn) : 1.0); }
inline double fxV(const FxParamSpec& s, double n) { n = clampd(n, 0, 1); if (s.kind == PK::Exp) return s.mn * std::pow((double)s.mx / s.mn, n); const double v = s.mn + n * (s.mx - s.mn); return (s.kind == PK::Int || s.kind == PK::List) ? std::round(v) : v; }
struct FxEnv { double sr = 48000, bpm = 120, beat = 0; Engine* eng = nullptr; };
struct FxNode; using NodeP = std::shared_ptr<const FxNode>;
struct FxPar { const float* p; double operator()(int i) const { return p[i]; } int ix(int i) const { return (int)std::lround(p[i]); } };
class FxHost;
struct FxInst {
  FxEnv* E = nullptr; FxHost* hostPtr = nullptr; double gr = 0; bool hasGr = false; double pm = -1; float vb[8] = {}; int nvb = 0;
  virtual ~FxInst() {}
  virtual void prepare(double) {}
  virtual void proc(float* L, float* R, int n, const FxPar& P, const FxNode& node, int depth) = 0;
  virtual void alignDry(float*, float*, int) {}
  virtual void reset() {}
};
struct FxState {
  std::atomic<float> pat[16], dec[16]; std::atomic<int> nb { 3 }; std::atomic<bool> so[4], ms[4]; std::atomic<float> bandMeter[4];
  FxState() { for (auto& x : pat) x = 1.f; for (auto& x : dec) x = 0.f; for (auto& x : so) x = false; for (auto& x : ms) x = false; for (auto& x : bandMeter) x = 0.f; }
};
struct FxNode { int type = 0; std::shared_ptr<FxState> st = std::make_shared<FxState>(); std::vector<NodeP> bands[4]; };
class FxHost { public: void runList(const std::vector<NodeP>&, float*, float*, int, int) {} };
} // namespace whisker
