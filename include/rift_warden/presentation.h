#ifndef RIFT_WARDEN_PRESENTATION_H
#define RIFT_WARDEN_PRESENTATION_H
#include "rift_warden/fixed_duel.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum RwWorldMood {
    RW_MOOD_FROST_COURT = 1,
    RW_MOOD_FRACTURED_ABYSS,
    RW_MOOD_LAST_ECLIPSE
} RwWorldMood;

typedef enum RwPresentationCue {
    RW_CUE_NONE = 0,
    RW_CUE_VERDICT_TELEGRAPH,
    RW_CUE_IMPACT,
    RW_CUE_WAX_BRAND,
    RW_CUE_WAX_SEAL_BREAK,
    RW_CUE_VERDICT_SHATTER,
    RW_CUE_RIFT_SLIP,
    RW_CUE_ECHO_TRAIL,
    RW_CUE_FALSE_VERDICT,
    RW_CUE_PHASE_REVEAL,
    RW_CUE_RAGE_SURGE,
    RW_CUE_JUDGMENT_RELEASE,
    RW_CUE_SENTENCE_CLOSED
} RwPresentationCue;

/*
 * Pure renderer-facing output derived from authoritative duel state.
 * Density/emission/cue intensities use 0..1000. Contrast is a scale value
 * and may exceed 1000 to preserve the phase-specific visual treatment.
 */
typedef struct RwPresentationFrame {
    uint16_t fog_density_permille;
    uint16_t frost_density_permille;
    uint16_t ash_density_permille;
    uint16_t rift_emission_permille;
    uint16_t contrast_permille;
    uint16_t camera_impulse_permille;
    uint16_t motion_streak_permille;
    uint16_t silhouette_strength_permille;
    uint16_t wax_seal_strength_permille;
    uint8_t mood;
    uint8_t cue;
    uint8_t eclipse_active;
    uint8_t boss_silhouette_visible;
} RwPresentationFrame;

RwStatus rw_presentation_resolve(const RwState *state, RwPresentationFrame *frame);
const char *rw_world_mood_name(RwWorldMood mood);
const char *rw_presentation_cue_name(RwPresentationCue cue);

#ifdef __cplusplus
}
#endif
#endif
