#ifndef RIFT_WARDEN_PRESENTATION_H
#define RIFT_WARDEN_PRESENTATION_H

#include "rift_warden/fixed_duel.h"

#ifdef RW_HAS_HYR
#include <hyr/hyr_render_plus.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum RwPresentationStatus {
    RW_PRESENTATION_OK = 0,
    RW_PRESENTATION_INVALID_ARGUMENT,
    RW_PRESENTATION_INVALID_GAME_STATE,
    RW_PRESENTATION_ENGINE_ERROR
} RwPresentationStatus;

typedef struct RwPresentationOptions {
    float exposure;
    float camera_height;
    float camera_distance;
    uint8_t show_hud;
    uint8_t reserved[3];
} RwPresentationOptions;

/* Read-only presentation: this function never advances or mutates the duel. */
RwPresentationOptions rw_presentation_default_options(void);
RwPresentationStatus rw_presentation_render(
    const RwState *state,
    Hyr3DTarget target,
    const RwPresentationOptions *options
);

#ifdef __cplusplus
}
#endif
#endif /* RW_HAS_HYR */
#endif /* RIFT_WARDEN_PRESENTATION_H */
