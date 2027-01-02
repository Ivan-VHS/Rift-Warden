# Runtime Art

The indexed-BMP art pack is supplied as the companion archive `rift_warden_runtime_art_v1.zip`. Place the archive at `assets/runtime_art_v1.zip`; CMake extracts it into the build tree as `runtime-art/` when the file is present.

The runtime loader and HopeYouRise render integration are committed in the game branch. If the companion archive is absent, the renderer uses the procedural 3D blockout fallback. See `docs/RUNTIME_ART_INTEGRATION.md`.
