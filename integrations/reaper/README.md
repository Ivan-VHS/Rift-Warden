# RIFT WARDEN Reaper Policy

This package is the Reaper-owned configuration and action-admission contract for RIFT WARDEN.

Reaper does not simulate the duel, authoritatively confirm contact, calculate damage or change health. The C17 game runtime remains the only authority for those outcomes.

## What the policy validates

- Fixed 120 Hz timing profile and three-frame input buffer.
- Player and Warden root anchors at (0,0,0) and (0,0,-4.5m).
- Perfect and normal parry, perfect shift, counter and strike-startup windows.
- Attack timeline bounds and consistency between unblockable flags and attack shape.
- Shift variant matching for high, thrust, sweep, projectile and unblockable attacks.
- Legal fixed-duel actions and forbidden locomotion actions.
- Boss phase and health-band consistency.

## Files

- `RiftWarden.rpr` — project entry point composing campaign content and the duel policy.
- `campaign_content.rpr` — seven-room, fifteen-concept content contract.
- `campaign_content_tests.rpr` — content contract assertion source.
- `project_tests.rpr` — project composition assertion source.
- `fixed_duel_policy.rpr` and `fixed_duel_policy_tests.rpr` — combat policy and assertion source.

## Current validation boundary

The repository's current Reaper checkout contains Reaper-authored `.rpr` source, including `reaper/cli.rpr`, but it does not expose the former Python `reaper.__main__` entry point. The Rift Warden workflow therefore performs a static project-contract check: it validates import targets, balanced source delimiters, declared counts and the required assertions. It does **not** claim to parse or execute `.rpr` programs.

The full Reaper language parser/VM execution remains a separate acceptance gate once a supported standalone/native Reaper CLI is available to CI. The `.rpr` files remain the canonical policy source and must not be replaced with Python copies.
