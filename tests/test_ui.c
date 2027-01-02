#include "rift_warden/ui.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void send(RwUiState *ui, RwUiInputCommand command)
{
    RwUiInputEvent event;
    event.command = command;
    event.code = 0u;
    assert(rw_ui_handle_input(ui, event) == RW_UI_OK);
}

static void test_title_and_mode_selection(void)
{
    RwUiState ui;
    RwUiDrawList draw;
    rw_ui_init(&ui);
    assert(ui.screen == RW_UI_SCREEN_TITLE);
    assert(rw_ui_build_draw_list(&ui, NULL, 1920u, 1080u, &draw) > 0u);
    assert(draw.overflowed == 0u);

    send(&ui, RW_UI_INPUT_DOWN);
    send(&ui, RW_UI_INPUT_CONFIRM);
    assert(ui.screen == RW_UI_SCREEN_MODE_SELECT);
    send(&ui, RW_UI_INPUT_DOWN);
    send(&ui, RW_UI_INPUT_RIGHT);
    assert(ui.difficulty == RW_UI_DIFFICULTY_CRUEL);
    send(&ui, RW_UI_INPUT_UP);
    send(&ui, RW_UI_INPUT_RIGHT);
    assert(ui.mode == RW_UI_MODE_TRAINING);
    send(&ui, RW_UI_INPUT_DOWN);
    send(&ui, RW_UI_INPUT_DOWN);
    send(&ui, RW_UI_INPUT_CONFIRM);
    assert(ui.screen == RW_UI_SCREEN_GAMEPLAY);
    assert(rw_ui_take_action(&ui) == RW_UI_ACTION_START_TRAINING);
    assert(rw_ui_take_action(&ui) == RW_UI_ACTION_NONE);
}

static void test_difficulty_config(void)
{
    RwUiState ui;
    RwConfig config;
    rw_ui_init(&ui);
    config = rw_default_config();
    ui.difficulty = RW_UI_DIFFICULTY_OATH;
    rw_ui_apply_difficulty(&ui, &config);
    assert(config.perfect_parry_ticks == 20u);
    assert(config.normal_parry_ticks == 34u);
    assert(rw_config_validate(&config) == RW_OK);
    ui.difficulty = RW_UI_DIFFICULTY_CRUEL;
    rw_ui_apply_difficulty(&ui, &config);
    assert(config.perfect_parry_ticks == 14u);
    assert(config.normal_parry_ticks == 23u);
    assert(rw_config_validate(&config) == RW_OK);
    ui.difficulty = RW_UI_DIFFICULTY_STANDARD;
    rw_ui_apply_difficulty(&ui, &config);
    assert(config.perfect_parry_ticks == rw_default_config().perfect_parry_ticks);
    assert(rw_config_validate(&config) == RW_OK);
}

static void test_settings_and_persistence(void)
{
    RwUiState ui;
    RwUiSettings loaded;
    char json[2048];
    size_t written = 0u;
    RwUiInputEvent bind_event;
    rw_ui_init(&ui);
    send(&ui, RW_UI_INPUT_DOWN);
    send(&ui, RW_UI_INPUT_DOWN);
    send(&ui, RW_UI_INPUT_CONFIRM);
    assert(ui.screen == RW_UI_SCREEN_SETTINGS);
    send(&ui, RW_UI_INPUT_RIGHT);
    assert(ui.settings_tab == RW_UI_TAB_AUDIO);
    send(&ui, RW_UI_INPUT_RIGHT);
    send(&ui, RW_UI_INPUT_DOWN);
    send(&ui, RW_UI_INPUT_RIGHT);
    assert(ui.settings.music_volume == 77u);
    assert(ui.settings_dirty == 1u);

    ui.settings_tab = RW_UI_TAB_VIDEO;
    ui.focus = 4u;
    send(&ui, RW_UI_INPUT_RIGHT);
    assert(ui.settings.vsync == 0u);
    ui.settings_tab = RW_UI_TAB_ACCESSIBILITY;
    ui.focus = 5u;
    send(&ui, RW_UI_INPUT_RIGHT);
    assert(ui.settings.reduced_motion == 1u);

    ui.settings_tab = RW_UI_TAB_GAMEPLAY;
    ui.focus = 6u;
    send(&ui, RW_UI_INPUT_RIGHT);
    assert(ui.settings.camera_sensitivity == 105u);
    ui.settings_tab = RW_UI_TAB_CONTROLS;
    ui.focus = 9u;
    send(&ui, RW_UI_INPUT_RIGHT);
    assert(ui.settings.parry_toggle == 1u);
    ui.focus = 1u;
    send(&ui, RW_UI_INPUT_CONFIRM);
    assert(ui.awaiting_binding == 1u);
    bind_event.command = RW_UI_INPUT_BIND_CODE;
    bind_event.code = UINT32_C(0x00000052);
    assert(rw_ui_handle_input(&ui, bind_event) == RW_UI_OK);
    assert(ui.awaiting_binding == 0u);
    assert(ui.settings.bindings[0] == UINT32_C(0x52));

    assert(rw_ui_settings_validate(&ui.settings) == RW_UI_OK);
    assert(rw_ui_settings_to_json(&ui.settings, json, sizeof(json), &written) == RW_UI_OK);
    assert(written > 0u);
    rw_ui_settings_default(&loaded);
    assert(rw_ui_settings_from_json(&loaded, json) == RW_UI_OK);
    assert(loaded.music_volume == ui.settings.music_volume);
    assert(loaded.difficulty == ui.settings.difficulty);
    assert(loaded.bindings[0] == ui.settings.bindings[0]);
    assert(rw_ui_settings_from_json(&loaded, "{}") == RW_UI_INVALID_ARGUMENT);
    assert(rw_ui_settings_to_json(&ui.settings, json, 8u, &written) == RW_UI_BUFFER_TOO_SMALL);
    strcpy(json, "{\"schema\":\"rift-warden.ui-settings.v1\",\"difficulty\":9}");
    assert(rw_ui_settings_from_json(&loaded, json) == RW_UI_INVALID_SETTINGS);
}

static void test_pause_results_and_hud(void)
{
    RwUiState ui;
    RwState duel;
    RwConfig config = rw_default_config();
    RwUiDrawList draw;
    rw_ui_init(&ui);
    assert(rw_init(&duel, &config) == RW_OK);
    rw_ui_enter_gameplay(&ui);
    assert(rw_ui_build_draw_list(&ui, &duel, 1280u, 720u, &draw) > 0u);
    assert(draw.count < RW_UI_DRAW_CAPACITY);
    assert(draw.commands[0].width < 1.0f); /* HUD does not paint over the arena. */
    rw_ui_open_pause(&ui);
    assert(ui.screen == RW_UI_SCREEN_PAUSE);
    send(&ui, RW_UI_INPUT_CONFIRM);
    assert(ui.screen == RW_UI_SCREEN_GAMEPLAY);
    assert(rw_ui_take_action(&ui) == RW_UI_ACTION_RESUME);
    rw_ui_set_result(&ui, 1);
    assert(ui.screen == RW_UI_SCREEN_RESULTS);
    assert(rw_ui_build_draw_list(&ui, &duel, 1280u, 720u, &draw) > 0u);
    send(&ui, RW_UI_INPUT_DOWN);
    send(&ui, RW_UI_INPUT_CONFIRM);
    assert(ui.screen == RW_UI_SCREEN_TITLE);
    assert(rw_ui_take_action(&ui) == RW_UI_ACTION_RETURN_TO_TITLE);
}

int main(void)
{
    test_title_and_mode_selection();
    test_difficulty_config();
    test_settings_and_persistence();
    test_pause_results_and_hud();
    puts("Rift Warden UI tests passed");
    return 0;
}
