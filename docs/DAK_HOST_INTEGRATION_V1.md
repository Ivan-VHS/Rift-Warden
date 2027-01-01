# DAK host integration contract v1

## Purpose

RIFT WARDEN is registered as a DAK game, but the game repository remains the source of truth for its medieval boss-duel rules. DAK provides the desktop application/session boundary and the generic game services that are actually implemented. HopeYouRise supplies the 3D/runtime facilities used by the game.

## Runtime ownership

- RIFT WARDEN owns the 120 Hz duel state, root-lock invariant, attack resolution, health, phase transitions, parry/shift success and damage.
- DAK owns the desktop process, window/device lifecycle, normalized input acquisition, game catalogue/session services and host-issued asset identities.
- HopeYouRise owns reusable simulation/runtime mechanisms: input timelines, deterministic animation, replay, rollback, 3D geometry and rendering primitives.
- Reaper owns policy validation and command/data admission.
- VentuSample owns semantic audio cue resolution, asset loading, DSP, playback and offline rendering.

## DAK API surface inspected

The current DAK generic game API is declared in `src/include/dak/game/engine.h` and implemented in `src/game_engine.c`. It provides:

- caller-owned C17 game worlds and a bounded fixed-tick clock;
- generation-qualified entity handles;
- Q16.16 2D transforms and velocities;
- bounded normalized input and event queues;
- render snapshots for the generic 2D sprite substrate;
- state digests and host-issued audio cue asset IDs.

The separate DAK scene graph in `src/include/dak/game/scene.h` is explicitly 2D. The DAK subsystem manifest currently identifies rendering as `dak-render-graph-plan-only`. Those APIs must not be presented as a production 3D renderer or used to move the locked 3D duel roots.

## Host sequencing

1. The DAK host captures monotonic elapsed time and normalizes physical input.
2. Exactly one authoritative clock advances the duel in fixed 120 Hz steps. A render frame may execute zero, one or several bounded simulation steps; rendering never advances the duel.
3. Normalized input preserves sequence, device generation and target-tick ordering. Focus loss/device removal clears held state.
4. DAK and HYR events are translated into RIFT WARDEN actions only at the game boundary. Only `rw_step` can resolve combat.
5. Confirmed game events may be converted into semantic presentation/audio intents. Queue overflow or missing assets are dropped/reported without stalling or mutating combat.
6. Render snapshots and camera/animation/VFX consume confirmed state; presentation callbacks cannot write health, phases or hit results.

## Audio hand-off

The game emits stable semantic cue names. The DAK audio event queue accepts a host-issued `asset_id`, not a path or pointer. VentuSample owns the mapping from semantic cue to licensed game asset and playback graph. No raw sample pointers, device handles, codec, DSP graph or audio callback may enter the combat core.

## Current qualification status

- DAK catalogue registration: proposed in the companion DAK pull request.
- Standalone deterministic C17 combat core: implemented with regression tests.
- HopeYouRise input adapter: implemented and included in the optional integration build.
- Native DAK session/window/render integration: not yet implemented.
- DAK 3D renderer / target GPU qualification: not evidenced by the current DAK subsystem manifest.
- VentuSample cue manifest and offline-render fixtures: integration contract only; production audio assets are not yet bound.
- Launchability and packaged release: remain disabled until end-to-end host, visual, accessibility, performance and packaging gates pass.
