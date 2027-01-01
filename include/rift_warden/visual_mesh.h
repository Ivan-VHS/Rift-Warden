#ifndef RIFT_WARDEN_VISUAL_MESH_H
#define RIFT_WARDEN_VISUAL_MESH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RW_VISUAL_MAX_VERTICES 4096u
#define RW_VISUAL_MAX_TRIANGLES 8192u
#define RW_VISUAL_MAX_MATERIALS 32u
#define RW_VISUAL_MAX_GROUPS 128u
#define RW_VISUAL_NAME_CAPACITY 48u
#define RW_VISUAL_LINE_CAPACITY 256u
#define RW_VISUAL_MAX_FACE_VERTICES 64u

typedef enum RwVisualStatus {
    RW_VISUAL_OK = 0,
    RW_VISUAL_INVALID_ARGUMENT,
    RW_VISUAL_MALFORMED,
    RW_VISUAL_CAPACITY_EXCEEDED,
    RW_VISUAL_INCONSISTENT
} RwVisualStatus;

typedef struct RwVisualVec3 {
    float x;
    float y;
    float z;
} RwVisualVec3;

typedef struct RwVisualMaterial {
    char name[RW_VISUAL_NAME_CAPACITY];
    uint32_t color_argb;
    uint16_t shininess;
    uint16_t reserved;
} RwVisualMaterial;

typedef struct RwVisualTriangle {
    uint32_t vertex[3];
    uint16_t material_index;
    uint16_t group_index;
} RwVisualTriangle;

typedef struct RwVisualMesh {
    RwVisualVec3 vertices[RW_VISUAL_MAX_VERTICES];
    RwVisualTriangle triangles[RW_VISUAL_MAX_TRIANGLES];
    RwVisualMaterial materials[RW_VISUAL_MAX_MATERIALS];
    char groups[RW_VISUAL_MAX_GROUPS][RW_VISUAL_NAME_CAPACITY];
    uint32_t vertex_count;
    uint32_t triangle_count;
    uint16_t material_count;
    uint16_t group_count;
} RwVisualMesh;

/* Loads the geometry subset used by Rift Warden: v, o, g, usemtl and f.
 * Faces are fan-triangulated. Positive and negative vertex indices are accepted.
 * Texture coordinates and authored normals are intentionally ignored. */
RwVisualStatus rw_obj_load_memory(
    RwVisualMesh *mesh,
    const char *text,
    size_t text_length);

/* Applies Kd and Ns values to material names already referenced by OBJ.
 * Unknown MTL directives are ignored so the source files remain portable. */
RwVisualStatus rw_mtl_load_memory(
    RwVisualMesh *mesh,
    const char *text,
    size_t text_length);

RwVisualStatus rw_visual_mesh_validate(const RwVisualMesh *mesh);
RwVisualStatus rw_visual_material_set_color(
    RwVisualMesh *mesh,
    const char *name,
    uint32_t color_argb);
int rw_visual_material_index(const RwVisualMesh *mesh, const char *name);
int rw_visual_group_index(const RwVisualMesh *mesh, const char *name);

#ifdef __cplusplus
}
#endif
#endif
