#ifndef RIFT_WARDEN_UI_H
#define RIFT_WARDEN_UI_H

#include "rift_warden/fixed_duel.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RW_UI_DRAW_CAPACITY 256u
#define RW_UI_TEXT_CAPACITY 96u
#define RW_UI_BINDING_COUNT 8u
#define RW_UI_SETTINGS_SCHEMA "rift-warden.ui-settings.v1"

typedef enum RwUiStatus {
    RW_UI_OK = 0,
    RW_UI_INVALID_ARGUMENT,
    RW_UI_BUFFER_TOO_SMALL,
    RW_UI_INVALID_SETTINGS
} RwUiStatus;

typedef enum RwUiScreen {
    RW_UI_SCREEN_TITLE = 0,
    RW_UI_SCREEN_MODE_SELECT,
    RW_UI_SCREEN_SETTINGS,
    RW_UI_SCREEN_GAMEPLAY,
    RW_UI_SCREEN_PAUSE,
    RW_UI_SCREEN_RESULTS
} RwUiScreen;

typedef enum RwUiMode {
    RW_UI_MODE_STORY_DUEL = 0,
    RW_UI_MODE_TRAINING = 1
} RwUiMode;

typedef enum RwUiDifficulty {
    RW_UI_DIFFICULTY_OATH = 0,
    RW_UI_DIFFICULTY_STANDARD = 1,
    RW_UI_DIFFICULTY_CRUEL = 2
} RwUiDifficulty;

typedef enum RwUiTab {
    RW_UI_TAB_GAMEPLAY = 0,
    RW_UI_TAB_AUDIO,
    RW_UI_TAB_VIDEO,
    RW_UI_TAB_CONTROLS,
    RW_UI_TAB_ACCESSIBILITY,
    RW_UI_TAB_COUNT
} RwUiTab;

typedef enum RwUiAction {
    RW_UI_ACTION_NONE = 0,
    RW_UI_ACTION_START_STORY_DUEL,
    RW_UI_ACTION_START_TRAINING,
    RW_UI_ACTION_RESUME,
    RW_UI_ACTION_RESTART,
    RW_UI_ACTION_RETURN_TO_TITLE,
    RW_UI_ACTION_QUIT
} RwUiAction;

typedef enum RwUiInputCommand {
    RW_UI_INPUT_UP = 0,
    RW_UI_INPUT_DOWN,
    RW_UI_INPUT_LEFT,
    RW_UI_INPUT_RIGHT,
    RW_UI_INPUT_CONFIRM,
    RW_UI_INPUT_BACK,
    RW_UI_INPUT_PAUSE,
    RW_UI_INPUT_BIND_CODE
} RwUiInputCommand;

typedef struct RwUiInputEvent {
    RwUiInputCommand command;
    uint32_t code;
} RwUiInputEvent;

typedef enum RwUiDisplayMode {
    RW_UI_DISPLAY_WINDOWED = 0,
    RW_UI_DISPLAY_BORDERLESS,
    RW_UI_DISPLAY_FULLSCREEN
} RwUiDisplayMode;

typedef enum RwUiQuality {
    RW_UI_QUALITY_LOW = 0,
    RW_UI_QUALITY_MEDIUM,
    RW_UI_QUALITY_HIGH,
    RW_UI_QUALITY_ULTRA
} RwUiQuality;

typedef enum RwUiResolution {
    RW_UI_RESOLUTION_1080P = 0,
    RW_UI_RESOLUTION_1440P,
    RW_UI_RESOLUTION_4K,
    RW_UI_RESOLUTION_NATIVE
} RwUiResolution;

typedef struct RwUiSettings {
    uint8_t master_volume;
    uint8_t music_volume;
    uint8_t effects_volume;
    uint8_t ui_volume;
    uint16_t camera_sensitivity;
    uint16_t fps_limit;
    uint8_t resolution;
    uint8_t display_mode;
    uint8_t quality;
    uint8_t vsync;
    uint8_t screen_shake;
    uint8_t damage_numbers;
    uint8_t combat_hints;
    uint8_t subtitles;
    uint8_t reduced_motion;
    uint8_t high_contrast;
    uint8_t colorblind_mode;
    uint8_t invert_camera_y;
    uint8_t parry_toggle;
    uint8_t text_scale;
    uint8_t difficulty;
    uint32_t bindings[RW_UI_BINDING_COUNT];
} RwUiSettings;

typedef enum RwUiDrawKind {
    RW_UI_DRAW_RECT = 0,
    RW_UI_DRAW_FRAME,
    RW_UI_DRAW_LINE,
    RW_UI_DRAW_TEXT,
    RW_UI_DRAW_BAR,
    RW_UI_DRAW_CIRCLE
} RwUiDrawKind;

typedef enum RwUiTextAlign {
    RW_UI_ALIGN_LEFT = 0,
    RW_UI_ALIGN_CENTER,
    RW_UI_ALIGN_RIGHT
} RwUiTextAlign;

typedef struct RwUiDrawCommand {
    RwUiDrawKind kind;
    float x;
    float y;
    float width;
    float height;
    float value;
    float thickness;
    uint32_t color_rgba;
    uint16_t font_px;
    uint8_t layer;
    uint8_t align;
    char text[RW_UI_TEXT_CAPACITY];
} RwUiDrawCommand;

typedef struct RwUiDrawList {
    RwUiDrawCommand commands[RW_UI_DRAW_CAPACITY];
    size_t count;
    uint8_t overflowed;
} RwUiDrawList;

typedef struct RwUiState {
    RwUiSettings settings;
    RwUiScreen screen;
    RwUiScreen settings_return_screen;
    RwUiMode mode;
    RwUiDifficulty difficulty;
    RwUiTab settings_tab;
    RwUiAction pending_action;
    uint8_t focus;
    uint8_t result_victory;
    uint8_t awaiting_binding;
    uint8_t settings_dirty;
} RwUiState;

/* Platform-neutral binding codes. Hosts may replace these with native scancodes. */
enum {
    RW_UI_CODE_MOUSE_LEFT = UINT32_C(0x1001),
    RW_UI_CODE_MOUSE_RIGHT = UINT32_C(0x1002),
    RW_UI_CODE_MOUSE_MIDDLE = UINT32_C(0x1003),
    RW_UI_CODE_KEY_SHIFT = UINT32_C(0x1010),
    RW_UI_CODE_KEY_Q = UINT32_C(0x0051),
    RW_UI_CODE_KEY_E = UINT32_C(0x0045),
    RW_UI_CODE_KEY_W = UINT32_C(0x0057),
    RW_UI_CODE_KEY_A = UINT32_C(0x0041),
    RW_UI_CODE_KEY_S = UINT32_C(0x0053),
    RW_UI_CODE_KEY_D = UINT32_C(0x0044),
    RW_UI_CODE_KEY_F = UINT32_C(0x0046)
};

void rw_ui_settings_default(RwUiSettings *settings);
RwUiStatus rw_ui_settings_validate(const RwUiSettings *settings);
RwUiStatus rw_ui_settings_to_json(const RwUiSettings *settings,
                                  char *buffer, size_t capacity,
                                  size_t *written);
RwUiStatus rw_ui_settings_from_json(RwUiSettings *settings, const char *json);

void rw_ui_init(RwUiState *ui);
RwUiStatus rw_ui_handle_input(RwUiState *ui, RwUiInputEvent event);
void rw_ui_enter_gameplay(RwUiState *ui);
void rw_ui_open_pause(RwUiState *ui);
void rw_ui_set_result(RwUiState *ui, int victory);
RwUiAction rw_ui_take_action(RwUiState *ui);
void rw_ui_apply_difficulty(const RwUiState *ui, RwConfig *config);
size_t rw_ui_build_draw_list(const RwUiState *ui, const RwState *duel,
                             uint16_t viewport_width, uint16_t viewport_height,
                             RwUiDrawList *draw_list);

#ifdef __cplusplus
}
#endif
#endif
