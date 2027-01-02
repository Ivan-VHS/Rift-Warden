# RIFT WARDEN PBR Material Pipeline

## Ownership

- **Reaper** owns semantic material/LOD descriptors and bounded policy validation.
- **HopeYouRise** owns the C17 PBR material evaluator, GGX surface response, HDR output and ACES transform.
- **RIFT WARDEN** owns OBJ/MTL content, room-specific material tuning, world transforms, camera/light profiles and game-state-driven presentation.
- The native Win32 app owns the actual window/framebuffer lifecycle and capture of the presented game frame.

This split extends the existing renderer rather than introducing another game engine.

## Implemented in this branch

### Geometry and normals

The OBJ loader retains the authored arena, challenger and Warden meshes. Once triangles have been assembled, the loader accumulates area-weighted face normals at shared vertices and normalizes the resulting smooth vertex normals. The renderer transforms them with the inverse-transpose model matrix so non-uniform scale does not corrupt the lighting direction.

The mesh remains low-poly: smooth normals improve continuity of light response but do not create extra silhouette geometry or substitute for a skinned high-resolution mesh.

### MTL surface properties

Existing `Kd` and `Ns` remain supported. The importer additionally accepts:

| Directive | Meaning |
|---|---|
| `Pr` | Perceptual roughness, [0.045,1] |
| `Pm` | Metallic, [0,1] |
| `Pao` | Ambient occlusion multiplier, [0,1] |
| `Ke` | Emissive RGB, [0,64] per channel |
| `d` / `Tr` | Opacity / transparency |
| `Pc` / `Pcr` | Clearcoat weight and roughness |
| `two_sided` | Double-sided material metadata |

`Ns` maps to an approximate roughness when `Pr` is absent. This keeps older MTL content readable.

The authored materials are tuned per surface class:
- arena stone and dark stone: high roughness, low metallic, high AO;
- iron: high metallic with tighter specular lobe;
- gold: very high metallic, low roughness and clearcoat;
- champion leather/wood: dielectric rough surfaces;
- Warden iron/gold: polished, high-metal materials;
- ember and ice: bounded emission and clearcoat accents.

### HopeYouRise shading

The consumer builds a `Hyr3DMaterial` from the MTL record and passes world-space position and inverse-transpose transformed smooth normals through HopeYouRise homogeneous clipping. At every covered pixel the engine reconstructs those varyings with reciprocal-w perspective correction, then evaluates linear-HDR GGX lighting with up to eight direct lights, ambient/AO, emissive and a second dielectric clearcoat lobe. HopeYouRise ACES tone mapping converts the response for the ARGB framebuffer, while reversed-Z depth testing protects the visible surface.

The current consumer is **per-pixel metallic/roughness PBR using interpolated geometric normals**; it is no longer Gouraud vertex lighting. Opacity is preserved in framebuffer alpha, but there is not yet a full sorted blend queue or transparency sorting. The surface still uses scalar MTL values: tangent-space normal maps and PBR texture sampling are not yet part of the path.

### Lighting and phase identity

The combat scene passes a camera-specific world-space lighting environment to arena, hero and Warden separately. Warm key light, cool fill/rim light and restrained red accents create separation across stone, steel, gold and phase-tinted Warden surfaces. Room and boss phase tint remain presentation inputs; they do not alter combat authority.

## Tests and visual verification

- `tests/test_visual_mesh.c`: OBJ smooth normals, legacy MTL compatibility, PBR directives including `Pao`, and malformed geometry.
- `tests/test_hyr_visual_renderer.c`: renderer output, clip/depth behaviour and framebuffer differences between polished gold and rough dielectric surfaces.
- HopeYouRise `test_material` / `test_material_raster`: physical range validation, multi-light, AO, emissive, clearcoat, opacity, clipping, per-pixel interpolated-normal response and reversed-Z depth ordering.
- Windows CMake/CTest plus native `--capture-all` pipeline: verifies the game still launches and captures real frames after material changes.

The native screenshot batch remains deterministic screen-state fixtures. Interactive F12 continues to capture the exact current game frame.

## Not yet implemented

- Tangent-frame/UV/material-ID interpolation and tangent-space normal-map sampling.
- KTX2/Basis texture import, mip generation and GPU texture streaming.
- Shadow maps, contact shadows, IBL, SSR and volumetric light.
- Alpha mask and transparent blend queue.
- Tessellation/displacement, SSS, spectral rendering, ray tracing, neural upscaling or denoising.
- Vulkan/D3D12 GPU backend execution.

Those features stay in the EIP-Ω roadmap until their API, implementation, test coverage and runtime capture evidence exist. The uploaded protocol is an architecture target, not evidence that its pseudo-APIs are already available.
