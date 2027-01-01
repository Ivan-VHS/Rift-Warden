# RIFT WARDEN — Cinematic Shot Plan v1

**Pipeline owner:** DIND for shot/timeline coordination.  
**Game authority:** Rift Warden C17 simulation.  
**Audio owner:** VentuSample.

## Gameplay camera invariant

The primary camera is behind the player and faces the Warden. Cinematic reframing may adjust focal distance, zoom, yaw and composition, but ordinary combat must preserve the player-back-to-camera relationship and keep the boss readable. No shot may move the combatants' authoritative roots.

## Shot sequence

| Beat | Framing | Trigger |
|---|---|---|
| Arena reveal | Slow over-shoulder push that reveals the Court and Warden | Encounter start |
| Examination | Stable medium-wide duel frame; telegraphs remain unobstructed | Phase I |
| First perfect defense | Short controlled push toward the contact line, then settle behind the player | Confirmed perfect parry/shift |
| Fracture reveal | Brief camera emphasis on the Warden's cracked armour, returning to the gameplay axis | Phase II transition event |
| Sequence pressure | Slightly wider framing to show the whole attack silhouette and afterimage | Double Ruin / Rift Echo |
| Last Warden | Tighter but still readable over-shoulder composition; avoid hiding the windup | Phase III |
| Final sequence | Deliberate push only after Perfect Shift → Perfect Parry → Final Strike are confirmed | Final encounter events |
| Resolution | Hold on the arena and defeated Warden; preserve player silhouette | Boss defeated |

## Technical constraints

- Use the game event tick and monotonic sequence as the editorial anchor.
- Do not infer phase or damage from pixels, animation curves or audio peaks.
- Camera shake is presentation-only, bounded and disabled/reduced by accessibility options.
- A shot change cannot advance, pause or reorder the authoritative simulation.
- Audio cues are identifiers/handoffs only; DIND must not duplicate VentuSample DSP or offline rendering.

## Integration source

DIND's motion/timeline authoring and cinematic pipeline are references for shot organisation. The existing DIND-to-VentuSample handoff is a separate interface and must not be mistaken for an in-game live audio session bridge.
