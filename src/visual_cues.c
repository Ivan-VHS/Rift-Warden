#include "rift_warden/visual_cues.h"

#include <string.h>

typedef struct RwVisualAttackDef {
    uint16_t base_windup_ticks;
    uint32_t telegraph_argb;
} RwVisualAttackDef;

static uint16_t milliseconds_to_ticks(uint32_t milliseconds)
{
    return (uint16_t)((milliseconds * RW_TICK_RATE_HZ + 999u) / 1000u);
}

static uint16_t scaled_ticks(uint16_t base, int16_t scale_permille)
{
    uint32_t result = ((uint32_t)base * 1000u) / (uint32_t)scale_permille;
    if (result == 0u) result = 1u;
    if (result > UINT16_MAX) result = UINT16_MAX;
    return (uint16_t)result;
}

static RwVisualAttackDef visual_attack_definition(const RwState *state)
{
    RwVisualAttackDef def = { 1u, UINT32_C(0xffffc928) };
    uint16_t windup;
    switch ((RwBossAttack)state->boss_attack) {
    case RW_ATTACK_BELL_STRIKE:
        def.base_windup_ticks = 84u;
        def.telegraph_argb = UINT32_C(0xffffc928);
        break;
    case RW_ATTACK_IRON_VERDICT:
        def.base_windup_ticks = 48u;
        def.telegraph_argb = UINT32_C(0xfff2f2ee);
        break;
    case RW_ATTACK_BROKEN_CROWN: {
        const uint32_t cursor = state->attack_cursor == 0u ? 0u : state->attack_cursor - 1u;
        const uint32_t windup_ms = 500u + (cursor % 5u) * 100u;
        def.base_windup_ticks = milliseconds_to_ticks(windup_ms);
        def.telegraph_argb = UINT32_C(0xffffc928);
        break;
    }
    case RW_ATTACK_DOUBLE_RUIN:
        def.base_windup_ticks = state->sequence_step > 0u ? 30u : 60u;
        def.telegraph_argb = UINT32_C(0xffef7840);
        break;
    case RW_ATTACK_RIFT_ECHO:
        def.base_windup_ticks = state->sequence_step > 0u ? 18u : 66u;
        def.telegraph_argb = UINT32_C(0xffe9d7a8);
        break;
    case RW_ATTACK_HOLLOW_BELL:
        def.base_windup_ticks = 75u;
        def.telegraph_argb = UINT32_C(0xffd8e8ef);
        break;
    case RW_ATTACK_KINGS_MEASURE:
        def.base_windup_ticks = 51u;
        def.telegraph_argb = UINT32_C(0xffffc928);
        break;
    case RW_ATTACK_EMPTY_GUARD:
        def.base_windup_ticks = 63u;
        def.telegraph_argb = UINT32_C(0xffe0e0da);
        break;
    case RW_ATTACK_FINAL_SILENCE:
        def.base_windup_ticks = 12u;
        def.telegraph_argb = UINT32_C(0xfffafafa);
        break;
    default:
        break;
    }

    windup = scaled_ticks(def.base_windup_ticks, state->adaptive_scale_permille);
    if (state->sequence_step > 0u && state->boss_attack == RW_ATTACK_DOUBLE_RUIN)
        windup = milliseconds_to_ticks(250u);
    else if (state->sequence_step > 0u && state->boss_attack == RW_ATTACK_RIFT_ECHO)
        windup = milliseconds_to_ticks(150u);
    if (state->phase == RW_PHASE_LAST_WARDEN)
        windup = scaled_ticks(windup, 1250);
    if (state->rage_active != 0u)
        windup = scaled_ticks(windup, 1300);
    def.base_windup_ticks = windup;
    return def;
}

static uint16_t camera_impulse_for_events(uint32_t events)
{
    if ((events & RW_EVENT_PLAYER_DEFEATED) != 0u) return 0u;
    if ((events & RW_EVENT_BOSS_DEFEATED) != 0u) return 0u;
    if ((events & RW_EVENT_PLAYER_HIT) != 0u) return 14000u;
    if ((events & RW_EVENT_COUNTER) != 0u) return 12500u;
    if ((events & (RW_EVENT_PERFECT_PARRY | RW_EVENT_PERFECT_SHIFT)) != 0u) return 8500u;
    if ((events & RW_EVENT_PHASE_CHANGED) != 0u) return 7000u;
    if ((events & RW_EVENT_BOSS_HIT) != 0u) return 5000u;
    return 0u;
}

RwVisualStatus rw_visual_frame_from_state(const RwState *state, RwVisualFrame *out_frame)
{
    RwVisualFrame frame;
    RwVisualAttackDef attack_def;

    if (state == NULL || out_frame == NULL) return RW_VISUAL_INVALID_ARGUMENT;
    if (rw_validate_state(state) != RW_OK) return RW_VISUAL_INVALID_STATE;

    memset(&frame, 0, sizeof(frame));
    frame.confirmed_events = state->event_mask;
    frame.phase = state->phase;
    frame.boss_mode = state->boss_mode;
    frame.boss_attack = state->boss_attack;
    frame.attack_shape = state->boss_attack_shape;
    frame.echo_visible = state->echo_afterimage;
    frame.rage_visible = state->rage_active;
    frame.camera_impulse_q16 = camera_impulse_for_events(state->event_mask);

    frame.arena_base_argb = UINT32_C(0xff202125);
    frame.fog_density_permille = 260u;
    frame.edge_light_permille = state->rage_active != 0u ? 520u : 300u;

    switch ((RwPhase)state->phase) {
    case RW_PHASE_EXAMINATION:
        frame.boss_material = RW_VISUAL_MATERIAL_IRON;
        frame.arena_mood = RW_VISUAL_ARENA_ORDER;
        frame.boss_base_argb = UINT32_C(0xff303238);
        frame.boss_accent_argb = UINT32_C(0xffffc928);
        frame.telegraph_argb = UINT32_C(0xffffc928);
        break;
    case RW_PHASE_FRACTURE:
        frame.boss_material = RW_VISUAL_MATERIAL_FRACTURED_IRON;
        frame.arena_mood = RW_VISUAL_ARENA_FRACTURE;
        frame.boss_base_argb = UINT32_C(0xff292326);
        frame.boss_accent_argb = UINT32_C(0xffed6b35);
        frame.telegraph_argb = UINT32_C(0xffed6b35);
        frame.fog_density_permille = 340u;
        break;
    case RW_PHASE_LAST_WARDEN:
        frame.boss_material = RW_VISUAL_MATERIAL_ASHEN_STEEL;
        frame.arena_mood = RW_VISUAL_ARENA_LAST_JUDGMENT;
        frame.boss_base_argb = UINT32_C(0xffd8dadd);
        frame.boss_accent_argb = UINT32_C(0xffffd23d);
        frame.telegraph_argb = UINT32_C(0xfff4f5f4);
        frame.fog_density_permille = 300u;
        break;
    default:
        return RW_VISUAL_INVALID_STATE;
    }

    if (state->boss_mode == RW_BOSS_TELEGRAPH) {
        attack_def = visual_attack_definition(state);
        frame.telegraph_argb = attack_def.telegraph_argb;
        if (state->telegraph_remaining >= attack_def.base_windup_ticks) {
            frame.telegraph_progress_permille = 0u;
        } else {
            const uint32_t elapsed = (uint32_t)attack_def.base_windup_ticks - state->telegraph_remaining;
            frame.telegraph_progress_permille = (uint16_t)((elapsed * 1000u) / attack_def.base_windup_ticks);
        }
        frame.spotlight = RW_VISUAL_SPOTLIGHT_TELEGRAPH;
    } else if (state->boss_mode == RW_BOSS_STAGGERED && state->counter_available != 0u) {
        frame.spotlight = RW_VISUAL_SPOTLIGHT_COUNTER;
    }

    if ((state->event_mask & RW_EVENT_BOSS_DEFEATED) != 0u) {
        frame.spotlight = RW_VISUAL_SPOTLIGHT_VICTORY;
    } else if ((state->event_mask & RW_EVENT_PLAYER_DEFEATED) != 0u) {
        frame.spotlight = RW_VISUAL_SPOTLIGHT_DEFEAT;
    }

    *out_frame = frame;
    return RW_VISUAL_OK;
}
