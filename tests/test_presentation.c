#include "rift_warden/presentation.h"
#include <assert.h>
#include <stdio.h>

static void test_default_frost_court(void)
{
    RwState state;
    RwPresentationFrame frame;
    RwConfig config = rw_default_config();
    assert(rw_init(&state, &config) == RW_OK);
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.mood == RW_MOOD_FROST_COURT);
    assert(frame.cue == RW_CUE_NONE);
    assert(frame.frost_density_permille == 760u);
    assert(frame.ash_density_permille < frame.frost_density_permille);
    assert(frame.eclipse_active == 0u);
}

static void test_phase_escalation(void)
{
    RwState state;
    RwPresentationFrame frame;
    RwConfig config = rw_default_config();
    assert(rw_init(&state, &config) == RW_OK);
    state.phase = RW_PHASE_FRACTURE;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.mood == RW_MOOD_FRACTURED_ABYSS);
    assert(frame.rift_emission_permille > 600u);
    state.phase = RW_PHASE_LAST_WARDEN;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.mood == RW_MOOD_LAST_ECLIPSE);
    assert(frame.eclipse_active == 1u);
    assert(frame.ash_density_permille > frame.frost_density_permille);
}

static void test_confirmed_event_cues(void)
{
    RwState state;
    RwPresentationFrame frame;
    RwConfig config = rw_default_config();
    assert(rw_init(&state, &config) == RW_OK);

    state.event_mask = RW_EVENT_PERFECT_PARRY;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.cue == RW_CUE_VERDICT_SHATTER);

    state.event_mask = RW_EVENT_PERFECT_SHIFT;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.cue == RW_CUE_RIFT_SLIP);

    state.event_mask = RW_EVENT_PLAYER_HIT;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.cue == RW_CUE_WAX_BRAND);

    state.event_mask = RW_EVENT_BOSS_HIT;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.cue == RW_CUE_WAX_SEAL_BREAK);
}

static void test_terminal_priority_and_rage(void)
{
    RwState state;
    RwPresentationFrame frame;
    RwConfig config = rw_default_config();
    assert(rw_init(&state, &config) == RW_OK);

    state.event_mask = RW_EVENT_BOSS_DEFEATED | RW_EVENT_BOSS_HIT;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.cue == RW_CUE_JUDGMENT_RELEASE);

    state.event_mask = RW_EVENT_PLAYER_DEFEATED | RW_EVENT_BOSS_DEFEATED;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.cue == RW_CUE_SENTENCE_CLOSED);

    state.event_mask = RW_EVENT_RAGE_STARTED;
    state.rage_active = 1u;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(frame.cue == RW_CUE_RAGE_SURGE);
    assert(frame.motion_streak_permille > 0u);
}

static void test_purity_and_invalid_arguments(void)
{
    RwState state;
    RwState before;
    RwPresentationFrame frame;
    RwConfig config = rw_default_config();
    assert(rw_presentation_resolve(NULL, &frame) == RW_INVALID_ARGUMENT);
    assert(rw_presentation_resolve(&state, NULL) == RW_INVALID_ARGUMENT);
    assert(rw_init(&state, &config) == RW_OK);
    before = state;
    assert(rw_presentation_resolve(&state, &frame) == RW_OK);
    assert(rw_state_hash(&state) == rw_state_hash(&before));
    state.player_root_q16[2] = RW_Q16_ONE;
    assert(rw_presentation_resolve(&state, &frame) == RW_ILLEGAL_STATE);
}

static void test_shape_coded_telegraph(void)
{
    RwState state;
    RwConfig config = rw_default_config();
    RwCombatTelegraph telegraph;
    uint32_t ticks = 0u;
    uint64_t before_hash;

    assert(rw_init(&state, &config) == RW_OK);
    while (state.boss_mode != RW_BOSS_TELEGRAPH && ticks < 8u) {
        assert(rw_step(&state, &config) == RW_OK);
        ++ticks;
    }
    assert(state.boss_mode == RW_BOSS_TELEGRAPH);
    before_hash = rw_state_hash(&state);
    assert(rw_combat_telegraph_resolve(&state, &config, 0u, &telegraph) == RW_OK);
    assert(rw_state_hash(&state) == before_hash);
    assert(telegraph.active == 1u);
    assert(telegraph.attack_shape == RW_ATTACK_SHAPE_HIGH);
    assert(telegraph.glyph == RW_TELEGRAPH_GLYPH_HIGH_ARC);
    assert(telegraph.urgency_permille <= 1000u);
    assert(telegraph.color_argb != UINT32_C(0xffffffff));

    assert(rw_combat_telegraph_resolve(&state, &config, 1u, &telegraph) == RW_OK);
    assert(telegraph.high_contrast == 1u);
    assert(telegraph.color_argb == UINT32_C(0xffffffff));
    assert(rw_combat_telegraph_resolve(NULL, &config, 0u, &telegraph) ==
        RW_INVALID_ARGUMENT);
}

int main(void)
{
    test_default_frost_court();
    test_phase_escalation();
    test_confirmed_event_cues();
    test_terminal_priority_and_rage();
    test_purity_and_invalid_arguments();
    test_shape_coded_telegraph();
    puts("RIFT WARDEN presentation tests: OK");
    return 0;
}
