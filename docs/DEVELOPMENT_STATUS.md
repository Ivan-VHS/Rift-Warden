# Development status — 2027-01-02

## Implemented game slice

- Deterministic 120 Hz fixed-duel C17 core and bounded input queue.
- Three boss phases, telegraph/active/recovery state, sequenced attacks, adaptive timing and rage.
- Strike startup and combo chain; perfect/normal parry distinction; Slip/Pivot/Rift Shift; Counter window.
- Root-lock validation and body-pose motion channels.
- Versioned arena, boss attack, combat and input profiles.
- Native C17 UI state machine: title, mode selection, difficulty selection, gameplay HUD, pause and results.
- Five settings categories covering gameplay, audio, video, controls and accessibility; eight rebindable actions.
- Versioned UI settings JSON profile, normalized draw-command list and UI unit tests.
- HopeYouRise integration boundary and pinned dependency configuration.
- Reaper policy and assertion fixtures.

## UI integration boundary

The menu and HUD implementation is compiled into `rift_warden_core`. It emits renderer-neutral commands and accepts normalized input commands, so game-specific UI state remains in this repository. The current repository still has no complete windowed 3D host. DAK's application host must translate the command list into its render surface, map hardware events into the UI input enum, apply display/audio settings, and persist the settings JSON. The UI does not own or mutate combat health, phase, damage, attack timing, or locked roots.

Training Grounds intentionally uses the same deterministic duel authority and exposes additional training guidance; it is not a separate combat ruleset yet.

## Validation state

The UI source and UI test executable were compiled in isolation as C17 with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`; the UI tests passed under AddressSanitizer and UndefinedBehaviorSanitizer using a minimal fixed-duel interface stub. This checks the UI module's compile-time and state/persistence behavior, not the full repository link. The complete project CMake/CTest run and platform renderer hookup remain CI/host integration gates; no passing full-project build is claimed here.

## Upstream trace

- Dedicated game repository: `Ivan-VHS/Rift-Warden`.
- HopeYouRise supplies generic runtime and renderer primitives; it does not own RIFT WARDEN gameplay or UI state.
- DAK remains the intended desktop host and launch/package integration point. The game's source stays in this repository.
