#include "rift_warden/visual_mesh.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const char *read_text_file(const char *path, size_t *out_length)
{
    FILE *file;
    long length;
    char *text;
    size_t read_length;

#ifdef _MSC_VER
    if (fopen_s(&file, path, "rb") != 0) file = NULL;
#else
    file = fopen(path, "rb");
#endif
    assert(file != NULL);
    assert(fseek(file, 0, SEEK_END) == 0);
    length = ftell(file);
    assert(length >= 0);
    assert(fseek(file, 0, SEEK_SET) == 0);

    text = (char *)malloc((size_t)length + 1u);
    assert(text != NULL);
    read_length = fread(text, 1u, (size_t)length, file);
    assert(read_length == (size_t)length);
    text[read_length] = '\0';
    assert(fclose(file) == 0);
    *out_length = read_length;
    return text;
}

static void test_quad_and_materials(void)
{
    static const char obj[] =
        "o sample\n"
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 1 1 0\n"
        "v 0 1 0\n"
        "g shield\n"
        "usemtl gold\n"
        "f 1 2 3 4\n";
    static const char mtl[] =
        "newmtl gold\n"
        "Ka 0.05 0.05 0.05\n"
        "Kd 0.75 0.50 0.25\n"
        "Ns 88\n"
        "Pr 0.32\n"
        "Pm 0.85\n"
        "Pao 0.74\n"
        "Ke 0.04 0.01 0.002\n"
        "d 0.92\n"
        "Pc 0.25\n"
        "Pcr 0.18\n"
        "two_sided 1\n";
    RwVisualMesh mesh;

    assert(rw_obj_load_memory(&mesh, obj, sizeof(obj) - 1u) == RW_VISUAL_OK);
    assert(mesh.vertex_count == 4u);
    assert(mesh.triangle_count == 2u);
    assert(mesh.normals_valid == 1u);
    assert(rw_visual_group_index(&mesh, "shield") >= 0);
    assert(rw_visual_material_index(&mesh, "gold") >= 0);
    assert(rw_mtl_load_memory(&mesh, mtl, sizeof(mtl) - 1u) == RW_VISUAL_OK);
    {
        int index = rw_visual_material_index(&mesh, "gold");
        assert(index >= 0);
        assert(mesh.materials[index].color_argb == UINT32_C(0xffbf8040));
        assert(mesh.materials[index].shininess == 88u);
        assert(fabsf(mesh.materials[index].roughness - 0.32f) < 0.0001f);
        assert(fabsf(mesh.materials[index].metallic - 0.85f) < 0.0001f);
        assert(fabsf(mesh.materials[index].ambient_occlusion - 0.74f) < 0.0001f);
        assert(fabsf(mesh.materials[index].emissive.x - 0.04f) < 0.0001f);
        assert(fabsf(mesh.materials[index].opacity - 0.92f) < 0.0001f);
        assert(fabsf(mesh.materials[index].clearcoat - 0.25f) < 0.0001f);
        assert(fabsf(mesh.materials[index].clearcoat_roughness - 0.18f) < 0.0001f);
        assert(mesh.materials[index].double_sided == 1u);
    }
    assert(rw_visual_mesh_validate(&mesh) == RW_VISUAL_OK);
    assert(rw_visual_material_set_color(&mesh, "gold",
        UINT32_C(0xffaabbcc)) == RW_VISUAL_OK);
    {
        int index = rw_visual_material_index(&mesh, "gold");
        assert(index >= 0);
        assert(mesh.materials[index].color_argb == UINT32_C(0xffaabbcc));
    }
}

static void test_negative_indices(void)
{
    static const char obj[] =
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 1 0\n"
        "f -3 -2 -1\n";
    RwVisualMesh mesh;
    assert(rw_obj_load_memory(&mesh, obj, sizeof(obj) - 1u) == RW_VISUAL_OK);
    assert(mesh.triangle_count == 1u);
    assert(mesh.triangles[0].vertex[0] == 0u);
    assert(mesh.triangles[0].vertex[1] == 1u);
    assert(mesh.triangles[0].vertex[2] == 2u);
    assert(mesh.normals_valid == 1u);
    assert(fabsf(mesh.normals[0].z - 1.0f) < 0.0001f);
}

static void test_invalid_geometry_is_rejected(void)
{
    static const char empty[] =
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 1 0\n";
    static const char invalid[] =
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 1 0\n"
        "f 1 2 4\n";
    RwVisualMesh mesh;
    assert(rw_obj_load_memory(&mesh, empty, sizeof(empty) - 1u) ==
        RW_VISUAL_INCONSISTENT);
    assert(rw_obj_load_memory(&mesh, invalid, sizeof(invalid) - 1u) ==
        RW_VISUAL_MALFORMED);
}

static void test_real_assets(void)
{
    static const struct {
        const char *obj_path;
        const char *mtl_path;
        uint32_t minimum_vertices;
        uint32_t minimum_triangles;
    } cases[] = {
        {"assets/models/warden_lowpoly.obj", "assets/models/warden_lowpoly.mtl", 100u, 100u},
        {"assets/models/champion_lowpoly.obj", "assets/models/champion_lowpoly.mtl", 100u, 100u},
        {"assets/arenas/court_of_unfinished_stories_lowpoly.obj", "assets/arenas/arena_lowpoly.mtl", 500u, 500u}
    };
    size_t index;

    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        RwVisualMesh mesh;
        size_t obj_length, mtl_length;
        const char *obj = read_text_file(cases[index].obj_path, &obj_length);
        const char *mtl = read_text_file(cases[index].mtl_path, &mtl_length);

        assert(rw_obj_load_memory(&mesh, obj, obj_length) == RW_VISUAL_OK);
        assert(rw_mtl_load_memory(&mesh, mtl, mtl_length) == RW_VISUAL_OK);
        assert(rw_visual_mesh_validate(&mesh) == RW_VISUAL_OK);
        assert(mesh.vertex_count >= cases[index].minimum_vertices);
        assert(mesh.triangle_count >= cases[index].minimum_triangles);
        assert(mesh.normals_valid == 1u);
        assert(rw_visual_mesh_validate(&mesh) == RW_VISUAL_OK);

        free((void *)obj);
        free((void *)mtl);
    }
}

int main(void)
{
    test_quad_and_materials();
    test_negative_indices();
    test_invalid_geometry_is_rejected();
    test_real_assets();
    puts("RIFT WARDEN visual mesh tests: OK");
    return 0;
}
