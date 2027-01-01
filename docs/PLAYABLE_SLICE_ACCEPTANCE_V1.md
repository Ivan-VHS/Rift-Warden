# RIFT WARDEN — Playable Slice Acceptance v1

A slice is considered playable only when all gameplay, presentation and host checks below pass on one identified build and commit.

## A. Combat authority — existing source, runtime verification pending

- [ ] C17 core builds with strict warnings.
- [ ] All fixed-duel regression tests pass.
- [ ] Player and Warden roots remain locked for all actions and phases.
- [ ] Input queue cannot exceed three ticks and stale/repeated events are rejected.
- [ ] Perfect Parry and Perfect Shift open Counter only in the defined window.
- [ ] Boss phase and sequenced attacks remain deterministic under replay.
- [ ] External JSON profiles are schema-validated and admitted into the same policy as compiled defaults.

## B. Native host and visible 3D — not yet demonstrated

- [ ] DAK launches an actual native game window and render surface.
- [x] Low-poly source meshes/materials for the Warden, challenger and arena are present, and the bounded OBJ/MTL parser + asset validator are wired into CTest.
- [x] HopeYouRise perspective-camera/raster adapter and procedural geometry builder are present as source components.
- [ ] The Court of Unfinished Stories is rendered in a running DAK game window in real perspective with depth and lighting.
- [ ] Player is visible from behind; Warden is visible ahead.
- [ ] Both character rigs animate without root translation.
- [ ] Camera remains aligned and never changes combat coordinates.
- [ ] Focus loss, resize, suspend and device removal recover without simulation corruption.

## C. Combat presentation — source resolver exists; live presentation pending

- [x] Pure presentation resolver maps phase, boss mode, rage and confirmed event bits into a renderer-facing frame without mutating combat.
- [ ] Telegraph, active and recovery states have distinct readable poses in a running game.
- [ ] Slip/Pivot/Rift Shift feedback is distinct and correctly contextual.
- [ ] Confirmed damage, parry, counter, phase and defeat events drive the HUD/VFX.
- [ ] VFX/camera/animation cannot mutate game health, timer or phase.
- [ ] Final sequence only resolves after the authoritative action chain is confirmed.

## D. Audio — specification uploaded; assets not rendered

- [ ] VentuSample produces original score themes and all required cue families.
- [ ] Every print includes generator/profile version, seed streams, provenance, hashes and render receipt.
- [ ] Master/stems pass format, clipping, true-peak, RMS, DC, mono/phase and listening review.
- [ ] Game-audio callback remains allocation-free, non-blocking and device-agnostic.
- [ ] DAK host separately verifies device negotiation, callback timing and underruns.

## E. Release — not yet demonstrated

- [ ] Clean reproducible build from an immutable commit.
- [ ] CI check results and exact build environment recorded.
- [ ] Performance evidence includes raw timing samples and p50/p90/p95/p99 with hardware/compiler context.
- [ ] Accessibility options cover camera shake, telegraph clarity, contrast and control remapping.
- [ ] Asset rights/provenance, package hashes and final approval receipt are present.
