#include "rift_warden/hyr_presentation.h"

/* Fixed-arena over-the-shoulder composition. World-space fighter anchors
 * remain owned by fixed_duel.c and are never written by this module. */
HyrRenderStatus rw_hyr_build_duel_camera(float aspect_ratio,
    float out_view[16], float out_projection[16]) {
    static const Hyr3DVec3 eye = {1.5f, 2.1f, 4.8f};
    static const Hyr3DVec3 target = {0.0f, 1.35f, -2.25f};
    static const Hyr3DVec3 up = {0.0f, 1.0f, 0.0f};
    const float vertical_fov_radians = 0.9599310886f; /* 55 degrees */
    HyrRenderStatus status;

    if (out_view == NULL || out_projection == NULL)
        return HYR_RENDER_INVALID;

    status = hyr3d_mat4_look_at(eye, target, up, out_view);
    if (status != HYR_RENDER_OK) return status;

    return hyr3d_mat4_perspective_reversed_z(vertical_fov_radians,
        aspect_ratio, 0.05f, 100.0f, out_projection);
}
