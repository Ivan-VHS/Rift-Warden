# RIFT WARDEN — The Last Duel at the Rift

A medieval fantasy arena boss-fight game centered on close-quarters cold-weapon combat. The project uses **HopeYouRise** for reusable engine/runtime primitives and **Reaper** for versioned gameplay-policy validation.

> Stand Your Ground. Master the Timing. Break the Warden.

## Project status

The repository contains a deterministic combat slice, bounded OBJ/MTL loading and a first low-poly rendering path. This is not yet a finished shipping game.

Current implementation:
- deterministic 120 Hz fixed-duel C17 combat core;
- fixed player and boss root anchors, with body-only dodges;
- bounded three-frame action queue;
- Strike startup, combo, Perfect Parry, Perfect Shift and Counter timing;
- three boss phases and multi-hit attack sequences;
- arena, boss attack, combat and input profiles;
- HopeYouRise input adapter and headless tests;
- Reaper policy and assertion fixtures;
- low-poly OBJ models for the Warden, champion and Court of Verdict arena;
- bounded in-memory OBJ/MTL parser with fixed limits and real-asset tests;
- HopeYouRise 3D presentation adapter with reversed-Z camera, triangle clipping, flat material lighting and depth-buffer output;
- frost and ember arena presentation profiles and boss phase visuals;
- CI validation for combat, visual meshes, renderer, JSON and OBJ/MTL references.

Remaining production gates:
- DAK desktop host integration and a running 3D scene;
- scene composition, production character animation, camera direction and HUD;
- final audio integration, accessibility, packaging and release validation.

## Architecture and ownership

- **Rift Warden** owns game rules: combat state, damage, boss attacks/phases, hit confirmation, balance, arena and presentation content.
- **HopeYouRise** supplies reusable deterministic runtime, input, animation/event, 3D geometry and rasterization primitives. It does not own Rift Warden-specific gameplay.
- **Reaper** owns policy validation and command-admission contracts. It does not apply damage or authoritatively resolve combat.
- **DAK** is the intended native desktop host: application lifecycle, device input, render-surface presentation and packaging.
- **VentuSample** is the audio-production and game-audio runtime owner. Audio remains a separately versioned integration; no Suno-generated assets are included.

## Fixed-duel invariants

| Property | Canonical value |
| --- | --- |
| Player root | (0, 0, 0) m |
| Rift Warden root | (0, 0, -4.5) m |
| Simulation rate | 120 Hz |
| Input buffer | 3 ticks |
| Perfect Parry window | 140 ms |
| Normal Parry window | 220 ms |
| Perfect Shift window | 150 ms |
| Counter window | 450–650 ms after perfect defense |
| Root translation | Disabled |
| Dodge motion | Torso, shoulders, head and weight-shift pose channels |

WASD applies a bounded stance/spacing bias without moving either world-space root. The default mouse profile uses left-click for Strike and right-click for Parry; Shift activates contextual Slip/Pivot/Rift Shift. Space remains unassigned until the control-feel test establishes its role.

## Art direction and assets

The visual target is widescreen cinematic fantasy with Fable-like storybook silhouettes and dark, grotesquely ceremonial humor: snowbound fortress courts, judgement banners, blindfolds, wax seals, ruined halls, black iron, candles and ember-lit vaults. The implementation intentionally uses flat-shaded boxes, low-sided cylinders, pyramids and material variants instead of expensive simulation.

See [Visual Direction and Low-Poly Asset Slice](docs/ART_DIRECTION_AND_3D_ASSETS.md).

### First asset set

- `assets/models/warden_lowpoly.obj` — blindfolded judge boss with crown and execution maul.
- `assets/models/champion_lowpoly.obj` — melee champion with sword and shield.
- `assets/arenas/court_of_verdict_lowpoly.obj` — reusable circular arena kit.
- `data/arena-visuals.v1.json` — frost and ember variants sharing geometry.
- `data/boss-visuals.v1.json` — three visual states aligned to existing boss phases.
- `data/scene-presentation.v1.json` — actor root bindings, two camera shots and render defaults.

The C17 OBJ/MTL loader reads these assets into bounded buffers. The HopeYouRise renderer now consumes the mesh buffers and writes a depth-tested color surface; the DAK host still needs to create the window/render surface and drive the camera and scene lifecycle.

## Build and test

Requirements: CMake 3.20+, a C17 compiler, Git, and (for the HopeYouRise integration build) network access to fetch the pinned engine revision.

Build the standalone deterministic core:

~~~sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=OFF -DBUILD_TESTING=ON
cmake --build build/core --parallel
ctest --test-dir build/core --output-on-failure
~~~

Build with HopeYouRise and its input and visual adapters:

~~~sh
cmake -S . -B build/hyr -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

Validate the first 3D source assets:

~~~sh
python3 tools/validate_assets.py
~~~

## Repository layout

- `include/rift_warden/` — public game, visual mesh and HopeYouRise adapter headers.
- `src/` — deterministic combat implementation, OBJ/MTL loader, input bridge and raster adapter.
- `tests/` — headless combat, visual-mesh, renderer and engine-adapter tests.
- `data/` — versioned combat, attack, arena, input and visual profiles.
- `assets/` — low-poly OBJ source meshes and MTL material libraries.
- `integrations/reaper/` — policy source and assertion fixtures.
- `docs/` — engine boundaries, status and art direction.
- `tools/` — content and asset validation.
- `.github/workflows/` — CI build/test gates.

## Design pillars

1. Readable telegraphs always precede attack resolution.
2. Only the game combat authority can change health, phase or damage state.
3. Camera, animation, sound and VFX consume confirmed events; they do not mutate combat state.
4. Perfect defense must create a fair, reachable counter opportunity.
5. Simulation determinism is independent of rendering frame rate.
