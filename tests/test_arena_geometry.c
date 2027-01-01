#include "rift_warden/arena_geometry.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void check_range(RwGeometryRange range, size_t total)
{
    assert(range.vertex_count > 0u);
    assert((range.vertex_count % 3u) == 0u);
    assert(range.first_vertex <= total);
    assert(range.vertex_count <= total - range.first_vertex);
}

static void check_vertices(const RwGeometryMesh *mesh)
{
    size_t i;
    assert(mesh != NULL);
    assert((mesh->count % 3u) == 0u);
    for (i = 0u; i < mesh->count; ++i) {
        assert(isfinite(mesh->vertices[i].x));
        assert(isfinite(mesh->vertices[i].y));
        assert(isfinite(mesh->vertices[i].z));
        assert(fabsf(mesh->vertices[i].x) < 32.0f);
        assert(fabsf(mesh->vertices[i].y) < 32.0f);
        assert(fabsf(mesh->vertices[i].z) < 32.0f);
    }
}

static void test_arena_mesh(void)
{
    RwGeometryVertex vertices[8192];
    RwGeometryMesh mesh = {vertices, 8192u, 0u};
    RwArenaGeometry arena;

    assert(rw_geometry_build_arena(&mesh, &arena) == RW_GEOMETRY_OK);
    assert(mesh.count > 1000u);
    check_range(arena.floor, mesh.count);
    check_range(arena.floor_seal, mesh.count);
    check_range(arena.gate, mesh.count);
    check_range(arena.columns, mesh.count);
    check_range(arena.braziers, mesh.count);
    check_range(arena.rubble, mesh.count);
    check_vertices(&mesh);
}

static void test_boss_variants(void)
{
    RwGeometryVertex vertices[8192];
    RwGeometryMesh mesh = {vertices, 8192u, 0u};
    RwBossGeometry boss;

    assert(rw_geometry_build_boss(&mesh, RW_BOSS_VISUAL_ASH_JUDGE, &boss) == RW_GEOMETRY_OK);
    assert(mesh.count > 300u);
    check_range(boss.body, mesh.count);
    check_range(boss.cloak, mesh.count);
    check_range(boss.head, mesh.count);
    check_range(boss.weapon, mesh.count);
    check_range(boss.offhand, mesh.count);
    check_range(boss.insignia, mesh.count);
    check_vertices(&mesh);

    assert(rw_geometry_mesh_reset(&mesh) == RW_GEOMETRY_OK);
    assert(rw_geometry_build_boss(&mesh, RW_BOSS_VISUAL_FROST_BAILIFF, &boss) == RW_GEOMETRY_OK);
    check_range(boss.weapon, mesh.count);
    check_range(boss.offhand, mesh.count);
    check_vertices(&mesh);
}

static void test_capacity_failure_is_transactional(void)
{
    RwGeometryVertex vertices[3];
    RwGeometryMesh mesh = {vertices, 3u, 0u};
    RwArenaGeometry arena;
    RwBossGeometry boss;

    assert(rw_geometry_build_arena(&mesh, &arena) == RW_GEOMETRY_BUFFER_SMALL);
    assert(mesh.count == 0u);
    assert(rw_geometry_build_boss(&mesh, RW_BOSS_VISUAL_ASH_JUDGE, &boss) == RW_GEOMETRY_BUFFER_SMALL);
    assert(mesh.count == 0u);
}

static void test_invalid_style_does_not_mutate_mesh(void)
{
    RwGeometryVertex vertices[64];
    RwGeometryMesh mesh = {vertices, 64u, 0u};
    RwBossGeometry boss;

    assert(rw_geometry_build_boss(&mesh, (RwBossVisualStyle)99, &boss) == RW_GEOMETRY_INVALID_STYLE);
    assert(mesh.count == 0u);
}

int main(void)
{
    test_arena_mesh();
    test_boss_variants();
    test_capacity_failure_is_transactional();
    test_invalid_style_does_not_mutate_mesh();
    puts("RIFT WARDEN arena geometry tests: OK");
    return 0;
}
