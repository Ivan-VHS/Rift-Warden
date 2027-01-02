#include "rift_warden/world_visual_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *open_binary_file(const char *path)
{
#ifdef _MSC_VER
    FILE *file = NULL;
    if (fopen_s(&file, path, "rb") != 0) return NULL;
    return file;
#else
    return fopen(path, "rb");
#endif
}

#define RW_WORLD_ASSET_MAX_BYTES (8u * 1024u * 1024u)

static int read_text_file(const char *path, char **out_text, size_t *out_length)
{
    FILE *file;
    long length;
    char *text;
    size_t read_length;

    if (path == NULL || out_text == NULL || out_length == NULL) return 0;
    *out_text = NULL;
    *out_length = 0u;
    file = open_binary_file(path);
    if (file == NULL) return 0;
    if (fseek(file, 0L, SEEK_END) != 0) {
        (void)fclose(file);
        return 0;
    }
    length = ftell(file);
    if (length <= 0L || (unsigned long)length > (unsigned long)RW_WORLD_ASSET_MAX_BYTES ||
        fseek(file, 0L, SEEK_SET) != 0) {
        (void)fclose(file);
        return 0;
    }
    text = (char *)malloc((size_t)length + 1u);
    if (text == NULL) {
        (void)fclose(file);
        return -1;
    }
    read_length = fread(text, 1u, (size_t)length, file);
    if (read_length != (size_t)length || ferror(file) != 0) {
        free(text);
        (void)fclose(file);
        return 0;
    }
    (void)fclose(file);
    text[read_length] = '\0';
    *out_text = text;
    *out_length = read_length;
    return 1;
}

static RwWorldAssetsStatus load_mesh_pair(
    RwVisualMesh *mesh,
    const char *obj_path,
    const char *mtl_path)
{
    char *obj_text = NULL;
    char *mtl_text = NULL;
    size_t obj_length = 0u;
    size_t mtl_length = 0u;
    int obj_read;
    int mtl_read;
    RwVisualStatus status;

    obj_read = read_text_file(obj_path, &obj_text, &obj_length);
    if (obj_read <= 0) return obj_read < 0 ? RW_WORLD_ASSETS_OUT_OF_MEMORY : RW_WORLD_ASSETS_IO_ERROR;
    mtl_read = read_text_file(mtl_path, &mtl_text, &mtl_length);
    if (mtl_read <= 0) {
        free(obj_text);
        return mtl_read < 0 ? RW_WORLD_ASSETS_OUT_OF_MEMORY : RW_WORLD_ASSETS_IO_ERROR;
    }

    status = rw_obj_load_memory(mesh, obj_text, obj_length);
    if (status == RW_VISUAL_OK) status = rw_mtl_load_memory(mesh, mtl_text, mtl_length);
    free(obj_text);
    free(mtl_text);
    if (status != RW_VISUAL_OK || rw_visual_mesh_validate(mesh) != RW_VISUAL_OK)
        return RW_WORLD_ASSETS_PARSE_ERROR;
    return RW_WORLD_ASSETS_OK;
}

static int make_path(char destination[1024], const char *root, const char *relative)
{
    int written = snprintf(destination, 1024u, "%s/%s", root, relative);
    return written >= 0 && written < 1024;
}

void rw_world_visual_assets_destroy(RwWorldVisualAssets *assets)
{
    if (assets == NULL) return;
    free(assets->arena);
    free(assets->hero);
    free(assets->warden);
    memset(assets, 0, sizeof(*assets));
}

int rw_world_visual_assets_ready(const RwWorldVisualAssets *assets)
{
    return assets != NULL && assets->initialized == 1u &&
        assets->arena != NULL && assets->hero != NULL && assets->warden != NULL &&
        rw_visual_mesh_validate(assets->arena) == RW_VISUAL_OK &&
        rw_visual_mesh_validate(assets->hero) == RW_VISUAL_OK &&
        rw_visual_mesh_validate(assets->warden) == RW_VISUAL_OK;
}

RwWorldAssetsStatus rw_world_visual_assets_load(
    RwWorldVisualAssets *assets,
    const char *asset_root)
{
    const char *root = asset_root;
    char arena_obj[1024], arena_mtl[1024];
    char hero_obj[1024], hero_mtl[1024];
    char warden_obj[1024], warden_mtl[1024];
    RwWorldAssetsStatus status;

    if (assets == NULL) return RW_WORLD_ASSETS_INVALID_ARGUMENT;
    rw_world_visual_assets_destroy(assets);
    if (root == NULL || root[0] == '\0') root = "assets";

    if (!make_path(arena_obj, root, "arenas/court_of_unfinished_stories_lowpoly.obj") ||
        !make_path(arena_mtl, root, "arenas/arena_lowpoly.mtl") ||
        !make_path(hero_obj, root, "models/champion_lowpoly.obj") ||
        !make_path(hero_mtl, root, "models/champion_lowpoly.mtl") ||
        !make_path(warden_obj, root, "models/warden_lowpoly.obj") ||
        !make_path(warden_mtl, root, "models/warden_lowpoly.mtl"))
        return RW_WORLD_ASSETS_INVALID_ARGUMENT;

    assets->arena = (RwVisualMesh *)calloc(1u, sizeof(*assets->arena));
    assets->hero = (RwVisualMesh *)calloc(1u, sizeof(*assets->hero));
    assets->warden = (RwVisualMesh *)calloc(1u, sizeof(*assets->warden));
    if (assets->arena == NULL || assets->hero == NULL || assets->warden == NULL) {
        rw_world_visual_assets_destroy(assets);
        return RW_WORLD_ASSETS_OUT_OF_MEMORY;
    }

    status = load_mesh_pair(assets->arena, arena_obj, arena_mtl);
    if (status == RW_WORLD_ASSETS_OK) status = load_mesh_pair(assets->hero, hero_obj, hero_mtl);
    if (status == RW_WORLD_ASSETS_OK) status = load_mesh_pair(assets->warden, warden_obj, warden_mtl);
    if (status != RW_WORLD_ASSETS_OK) {
        rw_world_visual_assets_destroy(assets);
        return status;
    }
    assets->initialized = 1u;
    return RW_WORLD_ASSETS_OK;
}

const char *rw_world_assets_status_name(RwWorldAssetsStatus status)
{
    switch (status) {
    case RW_WORLD_ASSETS_OK: return "ok";
    case RW_WORLD_ASSETS_INVALID_ARGUMENT: return "invalid argument";
    case RW_WORLD_ASSETS_IO_ERROR: return "cannot read world mesh/material asset";
    case RW_WORLD_ASSETS_PARSE_ERROR: return "OBJ/MTL content is invalid";
    case RW_WORLD_ASSETS_OUT_OF_MEMORY: return "cannot allocate world mesh";
    case RW_WORLD_ASSETS_INCOMPLETE: return "world mesh catalog is incomplete";
    default: return "unknown world asset status";
    }
}
