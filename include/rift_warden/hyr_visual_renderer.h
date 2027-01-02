#ifndef RIFT_WARDEN_HYR_VISUAL_RENDERER_H
#define RIFT_WARDEN_HYR_VISUAL_RENDERER_H

#include "hyr/hyr_material.h"
#include "hyr/hyr_render_plus.h"
#include "rift_warden/visual_mesh.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RwVisualCamera {
    Hyr3DVec3 position;
    Hyr3DVec3 target;
    Hyr3DVec3 up;
    float vertical_fov_degrees;
    float near_plane;
    float far_plane;
} RwVisualCamera;

typedef struct RwVisualRenderStyle {
    Hyr3DVec3 light_direction;
    float ambient_strength;
    float diffuse_strength;
    uint32_t tint_argb;
    const uint8_t *group_visibility;
    uint16_t group_visibility_count;
    Hyr3DVec3 camera_position;
    Hyr3DVec3 ambient_color;
    float ambient_intensity;
    Hyr3DLight lights[HYR3D_MATERIAL_MAX_LIGHTS];
    uint32_t light_count;
    float exposure;
} RwVisualRenderStyle;

typedef struct RwVisualRenderStats {
    uint32_t triangles_submitted;
    uint32_t triangles_after_clip;
    uint32_t triangles_drawn;
    uint32_t triangles_rejected;
    uint32_t triangles_hidden;
} RwVisualRenderStats;

/* Builds a column-major view-projection matrix with Vulkan clip depth and
 * reversed-Z (near -> 1, far -> 0), matching HopeYouRise depth testing. */
RwVisualStatus rw_visual_camera_build_view_projection(
    const RwVisualCamera *camera,
    uint32_t viewport_width,
    uint32_t viewport_height,
    float out_view_projection[16]);

void rw_visual_render_style_default(RwVisualRenderStyle *style);

/* Draws an already-loaded mesh into a HopeYouRise color/depth target.
 * The optional world matrix is column-major; NULL means identity.
 * Rendering is presentation-only and never changes combat state. */
RwVisualStatus rw_hyr_render_mesh(
    const RwVisualMesh *mesh,
    const float world_matrix[16],
    const float view_projection[16],
    Hyr3DTarget target,
    const RwVisualRenderStyle *style,
    RwVisualRenderStats *out_stats);

#ifdef __cplusplus
}
#endif
#endif
