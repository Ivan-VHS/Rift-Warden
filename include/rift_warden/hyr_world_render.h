#ifndef RIFT_WARDEN_HYR_WORLD_RENDER_H
#define RIFT_WARDEN_HYR_WORLD_RENDER_H

#include <stdint.h>

#include "hyr/hyr_animation.h"
#include "hyr/hyr_render_plus.h"
#include "rift_warden/fixed_duel.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RW_WORLD_HOME_HUB UINT8_MAX

typedef enum RwWorldRenderStatus {
    RW_WORLD_RENDER_OK = 0,
    RW_WORLD_RENDER_INVALID_ARGUMENT,
    RW_WORLD_RENDER_ENGINE_ERROR
} RwWorldRenderStatus;

/*
 * Renderer-owned ambience state. Reset this structure to zero when a view is
 * created; room changes re-seed the short HopeYouRise animation clip.
 */
typedef struct RwWorldRenderState {
    HyrAnimPlayer accent_animation;
    uint64_t last_tick;
    uint8_t current_room;
    uint8_t initialized;
    uint8_t reserved[6];
} RwWorldRenderState;

/*
 * Renders one procedural low-poly 3D blockout into a HopeYouRise 3D target.
 * room_id is RW_WORLD_HOME_HUB or one of the seven RwRoomId values.
 * This function changes only the render target and renderer-owned animation
 * state; it never mutates campaign or duel state.
 */
RwWorldRenderStatus rw_hyr_world_render(
    Hyr3DTarget target,
    uint8_t room_id,
    const RwState *duel_state,
    uint64_t simulation_tick,
    RwWorldRenderState *render_state
);

#ifdef __cplusplus
}
#endif
#endif
