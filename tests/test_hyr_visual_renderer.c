#include "rift_warden/hyr_visual_renderer.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_camera_and_triangle_render(void)
{
    static const char obj[] =
        "o test_triangle\n"
        "v -0.9 -0.8 0\n"
        "v 0.9 -0.8 0\n"
        "v 0 0.9 0\n"
        "usemtl default\n"
        "f 1 2 3\n";
    RwVisualMesh mesh;
    RwVisualCamera camera = {
        {0.0f,0.0f,3.0f},
        {0.0f,0.0f,0.0f},
        {0.0f,1.0f,0.0f},
        60.0f,0.1f,20.0f
    };
    float view_projection[16];
    float world[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    uint32_t color[64u * 64u];
    uint32_t depth[64u * 64u];
    Hyr3DTarget target = {
        color,depth,sizeof(color),sizeof(depth),64u,64u,64u
    };
    RwVisualRenderStyle style;
    RwVisualRenderStats stats;
    size_t index;
    size_t colored = 0u;

    memset(color,0,sizeof(color));
    memset(depth,0,sizeof(depth));
    assert(rw_obj_load_memory(&mesh,obj,sizeof(obj)-1u) == RW_VISUAL_OK);
    assert(rw_visual_camera_build_view_projection(&camera,64u,64u,
        view_projection) == RW_VISUAL_OK);
    rw_visual_render_style_default(&style);
    assert(rw_hyr_render_mesh(&mesh,world,view_projection,target,&style,
        &stats) == RW_VISUAL_OK);
    assert(stats.triangles_submitted == 1u);
    assert(stats.triangles_after_clip >= 1u);
    assert(stats.triangles_drawn >= 1u);

    for(index=0u;index<64u*64u;++index) {
        if(color[index] != 0u && depth[index] != 0u) ++colored;
    }
    assert(colored > 100u);

    memset(color,0,sizeof(color));
    memset(depth,0,sizeof(depth));
    {
        uint8_t hidden_groups[RW_VISUAL_MAX_GROUPS] = {0u};
        style.group_visibility = hidden_groups;
        style.group_visibility_count = mesh.group_count;
        assert(rw_hyr_render_mesh(&mesh,world,view_projection,target,&style,
            &stats) == RW_VISUAL_OK);
        assert(stats.triangles_hidden == 1u);
        assert(stats.triangles_drawn == 0u);
        for(index=0u;index<64u*64u;++index) assert(color[index] == 0u);

        hidden_groups[mesh.triangles[0].group_index] = 1u;
        assert(rw_hyr_render_mesh(&mesh,world,view_projection,target,&style,
            &stats) == RW_VISUAL_OK);
        assert(stats.triangles_hidden == 0u);
        assert(stats.triangles_drawn >= 1u);
    }
}

static void test_pbr_materials_change_the_rendered_surface(void)
{
    static const char obj[] =
        "o test_pbr_triangle\n"
        "v -0.9 -0.8 0\n"
        "v 0.9 -0.8 0\n"
        "v 0 0.9 0\n"
        "usemtl gold\n"
        "f 1 2 3\n";
    static const char polished_gold[] =
        "newmtl gold\n"
        "Kd 0.78 0.52 0.17\n"
        "Pr 0.12\n"
        "Pm 0.96\n"
        "Pao 0.98\n"
        "Pc 0.62\n"
        "Pcr 0.08\n";
    static const char rough_stone[] =
        "newmtl gold\n"
        "Kd 0.78 0.52 0.17\n"
        "Pr 0.88\n"
        "Pm 0.02\n"
        "Pao 0.78\n"
        "Pc 0.02\n"
        "Pcr 0.72\n";
    RwVisualMesh mesh;
    RwVisualCamera camera = {
        {0.0f,0.0f,3.0f},
        {0.0f,0.0f,0.0f},
        {0.0f,1.0f,0.0f},
        60.0f,0.1f,20.0f
    };
    float view_projection[16];
    float world[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    uint32_t polished_pixels[64u * 64u];
    uint32_t rough_pixels[64u * 64u];
    uint32_t polished_depth[64u * 64u];
    uint32_t rough_depth[64u * 64u];
    Hyr3DTarget polished_target = {
        polished_pixels, polished_depth,
        sizeof(polished_pixels), sizeof(polished_depth), 64u, 64u, 64u
    };
    Hyr3DTarget rough_target = {
        rough_pixels, rough_depth,
        sizeof(rough_pixels), sizeof(rough_depth), 64u, 64u, 64u
    };
    RwVisualRenderStyle style;
    RwVisualRenderStats stats;

    memset(polished_pixels, 0, sizeof(polished_pixels));
    memset(rough_pixels, 0, sizeof(rough_pixels));
    memset(polished_depth, 0, sizeof(polished_depth));
    memset(rough_depth, 0, sizeof(rough_depth));

    assert(rw_obj_load_memory(&mesh, obj, sizeof(obj) - 1u) == RW_VISUAL_OK);
    assert(rw_visual_camera_build_view_projection(&camera, 64u, 64u,
        view_projection) == RW_VISUAL_OK);
    assert(rw_mtl_load_memory(&mesh, polished_gold,
        sizeof(polished_gold) - 1u) == RW_VISUAL_OK);
    rw_visual_render_style_default(&style);
    style.camera_position = camera.position;
    assert(rw_hyr_render_mesh(&mesh, world, view_projection,
        polished_target, &style, &stats) == RW_VISUAL_OK);
    assert(stats.triangles_drawn >= 1u);

    assert(rw_mtl_load_memory(&mesh, rough_stone,
        sizeof(rough_stone) - 1u) == RW_VISUAL_OK);
    assert(rw_hyr_render_mesh(&mesh, world, view_projection,
        rough_target, &style, &stats) == RW_VISUAL_OK);
    assert(stats.triangles_drawn >= 1u);
    assert(memcmp(polished_pixels, rough_pixels, sizeof(polished_pixels)) != 0);
}

static void test_camera_rejects_degenerate_up(void)
{
    RwVisualCamera camera = {
        {0.0f,0.0f,3.0f},
        {0.0f,0.0f,0.0f},
        {0.0f,0.0f,1.0f},
        60.0f,0.1f,20.0f
    };
    float matrix[16];
    assert(rw_visual_camera_build_view_projection(&camera,64u,64u,matrix) ==
        RW_VISUAL_INVALID_ARGUMENT);
}

int main(void)
{
    test_camera_and_triangle_render();
    test_pbr_materials_change_the_rendered_surface();
    test_camera_rejects_degenerate_up();
    puts("RIFT WARDEN HopeYouRise visual renderer tests: OK");
    return 0;
}
