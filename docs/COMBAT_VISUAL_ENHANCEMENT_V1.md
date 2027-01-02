# Combat Visual Enhancement v1

## Intent

This is an additive upgrade to the existing RIFT WARDEN presentation resolver and HopeYouRise mesh renderer. It does not replace the phase identity **FROST / WAX / ABYSS**, the imported low-poly meshes, the existing perspective camera/raster path, or the fixed-duel C17 authority.

## Phase-driven surface rendering

The existing rw_presentation_resolve remains the semantic source for the current world mood, fog/frost/ash density, rift emission, camera impulse and event cue. rw_visual_render_style_from_presentation converts that resolved frame into a renderer profile:

| Phase mood | Roughness | Metallic | Depth fog | Emissive accent |
| --- | ---: | ---: | ---: | --- |
| Frost Court | 0.76 | 0.08 | 220‰ | steel blue |
| Fractured Abyss | 0.48 | 0.34 | 420‰ | rift cyan |
| Last Eclipse | 0.36 | 0.56 | 520‰ | rift violet |

rw_hyr_render_mesh now shades triangle faces with HopeYouRise GGX lighting, adds a restrained phase emission term, applies reversed-Z-aware depth fog and performs ACES tone mapping before rasterization. MTL Ns contributes to the effective roughness, blended with the phase profile. The renderer still accepts the existing world/view-projection matrices, color/depth target and named mesh-group visibility mask.

The fog is a bounded depth treatment, not a volumetric simulation. It is phase-tinted and intentionally kept behind the silhouette/telegraph readability layer. The actual gameplay host remains responsible for submitting the scene in the correct order and providing a view direction appropriate to its camera.

## Shape-coded attack telegraphs

The resolver rw_combat_telegraph_resolve reads only validated RwState and RwConfig. It produces a presentation-only RwCombatTelegraph with a remaining-tick count, urgency, color and glyph:

| Combat shape | Glyph |
| --- | --- |
| High | Raised arc |
| Thrust | Narrow thrust line |
| Sweep | Wide sweep arc |
| Projectile | Rift diamond |
| Unblockable | Void cross |
| Bait / Empty Guard | Wax seal |

Urgency uses the same existing combat timing windows: ordinary tell (420‰), normal defense window (760‰), Perfect Shift window (920‰), Perfect Parry / active release (1000‰). The display gets more urgent as the authoritative deadline approaches; it does not change any timer or grant a defense window.

rw_hyr_draw_combat_telegraph draws the selected geometry with HopeYouRise antialiased 2D lines. A short lower marker scales with urgency. High-contrast mode uses white geometry, preserving a different shape for every attack; color is never the only cue.

## Authority and deterministic rules

- The 120 Hz fixed-duel core remains the sole owner of hit confirmation, damage, health, phases and combat timers.
- The telegraph resolver reads the state/config and does not mutate them.
- The mesh renderer only consumes already-authored geometry, transforms, presentation profile and HYR render targets.
- Impact cues remain tied to confirmed events; predicted contact never becomes a hit flash.
- The arena and both combatants remain in their canonical fixed-root positions. Presentation cannot translate a combat root.
- Reduced flashes, reduced camera movement and high-contrast telegraphs remain part of the accessibility contract.
- The visual layer uses no per-frame heap allocation. The mesh/asset storage and render buffers remain host-owned.

## Reaper validation

The existing Reaper policy has been extended to validate the six shape-to-glyph mappings, phase fog/emission bounds, camera impulse and per-event particle limits, plus the requirement that presentation cannot change health, phase, contact confirmation or combat roots.

## Verification

The existing repository CMake graph already registers rift-warden-presentation and (when HopeYouRise is enabled) rift-warden-hyr-visual-renderer. The visual renderer test now covers phase-derived PBR profiles, the expected roughness/emission/fog progression and rendering a geometric tell into a HYR surface.

Run both repository verification lanes from the game repository root:

\`\`\`sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=OFF -DBUILD_TESTING=ON
cmake --build build/core --parallel
ctest --test-dir build/core --output-on-failure

cmake -S . -B build/hyr -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
\`\`\`

A CI result is the build/test record; the presence of these targets alone is not evidence that a build has passed.

## Deliberate limits

This is a stronger CPU reference-rendering path, not a claim of a finished GPU/Vulkan backend or a complete production renderer. It uses flat triangle-face normals; authored smooth normals, normal/roughness maps, skinning, skeletal clips, live DAK frame hosting, full volumetrics, production bloom and end-to-end performance measurements remain separate work packages.
