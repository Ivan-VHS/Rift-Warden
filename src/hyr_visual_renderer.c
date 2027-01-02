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
    memset(style, 0, sizeof(*style));
    style->light_direction = (Hyr3DVec3){0.35f, 0.80f, 0.48f};
    style->ambient_strength = 0.34f;
    style->diffuse_strength = 0.78f;
    style->tint_argb = UINT32_C(0xffffffff);
    style->group_visibility = NULL;
    style->group_visibility_count = 0u;
    style->camera_position = (Hyr3DVec3){5.2f, 5.5f, 10.8f};
    style->ambient_color = (Hyr3DVec3){0.34f, 0.39f, 0.50f};
    style->ambient_intensity = 0.38f;
    style->exposure = 1.18f;
    style->light_count = 4u;
    style->lights[0] = (Hyr3DLight){
        {-0.35f, 0.82f, 0.44f}, {1.0f, 0.78f, 0.56f}, 3.6f
    };
    style->lights[1] = (Hyr3DLight){
        {0.72f, 0.34f, 0.58f}, {0.38f, 0.54f, 1.0f}, 1.35f
    };
    style->lights[2] = (Hyr3DLight){
        {0.12f, 0.48f, -0.90f}, {0.60f, 0.74f, 1.0f}, 2.3f
    };
    style->lights[3] = (Hyr3DLight){
        {-0.88f, 0.22f, 0.12f}, {1.0f, 0.28f, 0.10f}, 0.82f
    };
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

static int transform_normal(
    const float matrix[16],
    RwVisualVec3 source,
    Hyr3DVec3 *out_normal)
{
    const float a00 = matrix[0], a01 = matrix[4], a02 = matrix[8];
    const float a10 = matrix[1], a11 = matrix[5], a12 = matrix[9];
    const float a20 = matrix[2], a21 = matrix[6], a22 = matrix[10];
    const float c00 = a11 * a22 - a12 * a21;
    const float c01 = a12 * a20 - a10 * a22;
    const float c02 = a10 * a21 - a11 * a20;
    const float c10 = a02 * a21 - a01 * a22;
    const float c11 = a00 * a22 - a02 * a20;
    const float c12 = a01 * a20 - a00 * a21;
    const float c20 = a01 * a12 - a02 * a11;
    const float c21 = a02 * a10 - a00 * a12;
    const float c22 = a00 * a11 - a01 * a10;
    const float determinant = a00 * c00 + a01 * c01 + a02 * c02;
    Hyr3DVec3 normal;
    if (out_normal == NULL || !isfinite(determinant) ||
        fabsf(determinant) < 1.0e-10f) return 0;
    normal.x = (c00 * source.x + c01 * source.y + c02 * source.z) / determinant;
    normal.y = (c10 * source.x + c11 * source.y + c12 * source.z) / determinant;
    normal.z = (c20 * source.x + c21 * source.y + c22 * source.z) / determinant;
    return vec3_normalize(normal, out_normal);
}

static float raster_color_channel(float value)
{
    return clamp_float(value, 0.0f, 255.0f);
}

static uint8_t raster_color_byte(float value)
{
    return (uint8_t)lroundf(raster_color_channel(value));
}

static uint32_t clipped_vertex_color(const Hyr3DClipVertex *vertex)
{
    return ((uint32_t)raster_color_byte(vertex->attributes[3]) << 24u) |
        ((uint32_t)raster_color_byte(vertex->attributes[0]) << 16u) |
        ((uint32_t)raster_color_byte(vertex->attributes[1]) << 8u) |
        (uint32_t)raster_color_byte(vertex->attributes[2]);
}

static int clip_to_raster_vertex(
    Hyr3DClipVertex clipped,
    Hyr3DTarget target,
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
    out_vertex->color_argb = clipped_vertex_color(&clipped);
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
    Hyr3DLightingEnvironment lighting;
    Hyr3DLight frame_lights[HYR3D_MATERIAL_MAX_LIGHTS];
    RwVisualRenderStats stats = {0u,0u,0u,0u,0u};
    uint32_t triangle_index;
    Hyr3DVec3 fallback_direction;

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
        !finite_vec3(active_style->camera_position) ||
        !finite_vec3(active_style->ambient_color) ||
        !isfinite(active_style->ambient_intensity) ||
        active_style->ambient_intensity < 0.0f ||
        active_style->ambient_intensity > HYR3D_MATERIAL_MAX_HDR_VALUE ||
        !isfinite(active_style->exposure) || active_style->exposure <= 0.0f ||
        active_style->exposure > 16.0f ||
        active_style->light_count > HYR3D_MATERIAL_MAX_LIGHTS ||
        (active_style->light_count == 0u &&
            !vec3_normalize(active_style->light_direction,
                &lighting.camera_position))) {
        return RW_VISUAL_INVALID_ARGUMENT;
    }

    lighting.camera_position = active_style->camera_position;
    lighting.ambient_color = active_style->ambient_color;
    lighting.ambient_intensity = active_style->ambient_intensity;
    lighting.exposure = active_style->exposure;
    lighting.lights = frame_lights;
    if (active_style->light_count == 0u) {
        frame_lights[0] = (Hyr3DLight){
            active_style->light_direction, {1.0f, 1.0f, 1.0f},
            active_style->diffuse_strength
        };
        lighting.light_count = 1u;
    } else {
        uint32_t light_index;
        for (light_index = 0u; light_index < active_style->light_count; ++light_index) {
            frame_lights[light_index] = active_style->lights[light_index];
            frame_lights[light_index].intensity *=
                active_style->diffuse_strength / 0.78f;
        }
        lighting.light_count = active_style->light_count;
    }
    if (hyr3d_lighting_environment_validate(&lighting) != HYR_RENDER_OK)
        return RW_VISUAL_INVALID_ARGUMENT;

    stats.triangles_submitted = mesh->triangle_count;
    for (triangle_index = 0u; triangle_index < mesh->triangle_count; ++triangle_index) {
        const RwVisualTriangle *triangle = &mesh->triangles[triangle_index];
        Hyr3DVec3 world[3];
        Hyr3DClipVertex input[3];
        Hyr3DClipVertex clipped[HYR3D_CLIP_VERTEX_CAPACITY];
        size_t clipped_count = 0u;
        Hyr3DVec3 edge_a;
        Hyr3DVec3 edge_b;
        Hyr3DVec3 face_normal;
        const RwVisualMaterial *source_material =
            &mesh->materials[triangle->material_index];
        Hyr3DMaterial material;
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
        }

        edge_a = vec3_sub(world[1], world[0]);
        edge_b = vec3_sub(world[2], world[0]);
        face_normal = vec3_cross(edge_a, edge_b);
        if (!vec3_normalize(face_normal, &face_normal)) {
            ++stats.triangles_rejected;
            continue;
        }

        material.base_color = (Hyr3DVec3){
            (float)((source_material->color_argb >> 16u) & 255u) / 255.0f *
                (float)((active_style->tint_argb >> 16u) & 255u) / 255.0f,
            (float)((source_material->color_argb >> 8u) & 255u) / 255.0f *
                (float)((active_style->tint_argb >> 8u) & 255u) / 255.0f,
            (float)(source_material->color_argb & 255u) / 255.0f *
                (float)(active_style->tint_argb & 255u) / 255.0f
        };
        material.opacity = source_material->opacity *
            (float)((active_style->tint_argb >> 24u) & 255u) / 255.0f;
        material.metallic = source_material->metallic;
        material.roughness = source_material->roughness;
        material.ambient_occlusion = source_material->ambient_occlusion;
        material.emissive = (Hyr3DVec3){
            source_material->emissive.x,
            source_material->emissive.y,
            source_material->emissive.z
        };
        material.clearcoat = source_material->clearcoat;
        material.clearcoat_roughness = source_material->clearcoat_roughness;
        if (hyr3d_material_validate(&material) != HYR_RENDER_OK)
            return RW_VISUAL_INCONSISTENT;

        for (vertex_index = 0u; vertex_index < 3u; ++vertex_index) {
            const uint32_t vertex_id = triangle->vertex[vertex_index];
            Hyr3DVec3 world_normal = face_normal;
            Hyr3DFragment fragment;
            uint32_t shaded;
            if (mesh->normals_valid != 0u &&
                !transform_normal(model, mesh->normals[vertex_id],
                    &world_normal)) return RW_VISUAL_INCONSISTENT;
            if (!transform_normal(identity, (RwVisualVec3){
                    world_normal.x, world_normal.y, world_normal.z},
                    &world_normal)) return RW_VISUAL_INCONSISTENT;
            fragment.world_position = world[vertex_index];
            fragment.world_normal = world_normal;
            if (hyr3d_material_shade_argb(&material, &fragment,
                    &lighting, &shaded) != HYR_RENDER_OK)
                return RW_VISUAL_INCONSISTENT;
            input[vertex_index].attributes[0] =
                (float)((shaded >> 16u) & 255u);
            input[vertex_index].attributes[1] =
                (float)((shaded >> 8u) & 255u);
            input[vertex_index].attributes[2] =
                (float)(shaded & 255u);
            input[vertex_index].attributes[3] =
                (float)((shaded >> 24u) & 255u);
        }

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
            if (!clip_to_raster_vertex(clipped[0], target, &a) ||
                !clip_to_raster_vertex(clipped[fan_index], target, &b) ||
                !clip_to_raster_vertex(clipped[fan_index + 1u], target, &c)) {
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
