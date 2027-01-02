# Runtime concept art assets

The game renderer loads 16 indexed BMP images through `RwArtCatalog`: the 15 concept images plus a separate title/menu key art. These runtime textures are used by the menu, seven room backplates, The Last Hearth hub, character/NPC portraits and ending screen.

## Install the runtime pack

Place the companion archive at:

```
assets/runtime_art_v1.zip
```

CMake detects this archive automatically and extracts it into the build tree's `runtime-art/` directory. No Python or network download is required when the archive is present. If the archive is absent, CMake emits a warning and the game uses the procedural fallback art path.

## Image map

- 00 — additional title/menu key art.
- 01 — The Last Hearth hub.
- 02–05 — rooms 1–4.
- 06 — player portrait.
- 07–10 — blacksmith, archive, guide and hub crest portraits.
- 11–13 — rooms 5–7.
- 14 — Rift Warden portrait.
- 15 — campaign ending.

The 15 concept source images are the canonical visual references. Runtime files are 8-bit indexed BMPs adapted to the HopeYouRise texture path; the generated ZIP includes a manifest and is CRC-checked before use.
