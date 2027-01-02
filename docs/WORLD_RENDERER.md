# HopeYouRise world renderer

The active combat renderer now uses the authored OBJ meshes committed under `assets/`, not only primitive boxes.

## Authored 3D scene

- `assets/arenas/court_of_unfinished_stories_lowpoly.obj`: circular arena floor, court ring and architectural pieces, with the material palette from `arena_lowpoly.mtl`.
- `assets/models/champion_lowpoly.obj`: player/challenger armour, red tabard, metal pieces and weapon silhouette.
- `assets/models/warden_lowpoly.obj`: the Warden model, mask/hood, crown pieces, armour and weapon silhouette.
- `src/visual_mesh.c`: bounded OBJ/MTL parser.
- `src/hyr_visual_renderer.c`: view-projection, transform, clip, lighting and HopeYouRise triangle rasterization.
- `src/world_visual_assets.c`: loads the three model/material pairs once at host startup; rendering only reads immutable meshes.

`rw_hyr_world_render_with_assets` composes the scene in this order: concept-art room backplate, authored arena mesh, player mesh, Warden mesh, character portraits and combat HUD. It uses a behind-the-player perspective camera and fixed-root translations from the authoritative duel state. The hero and Warden model transforms read the fixed Q16 roots; body motion and boss phase styling are presentation-only. The render code never writes health, combat timers, hit confirmation, root positions, boss phase, or campaign state.

## Concept art in-game mapping

The 16-image runtime pack is intended to supply all 15 concept plates plus one additional menu key art:
- Concept 01 is the Last Hearth background.
- Concepts 02–05 and 11–13 are the seven room environments.
- Concepts 06 and 14 are the player and Warden portraits.
- Concepts 07–10 are the Last Hearth service/NPC portraits.
- Concept 15 is the ending background.
- The extra menu key art is the title screen background.

CMake extracts `assets/runtime_art_v1.zip` into the build tree as `runtime-art/`. The catalog loads the 8-bit indexed BMP plates into ARGB8888 textures; HopeYouRise uses bilinear blits to compose them beneath the 3D scene. The pack is a runtime input, not an image gallery. See `docs/RUNTIME_ART_INTEGRATION.md` for exact mappings and the fallback rule.

## Room presentation

Seven rooms retain separate environment plates and palettes. They share the same readable duel camera and arena mesh, so each room changes the atmosphere without changing melee timing or the fixed-root combat contract. The phase of the same Rift Warden changes tint and lighting: Examination is restrained iron, Fracture cools the metal, and Last Warden brings the final warm/rift accent.

## Build and test

The `rift-warden-hyr-world-render` test loads the actual OBJ/MTL files from `assets/`, renders all seven combat rooms using `rw_hyr_world_render_with_assets`, and checks the image/depth output. The engine-free `rift-warden-visual-mesh` and `rift-warden-arena-geometry` tests validate mesh parsing, material mapping, bounded geometry and presentation-only variants.

## Production boundary

The current OBJ assets are authored low-poly game meshes, not final high-density sculpted characters, skeletal rigs or animation clips. The runtime 2D concept plates are integrated into the image pipeline, but the compressed art archive must exist at `assets/runtime_art_v1.zip` before the build can populate the full art catalog. Final skinned animation, room-specific environment meshes, texture maps/normal maps, collision meshes and polished lighting remain further art-production work.
