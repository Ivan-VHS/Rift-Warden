# RIFT WARDEN — Fixed-Root Animation and Pose Plan v1

## Ownership

Rift Warden owns the player and boss animation state mapping. HopeYouRise supplies reusable animation clip and event primitives. Kungen is a movement/pose-authoring reference. No engine or reference project may move the authoritative game roots.

## Allowed body channels

The current C17 state exposes torso twist, shoulder dip, head lean and weight-shift pose channels. Production clips should author those channels around the locked stance:

- idle / breathing / guard-ready;
- high, thrust, sweep, projectile and unblockable telegraph silhouettes;
- Slip Shift, Pivot Shift and Rift Shift body evasions;
- parry contact, perfect parry and counter commitment;
- strike startup, three-hit combo and recovery;
- player hit, Warden hit, stagger and defeat;
- phase-transition poses and final-strike resolution.

## Root and timing rules

1. Player root remains (0, 0, 0); Warden root remains (0, 0, -4.5 m).
2. Animation advances from authoritative simulation ticks or confirmed presentation events.
3. Root motion is disabled for both combatants.
4. Pose values are clamped/validated before they reach the renderer.
5. Animation events may request camera, VFX or audio cues; they cannot confirm a hit or change health.
6. Any anticipation, recoil or weight shift is a body-pose change, not locomotion.

## Acceptance

- Root transforms remain byte-identical across an animation-only replay.
- All telegraphs have distinct readable silhouettes.
- Perfect and ordinary defense have visibly distinguishable feedback.
- The same input/tick stream produces the same pose-event sequence.
- No animation clip contains a root-translation track that can affect gameplay.
