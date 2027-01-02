# Development status — 2027-01-02

## Gameplay and campaign

- Deterministic 120 Hz C17 fixed-duel core and bounded input queue.
- Three boss phases, telegraph/active/recovery states, sequenced attacks, adaptive timing and rage.
- Strike startup/combo, perfect/normal parry, Slip, Pivot, Rift Shift and Counter timing.
- Fixed player/Warden world roots with presentation-only stance/pose channels.
- Seven-room campaign, separate The Last Hearth home hub, room unlocks, first-clear seals/rewards, replay protection and completion state.
- Blacksmith weapon/armour upgrades, merchant potions and paid rest.
- Room-specific guardian attack profiles and campaign/duel synchronization.
- Reaper project/content/policy validation fixtures.
- Authored OBJ/MTL arena, challenger and Warden assets with a HopeYouRise perspective renderer, MTL materials and phase/room styling.
- Companion 16-image indexed-BMP concept-art archive is distributed separately at `assets/runtime_art_v1.zip`. CMake extracts it when present. When absent, the renderer uses its procedural fallback; the authored 3D models remain available.

## Native Windows host

- Standalone `rift_warden.exe` built as a Win32 GUI app; no browser, Electron, SDL or third-party window dependency.
- Resizable native window with a shared top-down 1280×720 32-bit DIBSection; HopeYouRise renders the 3D scene, GDI adds the UI and the same completed frame is presented by the window and saved by capture commands.
- QueryPerformanceCounter accumulator advances authoritative combat at 120 Hz independently of display cadence.
- Main menu, Last Hearth, room map, combat HUD, pause, inventory/equipment/service screens, room-clear, player-down and campaign-ending screens.
- Keyboard/mouse action mapping, F12 current-frame capture, `--self-test` and `--capture-all` are documented in `docs/DESKTOP_HOST_AND_CAPTURE.md`.
- Oblique duel camera keeps both fixed-root combatants visible past the arena entrance geometry.
- Static MSVC CRT is used for the standalone Windows bundle.

## Verification status

The native host was fully verified on the current campaign base at code commit `4b857e102388137f7a3f53c4bd074f9a17b2d42a4548da8cb25d08ed5e7714ca` by Windows GitHub Actions:
- Windows x64 CMake configure and full build succeeded.
- 9/9 CTest tests passed, including combat, campaign, HopeYouRise input/world renderer, runtime-art catalog, visual mesh, arena geometry and desktop self-test.
- App `--self-test` passed.
- `--capture-all` opened a real Win32 window and captured eight distinct 1280×720×32 BMP frames through the visible app's shared frame compositor.
- The smoke validator confirmed BMP format, dimensions, bit depth, uniqueness, manifest and build SHA.
- Both the standalone app bundle and screenshot archive were uploaded.
- Packaged executable imported only USER32, GDI32, SHELL32 and KERNEL32; no Visual C++ Redistributable DLL was required.

The host branch is based on campaign commit `77ad9fede0a9ca03c616db29ff49b3ee4693294cc13b58e7e5edde471e20c5a4`. The successful Windows run includes all application/source changes through the code commit above; later commits on this branch only update implementation documentation and project status.

Automated captures are deterministic menu/hub/combat/result screen-state fixtures, not a human-driven campaign playthrough. In interactive play, F12 captures the exact current frame.

## PBR graphics expansion — 2027-01-02

- Pinned HopeYouRise to the C17 PBR material surface branch after its dedicated Linux + Windows conformance workflow passed.
- Added bounded multi-light GGX surface evaluation, ambient/AO, emissive, clearcoat and ACES output to HopeYouRise.
- OBJ import now generates area-weighted smooth vertex normals; mesh rendering transforms normals with the inverse-transpose world matrix.
- MTL preserves `Kd` / `Ns` and adds `Pr`, `Pm`, `Pao`, `Ke`, `d` / `Tr`, `Pc` / `Pcr` and double-sided metadata.
- Arena, challenger and Warden materials now have independently tuned stone, iron, gold, leather, wood, ember and ice response.
- Rift Warden render style supplies per-object camera and ambient profiles plus a multi-light environment. The renderer uses smooth-normal Gouraud PBR and perspective-correct colour interpolation.
- Added regression coverage for MTL properties, imported normals and pixel-different polished gold vs rough dielectric response.
- Reaper adds a versioned semantic material/primitive/LOD descriptor policy; its current CI verifies these source files with the native C17 lexer, not yet the full Reaper parser/type checker or runtime lowering.

## Graphics verification

- HopeYouRise PBR evaluator workflow passed on Linux and Windows: https://github.com/Ivan-VHS/HopeYouRise/actions/runs/53317734710
- Reaper semantic graphics native lexer workflow passed: https://github.com/Ivan-VHS/Reaper/actions/runs/53317964781
- Rift Warden Windows x64 build, 9/9 CTest, app self-test, 8-frame capture validation and standalone packaging passed: https://github.com/Ivan-VHS/Rift-Warden/actions/runs/53318320529
- Verified build SHA: `28f79e94b40ae8bee694b1de7a0556b08fd56f95027482549fcd1f73f918baa9`.

## PBR roadmap not yet implemented

- Per-pixel interpolation of world position, normals, tangents, UV and material IDs; per-pixel normal mapping.
- KTX2/Basis import, sRGB/linear texture resources, ORM/normal/emissive maps and mip streaming.
- Shadow maps, contact shadows, IBL, SSR, volumetric lighting and transparent blend queue.
- True adaptive tessellation, silhouette displacement, physically based cloth/skin/SSS.
- Vulkan/D3D12 dispatch, GPU frame graph, neural reconstruction/denoising or ray tracing.

The EIP-Ω document supplies the broader target architecture; these future stages remain plans until each has an implemented API, tested backend and real in-game capture. The current output is a materially richer low-poly vertical slice, not final AAA artwork.

## Cross-repository boundaries

- HopeYouRise provides reusable runtime and software 3D rasterization. Rift Warden owns all game-domain combat/campaign state.
- Reaper remains the project/content/policy validator, not the renderer or damage authority.
- VentuSample remains the audio authoring/mix owner. No Suno material is used.
- DIND and Noi handoff manifests exist for future cinematic/look-development production; no final video export or review is claimed.
- Builder-UPT and Pytyliki handoff plans define future reproducible packaging and performance measurement; no target-hardware performance certification is claimed.
- DAK remains a later user-space launch/package integration target. The game's source and standalone executable stay in this repository.

## Remaining production gates

- Replace the current low-poly presentation with final high-resolution environment/character assets, PBR materials and lighting.
- Add skinned character rigs, authored combat/reaction animations, boss-specific VFX and camera polish.
- Bundle and integrate the separate runtime concept-art archive or replace its plates with final game-ready art.
- Add room collision geometry, persistent save/load and recovery.
- Finish remappable controls, gamepad navigation, accessibility/options and fuller NPC dialogue/interactions.
- Author and integrate final music/SFX through VentuSample.
- Profile on target hardware, version the release and only then complete DAK user-space integration.

The current build is a real, runnable native low-poly vertical slice, not a finished commercial-quality release.
