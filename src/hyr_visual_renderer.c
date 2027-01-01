#include "rift_warden/hyr_visual_renderer.h"

#include <limits.h>
#include <math.h>
#include <string.h>

#define RW_PI_F 3.14159265358979323846f
#define RW_DEPTH24_MAX UINT32_C(0x00ffffff)

static int finite_vec3(Hyr3DVec3 value)
{
    return isfinite(value.x) != 0 && isfinite(value.y) != 0 &&
        isfinite(value.z) != 0;
}

static Hyr3DVec3 vec3_sub(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return (Hyr3DVec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

static Hyr3DVec3 vec3_cross(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return (Hyr3DVec3){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

static float vec3_dot(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static int vec3_normalize(Hyr3DVec3 value, Hyr3DVec3 *out)
{
    float length_squared;
    if (out == NULL || !finite_vec3(value)) return 0;
    length_squared = vec3_dot(value, value);
    if (!isfinite(length_squared) || length_squared < 1.0e-16f) return 0;
    {
        float inverse_length = 1.0f / sqrtf(length_squared);
        *out = (Hyr3DVec3){
            value.x * inverse_length,
            value.y * inverse_length,
            value.z * inverse_length
        };
    }
    return finite_vec3(*out);
}

static float clamp_float(float value, float minimum, float maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static uint32_t shade_color(uint32_t color, float shade, uint32_t tint)
{
    uint32_t output = UINT32_C(0xff000000);
    unsigned shift;
    for (shift = 0u; shift <= 16u; shift += 8u) {
        float source = (float)((color >> shift) & 255u);
        float tint_channel = (float)((tint >> shift) & 255u) / 255.0f;
        float value = clamp_float(source * tint_channel * shade, 0.0f, 255.0f);
        output |= (uint32_t)floorf(value + 0.5f) << shift;
    }
    return output;
}

static RwVisualStatus hyr_status_to_visual(HyrRenderStatus status)
{
    switch (status) {
    case HYR_RENDER_OK: return RW_VISUAL_OK;
    case HYR_RENDER_BUFFER_SMALL: return RW_VISUAL_CAPACITY_EXCEEDED;
    case HYR_RENDER_OVERFLOW: return RW_VISUAL_INCONSISTENT;
    case HYR_RENDER_INVALID:
    default: return RW_VISUAL_INVALID_ARGUMENT;
    }
}

RwVisualStatus rw_visual_camera_build_view_projection(
    const RwVisualCamera *camera,
    uint32_t viewport_width,
    uint32_t viewport_height,
    float out_view_projection[16])
{
    Hyr3DVec3 forward, right, up;
    float view[16] = {0.0f};
    float projection[16] = {0.0f};
    float aspect;
    float focal;
    float range;
    float radians;

    if (camera == NULL || out_view_projection == NULL ||
        viewport_width == 0u || viewport_height == 0u ||
        viewport_width > HYR_RENDER_MAX_DIMENSION ||
        viewport_height > HYR_RENDER_MAX_DIMENSION ||
        !finite_vec3(camera->position) || !finite_vec3(camera->target) ||
        !finite_vec3(camera->up) ||
        !isfinite(camera->vertical_fov_degrees) ||
        !isfinite(camera->near_plane) || !isfinite(camera->far_plane) ||
        camera->vertical_fov_degrees <= 10.0f ||
        camera->vertical_fov_degrees >= 120.0f ||
        camera->near_plane <= 0.0f ||
        camera->far_plane <= camera->near_plane) {
        return RW_VISUAL_INVALID_ARGUMENT;
    }

    if (!vec3_normalize(vec3_sub(camera->target, camera->position), &forward))
        return RW_VISUAL_INVALID_ARGUMENT;
    if (!vec3_normalize(vec3_cross(forward, camera->up), &right))
        return RW_VISUAL_INVALID_ARGUMENT;
    up = vec3_cross(right, forward);
    if (!finite_vec3(up)) return RW_VISUAL_INVALID_ARGUMENT;

    /* Column-major right-handed look-at matrix; camera forward is -Z. */
    view[0] = right.x;
    view[4] = right.y;
    view[8] = right.z;
    view[12] = -vec3_dot(right, camera->position);
    view[1] = up.x;
    view[5] = up.y;
    view[9] = up.z;
    view[13] = -vec3_dot(up, camera->position);
    view[2] = -forward.x;
    view[6] = -forward.y;
    view[10] = -forward.z;
    view[14] = vec3_dot(forward, camera->position);
    view[15] = 1.0f;

    aspect = (float)viewport_width / (float)viewport_height;
    radians = camera->vertical_fov_degrees * (RW_PI_F / 180.0f);
    focal = 1.0f / tanf(radians * 0.5f);
    range = camera->far_plane - camera->near_plane;
    if (!isfinite(aspect) || !isfinite(focal) || !isfinite(range) ||
        aspect <= 0.0f || focal <= 0.0f || range <= 0.0f) {
        return RW_VISUAL_INVALID_ARGUMENT;
    }

    /* Reversed-Z: near plane maps to NDC z=1, far plane maps to z=0. */
    projection[0] = focal / aspect;
    projection[5] = focal;
    projection[10] = camera->near_plane / range;
    projection[11] = -1.0f;
    projection[14] = (camera->far_plane * camera->near_plane) / range;

    return hyr_status_to_visual(
        hyr3d_mat4_multiply(projection, view, out_view_projection));
}

void rw_visual_render_style_default(RwVisualRenderStyle *style)
{
    if (style == NULL) return;
    style->light_direction = (Hyr3DVec3){0.35f, 0.80f, 0.48f};
    style->ambient_strength = 0.34f;
    style->diffuse_strength = 0.78f;
    style->tint_argb = UINT32_C(0xffffffff);
    style->group_visibility = NULL;
    style->group_visibility_count = 0u;
}

static int transform_position(
    const float matrix[16],
    RwVisualVec3 point,
    Hyr3DVec3 *out_position)
{
    Hyr3DVec4 transformed;
    HyrRenderStatus status = hyr3d_mat4_transform(matrix,
        (Hyr3DVec4){point.x, point.y, point.z, 1.0f}, &transformed);
    if (status != HYR_RENDER_OK || !isfinite(transformed.w) ||
        fabsf(transformed.w) < 1.0e-8f) return 0;
    out_position->x = transformed.x / transformed.w;
    out_position->y = transformed.y / transformed.w;
    out_position->z = transformed.z / transformed.w;
    return finite_vec3(*out_position);
}

static int clip_to_raster_vertex(
    Hyr3DClipVertex clipped,
    Hyr3DTarget target,
    uint32_t color,
    Hyr3DVertex *out_vertex)
{
    float inverse_w;
    float ndc_x;
    float ndc_y;
    float ndc_z;
    float screen_x;
    float screen_y;
    float screen_x_q8;
    float screen_y_q8;
    float depth;

    if (out_vertex == NULL || !isfinite(clipped.clip.w) ||
        clipped.clip.w <= 1.0e-8f) return 0;
    inverse_w = 1.0f / clipped.clip.w;
    ndc_x = clipped.clip.x * inverse_w;
    ndc_y = clipped.clip.y * inverse_w;
    ndc_z = clipped.clip.z * inverse_w;
    if (!isfinite(ndc_x) || !isfinite(ndc_y) || !isfinite(ndc_z))
        return 0;

    screen_x = (ndc_x * 0.5f + 0.5f) * (float)target.width;
    screen_y = (0.5f - ndc_y * 0.5f) * (float)target.height;
    screen_x_q8 = screen_x * 256.0f;
    screen_y_q8 = screen_y * 256.0f;
    if (screen_x_q8 < (float)INT32_MIN || screen_x_q8 > (float)INT32_MAX ||
        screen_y_q8 < (float)INT32_MIN || screen_y_q8 > (float)INT32_MAX) {
        return 0;
    }
    depth = clamp_float(ndc_z, 0.0f, 1.0f) * (float)RW_DEPTH24_MAX;

    out_vertex->x_q8 = (int32_t)lroundf(screen_x_q8);
    out_vertex->y_q8 = (int32_t)lroundf(screen_y_q8);
    out_vertex->depth24 = (uint32_t)lroundf(depth);
    out_vertex->reciprocal_w = inverse_w;
    out_vertex->color_argb = color;
    return 1;
}

RwVisualStatus rw_hyr_render_mesh(
    const RwVisualMesh *mesh,
    const float world_matrix[16],
    const float view_projection[16],
    Hyr3DTarget target,
    const RwVisualRenderStyle *style,
    RwVisualRenderStats *out_stats)
{
    static const float identity[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    RwVisualRenderStyle default_style;
    const RwVisualRenderStyle *active_style = style;
    const float *model = world_matrix != NULL ? world_matrix : identity;
    Hyr3DVec3 light_direction;
    RwVisualRenderStats stats = {0u,0u,0u,0u,0u};
    uint32_t triangle_index;

    if (mesh == NULL || view_projection == NULL || target.color_argb == NULL ||
        target.depth24 == NULL || target.width == 0u || target.height == 0u ||
        target.width > HYR_RENDER_MAX_DIMENSION ||
        target.height > HYR_RENDER_MAX_DIMENSION ||
        target.pitch_pixels < target.width ||
        (size_t)target.pitch_pixels > SIZE_MAX / (size_t)target.height ||
        rw_visual_mesh_validate(mesh) != RW_VISUAL_OK) {
        return RW_VISUAL_INVALID_ARGUMENT;
    }
    {
        size_t required_pixels =
            (size_t)target.pitch_pixels * (size_t)target.height;
        if (required_pixels > target.color_bytes / sizeof(uint32_t) ||
            required_pixels > target.depth_bytes / sizeof(uint32_t)) {
            return RW_VISUAL_INVALID_ARGUMENT;
        }
    }
    if (active_style == NULL) {
        rw_visual_render_style_default(&default_style);
        active_style = &default_style;
    }
    if (!isfinite(active_style->ambient_strength) ||
        !isfinite(active_style->diffuse_strength) ||
        active_style->ambient_strength < 0.0f ||
        active_style->ambient_strength > 1.0f ||
        active_style->diffuse_strength < 0.0f ||
        active_style->diffuse_strength > 2.0f ||
        (active_style->group_visibility == NULL &&
            active_style->group_visibility_count != 0u) ||
        active_style->group_visibility_count > RW_VISUAL_MAX_GROUPS ||
        (active_style->group_visibility != NULL &&
            active_style->group_visibility_count < mesh->group_count) ||
        !vec3_normalize(active_style->light_direction, &light_direction)) {
        return RW_VISUAL_INVALID_ARGUMENT;
    }

    stats.triangles_submitted = mesh->triangle_count;
    for (triangle_index = 0u; triangle_index < mesh->triangle_count; ++triangle_index) {
        const RwVisualTriangle *triangle = &mesh->triangles[triangle_index];
        Hyr3DVec3 world[3];
        Hyr3DClipVertex input[3];
        Hyr3DClipVertex clipped[HYR3D_CLIP_VERTEX_CAPACITY];
        size_t clipped_count = 0u;
        Hyr3DVec3 edge_a;
        Hyr3DVec3 edge_b;
        Hyr3DVec3 normal;
        float lambert;
        float shade;
        uint32_t base_color;
        uint32_t color;
        unsigned vertex_index;
        HyrRenderStatus clip_status;

        if (active_style->group_visibility != NULL &&
            active_style->group_visibility[triangle->group_index] == 0u) {
            ++stats.triangles_hidden;
            continue;
        }

        for (vertex_index = 0u; vertex_index < 3u; ++vertex_index) {
            const RwVisualVec3 *source =
                &mesh->vertices[triangle->vertex[vertex_index]];
            Hyr3DVec4 clip_position;
            if (!transform_position(model, *source, &world[vertex_index]))
                return RW_VISUAL_INCONSISTENT;
            clip_status = hyr3d_mat4_transform(view_projection,
                (Hyr3DVec4){world[vertex_index].x, world[vertex_index].y,
                            world[vertex_index].z, 1.0f},
                &clip_position);
            if (clip_status != HYR_RENDER_OK) return hyr_status_to_visual(clip_status);
            input[vertex_index].clip = clip_position;
            input[vertex_index].attributes[0] = 0.0f;
            input[vertex_index].attributes[1] = 0.0f;
            input[vertex_index].attributes[2] = 0.0f;
            input[vertex_index].attributes[3] = 1.0f;
        }

        edge_a = vec3_sub(world[1], world[0]);
        edge_b = vec3_sub(world[2], world[0]);
        normal = vec3_cross(edge_a, edge_b);
        if (!vec3_normalize(normal, &normal)) {
            ++stats.triangles_rejected;
            continue;
        }

        lambert = fmaxf(vec3_dot(normal, light_direction), 0.0f);
        shade = clamp_float(active_style->ambient_strength +
            active_style->diffuse_strength * lambert, 0.0f, 1.0f);
        base_color = mesh->materials[triangle->material_index].color_argb;
        color = shade_color(base_color, shade, active_style->tint_argb);

        clip_status = hyr3d_clip_triangle(input, clipped,
            HYR3D_CLIP_VERTEX_CAPACITY, &clipped_count);
        if (clip_status != HYR_RENDER_OK) return hyr_status_to_visual(clip_status);
        if (clipped_count < 3u) {
            ++stats.triangles_rejected;
            continue;
        }
        stats.triangles_after_clip += (uint32_t)(clipped_count - 2u);

        for (size_t fan_index = 1u; fan_index + 1u < clipped_count; ++fan_index) {
            Hyr3DVertex a, b, c;
            HyrRenderStatus raster_status;
            if (!clip_to_raster_vertex(clipped[0], target, color, &a) ||
                !clip_to_raster_vertex(clipped[fan_index], target, color, &b) ||
                !clip_to_raster_vertex(clipped[fan_index + 1u], target, color, &c)) {
                ++stats.triangles_rejected;
                continue;
            }
            raster_status = hyr3d_raster_triangle(target, a, b, c);
            if (raster_status != HYR_RENDER_OK) return hyr_status_to_visual(raster_status);
            ++stats.triangles_drawn;
        }
    }

    if (out_stats != NULL) *out_stats = stats;
    return RW_VISUAL_OK;
}
