# Development status — 2027-01-01

## Current implementation

- Deterministic 120 Hz fixed-duel C17 core and bounded input queue.
- Three boss phases, telegraph/active/recovery state, sequenced attacks, adaptive timing and rage.
- Strike startup and combo chain; perfect/normal parry distinction; Slip/Pivot/Rift Shift; Counter window.
- Root-lock validation and body-pose motion channels.
- Headless combat and HopeYouRise input adapter regression tests.
- Presentation-only `RwVisualFrame` mapping phase materials, attack telegraphs, camera impulses and victory/defeat focus without mutating combat state.
- Versioned arena, boss attack, combat, input and visual JSON profiles.
- Editable low-poly arena blockout in OBJ/MTL: 1,285 vertices, 1,062 polygon faces, 163 named pieces and 8 materials.
- Low-cost 3D art direction: one modular arena kit, three material/decal variants, one boss base model with three material phases.
- Reaper policy and assertion fixtures.
- HopeYouRise integration boundary and pinned dependency configuration.

## Visual vertical slice

The visual cue mapper is now part of `rift_warden_core` and has dedicated CTest coverage. It exposes presentation cues only; it does not render meshes or become a second combat authority. The first actual arena blockout is supplied as OBJ/MTL and validated by `tools/validate_scene_asset.py`; it uses simple primitives and keeps the player/Warden roots at the authoritative positions. The model is static and not rigged or animated yet. The art direction and asset budget are documented in `docs/ART_DIRECTION_AND_3D_CONCEPTS.md`, with machine-readable production constraints in `data/visual-profile.v1.json`.

## Remaining production gates

- Runtime loading/render-surface presentation of the OBJ blockout through HopeYouRise, plus collision/visibility QA.
- Production character meshes, shared rigs, animations and hit-react polish.
- Native host window/input loop, camera director, HUD, accessibility options and settings.
- Audio authoring/integration, localization, release packaging and performance validation.
- A complete playthrough and visual QA pass.

## Validation state

The visual cue source and its focused regression suite were compiled locally with strict C17 warnings using a small fixed-duel test harness. This validates the new mapper in isolation, not the complete repository build. The repository CI now includes the visual test target and visual-profile JSON validation; its result must be checked after the branch workflow runs.

## Upstream trace

- DAK source workstream: `Ivan-VHS/DAK`, branch `feat/rift-warden-workstream`.
- DAK draft PR at transfer time: `https://github.com/Ivan-VHS/DAK/pull/1308`.
- Reaper policy workstream: `Ivan-VHS/Reaper`, branch `feat/rift-warden-workstream`.
- HopeYouRise consumer boundary: `Ivan-VHS/HopeYouRise`, branch `feat/rift-warden-workstream`.

This repository is the dedicated home for Rift Warden. The DAK PR remains an upstream integration record until the DAK host consumes this standalone project.
