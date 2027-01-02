#include "rift_warden/presentation.h"
#include <string.h>

static uint16_t add_clamped(uint16_t value, uint16_t amount)
{
    const uint32_t sum = (uint32_t)value + (uint32_t)amount;
    return (uint16_t)(sum > 1000u ? 1000u : sum);
}

static void resolve_mood(const RwState *state, RwPresentationFrame *frame)
{
    switch ((RwPhase)state->phase) {
    case RW_PHASE_EXAMINATION:
        frame->mood = RW_MOOD_FROST_COURT;
        frame->fog_density_permille = 220u;
        frame->frost_density_permille = 760u;
        frame->ash_density_permille = 20u;
        frame->rift_emission_permille = 260u;
        frame->contrast_permille = 1080u;
        frame->silhouette_strength_permille = 620u;
        frame->wax_seal_strength_permille = 300u;
        break;
    case RW_PHASE_FRACTURE:
        frame->mood = RW_MOOD_FRACTURED_ABYSS;
        frame->fog_density_permille = 420u;
        frame->frost_density_permille = 420u;
        frame->ash_density_permille = 210u;
        frame->rift_emission_permille = 700u;
        frame->contrast_permille = 1240u;
        frame->silhouette_strength_permille = 820u;
        frame->wax_seal_strength_permille = 650u;
        break;
    case RW_PHASE_LAST_WARDEN:
        frame->mood = RW_MOOD_LAST_ECLIPSE;
        frame->fog_density_permille = 520u;
        frame->frost_density_permille = 120u;
        frame->ash_density_permille = 680u;
        frame->rift_emission_permille = 1000u;
        frame->contrast_permille = 1450u;
        frame->silhouette_strength_permille = 1000u;
        frame->wax_seal_strength_permille = 1000u;
        frame->eclipse_active = 1u;
        break;
    default:
        break;
    }
}

static void resolve_motion(const RwState *state, RwPresentationFrame *frame)
{
    if (state->boss_mode == RW_BOSS_TELEGRAPH) {
        frame->camera_impulse_permille = 110u;
        frame->motion_streak_permille = 120u;
    } else if (state->boss_mode == RW_BOSS_ACTIVE) {
        frame->camera_impulse_permille = 620u;
        frame->motion_streak_permille =
            state->phase == RW_PHASE_LAST_WARDEN ? 900u : 620u;
    } else if (state->boss_mode == RW_BOSS_STAGGERED) {
        frame->camera_impulse_permille = 360u;
        frame->motion_streak_permille = 180u;
    }

    if (state->rage_active != 0u) {
        frame->camera_impulse_permille =
            add_clamped(frame->camera_impulse_permille, 180u);
        frame->motion_streak_permille =
            add_clamped(frame->motion_streak_permille, 260u);
    }
    if (state->echo_afterimage != 0u) {
        frame->rift_emission_permille =
            add_clamped(frame->rift_emission_permille, 180u);
        frame->motion_streak_permille =
            add_clamped(frame->motion_streak_permille, 120u);
    }
    frame->boss_silhouette_visible =
        (uint8_t)(state->boss_mode != RW_BOSS_DEFEATED);
}

static uint8_t resolve_cue(uint32_t events)
{
    if ((events & RW_EVENT_PLAYER_DEFEATED) != 0u) return RW_CUE_SENTENCE_CLOSED;
    if ((events & RW_EVENT_BOSS_DEFEATED) != 0u) return RW_CUE_JUDGMENT_RELEASE;
    if ((events & RW_EVENT_PERFECT_PARRY) != 0u) return RW_CUE_VERDICT_SHATTER;
    if ((events & RW_EVENT_PERFECT_SHIFT) != 0u) return RW_CUE_RIFT_SLIP;
    if ((events & RW_EVENT_PLAYER_HIT) != 0u) return RW_CUE_WAX_BRAND;
    if ((events & RW_EVENT_BOSS_HIT) != 0u) return RW_CUE_WAX_SEAL_BREAK;
    if ((events & RW_EVENT_GUARD_BAIT) != 0u) return RW_CUE_FALSE_VERDICT;
    if ((events & RW_EVENT_ECHO_TELL) != 0u) return RW_CUE_ECHO_TRAIL;
    if ((events & RW_EVENT_RAGE_STARTED) != 0u) return RW_CUE_RAGE_SURGE;
    if ((events & RW_EVENT_PHASE_CHANGED) != 0u) return RW_CUE_PHASE_REVEAL;
    if ((events & RW_EVENT_ATTACK_ACTIVE) != 0u) return RW_CUE_IMPACT;
    if ((events & RW_EVENT_ATTACK_TELEGRAPH) != 0u) return RW_CUE_VERDICT_TELEGRAPH;
    return RW_CUE_NONE;
}

RwStatus rw_presentation_resolve(const RwState *state, RwPresentationFrame *frame)
{
    if (state == NULL || frame == NULL) return RW_INVALID_ARGUMENT;
    if (rw_validate_state(state) != RW_OK) return RW_ILLEGAL_STATE;
    memset(frame, 0, sizeof(*frame));
    resolve_mood(state, frame);
    resolve_motion(state, frame);
    frame->cue = resolve_cue(state->event_mask);
    return RW_OK;
}

const char *rw_world_mood_name(RwWorldMood mood)
{
    switch (mood) {
    case RW_MOOD_FROST_COURT: return "The Frost Court";
    case RW_MOOD_FRACTURED_ABYSS: return "The Fractured Abyss";
    case RW_MOOD_LAST_ECLIPSE: return "The Last Eclipse";
    default: return "Unknown Mood";
    }
}

const char *rw_presentation_cue_name(RwPresentationCue cue)
{
    switch (cue) {
    case RW_CUE_NONE: return "None";
    case RW_CUE_VERDICT_TELEGRAPH: return "Verdict Telegraph";
    case RW_CUE_IMPACT: return "Impact";
    case RW_CUE_WAX_BRAND: return "Wax Brand";
    case RW_CUE_WAX_SEAL_BREAK: return "Wax Seal Break";
    case RW_CUE_VERDICT_SHATTER: return "Verdict Shatter";
    case RW_CUE_RIFT_SLIP: return "Rift Slip";
    case RW_CUE_ECHO_TRAIL: return "Echo Trail";
    case RW_CUE_FALSE_VERDICT: return "False Verdict";
    case RW_CUE_PHASE_REVEAL: return "Phase Reveal";
    case RW_CUE_RAGE_SURGE: return "Rage Surge";
    case RW_CUE_JUDGMENT_RELEASE: return "Judgment Release";
    case RW_CUE_SENTENCE_CLOSED: return "Sentence Closed";
    default: return "Unknown Cue";
    }
}


static uint8_t telegraph_glyph_for_shape(uint8_t shape)
{
    switch ((RwAttackShape)shape) {
    case RW_ATTACK_SHAPE_HIGH: return RW_TELEGRAPH_GLYPH_HIGH_ARC;
    case RW_ATTACK_SHAPE_THRUST: return RW_TELEGRAPH_GLYPH_THRUST_LINE;
    case RW_ATTACK_SHAPE_SWEEP: return RW_TELEGRAPH_GLYPH_SWEEP_ARC;
    case RW_ATTACK_SHAPE_PROJECTILE: return RW_TELEGRAPH_GLYPH_RIFT_DIAMOND;
    case RW_ATTACK_SHAPE_UNBLOCKABLE: return RW_TELEGRAPH_GLYPH_VOID_CROSS;
    case RW_ATTACK_SHAPE_BAIT: return RW_TELEGRAPH_GLYPH_WAX_SEAL;
    default: return RW_TELEGRAPH_GLYPH_NONE;
    }
}

RwStatus rw_combat_telegraph_resolve(
    const RwState *state,
    const RwConfig *config,
    uint8_t high_contrast,
    RwCombatTelegraph *telegraph)
{
    RwCombatTelegraph result;
    uint16_t remaining;
    uint32_t color;

    if (state == NULL || config == NULL || telegraph == NULL ||
        high_contrast > 1u) {
        return RW_INVALID_ARGUMENT;
    }
    if (rw_validate_state(state) != RW_OK ||
        rw_config_validate(config) != RW_OK) {
        return RW_ILLEGAL_STATE;
    }

    memset(&result, 0, sizeof(result));
    result.high_contrast = high_contrast;
    if (state->boss_mode != RW_BOSS_TELEGRAPH &&
        state->boss_mode != RW_BOSS_ACTIVE) {
        *telegraph = result;
        return RW_OK;
    }

    result.glyph = telegraph_glyph_for_shape(state->boss_attack_shape);
    if (result.glyph == RW_TELEGRAPH_GLYPH_NONE)
        return RW_ILLEGAL_STATE;

    result.active = 1u;
    result.attack_shape = state->boss_attack_shape;
    remaining = state->boss_mode == RW_BOSS_TELEGRAPH
        ? state->telegraph_remaining : state->active_remaining;
    result.remaining_ticks = remaining;

    if (state->boss_mode == RW_BOSS_ACTIVE || remaining <= config->perfect_parry_ticks) {
        result.urgency_permille = 1000u;
    } else if (remaining <= config->perfect_shift_ticks) {
        result.urgency_permille = 920u;
    } else if (remaining <= config->normal_parry_ticks) {
        result.urgency_permille = 760u;
    } else {
        result.urgency_permille = 420u;
    }

    if (high_contrast != 0u) {
        color = UINT32_C(0xffffffff);
    } else if (state->boss_attack_shape == RW_ATTACK_SHAPE_UNBLOCKABLE) {
        color = UINT32_C(0xffff514e);
    } else if (state->boss_attack_shape == RW_ATTACK_SHAPE_BAIT ||
               state->empty_guard_active != 0u) {
        color = UINT32_C(0xffffd08a);
    } else if (state->phase == RW_PHASE_LAST_WARDEN) {
        color = UINT32_C(0xffff6b58);
    } else if (state->phase == RW_PHASE_FRACTURE) {
        color = UINT32_C(0xff41d8e8);
    } else {
        color = UINT32_C(0xffb7d5e8);
    }

    result.color_argb = color;
    *telegraph = result;
    return RW_OK;
}
