#include "rift_warden/presentation.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_initial_snapshot(void)
{
    RwConfig config = rw_default_config();
    RwState state;
    RwPresentationFrame frame;
    const uint64_t before;

    assert(rw_init(&state, &config) == RW_OK);
    before = rw_state_hash(&state);
    assert(rw_presentation_build(&state, &config, NULL, &frame) == RW_PRESENTATION_OK);
    assert(frame.tick == state.tick);
    assert(frame.phase == RW_PHASE_EXAMINATION);
    assert(frame.player_health_permille == 1000u);
    assert(frame.boss_health_permille == 1000u);
    assert(frame.telegraph_glyph == RW_VISUAL_GLYPH_NONE);
    assert(frame.camera_shake_permille == 0u);
    assert(rw_state_hash(&state) == before);
}

static void test_attack_telegraph_mapping(void)
{
    RwConfig config = rw_default_config();
    RwState state;
    RwPresentationFrame frame;

    assert(rw_init(&state, &config) == RW_OK);
    assert(rw_step(&state, &config) == RW_OK);
    assert(state.boss_mode == RW_BOSS_TELEGRAPH);
    assert(state.boss_attack_shape == RW_ATTACK_SHAPE_HIGH);
    assert(rw_presentation_build(&state, &config, NULL, &frame) == RW_PRESENTATION_OK);
    assert((frame.cue_mask & RW_CUE_ATTACK_TELEGRAPH) != 0u);
    assert(frame.telegraph_glyph == RW_VISUAL_GLYPH_HIGH_ARC);
    assert(frame.tell_intensity_permille == 420u);
}

static void test_impact_cues_and_reduced_motion(void)
{
    RwConfig config = rw_default_config();
    RwPresentationOptions options;
    RwState state;
    RwPresentationFrame frame;
    uint32_t guard = 0u;

    assert(rw_init(&state, &config) == RW_OK);
    while (state.player_health == state.player_max_health && guard < 300u) {
        assert(rw_step(&state, &config) == RW_OK);
        ++guard;
    }
    assert(guard < 300u);
    assert((state.event_mask & RW_EVENT_PLAYER_HIT) != 0u);
    assert(rw_presentation_build(&state, &config, NULL, &frame) == RW_PRESENTATION_OK);
    assert((frame.cue_mask & RW_CUE_PLAYER_IMPACT) != 0u);
    assert(frame.camera_shake_permille > 0u);
    assert(frame.camera_shake_ticks > 0u);

    rw_presentation_options_default(&options);
    options.reduced_motion = 1u;
    assert(rw_presentation_build(&state, &config, &options, &frame) == RW_PRESENTATION_OK);
    assert(frame.reduced_motion == 1u);
    assert(frame.camera_shake_permille == 0u);
    assert(frame.camera_shake_ticks == 0u);
}

static void test_validation(void)
{
    RwConfig config = rw_default_config();
    RwPresentationOptions options;
    RwPresentationFrame frame;
    RwState state;

    assert(rw_init(&state, &config) == RW_OK);
    rw_presentation_options_default(&options);
    options.max_camera_shake_permille = 1001u;
    memset(&frame, 0xa5, sizeof(frame));
    assert(rw_presentation_build(&state, &config, &options, &frame) ==
        RW_PRESENTATION_INVALID_ARGUMENT);

    config.tick_rate_hz = 60u;
    assert(rw_presentation_build(&state, &config, NULL, &frame) ==
        RW_PRESENTATION_INVALID_CONFIG);
    assert(rw_presentation_validate(NULL) == RW_PRESENTATION_INVALID_ARGUMENT);
}

int main(void)
{
    test_initial_snapshot();
    test_attack_telegraph_mapping();
    test_impact_cues_and_reduced_motion();
    test_validation();
    puts("RIFT WARDEN presentation tests: OK");
    return 0;
}
