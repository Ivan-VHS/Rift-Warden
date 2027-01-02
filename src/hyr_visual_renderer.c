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

static float srgb_to_linear(float value)
{
    value = clamp_float(value, 0.0f, 1.0f);
    return value <= 0.04045f
        ? value / 12.92f
        : powf((value + 0.055f) / 1.055f, 2.4f);
}

static Hyr3DVec3 argb_to_linear_rgb(uint32_t color)
{
    return (Hyr3DVec3){
        srgb_to_linear((float)((color >> 16u) & 255u) / 255.0f),
        srgb_to_linear((float)((color >> 8u) & 255u) / 255.0f),
        srgb_to_linear((float)(color & 255u) / 255.0f)
    };
}

static Hyr3DVec3 vec3_multiply(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return (Hyr3DVec3){a.x * b.x, a.y * b.y, a.z * b.z};
}

static Hyr3DVec3 vec3_add_local(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return (Hyr3DVec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

static Hyr3DVec3 vec3_scale_local(Hyr3DVec3 value, float scale)
{
    return (Hyr3DVec3){value.x * scale, value.y * scale, value.z * scale};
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
    style->view_direction = (Hyr3DVec3){0.0f, 0.0f, 1.0f};
    style->ambient_strength = 0.34f;
    style->diffuse_strength = 0.78f;
    style->roughness = 0.62f;
    style->metallic = 0.18f;
    style->exposure = 1.0f;
    style->emission_strength = 0.0f;
    style->fog_density_permille = 0u;
    style->reserved = 0u;
    style->tint_argb = UINT32_C(0xffffffff);
    style->emission_argb = UINT32_C(0xff6c8dad);
    style->fog_argb = UINT32_C(0xff0c1119);
    style->group_visibility = NULL;
    style->group_visibility_count = 0u;
}

RwVisualStatus rw_visual_render_style_from_presentation(
    const RwPresentationFrame *presentation,
    RwVisualRenderStyle *style)
{
    if (presentation == NULL || style == NULL ||
        presentation->mood < RW_MOOD_FROST_COURT ||
        presentation->mood > RW_MOOD_LAST_ECLIPSE ||
        presentation->fog_density_permille > 1000u ||
        presentation->frost_density_permille > 1000u ||
        presentation->ash_density_permille > 1000u ||
        presentation->rift_emission_permille > 1000u ||
        presentation->motion_streak_permille > 1000u ||
        presentation->silhouette_strength_permille > 1000u ||
        presentation->wax_seal_strength_permille > 1000u) {
        return RW_VISUAL_INVALID_ARGUMENT;
    }

    rw_visual_render_style_default(style);
    style->fog_density_permille = presentation->fog_density_permille;

    switch ((RwWorldMood)presentation->mood) {
    case RW_MOOD_FROST_COURT:
        style->light_direction = (Hyr3DVec3){0.24f, 0.86f, 0.46f};
        style->ambient_strength = 0.42f;
        style->diffuse_strength = 0.82f;
        style->roughness = 0.76f;
        style->metallic = 0.08f;
        style->tint_argb = UINT32_C(0xffd7e4ee);
        style->emission_argb = UINT32_C(0xff6c8dad);
        style->fog_argb = UINT32_C(0xff0c1119);
        break;
    case RW_MOOD_FRACTURED_ABYSS:
        style->light_direction = (Hyr3DVec3){0.38f, 0.72f, 0.58f};
        style->ambient_strength = 0.30f;
        style->diffuse_strength = 0.94f;
        style->roughness = 0.48f;
        style->metallic = 0.34f;
        style->tint_argb = UINT32_C(0xffded8e8);
        style->emission_argb = UINT32_C(0xff41d8e8);
        style->fog_argb = UINT32_C(0xff21172b);
        break;
    case RW_MOOD_LAST_ECLIPSE:
        style->light_direction = (Hyr3DVec3){0.52f, 0.42f, 0.74f};
        style->ambient_strength = 0.22f;
        style->diffuse_strength = 1.05f;
        style->roughness = 0.36f;
        style->metallic = 0.56f;
        style->tint_argb = UINT32_C(0xffe2d5ce);
        style->emission_argb = UINT32_C(0xffb64ceb);
        style->fog_argb = UINT32_C(0xff171316);
        break;
    default:
        return RW_VISUAL_INVALID_ARGUMENT;
    }

    style->emission_strength =
        0.04f + 0.40f * ((float)presentation->rift_emission_permille / 1000.0f);
    return RW_VISUAL_OK;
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

static HyrRenderStatus draw_telegraph_line(
    HyrRenderSurface surface,
    int32_t x0,
    int32_t y0,
    int32_t x1,
    int32_t y1,
    uint32_t color)
{
    const Hyr2DPointQ8 a = {x0 * 256, y0 * 256};
    const Hyr2DPointQ8 b = {x1 * 256, y1 * 256};
    return hyr2d_line_aa(surface, a, b, color);
}

RwVisualStatus rw_hyr_draw_combat_telegraph(
    HyrRenderSurface surface,
    int32_t center_x,
    int32_t center_y,
    int32_t radius,
    const RwCombatTelegraph *telegraph)
{
    const int64_t left = (int64_t)center_x - radius;
    const int64_t top = (int64_t)center_y - radius;
    const int64_t right = (int64_t)center_x + radius;
    const int64_t bottom = (int64_t)center_y + radius + 6;
    const int32_t half = radius / 2;
    const int32_t quarter = radius / 4;
    HyrRenderStatus status = HYR_RENDER_OK;
    int32_t urgency_half_span;
    const uint32_t draw_color = telegraph != NULL && telegraph->high_contrast != 0u
        ? UINT32_C(0xffffffff) : (telegraph != NULL ? telegraph->color_argb : 0u);

    if (surface.pixels == NULL || surface.width == 0u || surface.height == 0u ||
        surface.width > HYR_RENDER_MAX_DIMENSION ||
        surface.height > HYR_RENDER_MAX_DIMENSION ||
        surface.pitch_pixels < surface.width ||
        (size_t)surface.pitch_pixels > SIZE_MAX / (size_t)surface.height ||
        (size_t)surface.pitch_pixels * (size_t)surface.height >
            surface.buffer_bytes / sizeof(uint32_t) ||
        telegraph == NULL || telegraph->active > 1u ||
        telegraph->high_contrast > 1u ||
        telegraph->urgency_permille > 1000u ||
        telegraph->glyph > RW_TELEGRAPH_GLYPH_WAX_SEAL ||
        radius < 4 || left < 0 || top < 0 ||
        right >= (int64_t)surface.width ||
        bottom >= (int64_t)surface.height) {
        return RW_VISUAL_INVALID_ARGUMENT;
    }
    if (telegraph->active == 0u ||
        telegraph->glyph == RW_TELEGRAPH_GLYPH_NONE) {
        return RW_VISUAL_OK;
    }

#define RW_TELL_SEG(ax, ay, bx, by) do { \
    status = draw_telegraph_line(surface, (ax), (ay), (bx), (by), draw_color); \
    if (status != HYR_RENDER_OK) return hyr_status_to_visual(status); \
} while (0)

    switch ((RwTelegraphGlyph)telegraph->glyph) {
    case RW_TELEGRAPH_GLYPH_HIGH_ARC:
        RW_TELL_SEG(center_x - radius, center_y + quarter,
                    center_x - half, center_y - quarter);
        RW_TELL_SEG(center_x - half, center_y - quarter,
                    center_x, center_y - half);
        RW_TELL_SEG(center_x, center_y - half,
                    center_x + half, center_y - quarter);
        RW_TELL_SEG(center_x + half, center_y - quarter,
                    center_x + radius, center_y + quarter);
        break;
    case RW_TELEGRAPH_GLYPH_THRUST_LINE:
        RW_TELL_SEG(center_x, center_y - radius,
                    center_x, center_y + radius);
        RW_TELL_SEG(center_x, center_y + radius,
                    center_x - quarter, center_y + half);
        RW_TELL_SEG(center_x, center_y + radius,
                    center_x + quarter, center_y + half);
        break;
    case RW_TELEGRAPH_GLYPH_SWEEP_ARC:
        RW_TELL_SEG(center_x - radius, center_y,
                    center_x - (radius * 3) / 4, center_y - half);
        RW_TELL_SEG(center_x - (radius * 3) / 4, center_y - half,
                    center_x - quarter, center_y - (radius * 3) / 4);
        RW_TELL_SEG(center_x - quarter, center_y - (radius * 3) / 4,
                    center_x + quarter, center_y - (radius * 3) / 4);
        RW_TELL_SEG(center_x + quarter, center_y - (radius * 3) / 4,
                    center_x + (radius * 3) / 4, center_y - half);
        RW_TELL_SEG(center_x + (radius * 3) / 4, center_y - half,
                    center_x + radius, center_y);
        break;
    case RW_TELEGRAPH_GLYPH_RIFT_DIAMOND:
        RW_TELL_SEG(center_x, center_y - radius,
                    center_x + half, center_y);
        RW_TELL_SEG(center_x + half, center_y,
                    center_x, center_y + radius);
        RW_TELL_SEG(center_x, center_y + radius,
                    center_x - half, center_y);
        RW_TELL_SEG(center_x - half, center_y,
                    center_x, center_y - radius);
        RW_TELL_SEG(center_x - radius, center_y,
                    center_x - half, center_y);
        break;
    case RW_TELEGRAPH_GLYPH_VOID_CROSS:
        RW_TELL_SEG(center_x - half, center_y - half,
                    center_x + half, center_y + half);
        RW_TELL_SEG(center_x - half, center_y + half,
                    center_x + half, center_y - half);
        RW_TELL_SEG(center_x, center_y - radius,
                    center_x, center_y + radius);
        RW_TELL_SEG(center_x - radius, center_y,
                    center_x + radius, center_y);
        break;
    case RW_TELEGRAPH_GLYPH_WAX_SEAL:
        RW_TELL_SEG(center_x, center_y - radius,
                    center_x + radius, center_y);
        RW_TELL_SEG(center_x + radius, center_y,
                    center_x, center_y + radius);
        RW_TELL_SEG(center_x, center_y + radius,
                    center_x - radius, center_y);
        RW_TELL_SEG(center_x - radius, center_y,
                    center_x, center_y - radius);
        RW_TELL_SEG(center_x - quarter, center_y,
                    center_x + quarter, center_y);
        break;
    case RW_TELEGRAPH_GLYPH_NONE:
    default:
        return RW_VISUAL_OK;
    }

    urgency_half_span = (int32_t)(((int64_t)radius * telegraph->urgency_permille) / 1000);
    if (urgency_half_span > 0) {
        RW_TELL_SEG(center_x - urgency_half_span, center_y + radius + 5,
                    center_x + urgency_half_span, center_y + radius + 5);
    }
#undef RW_TELL_SEG
    return RW_VISUAL_OK;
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
    Hyr3DVec3 view_direction;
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
        !isfinite(active_style->roughness) ||
        active_style->roughness < 0.045f || active_style->roughness > 1.0f ||
        !isfinite(active_style->metallic) ||
        active_style->metallic < 0.0f || active_style->metallic > 1.0f ||
        !isfinite(active_style->exposure) ||
        active_style->exposure <= 0.0f || active_style->exposure > 8.0f ||
        !isfinite(active_style->emission_strength) ||
        active_style->emission_strength < 0.0f || active_style->emission_strength > 2.0f ||
        active_style->fog_density_permille > 1000u ||
        (active_style->group_visibility == NULL &&
            active_style->group_visibility_count != 0u) ||
        active_style->group_visibility_count > RW_VISUAL_MAX_GROUPS ||
        (active_style->group_visibility != NULL &&
            active_style->group_visibility_count < mesh->group_count) ||
        !vec3_normalize(active_style->light_direction, &light_direction) ||
        !vec3_normalize(active_style->view_direction, &view_direction)) {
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
        Hyr3DVec3 albedo;
        Hyr3DVec3 lit;
        Hyr3DVec3 emission;
        Hyr3DVec3 fog_color;
        Hyr3DVec3 tint;
        float average_depth = 0.0f;
        float fog_factor;
        float material_roughness;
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
            if (!isfinite(clip_position.w)) return RW_VISUAL_INCONSISTENT;
            if (clip_position.w > 1.0e-8f) {
                average_depth += clamp_float(
                    clip_position.z / clip_position.w, 0.0f, 1.0f) / 3.0f;
            }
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

        base_color = mesh->materials[triangle->material_index].color_argb;
        albedo = argb_to_linear_rgb(base_color);
        tint = argb_to_linear_rgb(active_style->tint_argb);
        albedo = vec3_multiply(albedo, tint);
        emission = vec3_scale_local(
            argb_to_linear_rgb(active_style->emission_argb),
            active_style->emission_strength);
        fog_color = argb_to_linear_rgb(active_style->fog_argb);
        material_roughness = active_style->roughness;
        if (mesh->materials[triangle->material_index].shininess != 0u) {
            const float mtl_roughness = sqrtf(
                2.0f / ((float)mesh->materials[triangle->material_index].shininess + 2.0f));
            material_roughness = clamp_float(
                (material_roughness * 0.65f) + (mtl_roughness * 0.35f),
                0.045f, 1.0f);
        }

        clip_status = hyr3d_ggx_lighting(
            normal, view_direction, light_direction, albedo,
            material_roughness, active_style->metallic, &lit);
        if (clip_status != HYR_RENDER_OK) return hyr_status_to_visual(clip_status);

        lit = vec3_scale_local(lit, active_style->diffuse_strength);
        lit = vec3_add_local(lit, vec3_scale_local(albedo, active_style->ambient_strength));
        lit = vec3_add_local(lit, emission);
        fog_factor = ((float)active_style->fog_density_permille / 1000.0f) *
            (1.0f - average_depth) * (1.0f - average_depth);
        fog_factor = clamp_float(fog_factor, 0.0f, 1.0f);
        if (fog_factor > 0.0f) {
            lit = vec3_add_local(
                vec3_scale_local(lit, 1.0f - fog_factor),
                vec3_scale_local(fog_color, fog_factor));
        }
        clip_status = hyr3d_tonemap_aces(lit, active_style->exposure, &color);
        if (clip_status != HYR_RENDER_OK) return hyr_status_to_visual(clip_status);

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
