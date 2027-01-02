#include "rift_warden/presentation.h"

#include <string.h>

#define RW_PERMILLE_ONE 1000u

static uint32_t ratio_permille(uint32_t value, uint32_t maximum)
{
    uint64_t scaled;
    if (maximum == 0u) return 0u;
    scaled = ((uint64_t)value * RW_PERMILLE_ONE) / maximum;
    return scaled > RW_PERMILLE_ONE ? RW_PERMILLE_ONE : (uint32_t)scaled;
}

static uint8_t glyph_for_shape(uint8_t shape)
{
    switch ((RwAttackShape)shape) {
    case RW_ATTACK_SHAPE_HIGH: return RW_VISUAL_GLYPH_HIGH_ARC;
    case RW_ATTACK_SHAPE_THRUST: return RW_VISUAL_GLYPH_THRUST_LINE;
    case RW_ATTACK_SHAPE_SWEEP: return RW_VISUAL_GLYPH_SWEEP_ARC;
    case RW_ATTACK_SHAPE_PROJECTILE: return RW_VISUAL_GLYPH_RIFT_PROJECTILE;
    case RW_ATTACK_SHAPE_UNBLOCKABLE: return RW_VISUAL_GLYPH_VOID_MARK;
    case RW_ATTACK_SHAPE_BAIT: return RW_VISUAL_GLYPH_BAIT_SEAL;
    default: return RW_VISUAL_GLYPH_NONE;
    }
}

static uint32_t cues_from_events(uint32_t events)
{
    uint32_t cues = 0u;
    if ((events & RW_EVENT_ATTACK_TELEGRAPH) != 0u) cues |= RW_CUE_ATTACK_TELEGRAPH;
    if ((events & RW_EVENT_ATTACK_ACTIVE) != 0u) cues |= RW_CUE_ATTACK_RELEASE;
    if ((events & RW_EVENT_ATTACK_RECOVERED) != 0u) cues |= RW_CUE_ATTACK_RECOVERED;
    if ((events & RW_EVENT_PLAYER_HIT) != 0u) cues |= RW_CUE_PLAYER_IMPACT;
    if ((events & RW_EVENT_BOSS_HIT) != 0u) cues |= RW_CUE_WARDEN_IMPACT;
    if ((events & RW_EVENT_PERFECT_PARRY) != 0u) cues |= RW_CUE_PERFECT_PARRY;
    if ((events & RW_EVENT_PERFECT_SHIFT) != 0u) cues |= RW_CUE_PERFECT_SHIFT;
    if ((events & RW_EVENT_COUNTER) != 0u) cues |= RW_CUE_COUNTER;
    if ((events & RW_EVENT_PHASE_CHANGED) != 0u) cues |= RW_CUE_PHASE_TRANSITION;
    if ((events & RW_EVENT_RAGE_STARTED) != 0u) cues |= RW_CUE_RAGE_AWAKENED;
    if ((events & RW_EVENT_BOSS_DEFEATED) != 0u) cues |= RW_CUE_WARDEN_DEFEATED;
    if ((events & RW_EVENT_PLAYER_DEFEATED) != 0u) cues |= RW_CUE_PLAYER_DEFEATED;
    if ((events & RW_EVENT_COMBO) != 0u) cues |= RW_CUE_COMBO;
    if ((events & RW_EVENT_ECHO_TELL) != 0u) cues |= RW_CUE_ECHO_AFTERIMAGE;
    if ((events & RW_EVENT_GUARD_BAIT) != 0u) cues |= RW_CUE_GUARD_BAIT;
    return cues;
}

static void apply_phase_palette(RwPresentationFrame *frame)
{
    switch ((RwPhase)frame->phase) {
    case RW_PHASE_FRACTURE:
        frame->arena_floor_argb = UINT32_C(0xff19151b);
        frame->arena_rim_argb = UINT32_C(0xffa95d43);
        frame->boss_bar_argb = UINT32_C(0xffffa34d);
        frame->player_bar_argb = UINT32_C(0xffd9d0c0);
        frame->telegraph_argb = UINT32_C(0xffffbd72);
        frame->impact_argb = UINT32_C(0xffffe0b1);
        break;
    case RW_PHASE_LAST_WARDEN:
        frame->arena_floor_argb = UINT32_C(0xff110f16);
        frame->arena_rim_argb = UINT32_C(0xffc28b54);
        frame->boss_bar_argb = UINT32_C(0xffffdf9b);
        frame->player_bar_argb = UINT32_C(0xffeee4d0);
        frame->telegraph_argb = UINT32_C(0xffff6b58);
        frame->impact_argb = UINT32_C(0xfffff0c7);
        break;
    case RW_PHASE_EXAMINATION:
    default:
        frame->arena_floor_argb = UINT32_C(0xff181922);
        frame->arena_rim_argb = UINT32_C(0xff746b5e);
        frame->boss_bar_argb = UINT32_C(0xffd2b06f);
        frame->player_bar_argb = UINT32_C(0xffd6d0c3);
        frame->telegraph_argb = UINT32_C(0xffdfbd7a);
        frame->impact_argb = UINT32_C(0xffffe8bd);
        break;
    }

    frame->arena_rift_intensity_permille =
        frame->phase == RW_PHASE_LAST_WARDEN ? 760u :
        (frame->phase == RW_PHASE_FRACTURE ? 440u : 180u);

    if (frame->rage_active != 0u) {
        frame->arena_rift_intensity_permille += 160u;
        if (frame->arena_rift_intensity_permille > RW_PERMILLE_ONE)
            frame->arena_rift_intensity_permille = RW_PERMILLE_ONE;
    }
}

static void apply_threat_state(
    RwPresentationFrame *frame,
    const RwState *state,
    const RwConfig *config)
{
    if (state->boss_mode == RW_BOSS_TELEGRAPH) {
        frame->telegraph_glyph = glyph_for_shape(state->boss_attack_shape);
        frame->tell_intensity_permille =
            state->telegraph_remaining <= config->perfect_shift_ticks ? 1000u :
            (state->telegraph_remaining <= config->perfect_parry_ticks ? 900u :
             (state->telegraph_remaining <= config->normal_parry_ticks ? 740u : 420u));
        if (state->empty_guard_active != 0u)
            frame->telegraph_argb = UINT32_C(0xffffd08a);
        if (state->boss_attack_shape == RW_ATTACK_SHAPE_UNBLOCKABLE)
            frame->telegraph_argb = UINT32_C(0xffff514e);
    } else if (state->boss_mode == RW_BOSS_ACTIVE) {
        frame->telegraph_glyph = glyph_for_shape(state->boss_attack_shape);
        frame->tell_intensity_permille = 1000u;
        if (state->boss_attack_shape == RW_ATTACK_SHAPE_UNBLOCKABLE)
            frame->telegraph_argb = UINT32_C(0xffff514e);
    } else {
        frame->telegraph_glyph = RW_VISUAL_GLYPH_NONE;
        frame->tell_intensity_permille = 0u;
    }

    if (state->boss_mode == RW_BOSS_ACTIVE)
        frame->weapon_glow_permille = 900u;
    else if (state->boss_mode == RW_BOSS_TELEGRAPH)
        frame->weapon_glow_permille = 350u;
    else if (state->boss_mode == RW_BOSS_STAGGERED)
        frame->weapon_glow_permille = 180u;
    else
        frame->weapon_glow_permille = 100u;

    if (state->rage_active != 0u && frame->weapon_glow_permille < 900u)
        frame->weapon_glow_permille += 100u;

    if (state->counter_available != 0u &&
        state->boss_mode == RW_BOSS_STAGGERED) {
        const uint32_t start = config->counter_window_start_ticks;
        const uint32_t end = config->counter_window_end_ticks;
        uint32_t elapsed = state->counter_elapsed_ticks;
        if (elapsed <= start) {
            frame->counter_window_progress_permille = 0u;
        } else if (elapsed >= end) {
            frame->counter_window_progress_permille = RW_PERMILLE_ONE;
        } else {
            frame->counter_window_progress_permille =
                ratio_permille(elapsed - start, end - start);
        }
    }
}

static void apply_camera_cue(
    RwPresentationFrame *frame,
    const RwPresentationOptions *options)
{
    uint16_t requested = 0u;
    uint16_t duration = 0u;
    const uint32_t cues = frame->cue_mask;

    if ((cues & RW_CUE_PLAYER_IMPACT) != 0u) {
        requested = 380u;
        duration = 9u;
    }
    if ((cues & RW_CUE_WARDEN_IMPACT) != 0u && requested < 260u) {
        requested = 260u;
        duration = 7u;
    }
    if ((cues & RW_CUE_PERFECT_PARRY) != 0u && requested < 300u) {
        requested = 300u;
        duration = 8u;
    }
    if ((cues & RW_CUE_PERFECT_SHIFT) != 0u && requested < 240u) {
        requested = 240u;
        duration = 7u;
    }
    if ((cues & RW_CUE_COUNTER) != 0u && requested < 520u) {
        requested = 520u;
        duration = 10u;
    }
    if ((cues & RW_CUE_RAGE_AWAKENED) != 0u && requested < 500u) {
        requested = 500u;
        duration = 10u;
    }
    if ((cues & RW_CUE_PHASE_TRANSITION) != 0u && requested < 650u) {
        requested = 650u;
        duration = 12u;
    }
    if ((cues & (RW_CUE_WARDEN_DEFEATED | RW_CUE_PLAYER_DEFEATED)) != 0u &&
        requested < 720u) {
        requested = 720u;
        duration = 16u;
    }

    if (options->reduced_motion != 0u) {
        requested = 0u;
        duration = 0u;
    }
    if (requested > options->max_camera_shake_permille)
        requested = options->max_camera_shake_permille;
    frame->camera_shake_permille = requested;
    frame->camera_shake_ticks = requested == 0u ? 0u : duration;
}

void rw_presentation_options_default(RwPresentationOptions *options)
{
    if (options == NULL) return;
    options->max_camera_shake_permille = 700u;
    options->reduced_motion = 0u;
    options->high_contrast = 0u;
}

RwPresentationStatus rw_presentation_validate(const RwPresentationFrame *frame)
{
    if (frame == NULL) return RW_PRESENTATION_INVALID_ARGUMENT;
    if (frame->phase < RW_PHASE_EXAMINATION ||
        frame->phase > RW_PHASE_LAST_WARDEN ||
        frame->boss_mode > RW_BOSS_DEFEATED ||
        frame->telegraph_glyph > RW_VISUAL_GLYPH_BAIT_SEAL ||
        frame->player_health_permille > RW_PERMILLE_ONE ||
        frame->boss_health_permille > RW_PERMILLE_ONE ||
        frame->counter_window_progress_permille > RW_PERMILLE_ONE ||
        frame->tell_intensity_permille > RW_PERMILLE_ONE ||
        frame->weapon_glow_permille > RW_PERMILLE_ONE ||
        frame->arena_rift_intensity_permille > RW_PERMILLE_ONE ||
        frame->camera_shake_permille > RW_PERMILLE_ONE ||
        frame->reduced_motion > 1u || frame->high_contrast > 1u) {
        return RW_PRESENTATION_INVALID_ARGUMENT;
    }
    return RW_PRESENTATION_OK;
}

RwPresentationStatus rw_presentation_build(
    const RwState *state,
    const RwConfig *config,
    const RwPresentationOptions *options,
    RwPresentationFrame *out_frame)
{
    RwPresentationOptions defaults;
    const RwPresentationOptions *selected_options = options;
    RwPresentationFrame frame;

    if (state == NULL || config == NULL || out_frame == NULL)
        return RW_PRESENTATION_INVALID_ARGUMENT;
    if (rw_config_validate(config) != RW_OK)
        return RW_PRESENTATION_INVALID_CONFIG;
    if (rw_validate_state(state) != RW_OK)
        return RW_PRESENTATION_INVALID_STATE;

    if (selected_options == NULL) {
        rw_presentation_options_default(&defaults);
        selected_options = &defaults;
    }
    if (selected_options->max_camera_shake_permille > RW_PERMILLE_ONE ||
        selected_options->reduced_motion > 1u ||
        selected_options->high_contrast > 1u) {
        return RW_PRESENTATION_INVALID_ARGUMENT;
    }

    memset(&frame, 0, sizeof(frame));
    frame.tick = state->tick;
    frame.source_event_mask = state->event_mask;
    frame.cue_mask = cues_from_events(state->event_mask);
    frame.player_health_permille =
        ratio_permille(state->player_health, state->player_max_health);
    frame.boss_health_permille =
        ratio_permille(state->boss_health, state->boss_max_health);
    frame.telegraph_remaining_ticks = state->telegraph_remaining;
    frame.active_remaining_ticks = state->active_remaining;
    frame.recovery_remaining_ticks = state->recovery_remaining;
    frame.counter_elapsed_ticks = (uint16_t)(
        state->counter_elapsed_ticks > UINT16_MAX ? UINT16_MAX :
        state->counter_elapsed_ticks);
    frame.combo_count = state->player_combo_count;
    frame.combo_multiplier_permille = state->player_combo_multiplier_permille;
    frame.phase = state->phase;
    frame.boss_mode = state->boss_mode;
    frame.boss_attack = state->boss_attack;
    frame.attack_shape = state->boss_attack_shape;
    frame.sequence_step = (uint8_t)(
        state->sequence_step > UINT8_MAX ? UINT8_MAX : state->sequence_step);
    frame.sequence_length = (uint8_t)(
        state->sequence_length > UINT8_MAX ? UINT8_MAX : state->sequence_length);
    frame.counter_available = state->counter_available;
    frame.rage_active = state->rage_active;
    frame.echo_afterimage = state->echo_afterimage;
    frame.empty_guard_active = state->empty_guard_active;
    frame.reduced_motion = selected_options->reduced_motion;
    frame.high_contrast = selected_options->high_contrast;

    apply_phase_palette(&frame);
    apply_threat_state(&frame, state, config);
    apply_camera_cue(&frame, selected_options);

    if (frame.high_contrast != 0u) {
        frame.telegraph_argb = UINT32_C(0xffffffff);
        frame.impact_argb = UINT32_C(0xffffffff);
    }

    if (rw_presentation_validate(&frame) != RW_PRESENTATION_OK)
        return RW_PRESENTATION_INVALID_STATE;
    *out_frame = frame;
    return RW_PRESENTATION_OK;
}
