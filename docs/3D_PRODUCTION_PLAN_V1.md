# RIFT WARDEN — 3D Production Plan v1

## Purpose

Turn the headless fixed-duel foundation into a visible, real-time 3D game slice. A screenshot mock-up or a static concept render is not a playable 3D implementation.

## Verified technical starting point

The current consumer-integration note identifies HopeYouRise's `hyr_render_plus.h` path for 3D matrices, frustum tests, clipping, perspective interpolation, depth, triangle rasterization, GGX lighting and ACES tone mapping. The currently documented path is CPU rasterization; this is not evidence of a production hardware-accelerated renderer. The existing HYR camera rig is 2D, so the over-shoulder 3D camera director belongs to Rift Warden's presentation layer.

The deterministic combat core and the visual scene remain separate. A rendered frame must never become the authority for hit detection, damage, timers or phase changes.

## Work packages

### 3D-0 — Host and frame loop

- Create the native DAK window and render surface.
- Run the simulation at 120 Hz with an accumulator independent of render cadence.
- Handle focus loss, resize, device removal, suspend/resume and bounded input queues.
- Measure frame time and simulation-step time independently.
- Keep a headless mode for CI and deterministic combat regression tests.

**Exit gate:** an actual running executable presents a continuously updated render surface while the authoritative simulation continues on fixed ticks.

### 3D-1 — Greybox arena

Build the Court of Unfinished Stories from visible 3D geometry: duelling floor, distant boundary, architectural ribs, damaged stone, a central rift feature and lighting volumes. Keep the playable composition compact and legible. Do not add exploration routes.

**Exit gate:** perspective, depth ordering, occlusion, floor contact, lighting and readable silhouettes work in a live build.

### 3D-2 — Character assets and rig

Create distinct player and Warden silhouettes, then production meshes, materials, skeletons and animation clips. The hero must read clearly from behind. The Warden's armour and rift cracks must remain readable during telegraph poses.

The interchange format and import pipeline must be selected only after the DAK/HYR loader capability is verified; this plan does not assume an unverified glTF importer or asset loader.

**Exit gate:** both characters are rendered with stable transforms, usable rigs and authored idle/telegraph/attack/recovery/hit/stagger/defeat clips.

### 3D-3 — Camera director

Implement a true perspective over-shoulder camera with a fixed gameplay composition. Allow small authored dolly, zoom and yaw adjustments for readability and phase emphasis. Do not cross to a framing that loses the player-back-to-camera identity during ordinary combat.

**Exit gate:** the boss remains legible, the player remains anchored in frame, and camera movement never affects authoritative simulation.

### 3D-4 — Event-bound presentation

Bind confirmed combat events to animation, impact effects, particles, camera response, HUD and sound cue identifiers. Presentation consumes event records and cannot write back to combat state.

**Exit gate:** a replay of the same authoritative event stream produces the same gameplay outcomes regardless of render frame rate.

### 3D-5 — Production and performance pass

Replace greybox models/materials, optimize draw submissions and visibility, test display scaling and accessibility, and measure CPU/GPU/frame pacing on declared hardware. A CPU rasterizer is acceptable for a prototype gate only if its measured performance meets the agreed target; it is not automatically the final renderer.

## Frame and simulation budgets

- Simulation: 120 Hz; one fixed step is 8.333… ms.
- Presentation target: 60 FPS; one frame is 16.667… ms.
- These are target budgets, not measured performance results.
- Any missed frame or simulation backlog must be reported through telemetry; do not skip authoritative game ticks silently.

## Current state

**Implemented foundation:** combat state machine, fixed roots, timing windows, game data, headless tests and a documented HYR consumer boundary.

**Not yet demonstrated:** native game window, rendered arena, visible player/Warden models, production rigs, 3D camera, event-bound VFX/HUD and end-to-end playable session.

The sequence above is the production path to a real playable slice.
