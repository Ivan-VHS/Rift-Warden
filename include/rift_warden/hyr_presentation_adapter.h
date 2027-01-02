#ifndef RIFT_WARDEN_HYR_PRESENTATION_ADAPTER_H
#define RIFT_WARDEN_HYR_PRESENTATION_ADAPTER_H

#include "rift_warden/presentation.h"
#include "hyr/hyr_camera_rig.h"
#include "hyr/hyr_particles.h"
#include "hyr/hyr_render_plus.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum RwHyrPresentationStatus {
    RW_HYR_PRESENTATION_OK = 0,
    RW_HYR_PRESENTATION_INVALID_ARGUMENT,
    RW_HYR_PRESENTATION_ENGINE_ERROR
} RwHyrPresentationStatus;

/*
 * Screen-space impact origin is supplied by the host after projecting the
 * confirmed world-space combat event. The adapter never guesses world-to-screen
 * coordinates and never writes to RwState.
 */
typedef struct RwHyrPresentationContext {
    HyrCameraRig *camera;
    HyrParticleSystem *particles;
    int32_t impact_screen_x_q16;
    int32_t impact_screen_y_q16;
    uint64_t effect_seed;
} RwHyrPresentationContext;

typedef struct RwHyrRiftRing {
    int32_t center_x_px;
    int32_t center_y_px;
    int32_t inner_radius_px;
    int32_t outer_radius_px;
    uint32_t depth24;
} RwHyrRiftRing;

typedef struct RwHyrOverlayLayout {
    int32_t boss_bar_x;
    int32_t boss_bar_y;
    int32_t boss_bar_width;
    int32_t boss_bar_height;
    int32_t player_bar_x;
    int32_t player_bar_y;
    int32_t player_bar_width;
    int32_t player_bar_height;
    int32_t tell_center_x;
    int32_t tell_center_y;
    int32_t tell_radius;
} RwHyrOverlayLayout;

/* Applies one-shot event cues to optional HYR camera and particle systems. */
RwHyrPresentationStatus rw_hyr_presentation_apply(
    const RwPresentationFrame *frame,
    const RwHyrPresentationContext *context);

/* Draws a shaded, screen-projected rift rim with HYR's 3D triangle rasterizer. */
RwHyrPresentationStatus rw_hyr_presentation_draw_rift_ring(
    Hyr3DTarget target,
    const RwHyrRiftRing *ring,
    const RwPresentationFrame *frame);

/* Draws health bars and a shape-specific, readable attack telegraph. */
RwHyrPresentationStatus rw_hyr_presentation_draw_overlay(
    HyrRenderSurface surface,
    const RwHyrOverlayLayout *layout,
    const RwPresentationFrame *frame);

#ifdef __cplusplus
}
#endif

#endif
