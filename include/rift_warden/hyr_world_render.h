#ifndef RIFT_WARDEN_HYR_WORLD_RENDER_H
#define RIFT_WARDEN_HYR_WORLD_RENDER_H
#include <stdint.h>
#include "hyr/hyr_animation.h"
#include "hyr/hyr_render_plus.h"
#include "rift_warden/art_catalog.h"
#include "rift_warden/fixed_duel.h"
#include "rift_warden/world_visual_assets.h"
#ifdef __cplusplus
extern "C" {
#endif
#define RW_WORLD_ENDING_SCREEN UINT8_C(253)
#define RW_WORLD_MAIN_MENU UINT8_C(254)
#define RW_WORLD_HOME_HUB UINT8_MAX
typedef enum RwWorldRenderStatus {RW_WORLD_RENDER_OK=0,RW_WORLD_RENDER_INVALID_ARGUMENT,RW_WORLD_RENDER_ENGINE_ERROR} RwWorldRenderStatus;
typedef struct RwWorldRenderState {
 HyrAnimPlayer accent_animation;uint64_t last_tick;uint8_t current_room;uint8_t initialized;uint8_t reserved[6];
} RwWorldRenderState;
/* Art mode composes room backplates and concept portraits with live duel silhouettes.
 * A null/incomplete catalog retains the procedural HopeYouRise blockout fallback. */
RwWorldRenderStatus rw_hyr_world_render_with_assets(Hyr3DTarget target,uint8_t room_id,const RwState *duel_state,
 uint64_t simulation_tick,const RwArtCatalog *art,const RwWorldVisualAssets *visual_assets,
 RwWorldRenderState *render_state);
RwWorldRenderStatus rw_hyr_world_render(Hyr3DTarget target,uint8_t room_id,const RwState *duel_state,
 uint64_t simulation_tick,const RwArtCatalog *art,RwWorldRenderState *render_state);
#ifdef __cplusplus
}
#endif
#endif
