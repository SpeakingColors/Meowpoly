# MeowPoly

Free, open source four layer poly synth by Studio 87. VST3, CLAP and standalone for Windows, macOS and Linux, plus an Audio Unit on macOS.

![MeowPoly](docs/screenshot.png)

**Try it in the browser:** download `docs/mockup/index.html` and open it. It runs the real engine and the real window.

**Download:** see [Releases](https://github.com/SpeakingColors/Meowpoly/releases). One zip with installers, manual and install steps.

## What it does
- 4 layers. Each has 4 oscillators (analog waves with a 7 saw supersaw, wavetables, shaper, 4 operator FM, your own waves), noise, ring, sync, a full FM matrix with ratios, 2 filters with 86 models, 4 looping envelopes, 5 LFOs, scales, chords and strum, motion lanes of up to 64 steps, 48 mod slots that reach the inserts, rack, master EQ and band saturator too, 4 processors, 6 motion lanes, 3 effects and 2 free inserts
- Your own waves: up to 15,000 WAV files in the library, single cycles or wavetables
- Master section: 8 band EQ with dynamics and saturation per band, spectrum and scope, a 4 band saturator, and a rack with 8 slots and 61 effects, a filter with slopes up to 96 dB (opto, OTT, multiband compressor and limiter, multiband widener, tubes, tape, Lexicat and shimmer reverbs, delays, chorus and more)
- 400+ effect presets: for every single effect, and for whole layer and master chains. Save, rename and delete your own
- MPE: bend, press and slide each note on its own, with automatic detection
- Every knob, switch, list and motion step can be automated by the DAW, and so can the sound itself (also by MIDI program change)
- Layer Rotate: every key plays the next layer
- Physics pad: throw a ball, it moves the sound
- Arp, 8 macros, 28 shared reverbs, limiter, undo, search for sounds and controls, random sounds
- Opens KORG multi/poly sound files (.mpperf) and rebuilds them with its own parts, and can write sounds as such files again
- Up to 256 voices, light on the processor, big sounds can use several cores
- Every effect has a live picture you can drag in
- 156 factory sounds: hard dance leads, basses, plucks, pads, keys, screeches

[Manual (PDF)](docs/MeowPoly-manual.pdf)

## How it is built
`core/` holds the engine and the window in plain C++. The plugin (`src/`, JUCE) and the web page (`wasm/`, `web/`) run the same code, so they always match.

`cmake -S . -B build && cmake --build build`. Page (needs Emscripten): `tools/build_wasm.sh && python3 tools/build_web.py`. Checks: `tests/`. On Windows add `-T ClangCL`.

## Status
Used in Ableton Live on Windows, and checked by machine on every build (aliasing, levels, save and reload, every effect). Not every DAW has been tried yet, and the macOS version has not been tried on a real Mac.

## Licence
Code: AGPL-3.0-or-later. Fonts: OFL. CLAP support: [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions), MIT. The cat head logo is Studio 87 artwork and is not part of the code licence, see [LOGO.txt](LOGO.txt). An original instrument, not affiliated with any synth maker.

Support: [ko-fi.com/studio87](https://ko-fi.com/studio87)
