# RIFT WARDEN — The Last Duel at the Rift

A fixed-arena 3D boss duel built as an independent game project. The game uses **HopeYouRise** for reusable engine/runtime primitives and **Reaper** for versioned gameplay-policy validation.

> Stand Your Ground. Master the Timing. Break the Warden.

## Project status

The repository contains:
- a deterministic 120 Hz fixed-duel C17 combat core;
- fixed player and boss root anchors, with body-only dodges;
- a bounded three-frame action queue;
- Strike startup, combo, Perfect Parry, Perfect Shift and Counter timing;
- three boss phases and multi-hit attack sequences;
- arena, boss attack, combat and input profiles;
- a native C17 game UI layer: title, mode selection, gameplay settings, audio/video controls, rebindable controls, accessibility, HUD, pause and results screens;
- a bounded renderer-neutral UI draw-command interface and versioned settings JSON;
- unit tests and an optional HopeYouRise input adapter;
- Reaper policy and assertion fixtures.

This is an engineering vertical slice, not a claim that the full 3D production game is finished. A complete windowed host, production character/environment models, animation rigs, the platform renderer/input hookup, authored audio and release packaging remain separate gates.

## Architecture and ownership

- **Rift Warden** owns game rules: combat state, damage, boss attacks/phases, hit confirmation, balance, arena, UI navigation, HUD state and presentation content.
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

## Game UI

The native UI is part of `rift_warden_core`, not a separate web mockup. It includes title/mode menus, Oath/Standard/Cruel timing presets, five settings categories, an in-game HUD, pause flow and results flow. Menus emit a compact normalized draw list for the host renderer; the gameplay HUD leaves the 3D scene visible. Read [docs/GAME_UI.md](docs/GAME_UI.md) for the rendering/input contract and host integration sequence.

## Build and test

Requirements: CMake 3.20+, a C17 compiler, Git, and (for the HopeYouRise integration build) network access to fetch the pinned engine revision.

Build the standalone deterministic core and UI:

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

- `include/rift_warden/` — public game, UI and HopeYouRise adapter headers.
- `src/` — deterministic combat implementation, UI state machine and input bridge.
- `tests/` — headless combat, UI and engine-adapter tests.
- `data/` — versioned combat, attack, arena and input profiles.
- `integrations/reaper/` — policy source and assertion fixtures.
- `docs/` — engine boundaries, UI integration, status and cross-repository integration notes.

## Design pillars

1. Readable telegraphs always precede attack resolution.
2. Only the game combat authority can change health, phase or damage state.
3. Camera, animation, sound, HUD and VFX consume confirmed events; they do not mutate combat state.
4. Perfect defense must create a fair, reachable counter opportunity.
5. Simulation determinism is independent of rendering frame rate.
