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

These are low-poly source assets, not production-sculpted, rigged or animated characters. The source assets contain named groups and material references. The OBJ parser intentionally supports the project's bounded subset: vertices, groups/objects, material selection and polygon faces (fan triangulation), with bounded counts and line/face sizes. The MTL parser keeps legacy diffuse color/shininess compatibility and imports bounded PBR values: roughness (`Pr`), metallic (`Pm`), ambient occlusion (`Pao`), emissive (`Ke`), opacity (`d`/`Tr`) and clearcoat (`Pc`/`Pcr`). OBJ geometry currently receives area-weighted smooth vertex normals from its triangulated faces; authored corner normals and texture coordinates are still ignored. This renderer evaluates the interpolated smooth normal per pixel; it does not yet sample tangent-space normal maps or material textures.

## Runtime presentation components

- `rw_obj_load_memory` and `rw_mtl_load_memory` parse source text into bounded in-memory meshes/materials.
- `rw_visual_camera_build_view_projection` creates a perspective camera matrix with Vulkan clip depth and reversed-Z.
- `rw_hyr_render_mesh` transforms mesh positions and inverse-transpose normals, clips world-space position/normal varyings, perspective-correctly reconstructs them for each covered pixel, evaluates HopeYouRise GGX metallic/roughness lighting with up to eight direct lights plus ambient/AO, emissive and clearcoat, then writes ACES-mapped color and reversed-Z depth to the HopeYouRise target.
- `render_authored_tableau` uses the same immutable arena/challenger/warden OBJ meshes for the main menu, Last Hearth and campaign ending whenever authored 2D backplates are unavailable. It selects scene/phase tints for presentation only; no combat or campaign state is advanced or modified.
- `rw_geometry_build_arena` creates a separate procedural triangle-soup greybox arena.
- `rw_geometry_build_boss` creates procedural Warden greybox presentation variants for Examination and Fracture. These are phase looks of the same boss; Phase III is a material/emission escalation, not a second character.
- `rw_presentation_resolve` maps authoritative phase, boss mode, rage and confirmed event bits to presentation values and semantic cues.

The OBJ mesh path is the authored asset path. The procedural geometry path is a lightweight greybox/authoring fallback, not a second gameplay authority.

## Phase visual language

- **The Examination:** worn iron, cold stone, restrained gold and a clear weapon silhouette.
- **The Fracture:** colder materials, visible cracks through color/emission and one visual afterimage for Rift Echo only.
- **The Last Warden:** blackened iron, deep crimson and restrained ember/rift emission. The final attack must keep its telegraph visible.

All geometry, lighting, camera, animation, HUD, VFX and semantic audio are consumers of confirmed combat state. They do not write health, phase, hit confirmation, timers or combat roots.

## Fixed-root animation and camera rules

The Warden/player world roots remain the values in the combat profile. Root motion is disabled. Pose animation may use torso twist, shoulder dip, head lean and weight shift. The gameplay camera remains behind the player facing the Warden; framing, zoom and small yaw corrections are presentation-only.

## Current PBR renderer boundary

The current imported-mesh renderer is **per-pixel metallic/roughness PBR**. World-space position and smooth normal are clipped as varyings and reconstructed per covered pixel with reciprocal-w perspective correction; the fragment evaluator then runs GGX lighting, scalar ambient occlusion, emissive and clearcoat, followed by ACES tone mapping and reversed-Z depth testing. Ambient occlusion comes from the scalar MTL coefficient only; there is no AO texture sampling or screen-space AO. Opacity is carried to framebuffer alpha, but a complete sorted transparency/blend pass is not claimed. There are no tangent-space normal maps, material texture sampling, shadow maps, image-based lighting, reflection probes, SSR, ray tracing, GPU device backend or neural inference in this path.

## Remaining integration work

The next image-quality steps are: authored tangent-space normals and normal-map sampling, material texture channels, screen-space/texture AO, and a sorted transparency blend queue. Later device work may add shadow maps and image-based lighting behind the same material contract. The DAK host must still provide transforms for rigid model groups, a true 3D camera director, live gameplay HUD and full device/window lifecycle. Skeletons, production animation clips, final VFX, audio assets and packaged game releases are not claimed as complete.
