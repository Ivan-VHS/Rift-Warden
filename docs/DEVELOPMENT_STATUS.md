# Development status — 2027-01-01

## Imported implementation

- Deterministic 120 Hz fixed-duel C17 core and bounded input queue.
- Three boss phases, telegraph/active/recovery state, sequenced attacks, adaptive timing and rage.
- Strike startup and combo chain; perfect/normal parry distinction; Slip/Pivot/Rift Shift; Counter window.
- Root-lock validation and body-pose motion channels.
- Headless combat and HopeYouRise input adapter test sources.
- Versioned arena, boss attacks, combat and input JSON profiles.
- Reaper policy and assertion fixtures.
- HopeYouRise integration boundary and pinned dependency configuration.

## Visual asset slice

- Added a low-poly Warden model with a blindfold, crown, armor blocks and rigid execution maul.
- Added a low-poly champion model with cold weapon and shield.
- Added a modular circular Court of Verdict arena: wall blocks, pillars, gate, banners, braziers and judgement scales.
- Added frost and ember material/ambience variants that reuse the same arena geometry.
- Added boss phase presentation data aligned to Examination, Fracture and Last Warden.
- Added an OBJ/MTL and visual-profile validator to CI.
- Added the art-direction guide with a deliberately simple geometry and presentation budget.

These assets are source geometry and data. They are not yet loaded by a runtime OBJ importer, shown by a running DAK scene or packaged as a playable build.

## Validation state

The branch contains an expanded CI workflow that validates the visual JSON, OBJ face indices, material references, the standalone C17 core and the HopeYouRise adapter. Results must be read from the GitHub Actions run after the pull request is opened; no local build or passing CI result is claimed by this change.

## Remaining production gates

1. Bounded OBJ/MTL importer or compile-time mesh baker for the HopeYouRise raster path.
2. DAK desktop host integration for scene, camera, input, render surface and packaging.
3. Combat-driven character presentation, readable telegraph animation, hit effects and HUD.
4. Audio integration through the project's approved repository tooling; do not generate audio with Suno unless explicitly re-enabled.
5. Accessibility, performance checks, release builds and end-to-end boss-fight validation.

## Upstream trace

- DAK source workstream: `Ivan-VHS/DAK`, branch `feat/rift-warden-workstream`.
- DAK draft PR at transfer time: `https://github.com/Ivan-VHS/DAK/pull/1308`.
- Reaper policy workstream: `Ivan-VHS/Reaper`, branch `feat/rift-warden-workstream`.
- HopeYouRise consumer boundary: `Ivan-VHS/HopeYouRise`, branch `feat/rift-warden-workstream`.

This repository is the dedicated home for Rift Warden. The DAK PR remains an upstream integration record until the DAK host consumes this standalone project.
