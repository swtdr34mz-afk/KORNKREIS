# HANDOFF - KORNKREIS

A granular effect in the look of the D4WN COLLECTION (its fifth light: alien green). Asked for under the GRAIN PIANO video: a simple granulator that
fits behind the synths. Shared code (`fx/`) and tools: KLEBSTOFF's HANDOFF.md; only `plugin/` and `tests/plugin_tests.cpp` are its own.

## State
- v1 is in the first PR (labels hold + test: Windows build to listen to). When it is approved: take `test` off first (full build), then `hold`;
  the release 1.0 follows by itself.
- Engine: 7.5 s of memory, 64 grains, 8-tap sinc, a second memory without highs for the octave up; levels even out over DENSITY / SIZE / SCATTER.
  ABDUCT: the write head fades out, runs on silent for 1.5 s (no grain may read across the edge), then stands; grains look for places that sound.
- Display: `m[3]` counts the grains, `m[8 ..]` holds the last 24 (pan, octave, age, length). No sound for 3 s: the UFO leaves, nothing is drawn.
- `tools/snapshot.cpp` has two extras here: FX_SECONDS=7 FX_SET=6,1 FxShot out.png 1 1 1 (the scene after 7 s, ABDUCT from the third on).

## Open
- Not tried in a real DAW, on Windows or on the Mac by hand; measured with test signals.
- With the release: homepage card, manual (`tools/manuals/collection.py`), P0RT4L entry, D4WN's insert list, Discord post.
- The independent final check (plugin-pruefer) before `hold` comes off.
