# Native Win32 Host and Real Frame Capture Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn the existing RIFT WARDEN C17/HopeYouRise slice into a launchable native Windows game whose visible and captured frames come from one real render path.

**Architecture:** Add a C17 Win32 GUI host around the current `Hyr3DTarget` renderer. A 120 Hz simulation loop updates the existing campaign/duel state; a GDI DIBSection receives the 3D frame and native Russian UI, and is both presented by the window and saved for F12/CI captures.

**Tech Stack:** C17, CMake 3.20+, Win32 User32/GDI32, HopeYouRise pinned renderer, CTest, GitHub Actions Windows runner, PowerShell capture validation.

**Spec:** `docs/superpowers/specs/2027-01-02-native-win32-host-design.md`

## Global Constraints

- Use the existing standalone Rift Warden repository and a feature branch; do not move game source into DAK.
- C17 and the existing pinned HopeYouRise revision remain the runtime foundation.
- The combat simulation remains fixed at 120 Hz and authoritative for health, hit confirmation, phase and root state.
- Keep world roots fixed; WASD affects stance/spacing only.
- Native Windows executable; no browser, SDL, Electron or new runtime dependency.
- No Suno-generated audio.
- Capture artifacts must be emitted by the actual game frame compositor and stamped with the source/build SHA.
- Runtime concept art is optional because the companion indexed-BMP archive is absent from the source branch; OBJ/MTL models and procedural fallback must still work.

## Review Focus

- Missing/corrupt OBJ/MTL files: startup must fall back safely or report a readable failure without dereferencing null meshes.
- Missing runtime-art pack: capture and play must continue via the existing procedural renderer.
- Slow frame / window resize: render timing must not change the 120 Hz simulation tick count or write outside the DIB surface.
- Invalid, locked or already-cleared room selection: the campaign must reject it without mutating progression.
- F12/capture path errors: the app must remain usable and report capture failure without crashing.

---

### Task 1: Capture contract and Windows CI harness

**Files:**
- Create: `.github/workflows/desktop-windows.yml`
- Create: `tests/desktop_capture_smoke.ps1`
- Modify: `CMakeLists.txt` only to register the final smoke tests after Task 2.

**Interfaces:**
- Consumes: the existing CMake project and future `rift_warden.exe --self-test` / `--capture-all <directory>` CLI.
- Produces: a Windows CI job and a strict validator for eight BMP frames plus `capture_manifest.json`.

- [ ] **Step 1: Write the failing capture validator.** It must invoke the target executable with `--self-test` and `--capture-all`, then assert all eight named images exist, have a valid `BM` header, dimensions 1280×720, 32 bits per pixel, a file size greater than the 54-byte BMP header, and a matching manifest build SHA/screen entry.
- [ ] **Step 2: Run the validator before the executable exists.** Expected: fail with a direct “executable not found” error, proving the smoke gate is active rather than silently skipped.
- [ ] **Step 3: Add Windows CI.** On push/PR, configure HopeYouRise ON, build Release, run all CTest tests, run the PowerShell validator, and upload `rift-warden-windows-captures`.
- [ ] **Step 4: Commit.** `test: add Windows desktop capture contract`.

### Task 2: Native Win32 application and playable screen flow

**Files:**
- Create: `src/win32_main.c`
- Modify: `CMakeLists.txt`
- Modify: `README.md`
- Modify: `docs/DEVELOPMENT_STATUS.md`

**Interfaces:**
- Consumes: `rw_campaign_init`, `rw_campaign_enter_room`, `rw_campaign_start_duel`, `rw_campaign_sync_duel`, `rw_campaign_report_duel`, `rw_campaign_return_to_hub`, `rw_campaign_use_potion`, `rw_campaign_rest`, `rw_campaign_purchase_upgrade`, `rw_campaign_duel_config`, `rw_submit_action`, `rw_step`, `rw_hyr_world_render_with_assets`, `rw_world_visual_assets_load`, `rw_art_catalog_load`.
- Produces: `rift_warden.exe`; `wWinMain` parses `--self-test` and `--capture-all <directory>`; the interactive window uses the same `render_frame` function as capture mode.
- The host backbuffer is a top-down 32-bit ARGB Win32 DIBSection and is passed directly as `Hyr3DTarget`.
- Game screens: menu, hub, room map, combat, pause, inventory, room clear, player down, ending.
- Controls are exactly those in the spec; the simulation advances at 120 Hz using a performance-counter accumulator.

- [ ] **Step 1: Add the native host target and asset copy rule.** Guard the target with `if(WIN32)`; link `rift_warden_core`, `user32`, `gdi32`, `shell32`; use `UNICODE` and `WIN32_LEAN_AND_MEAN`; copy the existing `assets/` tree beside the executable.
- [ ] **Step 2: Implement resource lifecycle.** Create/resize/destroy a 1280×720 DIBSection and matching depth buffer; load OBJ/MTL assets once; attempt the optional runtime art catalog and fall back when absent.
- [ ] **Step 3: Implement the shared frame compositor.** Render the proper world ID through `rw_hyr_world_render_with_assets`; draw menu, hub/map, combat HUD, pause, inventory, room-clear and ending overlays with GDI; present the completed DIBSection in WM_PAINT.
- [ ] **Step 4: Implement the fixed-step game loop and inputs.** Use QueryPerformanceCounter accumulation at 120 Hz; map keys/mouse to existing semantic actions; drive campaign room entry, duel stepping, health sync, potions, rewards, room return and retry; never move authoritative roots.
- [ ] **Step 5: Implement capture and self-test.** F12 saves the presented backbuffer; `--capture-all` renders the eight defined scenes using the same frame compositor; `--self-test` checks campaign/duel initialization, room rejection and a valid tick.
- [ ] **Step 6: Register Windows CTest smoke tests and run the full Windows build.** Expected: all core/render tests plus host self-test/capture validator pass; eight 1280×720 BMPs and a manifest are produced.
- [ ] **Step 7: Commit.** `feat: add native Rift Warden desktop host`.

### Task 3: Evidence, packaging and integration handoff

**Files:**
- Modify: `README.md`
- Modify: `docs/DEVELOPMENT_STATUS.md`
- Modify: `docs/PRODUCTION_PIPELINE.md`
- Create: `docs/DESKTOP_HOST_AND_CAPTURE.md`

**Interfaces:**
- Consumes: the native executable, CLI, Windows workflow and captured-artifact contract from Task 2.
- Produces: reproducible build/run/capture instructions and explicit integration ownership.

- [ ] **Step 1: Document build and launch.** Include exact CMake configure/build/CTest commands, the interactive launch command, controls, F12 capture, and `--capture-all`.
- [ ] **Step 2: Document actual cross-repository use.** HopeYouRise is the real renderer dependency; Reaper remains a validation/policy handoff; Builder-UPT/Pytyliki receive build/benchmark evidence; DAK remains the later standalone-app integration target; VentuSample remains the only audio owner; DIND/Noi are not claimed as completed exports/reviews; Suno remains unused.
- [ ] **Step 3: Update the production boundary.** Clearly distinguish the new playable blockout host from remaining art, animation, save system, controller remapping, audio and DAK packaging gates.
- [ ] **Step 4: Commit.** `docs: document native host and frame capture`.

---

## Execution Notes

- Work on `feat/native-win32-host-capture`, based on the existing campaign/rendering increment. Do not write to `main` or merge the existing campaign PR as part of this task.
- The current sandbox cannot resolve GitHub from a local shell; use the connected GitHub repository APIs for branch commits and Windows GitHub Actions for authoritative build verification. Do not claim a local build.
- Do not call the generated menu/character concept mockups screenshots. Only the Windows executable's saved render target is evidence.
