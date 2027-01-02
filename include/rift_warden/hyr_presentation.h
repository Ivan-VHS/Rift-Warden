#ifndef RIFT_WARDEN_HYR_PRESENTATION_H
#define RIFT_WARDEN_HYR_PRESENTATION_H

#include "hyr/hyr_render_plus.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Build the default cinematic duel camera.
 *
 * The camera is presentation-only: it does not translate either combat root,
 * advance simulation state or make visibility decisions for combat.
 * aspect_ratio must be the active render surface width divided by its height.
 */
HyrRenderStatus rw_hyr_build_duel_camera(float aspect_ratio,
    float out_view[16], float out_projection[16]);

#ifdef __cplusplus
}
#endif

#endif
