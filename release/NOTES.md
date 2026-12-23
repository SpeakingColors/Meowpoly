MeowPoly, test build 0.5.0. Four layer poly synth, VST3, CLAP, Audio Unit and standalone, 156 sounds, 75 filter models, FM matrix, your own waves, 8 band dynamic EQ and a rack with 60 effects.

New in 0.5.0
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

The installers are not signed, so Windows and macOS show a warning about an unknown developer. `INSTALL.txt` says what to click. Tested by machine, not yet in real DAWs on every system.
