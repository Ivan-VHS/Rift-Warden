#ifndef RIFT_WARDEN_HYR_VISUAL_RENDERER_H
#define RIFT_WARDEN_HYR_VISUAL_RENDERER_H

#include "hyr/hyr_render_plus.h"
#include "rift_warden/visual_mesh.h"
#include "rift_warden/presentation.h"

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
    Hyr3DVec3 view_direction;
    float ambient_strength;
    float diffuse_strength;
    float roughness;
    float metallic;
    float exposure;
    float emission_strength;
    uint16_t fog_density_permille;
    uint16_t reserved;
    uint32_t tint_argb;
    uint32_t emission_argb;
    uint32_t fog_argb;
    const uint8_t *group_visibility;
    uint16_t group_visibility_count;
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

/* Derives a PBR, emission and depth-fog profile from the pure phase resolver. */
RwVisualStatus rw_visual_render_style_from_presentation(
    const RwPresentationFrame *presentation,
    RwVisualRenderStyle *style);

/* Draws an already-loaded mesh into a HopeYouRise color/depth target.
 * The optional world matrix is column-major; NULL means identity.
 * Uses face-normal GGX lighting, ACES tonemapping, phase emission and depth fog.
 * Rendering is presentation-only and never changes combat state. */
/* Draws a shape-coded 2D attack tell; geometry remains readable without color. */
RwVisualStatus rw_hyr_draw_combat_telegraph(
    HyrRenderSurface surface,
    int32_t center_x,
    int32_t center_y,
    int32_t radius,
    const RwCombatTelegraph *telegraph);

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
