# HopeYouRise world renderer

The world-render adapter turns the seven campaign rooms and The Last Hearth hub into deterministic low-poly 3D blockout scenes. It uses the pinned HopeYouRise 3D triangle rasterizer, reversed-Z depth buffer, GGX/ACES material shading and animation clip clock.

## Contract

- Renderer input: a valid Hyr3DTarget, one room ID (or RW_WORLD_HOME_HUB), a simulation tick and renderer-owned animation state.
- Renderer output: color/depth target; no campaign/duel state is modified.
- Simulation remains fixed at 120 Hz. Render ticks may advance the ambience clip but never change combat timing.
- All rooms share the same camera projection and arena footprint so the duel roots and telegraph read remain stable.
- Room-specific meshes are intentionally blockout geometry: floors, walls, arches, columns, thrones, trees, bridge rails, altar and Rift gate.

## Current coverage

The hub has hearth, map table, counter and warm light. The seven room renderers have room-specific architectural landmarks and palettes: hanging bell, ash trees, submerged columns, bridge/toll booth, candlelit altar, throne and Rift arch. Combat rooms also draw player and guardian blockout characters from the live fixed-duel body-pose channels while leaving both Q16 world roots untouched.

## Build

This module is compiled only when the pinned HopeYouRise target is available. The headless renderer test paints a hub and all seven rooms into a software color/depth target and checks that geometry produces depth coverage and room variants produce distinct output.

## Production next

Replace blockout boxes with reviewed scene meshes/materials and collision proxies, then add skinned character rigs and authored animation clips. Keep room ID, camera contract and semantic combat events stable so the final art can be swapped without changing the deterministic duel core.
