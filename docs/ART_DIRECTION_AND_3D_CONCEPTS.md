# RIFT WARDEN — visual direction and low-cost 3D production bible

Status: production brief and first greybox delivery for the playable visual vertical slice. The repository now includes an editable OBJ/MTL arena scene with 1,305 vertices, 1,062 polygon faces and 162 named modular objects. It is a buildable blockout, not final production art or a rigged character mesh.

## Identity

RIFT WARDEN is a medieval fantasy arena-boss game built around deliberate close-quarters duels with cold weapons. The tone combines the approachable storybook silhouettes and moral friction of classic British fantasy adventure with dark, dry, absurdist humour. The visual mood is monumental and cinematic, but the construction is intentionally economical: clean silhouettes, simple geometry, sharp staging, authored colour and strong timing.

“IMAX” is a composition target, not a polygon target. Use a large readable frame, deep foreground/midground/background layers, controlled fog, a powerful establishing shot, and a bass-heavy impact rhythm. Do not chase film-scale geometry, expensive simulation, or a large open world.

## Visual laws

- Primary palette: coal black, cold white/ash, stone grey and signal yellow. Ember orange belongs to the Fracture phase; pale ice-blue is reserved for frozen arena variants.
- Every boss attack must read from silhouette and one clear floor/weapon cue before damage resolves.
- The player and Warden remain world-root locked at their authoritative positions. Dodge and defense are expressed through torso, shoulder, head and weight-shift pose channels.
- Humour comes from character, prop design, heraldry and timing—not from breaking combat readability.
- The Rift is a local magical wound in the arena architecture. It is not a sci-fi portal network, orbital mechanic, tether system or shield system.
- No visual effect may confirm a hit, change health, alter a boss phase or override the combat core.

## Main arena: The Coliseum of Judgment

The central arena is an 18 × 18 metre circular combat footprint inside a square-ish fortress court. Its first editable blockout lives at `assets/3d/rift_warden_judgement_coliseum.obj`; the paired material library is `assets/3d/rift_warden_judgement_coliseum.mtl`. The combat floor is a 16-sided stone ring with a simple yellow radial mark; the Warden's dais and a single sealed rift-ring anchor the far end of the composition. The surrounding wall uses repeated straight sections, four box-built arches, six square pillars, eight crown banners, four braziers and four short stair modules.

The arena should read as enormous through camera placement and repeated scale cues: tiny banners high on the wall, a distant throne silhouette, a bright opening in the far wall, and a small player figure in the foreground. Avoid unique sculpted masonry for every wall segment.

### Reusable arena kit

| Module | Construction | Reuse |
| --- | --- | --- |
| Straight wall | One bevelled cuboid with a trim strip | 8 placements, mirrored |
| Arch | Two square columns + one wedge/keystone lintel | 4 placements |
| Pillar | Bevelled cuboid with two cap blocks | 6 placements |
| Stair | Three stacked boxes | 4 placements |
| Banner | One plane, one rod, one crown emblem | 8 placements; swap cloth texture |
| Brazier | Octagonal prism + simple flame card | 4 placements |
| Dais | Two box steps + throne silhouette | 1 placement |
| Rift ring | 12 repeated stone segments + emissive inner strip | 1 placement |
| Floor | 16 wedge tiles with a shared trim atlas | 1 radial kit |

Three arena variants reuse the same kit: **Frozen Ring** swaps to ash-white stone, cold fog tint and ice decals; **Fallen Forge** swaps to coal-black stone, ember decals and warmer braziers; **Forgotten Amphitheatre** swaps to moss, broken banners and softer neutral light. These are material/decal/light variants, not three separate geometry projects.

## Main boss: The Last Warden

A single 2.65 metre armoured judge carries the entire boss-fight identity. Use a broad torso, a narrow crown-shaped helm, one oversized pauldron, a long two-handed execution sword and a short torn mantle. The face stays mostly hidden; the silhouette must remain readable against the bright portal and the yellow banners.

The same base model carries the three canonical combat phases:

1. **The Examination** — dark iron plates, yellow cloth and controlled, formal movements.
2. **The Fracture** — the same plates gain a few orange emissive crack decals; the arena light warms and the attacks become more insistent.
3. **The Last Warden** — ash-white steel, black gaps and a clean yellow edge light; the final phase should feel colder and more absolute, not larger or mechanically more complicated.

Phase changes are material, light, decal, banner and animation-state changes. Do not create a new skeleton or unique high-poly boss for each phase.

## Cold-weapon combat readability

| Existing attack | Pose cue | Floor/lighting cue |
| --- | --- | --- |
| Bell Strike | Sword held high over the crown | Short yellow overhead flare |
| Iron Verdict | Blade point aligned toward the player | Narrow white thrust line |
| Broken Crown | Long shoulder and hip turn | Wide curved sweep marker |
| Double Ruin | Two distinct wind-ups | Two pulses with a visible gap |
| Rift Echo | First sweep followed by one delayed echo | One translucent after-image; no tether |
| Hollow Bell | Weapon held forward, then released | One pale circular wave |
| King's Measure | Three measured body turns | Three ground ticks with irregular spacing |
| Empty Guard | Deliberately open guard | Brief neutral pause; punish only on a real opening |
| Final Silence | Full-body stillness, then decisive strike | White blade silhouette and one strong floor flash |

The combat core remains the authority for telegraph, active, recovery, parry, shift, counter, damage and phase timing. Animation, camera, HUD and effects consume its confirmed state/events only.

## Practical 3D budget

- Use box, wedge, octagonal-prism and plane primitives first; bevel only visible silhouette edges.
- Target 14 mesh parts for the player and 24 for the Warden; use one shared skeleton per character.
- Keep the arena to the eight reusable modules above plus floor tiles and simple skyline silhouettes.
- Use no more than four material slots on the boss and three on the player.
- Bake ambient occlusion and static light contribution into textures/vertex colours. Use at most two dynamic key lights in the combat scene.
- Use a simple depth-fog ramp; do not require volumetric fog, ray tracing, cloth simulation, real-time destruction or procedural geometry.
- Use trim sheets, a small shared stone atlas and a single banner atlas. Emissive cracks are decals or thin strips, not physical geometry.
- Cap the visual effects at 48 sparks, 12 smoke puffs, 24 embers and one after-image at a time.
- Keep the camera and effects responsive but restrained: a short impulse on confirmed counter/impact, a slow establishing move for phase transitions, and no continuous camera shake.

## Implementation order

1. Import the existing OBJ blockout and validate its 18 × 18 metre footprint, Y-up orientation and 163 named modular objects.
2. Refine the player and Warden blockouts while preserving the locked roots at (0, 0, 0) and (0, 0, -4.5) metres.
3. Connect `RwVisualFrame` from `visual_cues.h` to HopeYouRise presentation code. Map its material IDs, telegraph progress and spotlight into render-only operations.
4. Validate every attack tell in motion before spending time on decorative props.
5. Add the Frozen Ring and Fallen Forge as palette/decal/light variants of the same mesh kit.
6. Add final materials, UI, accessibility options, animation polish and packaging only after the readable combat slice is stable.

## Scope boundary

This is not a promise of production-ready character models, animation, a finished native host or a completed 3D game. The versioned visual profile, presentation cue mapper and editable arena blockout are first integration layers; a runtime OBJ/glTF loader, rendered host window, character rigs, animation, HUD and final art remain explicit production gates.
