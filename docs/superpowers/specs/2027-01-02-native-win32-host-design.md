# Native Win32 Host and Real Frame Capture

Date: 2027-01-02
Status: implementation baseline

## Intent

Turn the existing Rift Warden combat/campaign/rendering slice into a real, independently launchable Windows desktop game. The primary outcome is a native executable that opens a window, runs the 120 Hz duel simulation, presents the HopeYouRise 3D frame, accepts keyboard/mouse input, and can capture the exact frame produced by the same rendering path.

The game remains its own repository and user-space application. DAK is a later launch/integration target, not the place where game source or runtime ownership moves.

## Current baseline

The feature branch `feat/seven-chambers-campaign` already provides:
- deterministic C17 combat core and seven-room campaign state;
- HopeYouRise software 3D renderer and OBJ/MTL arena/character assets;
- room, hub, menu and ending render states;
- tests for combat, campaign, world render, mesh and art catalog.

It does not yet provide a desktop executable/window loop, input-to-game flow, navigable native UI, a capture command, or a Windows build artifact. The indexed-BMP runtime art pack referenced by the branch is not present in the repository, so the renderer must continue to use its procedural/OBJ fallback without pretending that the missing art pack is bundled.

## Goals

1. Build a native Win32 executable `rift_warden.exe` from the existing C17 game and HopeYouRise renderer.
2. Render a stable 16:9 backbuffer, present it in a resizable native window, and use a fixed 120 Hz simulation independent of display refresh.
3. Implement the first playable desktop flow: main menu, Last Hearth hub/room selection, combat, pause, inventory/equipment view, room-clear, player-down and ending states.
4. Connect the existing combat actions to keyboard and mouse input while preserving the fixed-root duel contract.
5. Display clear Russian-language UI, health/phase/telegraph/progress information and key prompts.
6. Add deterministic `--self-test` and `--capture-all <directory>` modes to the same executable. Captures must come from the app's actual renderer and UI compositor, not ImageGen or static mockups.
7. Add F12 single-frame capture during interactive play.
8. Run a Windows CI build/test/screenshot job and publish the captures as a GitHub Actions artifact.
9. Package the existing OBJ/MTL runtime assets beside the executable and keep the missing art archive optional.

## Non-goals for this increment

- Moving Rift Warden source into DAK or embedding the game in the OS kernel.
- Browser or Electron runtime; SDL/GLFW dependency; GPU API rewrite.
- Claiming final high-poly character assets, final skeletal animation, final cinematic art/audio, complete key remapping or commercial release readiness.
- Generating audio with Suno. Audio remains a separately versioned VentuSample handoff.
- Fabricating screenshots before the native executable has actually produced them.

## Approaches considered

1. **Native Win32 + HopeYouRise software renderer (selected).** A C17 Win32 host owns window lifecycle, device input, timer, GDI DIB backbuffer and presentation; the existing HopeYouRise 3D renderer writes into the same ARGB surface. This preserves the repository's native Windows target and avoids another runtime dependency. The same frame compositor powers the GUI loop and capture mode.
2. SDL2 host. More portable out of the box, but adds a new dependency and a second host abstraction before the target platform is working. Rejected for this desktop-first increment.
3. Browser/HTML UI or static render prototype. Cannot satisfy the requirement for a real native running game and actual frame capture. Rejected.

## Architecture

- `rift_warden_core`: existing authoritative game state, campaign, render geometry and HopeYouRise consumer code.
- `rift_warden.exe`: Win32 entry point, lifecycle, 120 Hz accumulator, input mapping, menu/screen state, GDI text/HUD compositor, window presentation and capture commands.
- Backbuffer: top-down 32-bit ARGB DIBSection shared by HopeYouRise and GDI. The 3D renderer draws world geometry; GDI draws UI panels/text over the same pixels; WM_PAINT scales/presents this completed frame.
- Capture: both F12 and `--capture-all` serialize the same DIBSection used for visible presentation. Every capture includes its screen ID, dimensions and build SHA in a manifest.
- Build: CMake adds a Windows GUI target and copies `assets/` next to the executable. Windows CI builds the executable, runs CTest, launches `--self-test` and `--capture-all`, validates all BMPs, and uploads them as one artifact.

## Input contract

- Strike: J / left mouse.
- Parry: K / right mouse.
- Slip: Q.
- Pivot: E.
- Rift Shift: Left Shift.
- Counter: F.
- Potion: R.
- Interact/confirm: Enter; pause/back: Escape.
- Room map: Tab; inventory: I.
- WASD submits bounded stance/spacing actions only; it never translates authoritative world roots.

## Capture contract

The first reproducible capture set is:
- `01_main_menu.bmp`
- `02_last_hearth.bmp`
- `03_room_map.bmp`
- `04_combat_arena.bmp`
- `05_pause.bmp`
- `06_inventory.bmp`
- `07_room_clear.bmp`
- `08_campaign_ending.bmp`

All files must be valid 32-bit BMPs at 1280×720, non-empty and listed in `capture_manifest.json` with the build SHA. A test must reject missing, truncated, wrong-size and zero-content files.

## Constraints and invariants

- C17, CMake 3.20+ and the pinned HopeYouRise revision already declared by the feature branch.
- The combat state machine remains authoritative at 120 Hz; rendering never writes health, hit confirmation, boss phase, timers or roots.
- Player and Warden world roots remain fixed; WASD affects only stance/spacing.
- The game is a separate standalone desktop application; DAK integration happens only after this release gate.
- No Suno use.
- Real capture provenance must be retained. A concept image or editor mockup is never reported as an application screenshot.
