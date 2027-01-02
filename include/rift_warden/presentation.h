#ifndef RIFT_WARDEN_PRESENTATION_H
#define RIFT_WARDEN_PRESENTATION_H

#include "rift_warden/fixed_duel.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RW_PRESENTATION_SCHEMA_VERSION 1u
#define RW_PRESENTATION_COLOR_OPAQUE UINT32_C(0xff000000)

typedef enum RwPresentationStatus {
    RW_PRESENTATION_OK = 0,
    RW_PRESENTATION_INVALID_ARGUMENT,
    RW_PRESENTATION_INVALID_STATE,
    RW_PRESENTATION_INVALID_CONFIG
} RwPresentationStatus;

typedef enum RwVisualGlyph {
    RW_VISUAL_GLYPH_NONE = 0,
    RW_VISUAL_GLYPH_HIGH_ARC,
    RW_VISUAL_GLYPH_THRUST_LINE,
    RW_VISUAL_GLYPH_SWEEP_ARC,
    RW_VISUAL_GLYPH_RIFT_PROJECTILE,
    RW_VISUAL_GLYPH_VOID_MARK,
    RW_VISUAL_GLYPH_BAIT_SEAL
} RwVisualGlyph;

enum {
    RW_CUE_ATTACK_TELEGRAPH = 1u << 0u,
    RW_CUE_ATTACK_RELEASE = 1u << 1u,
    RW_CUE_ATTACK_RECOVERED = 1u << 2u,
    RW_CUE_PLAYER_IMPACT = 1u << 3u,
    RW_CUE_WARDEN_IMPACT = 1u << 4u,
    RW_CUE_PERFECT_PARRY = 1u << 5u,
    RW_CUE_PERFECT_SHIFT = 1u << 6u,
    RW_CUE_COUNTER = 1u << 7u,
    RW_CUE_PHASE_TRANSITION = 1u << 8u,
    RW_CUE_RAGE_AWAKENED = 1u << 9u,
    RW_CUE_WARDEN_DEFEATED = 1u << 10u,
    RW_CUE_PLAYER_DEFEATED = 1u << 11u,
    RW_CUE_COMBO = 1u << 12u,
    RW_CUE_ECHO_AFTERIMAGE = 1u << 13u,
    RW_CUE_GUARD_BAIT = 1u << 14u
};

typedef struct RwPresentationOptions {
    uint16_t max_camera_shake_permille;
    uint8_t reduced_motion;
    uint8_t high_contrast;
} RwPresentationOptions;

/*
 * A compact, allocation-free snapshot for render and host adapters.
 * It is derived from RwState and never feeds back into combat authority.
 * Color channels use 0xAARRGGBB; normalized intensity values use 0..1000.
 */
typedef struct RwPresentationFrame {
    uint64_t tick;
    uint32_t source_event_mask;
    uint32_t cue_mask;
    uint32_t player_health_permille;
    uint32_t boss_health_permille;
    uint32_t counter_window_progress_permille;
    uint32_t tell_intensity_permille;
    uint32_t weapon_glow_permille;
    uint32_t arena_rift_intensity_permille;
    uint32_t arena_floor_argb;
    uint32_t arena_rim_argb;
    uint32_t boss_bar_argb;
    uint32_t player_bar_argb;
    uint32_t telegraph_argb;
    uint32_t impact_argb;
    uint16_t telegraph_remaining_ticks;
    uint16_t active_remaining_ticks;
    uint16_t recovery_remaining_ticks;
    uint16_t counter_elapsed_ticks;
    uint16_t combo_count;
    uint16_t combo_multiplier_permille;
    uint16_t camera_shake_ticks;
    uint16_t camera_shake_permille;
    uint8_t phase;
    uint8_t boss_mode;
    uint8_t boss_attack;
    uint8_t attack_shape;
    uint8_t telegraph_glyph;
    uint8_t sequence_step;
    uint8_t sequence_length;
    uint8_t counter_available;
    uint8_t rage_active;
    uint8_t echo_afterimage;
    uint8_t empty_guard_active;
    uint8_t reduced_motion;
    uint8_t high_contrast;
    uint8_t reserved[2];
} RwPresentationFrame;

void rw_presentation_options_default(RwPresentationOptions *options);
RwPresentationStatus rw_presentation_build(
    const RwState *state,
    const RwConfig *config,
    const RwPresentationOptions *options,
    RwPresentationFrame *out_frame);
RwPresentationStatus rw_presentation_validate(const RwPresentationFrame *frame);

#ifdef __cplusplus
}
#endif

#endif
