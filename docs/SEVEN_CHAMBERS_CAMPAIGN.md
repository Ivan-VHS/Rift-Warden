# Rift Warden — The Seven Seals of the Last Hearth

## Game shape

Rift Warden remains a melee-first, fixed-arena dark-fantasy boss-fight game. The campaign adds seven combat rooms plus a separate home hub, The Last Hearth. It does not convert the project into a free-roaming action RPG: the player and boss keep their fixed world roots while spacing, shifts and body-pose channels communicate movement.

Core loop: return to The Last Hearth -> prepare and upgrade -> choose an unlocked chamber -> fight its guardian -> earn a seal and coins -> return to the hub -> unlock the next chamber.

## Simple story

The abbey bell has stopped ringing. A small Rift has opened beneath the ruined abbey and begins taking harmless but unsettling things from the village: first shadows, then names, then the baker's sense of direction. The Guide asks a new oath-bearer to recover seven seals from the chambers around the abbey. The seals open the Last Gate, where the former Keeper—the Rift Warden—still holds the breach shut. Defeating him releases the old oath and closes the Rift. The ending is hopeful, clear and lightly comic.

## Home hub — The Last Hearth

The Last Hearth is a compact manor/abbey hub, separate from the seven chambers. It has a map table, quest board, rest point, armoursmith, merchant and archive. Hub services are deliberately small and readable:
- Guide: explains the next room and recaps the story.
- Blacksmith: buys weapon and armour upgrades.
- Merchant: sells healing potions.
- Archive: reveals concise lore notes.
- Hearth: restores health for a coin cost.

No hub service can alter the authoritative duel state directly; it configures the next duel or applies a bounded potion to the live duel state.

## Seven rooms

| # | Room | Guardian | Main teaching beat | First-clear reward |
|---:|---|---|---|---:|
| 1 | Bellfoundry Steps | The Bell-Ringer | Read a high tell; learn Parry and Counter | 100 coins + Ember Seal |
| 2 | Ash Orchard | The Ash Matron | Delayed sweep; Pivot response | 125 coins + Root Seal |
| 3 | Drowned Gallery | The Drowned Knight | Echo tell; calm spacing | 150 coins + Tide Seal |
| 4 | Tollkeeper's Causeway | The Tollkeeper | Ignore bait; punish recovery | 175 coins + Iron Seal |
| 5 | Chapel of Knotted Vows | The Vow-Eater | Perfect defence and Counter timing | 200 coins + Glass Seal |
| 6 | Crownless Court | The Crownless Regent | Multi-hit sequence and phase awareness | 225 coins + Crown Seal |
| 7 | The Last Gate | RIFT WARDEN | Three-phase final duel; close the Rift | 400 coins + Last Seal |

The campaign state enforces linear unlocks. Each chamber also selects a distinct guardian attack profile across the three boss phases. Cleared chambers may be replayed, but their first-clear rewards are not duplicated.

## Gameplay systems in this increment

- Deterministic 120 Hz duel remains the only authority for health, timing, damage, phase changes and hit confirmation.
- Weapon upgrades increase player outgoing damage by a bounded permille multiplier.
- Armour upgrades reduce incoming damage by a bounded permille amount.
- Potions restore up to 300 health during an active duel.
- Paid rest at The Last Hearth restores the campaign health value.
- A field-by-field campaign hash avoids hashing compiler padding.
- Room-entry, duel-start, potion, clear, purchase, rest and campaign-completion events are versioned in the campaign state.
- A game-session layer runs the hub-to-duel-to-reward loop and reports room-cleared, player-down and campaign-complete transitions.

## Fifteen concept references

1. The Last Hearth — home hub.
2. Bellfoundry Steps — room I.
3. Ash Orchard — room II.
4. Drowned Gallery — room III.
5. Tollkeeper's Causeway — room IV.
6. Oath-Bound Duelist — player silhouette.
7. The Forge Companion — hub NPC.
8. The Witch Chronicler — hub NPC.
9. The Hooded Cartographer — hub NPC.
10. Hearth-Crest Messenger — heraldic motif.
11. Chapel of Knotted Vows — room V.
12. Crownless Court — room VI.
13. The Last Gate — room VII.
14. Rift Warden — final boss.
15. Dawn After the Rift — ending image.

The concept images are visual direction references, not rigged meshes, production PBR texture sets or finished animation assets. Their identifiers and planned file paths are held in data/concepts.v1.json and integrations/reaper/campaign_content.rpr.

## Technical ownership across the Git portfolio

| Repository | Rift Warden contribution | Boundary |
|---|---|---|
| Rift-Warden | Campaign, combat, levels, narrative, art manifest and game tests | Sole game-domain authority |
| HopeYouRise | Deterministic runtime, 3D math/raster primitives, input and presentation events | Reusable engine only |
| Reaper | .rpr project entrypoint, content validation and combat-policy tests | Policy/content validation; no damage authority |
| DIND | Shot list, storyboard and cinematic handoff contract | No second renderer or audio engine |
| Noi | Visual look-development review and reference playback | Review only; no game state |
| VentuSample | Future authored music/SFX and PCM cue production | No Suno assets; no duplicate audio authority |
| DAK | Future standalone desktop host/package integration | User-space app only, after game acceptance |
| Builder-UPT | Reproducible build and package plan | Build evidence, no gameplay logic |
| SAM | PR/evidence traceability and merge review | Delivery control only |
| Pytyliki | Performance measurement harness reference | No performance claims without measured runs |
| OPlague | Optional HID/device compatibility evidence | No device certification claimed |
| Kaskad | Numeric/determinism review reference | No second simulation authority |
| Potreby | Combat-pattern comparison only | Separate game; no content merge |
| Kungen | Martial movement reference | Reference only; fixed-root rules remain |

Unrelated repositories are not copied into the game merely to claim portfolio coverage. Each integration must have an owned, testable boundary.

## Current delivery boundary

This increment adds the campaign state machine, equipment modifiers, seven-room content manifest, fifteen concept records, Reaper composition and regression sources. It does not yet provide a production 3D host executable, rigged character meshes, final animation clips, full NPC dialogue implementation, save-file I/O, controller remapping UI, final mix, or DAK package. Those are explicit next acceptance gates, not implied completed features.
