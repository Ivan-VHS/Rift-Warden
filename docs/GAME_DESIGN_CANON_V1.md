# RIFT WARDEN — Game Design Canon v1

**Project identity:** third-person, fixed-arena medieval-fantasy boss duel.  
**Arena:** Court of Unfinished Stories.  
**Central opponent:** the ancient Rift Warden, guardian of a wounded rift.  
**Player framing:** camera stays behind the player, looking toward the boss.

## 1. Fantasy and tone

A dark fairy-tale world with heavy medieval silhouettes, gothic architecture, grotesque details, strange beauty and dry black humour. The world can be unsettling without becoming grimly humourless. The Warden is a monumental ancient knight whose armour is split by a restrained rift-light.

The tone may take broad inspiration from whimsical dark fantasy and irreverent fairy-tale storytelling. Do not reproduce protected characters, named worlds, dialogue, music or distinctive assets from reference works.

## 2. The encounter

One arena, one opponent, one continuous duel. The player does not roam, run, jump, roll or navigate a world map. Both combatants are anchored to authored root positions:

- Player: (0, 0, 0) metres.
- Rift Warden: (0, 0, -4.5) metres.

The player's apparent evasion is expressed through authored torso, shoulder, head and weight-shift channels. WASD changes a bounded stance/spacing bias only; it must never write to the world-space root.

## 3. Combat verbs

- **STRIKE** — timed attack with a 200 ms startup and a short combo chain.
- **PARRY** — normal 220 ms defensive window; the first 140 ms is the perfect band.
- **SHIFT** — body-level evasion whose correct form is contextual: Slip, Pivot or Rift.
- **COUNTER** — punish available only after a perfect defense and during the 450–650 ms counter window.

Priority for simultaneously queued actions is Counter, Parry, Shift, Strike, then stance-spacing input. Input is bounded to three ticks. The 120 Hz simulation remains authoritative even when presentation runs at a different frame rate.

## 4. Three encounter phases

### I — The Examination

The Warden tests whether the player can read honest physical tells. The opening vocabulary is Bell Strike, Iron Verdict and Broken Crown. Telegraph, active and recovery states must be distinguishable by silhouette, pose and timing.

### II — The Fracture

The armour begins to split and the Warden introduces delayed or sequenced pressure: Double Ruin, Rift Echo and Hollow Bell. The player must read the complete sequence rather than react only to the first movement.

### III — The Last Warden

The duel becomes more deliberate and severe. King's Measure, Empty Guard and Final Silence test patience and the ability to distinguish a genuine opening from a bait. The last phase must remain readable; difficulty comes from timing and commitment, not invisible hit rules.

## 5. Final sequence

The intended finishing sequence is **Perfect Shift → Perfect Parry → Final Strike**. It is a clear authored encounter payoff. The sequence is not a cinematic override of game state: each step must be confirmed by the combat authority, then presentation reacts to its events.

## 6. Presentation rules

- Keep the player visible from behind in the principal gameplay framing.
- Keep the Warden opposite the player and legible against the arena.
- Camera reframing, zoom, limited yaw, hit response and cinematic close-ups may change presentation but never combat coordinates.
- Boss telegraphs must remain readable at every supported camera distance.
- VFX may decorate confirmed events only; they do not decide hit, damage, parry or phase outcomes.
- The user interface should communicate phase, health, action availability and timing state without obscuring the opponent.

## 7. Excluded identity drift

The following are explicitly outside this project's identity and must not be reintroduced as core mechanics:

- science-fiction, orbital or space-combat framing;
- tethers or grappling lines as core combat mechanics;
- orbital/phase-pulse attack systems;
- resonant shields or similar sci-fi defensive systems;
- open-world movement or free-roaming player locomotion.

## 8. Canon authority

The C17 game core owns simulation outcomes. Reaper validates input/configuration policy. HopeYouRise supplies reusable runtime primitives. DAK owns the native host. Camera, animation, audio and VFX are consumers of confirmed game events.
