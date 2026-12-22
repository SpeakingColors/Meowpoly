# Purrlyphony
Four layer poly synth by Studio 87. VST3 and standalone. AGPL-3.0-or-later.

![Purrlyphony](docs/screenshot.png)

An original instrument: its own engine, wavetables (computed from formulas), window and 102 sounds.

- Per layer: 4 oscillators (Classic, Table, Shaper), noise, ring, sync, FM, 2 filters with 16 models, 4 envelopes, 5 LFOs, 12 mod slots, 4 processors, 6 motion lanes, 3 effects
- Layer Rotate, arp, physics pad, 8 macros, shared reverb, EQ, limiter
- `core/` is the engine and the window in plain C++. The plugin (`src/`) and the web page (`wasm/`, `web/`) both run it, so they always match.

Build: `cmake -S . -B build && cmake --build build`. Page: `tools/build_wasm.sh && python3 tools/build_web.py`. Checks: `tests/`.
