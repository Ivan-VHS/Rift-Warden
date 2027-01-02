# RIFT WARDEN — 3D presentation slice v1

## What is implemented

The optional HopeYouRise presentation target now renders a deterministic, native 3D scene into caller-owned color and reversed-Z depth buffers. The first slice is authored procedural low-poly geometry rather than production character assets.

- A fixed duel arena with tiled stone floor, brass inlays and iron pillars.
- Player and Warden silhouettes built from boxes, octahedra and weapon beams.
- Phase-aware materials, rough metallic armour, emissive accents and ACES tone mapping.
- Reversed-Z depth testing, frustum clipping, GGX lighting and 3×3 PCF contact/cast-shadow approximation.
- Boss telegraph rings derived from the authoritative attack mode and a compact health HUD.
- Deterministic frame output from the same `RwState` and options.

## Authority and determinism

`rw_presentation_render` accepts `const RwState *`. It never advances the 120 Hz duel, moves either locked root, alters health, changes boss phase or resolves a hit. It only reads confirmed state and event bits. The render frame rate is independent of the combat tick rate.

## Build

With the pinned HopeYouRise dependency enabled, CMake compiles `src/presentation.c` into the game core and registers `rift-warden-presentation`. The standalone headless combat build remains available with `-DRW_FETCH_HOPE_YOU_RISE=OFF`.

## Current boundary

This is a CPU reference scene renderer that uses HopeYouRise's existing 3D clip, depth, GGX and tone-map APIs. It does not claim hardware GPU presentation, final character/arena art, skeletal asset rigs, production cascaded shadows, real transparent particle blending or a DAK window host. Those remain separate, verifiable stages.

