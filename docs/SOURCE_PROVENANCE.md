# Source provenance and imported work

## Existing game foundation

The dedicated project already contains the following source imported from the DAK workstream:

- `include/rift_warden/fixed_duel.h` ← `Ivan-VHS/DAK/src/projects/rift-warden/include/rift_warden/fixed_duel.h`
- `src/fixed_duel.c` ← `Ivan-VHS/DAK/src/projects/rift-warden/src/fixed_duel.c`
- `tests/test_fixed_duel.c` ← `Ivan-VHS/DAK/src/projects/rift-warden/tests/test_fixed_duel.c`
- `include/rift_warden/hyr_input_adapter.h` and `src/hyr_input_adapter.c` ← the corresponding DAK project adapter files.
- `tests/test_hyr_input_adapter.c` ← the DAK project adapter test.
- `data/combat-profile.v1.json`, `data/boss-attacks.v1.json`, `data/arena.v1.json`, `data/input-profile.v1.json` ← DAK's Rift Warden data profiles.

The source branch was `feat/rift-warden-workstream`; the DAK integration record is [PR #1308](https://github.com/Ivan-VHS/DAK/pull/1308). The PR is a draft and must not be treated as merged or as production-host completion.

## Policy and engine contracts

- `integrations/reaper/fixed_duel_policy.rpr` and `fixed_duel_policy_tests.rpr` originate from `Ivan-VHS/Reaper/applications/rift_warden/` on `feat/rift-warden-workstream`.
- `docs/HOPEYOUSERISE_CONSUMER_INTEGRATION.md` documents the consumer boundary from `Ivan-VHS/HopeYouRise/docs/RIFT_WARDEN_CONSUMER_INTEGRATION.md`.
- CMake pins HopeYouRise to `3a66ce6fe97b7a393c1bc4d063dd30db9b7eb17caa0ca326ea5c68cd053174c0`.
- The exact `hyr_input.h` signature at that pinned revision was checked: initialization uses `hyr_input_init(HyrInputSystem *, HyrSocdPolicy)`; device connect, binding, submit and tick consume use the corresponding declared structures and return `HyrInputStatus`.

## Audio owner and source interfaces

VentuSample's main-branch work reviewed for this integration includes:

- `docs/AUDIO_DOMAIN_OWNERSHIP.md`
- `docs/GAME_AUDIO_RUNTIME_V1.md`
- `docs/DETERMINISTIC_SEED_STREAMS_V1.md`
- `docs/FULL_BEAT_COMPOSITION_CONTRACT_V1.md`
- `src/include/ventusample/game_audio.h`
- `src/engines/Ventu.MusicEngine/` composition, rendering and export sources.

The audio production plan in this repository is a consumer brief and cue contract; it does not duplicate the VentuSample engine or assert that an audio asset has been generated.

## Supporting-workstream references

- Pytyliki: `docs/BENCHMARK_STATISTICS.md`, `docs/AUDIO_RENDER_PROFILE_V1.md`.
- OPlague: `docs/DEVICE_COMPATIBILITY_GRAPH.md`, `docs/DEVICE_EVIDENCE_WORKBENCH_V1.md`.
- Kaskad: `docs/07-applied-models/HYR_Q16_16_REPRODUCIBLE_NUMERIC_PROFILE_V1.md`.
- Potreby: `README.md` and its documented 60 Hz tactical planning/combat model; it remains separate.
- Kungen: `docs/HYR_EDITOR_MOVEMENT_AUTHORING_MODULE_V1.md`, `docs/method/adaptive-movement.md`.
- DIND: `docs/MOTION_STUDIO_INTEGRATION.md`, `docs/cinematic_pipeline.rpr`.
- Noi: `config/color-covenant-2026.v1.json`, `config/lookdev_manifest.v1.json`.
- Builder-UPT: `docs/MANIFEST_AND_BUILD_GRAPH_V1.md`, `docs/DAK_ANTHEM_REPRODUCIBLE_BUILD_PROFILE_V1.md`.
- SAM: `docs/ARCHITECTURE.md`.

## Integrity statement

A file reference or a plan is not proof that an external repository was modified. This central repository records ownership and consumer contracts; supporting repositories retain their own canonical source. CI, build, audio render, listening review, hardware qualification and release results must be linked to actual run/receipt evidence before a PASS is recorded.

## Presentation and 3D source contributions

- PR #1 `work/court-last-verdict-presentation`: pure C17 `presentation.c`, header/tests, world/level/presentation/thematic/audio brief data, and content validator. The presentation source is imported; the old court title is reconciled to **Court of Unfinished Stories** and the five setting beats are explicitly cinematic tableaux, not traversal.
- PR #2 `feat/lowpoly-visual-vertical-slice`: bounded OBJ/MTL parser, HopeYouRise raster adapter, C tests, low-poly Warden/player/arena source meshes, material libraries and asset validator. The arena source filename is canonicalized. Invalid zero-based polygon indices in both character OBJ files were corrected before inclusion.
- PR #4 `work/visual-vertical-slice-2027-01-01`: procedural triangle-soup arena and boss geometry builder plus tests. The two original style constants were renamed to **Examination** and **Fracture** so they describe presentation variants of the single Rift Warden, not separate bosses.
