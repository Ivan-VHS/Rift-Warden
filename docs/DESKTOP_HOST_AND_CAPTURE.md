# Native desktop host and frame capture

## Runtime ownership

RIFT WARDEN is a separate native Windows user-space game. This repository owns the executable and game source. DAK is not the game host's source tree and will only receive a later launch/package integration after the game release gates have passed.

The Win32 host owns:
- native window creation/destruction, resize-aware presentation and input;
- a fixed 1280×720 top-down 32-bit DIB backbuffer shared by the game renderer and GDI UI;
- a 120 Hz QueryPerformanceCounter simulation accumulator, independent of the display render cadence;
- native Russian-language menu, hub, room map, combat HUD, pause, inventory/service, result and ending overlays;
- F12 capture of the current interactive backbuffer.

HopeYouRise owns reusable math and the software 3D triangle rasterizer. RIFT WARDEN owns the duel/campaign state and its OBJ/MTL assets. The UI and renderer consume confirmed game state; neither changes authoritative combat health, damage, phase or root positions.

## Build and launch

Requirements: Windows 10/11 x64, Visual Studio 2022 C17 toolchain, CMake 3.20+, and network access during first configure to fetch the pinned HopeYouRise revision.

~~~powershell
cmake -S . -B build/win -A x64 -DCMAKE_BUILD_TYPE=Release -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/win --config Release --parallel
ctest --test-dir build/win -C Release --output-on-failure
.\build\win\Release\rift_warden.exe
~~~

CMake copies `assets/models/` and `assets/arenas/` beside the executable. The optional indexed-BMP runtime concept-art archive is not currently bundled, so `runtime_art_ready` is false; the host uses the built-in procedural backplates while the authored OBJ/MTL arena, challenger and Warden meshes remain loadable.

## Input

| Input | Action |
| --- | --- |
| J / left mouse | Strike |
| K / right mouse | Parry |
| Q | Slip |
| E | Pivot |
| Left Shift | Rift Shift |
| F | Counter |
| R | Use potion; rest at hub |
| WASD | Bounded stance/spacing bias; does not move world roots |
| I | Inventory/equipment |
| Tab | Room map |
| B / M / A | Blacksmith / merchant / archive in hub |
| Enter | Confirm/interact |
| Escape | Pause/back |
| F12 | Save current frame as `screenshots/latest.bmp` |

## Verification and captures

`--self-test` initializes a fresh campaign and duel, verifies a locked-room rejection, advances the fixed 120 Hz simulation, validates the duel state and renders both combat and hub frames.

`--capture-all <directory>` opens a real Win32 window and drives the normal frame compositor through eight deterministic screen-state fixtures. It captures the same 1280×720 DIBSection that the window presents, then writes:
- main menu;
- Last Hearth;
- room map;
- combat arena;
- pause;
- inventory;
- room-clear result;
- campaign ending.

The output contains eight 32-bit BMP files and `capture_manifest.json` with source build SHA, renderer, `world_assets_ready` and `runtime_art_ready`. The CI smoke test checks each file's BMP signature, dimensions, depth, unique SHA-256, manifest entry and build provenance. The Windows workflow uploads both the frame set and a runnable x64 application bundle.

These automated captures are deterministic app-state fixtures, not a claim that all states were reached by a human playthrough. In a normal interactive session, F12 captures the exact current frame.

## Current production boundary

Verified in the current Windows CI baseline:
- native Win32 executable compiles and launches;
- C17 gameplay/campaign and HopeYouRise consumer renderer tests run;
- the app's self-test passes;
- the capture mode opens the desktop window and writes verified screenshots.

Still incomplete:
- final high-resolution character and environment art, skeletal rigs and authored combat animations;
- room-specific collision geometry and advanced scene dressing;
- optional concept-art runtime archive;
- persistent save/load and recovery;
- key remapping, gamepad UX, accessibility/options and richer NPC dialogue;
- authored music/SFX and final mix through VentuSample;
- performance certification and release packaging/sign-off for DAK user-space integration.

The current build is a playable blockout/vertical slice, not a finished commercial release.
