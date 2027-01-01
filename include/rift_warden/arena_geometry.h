#ifndef RIFT_WARDEN_ARENA_GEOMETRY_H
#define RIFT_WARDEN_ARENA_GEOMETRY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum RwGeometryStatus {
    RW_GEOMETRY_OK = 0,
    RW_GEOMETRY_INVALID_ARGUMENT,
    RW_GEOMETRY_BUFFER_SMALL,
    RW_GEOMETRY_INVALID_STYLE
} RwGeometryStatus;

/* Phase presentation variants of one Warden identity, not separate bosses. */
typedef enum RwBossVisualStyle {
    RW_BOSS_VISUAL_EXAMINATION = 1,
    RW_BOSS_VISUAL_FRACTURE = 2
} RwBossVisualStyle;

/* Triangle-soup output: each three consecutive vertices form one triangle.
 * This keeps the authoring path deliberately small and renderer-agnostic. */
typedef struct RwGeometryVertex {
    float x;
    float y;
    float z;
    uint32_t color_argb;
} RwGeometryVertex;

typedef struct RwGeometryMesh {
    RwGeometryVertex *vertices;
    size_t capacity;
    size_t count;
} RwGeometryMesh;

typedef struct RwGeometryRange {
    size_t first_vertex;
    size_t vertex_count;
} RwGeometryRange;

typedef struct RwArenaGeometry {
    RwGeometryRange floor;
    RwGeometryRange floor_seal;
    RwGeometryRange gate;
    RwGeometryRange columns;
    RwGeometryRange braziers;
    RwGeometryRange rubble;
} RwArenaGeometry;

typedef struct RwBossGeometry {
    RwGeometryRange body;
    RwGeometryRange cloak;
    RwGeometryRange head;
    RwGeometryRange weapon;
    RwGeometryRange offhand;
    RwGeometryRange insignia;
} RwBossGeometry;

RwGeometryStatus rw_geometry_mesh_reset(RwGeometryMesh *mesh);
RwGeometryStatus rw_geometry_build_arena(RwGeometryMesh *mesh, RwArenaGeometry *out);
RwGeometryStatus rw_geometry_build_boss(
    RwGeometryMesh *mesh, RwBossVisualStyle style, RwBossGeometry *out);

#ifdef __cplusplus
}
#endif

#endif
