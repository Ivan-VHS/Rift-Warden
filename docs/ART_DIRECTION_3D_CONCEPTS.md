# Rift Warden — 3D Art Direction

## Creative target

PARAMOUNT IMAX × FABLE × DARK FANTASY × PRATCHETT is treated as a high-level mood direction: monumental cinematic framing, readable fairytale silhouettes, tactile medieval materials, emotional lighting and dry, humane humour. The game should feel like a filmed fantasy world, not a science-fiction arena.

## Visual language

- Architecture: believable medieval abbey, foundry, bridge, chapel, court and cathedral fragments.
- Materials: weathered limestone, soot-black iron, old brass, aged oak, wool, wet marble and fractured stained glass.
- Light: hearth amber for safety; hard moonlight for combat readability; violet Rift light only at the breach.
- Colour hierarchy: warm amber/red in safe spaces, cold blue/green in drowned spaces, violet reserved for Rift events.
- Character silhouettes: grounded armour and practical weapons, with one strong readable feature per guardian.
- Humour: props, NPC expressions and environmental storytelling; never undercut the stakes during a telegraphed attack.

## Camera grammar

Hub views use 24–28 mm establishing frames with warm practical lights. Combat rooms use a clear 3/4 arena read, a stable horizon and enough negative space around both locked roots. Boss introductions may use low-angle hero framing, but gameplay must return to the readable duel camera before the first attack tell.

## Fifteen-concept production catalogue

The canonical concept IDs are rw-concept-01 through rw-concept-15. Each record contains a location/category, an intended camera, materials and an asset path in data/concepts.v1.json. The contact sheet is for review; the individual images are references only. Model, UV, rig, material, LOD and collision production remains a separate asset pipeline.

## Visual safety and combat readability

Rift emission must not obscure telegraphs, attack silhouettes or the locked combat plane. Fog and particles are capped by the existing arena performance profile. Camera movement, VFX and animated mesh displacement never write player/boss root coordinates or alter combat timing.
