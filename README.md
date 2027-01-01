# RIFT WARDEN — The Last Duel at the Rift

**RIFT WARDEN** is a medieval dark-fantasy arena boss-fight game built around close-quarters cold-weapon combat. Its world combines storybook-scale silhouettes, grotesque court ritual, weathered medieval architecture and dry folkloric humor.

> Stand Your Ground. Master the Timing. Break the Warden.

## Current engineering slice

- Deterministic 120 Hz C17 duel authority with locked player and boss roots.
- Bounded three-command FIFO input queue; submission order is preserved in simulation and replay identity.
- Strike startup, combo, Perfect Parry, Perfect Shift, Counter timing and three escalating boss phases.
- Pure presentation resolver: phase mood, fog/frost/ash/Rift intensity, boss silhouette and semantic visual/audio cues are derived from confirmed combat state.
- Bounded OBJ/MTL loader with fixed capacities and real-asset validation for the champion, Warden and Court of Verdict.
- HopeYouRise 3D software-raster presentation adapter with camera validation, clipping, flat material lighting and depth-tested output. This is a first headless rendering path, not a claim of a production GPU renderer.
- World bible, cinematic level flow, phase presentation profile and VentuSample-owned semantic audio cue sheet.
- Reaper policy/assertion fixtures, JSON/content validators and CI coverage.

This is a working engineering slice, not a finished shipping game. The DAK desktop host/window loop, full character animation, production material/lighting pipeline, authored sound assets and runtime cue binding, accessibility/UI polish, performance qualification and release packaging remain explicit gates.

## World and art direction

The central setting is **The Court of the Last Verdict**: a frozen, rain-dark medieval court built around a wound in reality. The Warden is the Keeper of the Unfinished Gate; the challenger is the Unnamed Witness. The three combat phases have distinct presentation states, but presentation never changes hit windows or damage.

The visual system follows the supplied 2027 art brief:

- **Palette:** umber, raw sienna, weathered leather, charcoal iron and parchment form the world; forge gold/amber, Rift violet, deep crimson and rare spectral cyan are selective accents. The target balance is 60% earth/shadow, 30% material midtones and 10% sacred accents.
- **Light:** visible candles, braziers and forge light (2700–3500K) lead; cold moonlight and storm fill (6500–9000K) shape the shadows. Rim light and emissive spill are local and motivated.
- **Materials:** chipped weathered stone, oxidized wrought iron, worn leather, wet wood and restrained translucent Rift material. Surface wear and wetness describe history instead of adding decorative noise.
- **Composition:** landscape framing keeps both fighters and every telegraph readable. Portrait dossiers and triptych boss-selection panels are presentation formats, not a restriction on the live combat camera.
- **Interface:** diegetic bronze/iron frames and inscription details are allowed only when contrast, subtitles, remappable controls and accessibility remain clear.

The game-owned visual contract lives in \`data/visual-profile.v1.json\` and \`data/visual-profile.v1.schema.json\`. The low-poly source geometry and presentation binding live under \`assets/\` and \`data/scene-presentation.v1.json\`.

### First asset set

- \`assets/models/warden_lowpoly.obj\` — blindfolded medieval judge with a blunt crown, layered armor and execution maul.
- \`assets/models/champion_lowpoly.obj\` — melee champion with sword and shield.
- \`assets/arenas/court_of_verdict_lowpoly.obj\` — reusable circular court with gates, pillars, banners and braziers.
- \`data/arena-visuals.v1.json\` and \`data/boss-visuals.v1.json\` — material variants and phase-aligned visual states.
- \`data/scene-presentation.v1.json\` — model bindings, cameras and render defaults.

## Combat invariants

| Property | Canonical value |
| --- | --- |
| Player root | (0, 0, 0) m |
| Rift Warden root | (0, 0, -4.5) m |
| Simulation rate | 120 Hz |
| Input buffer | 3 ticks, strict FIFO |
| Perfect Parry window | 140 ms |
| Normal Parry window | 220 ms |
| Perfect Shift window | 150 ms |
| Counter window | 450–650 ms after perfect defense |
| Root translation | Disabled |
| Dodge motion | Torso, shoulders, head and weight-shift pose channels |

WASD applies bounded body/stance bias without translating either world-space root. Left-click is Strike, right-click is Parry, and Shift activates contextual Slip/Pivot/Rift Shift. Space remains unassigned until control-feel testing establishes its role.

## Architecture and ownership

- **RIFT WARDEN** owns boss phases, move/attack windows, health, hit confirmation, damage, balance and presentation content.
- **HopeYouRise** supplies deterministic runtime, input, animation/event, replay, geometry and 3D raster primitives. It does not own game-specific damage or hit confirmation.
- **DAK** is the intended desktop host for process/window/device lifecycle, host input and render-surface presentation. Its current generic game scene/render contract is 2D/plan-only; full 3D host integration remains pending.
- **Reaper** validates data, policies and command admission; it does not simulate combat or apply damage.
- **VentuSample** owns semantic cue resolution, sound production, DSP and playback. The game emits cue intent only; actual sound assets/runtime binding are not yet qualified. No Suno assets or generation are used.
- **Pytyliki** is the intended native ABI/capability and numerical-kernel provider when its compiler/runtime reaches qualification; current bootstrap code is not represented as a completed compiler or hardware backend.
- **DIND** contributes animation/keyframe authoring references; HYR remains the runtime playback owner.
- **Noi** contributes earth-tone and moonlight look-development references; LUTs are not a hard runtime dependency.
- **SAM** contributes art-direction and visual-quality standards.
- **Potreby** contributes data/manifest validation patterns only; its 2D fighter roster and sprite combat are not copied.
- **OPlague** contributes performance-budget and backend-evidence references; no unqualified GPU path is enabled.
- **Kaskad** contributes determinism/property-validation references.
- **Kungen** contributes stance and silhouette study references, not karate-specific rules.
- **Builder-UPT** contributes reproducible build/release graph practices; packaging remains a gate.

See [Portfolio Integration Matrix](docs/PORTFOLIO_INTEGRATION_MATRIX.md) and [DAK Host Integration Contract](docs/DAK_HOST_INTEGRATION_V1.md).

## Audio direction

\`data/audio-cue-sheet.v1.json\` defines three phase music states and semantic cues. It is a production brief for VentuSample, not a playable soundtrack or a claim that audio assets have already been authored. Music must leave space for telegraphs; attack cues cannot mask the direction or timing of a hit.

## Build and test

Requirements: CMake 3.20+, a C17 compiler, Git and Python 3 for content/asset tests.

Build the standalone deterministic core:

~~~sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=OFF -DBUILD_TESTING=ON
cmake --build build/core --parallel
ctest --test-dir build/core --output-on-failure
~~~

Build with the pinned HopeYouRise engine and its input/visual adapters:

~~~sh
cmake -S . -B build/hyr -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

## Repository layout

- \`include/rift_warden/\` — public combat, presentation, mesh and HYR adapter interfaces.
- \`src/\` — fixed duel, input bridge, presentation resolver, OBJ/MTL loader and HYR raster adapter.
- \`tests/\` — combat, presentation, asset loader and renderer tests.
- \`data/\` — versioned combat, arena, world, level, visual, presentation, input and audio profiles.
- \`assets/\` — low-poly OBJ source meshes and MTL material libraries.
- \`integrations/reaper/\` — policy source and assertion fixtures.
- \`docs/\` — art direction, host contract, status and cross-repository integration notes.
- \`tools/\` — standard-library content and asset validators.
- \`.github/workflows/\` — core and HYR build/test gates.

## Design pillars

1. Every boss tell must remain readable before resolution.
2. Only the deterministic duel core may change health, phase or damage state.
3. Camera, animation, sound and VFX consume confirmed events and never mutate combat.
4. Perfect defense must create a fair, reachable counter opportunity.
5. Simulation determinism is independent of render-frame rate.
