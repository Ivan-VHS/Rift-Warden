# RIFT WARDEN — Visual Direction and Low-Poly Asset Slice

## Canonical art direction

RIFT WARDEN is a medieval-fantasy fixed-arena boss duel. Its world is gothic, grotesque, beautiful and slightly whimsical, with restrained dark humour. The player is held in the foreground and seen from behind, facing the Rift Warden. The one playable combat space is the **Court of Unfinished Stories**.

The visual target is large-format theatrical composition through perspective, silhouette, scale, depth, light and dark — not sheer polygon count. Keep weapon arcs and telegraphs readable at all times.

## Imported source geometry

| Asset | Repository path | Source geometry |
|---|---|---|
| Rift Warden | `assets/models/warden_lowpoly.obj` + `.mtl` | 299 OBJ vertices, 227 faces |
| Challenger | `assets/models/champion_lowpoly.obj` + `.mtl` | 189 OBJ vertices, 139 faces |
| Court of Unfinished Stories | `assets/arenas/court_of_unfinished_stories_lowpoly.obj` + `arena_lowpoly.mtl` | 851 OBJ vertices, 591 faces |

These are low-poly source assets, not production-sculpted, rigged or animated characters. The source assets contain named groups and material references. The OBJ parser intentionally supports the project's bounded subset: vertices, groups/objects, material selection and polygon faces (fan triangulation), with bounded counts and line/face sizes. The MTL parser applies diffuse color and shininess values to predeclared materials. Texture coordinates, authored normals, texture maps, skinning and a full material system are not included in this initial slice.

## Runtime presentation components

- `rw_obj_load_memory` and `rw_mtl_load_memory` parse source text into bounded in-memory meshes/materials.
- `rw_visual_camera_build_view_projection` creates a perspective camera matrix with Vulkan clip depth and reversed-Z.
- `rw_hyr_render_mesh` transforms, clips, shades and rasterizes flat material triangles into a HopeYouRise color/depth target.
- `rw_geometry_build_arena` creates a separate procedural triangle-soup greybox arena.
- `rw_geometry_build_boss` creates procedural Warden greybox presentation variants for Examination and Fracture. These are phase looks of the same boss; Phase III is a material/emission escalation, not a second character.
- `rw_presentation_resolve` maps authoritative phase, boss mode, rage and confirmed event bits to presentation values and semantic cues.
- `rw_visual_render_style_from_presentation` maps those phase values to GGX roughness/metallic, rift emission and bounded depth fog; `rw_hyr_render_mesh` applies GGX lighting and ACES tone mapping to the existing mesh path.
- `rw_combat_telegraph_resolve` and `rw_hyr_draw_combat_telegraph` map all six attack shapes to distinct geometric tells, with urgency driven by the real defense timing windows and a white high-contrast mode.

The OBJ mesh path is the authored asset path. The procedural geometry path is a lightweight greybox/authoring fallback, not a second gameplay authority. Phase shading is currently face-normal/flat-shaded with a depth-based fog treatment; it is not a full volumetric, normal-mapped or skinned PBR pipeline.

## Phase visual language

- **The Examination:** worn iron, cold stone, restrained gold and a clear weapon silhouette.
- **The Fracture:** colder materials, visible cracks through color/emission and one visual afterimage for Rift Echo only.
- **The Last Warden:** blackened iron, deep crimson and restrained ember/rift emission. The final attack must keep its telegraph visible.

All geometry, lighting, camera, animation, HUD, VFX and semantic audio are consumers of confirmed combat state. They do not write health, phase, hit confirmation, timers or combat roots.

## Fixed-root animation and camera rules

The Warden/player world roots remain the values in the combat profile. Root motion is disabled. Pose animation may use torso twist, shoulder dip, head lean and weight shift. The gameplay camera remains behind the player facing the Warden; framing, zoom and small yaw corrections are presentation-only.

## Remaining integration work

The DAK host must still create the real window/surface, load assets off the render callback, call the HYR raster adapter, provide transforms for rigid model groups, supply a true 3D camera director, draw the live gameplay HUD/telegraph surface in the correct render order and handle device/window lifecycle. Skeletons, production animation clips, final VFX, audio assets and packaged game builds are not claimed as complete.
