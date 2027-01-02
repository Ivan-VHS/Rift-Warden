#ifndef RIFT_WARDEN_WORLD_VISUAL_ASSETS_H
#define RIFT_WARDEN_WORLD_VISUAL_ASSETS_H

#include "rift_warden/visual_mesh.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum RwWorldAssetsStatus {
    RW_WORLD_ASSETS_OK = 0,
    RW_WORLD_ASSETS_INVALID_ARGUMENT,
    RW_WORLD_ASSETS_IO_ERROR,
    RW_WORLD_ASSETS_PARSE_ERROR,
    RW_WORLD_ASSETS_OUT_OF_MEMORY,
    RW_WORLD_ASSETS_INCOMPLETE
} RwWorldAssetsStatus;

/* Loaded once during host startup. The renderer only reads these immutable meshes. */
typedef struct RwWorldVisualAssets {
    RwVisualMesh *arena;
    RwVisualMesh *hero;
    RwVisualMesh *warden;
    uint8_t initialized;
    uint8_t reserved[7];
} RwWorldVisualAssets;

/* asset_root defaults to "assets"; files are loaded from models/ and arenas/. */
RwWorldAssetsStatus rw_world_visual_assets_load(
    RwWorldVisualAssets *assets,
    const char *asset_root);
void rw_world_visual_assets_destroy(RwWorldVisualAssets *assets);
int rw_world_visual_assets_ready(const RwWorldVisualAssets *assets);
const char *rw_world_assets_status_name(RwWorldAssetsStatus status);

#ifdef __cplusplus
}
#endif
#endif
