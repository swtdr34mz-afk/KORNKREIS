# HANDOFF - KORNKREIS

A granular effect with a panel of its own, made like the instruments (FLUEGELSCHLAG): everything modelled and rendered. Asked for under the GRAIN PIANO
video: a simple granulator that fits behind the synths. The processor and tools (`fx/`) are the D4WN COLLECTION's, see KLEBSTOFF's HANDOFF.md.

## State
- v1 is in the first PR (labels hold + test: Windows build to listen to). When it is approved: take `test` off first (full build), then `hold`;
  the release 1.0 follows by itself.
- Engine: 7.5 s of memory, 64 grains, 8-tap sinc, a second memory without highs for the octave up; levels even out over DENSITY / SIZE / SCATTER.
  ABDUCT: the write head fades out, runs on silent for 1.5 s (no grain may read across the edge), then stands; grains look for places that sound.
- Display (`ui/Display.cpp`): `m[3]` counts the grains, `m[8 ..]` holds the last 24 (pan, octave, age, length). Night, beam, field glow, farm window and
  the beam's air are separate pictures, added as light; the ship and the cow (56 positions) are put down on top. No sound for 3 s: the UFO leaves, nothing is drawn.
- Panel (`ui/FxEditor.cpp`): `panel_*.jpg` is the front without its own light, `light_*.jpg` only what its lamps and guides throw on it.
- `tools/snapshot.cpp` has two extras here: FX_SECONDS=7 FX_SET=6,1 FxShot out.png 1 1 1 (the scene after 7 s, ABDUCT from the third on).

## Open
- Not tried in a real DAW, on Windows or on the Mac by hand; measured with test signals.
- With the release: homepage card, manual (`tools/manuals/collection.py`), P0RT4L entry, D4WN's insert list, Discord post.
- The independent final check (plugin-pruefer) before `hold` comes off.
