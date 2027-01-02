#include "rift_warden/presentation.h"

#ifdef RW_HAS_HYR

#include <math.h>
#include <stdint.h>
#include <string.h>

#define RW_PI_F 3.14159265358979323846f
#define RW_SHADOW_SIZE 64u
#define RW_SHADOW_RECEIVER UINT32_C(0x00800000)
#define RW_SHADOW_OCCLUDER UINT32_C(0x00b80000)
#define RW_DEPTH_MAX UINT32_C(0x00ffffff)

typedef struct RwMaterial {
    Hyr3DVec3 albedo;
    Hyr3DVec3 emissive;
    float roughness;
    float metallic;
} RwMaterial;

typedef struct RwCamera {
    Hyr3DVec3 position;
    Hyr3DVec3 forward;
    Hyr3DVec3 right;
    Hyr3DVec3 up;
    float focal;
    float aspect;
    float near_plane;
    float far_plane;
} RwCamera;

static Hyr3DVec3 rw_vec3(float x, float y, float z)
{
    return (Hyr3DVec3){x, y, z};
}

static Hyr3DVec3 rw_add(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return rw_vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static Hyr3DVec3 rw_sub(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return rw_vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static Hyr3DVec3 rw_scale(Hyr3DVec3 value, float scale)
{
    return rw_vec3(value.x * scale, value.y * scale, value.z * scale);
}

static float rw_dot(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static Hyr3DVec3 rw_cross(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return rw_vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

static int rw_normalize(Hyr3DVec3 value, Hyr3DVec3 *out)
{
    float length_squared;
    if (out == NULL) return 0;
    length_squared = rw_dot(value, value);
    if (!isfinite(length_squared) || length_squared < 1.0e-12f) return 0;
    *out = rw_scale(value, 1.0f / sqrtf(length_squared));
    return isfinite(out->x) && isfinite(out->y) && isfinite(out->z);
}

static float rw_clamp(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static float rw_pose_value(int16_t value)
{
    return (float)value / 32767.0f;
}

static HyrRenderStatus rw_camera_init(
    RwCamera *camera,
    uint32_t width,
    uint32_t height,
    float camera_height,
    float camera_distance)
{
    Hyr3DVec3 world_up = {0.0f, 1.0f, 0.0f};
    Hyr3DVec3 target = {0.0f, 1.25f, -2.4f};
    if (camera == NULL || width == 0u || height == 0u) return HYR_RENDER_INVALID;
    camera->position = rw_vec3(0.0f, camera_height, camera_distance);
    if (!rw_normalize(rw_sub(target, camera->position), &camera->forward))
        return HYR_RENDER_INVALID;
    if (!rw_normalize(rw_cross(camera->forward, world_up), &camera->right))
        return HYR_RENDER_INVALID;
    camera->up = rw_cross(camera->right, camera->forward);
    camera->focal = 1.0f / tanf(0.436332313f);
    camera->aspect = (float)width / (float)height;
    camera->near_plane = 0.12f;
    camera->far_plane = 80.0f;
    return HYR_RENDER_OK;
}

static Hyr3DVec4 rw_project_vertex(const RwCamera *camera, Hyr3DVec3 world)
{
    Hyr3DVec3 relative = rw_sub(world, camera->position);
    float x = rw_dot(relative, camera->right);
    float y = rw_dot(relative, camera->up);
    float z = rw_dot(relative, camera->forward);
    float near_plane = camera->near_plane;
    float far_plane = camera->far_plane;
    float clip_z = near_plane * (far_plane - z) / (far_plane - near_plane);
    return (Hyr3DVec4){
        x * camera->focal / camera->aspect,
        y * camera->focal,
        clip_z,
        z
    };
}

static HyrRenderStatus rw_draw_triangle(
    Hyr3DTarget target,
    const RwCamera *camera,
    Hyr3DVec3 light_direction,
    Hyr3DVec3 a,
    Hyr3DVec3 b,
    Hyr3DVec3 c,
    const RwMaterial *material,
    float shadow_visibility,
    float exposure)
{
    Hyr3DVec3 normal;
    Hyr3DVec3 center;
    Hyr3DVec3 view_direction;
    Hyr3DVec3 lighting;
    Hyr3DClipVertex input[3];
    Hyr3DClipVertex clipped[HYR3D_CLIP_VERTEX_CAPACITY];
    size_t clipped_count = 0u;
    HyrRenderStatus status;
    uint32_t flat_color;
    float distance;
    float fog;
    float shade;

    if (camera == NULL || material == NULL) return HYR_RENDER_INVALID;
    if (!rw_normalize(rw_cross(rw_sub(b, a), rw_sub(c, a)), &normal))
        return HYR_RENDER_OK;

    center = rw_scale(rw_add(rw_add(a, b), c), 1.0f / 3.0f);
    if (!rw_normalize(rw_sub(camera->position, center), &view_direction))
        return HYR_RENDER_OK;

    status = hyr3d_ggx_lighting(
        normal, view_direction, light_direction,
        material->albedo, material->roughness, material->metallic, &lighting);
    if (status != HYR_RENDER_OK) return status;

    shade = rw_clamp(shadow_visibility, 0.0f, 1.0f);
    lighting.x = (lighting.x + material->albedo.x * 0.14f) * shade +
        material->emissive.x;
    lighting.y = (lighting.y + material->albedo.y * 0.14f) * shade +
        material->emissive.y;
    lighting.z = (lighting.z + material->albedo.z * 0.14f) * shade +
        material->emissive.z;

    distance = sqrtf(rw_dot(rw_sub(center, camera->position),
                            rw_sub(center, camera->position)));
    fog = rw_clamp((distance - 8.0f) / 24.0f, 0.0f, 0.58f);
    lighting.x = lighting.x * (1.0f - fog) + 0.022f * fog;
    lighting.y = lighting.y * (1.0f - fog) + 0.031f * fog;
    lighting.z = lighting.z * (1.0f - fog) + 0.047f * fog;

    status = hyr3d_tonemap_aces(lighting, exposure, &flat_color);
    if (status != HYR_RENDER_OK) return status;

    input[0] = (Hyr3DClipVertex){rw_project_vertex(camera, a), {1.0f, 1.0f, 1.0f, 1.0f}};
    input[1] = (Hyr3DClipVertex){rw_project_vertex(camera, b), {1.0f, 1.0f, 1.0f, 1.0f}};
    input[2] = (Hyr3DClipVertex){rw_project_vertex(camera, c), {1.0f, 1.0f, 1.0f, 1.0f}};

    status = hyr3d_clip_triangle(
        input, clipped, HYR3D_CLIP_VERTEX_CAPACITY, &clipped_count);
    if (status != HYR_RENDER_OK) return status;
    if (clipped_count < 3u) return HYR_RENDER_OK;

    for (size_t index = 1u; index + 1u < clipped_count; ++index) {
        const Hyr3DClipVertex tri[3] = {
            clipped[0], clipped[index], clipped[index + 1u]
        };
        Hyr3DVertex raster[3];

        for (size_t vertex = 0u; vertex < 3u; ++vertex) {
            const float w = tri[vertex].clip.w;
            double ndc_x;
            double ndc_y;
            double ndc_z;
            double pixel_x;
            double pixel_y;
            double depth;
            if (!isfinite(w) || w <= 0.0f) return HYR_RENDER_OVERFLOW;
            ndc_x = (double)tri[vertex].clip.x / (double)w;
            ndc_y = (double)tri[vertex].clip.y / (double)w;
            ndc_z = (double)tri[vertex].clip.z / (double)w;
            pixel_x = (ndc_x * 0.5 + 0.5) * (double)target.width * 256.0;
            pixel_y = (0.5 - ndc_y * 0.5) * (double)target.height * 256.0;
            depth = rw_clamp((float)ndc_z, 0.0f, 1.0f) * (double)RW_DEPTH_MAX;
            if (!isfinite(pixel_x) || !isfinite(pixel_y) ||
                pixel_x < -8388608.0 || pixel_x > 8388608.0 ||
                pixel_y < -8388608.0 || pixel_y > 8388608.0) {
                return HYR_RENDER_OVERFLOW;
            }
            raster[vertex] = (Hyr3DVertex){
                (int32_t)llround(pixel_x),
                (int32_t)llround(pixel_y),
                (uint32_t)llround(depth),
                1.0f / w,
                flat_color
            };
        }
        status = hyr3d_raster_triangle(target, raster[0], raster[1], raster[2]);
        if (status != HYR_RENDER_OK) return status;
    }
    return HYR_RENDER_OK;
}

static HyrRenderStatus rw_draw_quad(
    Hyr3DTarget target, const RwCamera *camera, Hyr3DVec3 light,
    Hyr3DVec3 a, Hyr3DVec3 b, Hyr3DVec3 c, Hyr3DVec3 d,
    const RwMaterial *material, float shadow, float exposure)
{
    HyrRenderStatus status = rw_draw_triangle(
        target, camera, light, a, b, c, material, shadow, exposure);
    if (status != HYR_RENDER_OK) return status;
    return rw_draw_triangle(
        target, camera, light, a, c, d, material, shadow, exposure);
}

static HyrRenderStatus rw_draw_box(
    Hyr3DTarget target, const RwCamera *camera, Hyr3DVec3 light,
    Hyr3DVec3 center, Hyr3DVec3 half, const RwMaterial *material,
    float exposure)
{
    Hyr3DVec3 p[8];
    HyrRenderStatus status;
    const float x0 = center.x - half.x, x1 = center.x + half.x;
    const float y0 = center.y - half.y, y1 = center.y + half.y;
    const float z0 = center.z - half.z, z1 = center.z + half.z;

    p[0] = rw_vec3(x0, y0, z0); p[1] = rw_vec3(x1, y0, z0);
    p[2] = rw_vec3(x1, y1, z0); p[3] = rw_vec3(x0, y1, z0);
    p[4] = rw_vec3(x0, y0, z1); p[5] = rw_vec3(x1, y0, z1);
    p[6] = rw_vec3(x1, y1, z1); p[7] = rw_vec3(x0, y1, z1);

    status = rw_draw_quad(target, camera, light, p[0], p[3], p[2], p[1], material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_quad(target, camera, light, p[4], p[5], p[6], p[7], material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_quad(target, camera, light, p[0], p[4], p[7], p[3], material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_quad(target, camera, light, p[1], p[2], p[6], p[5], material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_quad(target, camera, light, p[0], p[1], p[5], p[4], material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    return rw_draw_quad(target, camera, light, p[3], p[7], p[6], p[2], material, 1.0f, exposure);
}

static HyrRenderStatus rw_draw_beam(
    Hyr3DTarget target, const RwCamera *camera, Hyr3DVec3 light,
    Hyr3DVec3 from, Hyr3DVec3 to, float radius, float thickness,
    const RwMaterial *material, float exposure)
{
    Hyr3DVec3 axis, reference, side, depth;
    Hyr3DVec3 a0, a1, a2, a3, b0, b1, b2, b3;
    HyrRenderStatus status;

    if (!rw_normalize(rw_sub(to, from), &axis)) return HYR_RENDER_OK;
    reference = fabsf(axis.y) < 0.88f
        ? rw_vec3(0.0f, 1.0f, 0.0f) : rw_vec3(1.0f, 0.0f, 0.0f);
    if (!rw_normalize(rw_cross(axis, reference), &side)) return HYR_RENDER_OK;
    if (!rw_normalize(rw_cross(axis, side), &depth)) return HYR_RENDER_OK;
    side = rw_scale(side, radius);
    depth = rw_scale(depth, thickness);

    a0 = rw_add(rw_add(from, side), depth);
    a1 = rw_add(rw_sub(from, side), depth);
    a2 = rw_sub(rw_sub(from, side), depth);
    a3 = rw_add(rw_sub(from, depth), side);
    b0 = rw_add(rw_add(to, side), depth);
    b1 = rw_add(rw_sub(to, side), depth);
    b2 = rw_sub(rw_sub(to, side), depth);
    b3 = rw_add(rw_sub(to, depth), side);

    status = rw_draw_quad(target, camera, light, a0, a1, b1, b0, material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_quad(target, camera, light, a1, a2, b2, b1, material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_quad(target, camera, light, a2, a3, b3, b2, material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_quad(target, camera, light, a3, a0, b0, b3, material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_quad(target, camera, light, a0, b0, b3, a3, material, 1.0f, exposure);
    if (status != HYR_RENDER_OK) return status;
    return rw_draw_quad(target, camera, light, a1, a2, b2, b1, material, 1.0f, exposure);
}

static HyrRenderStatus rw_draw_octahedron(
    Hyr3DTarget target, const RwCamera *camera, Hyr3DVec3 light,
    Hyr3DVec3 center, float radius, float height,
    const RwMaterial *material, float exposure)
{
    Hyr3DVec3 top = rw_add(center, rw_vec3(0.0f, height, 0.0f));
    Hyr3DVec3 bottom = rw_sub(center, rw_vec3(0.0f, height, 0.0f));
    Hyr3DVec3 ring[4] = {
        rw_add(center, rw_vec3(radius, 0.0f, 0.0f)),
        rw_add(center, rw_vec3(0.0f, 0.0f, radius)),
        rw_add(center, rw_vec3(-radius, 0.0f, 0.0f)),
        rw_add(center, rw_vec3(0.0f, 0.0f, -radius))
    };
    HyrRenderStatus status;
    for (size_t i = 0u; i < 4u; ++i) {
        size_t next = (i + 1u) % 4u;
        status = rw_draw_triangle(target, camera, light, top, ring[i], ring[next],
                                  material, 1.0f, exposure);
        if (status != HYR_RENDER_OK) return status;
        status = rw_draw_triangle(target, camera, light, bottom, ring[next], ring[i],
                                  material, 1.0f, exposure);
        if (status != HYR_RENDER_OK) return status;
    }
    return HYR_RENDER_OK;
}

static void rw_shadow_stamp(
    uint32_t depth[RW_SHADOW_SIZE * RW_SHADOW_SIZE],
    float world_x,
    float world_z,
    float radius_x,
    float radius_z)
{
    for (uint32_t y = 0u; y < RW_SHADOW_SIZE; ++y) {
        for (uint32_t x = 0u; x < RW_SHADOW_SIZE; ++x) {
            float px = -5.0f + ((float)x + 0.5f) * (10.0f / (float)RW_SHADOW_SIZE);
            float pz = -10.0f + ((float)y + 0.5f) * (15.0f / (float)RW_SHADOW_SIZE);
            float dx = (px - world_x) / radius_x;
            float dz = (pz - world_z) / radius_z;
            if (dx * dx + dz * dz <= 1.0f) {
                size_t at = (size_t)y * RW_SHADOW_SIZE + (size_t)x;
                depth[at] = RW_SHADOW_OCCLUDER;
            }
        }
    }
}

static float rw_floor_shadow(
    const Hyr3DShadowMap *map,
    float world_x,
    float world_z)
{
    float u = (world_x + 5.0f) / 10.0f;
    float v = (world_z + 10.0f) / 15.0f;
    float visibility = 1.0f;
    if (hyr3d_shadow_pcf_3x3(
            *map, u, v, RW_SHADOW_RECEIVER, UINT32_C(0x00008000),
            &visibility) != HYR_RENDER_OK) {
        return 1.0f;
    }
    return 0.42f + visibility * 0.58f;
}

static HyrRenderStatus rw_draw_ring(
    Hyr3DTarget target, const RwCamera *camera, Hyr3DVec3 light,
    float center_x, float center_z, float inner_radius, float outer_radius,
    float y, uint32_t segments, const RwMaterial *material, float exposure)
{
    HyrRenderStatus status;
    if (segments < 3u || segments > 128u) return HYR_RENDER_INVALID;
    for (uint32_t i = 0u; i < segments; ++i) {
        float a0 = (2.0f * RW_PI_F * (float)i) / (float)segments;
        float a1 = (2.0f * RW_PI_F * (float)(i + 1u)) / (float)segments;
        Hyr3DVec3 outer0 = rw_vec3(center_x + cosf(a0) * outer_radius, y,
                                   center_z + sinf(a0) * outer_radius);
        Hyr3DVec3 outer1 = rw_vec3(center_x + cosf(a1) * outer_radius, y,
                                   center_z + sinf(a1) * outer_radius);
        Hyr3DVec3 inner0 = rw_vec3(center_x + cosf(a0) * inner_radius, y,
                                   center_z + sinf(a0) * inner_radius);
        Hyr3DVec3 inner1 = rw_vec3(center_x + cosf(a1) * inner_radius, y,
                                   center_z + sinf(a1) * inner_radius);
        status = rw_draw_triangle(target, camera, light,
            outer0, inner1, outer1, material, 1.0f, exposure);
        if (status != HYR_RENDER_OK) return status;
        status = rw_draw_triangle(target, camera, light,
            outer0, inner0, inner1, material, 1.0f, exposure);
        if (status != HYR_RENDER_OK) return status;
    }
    return HYR_RENDER_OK;
}

static HyrRenderStatus rw_draw_arena(
    Hyr3DTarget target, const RwCamera *camera, Hyr3DVec3 light,
    const RwState *state, const Hyr3DShadowMap *shadow_map,
    float exposure)
{
    const RwMaterial stone_a = {
        {0.20f, 0.22f, 0.24f}, {0.0f, 0.0f, 0.0f}, 0.86f, 0.12f
    };
    const RwMaterial stone_b = {
        {0.15f, 0.17f, 0.19f}, {0.0f, 0.0f, 0.0f}, 0.91f, 0.08f
    };
    const RwMaterial dark_iron = {
        {0.08f, 0.10f, 0.13f}, {0.005f, 0.008f, 0.012f}, 0.46f, 0.72f
    };
    const RwMaterial brass = {
        {0.48f, 0.28f, 0.085f}, {0.035f, 0.012f, 0.002f}, 0.34f, 0.78f
    };
    HyrRenderStatus status;
    const uint32_t cells_x = 12u;
    const uint32_t cells_z = 18u;
    const float tile_width = 10.0f / (float)cells_x;
    const float tile_depth = 15.0f / (float)cells_z;

    for (uint32_t z = 0u; z < cells_z; ++z) {
        for (uint32_t x = 0u; x < cells_x; ++x) {
            float x0 = -5.0f + (float)x * tile_width;
            float x1 = x0 + tile_width;
            float z0 = -10.0f + (float)z * tile_depth;
            float z1 = z0 + tile_depth;
            float cx = (x0 + x1) * 0.5f;
            float cz = (z0 + z1) * 0.5f;
            float shadow = rw_floor_shadow(shadow_map, cx, cz);
            const RwMaterial *material = ((x + z) & 1u) == 0u ? &stone_a : &stone_b;
            Hyr3DVec3 a = rw_vec3(x0, 0.0f, z0);
            Hyr3DVec3 b = rw_vec3(x0, 0.0f, z1);
            Hyr3DVec3 c = rw_vec3(x1, 0.0f, z1);
            Hyr3DVec3 d = rw_vec3(x1, 0.0f, z0);
            status = rw_draw_triangle(target, camera, light, a, b, c, material, shadow, exposure);
            if (status != HYR_RENDER_OK) return status;
            status = rw_draw_triangle(target, camera, light, a, c, d, material, shadow, exposure);
            if (status != HYR_RENDER_OK) return status;
        }
    }

    status = rw_draw_ring(target, camera, light, 0.0f, -2.2f, 4.44f, 4.58f,
                          0.035f, 48u, &brass, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_ring(target, camera, light, 0.0f, -2.2f, 1.62f, 1.71f,
                          0.042f, 40u, &brass, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_ring(target, camera, light, 0.0f, -2.2f, 4.78f, 4.88f,
                          0.025f, 48u, &dark_iron, exposure);
    if (status != HYR_RENDER_OK) return status;

    {
        const float positions[4][2] = {
            {-4.12f, -0.55f}, {4.12f, -0.55f},
            {-4.12f, -7.75f}, {4.12f, -7.75f}
        };
        for (size_t i = 0u; i < 4u; ++i) {
            Hyr3DVec3 base = rw_vec3(positions[i][0], 1.2f, positions[i][1]);
            status = rw_draw_box(target, camera, light, base,
                                 rw_vec3(0.30f, 1.2f, 0.30f), &dark_iron, exposure);
            if (status != HYR_RENDER_OK) return status;
            status = rw_draw_box(target, camera, light,
                rw_add(base, rw_vec3(0.0f, 1.27f, 0.0f)),
                rw_vec3(0.42f, 0.09f, 0.42f), &brass, exposure);
            if (status != HYR_RENDER_OK) return status;
            status = rw_draw_box(target, camera, light,
                rw_add(base, rw_vec3(0.0f, -1.13f, 0.0f)),
                rw_vec3(0.40f, 0.12f, 0.40f), &dark_iron, exposure);
            if (status != HYR_RENDER_OK) return status;
        }
    }

    (void)state;
    return HYR_RENDER_OK;
}

static HyrRenderStatus rw_draw_character(
    Hyr3DTarget target, const RwCamera *camera, Hyr3DVec3 light,
    Hyr3DVec3 root, const RwState *state, int boss, float exposure)
{
    float scale = boss != 0 ? 1.30f : 1.0f;
    float twist = boss != 0 ? 0.0f : rw_pose_value(state->torso_twist_q15) * 0.15f;
    float shoulder = boss != 0 ? 0.0f : rw_pose_value(state->shoulder_dip_q15) * 0.13f;
    float lean = boss != 0 ? 0.0f : rw_pose_value(state->head_lean_q15) * 0.11f;
    float weight = boss != 0 ? 0.0f : rw_pose_value(state->weight_shift_q15) * 0.12f;
    float front = boss != 0 ? 1.0f : -1.0f;
    Hyr3DVec3 body = rw_add(root, rw_vec3(weight + twist, 1.12f * scale, 0.0f));
    Hyr3DVec3 left_hip = rw_add(root, rw_vec3(-0.22f * scale + weight, 0.87f * scale, 0.0f));
    Hyr3DVec3 right_hip = rw_add(root, rw_vec3(0.22f * scale + weight, 0.87f * scale, 0.0f));
    Hyr3DVec3 left_knee = rw_add(root, rw_vec3(-0.27f * scale, 0.48f * scale, 0.04f));
    Hyr3DVec3 right_knee = rw_add(root, rw_vec3(0.27f * scale, 0.48f * scale, -0.02f));
    Hyr3DVec3 left_foot = rw_add(root, rw_vec3(-0.30f * scale, 0.12f * scale, 0.10f));
    Hyr3DVec3 right_foot = rw_add(root, rw_vec3(0.30f * scale, 0.12f * scale, 0.10f));
    Hyr3DVec3 left_shoulder = rw_add(body, rw_vec3(-0.43f * scale, 0.30f * scale - shoulder, 0.0f));
    Hyr3DVec3 right_shoulder = rw_add(body, rw_vec3(0.43f * scale, 0.30f + shoulder, 0.0f));
    Hyr3DVec3 left_hand = rw_add(body, rw_vec3(-0.58f * scale + twist, -0.16f * scale, front * 0.10f));
    Hyr3DVec3 right_hand = rw_add(body, rw_vec3(0.58f * scale + twist, -0.12f * scale, front * 0.10f));
    Hyr3DVec3 head = rw_add(body, rw_vec3(lean, 0.79f * scale, front * 0.025f));
    HyrRenderStatus status;

    const RwMaterial armor = boss != 0
        ? (RwMaterial){{0.075f, 0.085f, 0.10f}, {0.015f, 0.018f, 0.025f}, 0.40f, 0.82f}
        : (RwMaterial){{0.25f, 0.31f, 0.36f}, {0.0f, 0.0f, 0.0f}, 0.36f, 0.66f};
    const RwMaterial plate = boss != 0
        ? (RwMaterial){{0.20f, 0.045f, 0.035f}, {0.11f, 0.012f, 0.004f}, 0.34f, 0.48f}
        : (RwMaterial){{0.44f, 0.31f, 0.13f}, {0.025f, 0.012f, 0.002f}, 0.30f, 0.70f};
    const RwMaterial cloth = boss != 0
        ? (RwMaterial){{0.10f, 0.035f, 0.035f}, {0.01f, 0.0f, 0.0f}, 0.92f, 0.02f}
        : (RwMaterial){{0.12f, 0.15f, 0.18f}, {0.0f, 0.0f, 0.0f}, 0.94f, 0.0f};
    const RwMaterial skin = {{0.34f, 0.20f, 0.13f}, {0.0f, 0.0f, 0.0f}, 0.86f, 0.0f};
    const RwMaterial blade = boss != 0
        ? (RwMaterial){{0.46f, 0.16f, 0.10f}, {0.18f, 0.018f, 0.006f}, 0.22f, 0.86f}
        : (RwMaterial){{0.54f, 0.60f, 0.65f}, {0.015f, 0.018f, 0.02f}, 0.18f, 0.91f};

    status = rw_draw_beam(target, camera, light, left_hip, left_knee,
                          0.16f * scale, 0.13f * scale, &armor, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_beam(target, camera, light, right_hip, right_knee,
                          0.16f * scale, 0.13f * scale, &armor, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_beam(target, camera, light, left_knee, left_foot,
                          0.13f * scale, 0.11f * scale, &cloth, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_beam(target, camera, light, right_knee, right_foot,
                          0.13f * scale, 0.11f * scale, &cloth, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_box(target, camera, light,
        rw_add(left_foot, rw_vec3(0.0f, 0.02f, 0.05f)),
        rw_vec3(0.20f * scale, 0.10f * scale, 0.31f * scale), &armor, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_box(target, camera, light,
        rw_add(right_foot, rw_vec3(0.0f, 0.02f, 0.05f)),
        rw_vec3(0.20f * scale, 0.10f * scale, 0.31f * scale), &armor, exposure);
    if (status != HYR_RENDER_OK) return status;

    status = rw_draw_box(target, camera, light,
        rw_add(root, rw_vec3(weight, 0.82f * scale, 0.0f)),
        rw_vec3(0.39f * scale, 0.25f * scale, 0.27f * scale), &cloth, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_box(target, camera, light, body,
        rw_vec3(0.43f * scale, 0.50f * scale, 0.29f * scale), &armor, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_box(target, camera, light,
        rw_add(body, rw_vec3(0.0f, 0.0f, front * 0.27f * scale)),
        rw_vec3(0.30f * scale, 0.34f * scale, 0.075f * scale), &plate, exposure);
    if (status != HYR_RENDER_OK) return status;

    status = rw_draw_beam(target, camera, light, left_shoulder, left_hand,
                          0.145f * scale, 0.13f * scale, &armor, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_beam(target, camera, light, right_shoulder, right_hand,
                          0.15f * scale, 0.13f * scale, &armor, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_octahedron(target, camera, light, head,
        0.245f * scale, 0.30f * scale, &skin, exposure);
    if (status != HYR_RENDER_OK) return status;
    status = rw_draw_box(target, camera, light,
        rw_add(head, rw_vec3(0.0f, 0.19f * scale, front * 0.025f)),
        rw_vec3(0.27f * scale, 0.15f * scale, 0.27f * scale), &armor, exposure);
    if (status != HYR_RENDER_OK) return status;

    status = rw_draw_box(target, camera, light,
        rw_add(root, rw_vec3(0.0f, 1.05f * scale, -front * 0.30f * scale)),
        rw_vec3(0.36f * scale, 0.70f * scale, 0.075f * scale), &cloth, exposure);
    if (status != HYR_RENDER_OK) return status;

    if (boss != 0) {
        Hyr3DVec3 blade_tip;
        if (state->boss_mode == RW_BOSS_TELEGRAPH) {
            blade_tip = rw_add(right_hand, rw_vec3(-0.28f * scale, 1.12f * scale, 0.18f * scale));
        } else if (state->boss_mode == RW_BOSS_ACTIVE) {
            blade_tip = rw_add(right_hand, rw_vec3(-0.30f * scale, -0.70f * scale, 0.95f * scale));
        } else {
            blade_tip = rw_add(right_hand, rw_vec3(-0.30f * scale, 0.72f * scale, 0.55f * scale));
        }
        status = rw_draw_beam(target, camera, light,
            rw_add(right_hand, rw_vec3(0.0f, 0.05f, 0.0f)),
            blade_tip, 0.085f * scale, 0.045f * scale, &blade, exposure);
    } else {
        Hyr3DVec3 blade_tip = rw_add(right_hand, rw_vec3(0.22f * scale, 1.02f * scale, -0.28f * scale));
        status = rw_draw_beam(target, camera, light,
            rw_add(right_hand, rw_vec3(0.0f, 0.05f, 0.0f)),
            blade_tip, 0.065f * scale, 0.035f * scale, &blade, exposure);
    }
    if (status != HYR_RENDER_OK) return status;
    return rw_draw_box(target, camera, light,
        rw_add(root, rw_vec3(0.0f, 0.0f, 0.0f)),
        rw_vec3(0.52f * scale, 0.08f * scale, 0.42f * scale),
        &plate, exposure);
}

static HyrRenderStatus rw_draw_telegraph(
    Hyr3DTarget target, const RwCamera *camera, Hyr3DVec3 light,
    const RwState *state, float exposure)
{
    Hyr3DVec3 boss_root = rw_vec3(
        (float)state->boss_root_q16[0] / (float)RW_Q16_ONE,
        (float)state->boss_root_q16[1] / (float)RW_Q16_ONE,
        (float)state->boss_root_q16[2] / (float)RW_Q16_ONE);
    const RwMaterial warning = {
        {0.72f, 0.19f, 0.045f}, {0.60f, 0.035f, 0.004f}, 0.35f, 0.25f
    };
    const RwMaterial warning_hot = {
        {0.82f, 0.36f, 0.08f}, {0.95f, 0.13f, 0.012f}, 0.24f, 0.30f
    };
    float radius = state->boss_attack_shape == RW_ATTACK_SHAPE_SWEEP ? 2.35f : 1.72f;
    HyrRenderStatus status;
    if (state->boss_mode != RW_BOSS_TELEGRAPH) return HYR_RENDER_OK;
    status = rw_draw_ring(target, camera, light, boss_root.x, boss_root.z,
                          radius - 0.06f, radius + 0.06f, 0.055f,
                          56u, &warning, exposure);
    if (status != HYR_RENDER_OK) return status;
    return rw_draw_ring(target, camera, light, boss_root.x, boss_root.z,
                        0.22f, 0.29f, 0.060f, 28u, &warning_hot, exposure);
}

static void rw_draw_hud(Hyr3DTarget target, const RwState *state)
{
    HyrRenderSurface surface = {
        target.color_argb, target.color_bytes,
        target.width, target.height, target.pitch_pixels
    };
    uint32_t margin = target.width > 160u ? 28u : 8u;
    uint32_t bar_width = target.width > margin * 2u
        ? target.width - margin * 2u : target.width;
    uint32_t bar_height = target.height > 240u ? 10u : 6u;
    uint32_t boss_y = target.height > 240u ? 20u : 6u;
    uint32_t player_y = target.height > 240u ? target.height - 24u : target.height - 10u;
    uint32_t boss_fill = state->boss_max_health == 0u ? 0u :
        (uint32_t)(((uint64_t)state->boss_health * bar_width) / state->boss_max_health);
    uint32_t player_fill = state->player_max_health == 0u ? 0u :
        (uint32_t)(((uint64_t)state->player_health * bar_width) / state->player_max_health);
    uint32_t accent = state->phase == RW_PHASE_LAST_WARDEN
        ? UINT32_C(0xff9a3c28) : (state->phase == RW_PHASE_FRACTURE
            ? UINT32_C(0xffa66b35) : UINT32_C(0xffb69a5b));

    (void)hyr2d_clear_rect(surface,
        (Hyr2DRect){(int32_t)margin, (int32_t)boss_y,
                    (int32_t)bar_width, (int32_t)bar_height},
        UINT32_C(0xff171b20));
    (void)hyr2d_clear_rect(surface,
        (Hyr2DRect){(int32_t)margin, (int32_t)boss_y,
                    (int32_t)boss_fill, (int32_t)bar_height}, accent);
    (void)hyr2d_clear_rect(surface,
        (Hyr2DRect){(int32_t)margin, (int32_t)player_y,
                    (int32_t)bar_width, (int32_t)bar_height},
        UINT32_C(0xff171b20));
    (void)hyr2d_clear_rect(surface,
        (Hyr2DRect){(int32_t)margin, (int32_t)player_y,
                    (int32_t)player_fill, (int32_t)bar_height},
        UINT32_C(0xff869aa3));

    if (state->parries_successful != 0u && target.height > 240u) {
        uint32_t marks = state->parries_successful > 8u ? 8u : state->parries_successful;
        for (uint32_t i = 0u; i < marks; ++i) {
            int32_t x = (int32_t)margin + (int32_t)(i * 12u);
            (void)hyr2d_clear_rect(surface,
                (Hyr2DRect){x, (int32_t)player_y - 6, 6, 3},
                UINT32_C(0xffd4b36c));
        }
    }
}

RwPresentationOptions rw_presentation_default_options(void)
{
    RwPresentationOptions options;
    options.exposure = 1.12f;
    options.camera_height = 4.7f;
    options.camera_distance = 14.2f;
    options.show_hud = 1u;
    memset(options.reserved, 0, sizeof(options.reserved));
    return options;
}

RwPresentationStatus rw_presentation_render(
    const RwState *state,
    Hyr3DTarget target,
    const RwPresentationOptions *requested_options)
{
    RwPresentationOptions defaults = rw_presentation_default_options();
    const RwPresentationOptions *options =
        requested_options != NULL ? requested_options : &defaults;
    HyrRenderSurface background;
    Hyr3DShadowMap shadow_map;
    RwCamera camera;
    Hyr3DVec3 light_direction = {-0.42f, 0.82f, 0.38f};
    Hyr3DVec3 player_root;
    Hyr3DVec3 boss_root;
    uint32_t shadow_depth[RW_SHADOW_SIZE * RW_SHADOW_SIZE];
    HyrRenderStatus status;

    if (state == NULL || target.color_argb == NULL || target.depth24 == NULL ||
        target.width < 160u || target.height < 120u ||
        target.width > HYR_RENDER_MAX_DIMENSION ||
        target.height > HYR_RENDER_MAX_DIMENSION ||
        (uint64_t)target.width * (uint64_t)target.height > UINT64_C(16777216) ||
        target.pitch_pixels < target.width ||
        (size_t)target.pitch_pixels > SIZE_MAX / (size_t)target.height ||
        (size_t)target.pitch_pixels * (size_t)target.height >
            target.color_bytes / sizeof(uint32_t) ||
        (size_t)target.pitch_pixels * (size_t)target.height >
            target.depth_bytes / sizeof(uint32_t) ||
        !isfinite(options->exposure) || options->exposure <= 0.05f ||
        options->exposure > 8.0f ||
        !isfinite(options->camera_height) || options->camera_height < 2.0f ||
        options->camera_height > 8.0f ||
        !isfinite(options->camera_distance) || options->camera_distance < 9.0f ||
        options->camera_distance > 24.0f || options->show_hud > 1u) {
        return RW_PRESENTATION_INVALID_ARGUMENT;
    }
    if (rw_validate_state(state) != RW_OK) return RW_PRESENTATION_INVALID_GAME_STATE;

    status = rw_camera_init(
        &camera, target.width, target.height,
        options->camera_height, options->camera_distance);
    if (status != HYR_RENDER_OK) return RW_PRESENTATION_ENGINE_ERROR;

    background = (HyrRenderSurface){
        target.color_argb, target.color_bytes,
        target.width, target.height, target.pitch_pixels
    };
    {
        uint32_t top = state->phase == RW_PHASE_LAST_WARDEN
            ? UINT32_C(0xff100e18) : UINT32_C(0xff111923);
        uint32_t bottom = state->phase == RW_PHASE_FRACTURE
            ? UINT32_C(0xff30302d) : UINT32_C(0xff252a2e);
        status = hyr2d_fill_gradient_v(
            background, (Hyr2DRect){0, 0, (int32_t)target.width, (int32_t)target.height},
            top, bottom);
        if (status != HYR_RENDER_OK) return RW_PRESENTATION_ENGINE_ERROR;
    }
    memset(target.depth24, 0,
        (size_t)target.pitch_pixels * (size_t)target.height * sizeof(uint32_t));

    player_root = rw_vec3(
        (float)state->player_root_q16[0] / (float)RW_Q16_ONE,
        (float)state->player_root_q16[1] / (float)RW_Q16_ONE,
        (float)state->player_root_q16[2] / (float)RW_Q16_ONE);
    boss_root = rw_vec3(
        (float)state->boss_root_q16[0] / (float)RW_Q16_ONE,
        (float)state->boss_root_q16[1] / (float)RW_Q16_ONE,
        (float)state->boss_root_q16[2] / (float)RW_Q16_ONE);

    memset(shadow_depth, 0, sizeof(shadow_depth));
    rw_shadow_stamp(shadow_depth, player_root.x + 0.38f, player_root.z - 0.48f, 0.48f, 0.78f);
    rw_shadow_stamp(shadow_depth, boss_root.x + 0.48f, boss_root.z - 0.62f, 0.62f, 0.96f);
    shadow_map = (Hyr3DShadowMap){
        shadow_depth, sizeof(shadow_depth),
        RW_SHADOW_SIZE, RW_SHADOW_SIZE, RW_SHADOW_SIZE
    };

    status = rw_draw_arena(
        target, &camera, light_direction, state, &shadow_map, options->exposure);
    if (status != HYR_RENDER_OK) return RW_PRESENTATION_ENGINE_ERROR;
    status = rw_draw_telegraph(
        target, &camera, light_direction, state, options->exposure);
    if (status != HYR_RENDER_OK) return RW_PRESENTATION_ENGINE_ERROR;
    status = rw_draw_character(
        target, &camera, light_direction, player_root, state, 0, options->exposure);
    if (status != HYR_RENDER_OK) return RW_PRESENTATION_ENGINE_ERROR;
    status = rw_draw_character(
        target, &camera, light_direction, boss_root, state, 1, options->exposure);
    if (status != HYR_RENDER_OK) return RW_PRESENTATION_ENGINE_ERROR;

    if ((state->event_mask & (RW_EVENT_BOSS_HIT | RW_EVENT_PLAYER_HIT |
                              RW_EVENT_PERFECT_PARRY | RW_EVENT_COUNTER)) != 0u) {
        const RwMaterial sparks = {
            {0.9f, 0.42f, 0.08f}, {1.4f, 0.32f, 0.025f}, 0.22f, 0.24f
        };
        Hyr3DVec3 impact = rw_add(boss_root, rw_vec3(0.0f, 1.35f, 0.18f));
        status = rw_draw_beam(target, &camera, light_direction,
            rw_add(impact, rw_vec3(-0.58f, -0.10f, 0.0f)),
            rw_add(impact, rw_vec3(0.52f, 0.42f, 0.0f)),
            0.035f, 0.035f, &sparks, options->exposure);
        if (status != HYR_RENDER_OK) return RW_PRESENTATION_ENGINE_ERROR;
    }

    if (options->show_hud != 0u) rw_draw_hud(target, state);
    return RW_PRESENTATION_OK;
}

#endif /* RW_HAS_HYR */
