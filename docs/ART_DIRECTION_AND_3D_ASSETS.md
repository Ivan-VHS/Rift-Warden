# RIFT WARDEN — Visual Direction and Low-Poly Asset Slice

Status: the first production-oriented visual asset slice includes source geometry, a bounded in-memory OBJ/MTL loader and a HopeYouRise raster presentation adapter. The DAK host does not yet display the assets in a running game.

## Identity

RIFT WARDEN is a medieval fantasy arena boss-fight game built around close-quarters melee combat with swords, shields, axes, mauls and other cold weapons. Its visual mix is storybook-scale fantasy, ominous winter folklore, grotesque court ritual and dry, darkly comic pomp. The world should feel old, inhabited, slightly absurd and dangerous.

The target is a widescreen, IMAX-like presentation: strong silhouettes, layered foreground/midground/background, monumental architecture, sharp light-dark separation and restrained color accents. This is a composition and camera goal, not a requirement for expensive geometry or photorealistic materials.

## Visual pillars

1. **Judgment and stigma:** scales, verdict seals, blindfolds, worn banners, public notice boards, scarred stone and ceremonial weapons.
2. **Darkness with readable silhouettes:** black iron, cold moonlight, low ground haze and warm brazier pools. Keep the fighter and weapon edges readable against the background.
3. **Winter and punishment:** snow caps, simple ice shards, frost-colored stone, breath haze and a small number of sharp white accents.
4. **Hell and wax:** charcoal vaults, ember grates, soot, candles, melted wax and wet stone. Use flat geometry and material changes instead of fluid simulation.
5. **Speed and impact:** anticipation poses, weapon arcs, one-frame hit flashes, short camera impulse and a few simple streak meshes. Do not rely on expensive motion blur.
6. **Treasure and hidden rooms:** reusable chests, barrels, shelves, wax-sealed ledgers, coins and simple clustered props.

## Geometry doctrine: cinematic image, cheap scene

- Use flat-shaded meshes built from boxes, six- or eight-sided cylinders, four-sided pyramids and simple planes.
- Reuse one circular arena kit for multiple encounters. Change materials, lighting, group visibility and a small number of props to produce the frost and ember variants.
- Keep all important surfaces readable without textures. Base color plus a roughness-like material preset is enough for the first playable slice.
- Prefer rigid-part character construction and short keyed transforms. The cape is a fixed panel; it is not cloth-simulated.
- Use static braziers and low-count mesh flames before considering particles. No volumetric smoke, fluid wax, dynamic chains, procedural fractures or complex destruction in the first pass.
- Reserve detail for the silhouette, weapon, boss face and arena focal point. Background stonework may be repeated modules.
- The combat core remains authoritative. Scene meshes, lighting, animation, camera, HUD and effects may observe combat events but may not change health, phase, hit confirmation or root positions.

## First asset set

| Asset | File | Construction |
| --- | --- | --- |
| Rift Warden / Judge | `assets/models/warden_lowpoly.obj` | Box-built armor, blunt crown, blindfold, rigid cape panel and maul |
| Player champion | `assets/models/champion_lowpoly.obj` | Simple armor, sword and eight-sided shield |
| Court of Verdict | `assets/arenas/court_of_verdict_lowpoly.obj` | Circular platform, repeated walls and pillars, gate, banners, braziers and scales |
| Frost / ember variants | `data/arena-visuals.v1.json` | Shared geometry with material and group toggles |
| Boss phase look | `data/boss-visuals.v1.json` | Three visual states mapped to existing combat phases |

All OBJ files are intentionally texture-free and use named groups so that parts can be transformed or recolored independently. Material libraries use a small palette and can be replaced per arena variant.

## Latest concept pass — Paramount-scale framing, primitive geometry

The target is panoramic medieval spectacle, not a branded imitation: one monumental court, a distant gate behind the Warden, clear foreground-to-background layers, a controlled over-shoulder lens and hard silhouette separation. Keep the image scale cinematic while keeping the implementation deliberately cheap: the existing flat-shaded OBJ kit, seven named materials, two lights, no texture maps, no normal maps, no cloth simulation and no dynamic destruction.

The visual identity is led by **black, ash-white and signal yellow**. Ice-white and ember-orange are limited to phase accents:

- **The Court of Verdict / frost:** black cracked stone, ash-white frost, sparse ice shards, a distant gate, symmetrical judgement pillars and four restrained yellow braziers.
- **The Vault of Sentence / ember:** reuse the same platform, pillars, gate, banners and camera; switch to charcoal stone, ash-white, yellow seals and a few small practical ember sources.

The character concepts are silhouette studies, not a new cast. The canonical opponent remains the single Rift Warden: hood, blindfold, blunt crown, layered iron and a heavy execution maul. Greatsword and shield sketches are shape-language options for future weapon work, not extra bosses in the current one-opponent encounter.

Use dry ceremonial absurdity and grotesque court details — a pompous verdict plaque, crooked scales, an overdecorated seal — in small doses. They add the ironic fairytale tone without obscuring combat reads. Keep the Fable-like storybook silhouette and dark-fantasy architecture as broad genre qualities; do not copy protected characters or assets.

## Arena variants

### The Court of Verdict — frost

A snowbound fortress court with a cracked circular stone platform, yellow judgement rings, ash-white verdict banners, a high gate, thin ground haze and cold moonlight. Warm braziers provide local pools of amber light. Ice shards are simple static pyramids rather than simulated ice.

### The Vault of Sentence — ember

Reuse the same platform, wall kit, pillars, gate, banners and braziers. Shift the palette to charcoal, black iron, ash-white and ember orange. Replace snow ambience with a low smoke plane and ash motes only if the host already has a cheap particle path. The first implementation does not need lava simulation.

## Boss presentation

The Warden is broad and heavy, not a fast acrobatic monster. The blindfold, blunt crown, shield-like breastplate and execution maul make its judgement motif readable at a distance.

- **Examination:** intact iron, crimson cloth and restrained gold; attacks are taught with clear preparation poses.
- **Fracture:** colder materials, visible cracks represented by color accents, and at most one simple afterimage for Rift Echo.
- **Last Warden:** blackened metal, ash-white and ember edges; the final attack receives a long, unmistakable anticipation pose whenever the combat timing allows it.

Keep the three existing combat phases and all existing attack timings authoritative. Visual timing must adapt to the combat event stream; never shorten or extend combat windows to match an animation.

## Camera and performance targets

- Deliver a 16:9 establishing composition and a readable close combat framing.
- Use one primary directional light and one warm fill source in the first scene.
- Use static geometry and baked/material color variation before adding dynamic shadows.
- The initial scene budget is approximately 1,200 arena triangles and 500 boss triangles; these are targets, not claims about final raster cost.
- Keep decorative effects bounded. The current visual profile caps the conceptual budget at 24 decorative particles; the combat simulation does not depend on them.
- Preserve the 120 Hz fixed combat tick. Rendering may run at a different frame rate.

## Loader and raster integration

The bounded C17 OBJ/MTL parser accepts the project’s small geometry subset, fan-triangulates faces, resolves positive and negative vertex indices, and limits total vertices, triangles, materials, groups, line lengths and face sizes.

The HopeYouRise adapter:
- builds a right-handed look-at camera with Vulkan-style clip depth;
- uses reversed-Z (near plane -> 1, far plane -> 0), matching HopeYouRise depth writes;
- clips triangles before perspective division;
- applies simple flat material lighting and draws into HopeYouRise color/depth buffers.

It deliberately does not introduce textures, GPU shaders, skeletal skinning, physics or a complex material graph. Arena variants are driven by named material colors and OBJ group visibility, so the same mesh can switch between frost and ember without rebuilding geometry. The scene profile binds the two fighter meshes to the combat roots and defines establishing/duel camera shots. The remaining integration gate is the DAK host: create the target surface, load the arena and character assets, select the frost/ember material palette, and update the presentation camera from the game's fixed combat events. Rendering must remain presentation-only.
