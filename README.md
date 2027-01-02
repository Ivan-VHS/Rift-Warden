# RIFT WARDEN — The Last Duel at the Rift

A fixed-arena 3D boss duel built as an independent game project. The game uses **HopeYouRise** for reusable engine/runtime primitives and **Reaper** for versioned gameplay-policy validation.

> Stand Your Ground. Master the Timing. Break the Warden.

## Project status

This repository consolidates the current Rift Warden implementation from the DAK workstream into its own project.

The initial committed slice contains:
- a deterministic 120 Hz fixed-duel C17 combat core;
- fixed player and boss root anchors, with body-only dodges;
- a bounded three-frame action queue;
- Strike startup, combo, Perfect Parry, Perfect Shift and Counter timing;
- three boss phases and multi-hit attack sequences;
- arena, boss attack, combat and input profiles;
- unit tests and optional HopeYouRise input and presentation adapters;
- deterministic presentation snapshots, phase palettes, shape-coded attack telegraphs and reduced-motion/high-contrast options;
- HopeYouRise health-bar/glyph overlay, a shaded 3D rift rim, plus bounded camera-shake and particle cues;
- Reaper policy and assertion fixtures for presentation budgets and combat-authority separation.

This is an early engineering slice, not a claim that the full 3D production game is finished. The presentation slice now maps confirmed duel state into a read-only render frame and uses HopeYouRise for a combat HUD/telegraph overlay, a shaded projected rift rim, camera response and bounded particles. A complete DAK desktop host, production character/environment models, animation rigs, cinematic presentation, full accessibility/UI and release packaging remain separate gates.

## Architecture and ownership

- **Rift Warden** owns game rules: combat state, damage, boss attacks/phases, hit confirmation, balance, arena and presentation content.
- **HopeYouRise** supplies reusable deterministic runtime, input, animation/event, camera, particle, CPU reference rendering and 3D geometry/rasterization primitives. It does not own Rift Warden-specific gameplay.
- **Reaper** owns policy validation, command-admission contracts and presentation-profile conformance. It does not apply damage or authoritatively resolve combat.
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

- `include/rift_warden/` — public combat, presentation and HopeYouRise adapter headers.
- `src/` — deterministic combat, input bridge and read-only presentation mapping.
- `src/hyr_presentation_adapter.c` — HopeYouRise overlay, camera and particle integration.
- `docs/PRESENTATION_PIPELINE_V1.md` — graphics architecture, visual language and verification boundaries.
- `tests/` — headless combat and engine-adapter tests.
- `data/` — versioned combat, attack, arena and input profiles.
- `integrations/reaper/` — policy source and assertion fixtures.
- `docs/` — engine boundaries, status and cross-repository integration notes.
- `.github/workflows/` — CI build/test gates.

## Design pillars

1. Readable telegraphs always precede attack resolution.
2. Only the game combat authority can change health, phase or damage state.
3. Camera, animation and VFX consume confirmed events; they do not mutate combat state or confirm hit contact.
4. Attack-shape telegraphs must be geometrically distinct and readable before resolution.
5. Perfect defense must create a fair, reachable counter opportunity.
6. Reduced-motion and high-contrast presentation paths remain available.
7. Simulation determinism is independent of rendering frame rate.
