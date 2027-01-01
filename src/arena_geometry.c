#include "rift_warden/arena_geometry.h"

#include <math.h>
#include <string.h>

#define RW_PI_F 3.14159265358979323846f
#define RW_SEGMENT_COUNT 24u
#define RW_RING_SIDE_COUNT 6u
#define RW_BOSS_RING_SEGMENTS 12u

#define RW_COLOR_OBSIDIAN UINT32_C(0xff151619)
#define RW_COLOR_CHARCOAL UINT32_C(0xff2b2c30)
#define RW_COLOR_STONE UINT32_C(0xff55575c)
#define RW_COLOR_STONE_LIGHT UINT32_C(0xff85888c)
#define RW_COLOR_WHITE UINT32_C(0xffe8e8e4)
#define RW_COLOR_ICE UINT32_C(0xffcdd7dc)
#define RW_COLOR_YELLOW UINT32_C(0xffffc928)
#define RW_COLOR_EMBER UINT32_C(0xffd98b22)

typedef struct RwPoint3 {
    float x;
    float y;
    float z;
} RwPoint3;

static RwPoint3 point3(float x, float y, float z)
{
    RwPoint3 point = {x, y, z};
    return point;
}

static int mesh_valid(const RwGeometryMesh *mesh)
{
    return mesh != NULL && mesh->vertices != NULL &&
        mesh->count <= mesh->capacity && (mesh->count % 3u) == 0u;
}

static RwGeometryStatus push_triangle(
    RwGeometryMesh *mesh, RwPoint3 a, RwPoint3 b, RwPoint3 c, uint32_t color)
{
    size_t at;
    if (!mesh_valid(mesh)) return RW_GEOMETRY_INVALID_ARGUMENT;
    if (mesh->capacity - mesh->count < 3u) return RW_GEOMETRY_BUFFER_SMALL;
    at = mesh->count;
    mesh->vertices[at] = (RwGeometryVertex){a.x, a.y, a.z, color};
    mesh->vertices[at + 1u] = (RwGeometryVertex){b.x, b.y, b.z, color};
    mesh->vertices[at + 2u] = (RwGeometryVertex){c.x, c.y, c.z, color};
    mesh->count += 3u;
    return RW_GEOMETRY_OK;
}

static RwGeometryStatus push_quad(
    RwGeometryMesh *mesh, RwPoint3 a, RwPoint3 b, RwPoint3 c, RwPoint3 d,
    uint32_t color)
{
    RwGeometryStatus status = push_triangle(mesh, a, b, c, color);
    if (status != RW_GEOMETRY_OK) return status;
    return push_triangle(mesh, a, c, d, color);
}

static RwGeometryStatus add_box(
    RwGeometryMesh *mesh, RwPoint3 center, RwPoint3 half, uint32_t color)
{
    RwPoint3 p[8];
    static const uint8_t faces[6][4] = {
        {0u, 1u, 2u, 3u}, {5u, 4u, 7u, 6u},
        {4u, 0u, 3u, 7u}, {1u, 5u, 6u, 2u},
        {3u, 2u, 6u, 7u}, {4u, 5u, 1u, 0u}
    };
    unsigned face;
    p[0] = point3(center.x - half.x, center.y - half.y, center.z - half.z);
    p[1] = point3(center.x + half.x, center.y - half.y, center.z - half.z);
    p[2] = point3(center.x + half.x, center.y + half.y, center.z - half.z);
    p[3] = point3(center.x - half.x, center.y + half.y, center.z - half.z);
    p[4] = point3(center.x - half.x, center.y - half.y, center.z + half.z);
    p[5] = point3(center.x + half.x, center.y - half.y, center.z + half.z);
    p[6] = point3(center.x + half.x, center.y + half.y, center.z + half.z);
    p[7] = point3(center.x - half.x, center.y + half.y, center.z + half.z);
    for (face = 0u; face < 6u; ++face) {
        RwGeometryStatus status = push_quad(mesh,
            p[faces[face][0]], p[faces[face][1]],
            p[faces[face][2]], p[faces[face][3]], color);
        if (status != RW_GEOMETRY_OK) return status;
    }
    return RW_GEOMETRY_OK;
}

static RwGeometryStatus add_cylinder_y(
    RwGeometryMesh *mesh, RwPoint3 center, float radius, float height,
    uint32_t color, unsigned segments)
{
    unsigned i;
    const float half_height = height * 0.5f;
    if (!(radius > 0.0f) || !(height > 0.0f) || segments < 3u) {
        return RW_GEOMETRY_INVALID_ARGUMENT;
    }
    for (i = 0u; i < segments; ++i) {
        const float a0 = (2.0f * RW_PI_F * (float)i) / (float)segments;
        const float a1 = (2.0f * RW_PI_F * (float)(i + 1u)) / (float)segments;
        const float c0 = cosf(a0), s0 = sinf(a0);
        const float c1 = cosf(a1), s1 = sinf(a1);
        RwPoint3 b0 = point3(center.x + radius * c0, center.y - half_height, center.z + radius * s0);
        RwPoint3 b1 = point3(center.x + radius * c1, center.y - half_height, center.z + radius * s1);
        RwPoint3 t0 = point3(center.x + radius * c0, center.y + half_height, center.z + radius * s0);
        RwPoint3 t1 = point3(center.x + radius * c1, center.y + half_height, center.z + radius * s1);
        RwGeometryStatus status = push_quad(mesh, b0, b1, t1, t0, color);
        if (status != RW_GEOMETRY_OK) return status;
        status = push_triangle(mesh, point3(center.x, center.y - half_height, center.z), b1, b0, color);
        if (status != RW_GEOMETRY_OK) return status;
        status = push_triangle(mesh, point3(center.x, center.y + half_height, center.z), t0, t1, color);
        if (status != RW_GEOMETRY_OK) return status;
    }
    return RW_GEOMETRY_OK;
}

static RwGeometryStatus add_cylinder_z(
    RwGeometryMesh *mesh, RwPoint3 center, float radius, float depth,
    uint32_t color, unsigned segments)
{
    unsigned i;
    const float half_depth = depth * 0.5f;
    if (!(radius > 0.0f) || !(depth > 0.0f) || segments < 3u) {
        return RW_GEOMETRY_INVALID_ARGUMENT;
    }
    for (i = 0u; i < segments; ++i) {
        const float a0 = (2.0f * RW_PI_F * (float)i) / (float)segments;
        const float a1 = (2.0f * RW_PI_F * (float)(i + 1u)) / (float)segments;
        RwPoint3 f0 = point3(center.x + radius * cosf(a0), center.y + radius * sinf(a0), center.z + half_depth);
        RwPoint3 f1 = point3(center.x + radius * cosf(a1), center.y + radius * sinf(a1), center.z + half_depth);
        RwPoint3 b0 = point3(center.x + radius * cosf(a0), center.y + radius * sinf(a0), center.z - half_depth);
        RwPoint3 b1 = point3(center.x + radius * cosf(a1), center.y + radius * sinf(a1), center.z - half_depth);
        RwGeometryStatus status = push_quad(mesh, f0, f1, b1, b0, color);
        if (status != RW_GEOMETRY_OK) return status;
        status = push_triangle(mesh, point3(center.x, center.y, center.z + half_depth), f0, f1, color);
        if (status != RW_GEOMETRY_OK) return status;
        status = push_triangle(mesh, point3(center.x, center.y, center.z - half_depth), b1, b0, color);
        if (status != RW_GEOMETRY_OK) return status;
    }
    return RW_GEOMETRY_OK;
}

static RwGeometryStatus add_cone_y(
    RwGeometryMesh *mesh, RwPoint3 center, float radius, float height,
    uint32_t color, unsigned segments)
{
    unsigned i;
    const RwPoint3 tip = point3(center.x, center.y + height * 0.5f, center.z);
    const float base_y = center.y - height * 0.5f;
    if (!(radius > 0.0f) || !(height > 0.0f) || segments < 3u) {
        return RW_GEOMETRY_INVALID_ARGUMENT;
    }
    for (i = 0u; i < segments; ++i) {
        const float a0 = (2.0f * RW_PI_F * (float)i) / (float)segments;
        const float a1 = (2.0f * RW_PI_F * (float)(i + 1u)) / (float)segments;
        RwPoint3 p0 = point3(center.x + radius * cosf(a0), base_y, center.z + radius * sinf(a0));
        RwPoint3 p1 = point3(center.x + radius * cosf(a1), base_y, center.z + radius * sinf(a1));
        RwGeometryStatus status = push_triangle(mesh, p0, p1, tip, color);
        if (status != RW_GEOMETRY_OK) return status;
        status = push_triangle(mesh, point3(center.x, base_y, center.z), p1, p0, color);
        if (status != RW_GEOMETRY_OK) return status;
    }
    return RW_GEOMETRY_OK;
}

/* A low-segment torus gives the floor seal and the upright gate their iconic
 * silhouette without sculpted meshes, textures or a particle-heavy effect. */
static RwGeometryStatus add_ring(
    RwGeometryMesh *mesh, RwPoint3 center, float major_radius, float tube_radius,
    unsigned major_segments, unsigned tube_segments, int vertical, uint32_t color)
{
    unsigned i, j;
    if (!(major_radius > tube_radius) || !(tube_radius > 0.0f) ||
        major_segments < 3u || tube_segments < 3u) {
        return RW_GEOMETRY_INVALID_ARGUMENT;
    }
    for (i = 0u; i < major_segments; ++i) {
        const float u0 = (2.0f * RW_PI_F * (float)i) / (float)major_segments;
        const float u1 = (2.0f * RW_PI_F * (float)(i + 1u)) / (float)major_segments;
        for (j = 0u; j < tube_segments; ++j) {
            const float v0 = (2.0f * RW_PI_F * (float)j) / (float)tube_segments;
            const float v1 = (2.0f * RW_PI_F * (float)(j + 1u)) / (float)tube_segments;
            RwPoint3 p00, p10, p11, p01;
            const float r00 = major_radius + tube_radius * cosf(v0);
            const float r10 = major_radius + tube_radius * cosf(v0);
            const float r11 = major_radius + tube_radius * cosf(v1);
            const float r01 = major_radius + tube_radius * cosf(v1);
            if (vertical != 0) {
                p00 = point3(center.x + r00 * cosf(u0), center.y + r00 * sinf(u0), center.z + tube_radius * sinf(v0));
                p10 = point3(center.x + r10 * cosf(u1), center.y + r10 * sinf(u1), center.z + tube_radius * sinf(v0));
                p11 = point3(center.x + r11 * cosf(u1), center.y + r11 * sinf(u1), center.z + tube_radius * sinf(v1));
                p01 = point3(center.x + r01 * cosf(u0), center.y + r01 * sinf(u0), center.z + tube_radius * sinf(v1));
            } else {
                p00 = point3(center.x + r00 * cosf(u0), center.y + tube_radius * sinf(v0), center.z + r00 * sinf(u0));
                p10 = point3(center.x + r10 * cosf(u1), center.y + tube_radius * sinf(v0), center.z + r10 * sinf(u1));
                p11 = point3(center.x + r11 * cosf(u1), center.y + tube_radius * sinf(v1), center.z + r11 * sinf(u1));
                p01 = point3(center.x + r01 * cosf(u0), center.y + tube_radius * sinf(v1), center.z + r01 * sinf(u0));
            }
            {
                RwGeometryStatus status = push_quad(mesh, p00, p10, p11, p01, color);
                if (status != RW_GEOMETRY_OK) return status;
            }
        }
    }
    return RW_GEOMETRY_OK;
}

static RwGeometryRange range_from(size_t start, const RwGeometryMesh *mesh)
{
    RwGeometryRange range = {start, mesh->count - start};
    return range;
}

RwGeometryStatus rw_geometry_mesh_reset(RwGeometryMesh *mesh)
{
    if (mesh == NULL || mesh->vertices == NULL || mesh->count > mesh->capacity) {
        return RW_GEOMETRY_INVALID_ARGUMENT;
    }
    mesh->count = 0u;
    return RW_GEOMETRY_OK;
}

RwGeometryStatus rw_geometry_build_arena(RwGeometryMesh *mesh, RwArenaGeometry *out)
{
    static const float column_x[3] = {-5.0f, 0.0f, 5.0f};
    static const float brazier_x[2] = {-4.5f, 4.5f};
    static const float brazier_z[2] = {-2.5f, 2.5f};
    static const float debris[6][3] = {
        {-5.1f, 0.12f, -1.2f}, {-4.8f, 0.10f, 3.8f},
        {5.0f, 0.11f, -3.3f}, {4.4f, 0.08f, 3.5f},
        {-2.8f, 0.09f, -5.1f}, {2.5f, 0.10f, -5.0f}
    };
    size_t start;
    unsigned row, col, i;
    RwGeometryStatus status;
    if (!mesh_valid(mesh) || out == NULL) return RW_GEOMETRY_INVALID_ARGUMENT;
    start = mesh->count;
    memset(out, 0, sizeof(*out));

    {
        const size_t first = mesh->count;
        status = add_cylinder_y(mesh, point3(0.0f, -0.11f, 0.0f), 6.0f, 0.22f, RW_COLOR_CHARCOAL, 32u);
        if (status != RW_GEOMETRY_OK) goto fail;
        out->floor = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        status = add_ring(mesh, point3(0.0f, 0.015f, 0.0f), 3.25f, 0.055f, 32u, 6u, 0, RW_COLOR_YELLOW);
        if (status != RW_GEOMETRY_OK) goto fail;
        out->floor_seal = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        status = add_ring(mesh, point3(0.0f, 3.0f, -5.7f), 2.15f, 0.19f, 32u, 8u, 1, RW_COLOR_YELLOW);
        if (status != RW_GEOMETRY_OK) goto fail;
        out->gate = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        for (row = 0u; row < 2u; ++row) {
            for (col = 0u; col < 3u; ++col) {
                const float z = row == 0u ? -5.8f : 5.4f;
                status = add_box(mesh, point3(column_x[col], 2.35f, z),
                    point3(0.28f, 2.35f, 0.28f), RW_COLOR_STONE);
                if (status != RW_GEOMETRY_OK) goto fail;
                status = add_box(mesh, point3(column_x[col], 4.8f, z),
                    point3(0.42f, 0.16f, 0.42f), RW_COLOR_STONE_LIGHT);
                if (status != RW_GEOMETRY_OK) goto fail;
            }
        }
        status = add_box(mesh, point3(0.0f, 4.95f, -5.8f),
            point3(5.25f, 0.22f, 0.38f), RW_COLOR_STONE);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.0f, 0.55f, -5.8f),
            point3(5.1f, 0.55f, 0.42f), RW_COLOR_OBSIDIAN);
        if (status != RW_GEOMETRY_OK) goto fail;
        out->columns = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        for (row = 0u; row < 2u; ++row) {
            for (col = 0u; col < 2u; ++col) {
                const float x = brazier_x[col];
                const float z = brazier_z[row];
                status = add_cylinder_y(mesh, point3(x, 0.30f, z), 0.24f, 0.60f, RW_COLOR_STONE_LIGHT, 10u);
                if (status != RW_GEOMETRY_OK) goto fail;
                status = add_cylinder_y(mesh, point3(x, 0.66f, z), 0.32f, 0.12f, RW_COLOR_CHARCOAL, 10u);
                if (status != RW_GEOMETRY_OK) goto fail;
                status = add_cone_y(mesh, point3(x, 1.05f, z), 0.20f, 0.78f, RW_COLOR_YELLOW, 10u);
                if (status != RW_GEOMETRY_OK) goto fail;
            }
        }
        out->braziers = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        for (i = 0u; i < 6u; ++i) {
            status = add_box(mesh, point3(debris[i][0], debris[i][1], debris[i][2]),
                point3(0.18f + (float)(i % 3u) * 0.04f, 0.10f, 0.14f),
                (i % 2u) == 0u ? RW_COLOR_STONE : RW_COLOR_STONE_LIGHT);
            if (status != RW_GEOMETRY_OK) goto fail;
        }
        out->rubble = range_from(first, mesh);
    }
    return RW_GEOMETRY_OK;

fail:
    mesh->count = start;
    memset(out, 0, sizeof(*out));
    return status;
}

RwGeometryStatus rw_geometry_build_boss(
    RwGeometryMesh *mesh, RwBossVisualStyle style, RwBossGeometry *out)
{
    const uint32_t armor = style == RW_BOSS_VISUAL_ASH_JUDGE ? RW_COLOR_CHARCOAL : RW_COLOR_STONE;
    const uint32_t trim = style == RW_BOSS_VISUAL_ASH_JUDGE ? RW_COLOR_STONE_LIGHT : RW_COLOR_ICE;
    const uint32_t cloth = style == RW_BOSS_VISUAL_ASH_JUDGE ? RW_COLOR_OBSIDIAN : RW_COLOR_CHARCOAL;
    const uint32_t bright = RW_COLOR_YELLOW;
    const uint32_t pale = style == RW_BOSS_VISUAL_ASH_JUDGE ? RW_COLOR_WHITE : RW_COLOR_ICE;
    size_t start;
    RwGeometryStatus status;
    if (!mesh_valid(mesh) || out == NULL) return RW_GEOMETRY_INVALID_ARGUMENT;
    if (style != RW_BOSS_VISUAL_ASH_JUDGE && style != RW_BOSS_VISUAL_FROST_BAILIFF) {
        return RW_GEOMETRY_INVALID_STYLE;
    }
    start = mesh->count;
    memset(out, 0, sizeof(*out));

    {
        const size_t first = mesh->count;
        status = add_box(mesh, point3(0.0f, 1.15f, 0.0f), point3(0.43f, 0.43f, 0.27f), armor);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.0f, 0.70f, 0.0f), point3(0.34f, 0.18f, 0.23f), trim);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(-0.22f, 0.30f, 0.0f), point3(0.16f, 0.32f, 0.19f), armor);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.22f, 0.30f, 0.0f), point3(0.16f, 0.32f, 0.19f), armor);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(-0.22f, 0.05f, 0.08f), point3(0.22f, 0.10f, 0.30f), cloth);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.22f, 0.05f, 0.08f), point3(0.22f, 0.10f, 0.30f), cloth);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(-0.58f, 1.34f, 0.0f), point3(0.24f, 0.19f, 0.31f), trim);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.58f, 1.34f, 0.0f), point3(0.24f, 0.19f, 0.31f), trim);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(-0.59f, 0.94f, 0.04f), point3(0.13f, 0.28f, 0.15f), armor);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.59f, 0.94f, 0.04f), point3(0.13f, 0.28f, 0.15f), armor);
        if (status != RW_GEOMETRY_OK) goto fail;
        out->body = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        status = add_box(mesh, point3(0.0f, 0.96f, -0.34f), point3(0.49f, 0.62f, 0.12f), cloth);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.0f, 0.42f, -0.40f), point3(0.46f, 0.32f, 0.10f), cloth);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(-0.30f, 0.55f, -0.34f), point3(0.18f, 0.42f, 0.10f), cloth);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.30f, 0.55f, -0.34f), point3(0.18f, 0.42f, 0.10f), cloth);
        if (status != RW_GEOMETRY_OK) goto fail;
        out->cloak = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        status = add_box(mesh, point3(0.0f, 1.78f, 0.02f), point3(0.24f, 0.27f, 0.22f), pale);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_box(mesh, point3(0.0f, 1.56f, 0.16f), point3(0.20f, 0.07f, 0.07f), armor);
        if (status != RW_GEOMETRY_OK) goto fail;
        if (style == RW_BOSS_VISUAL_FROST_BAILIFF) {
            status = add_cone_y(mesh, point3(0.0f, 1.35f, 0.17f), 0.16f, 0.36f, pale, 8u);
            if (status != RW_GEOMETRY_OK) goto fail;
        }
        status = add_box(mesh, point3(0.0f, 2.06f, 0.0f), point3(0.34f, 0.08f, 0.27f), trim);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_cone_y(mesh, point3(-0.23f, 2.22f, 0.0f), 0.10f, 0.28f, bright, 6u);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_cone_y(mesh, point3(0.0f, 2.24f, 0.0f), 0.11f, 0.32f, bright, 6u);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = add_cone_y(mesh, point3(0.23f, 2.22f, 0.0f), 0.10f, 0.28f, bright, 6u);
        if (status != RW_GEOMETRY_OK) goto fail;
        out->head = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        if (style == RW_BOSS_VISUAL_ASH_JUDGE) {
            status = add_box(mesh, point3(0.88f, 1.05f, 0.02f), point3(0.11f, 0.72f, 0.07f), trim);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = add_cone_y(mesh, point3(0.88f, 1.82f, 0.02f), 0.11f, 0.28f, pale, 4u);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = add_box(mesh, point3(0.88f, 0.42f, 0.02f), point3(0.08f, 0.20f, 0.08f), cloth);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = add_box(mesh, point3(0.88f, 1.65f, 0.02f), point3(0.30f, 0.06f, 0.09f), bright);
            if (status != RW_GEOMETRY_OK) goto fail;
        } else {
            status = add_cylinder_y(mesh, point3(0.88f, 0.95f, 0.02f), 0.055f, 1.30f, trim, 8u);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = add_cylinder_y(mesh, point3(0.88f, 1.72f, 0.02f), 0.23f, 0.34f, pale, 8u);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = add_cone_y(mesh, point3(0.88f, 1.99f, 0.02f), 0.15f, 0.24f, trim, 6u);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = add_box(mesh, point3(0.88f, 0.25f, 0.02f), point3(0.11f, 0.10f, 0.10f), cloth);
            if (status != RW_GEOMETRY_OK) goto fail;
        }
        out->weapon = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        if (style == RW_BOSS_VISUAL_FROST_BAILIFF) {
            status = add_cylinder_z(mesh, point3(-0.82f, 0.97f, 0.05f), 0.34f, 0.10f, trim, 12u);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = add_cylinder_z(mesh, point3(-0.82f, 0.97f, 0.12f), 0.27f, 0.035f, armor, 12u);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = push_triangle(mesh, point3(-0.82f, 1.22f, 0.16f),
                point3(-0.91f, 0.99f, 0.16f), point3(-0.73f, 0.99f, 0.16f), bright);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = push_triangle(mesh, point3(-0.91f, 0.99f, 0.16f),
                point3(-0.82f, 0.72f, 0.16f), point3(-0.82f, 0.99f, 0.16f), bright);
            if (status != RW_GEOMETRY_OK) goto fail;
            status = push_triangle(mesh, point3(-0.73f, 0.99f, 0.16f),
                point3(-0.82f, 0.99f, 0.16f), point3(-0.82f, 0.72f, 0.16f), bright);
            if (status != RW_GEOMETRY_OK) goto fail;
        } else {
            status = add_box(mesh, point3(-0.83f, 0.92f, 0.02f), point3(0.13f, 0.30f, 0.13f), armor);
            if (status != RW_GEOMETRY_OK) goto fail;
        }
        out->offhand = range_from(first, mesh);
    }
    {
        const size_t first = mesh->count;
        status = add_box(mesh, point3(0.0f, 1.17f, 0.285f), point3(0.12f, 0.16f, 0.025f), bright);
        if (status != RW_GEOMETRY_OK) goto fail;
        status = push_triangle(mesh, point3(0.0f, 1.38f, 0.315f),
            point3(-0.12f, 1.20f, 0.315f), point3(0.12f, 1.20f, 0.315f), bright);
        if (status != RW_GEOMETRY_OK) goto fail;
        out->insignia = range_from(first, mesh);
    }
    return RW_GEOMETRY_OK;

fail:
    mesh->count = start;
    memset(out, 0, sizeof(*out));
    return status;
}
