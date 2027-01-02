# Native Win32 Host and Real Frame Capture Implementation Plan

**Goal:** Build RIFT WARDEN as an independently launchable native Windows application and produce genuine screenshots from the frame buffer presented by its running window.

**Base:** `feat/seven-chambers-campaign` at `77ad9fede0a9ca03c616db29ff49b3ee4693294cc13b58e7e5edde471e20c5a4`.

**Approach:** C17 Win32 host around the existing HopeYouRise software 3D renderer. The host owns window lifecycle, keyboard/mouse mapping, the 120 Hz game loop, GDI UI composition and BMP capture. A single top-down 1280×720 DIBSection is both the visible app frame and the source for F12/CI captures.

## Goals

1. Produce `rift_warden.exe`, a native Win32 GUI app (no browser/Electron/SDL dependency).
2. Connect the C17 campaign/session and deterministic 120 Hz fixed-duel simulation.
3. Use HopeYouRise's existing 3D renderer and the committed arena/hero/Warden OBJ/MTL assets.
4. Implement native menu, Last Hearth hub, room map, combat HUD, pause, inventory, room-clear and ending screens.
5. Map keyboard and mouse input to the existing game action contract, retaining fixed world roots.
6. Capture the current interactive frame with F12.
7. Add `--self-test` and `--capture-all <directory>` for reproducible Windows CI evidence.
8. Validate eight BMP frames and build SHA provenance and publish both screenshots and runnable Windows app bundle.
9. Preserve the separate optional `assets/runtime_art_v1.zip` install contract; use renderer fallback if the companion archive is absent.
10. Keep RIFT WARDEN in its own repository as a user-space application. DAK is a later launch/package integration only.

## Rejected alternatives

- Browser or HTML mockup: cannot yield real frames from a native app.
- SDL/GLFW port: adds another window/input dependency when Win32 is the native target.
- Static screenshot generation: bypasses the game renderer and is not evidence.

## Controls

| Input | Action |
| --- | --- |
| J / left mouse | Strike |
| K / right mouse | Parry |
| Q | Slip |
| E | Pivot |
| Left Shift | Rift Shift |
| F | Counter |
| R | Potion; rest at hub |
| WASD | Bounded stance/spacing bias; never moves authoritative world roots |
| I | Inventory/equipment |
| Tab | Room map |
| B / M / A | Blacksmith / merchant / archive |
| Enter | Confirm/interact |
| Escape | Pause/back |
| F12 | Save current frame to screenshots/latest.bmp |

## Capture contract

The app CLI `--capture-all` opens a real Win32 window, renders each screen through the same HopeYouRise + GDI compositor as interactive play, updates/presents the frame to the window, and writes the same DIBSection to disk.

Required captures:
- `01_main_menu.bmp`
- `02_last_hearth.bmp`
- `03_room_map.bmp`
- `04_combat_arena.bmp`
- `05_pause.bmp`
- `06_inventory.bmp`
- `07_room_clear.bmp`
- `08_campaign_ending.bmp`

All frames must be valid unique 1280×720 32-bit BMPs and appear in `capture_manifest.json` with build SHA, renderer and asset readiness. The Windows smoke test must verify BMP signatures, dimensions, bpp, non-empty files, unique SHA-256 values and manifest provenance.

The CI fixture captures are deterministic game screen-state fixtures, not a claim that a human played through the campaign. Interactive F12 captures the exact current user-play frame.

## Runtime and build constraints

- C17 and CMake 3.20+.
- HopeYouRise pinned to commit `92032e44766981381f6ac9f379370caafe64c26a13e6047b396f973875dffa9d`.
- Static MSVC CRT for the standalone package.
- HopeYouRise internal test suite remains in the engine's own matrix; Rift Warden runs its own consumer/gameplay/render tests.
- Art archive remains optional and separately distributed. `runtime_art_ready=false` is truthful when absent; authored OBJ/MTL models must still load.
- No Suno usage. VentuSample remains the audio owner.
- Do not merge into `main`; target the current campaign branch via a separate PR after v2 Windows CI passes.

## Verification

Windows GitHub Actions must:
1. Download the exact commit snapshot via codeload (the repository uses SHA-256 Git object IDs; standard Git checkout fails with SHA-1 mismatch).
2. Configure and build the full Release target.
3. Run all CTest tests.
4. Run app `--self-test` and `--capture-all`.
5. Validate and upload screenshot archive.
6. Package the executable, assets and any dynamic dependencies and upload the Windows x64 app bundle.
7. Verify the final PE imports do not require the Visual C++ redistributable.
