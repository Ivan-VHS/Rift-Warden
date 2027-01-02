#include "rift_warden/hyr_world_render.h"
#include "rift_warden/campaign.h"
#include "rift_warden/world_visual_assets.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TEST_WIDTH 160u
#define TEST_HEIGHT 120u
#define TEST_PIXELS (TEST_WIDTH * TEST_HEIGHT)

static uint64_t image_hash(const uint32_t *pixels, size_t count)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    size_t i;
    for (i=0u;i<count;++i) hash = (hash ^ pixels[i]) * UINT64_C(1099511628211);
    return hash;
}

int main(void)
{
    uint32_t color[TEST_PIXELS];
    uint32_t depth[TEST_PIXELS];
    Hyr3DTarget target;
    RwWorldRenderState state;
    RwWorldVisualAssets visual_assets = {0};
    uint64_t first_hash;
    unsigned room;
    memset(&target,0,sizeof(target));
    memset(&state,0,sizeof(state));
    target.color_argb=color;
    target.depth24=depth;
    target.color_bytes=sizeof(color);
    target.depth_bytes=sizeof(depth);
    target.width=TEST_WIDTH;
    target.height=TEST_HEIGHT;
    target.pitch_pixels=TEST_WIDTH;

    assert(rw_world_visual_assets_load(&visual_assets,"assets")==RW_WORLD_ASSETS_OK);
    assert(rw_world_visual_assets_ready(&visual_assets)!=0);
    assert(rw_hyr_world_render_with_assets(target,RW_WORLD_HOME_HUB,NULL,0u,
        NULL,&visual_assets,&state)==RW_WORLD_RENDER_OK);
    first_hash=image_hash(color,TEST_PIXELS);
    assert(first_hash!=0u);

    memset(color,0,sizeof(color));
    memset(depth,0,sizeof(depth));
    assert(rw_hyr_world_render_with_assets(target,RW_WORLD_MAIN_MENU,NULL,1u,
        NULL,&visual_assets,&state)==RW_WORLD_RENDER_OK);
    {
        const uint64_t menu_hash=image_hash(color,TEST_PIXELS);
        assert(menu_hash!=0u && menu_hash!=first_hash);
    }

    memset(color,0,sizeof(color));
    memset(depth,0,sizeof(depth));
    assert(rw_hyr_world_render_with_assets(target,RW_WORLD_ENDING_SCREEN,NULL,2u,
        NULL,&visual_assets,&state)==RW_WORLD_RENDER_OK);
    {
        const uint64_t ending_hash=image_hash(color,TEST_PIXELS);
        assert(ending_hash!=0u && ending_hash!=first_hash);
        size_t nonzero_depth=0u;
        size_t i;
        for(i=0u;i<TEST_PIXELS;++i) if(depth[i]!=0u) ++nonzero_depth;
        assert(nonzero_depth>250u);
    }
    for(room=0u;room<RW_CAMPAIGN_ROOM_COUNT;++room){
        uint64_t hash;
        memset(color,0,sizeof(color));
        memset(depth,0,sizeof(depth));
        RwState duel;
        assert(rw_init(&duel,NULL)==RW_OK);
        assert(rw_hyr_world_render_with_assets(target,(uint8_t)room,&duel,(uint64_t)room*120u+1u,NULL,&visual_assets,&state)==RW_WORLD_RENDER_OK);
        hash=image_hash(color,TEST_PIXELS);
        assert(hash!=first_hash);
    }
    assert(rw_hyr_world_render(target,250u,NULL,1000u,NULL,&state)==RW_WORLD_RENDER_INVALID_ARGUMENT);
    assert(rw_hyr_world_render(target,0u,NULL,1000u,NULL,&state)==RW_WORLD_RENDER_INVALID_ARGUMENT);
    target.depth_bytes=1u;
    assert(rw_hyr_world_render(target,RW_WORLD_HOME_HUB,NULL,1001u,NULL,&state)==RW_WORLD_RENDER_INVALID_ARGUMENT);
    rw_world_visual_assets_destroy(&visual_assets);
    assert(rw_world_visual_assets_ready(&visual_assets)==0);
    puts("Rift Warden HopeYouRise world render tests passed.");
    return 0;
}
