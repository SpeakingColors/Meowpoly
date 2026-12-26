MeowPoly 0.8.1. Four layer poly synth, VST3, CLAP, Audio Unit and standalone, 156 sounds, 86 filter models, FM matrix, your own waves, 8 band dynamic EQ and a rack with 61 effects.

**New in 0.8.1:** on Linux there is now one file to double click, `linux/MeowPoly-Setup`. It installs the plugin, the app and the manual, also for DAWs from Flathub, without a password. No sound changes.

New in 0.8.0
- Text size in SETTINGS: normal, large or huge. Large is the new normal, and the knobs under the effect pictures have bigger labels in every size
- Filter effect and layer filters: LP and HP now also come with 36, 60, 72, 84 and 96 dB per octave, HP with 48 too. The list is sorted by slope
- Master rack: drag a slot up or down to move it. What the MOD page moves goes along
- Right click a slot, or click an empty one in the picture area: pick any effect, then one of its presets. Works on the layer inserts too
- OTT Squeeze: every band has its own top and bottom edge, and its own press and lift strength. Drag them in the new picture. The old sound is the starting point
- MultiPaw Comp Limiter: attack, release and on/off per band, and the Trance Master 2 preset
- Mid and Side amount go past 100%: from there on they make the middle or the sides louder, up to +12 dB, and leave the other one alone
- Fat Cat shows what Stereo Turbo does: how wide the sound gets, how much later the right side comes, and if it holds up in mono
- Automation of filter types, and of Mid and Side amount, has to be drawn again. Saved projects and sounds are not affected

New in 0.7.0
- Much lighter. Voices are worked out side by side, so the average sound needs about half the processor time of before, and a voice of a very big sound about a quarter. The sound itself is unchanged, checked against recordings of the version before
- Up to 256 voices instead of 64 (Voices, in AMP AND VOICE). Big sounds that ran into the old limit no longer lose notes
- Big sounds can share the work between a few processor cores. Automatic, or pick ONE CORE in SETTINGS
- Effects and reverbs fall asleep when nothing reaches them
- SAVE FOR MULTI/POLY in SOUNDS: writes a sound as a .mpperf file for the KORG multi/poly plugin. It needs any file you exported from your own multi/poly as a frame, and lists what could not go along (our effects, FM matrix and wavetables stay here). New, not tried in multi/poly itself yet
- Automation of Voices has to be drawn again. Saved projects and sounds are not affected

New in 0.6.0 (was not released on its own)
- Every effect has a live picture. Drag the dots, splits and bands right inside it, the knobs sit under it. Grey is the sound before the effect, colour is after. BIG opens a layer effect in the whole window
- MASTER FILTER on the FX page: low pass, high pass, band pass, notch and formant, with slopes of 6, 12, 18, 24, 36, 48, 60, 72, 84 and 96 dB per octave. The high and low pass bands of the master EQ have the same slopes
- Opens KORG multi/poly sounds (.mpperf): SOUNDS, OPEN MULTI/POLY FILE, or drop the file on the window. Rebuilt with MeowPoly's own oscillators, filters and effects, with a list of what is different. Close, not identical
- Search (the magnifying glass): finds sounds and controls. Click a control and MeowPoly goes to it and lights it up
- The oscillator pictures show what you hear: sync, FM from the other oscillators, the LFO, and all seven saws of a supersaw
- The LFO dot runs along the wave. An envelope with no attack goes straight up at the left wall
- The window can be drawn by the graphics card. Automatic, or pick it in SETTINGS
- Voices (the most notes at once) moved to AMP AND VOICE. Undo and redo are arrows. The supersaw button is a small icon
- Unison Detune now goes to 200 cents. Automation of it, and of the effect list in a slot, has to be drawn again. Saved projects and sounds are not affected

New in 0.5.0 (was not released on its own)
- KEY AND CHORD on the PLAY page: 17 scales that keep every note in key, 17 chord types on one key, chords that follow the scale, LEARN for your own chord, inversion and strum
- MOTION: up to 64 steps per lane, and a Loop knob so a lane can play an opening once and then repeat a part. The moving light now shows the right step for every direction
- 8 new sounds that use chords and long sequences
- Pitch bend, mod wheel, pressure and slide glide instead of stepping. Notes that make room for new ones fade out softer
- Fixed: notes could get stuck when switching between Poly, Mono and Legato while holding a key, or when using the arp with Mono
- Turning the arp on while keys are held now starts it
- Automation of the Target of a MOD slot has to be drawn again. Saved projects and sounds are not affected

New in 0.4.0
- macOS version (VST3, CLAP, Audio Unit, standalone): it builds, nobody has tried it on a Mac yet. The installer is added to this zip as soon as GitHub has a Mac machine free. No macos folder in your zip means it is not there yet
- MOD page: envelopes, LFOs, macros and all other sources can now move the knobs of inserts and rack effects, the master EQ, the band saturator, the reverb and the master volume. Right click a knob to add a source
- Fixed: faint ticks when a master EQ band or a band saturator knob moved
- Automation of the Target of a MOD slot drawn in 0.3.0 has to be drawn again, because the list is longer. Saved projects and sounds are not affected

New in 0.3.0
- Presets for every effect, more than 400, plus whole layer chains and whole master chains. Save, save over, rename and delete your own
- MOD page: 48 slots per layer instead of 12, with scrolling
- CLAP plugin next to the VST3, same window. The Linux package now has the standalone app too
- Sounds and motion steps can be automated. MIDI program changes work: bank 0 and 1 are factory sounds, bank 2 and 3 your own
- Fixed: Voice Mode and the FM feedback of oscillator 1 had the same internal number, so a DAW could automate only one of them. Automation of these two from 0.2.0 has to be drawn again
- Fixed: matrix slots keep their place after a project is reloaded
- MPE: per note bend, press and slide. Auto notices the controller; bend range, press and slide amounts are in SETTINGS. In Ableton Live turn on Enable MPE Mode in the menu of the plugin title bar
- 29 new sounds, among them five with all 16 oscillators, two keyboard splits and three for the physics pad
- Automation lists show the real names of effect knobs
- Effect knobs, layer volume and pan can be moved from the MOD page, by macros too
- New 16-bit name and our own display font
- Changing effect chains no longer stops the notes you hold

One zip: Windows installer, Linux packages, PDF manual and `INSTALL.txt`. Everything works offline.

The installers are not signed, so Windows and macOS show a warning about an unknown developer. `INSTALL.txt` says what to click. Used in Ableton Live on Windows; not every DAW has been tried yet.
