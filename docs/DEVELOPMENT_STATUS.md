# Development status — 2027-01-01

## Imported implementation

- Deterministic 120 Hz fixed-duel C17 core and bounded three-tick input queue.
- Three boss phases, telegraph/active/recovery state, sequenced attacks, adaptive timing and rage.
- Strike startup and combo chain; perfect/normal Parry distinction; Slip/Pivot/Rift Shift; Counter window.
- Root-lock validation and body-pose motion channels.
- Headless combat and HopeYouRise input-adapter test sources.
- Versioned arena, boss attack, combat and input JSON profiles.
- Reaper policy and assertion fixtures.
- HopeYouRise consumer integration note and pinned engine revision.
- Game design canon, 3D production plan, animation pose plan, cinematic shot plan, audio production plan and semantic audio cue contract.
- Thirteen-repository workstream integration map and source-provenance record.

## Validation state

The repository contains CMake and CI gates for the standalone C17 core and the optional pinned HopeYouRise input adapter, plus Reaper policy checks. These are configured verification paths; a file or workflow is not a passing test.

No local CMake compilation, CTest run, Reaper VM execution, rendered 3D gameplay session, VentuSample audio print, hardware qualification or release package is claimed by the documentation upload. Record each result with its exact commit/environment before marking it PASS.

## Dedicated repository and upstream records

- Canonical game repository: `Ivan-VHS/Rift-Warden`.
- DAK source workstream: `Ivan-VHS/DAK`, branch `feat/rift-warden-workstream`.
- DAK draft integration PR: https://github.com/Ivan-VHS/DAK/pull/1308.
- Reaper policy source: `Ivan-VHS/Reaper/applications/rift_warden/`.
- HopeYouRise consumer boundary: `Ivan-VHS/HopeYouRise/docs/RIFT_WARDEN_CONSUMER_INTEGRATION.md`.
- Audio owner: `Ivan-VHS/VentuSample`.

The DAK PR remains an upstream integration record until the DAK host consumes the dedicated game project. The game repository is not yet a production release.
