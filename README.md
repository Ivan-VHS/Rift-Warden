# RIFT WARDEN — The Last Duel at the Rift

**A fixed-arena, third-person 3D boss-fight game for DAK.** HopeYouRise is the reusable engine; Reaper validates game policy; VentuSample is the exclusive audio-production and game-audio runtime owner.

> Stand Your Ground. Master the Timing. Break the Warden.

## Project status

The dedicated repository contains the first combat foundation imported from the DAK workstream: deterministic 120 Hz C17 simulation, fixed player/boss anchors, bounded input queue, Strike/Parry/Shift/Counter timing, three boss phases, sequenced attacks, versioned gameplay data, headless tests, a HopeYouRise input adapter, and Reaper policy fixtures.

This is **not yet a complete playable 3D production game**. The desktop host, visible 3D scene, production character and arena assets, animation rigs, over-shoulder camera, authored audio, menus/accessibility and release packaging remain explicit production gates.

## Design canon

RIFT WARDEN is a dark medieval-fantasy duel in the **Court of Unfinished Stories**. The player is always framed from behind, facing the ancient Rift Warden. The encounter is fixed in one arena: the player and boss roots never travel through the world. Combat expression comes from readable attacks, timing, parry, precise body shifts, counters and cinematic pose work.

The tone is gothic, grotesque and beautiful, with fairy-tale strangeness and dry black humour. It is not a sci-fi, orbital or space-combat game. Tether, orbital, phase-pulse and resonant-shield mechanics are outside the game's canon.

See [Game Design Canon](docs/GAME_DESIGN_CANON_V1.md), [3D Production Plan](docs/3D_PRODUCTION_PLAN_V1.md), [Cinematic Shot Plan](docs/CINEMATIC_SHOT_PLAN_V1.md), and [Playable Slice Acceptance](docs/PLAYABLE_SLICE_ACCEPTANCE_V1.md).

## Fixed-duel invariants

| Property | Canonical value |
| --- | --- |
| Player root | (0, 0, 0) m |
| Warden root | (0, 0, -4.5) m |
| Simulation | 120 Hz |
| Input buffer | 3 ticks |
| Perfect Parry | 140 ms |
| Normal Parry | 220 ms |
| Perfect Shift | 150 ms |
| Counter window | 450–650 ms after perfect defense |
| Root translation | Disabled |
| Body motion | Torso, shoulders, head and weight-shift pose channels |

Default controls: left mouse = Strike; right mouse = Parry; Shift = contextual Shift. WASD adjusts bounded stance/spacing bias only and never moves either root. Space remains intentionally unassigned pending a control-feel test. All bindings remain remappable.

## Architecture and ownership

- **Rift Warden** owns combat authority, damage, boss logic, arena/game content, camera direction and presentation events.
- **DAK** owns the native app host, device/window lifecycle, render-surface presentation and packaging.
- **HopeYouRise** supplies reusable deterministic runtime, input, animation/event, 3D math and raster primitives. It does not own this game's boss or balance.
- **Reaper** owns policy validation and command-admission rules; it does not apply damage or confirm hits.
- **VentuSample** exclusively owns music/sound authoring, DSP, sample assets, offline print and the bounded game-audio PCM runtime.
- **DIND** owns cinematic timeline/shot coordination, not a second audio engine.
- Specialist repositories are integrated through documented evidence contracts; they do not become duplicate game runtimes.

See [Cross-Repository Integrations](docs/CROSS_REPOSITORY_INTEGRATIONS.md) and [Portfolio Workstream Integration](docs/PORTFOLIO_WORKSTREAM_INTEGRATION_V1.md).

## Build and test

Requirements: CMake 3.20+, C17 compiler, Git. The standalone core does not require a windowing or audio backend.

Build the deterministic game core:

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=OFF -DBUILD_TESTING=ON
cmake --build build/core --parallel
ctest --test-dir build/core --output-on-failure
```

Build with the pinned HopeYouRise input integration:

```sh
cmake -S . -B build/hyr -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

These commands describe the repository's verification path; they are not a claim that the current branch has already passed them. CI results are the verification record.

## Repository map

- `include/rift_warden/`, `src/`, `tests/` — C17 combat authority and input bridge.
- `data/` — versioned combat, boss, arena, input and audio-cue profiles.
- `integrations/reaper/` — policy source and assertion fixtures.
- `docs/` — design canon, engine boundaries, animation/cinematic/audio plans, workstream evidence and release gates.
- `.github/workflows/` — C17/HYR and Reaper validation workflows.

## Audio production

Original music and sound are to be made with **VentuSample's internal/repository tools only**. No Suno generation, assets or references are part of this project. The audio plan distinguishes a production brief from an actually rendered and measured master; no audio file is labelled complete until it exists and passes review.

See [Audio Production Plan](docs/AUDIO_PRODUCTION_PLAN_V1.md) and [audio cue contract](audio/cues.v1.json).

## Design pillars

1. Readable telegraphs precede attack resolution.
2. Only the game combat authority changes health, phase or damage state.
3. Animation, camera, audio and VFX consume confirmed events; they cannot mutate combat.
4. Perfect defense creates a fair, reachable counter opportunity.
5. Simulation determinism is independent of presentation frame rate.
6. The duel remains anchored: no open-world locomotion and no root translation.
