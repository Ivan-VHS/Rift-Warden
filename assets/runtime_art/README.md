# Runtime concept art assets

The game renderer loads 16 indexed BMP images through `RwArtCatalog`: the 15 concept images plus a separate title/menu key art. These are runtime textures used by the menu, seven room backplates, The Last Hearth hub, character/NPC portraits and ending screen.

The current source distribution stores the compressed pack as text-safe base64 chunks named `runtime_art_v1.zip.b64.partNN`. At CMake configure time, `tools/assemble_runtime_art.py` validates and extracts them into the binary tree's `runtime-art/` directory. This is build-time packaging only; the game loads already-decoded ARGB8888 images and does not need Python while running.

Image map:
- 00 — additional title/menu key art.
- 01 — The Last Hearth hub.
- 02–05 — rooms 1–4.
- 06 — player portrait.
- 07–10 — blacksmith, archive, guide and hub crest portraits.
- 11–13 — rooms 5–7.
- 14 — Rift Warden portrait.
- 15 — campaign ending.

The 15 concept source images remain the canonical visual references. The runtime files are 8-bit indexed BMPs generated for the current HopeYouRise texture decoder; the original concept composition is preserved in each backplate/portrait.
