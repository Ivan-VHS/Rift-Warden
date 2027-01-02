# Production pipeline handoffs

## Active source integrations

HopeYouRise is the pinned runtime and the procedural 3D blockout renderer. Reaper is the canonical .rpr content/project validator. The C17 fixed-duel/session/campaign code remains the sole source of gameplay state.

## Visual production

- DIND receives data/cinematics.v1.json and integrations/dind/storyboard_manifest.v1.json for shot planning and cinematic sequence production.
- Noi receives the fifteen concept IDs and review sets in integrations/noi/lookdev_manifest.v1.json.
- The fifteen concept reference JPEGs are packaged separately; extract the archive into assets/concepts/ using its README.
- Current HopeYouRise rooms are procedural blockouts. Replace them with reviewed meshes and materials only after look-dev sign-off.

## Audio production

VentuSample is the only planned music/SFX authoring and mix owner. Cue IDs, room themes, boss-phase transitions, SFX triggers and export format are defined in data/audio_cues.v1.json and integrations/ventusample/audio_session.v1.json. No Suno output is included and no finished audio renders are claimed.

## Build and measurement

- Builder-UPT receives the reproducible core/HopeYouRise build plan.
- Pytyliki receives a benchmark plan for all eight scenes, the 120 Hz simulation and the campaign loop.
- SAM remains the GitHub review/merge evidence path. Merge only after required checks pass.
- OPlague is reserved for Windows device/driver compatibility review if the target host requires it.

## Deferred or reference-only repositories

DAK integration is intentionally deferred until the full game passes acceptance; the game will be a standalone user-space application. Kaskad is not added as a runtime dependency because fixed-permille arithmetic is already implemented directly and deterministically in C17. Potreby has a different turn-planned tactical loop and is not merged into this real-time duel. Kungen is consulted only for grounded martial-arts stance and silhouette reference. These boundaries avoid importing unrelated systems.

## Status

These are handoff contracts, not claims of completed video/audio exports, Noi approvals, reproducible packages, benchmark runs or device certification.
