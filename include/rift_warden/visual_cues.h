#ifndef RIFT_WARDEN_VISUAL_CUES_H
#define RIFT_WARDEN_VISUAL_CUES_H

#include "rift_warden/fixed_duel.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum RwVisualStatus {
    RW_VISUAL_OK = 0,
    RW_VISUAL_INVALID_ARGUMENT,
    RW_VISUAL_INVALID_STATE
} RwVisualStatus;

typedef enum RwVisualMaterial {
    RW_VISUAL_MATERIAL_IRON = 1,
    RW_VISUAL_MATERIAL_FRACTURED_IRON,
    RW_VISUAL_MATERIAL_ASHEN_STEEL
} RwVisualMaterial;

typedef enum RwVisualArenaMood {
    RW_VISUAL_ARENA_ORDER = 1,
    RW_VISUAL_ARENA_FRACTURE,
    RW_VISUAL_ARENA_LAST_JUDGMENT
} RwVisualArenaMood;

typedef enum RwVisualSpotlight {
    RW_VISUAL_SPOTLIGHT_NEUTRAL = 0,
    RW_VISUAL_SPOTLIGHT_TELEGRAPH,
    RW_VISUAL_SPOTLIGHT_COUNTER,
    RW_VISUAL_SPOTLIGHT_VICTORY,
    RW_VISUAL_SPOTLIGHT_DEFEAT
} RwVisualSpotlight;

typedef struct RwVisualFrame {
    uint32_t confirmed_events;
    uint32_t arena_base_argb;
    uint32_t boss_base_argb;
    uint32_t boss_accent_argb;
    uint32_t telegraph_argb;
    uint16_t telegraph_progress_permille;
    uint16_t edge_light_permille;
    uint16_t fog_density_permille;
    uint16_t camera_impulse_q16;
    uint8_t phase;
    uint8_t boss_mode;
    uint8_t boss_attack;
    uint8_t attack_shape;
    uint8_t boss_material;
    uint8_t arena_mood;
    uint8_t spotlight;
    uint8_t echo_visible;
    uint8_t rage_visible;
    uint8_t reserved[3];
} RwVisualFrame;

/* Translate authoritative combat state into presentation-only cues.
 * This function never mutates the simulation state or confirms a hit. */
RwVisualStatus rw_visual_frame_from_state(const RwState *state, RwVisualFrame *out_frame);

#ifdef __cplusplus
}
#endif
#endif
