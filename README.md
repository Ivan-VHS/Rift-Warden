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
- HopeYouRise renders procedural 3D blockout scenes for the hub and seven arenas, including player and Warden silhouettes driven by pose channels.

- Deterministic 120 Hz melee duel: Strike, Parry, Slip, Pivot, Rift Shift and Counter.
- Linear room unlocks, first-clear seals, coins and replay support without duplicate first-clear payouts.
- Weapon upgrades increase outgoing damage; armour upgrades reduce incoming damage.
- Potions restore up to 300 health during a duel; resting at the hub restores health for coins.
- Player and boss world roots remain fixed. Spacing and defence affect body/stance presentation, not world-root translation.

## Architecture

- Rift Warden (C17): authoritative combat, campaign state, damage, health, boss phase, unlocks and rewards.
- HopeYouRise: reusable deterministic runtime, input and 3D math/raster/presentation primitives.
- Reaper (.rpr): project composition, campaign/art manifest validation and combat-policy checks.
- DAK: intended future standalone desktop host/package; the game remains a user-space application.

## Build and test

Requirements: CMake 3.20+, a C17 compiler and Python 3 for build-time assembly of the bundled runtime concept-art archive. Python is not part of the game runtime. For the optional HopeYouRise input adapter, the configured dependency revision is fetched by CMake.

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
python -m reaper --check RiftWarden.rpr
python -m reaper --check integrations/reaper/campaign_content.rpr
python -m reaper --check integrations/reaper/campaign_content_tests.rpr
python -m reaper integrations/reaper/campaign_content_tests.rpr
python -m reaper integrations/reaper/project_tests.rpr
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

The campaign and systems source is an implementation increment, not a claim that a finished commercial 3D game is already shippable. Production 3D host/presentation, finished meshes and rigs, authored animation, room collision geometry, full NPC dialogue runtime, save-file I/O, controller/UI integration, final audio and DAK packaging remain explicit production gates. No Suno-generated material is included.
