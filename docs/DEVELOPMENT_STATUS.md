# Development status — 2027-01-02

## Gameplay and campaign

- Deterministic 120 Hz C17 fixed-duel core and bounded input queue.
- Three boss phases, telegraph/active/recovery states, sequenced attacks, adaptive timing and rage.
- Strike startup and combo chain; perfect/normal parry distinction; Slip, Pivot, Rift Shift and Counter timing.
- Fixed player/Warden world roots with presentation-only stance/pose channels.
- Seven-room linear campaign, separate Last Hearth hub, room unlocks, first-clear seals/rewards, replay protection and campaign completion.
- Blacksmith weapon/armour upgrades, merchant potions and paid rest.
- Room-specific guardian attack profiles, campaign health/reward synchronization and result states.
- Reaper policy/project fixtures and validation sources.

## Native Windows host

- Standalone `rift_warden.exe` built as a Win32 GUI application; no browser, Electron, SDL or third-party window dependency.
- Resizable native window, shared top-down 1280×720 32-bit DIBSection, GDI UI/presentation and F12 current-frame screenshot capture.
- QueryPerformanceCounter accumulator advances the authoritative simulation at 120 Hz; display rendering is paced separately.
- Main menu, Last Hearth, room map, combat HUD, pause, inventory/equipment/service screens, room-clear, player-down and campaign-ending screens.
- Keyboard and mouse control mapping documented in `docs/DESKTOP_HOST_AND_CAPTURE.md`.
- HopeYouRise software 3D renderer consumes the committed arena/challenger/Warden OBJ/MTL models. The duel camera is angled to keep the fixed-root combat lane visible past the arena entrance geometry.
- Optional runtime concept-art pack is not bundled: the capture manifest currently reports `runtime_art_ready: false`. Authored OBJ/MTL model readiness is reported separately as `world_assets_ready`.

## Verification baseline

At commit `aa1ee7ec1953054c374dabb8f3f86b869fe35ced5290431680c64f9e18d23b8a`, Windows GitHub Actions completed successfully:
- native x64 Windows CMake configure and full build;
- 9/9 CTest tests passed (fixed duel, seven-room campaign, HopeYouRise input/world renderer, runtime-art catalog, mesh renderer, visual mesh, arena geometry and desktop self-test);
- the app's `--self-test` passed;
- `--capture-all` opened a native Win32 window, presented the same frame compositor used in interactive play, and captured eight deterministic screen-state fixtures;
- all eight 1280×720 32-bit BMP files passed signature, size, format, uniqueness and build-SHA manifest validation;
- a standalone Windows x64 app bundle and the frame-capture archive were both uploaded as GitHub Actions artifacts;
- the packaged executable uses the static MSVC runtime. Its PE import table contains only USER32, GDI32, SHELL32 and KERNEL32; no Visual C++ Redistributable DLL is required by the executable.

The frame set is genuine output from the running native executable and its HopeYouRise renderer, but the batch capture uses deterministic menu/hub/combat/result fixtures rather than a human-driven playthrough. F12 captures the exact current frame during interactive play.

## Cross-repository boundaries

- HopeYouRise is consumed as the reusable runtime/3D software rasterizer; Rift Warden retains ownership of all game rules and combat authority.
- Reaper remains a project/content/policy validation integration, not the renderer or damage authority.
- VentuSample remains the intended authoring/mix owner for final game audio; no Suno material is used.
- DIND and Noi handoff manifests exist for future cinematic/look-development production; no final video export or review is claimed.
- Builder-UPT and Pytyliki handoff plans define future reproducible packaging and performance measurement; no performance certification is claimed.
- DAK remains a later user-space launch/package integration target. The game's source and standalone executable remain in this repository.

## Remaining production gates

- Replace the current low-poly/blockout look with reviewed final environment/character assets, PBR materials, final lighting and room collision meshes.
- Add skinned character rigs, authored attack/defence/reaction animation, boss-specific VFX and more readable camera choreography.
- Bundle the optional indexed-BMP concept-art runtime pack or replace it with final integrated art assets.
- Implement durable save/load, recovery and user settings persistence.
- Finish key remapping, gamepad navigation, accessibility/options and richer NPC dialogue/interaction.
- Author and integrate final music/SFX through VentuSample, then mix and verify them in-game.
- Benchmark and profile on target hardware, package/version the release, and only then complete DAK user-space integration.

The current game is a real, runnable native blockout/vertical slice. It is not yet a finished commercial-quality release.
