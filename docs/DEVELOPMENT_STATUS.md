# Development status — 2027-01-01

## Existing fixed-duel slice

- Deterministic 120 Hz C17 combat core and bounded input queue.
- Three Warden phases, telegraph/active/recovery states, sequenced attacks, adaptive timing and rage.
- Strike startup and combo chain; perfect/normal parry distinction; Slip/Pivot/Rift Shift; Counter window.
- Root-lock validation and body-pose motion channels.
- Headless combat and HopeYouRise input-adapter test sources.
- Versioned arena, boss-attack, combat and input profiles.
- Reaper policy and assertion fixtures; pinned HopeYouRise dependency configuration.

## Added campaign increment

- Seven-room linear campaign plus a separate The Last Hearth home hub.
- Campaign state machine with room unlocks, first-clear seals/rewards, replay-without-duplicate-payout and completion state.
- Hub service visits, paid rest, weapon/armour upgrades and purchasable potions.
- Weapon and armour levels feed bounded damage and damage-reduction modifiers into the fixed-duel config.
- Live potion use applies to the active duel state; campaign health can be synchronized from it.
- Versioned campaign JSON, fifteen 3D concept records, concept art direction and Reaper project composition.
- C17 campaign regression test source.

## Validation boundary

The source and test files have been committed to the feature branch. A local build has not been run in this environment. GitHub Actions must confirm the CMake/CTest and Reaper checks before this increment is described as verified. Concept renders are visual references, not finished meshes or a production 3D build.

## Remaining production gates

Production 3D host/presentation, character rigs and authored animation, room geometry/collision, NPC dialogue runtime, save-file persistence, controller/UI integration, final audio, DAK user-space packaging and release qualification remain future implementation gates.
