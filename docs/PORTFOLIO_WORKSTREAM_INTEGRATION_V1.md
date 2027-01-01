# RIFT WARDEN — Portfolio Workstream Integration v1

This game is the consumer product. The repositories below contribute bounded capabilities or review evidence; none becomes a second game authority. The source paths are the existing repository evidence inspected for this integration map. This document does not claim that the planned consumer adapters or performance/artifact gates have all been implemented.

## Repository responsibilities

| Repository | Concrete contribution to Rift Warden | Evidence / consumer action | Boundary |
|---|---|---|---|
| **DAK** | Native desktop host, input-device normalization, window/render surface and packaging. | Existing game slice originated at `src/projects/rift-warden/` on `feat/rift-warden-workstream`; draft host integration PR #1308. | Host only; game logic remains here. |
| **HopeYouRise** | Deterministic runtime primitives, input frames, generic animation/events, 3D math and CPU raster path. | `docs/RIFT_WARDEN_CONSUMER_INTEGRATION.md`; pinned CMake dependency; `hyr_input.h` API and adapter. | No game-specific boss, attack, damage or balance rules. |
| **Reaper** | Versioned action-admission and data policy. | `applications/rift_warden/fixed_duel_policy.rpr` and `fixed_duel_policy_tests.rpr`. | No hit confirmation, simulation authority or health writes. |
| **VentuSample** | Original score/SFX production, source provenance, DSP, mixing, offline print and the only game-audio PCM runtime. | `docs/AUDIO_DOMAIN_OWNERSHIP.md`, `docs/FULL_BEAT_COMPOSITION_CONTRACT_V1.md`, `docs/DETERMINISTIC_SEED_STREAMS_V1.md`, `docs/GAME_AUDIO_RUNTIME_V1.md`. | No audio module or DSP is copied into this game/engine/host. RIFT WARDEN assets remain pending until rendered and reviewed. |
| **Pytyliki** | Runtime/performance measurement and statistics reporting. | `docs/BENCHMARK_STATISTICS.md`: min/max/mean/median, nearest-rank p90/p95/p99, standard deviation, CV and MAD; `docs/AUDIO_RENDER_PROFILE_V1.md` is relevant only to VentuSample's host. | Read-only measurements; no scheduling, affinity or audio-device control is inferred. |
| **OPlague** | Input-device compatibility and evidence capture. | `docs/DEVICE_COMPATIBILITY_GRAPH.md`, `docs/DEVICE_EVIDENCE_WORKBENCH_V1.md`; exact hardware-ID matches and read-only dry-run evidence. | No driver installation or system modification; compatibility is not certified by a name match. |
| **Kaskad** | Exact fixed-point and timing analysis. | `docs/07-applied-models/HYR_Q16_16_REPRODUCIBLE_NUMERIC_PROFILE_V1.md`; use exact integer/rational fixtures and explicitly chosen rounding/overflow rules. | Analysis oracle only; the game simulation remains authoritative. |
| **Potreby** | Bounded comparison of fighting-game combat patterns and test discipline. | `README.md` documents its distinct 60 Hz, eight-cell tactical plan/resolution model and combat geometry. | Separate game. No fighters, art, roster, arena or combat system is copied into Rift Warden. |
| **Kungen** | Body pose and movement-authoring reference for readable defensive silhouettes. | `docs/HYR_EDITOR_MOVEMENT_AUTHORING_MODULE_V1.md` and `docs/method/adaptive-movement.md`. | Pose references only; root translation and free locomotion remain disabled. |
| **DIND** | Cinematic shot/timeline coordination and presentation handoff. | `docs/MOTION_STUDIO_INTEGRATION.md`, `docs/cinematic_pipeline.rpr`, `src/audio/cues.rpr`. | DIND does not own audio creation, DSP, mixer or in-game callback. |
| **Noi** | Look-development and color-grade review. | `config/color-covenant-2026.v1.json`, `config/lookdev_manifest.v1.json` (documented look library, LUT and shader catalog). | Use as visual references; do not bulk-copy LUTs or treat library names as game assets. |
| **Builder-UPT** | Reproducible build plan, dependency graph, artifact manifest and hashes. | `docs/MANIFEST_AND_BUILD_GRAPH_V1.md` and `docs/DAK_ANTHEM_REPRODUCIBLE_BUILD_PROFILE_V1.md` provide the relevant general build/release patterns. | Build planning/receipts do not certify the host platform or game readiness. |
| **SAM** | Release evidence, fail-closed eligibility and reconciliation of requested versus completed actions. | `docs/ARCHITECTURE.md` describes decision receipts and host reconciliation. | GitHub/CI remain authoritative for check and merge results; no release is implied. |

## Required consumer work

1. **DAK/HYR:** finish the native host and actual visible 3D arena/character path; keep the 120 Hz combat core headless-testable.
2. **Reaper/Kaskad:** add explicit rounding/overflow fixtures and reconcile policy timing with the C17 tick quantization.
3. **OPlague:** gather real device snapshots for mouse, keyboard and any supported controller; preserve unknown data and require manual review.
4. **Pytyliki:** benchmark the declared build on named hardware; retain raw samples and context before calculating percentiles.
5. **Kungen:** author/review the pose clips with fixed roots and no root-motion tracks.
6. **DIND/Noi:** review the gameplay camera, shot continuity, color and material readability using real captures from a runnable build.
7. **VentuSample:** author the custom fantasy score profile, render and QC music/SFX, preserve source and seed receipts, then publish approved assets and manifests.
8. **Builder-UPT/SAM:** build from an exact commit, verify artifacts/hashes, collect test and review receipts, and reconcile release state with GitHub.

## No duplicate systems

The following must remain single-owner systems: game combat authority (Rift Warden), reusable engine (HopeYouRise), native host/device lifecycle (DAK), policy source (Reaper), audio production/runtime (VentuSample), cinematic editing/shot coordination (DIND), build/release planning (Builder-UPT), and release evidence/reconciliation (SAM).
