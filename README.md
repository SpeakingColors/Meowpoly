# MeowPoly

Free, open source four layer poly synth by Studio 87. VST3 and standalone for Windows, macOS and Linux.

![MeowPoly](docs/screenshot.png)

**Try it in the browser:** download `docs/mockup/index.html` and open it. It runs the real engine and the real window.

**Download:** see [Releases](https://github.com/SpeakingColors/MeowPoly/releases). One zip with installers, manual and install steps.

## What it does
- 4 layers. Each has 4 oscillators (Classic, Table, Shaper), noise, ring, sync and FM, 2 filters with 16 models, 4 looping envelopes, 5 LFOs, 12 mod slots, 4 processors, 6 motion lanes and 3 effects
- Layer Rotate: every key plays the next layer
- Physics pad: throw a ball, it moves the sound
- Arp, 8 macros, shared reverb, EQ and limiter, undo, random sounds
- 102 factory sounds: hard dance leads, basses, plucks, pads, keys, screeches

[Manual (PDF)](docs/MeowPoly-manual.pdf)

## How it is built
`core/` holds the engine and the window in plain C++. The plugin (`src/`, JUCE) and the web page (`wasm/`, `web/`) run the same code, so they always match.

`cmake -S . -B build && cmake --build build`. Page: `tools/build_wasm.sh && python3 tools/build_web.py`. Checks: `tests/`. On Windows add `-T ClangCL`.

## Status
Test build. Checked by machine (pluginval, aliasing, levels, save and reload), not yet by ear or in every DAW.

## Licence
Code: AGPL-3.0-or-later. Fonts: OFL. The cat head logo is Studio 87 artwork and is not part of the code licence, see [LOGO.txt](LOGO.txt). An original instrument, not affiliated with any synth maker.

Support: [ko-fi.com/studio87](https://ko-fi.com/studio87)
