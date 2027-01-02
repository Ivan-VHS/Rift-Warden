# Development status — 2027-01-01

## Existing fixed-duel slice

- Deterministic 120 Hz C17 combat core and bounded input queue.
- Three Warden phases, telegraph/active/recovery states, sequenced attacks, adaptive timing and rage.
- Strike startup and combo chain; perfect/normal parry distinction; Slip/Pivot/Rift Shift; Counter window.
- Root-lock validation and body-pose motion channels.
- Headless combat and HopeYouRise input-adapter test sources.
- Versioned arena, boss-attack, combat and input profiles.
- Reaper policy and assertion fixtures; pinned HopeYouRise dependency configuration.

## Added playable-systems increment

- Seven-room linear campaign plus a separate The Last Hearth home hub.
- Campaign state machine with room unlocks, first-clear seals/rewards, replay-without-duplicate-payout and completion state.
- Hub service visits, paid rest, weapon/armour upgrades and purchasable potions.
- Weapon and armour levels feed bounded damage and damage-reduction modifiers into the fixed-duel config.
- Each room selects a room-specific guardian attack pattern across all three phases.
- Game-session orchestrator connects room entry, duel stepping, health sync, potions, clear rewards, player-down and return-to-hub.
- Fifteen cinematic 3D concept records and a concept reference asset manifest.
- HopeYouRise 3D render path with authored OBJ arena, hero and Warden meshes, perspective camera, MTL materials, room/phase styling, concept backplates, NPC/character portraits and combat HUD.
- Runtime concept pack prepared as 16 indexed BMP images (15 concepts plus menu key art), with CRC-checked archive and exact CMake install target `assets/runtime_art_v1.zip`; archive is distributed separately from the current Git branch.
- Reaper project entrypoint, campaign/content validation and project assertions.
- Cinematic, audio, look-development, build and benchmark handoff manifests for the relevant portfolio tools.

## Validation boundary

Source and test targets are committed to the feature branch and the pull request is open. The latest GitHub Actions run for the branch passed the standalone C17 and HopeYouRise integration jobs. The runtime-art ZIP has been generated and validated locally; it must be placed at `assets/runtime_art_v1.zip` in a clone before building with the full 16-image catalog. The authored OBJ meshes are low-poly production geometry, not final skinned rigs or animation clips. DIND, Noi and VentuSample handoff manifests define production inputs; final video and audio exports have not been generated.

## Remaining production gates

- Run and fix all CMake/CTest and Reaper workflow checks.
- Replace blockout geometry with reviewed room meshes, collision proxies, PBR materials and final lighting.
- Add skinned player/guardian rigs, authored combat animation, hit reactions, facial/voice work and boss-specific VFX.
- Implement fully navigable hub/room UI, key rebinding, gamepad UX, pause/options/accessibility and feedback states.
- Add robust persistent save/load and recovery handling.
- Author/export actual music and SFX through VentuSample; no Suno-generated material is included.
- Render the cinematic sequences through DIND and review the result through Noi.
- Measure performance on target hosts with Pytyliki and package a reproducible release through Builder-UPT.
- Integrate the accepted standalone game into DAK user space only after the full game passes its release gates.
