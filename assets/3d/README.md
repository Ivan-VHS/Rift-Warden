# Rift Warden 3D blockout assets

## Judgement Coliseum

- `rift_warden_judgement_coliseum.obj` — editable low-poly arena, player blockout and Warden blockout.
- `rift_warden_judgement_coliseum.mtl` — eight simple diffuse material definitions.
- Units: metres. Up axis: +Y. Forward combat axis: -Z.
- Player root: `(0, 0, 0)`. Warden root: `(0, 0, -4.5)`.
- Arena combat footprint: 18 × 18 metres.
- Mesh: 1285 vertices, 1062 polygon face declarations, 162 named objects.

The arena is assembled from box, plane and octagonal-prism primitives: floor sectors, curb blocks, wall modules, box-built arches, pillars, stairs, banners, braziers, dais, throne and a local stone rift ring. The player and Warden are static proportion blockouts; neither is rigged or animated.

## Import

Import the OBJ into Blender or another OBJ-compatible DCC tool with its MTL file beside it. Keep the scale at 1.0 (one OBJ unit equals one metre), use Y-up, and recalculate normals after import. The OBJ deliberately contains no texture maps or UV layout; the MTL colours are the first blockout palette only.

The three Warden combat phases reuse the same geometry. Swap the material palette using `data/visual-profile.v1.json`: iron/yellow for Examination, coal/ember for Fracture, ash/yellow for Last Warden. Do not duplicate the skeleton or model for phase changes.

Run `python3 tools/validate_scene_asset.py assets/3d/rift_warden_judgement_coliseum.obj assets/3d/rift_warden_judgement_coliseum.mtl` to validate vertex indices, object/material coverage and required scene pieces.
