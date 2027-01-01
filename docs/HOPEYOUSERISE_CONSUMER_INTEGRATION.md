# RIFT WARDEN consumer integration boundary

Status: consumer-side integration note for DAK workstream `feat/rift-warden-workstream`.

RIFT WARDEN is a separate game. It consumes HopeYouRise as a reusable runtime; this document does not add boss, arena, attack, damage, phase or balance rules to the engine.

## Ownership

- DAK owns the shipping executable, device/window lifecycle, host scheduling, input device normalization, render-surface presentation and packaging.
- HopeYouRise owns reusable deterministic simulation support, generic animation/event/input/AI/particle primitives, 3D math and software rasterization.
- Reaper owns policy validation and command admission. It does not confirm hits or apply damage.
- RIFT WARDEN owns the locked-root duel, combat state machine, all boss attacks, hit confirmation, damage, phase transitions, counter windows, combo rules and game balance.
- Audio content and DSP authoring remain outside HopeYouRise and are produced in VentuSample.

## APIs selected for the vertical slice

| Need | HopeYouRise API | Consumer responsibility |
| --- | --- | --- |
| Device events | hyr_input.h: HyrInputSystem, hyr_input_submit, hyr_input_consume_tick | Map host device IDs and controls to the game's action-bit contract. Preserve device generation and sequence ordering. |
| 3D transforms and projection | hyr_render_plus.h: hyr3d_mat4_multiply, hyr3d_mat4_transform | Compose camera, model and projection matrices in the presentation layer. |
| Frustum/visibility | hyr3d_frustum_extract, hyr3d_aabb_visible | Cull decorative meshes only; never use visibility to decide combat outcomes. |
| Triangle preparation | hyr3d_clip_triangle, hyr3d_perspective_interpolate | Clip and interpolate visual triangles before rasterization. |
| Depth/raster | hyr3d_depth24_test_and_write, hyr3d_raster_triangle | Produce the CPU-rendered 3D color/depth surface used by the DAK host. |
| Material lighting | hyr3d_tangent_basis, hyr3d_ggx_lighting, hyr3d_tonemap_aces | Evaluate game presentation materials and map HDR values for the display surface. |
| Animation clips | hyr_animation.h: hyr_anim_clip_validate, hyr_anim_advance | Advance visual animation by authoritative ticks and translate frame events into presentation cues. |
| Visual effects | hyr_particles.h | Emit and update visual particles from confirmed game events. |
| Event routing | hyr_event_bus.h | Route confirmed combat results to camera, animation, HUD and VFX consumers. |
| Optional utility AI | hyr_ai.h | May score legal boss choices; the game's phase machine remains authoritative and deterministic. |

## Important non-goals

- hyr_combat.h provides a generic fighter/move model with 2D Q16 positions and hit/hurt geometry. It is not a drop-in authoritative 3D fixed-duel module. RIFT WARDEN keeps its own game-domain state machine.
- hyr_camera_rig.h is a 2D framing/zoom/shake rig. The 3D over-shoulder camera director is game presentation code; do not describe this API as a full 3D camera system.
- hyr_physics3d is optional and Jolt-backed only when enabled. Locked player/boss roots do not require dynamic rigid-body locomotion. It may be considered for non-authoritative debris later.
- Vulkan and Direct3D 12 compute paths elsewhere in DAK are not a production graphics renderer. The current verified HopeYouRise 3D path is the CPU rasterizer in hyr_render_plus.h.

## Determinism contract

1. The host submits normalized inputs with monotonic per-device sequence numbers and simulation ticks.
2. DAK consumes the input frame at the simulation tick and maps the highest-priority pressed command into the RIFT WARDEN action queue.
3. The game advances at 120 Hz regardless of render frame rate.
4. The player's and Warden's root positions remain fixed at (0,0,0) and (0,0,-4.5m).
5. The game emits confirmed semantic events only after its own timing and contact validation.
6. Animation, camera, HUD, audio and VFX consume events but cannot mutate combat health, phase, timer or root state.
7. Replay/state hashing includes all authoritative fields and ordered queued input.

## Integration validation

The DAK consumer builds HopeYouRise at a pinned commit and adds a thin adapter around hyr_input.h. The adapter tests verify:
- device generation and event submission flow into the tick-consumed frame;
- normalized action bits are mapped into RIFT WARDEN commands;
- command priority remains Counter, Parry, Shift, Strike, then stance spacing;
- no position-writing or audio API is introduced into the engine boundary.

This is an integration contract, not a claim that the full 3D host, production renderer, production art or animation rig is finished.
