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

static void test_phase_pbr_style_and_telegraph_render(void)
{
    RwState state;
    RwConfig config = rw_default_config();
    RwPresentationFrame presentation;
    RwVisualRenderStyle frost;
    RwVisualRenderStyle fracture;
    RwVisualRenderStyle eclipse;
    RwCombatTelegraph telegraph;
    uint32_t pixels[64u * 64u];
    HyrRenderSurface surface = {pixels, sizeof(pixels), 64u, 64u, 64u};
    size_t lit = 0u;

    assert(rw_init(&state, &config) == RW_OK);
    assert(rw_presentation_resolve(&state, &presentation) == RW_OK);
    assert(rw_visual_render_style_from_presentation(&presentation, &frost) == RW_VISUAL_OK);

    state.phase = RW_PHASE_FRACTURE;
    assert(rw_presentation_resolve(&state, &presentation) == RW_OK);
    assert(rw_visual_render_style_from_presentation(&presentation, &fracture) == RW_VISUAL_OK);

    state.phase = RW_PHASE_LAST_WARDEN;
    assert(rw_presentation_resolve(&state, &presentation) == RW_OK);
    assert(rw_visual_render_style_from_presentation(&presentation, &eclipse) == RW_VISUAL_OK);

    assert(frost.fog_density_permille < fracture.fog_density_permille);
    assert(fracture.fog_density_permille < eclipse.fog_density_permille);
    assert(frost.emission_strength < fracture.emission_strength);
    assert(fracture.emission_strength < eclipse.emission_strength);
    assert(frost.roughness > fracture.roughness);
    assert(fracture.roughness > eclipse.roughness);
    assert(rw_visual_render_style_from_presentation(NULL, &frost) ==
        RW_VISUAL_INVALID_ARGUMENT);

    assert(rw_init(&state, &config) == RW_OK);
    assert(rw_step(&state, &config) == RW_OK);
    assert(rw_combat_telegraph_resolve(&state, &config, 0u, &telegraph) == RW_OK);
    assert(telegraph.active == 1u);
    memset(pixels, 0, sizeof(pixels));
    assert(rw_hyr_draw_combat_telegraph(surface, 32, 30, 14, &telegraph) == RW_VISUAL_OK);
    for (size_t i = 0u; i < 64u * 64u; ++i) {
        if (pixels[i] != 0u) ++lit;
    }
    assert(lit > 8u);
}

int main(void)
{
    test_camera_and_triangle_render();
    test_camera_rejects_degenerate_up();
    test_phase_pbr_style_and_telegraph_render();
    puts("RIFT WARDEN HopeYouRise visual renderer tests: OK");
    return 0;
}
