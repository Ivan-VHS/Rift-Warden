# RIFT WARDEN — The Last Duel at the Rift

A fixed-arena 3D boss duel built as an independent game project. The game uses **HopeYouRise** for reusable engine/runtime primitives and **Reaper** for versioned gameplay-policy validation.

> Stand Your Ground. Master the Timing. Break the Warden.

## Project status

This repository consolidates the current Rift Warden implementation from the DAK workstream into its own project.

The current engineering slice contains:
- a deterministic 120 Hz fixed-duel C17 combat core;
- fixed player and boss root anchors, with body-only dodges;
- a bounded three-frame action queue;
- Strike startup, combo, Perfect Parry, Perfect Shift and Counter timing;
- three boss phases and multi-hit attack sequences;
- a presentation-only visual cue bridge for phase materials, attack telegraphs and camera impulses;
- an editable 18 × 18 metre low-poly arena OBJ/MTL blockout with 163 named modular pieces;
- versioned arena, boss attack, combat, input and visual profiles;
- unit tests and an optional HopeYouRise input adapter;
- Reaper policy and assertion fixtures.

This is a growing engineering vertical slice, not a claim that the full 3D production game is finished. Actual arena mesh assembly, a complete rendered host, production character models and animation rigs, cinematic presentation, audio integration, accessibility/UI and release packaging remain separate gates.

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

## Visual direction and 3D production

- `docs/ART_DIRECTION_AND_3D_CONCEPTS.md` translates the current concept sheets into a practical modular arena kit, a single reusable Warden model, three material-driven phases and clear melee telegraphs.
- `data/visual-profile.v1.json` records palette, camera, module counts, material limits, attack cues and effect budgets.
- `include/rift_warden/visual_cues.h` exposes a presentation-only frame derived from authoritative combat state. It never changes damage, health, phases or root positions.

The target is cinematic scale through framing, lighting, fog and staging—not expensive geometry or simulation. The actual 3D render host remains a production gate.

## Build and test

Requirements: CMake 3.20+, a C17 compiler, Git, and (for the HopeYouRise integration build) network access to fetch the pinned engine revision.

Build the standalone deterministic core:

~~~sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=OFF -DBUILD_TESTING=ON
cmake --build build/core --parallel
ctest --test-dir build/core --output-on-failure
~~~

Build with HopeYouRise and its input adapter:

~~~sh
cmake -S . -B build/hyr -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

## Repository layout

- `include/rift_warden/` — public game, visual cue and HopeYouRise adapter headers.
- `src/` — deterministic combat, presentation cues and input bridge.
- `assets/3d/` — editable low-poly OBJ/MTL arena, player and Warden blockouts.
- `tests/` — headless combat, presentation and engine-adapter tests.
- `data/` — versioned combat, attack, arena, input and visual profiles.
- `integrations/reaper/` — policy source and assertion fixtures.
- `docs/` — visual production bible, engine boundaries and development status.
- `tools/` — dependency-free OBJ/MTL asset validator.
- `.github/workflows/` — CI build/test gates.

## Design pillars

1. Readable telegraphs always precede attack resolution.
2. Only the game combat authority can change health, phase or damage state.
3. Camera, animation, sound and VFX consume confirmed events; they do not mutate combat state.
4. Perfect defense must create a fair, reachable counter opportunity.
5. Simulation determinism is independent of rendering frame rate.
