# HANDOFF - KORNKREIS

A granular effect with a panel of its own, made like the instruments (FLUEGELSCHLAG): everything modelled and rendered. Asked for under the GRAIN PIANO
video: a simple granulator that fits behind the synths. The processor and tools (`fx/`) are the D4WN COLLECTION's, see KLEBSTOFF's HANDOFF.md.

## State
- 1.0: approved and released on 24.12.2026. Checked against GRAIN PIANO's own tests (`tools/snapshot.cpp` likeThePiano, `tests/plugin_tests.cpp`) and by
  the independent final check; what it found is fixed.
- Engine: 7.5 s of memory, 64 grains, 8-tap sinc, a second memory without highs for the octave up; levels even out over DENSITY / SIZE / SCATTER.
  ABDUCT: the write head fades out, runs on silent for 1.5 s (no grain may read across the edge), then stands; grains look for places that sound.
- Display (`ui/Display.cpp`): `m[3]` counts the grains, `m[8 ..]` holds the last 24 (pan, octave, age, length). Night, beam, field glow, farm window and
  the beam's air are separate pictures, added as light; the ship and the cow (56 positions) are put down on top. No sound for 3 s: the UFO leaves, nothing is drawn.
- Panel (`ui/FxEditor.cpp`): `panel_*.jpg` is the front without its own light, `light_*.jpg` only what its lamps and guides throw on it.
- `tools/snapshot.cpp` has two extras here: FX_SECONDS=7 FX_SET=6,1 FxShot out.png 1 1 1 (the scene after 7 s, ABDUCT from the third on).

## Open
- Not tried by hand in a real DAW or on the Mac.
- `fx/` is ahead of KLEBSTOFF's master by two fixes the other twenty effects need too: `Engine::tail()` (they report 0 s; matters for any that ring on) and
  the held MIDI keys as a fixed list (`Keys` in FxProcessor.h: juce::Array gives memory back in the audio thread). The gesture of a wheel's move that was
  still open when PRO was pressed (`~FxKnob`) and a state loaded with another PRO setting (`built`) are in `ui/` here, in `fx/FxEditor` there.
- D4WN's insert list. The oak on the right is a little blocky close up.
