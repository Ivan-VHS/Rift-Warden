# RIFT WARDEN — The Seven Seals of the Last Hearth

A melee-first, fixed-arena 3D dark-fantasy boss-fight game. The campaign contains seven combat rooms plus a separate home hub, The Last Hearth. Its visual direction is PARAMOUNT IMAX × FABLE × DARK FANTASY × PRATCHETT: monumental medieval environments, readable duel silhouettes, warm characterful safe spaces and dry fantasy humour.

> Stand Your Ground. Master the Timing. Break the Warden.

## Game structure

The Last Hearth is the home hub with a guide, blacksmith, merchant, archive and rest point. From there the player enters seven chambers in sequence:

1. Bellfoundry Steps — The Bell-Ringer.
2. Ash Orchard — The Ash Matron.
3. Drowned Gallery — The Drowned Knight.
4. Tollkeeper's Causeway — The Tollkeeper.
5. Chapel of Knotted Vows — The Vow-Eater.
6. Crownless Court — The Crownless Regent.
7. The Last Gate — RIFT WARDEN, the Keeper of the Unfinished Gate.

The short story is about recovering seven seals to close a small Rift beneath a ruined abbey. The ending frees the former Keeper and restores the village.

## Gameplay and progression

- One game-session orchestrator connects the home hub, room entry, fixed-duel ticks, health sync, potion use, victory rewards and return-home flow.
- Each of the seven guardians has its own three-phase attack-pattern profile; equipment modifiers affect confirmed damage in the shared combat core.
- HopeYouRise renders the authored arena, hero and Warden OBJ meshes with a perspective camera, room materials, phase tinting, optional concept-art backplates, portraits and combat HUD.

- Deterministic 120 Hz melee duel: Strike, Parry, Slip, Pivot, Rift Shift and Counter.
- Linear room unlocks, first-clear seals, coins and replay support without duplicate first-clear payouts.
- Weapon upgrades increase outgoing damage; armour upgrades reduce incoming damage.
- Potions restore up to 300 health during a duel; resting at the hub restores health for coins.
- Player and boss world roots remain fixed. Spacing and defence affect body/stance presentation, not world-root translation.

## Architecture

- Rift Warden (C17): authoritative combat, campaign state, damage, health, boss phase, unlocks and rewards.
- HopeYouRise: reusable deterministic runtime, input and 3D math/raster/presentation primitives.
- Reaper (.rpr): project composition, campaign/art manifest validation and combat-policy checks.
- Native Win32 host: standalone `rift_warden.exe`, window lifecycle, keyboard/mouse input, 120 Hz simulation pump, GDI presentation and frame capture.
- DAK: future user-space launch/package integration only; the game remains an independently owned application in this repository.

## PBR graphics and material pipeline

RIFT WARDEN now consumes the HopeYouRise C17 material surface evaluator and Reaper semantic graphics policy:

- OBJ triangles receive area-weighted smooth vertex normals; non-uniform model transforms use the inverse-transpose normal matrix.
- MTL continues to support `Kd` / `Ns` and adds `Pr` (roughness), `Pm` (metallic), `Pao` (ambient occlusion), `Ke` (emissive), `d` / `Tr` (opacity) and `Pc` / `Pcr` (clearcoat).
- HopeYouRise clips world-space position and smooth normals in homogeneous clip space, reconstructs both per pixel with reciprocal-w perspective correction, then evaluates up to eight direct GGX lights, ambient/AO response, emissive and clearcoat before ACES tone mapping.
- The imported-mesh path is now per-pixel PBR, not vertex-lit Gouraud shading. The current AO input is the scalar MTL coefficient; tangent-space normal maps, PBR texture sampling, shadow maps, IBL/SSR and a sorted transparency/blend pass remain future work.
- The arena, champion and Warden materials have per-surface roughness and metallic tuning so gold, iron, stone, leather, wood, ember and ice no longer share one diffuse-only response.

Reaper's `games/hope_you_rise/runtime/semantic_graphics.rpr` defines the companion versioned material, semantic primitive, LOD and alpha-sort policy records. The current Reaper CI validates these files with the native C17 lexer; parser/type-checker and runtime lowering remain a later gate.

See [PBR Material Pipeline](docs/PBR_MATERIAL_PIPELINE.md) for the exact ownership and implementation boundary.

## Native Windows desktop application

The repository contains a standalone native Win32 desktop host. The executable opens its own resizable window and uses the same HopeYouRise render target for visible presentation and frame capture.

Build on Windows with Visual Studio 2022 x64:
~~~powershell
cmake -S . -B build/win -A x64 -DCMAKE_BUILD_TYPE=Release -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/win --config Release --parallel
ctest --test-dir build/win -C Release --output-on-failure
.\build\win\Release\rift_warden.exe
~~~

The build copies the arena, challenger and Warden OBJ/MTL resources beside the executable. The companion 16-image runtime concept-art archive is distributed separately; place it at `assets/runtime_art_v1.zip` before configuring to enable all room backplates and portraits. Without it, the renderer uses its built-in procedural backplate fallback while keeping the authored 3D models.

**Controls:** J / left mouse — strike; K / right mouse — parry; Q — slip; E — pivot; Left Shift — Rift Shift; F — counter; R — potion (or rest at the hub); WASD — stance/spacing bias only; I — inventory; Tab — room map; B/M/A — hub services; Enter — confirm; Escape — pause/back; F12 — save the current frame to `screenshots/latest.bmp`.

For a native window and a reproducible capture set:
~~~powershell
.\build\win\Release\rift_warden.exe --self-test
.\build\win\Release\rift_warden.exe --capture-all .\artifacts\rift-warden
~~~

The second command opens a Win32 window, drives the same frame compositor through deterministic menu/hub/combat/inventory/result states, saves eight 1280×720 32-bit BMP files and writes `capture_manifest.json` with the build SHA and asset readiness. These are frames produced by the running executable, not concept illustrations. During normal play F12 captures the current interactive game state.

GitHub Actions publishes `rift-warden-windows-x64` (the executable, assets and required runtime files) and `rift-warden-windows-captures` (the verified frame set).

## Build and test

Requirements: CMake 3.20+ and a C17 compiler. Place the companion runtime-art archive at `assets/runtime_art_v1.zip` to build with all 15 concepts and the menu key art. For the optional HopeYouRise input adapter, the configured dependency revision is fetched by CMake.

Build the standalone core:
~~~sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=OFF -DBUILD_TESTING=ON
cmake --build build/core --parallel
ctest --test-dir build/core --output-on-failure
~~~

Build with the HopeYouRise adapter:
~~~sh
cmake -S . -B build/hyr -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

Validate Reaper source from the repository root:
~~~sh
python3 tools/validate_reaper_contract.py
~~~

## Repository layout

- src/ — C17 combat and campaign runtime.
- include/rift_warden/ — public game contracts.
- data/ — versioned arena, attack, input, campaign and concept profiles.
- integrations/reaper/ — .rpr project/content validation and assertions.
- assets/concepts/ — staging directory for the fifteen concept references; see its README for the companion pack.
- docs/ — campaign, art direction, world renderer, pipeline ownership and status.
- tests/ — deterministic headless combat, input and campaign tests.

## Production boundary

The native desktop application and first playable flow are implemented and Windows-CI verified. The C17 HopeYouRise per-pixel PBR material evaluator and MTL-driven smooth-normal mesh shading are integrated on the current graphics feature branch, pinned to a HopeYouRise revision whose dedicated PBR tests passed on Windows and Linux. The current game is an early low-poly 3D vertical slice: authored OBJ/MTL arena and character meshes render through HopeYouRise, but the separate 16-image concept-art archive is not bundled in the executable package. Finished high-resolution character/environment art, skinned rigs and authored animations, room collision, full NPC dialogue, persistent save/load, remappable/gamepad controls, accessibility, final audio, performance certification and DAK user-space packaging remain explicit production gates. No Suno-generated material is included.
