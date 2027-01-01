#include "rift_warden/fixed_duel.h"
#include "rift_warden/visual_cues.h"

#include <assert.h>
#include <stdio.h>

static void test_default_palette_and_spotlight(void)
{
    RwState state;
    RwConfig config = rw_default_config();
    RwVisualFrame frame;

    assert(rw_init(&state, &config) == RW_OK);
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_OK);
    assert(frame.phase == RW_PHASE_EXAMINATION);
    assert(frame.boss_material == RW_VISUAL_MATERIAL_IRON);
    assert(frame.arena_mood == RW_VISUAL_ARENA_ORDER);
    assert(frame.boss_accent_argb == UINT32_C(0xffffc928));
    assert(frame.spotlight == RW_VISUAL_SPOTLIGHT_NEUTRAL);
}

static void test_telegraph_progress_is_presentation_only(void)
{
    RwState state;
    RwConfig config = rw_default_config();
    RwVisualFrame frame;
    uint64_t before_hash;

    assert(rw_init(&state, &config) == RW_OK);
    assert(rw_step(&state, &config) == RW_OK);
    assert(state.boss_mode == RW_BOSS_TELEGRAPH);
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_OK);
    assert(frame.spotlight == RW_VISUAL_SPOTLIGHT_TELEGRAPH);
    assert(frame.telegraph_progress_permille < 1000u);
    assert(frame.telegraph_argb == UINT32_C(0xffffc928));

    before_hash = rw_state_hash(&state);
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_OK);
    assert(rw_state_hash(&state) == before_hash);
}

static void test_phase_materials_and_event_impulses(void)
{
    RwState state;
    RwConfig config = rw_default_config();
    RwVisualFrame frame;

    assert(rw_init(&state, &config) == RW_OK);
    state.phase = RW_PHASE_FRACTURE;
    state.event_mask = RW_EVENT_PHASE_CHANGED;
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_OK);
    assert(frame.boss_material == RW_VISUAL_MATERIAL_FRACTURED_IRON);
    assert(frame.boss_accent_argb == UINT32_C(0xffed6b35));
    assert(frame.camera_impulse_q16 == 7000u);

    state.phase = RW_PHASE_LAST_WARDEN;
    state.event_mask = RW_EVENT_COUNTER;
    state.rage_active = 1u;
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_OK);
    assert(frame.boss_material == RW_VISUAL_MATERIAL_ASHEN_STEEL);
    assert(frame.rage_visible == 1u);
    assert(frame.edge_light_permille == 520u);
    assert(frame.camera_impulse_q16 == 12500u);
}

static void test_defeat_overrides_other_spotlights(void)
{
    RwState state;
    RwConfig config = rw_default_config();
    RwVisualFrame frame;

    assert(rw_init(&state, &config) == RW_OK);
    state.event_mask = RW_EVENT_PLAYER_HIT | RW_EVENT_PLAYER_DEFEATED;
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_OK);
    assert(frame.spotlight == RW_VISUAL_SPOTLIGHT_DEFEAT);
    assert(frame.camera_impulse_q16 == 0u);
}

static void test_scaled_windups_start_at_zero_progress(void)
{
    RwState state;
    RwConfig config = rw_default_config();
    RwVisualFrame frame;

    assert(rw_init(&state, &config) == RW_OK);
    state.phase = RW_PHASE_LAST_WARDEN;
    state.boss_mode = RW_BOSS_TELEGRAPH;
    state.boss_attack = RW_ATTACK_FINAL_SILENCE;
    state.boss_attack_shape = RW_ATTACK_SHAPE_UNBLOCKABLE;
    state.telegraph_remaining = 9u;
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_OK);
    assert(frame.telegraph_progress_permille == 0u);

    state.phase = RW_PHASE_EXAMINATION;
    state.boss_attack = RW_ATTACK_BELL_STRIKE;
    state.telegraph_remaining = 64u;
    state.rage_active = 1u;
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_OK);
    assert(frame.telegraph_progress_permille == 0u);
}

static void test_invalid_inputs(void)
{
    RwState state;
    RwConfig config = rw_default_config();
    RwVisualFrame frame;

    assert(rw_init(&state, &config) == RW_OK);
    assert(rw_visual_frame_from_state(NULL, &frame) == RW_VISUAL_INVALID_ARGUMENT);
    assert(rw_visual_frame_from_state(&state, NULL) == RW_VISUAL_INVALID_ARGUMENT);
    state.player_root_q16[2] = RW_Q16_ONE;
    assert(rw_visual_frame_from_state(&state, &frame) == RW_VISUAL_INVALID_STATE);
}

int main(void)
{
    test_default_palette_and_spotlight();
    test_telegraph_progress_is_presentation_only();
    test_phase_materials_and_event_impulses();
    test_defeat_overrides_other_spotlights();
    test_scaled_windups_start_at_zero_progress();
    test_invalid_inputs();
    puts("RIFT WARDEN visual cue tests: OK");
    return 0;
}
