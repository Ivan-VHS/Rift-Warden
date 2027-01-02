# RIFT WARDEN — Combat Presentation Pipeline v1

## Purpose

This module turns confirmed duel state into readable medieval-fantasy combat presentation. It is deliberately not a system monitor, media player, general-purpose desktop shell or independent combat simulator.

The arena remains a fixed 3D boss duel. The player and Warden world roots stay locked at their canonical anchors; body pose, weapon trails, camera response, particles, lighting accents and HUD presentation are consumers of game state only.

## Runtime ownership

\`\`\`text
C17 fixed-duel authority (120 Hz)
        |
        | read-only RwState snapshot + event_mask
        v
Rift Warden presentation mapper
        |
        | RwPresentationFrame (versioned, bounded, allocation-free)
        v
HopeYouRise adapter
   |             |              |
   v             v              v
camera rig    particles    CPU 2D overlay
   |             |              |
   +-------------+--------------+
                 |
                 v
       native game host / frame surface

Reaper validates presentation profiles and the authority boundary.
It does not resolve attacks, confirm contact, change health or simulate the duel.
\`\`\`

## What the first implementation contains

- rw_presentation_build maps a validated RwState into one compact render snapshot.
- Three phase palettes distinguish Examination, Fracture and Last Warden without changing combat values.
- Attack shapes map to distinct visual glyphs: high arc, thrust line, sweep arc, rift projectile, void mark and bait seal.
- Telegraph intensity increases at the actual parry and shift windows already defined by the combat configuration.
- Player/boss health, combo count, sequence position, counter-window progress, rage, echo and defeat cues are exposed to render code.
- rw_hyr_presentation_draw_overlay draws boss/player health bars and the attack glyph using HopeYouRise's bounded 2D line and gradient routines.
- rw_hyr_presentation_draw_rift_ring draws a host-projected annular rift rim with HYR's 3D triangle rasterizer, GGX lighting and ACES tone mapping. The host supplies screen-space center, radii and depth; this is a composable scene accent, not a full arena renderer.
- rw_hyr_presentation_apply routes one-shot confirmed event cues into the HopeYouRise camera rig and bounded particle system. Impact coordinates are supplied by the host after projection; the adapter does not invent world-to-screen positions.
- Reduced-motion and high-contrast presentation options are part of the public C17 contract.

All normalized intensity values use the range 0..1000. Colors use 0xAARRGGBB. The mapper uses caller-owned storage and performs no per-frame heap allocation.

## Visual language

| Duel state | Presentation treatment |
| --- | --- |
| Examination | Cold basalt arena, restrained iron/gold accents, clear neutral telegraphs |
| Fracture | Warmer ember palette, brighter arena seams, stronger impact response |
| Last Warden | Darker arena, pale-gold boss bar, crimson unblockable tell, strongest rift accent |
| High attack | Raised arc glyph, warm edge light |
| Thrust | Narrow line and forward point |
| Sweep | Wide horizontal arc |
| Projectile | Diamond/rift glyph with a trailing line |
| Unblockable | Crossed void mark with a high-contrast red tell |
| Empty Guard | Distinct seal glyph; bait must not resemble a normal attack |
| Perfect defense / counter | Short steel-gold flash and bounded camera response |
| Phase transition / defeat | Larger but finite particle burst and camera cue |

Telegraphs are never hidden under volumetric fog. Color is not the only channel: every attack shape has a distinct geometric cue, and high-contrast mode replaces colored telegraphs with white.

## Timing and authority rules

1. The combat core remains fixed at 120 Hz.
2. Rendering may run at a different frame rate; visual interpolation must not call rw_step.
3. A visual event is derived from event_mask after the authoritative state transition.
4. The renderer may animate pose channels and camera/particle effects, but it may not write to RwState.
5. Hit sparks are shown only after the core reports a hit/counter event. A predicted swing must not display a confirmed hit.
6. The host supplies projected screen-space impact positions to the particle adapter.
7. The root-anchor invariants and body-only dodge design remain unchanged.

## HopeYouRise mapping

The adapter uses APIs present in the pinned HopeYouRise runtime:

- hyr_camera_rig_shake for bounded, seeded camera response.
- hyr_particles_emit for small deterministic bursts.
- hyr2d_fill_gradient_v for health bars.
- hyr2d_line_aa for attack telegraph geometry.
- hyr3d_raster_triangle, hyr3d_ggx_lighting and hyr3d_tonemap_aces for the projected rift rim.

HopeYouRise also exposes 3D clipping, depth rasterization, GGX lighting, ACES tone mapping, material descriptors and render techniques for a later host-owned scene pass. The current RIFT WARDEN adapter does not claim a finished hardware GPU/Vulkan backend or production PBR character renderer. The existing HYR CPU reference path remains the baseline that can be built and tested without inventing a new renderer contract.

## Reaper policy

integrations/reaper/fixed_duel_policy.rpr now validates a separate rift-warden.presentation/v1 profile. It enforces:

- the 120 Hz simulation contract remains fixed;
- telegraph contrast has a minimum quality threshold;
- particle bursts are bounded to 24;
- camera shake is capped at 700 permille;
- active and inactive frame-rate budgets are bounded;
- reduced-motion and pure-data fallback support remain available;
- visual glyphs match attack shapes;
- the presentation layer cannot mutate combat state or confirm hit contact.

## Build and verification

Standalone presentation mapper and tests:

\`\`\`sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=OFF -DBUILD_TESTING=ON
cmake --build build/core --parallel
ctest --test-dir build/core --output-on-failure
\`\`\`

HopeYouRise adapter and rendering tests:

\`\`\`sh
cmake -S . -B build/hyr -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
\`\`\`

Reaper policy validation from the Reaper repository root:

\`\`\`sh
python -m reaper --check applications/rift_warden/fixed_duel_policy.rpr
python -m reaper --check applications/rift_warden/fixed_duel_policy_tests.rpr
python -m reaper applications/rift_warden/fixed_duel_policy_tests.rpr
python -m reaper --engine vm applications/rift_warden/fixed_duel_policy_tests.rpr
\`\`\`

The current integration's checked-in policy sources remain in integrations/reaper/; the commands above are the established Reaper application-side compatibility-host invocation documented by the project.

## Deliberate non-goals for this slice

Not implemented or claimed here: production character/environment meshes, skeleton retargeting, full cinematic camera choreography, volumetric fog, a standalone hardware GPU renderer, VR, spatial audio, telemetry sonification or an encrypted asset pack. Those require separate engine/host integration and content evidence. Audio ownership stays with the project's separately versioned game-audio workflow; this graphics change adds no generated or Suno audio.
