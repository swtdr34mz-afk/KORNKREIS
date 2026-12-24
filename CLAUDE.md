# Notes for working on KORNKREIS

- Start with HANDOFF.md. List the open PRs first; if one covers the topic, build on its branch.
- Notes only under `## Unreleased` in CHANGES.md, never touch VERSION. Open the PR and stop: `automerge` does the rest.
  `hold` keeps a PR from merging, `test` builds Windows only (a version to listen to).
- `fx/` is the shared part of the D4WN COLLECTION (processor, tools, helpers); its master is KLEBSTOFF's. The panel is NOT shared here:
  `ui/` is KORNKREIS's own (FxEditor, FxLayout, Display), so the collection's stamp must not bring back `fx/FxEditor.*`, `FxLayout.h`, `FxCanvas.h`.
  Here `fx/` is ahead of the master by `Engine::tail()` (FxCore.h, FxProcessor.h: how long it rings on, infinite with ABDUCT)
  and the fixed list of held keys (`Keys`): keep them.
  This plugin's own too: `plugin/Plugin.cpp` (parameters, presets, DSP), `plugin/Texts.h`, `tests/plugin_tests.cpp`.
- Every picture in `res/` is a render: `tools/design/all.sh OUT` (Blender as a Python package, about an hour), then `tools/design/assets.py OUT res`.
  The places of wells and lamps in `tools/design/front.py`, `assets.py` and `ui/FxLayout.h` must agree; the camera and the pattern in `scene.py` and `ui/Display.cpp` too.
- Tests: `cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`.
  The panel: `cmake -B build -DFX_SNAPSHOT=ON`, target `FxShot`, `xvfb-run FxShot out.png [scale] [program] [pro 0/1]`.
- Never change parameter ids or ranges after a release. No personal names in public texts.
