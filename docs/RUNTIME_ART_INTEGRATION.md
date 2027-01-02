# Runtime concept art integration

The 15 concept images are now consumed by the HopeYouRise renderer rather than remaining standalone reference files. A separate 16:9 key-art image drives the main menu. Concept 01 is the Last Hearth backplate; concepts 02–05 and 11–13 are the seven combat-room backplates; concept 06 is the hero HUD portrait; concepts 07–10 are the hub service portraits; concept 14 is the Warden portrait; and concept 15 is the campaign-ending backplate.

The runtime pack is supplied as the companion artifact `rift_warden_runtime_art_v1.zip`; place it at `assets/runtime_art_v1.zip` to let CMake extract it into the build tree. The Git branch currently contains the loader, renderer integration and runtime manifest, but not the binary archive itself. CMake extracts it to the build tree and defines RW_RUNTIME_ART_DIRECTORY. The art catalog loads all 16 indexed-BMP images into ARGB8888 memory and exposes immutable HyrRenderTexture views. HopeYouRise bilinear blits draw the environment and character artwork. In combat, the current C17 duel state still drives foreground character silhouettes and does not allow the background art to alter hit timing, roots, damage or boss phases.

The asset loader is called once by the host:

~~~c
RwArtCatalog art = {0};
RwWorldRenderState render_state = {0};
if (rw_art_catalog_load(&art, RW_RUNTIME_ART_DIRECTORY) != RW_ART_OK) {
    /* Show an asset error or use the procedural blockout fallback. */
}
~~~

Pass the catalog to rw_hyr_world_render for RW_WORLD_MAIN_MENU, RW_WORLD_HOME_HUB, one of the seven RwRoomId values, or RW_WORLD_ENDING_SCREEN. Destroy it during host shutdown with rw_art_catalog_destroy.

The images are indexed-BMP art plates and UI portraits, not meshes or collision geometry. This increment establishes the real in-game art pipeline; final skinned player/guardian models, UV materials, animation clips, room collision meshes and camera polish remain distinct production work.
