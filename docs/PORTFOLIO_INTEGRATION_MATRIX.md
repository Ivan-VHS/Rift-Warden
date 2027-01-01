# Portfolio integration matrix — RIFT WARDEN

This matrix records what was inspected across the accessible Ivan-VHS repositories, what is reused by the game, and where each system must remain owned. The goal is to use the portfolio without duplicating products or importing unrelated game mechanics.

| Repository | Relevant inspected source | RIFT WARDEN use and boundary |
|---|---|---|
| **Rift-Warden** | `src/fixed_duel.c`, `include/rift_warden/fixed_duel.h`, `data/*` | Canonical ownership of boss phases, damage, parry/shift timing, hit confirmation, fixed duel rules and encounter data. |
| **DAK** | `src/include/dak/game/engine.h`, `src/game_engine.c`, `config/contracts/game-engine/subsystems.v1.json` | Intended desktop host, generation-safe entity/event/input contracts and bounded game clock. Its published render graph is plan-only and the listed scene graph is 2D; it is not treated as a completed 3D renderer. The DAK catalogue entry is corrected to point at this medieval game repository. |
| **HopeYouRise** | `docs/FIGHTING_GAME_PROFILE.md`, `docs/DETERMINISM_AND_REPLAY.md`, `src/engine/hyr/` | Direct engine dependency pinned by CMake. Supplies fixed-tick input, animation, event, replay/rollback, geometry and PBR/raster primitives. The game retains authority over hit confirmation, boss state and damage. |
| **Reaper** | `applications/hope_you_rise/combat_policy.rpr`, `applications/hope_you_rise/replay_policy.rpr` | Policy and validation language. RIFT WARDEN keeps its own policy source and assertions under `integrations/reaper/`; Reaper does not simulate combat or apply damage. |
| **Pytyliki** | `docs/PYTYLIKI_NATIVE_TOOLCHAIN_V1.md` | Native ABI, bounded-memory and hardware capability discipline. The current compiler/runtime is explicitly a bootstrap, so no unqualified hardware or GPU claim is imported. |
| **OPlague** | `scripts/tools/game_optimizer.rpr`, `docs/HARDWARE_GAME_STACK.md`, `docs/SOFTWARE_GPU_RUNTIME_V2.md` | Performance-budget and backend-evidence references. Optional GPU or software fallback paths must be proven on target hardware before they can be enabled. |
| **DIND** | `docs/ANIMATION_CORE_5_1.md`, `src/animation/keyframes.rpr`, `src/native_gui/animation_core.c` | Deterministic keyframe/exposure and animation-authoring references. Runtime playback remains on HYR; DIND's documentation explicitly excludes a completed 3D rig solver/GPU compositor. |
| **VentuSample** | `docs/AUDIO_DOMAIN_OWNERSHIP.md`, `config/schemas/hyr-replay-audio-cue.v1.schema.json` | Sole owner of sound production, DSP, playback and cue asset resolution. The game emits semantic cue intent only; no mixer, codec, sample bank or device callback is copied into RIFT WARDEN. |
| **Noi** | `config/assets/lookdev_manifest.v1.json`, `src/noi/assets/luts/documentary/05_earth_tone.cube`, `src/noi/assets/luts/night/04_moonlight.cube` | Look-development reference for earth-tone and moonlit grades. Game color decisions are authored in `data/visual-profile.v1.json`; LUT files are not made a hard runtime dependency. |
| **SAM** | `docs/design-system/MAXIMALIST_ART_DIRECTION_V1.md`, `docs/design-system/VISUAL_QUALITY_STANDARD_V2.md` | Visual-quality and maximalist art-direction references. The concrete RIFT WARDEN palette/material/lighting contract is game-owned in `data/visual-profile.v1.json`. |
| **Potreby** | `docs/PROCEDURAL_COMBAT_2027_RU.md`, `config/Manifests/sprite-atlas-manifest.v1.json`, `config/Manifests/fighter-art-index.json` | Useful combat-data, manifest and test-process references. Its 2D fighter roster, sprite sheets and live-tactical rules are not copied into this 3D medieval boss duel. |
| **Kaskad** | `docs/HYR_RUNTIME_V2_DETERMINISM_PROPERTIES.md`, `docs/PREDICATE_ENGINE_V1.md` | Evidence/dependency reasoning and validation references. No scientific-studio runtime is added to the game process. |
| **Kungen** | `docs/assets/illustrations/karateka-poses.svg`, `config/data/karate/karate-equipment-concepts.v1.json` | Movement/stance study references for readable weight shifts and defensive silhouettes only. No karate-specific rules or equipment are imported into the medieval setting. |
| **Builder-UPT** | `docs/BUILD_WORKBENCH_EXPERIENCE_V1.md`, `scripts/reaper-ops/build_graph.rpr` | Reproducible build, dependency graph and release-evidence reference. Final packaging is still a delivery gate, not a completed DAK installer. |

## Integration gates

1. **Authoritative gameplay:** RIFT WARDEN's C17 fixed-tick state is the sole authority for health, phases, defense results and damage.
2. **Engine:** HYR provides reusable mechanisms; engine broad-phase or presentation events never apply game damage.
3. **Host:** DAK owns window/device lifecycle and host services. The current generic game substrate is limited and must not be represented as a production 3D graphics backend.
4. **Policy:** Reaper validates data and command admission; it cannot override the C17 simulation.
5. **Presentation:** DIND/HYR authoring and playback primitives consume confirmed game events only.
6. **Audio:** semantic cue IDs are handed to VentuSample/DAK host services; missing cues and queue pressure must never stall simulation.
7. **Quality:** OPlague/Builder-UPT evidence and reproducible builds are required before enabling target-specific optimizations or shipping a package.

## Scope exclusions

No Suno dependency or generated audio is included. No orbital, tether, space-combat or resonance-shield mechanics are part of this game. The optional HYR Jolt physics backend remains disabled in the current build profile until a target-specific need and performance qualification exist.
