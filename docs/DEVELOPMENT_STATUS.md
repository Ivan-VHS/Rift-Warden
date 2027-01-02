# Development status — 2027-01-02

## Imported implementation

- Deterministic 120 Hz fixed-duel C17 core and bounded input queue.
- Three boss phases, telegraph/active/recovery state, sequenced attacks, adaptive timing and rage.
- Strike startup and combo chain; perfect/normal parry distinction; Slip/Pivot/Rift Shift; Counter window.
- Root-lock validation and body-pose motion channels.
- Headless combat and HopeYouRise input adapter test sources.
- Versioned arena, boss attacks, combat and input JSON profiles.
- Reaper policy and assertion fixtures.
- HopeYouRise integration boundary and pinned dependency configuration (feature revision `f4b1ca45e4d7d1057e63437b3cbe17b227c45b84170961dc0cd9e12ecab11827`, proposed in [HopeYouRise PR #57](https://github.com/Ivan-VHS/HopeYouRise/pull/57)).

## 3D presentation workstream

- Added an optional `src/presentation.c` renderer, compiled only when the pinned HopeYouRise target exists.
- Scene: tiled stone arena, brass floor inlays, iron pillars, procedural low-poly player/Warden silhouettes, weapon geometry, phase-specific PBR materials, attack telegraph rings, hit sparks and health HUD.
- Rendering: HopeYouRise 3D clip/raster/depth path, GGX direct lighting, ACES tone mapping and the new 3×3 reversed-Z PCF filtering primitive. Character contact shadows are currently a bounded procedural approximation, not production cascaded shadows.
- The render entry point accepts `const RwState *` and is read-only. A regression fixture checks deterministic framebuffer output and verifies that the canonical combat-state hash does not change.
- Reaper now validates offline render profiles, materials, indexed-mesh and four-bone skinning descriptors, pass order and backend capabilities; an unverified Vulkan/DX12 description cannot be selected for execution. See [Reaper PR #1540](https://github.com/Ivan-VHS/Reaper/pull/1540).

## Validation state

GitHub Actions run `53322051822` passed on the current PR head: standalone C17 build, fixed-duel regression suite, game-data JSON validation, HopeYouRise integration build, and all three Rift Warden CTest targets (fixed duel, input adapter and 3D presentation). The earlier dependency pin was refreshed to the HopeYouRise graphics PR head before this passing run. A separate Windows desktop/frame-capture run passed on an earlier renderer revision; it has not yet been repeated on the current PR head. No local CMake/CTest result is claimed. The standalone combat-only configuration remains separately buildable without HopeYouRise.

## Existing validation notes

The repository contains CMake and CI gates. The original DAK and Reaper GitHub Actions runs were observed queued at the time of transfer. A queued workflow is not a passing build. No local CMake compilation or CTest execution is claimed by this transfer.

## Upstream trace

- DAK source workstream: `Ivan-VHS/DAK`, branch `feat/rift-warden-workstream`.
- DAK draft PR at transfer time: `https://github.com/Ivan-VHS/DAK/pull/1308`.
- Reaper policy workstream: `Ivan-VHS/Reaper`, branch `feat/rift-warden-workstream`.
- HopeYouRise consumer boundary: `Ivan-VHS/HopeYouRise`, branch `feat/rift-warden-workstream`.

This repository is the dedicated home for Rift Warden. The DAK PR remains an upstream integration record until the DAK host consumes this standalone project.
