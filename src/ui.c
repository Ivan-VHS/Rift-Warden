#include "rift_warden/ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define C_BG UINT32_C(0x101116FF)
#define C_PANEL UINT32_C(0x1B1B20F2)
#define C_FOCUS UINT32_C(0x443921F2)
#define C_GOLD UINT32_C(0xD6B66CFF)
#define C_GOLD_HI UINT32_C(0xF0D89AFF)
#define C_TEXT UINT32_C(0xF0E9D8FF)
#define C_MUTED UINT32_C(0xA49D91FF)
#define C_RED UINT32_C(0xA8484DFF)
#define C_BLUE UINT32_C(0x6EA9B8FF)

static const char *const tabs[RW_UI_TAB_COUNT] = {
    "GAMEPLAY", "AUDIO", "VIDEO", "CONTROLS", "ACCESSIBILITY"
};
static const char *const difficulties[] = {"OATH", "STANDARD", "CRUEL"};
static const char *const resolutions[] = {"1920 x 1080", "2560 x 1440", "3840 x 2160", "NATIVE"};
static const char *const display_modes[] = {"WINDOWED", "BORDERLESS", "FULLSCREEN"};
static const char *const qualities[] = {"LOW", "MEDIUM", "HIGH", "ULTRA"};
static const char *const vision_modes[] = {"OFF", "DEUTERANOPIA", "PROTANOPIA", "TRITANOPIA"};

static void dirty(RwUiState *ui) { ui->settings_dirty = 1u; }
static uint8_t bool_flip(uint8_t value) { return (uint8_t)(value == 0u); }
static uint8_t clamp_percent(int v)
{
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    return (uint8_t)v;
}
static const char *difficulty_label(RwUiDifficulty d)
{
    return difficulties[(unsigned)d < 3u ? (unsigned)d : 1u];
}
static void cycle_difficulty(RwUiState *ui, int step)
{
    ui->difficulty = (RwUiDifficulty)(((int)ui->difficulty + step + 3) % 3);
    ui->settings.difficulty = (uint8_t)ui->difficulty;
    dirty(ui);
}

void rw_ui_settings_default(RwUiSettings *s)
{
    if (s == NULL) return;
    memset(s, 0, sizeof(*s));
    s->master_volume = 85u; s->music_volume = 72u;
    s->effects_volume = 90u; s->ui_volume = 70u;
    s->camera_sensitivity = 100u; s->fps_limit = 120u;
    s->resolution = RW_UI_RESOLUTION_NATIVE;
    s->display_mode = RW_UI_DISPLAY_BORDERLESS;
    s->quality = RW_UI_QUALITY_HIGH; s->vsync = 1u;
    s->screen_shake = 1u; s->damage_numbers = 1u;
    s->combat_hints = 1u; s->subtitles = 1u;
    s->text_scale = 100u; s->difficulty = RW_UI_DIFFICULTY_STANDARD;
    s->bindings[0] = RW_UI_CODE_MOUSE_LEFT;
    s->bindings[1] = RW_UI_CODE_MOUSE_RIGHT;
    s->bindings[2] = RW_UI_CODE_KEY_SHIFT;
    s->bindings[3] = RW_UI_CODE_KEY_A;
    s->bindings[4] = RW_UI_CODE_KEY_D;
    s->bindings[5] = RW_UI_CODE_KEY_W;
    s->bindings[6] = RW_UI_CODE_KEY_S;
    s->bindings[7] = RW_UI_CODE_KEY_Q;
}

RwUiStatus rw_ui_settings_validate(const RwUiSettings *s)
{
    size_t i;
    if (s == NULL || s->master_volume > 100u || s->music_volume > 100u ||
        s->effects_volume > 100u || s->ui_volume > 100u ||
        s->camera_sensitivity < 10u || s->camera_sensitivity > 200u ||
        !(s->fps_limit == 0u || s->fps_limit == 30u || s->fps_limit == 60u ||
          s->fps_limit == 120u || s->fps_limit == 144u || s->fps_limit == 240u) ||
        s->resolution > RW_UI_RESOLUTION_NATIVE || s->display_mode > RW_UI_DISPLAY_FULLSCREEN ||
        s->quality > RW_UI_QUALITY_ULTRA || s->vsync > 1u || s->screen_shake > 1u ||
        s->damage_numbers > 1u || s->combat_hints > 1u || s->subtitles > 1u ||
        s->reduced_motion > 1u || s->high_contrast > 1u || s->colorblind_mode > 3u ||
        s->invert_camera_y > 1u || s->parry_toggle > 1u || s->text_scale < 80u ||
        s->text_scale > 150u || s->difficulty > RW_UI_DIFFICULTY_CRUEL)
        return RW_UI_INVALID_SETTINGS;
    for (i = 0u; i < RW_UI_BINDING_COUNT; ++i)
        if (s->bindings[i] == 0u) return RW_UI_INVALID_SETTINGS;
    return RW_UI_OK;
}

RwUiStatus rw_ui_settings_to_json(const RwUiSettings *s, char *buffer,
                                  size_t capacity, size_t *written)
{
    int n;
    if (buffer == NULL || capacity == 0u || rw_ui_settings_validate(s) != RW_UI_OK)
        return RW_UI_INVALID_ARGUMENT;
    n = snprintf(buffer, capacity,
        "{\n  \"schema\": \"%s\",\n  \"master_volume\": %u,\n  \"music_volume\": %u,\n"
        "  \"effects_volume\": %u,\n  \"ui_volume\": %u,\n  \"camera_sensitivity\": %u,\n"
        "  \"fps_limit\": %u,\n  \"resolution\": %u,\n  \"display_mode\": %u,\n"
        "  \"quality\": %u,\n  \"vsync\": %u,\n  \"screen_shake\": %u,\n"
        "  \"damage_numbers\": %u,\n  \"combat_hints\": %u,\n  \"subtitles\": %u,\n"
        "  \"reduced_motion\": %u,\n  \"high_contrast\": %u,\n  \"colorblind_mode\": %u,\n"
        "  \"invert_camera_y\": %u,\n  \"parry_toggle\": %u,\n  \"text_scale\": %u,\n"
        "  \"difficulty\": %u,\n  \"bindings\": [%u, %u, %u, %u, %u, %u, %u, %u]\n}\n",
        RW_UI_SETTINGS_SCHEMA, (unsigned)s->master_volume, (unsigned)s->music_volume,
        (unsigned)s->effects_volume, (unsigned)s->ui_volume, (unsigned)s->camera_sensitivity,
        (unsigned)s->fps_limit, (unsigned)s->resolution, (unsigned)s->display_mode,
        (unsigned)s->quality, (unsigned)s->vsync, (unsigned)s->screen_shake,
        (unsigned)s->damage_numbers, (unsigned)s->combat_hints, (unsigned)s->subtitles,
        (unsigned)s->reduced_motion, (unsigned)s->high_contrast, (unsigned)s->colorblind_mode,
        (unsigned)s->invert_camera_y, (unsigned)s->parry_toggle, (unsigned)s->text_scale,
        (unsigned)s->difficulty, (unsigned)s->bindings[0], (unsigned)s->bindings[1],
        (unsigned)s->bindings[2], (unsigned)s->bindings[3], (unsigned)s->bindings[4],
        (unsigned)s->bindings[5], (unsigned)s->bindings[6], (unsigned)s->bindings[7]);
    if (n < 0 || (size_t)n >= capacity) return RW_UI_BUFFER_TOO_SMALL;
    if (written != NULL) *written = (size_t)n;
    return RW_UI_OK;
}

static int json_number(const char *json, const char *key, uint32_t *out)
{
    char pattern[48], *end;
    const char *p;
    unsigned long value;
    int n = snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    if (n < 0 || (size_t)n >= sizeof(pattern)) return 0;
    p = strstr(json, pattern);
    if (p == NULL || (p = strchr(p, ':')) == NULL) return 0;
    ++p;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    if (*p < '0' || *p > '9') return 0;
    value = strtoul(p, &end, 10);
    if (end == p || value > UINT32_MAX) return 0;
    *out = (uint32_t)value;
    return 1;
}

RwUiStatus rw_ui_settings_from_json(RwUiSettings *s, const char *json)
{
    static const char *const keys[] = {
        "master_volume", "music_volume", "effects_volume", "ui_volume", "camera_sensitivity",
        "fps_limit", "resolution", "display_mode", "quality", "vsync", "screen_shake",
        "damage_numbers", "combat_hints", "subtitles", "reduced_motion", "high_contrast",
        "colorblind_mode", "invert_camera_y", "parry_toggle", "text_scale", "difficulty"
    };
    uint32_t v[21];
    RwUiSettings next;
    const char *p;
    char *end;
    size_t i;
    if (s == NULL || json == NULL || strstr(json, RW_UI_SETTINGS_SCHEMA) == NULL)
        return RW_UI_INVALID_ARGUMENT;
    for (i = 0u; i < 21u; ++i)
        if (!json_number(json, keys[i], &v[i])) return RW_UI_INVALID_SETTINGS;
    if (v[0] > 100u || v[1] > 100u || v[2] > 100u || v[3] > 100u ||
        v[4] > UINT16_MAX || v[5] > UINT16_MAX || v[6] > UINT8_MAX ||
        v[7] > UINT8_MAX || v[8] > UINT8_MAX || v[9] > UINT8_MAX ||
        v[10] > UINT8_MAX || v[11] > UINT8_MAX || v[12] > UINT8_MAX ||
        v[13] > UINT8_MAX || v[14] > UINT8_MAX || v[15] > UINT8_MAX ||
        v[16] > UINT8_MAX || v[17] > UINT8_MAX || v[18] > UINT8_MAX ||
        v[19] > UINT8_MAX || v[20] > UINT8_MAX) return RW_UI_INVALID_SETTINGS;
    rw_ui_settings_default(&next);
    next.master_volume=(uint8_t)v[0]; next.music_volume=(uint8_t)v[1];
    next.effects_volume=(uint8_t)v[2]; next.ui_volume=(uint8_t)v[3];
    next.camera_sensitivity=(uint16_t)v[4]; next.fps_limit=(uint16_t)v[5];
    next.resolution=(uint8_t)v[6]; next.display_mode=(uint8_t)v[7]; next.quality=(uint8_t)v[8];
    next.vsync=(uint8_t)v[9]; next.screen_shake=(uint8_t)v[10];
    next.damage_numbers=(uint8_t)v[11]; next.combat_hints=(uint8_t)v[12];
    next.subtitles=(uint8_t)v[13]; next.reduced_motion=(uint8_t)v[14];
    next.high_contrast=(uint8_t)v[15]; next.colorblind_mode=(uint8_t)v[16];
    next.invert_camera_y=(uint8_t)v[17]; next.parry_toggle=(uint8_t)v[18];
    next.text_scale=(uint8_t)v[19]; next.difficulty=(uint8_t)v[20];
    p = strstr(json, "\"bindings\"");
    if (p == NULL || (p = strchr(p, '[')) == NULL) return RW_UI_INVALID_SETTINGS;
    ++p;
    for (i = 0u; i < RW_UI_BINDING_COUNT; ++i) {
        unsigned long value;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == ',') ++p;
        if (*p < '0' || *p > '9') return RW_UI_INVALID_SETTINGS;
        value = strtoul(p, &end, 10);
        if (end == p || value > UINT32_MAX) return RW_UI_INVALID_SETTINGS;
        next.bindings[i] = (uint32_t)value;
        p = end;
    }
    if (rw_ui_settings_validate(&next) != RW_UI_OK) return RW_UI_INVALID_SETTINGS;
    *s = next;
    return RW_UI_OK;
}

void rw_ui_init(RwUiState *ui)
{
    if (ui == NULL) return;
    memset(ui, 0, sizeof(*ui));
    rw_ui_settings_default(&ui->settings);
    ui->screen = RW_UI_SCREEN_TITLE;
    ui->settings_return_screen = RW_UI_SCREEN_TITLE;
    ui->mode = RW_UI_MODE_STORY_DUEL;
    ui->difficulty = RW_UI_DIFFICULTY_STANDARD;
    ui->settings_tab = RW_UI_TAB_GAMEPLAY;
}

static uint8_t setting_count(RwUiTab tab)
{
    static const uint8_t counts[RW_UI_TAB_COUNT] = {6u, 4u, 5u, 9u, 5u};
    return counts[(unsigned)tab < RW_UI_TAB_COUNT ? (unsigned)tab : 0u];
}

static void set_mode_start(RwUiState *ui)
{
    ui->screen = RW_UI_SCREEN_GAMEPLAY;
    ui->focus = 0u;
    ui->pending_action = ui->mode == RW_UI_MODE_TRAINING ?
        RW_UI_ACTION_START_TRAINING : RW_UI_ACTION_START_STORY_DUEL;
}

static void edit_setting(RwUiState *ui, int dir)
{
    RwUiSettings *s = &ui->settings;
    if (ui->focus == 0u) {
        ui->settings_tab = (RwUiTab)(((int)ui->settings_tab + dir + RW_UI_TAB_COUNT) % RW_UI_TAB_COUNT);
        ui->focus = 1u;
        return;
    }
    switch (ui->settings_tab) {
    case RW_UI_TAB_GAMEPLAY:
        switch (ui->focus) {
        case 1u: cycle_difficulty(ui, dir); return;
        case 2u: s->combat_hints=bool_flip(s->combat_hints); break;
        case 3u: s->damage_numbers=bool_flip(s->damage_numbers); break;
        case 4u: s->screen_shake=bool_flip(s->screen_shake); break;
        case 5u: s->invert_camera_y=bool_flip(s->invert_camera_y); break;
        case 6u: {
            int v=(int)s->camera_sensitivity + dir*5;
            if (v<10) v=10;
            if (v>200) v=200;
            s->camera_sensitivity=(uint16_t)v; break;
        }
        default: return;
        }
        break;
    case RW_UI_TAB_AUDIO:
        switch (ui->focus) {
        case 1u: s->master_volume=clamp_percent((int)s->master_volume+dir*5); break;
        case 2u: s->music_volume=clamp_percent((int)s->music_volume+dir*5); break;
        case 3u: s->effects_volume=clamp_percent((int)s->effects_volume+dir*5); break;
        case 4u: s->ui_volume=clamp_percent((int)s->ui_volume+dir*5); break;
        default: return;
        }
        break;
    case RW_UI_TAB_VIDEO:
        switch (ui->focus) {
        case 1u: s->resolution=(uint8_t)(((int)s->resolution+dir+4)%4); break;
        case 2u: s->display_mode=(uint8_t)(((int)s->display_mode+dir+3)%3); break;
        case 3u: s->quality=(uint8_t)(((int)s->quality+dir+4)%4); break;
        case 4u: s->vsync=bool_flip(s->vsync); break;
        case 5u: {
            static const uint16_t limits[]={30u,60u,120u,144u,240u,0u};
            size_t i, at=2u;
            for (i=0u;i<6u;++i) if (limits[i]==s->fps_limit) at=i;
            at=(at+(dir>0?1u:5u))%6u; s->fps_limit=limits[at]; break;
        }
        default: return;
        }
        break;
    case RW_UI_TAB_CONTROLS:
        if (ui->focus>=1u && ui->focus<=RW_UI_BINDING_COUNT) { ui->awaiting_binding=1u; return; }
        if (ui->focus==9u) s->parry_toggle=bool_flip(s->parry_toggle); else return;
        break;
    case RW_UI_TAB_ACCESSIBILITY:
        switch (ui->focus) {
        case 1u: s->subtitles=bool_flip(s->subtitles); break;
        case 2u: { int v=(int)s->text_scale+dir*10; if(v<80)v=80;if(v>150)v=150;s->text_scale=(uint8_t)v;break; }
        case 3u: s->high_contrast=bool_flip(s->high_contrast); break;
        case 4u: s->colorblind_mode=(uint8_t)(((int)s->colorblind_mode+dir+4)%4); break;
        case 5u: s->reduced_motion=bool_flip(s->reduced_motion); break;
        default: return;
        }
        break;
    default: return;
    }
    dirty(ui);
}

RwUiStatus rw_ui_handle_input(RwUiState *ui, RwUiInputEvent e)
{
    if (ui==NULL || (unsigned)e.command>(unsigned)RW_UI_INPUT_BIND_CODE) return RW_UI_INVALID_ARGUMENT;
    if (ui->awaiting_binding!=0u) {
        if (e.command==RW_UI_INPUT_BIND_CODE && e.code!=0u && ui->focus>0u && ui->focus<=RW_UI_BINDING_COUNT) {
            ui->settings.bindings[ui->focus-1u]=e.code; ui->awaiting_binding=0u; dirty(ui);
        } else if (e.command==RW_UI_INPUT_BACK) ui->awaiting_binding=0u;
        return RW_UI_OK;
    }
    if (e.command==RW_UI_INPUT_PAUSE) {
        if (ui->screen==RW_UI_SCREEN_GAMEPLAY) rw_ui_open_pause(ui);
        else if (ui->screen==RW_UI_SCREEN_PAUSE) { ui->screen=RW_UI_SCREEN_GAMEPLAY;ui->pending_action=RW_UI_ACTION_RESUME; }
        return RW_UI_OK;
    }
    switch (ui->screen) {
    case RW_UI_SCREEN_TITLE:
        if(e.command==RW_UI_INPUT_UP && ui->focus>0u)--ui->focus;
        else if(e.command==RW_UI_INPUT_DOWN && ui->focus<3u)++ui->focus;
        else if(e.command==RW_UI_INPUT_CONFIRM) {
            if(ui->focus==0u)set_mode_start(ui);
            else if(ui->focus==1u){ui->screen=RW_UI_SCREEN_MODE_SELECT;ui->focus=0u;}
            else if(ui->focus==2u){ui->settings_return_screen=RW_UI_SCREEN_TITLE;ui->screen=RW_UI_SCREEN_SETTINGS;ui->focus=0u;}
            else ui->pending_action=RW_UI_ACTION_QUIT;
        }
        break;
    case RW_UI_SCREEN_MODE_SELECT:
        if(e.command==RW_UI_INPUT_UP && ui->focus>0u)--ui->focus;
        else if(e.command==RW_UI_INPUT_DOWN && ui->focus<3u)++ui->focus;
        else if(e.command==RW_UI_INPUT_LEFT || e.command==RW_UI_INPUT_RIGHT) {
            int d=e.command==RW_UI_INPUT_RIGHT?1:-1;
            if(ui->focus==0u)ui->mode=(RwUiMode)(((int)ui->mode+d+2)%2);
            else if(ui->focus==1u)cycle_difficulty(ui,d);
        } else if(e.command==RW_UI_INPUT_CONFIRM) {
            if(ui->focus==0u)ui->mode=(RwUiMode)(((int)ui->mode+1)%2);
            else if(ui->focus==1u)cycle_difficulty(ui,1);
            else if(ui->focus==2u)set_mode_start(ui);
            else {ui->screen=RW_UI_SCREEN_TITLE;ui->focus=1u;}
        } else if(e.command==RW_UI_INPUT_BACK){ui->screen=RW_UI_SCREEN_TITLE;ui->focus=1u;}
        break;
    case RW_UI_SCREEN_SETTINGS:
        if(e.command==RW_UI_INPUT_UP && ui->focus>0u)--ui->focus;
        else if(e.command==RW_UI_INPUT_DOWN && ui->focus<setting_count(ui->settings_tab))++ui->focus;
        else if(e.command==RW_UI_INPUT_LEFT)edit_setting(ui,-1);
        else if(e.command==RW_UI_INPUT_RIGHT)edit_setting(ui,1);
        else if(e.command==RW_UI_INPUT_CONFIRM) {
            if(ui->focus==0u)ui->settings_tab=(RwUiTab)(((int)ui->settings_tab+1)%RW_UI_TAB_COUNT);
            else edit_setting(ui,1);
        } else if(e.command==RW_UI_INPUT_BACK){ui->screen=ui->settings_return_screen;ui->focus=0u;}
        break;
    case RW_UI_SCREEN_GAMEPLAY:
        if(e.command==RW_UI_INPUT_BACK)rw_ui_open_pause(ui);
        break;
    case RW_UI_SCREEN_PAUSE:
        if(e.command==RW_UI_INPUT_UP && ui->focus>0u)--ui->focus;
        else if(e.command==RW_UI_INPUT_DOWN && ui->focus<3u)++ui->focus;
        else if(e.command==RW_UI_INPUT_BACK || (e.command==RW_UI_INPUT_CONFIRM && ui->focus==0u)) {
            ui->screen=RW_UI_SCREEN_GAMEPLAY;ui->pending_action=RW_UI_ACTION_RESUME;
        } else if(e.command==RW_UI_INPUT_CONFIRM) {
            if(ui->focus==1u){ui->settings_return_screen=RW_UI_SCREEN_PAUSE;ui->screen=RW_UI_SCREEN_SETTINGS;ui->settings_tab=RW_UI_TAB_GAMEPLAY;ui->focus=0u;}
            else if(ui->focus==2u)ui->pending_action=RW_UI_ACTION_RESTART;
            else {ui->screen=RW_UI_SCREEN_TITLE;ui->pending_action=RW_UI_ACTION_RETURN_TO_TITLE;ui->focus=0u;}
        }
        break;
    case RW_UI_SCREEN_RESULTS:
        if(e.command==RW_UI_INPUT_UP && ui->focus>0u)--ui->focus;
        else if(e.command==RW_UI_INPUT_DOWN && ui->focus<1u)++ui->focus;
        else if(e.command==RW_UI_INPUT_BACK || (e.command==RW_UI_INPUT_CONFIRM && ui->focus==1u)) {
            ui->screen=RW_UI_SCREEN_TITLE;ui->pending_action=RW_UI_ACTION_RETURN_TO_TITLE;ui->focus=0u;
        } else if(e.command==RW_UI_INPUT_CONFIRM)set_mode_start(ui);
        break;
    default: break;
    }
    return RW_UI_OK;
}

void rw_ui_enter_gameplay(RwUiState *ui) { if(ui!=NULL){ui->screen=RW_UI_SCREEN_GAMEPLAY;ui->focus=0u;} }
void rw_ui_open_pause(RwUiState *ui) { if(ui!=NULL && ui->screen==RW_UI_SCREEN_GAMEPLAY){ui->screen=RW_UI_SCREEN_PAUSE;ui->focus=0u;} }
void rw_ui_set_result(RwUiState *ui,int victory) { if(ui!=NULL){ui->screen=RW_UI_SCREEN_RESULTS;ui->result_victory=(uint8_t)(victory!=0);ui->focus=0u;} }
RwUiAction rw_ui_take_action(RwUiState *ui) { RwUiAction a;if(ui==NULL)return RW_UI_ACTION_NONE;a=ui->pending_action;ui->pending_action=RW_UI_ACTION_NONE;return a; }

void rw_ui_apply_difficulty(const RwUiState *ui,RwConfig *c)
{
    RwConfig d;
    if(ui==NULL || c==NULL)return;
    d=rw_default_config();
    c->perfect_parry_ticks=d.perfect_parry_ticks;c->normal_parry_ticks=d.normal_parry_ticks;
    c->perfect_shift_ticks=d.perfect_shift_ticks;c->counter_window_start_ticks=d.counter_window_start_ticks;
    c->counter_window_end_ticks=d.counter_window_end_ticks;
    if(ui->difficulty==RW_UI_DIFFICULTY_OATH){c->perfect_parry_ticks=20u;c->normal_parry_ticks=34u;c->perfect_shift_ticks=21u;c->counter_window_start_ticks=48u;c->counter_window_end_ticks=90u;}
    else if(ui->difficulty==RW_UI_DIFFICULTY_CRUEL){c->perfect_parry_ticks=14u;c->normal_parry_ticks=23u;c->perfect_shift_ticks=15u;c->counter_window_start_ticks=54u;c->counter_window_end_ticks=72u;}
}

static void put(RwUiDrawList *l,RwUiDrawKind k,float x,float y,float w,float h,uint32_t color,uint8_t layer,const char *str)
{
    RwUiDrawCommand *c;
    if(l->count>=RW_UI_DRAW_CAPACITY){l->overflowed=1u;return;}
    c=&l->commands[l->count++];memset(c,0,sizeof(*c));c->kind=k;c->x=x;c->y=y;c->width=w;c->height=h;c->color_rgba=color;c->layer=layer;c->font_px=17u;
    if(str!=NULL)(void)snprintf(c->text,sizeof(c->text),"%s",str);
}
static void txt(RwUiDrawList *l,float x,float y,const char *s,uint32_t color,uint16_t size,uint8_t align)
{
    put(l,RW_UI_DRAW_TEXT,x,y,0,0,color,4u,s);if(l->count!=0u){l->commands[l->count-1u].font_px=size;l->commands[l->count-1u].align=align;}
}
static void bg(RwUiDrawList *l)
{
    put(l,RW_UI_DRAW_RECT,0,0,1,1,C_BG,0u,NULL);
    put(l,RW_UI_DRAW_LINE,0.05f,0.12f,0.90f,0,C_GOLD,1u,NULL);
    put(l,RW_UI_DRAW_LINE,0.05f,0.88f,0.90f,0,UINT32_C(0x665B45FF),1u,NULL);
    put(l,RW_UI_DRAW_CIRCLE,0.76f,0.49f,0.29f,0.29f,UINT32_C(0x6B4447FF),1u,NULL);
    txt(l,0.06f,0.065f,"THE COURT OF UNFINISHED STORIES",C_MUTED,12u,RW_UI_ALIGN_LEFT);
    txt(l,0.94f,0.065f,"A LAST OATH",C_GOLD,12u,RW_UI_ALIGN_RIGHT);
}
static void btn(RwUiDrawList *l,float x,float y,float w,const char *label,int selected)
{
    put(l,selected?RW_UI_DRAW_FRAME:RW_UI_DRAW_RECT,x,y,w,0.06f,selected?C_FOCUS:C_PANEL,2u,NULL);
    if(selected)put(l,RW_UI_DRAW_RECT,x,y,0.004f,0.06f,C_GOLD,3u,NULL);
    txt(l,x+0.02f,y+0.018f,label,selected?C_GOLD_HI:C_TEXT,17u,RW_UI_ALIGN_LEFT);
    if(selected)txt(l,x+w-0.02f,y+0.018f,">",C_GOLD,17u,RW_UI_ALIGN_RIGHT);
}
static const char *value_text(const RwUiState *ui,uint8_t n,char *buf,size_t cap)
{
    const RwUiSettings *s=&ui->settings;
    switch(ui->settings_tab){
    case RW_UI_TAB_GAMEPLAY:
        if(n==1u)return difficulty_label(ui->difficulty);
        if(n==2u)return s->combat_hints?"ON":"OFF";
        if(n==3u)return s->damage_numbers?"ON":"OFF";
        if(n==4u)return s->screen_shake?"ON":"OFF";
        if(n==5u)return s->invert_camera_y?"ON":"OFF";
        (void)snprintf(buf,cap,"%u%%",(unsigned)s->camera_sensitivity);return buf;
    case RW_UI_TAB_AUDIO:{uint8_t v=n==1u?s->master_volume:n==2u?s->music_volume:n==3u?s->effects_volume:s->ui_volume;(void)snprintf(buf,cap,"%u%%",(unsigned)v);return buf;}
    case RW_UI_TAB_VIDEO:
        if(n==1u)return resolutions[s->resolution];
        if(n==2u)return display_modes[s->display_mode];
        if(n==3u)return qualities[s->quality];
        if(n==4u)return s->vsync?"ON":"OFF";
        if(s->fps_limit==0u)return "UNLIMITED";
        (void)snprintf(buf,cap,"%u FPS",(unsigned)s->fps_limit);return buf;
    case RW_UI_TAB_CONTROLS:
        if(n==9u)return s->parry_toggle?"TOGGLE":"HOLD";
        switch(s->bindings[n-1u]){
        case RW_UI_CODE_MOUSE_LEFT:return "MOUSE 1";case RW_UI_CODE_MOUSE_RIGHT:return "MOUSE 2";case RW_UI_CODE_MOUSE_MIDDLE:return "MOUSE 3";case RW_UI_CODE_KEY_SHIFT:return "LEFT SHIFT";
        case RW_UI_CODE_KEY_Q:return "Q";case RW_UI_CODE_KEY_E:return "E";case RW_UI_CODE_KEY_W:return "W";case RW_UI_CODE_KEY_A:return "A";case RW_UI_CODE_KEY_S:return "S";case RW_UI_CODE_KEY_D:return "D";case RW_UI_CODE_KEY_F:return "F";
        default:(void)snprintf(buf,cap,"CODE %lu",(unsigned long)s->bindings[n-1u]);return buf;}
    case RW_UI_TAB_ACCESSIBILITY:
        if(n==1u)return s->subtitles?"ON":"OFF";
        if(n==2u){(void)snprintf(buf,cap,"%u%%",(unsigned)s->text_scale);return buf;}
        if(n==3u)return s->high_contrast?"ON":"OFF";
        if(n==4u)return vision_modes[s->colorblind_mode];
        return s->reduced_motion?"ON":"OFF";
    default:return "";
    }
}
static const char *label_text(RwUiTab tab,uint8_t n)
{
    static const char *const g[]={"Difficulty","Combat hints","Damage numbers","Screen shake","Invert camera Y","Camera sensitivity"};
    static const char *const a[]={"Master volume","Music volume","Effects volume","Interface volume"};
    static const char *const v[]={"Resolution","Display mode","Render quality","Vertical sync","Frame-rate limit"};
    static const char *const c[]={"Strike","Parry","Rift Shift","Move left","Move right","Move forward","Move back","Counter","Parry input style"};
    static const char *const x[]={"Subtitles","Text size","High contrast","Color-vision filter","Reduced motion"};
    const char *const *p=NULL;size_t count=0u;
    switch(tab){case RW_UI_TAB_GAMEPLAY:p=g;count=6u;break;case RW_UI_TAB_AUDIO:p=a;count=4u;break;case RW_UI_TAB_VIDEO:p=v;count=5u;break;case RW_UI_TAB_CONTROLS:p=c;count=9u;break;case RW_UI_TAB_ACCESSIBILITY:p=x;count=5u;break;default:break;}
    return n>0u && n<=count?p[n-1u]:"";
}
static void draw_title(const RwUiState *ui,RwUiDrawList *l)
{
    static const char *const items[]={"BEGIN THE DUEL","CHOOSE YOUR PATH","SETTINGS","QUIT"};size_t i;
    bg(l);txt(l,0.09f,0.22f,"RIFT",C_TEXT,28u,RW_UI_ALIGN_LEFT);txt(l,0.087f,0.28f,"WARDEN",C_GOLD_HI,58u,RW_UI_ALIGN_LEFT);
    txt(l,0.09f,0.38f,"STAND YOUR GROUND. MASTER THE TIMING.",C_MUTED,13u,RW_UI_ALIGN_LEFT);
    for(i=0;i<4u;++i)btn(l,0.09f,0.48f+(float)i*0.076f,0.32f,items[i],ui->focus==i);
    txt(l,0.76f,0.475f,"THE LAST",C_TEXT,15u,RW_UI_ALIGN_CENTER);txt(l,0.76f,0.51f,"WARDEN",C_GOLD_HI,25u,RW_UI_ALIGN_CENTER);
    txt(l,0.76f,0.56f,"THREE PHASES / ONE OATH",C_MUTED,10u,RW_UI_ALIGN_CENTER);
}
static void draw_modes(const RwUiState *ui,RwUiDrawList *l)
{
    char line[64];bg(l);txt(l,0.1f,0.18f,"CHOOSE YOUR TRIAL",C_TEXT,28u,RW_UI_ALIGN_LEFT);
    btn(l,0.1f,0.34f,0.52f,"THE LAST DUEL / FULL ENCOUNTER",ui->focus==0u);
    btn(l,0.1f,0.47f,0.52f,"TRAINING GROUNDS / PRACTICE",ui->focus==1u);
    (void)snprintf(line,sizeof(line),"DIFFICULTY / %s",difficulty_label(ui->difficulty));btn(l,0.1f,0.61f,0.52f,line,ui->focus==2u);
    btn(l,0.1f,0.72f,0.52f,"RETURN",ui->focus==3u);
    txt(l,0.77f,0.48f,ui->mode==RW_UI_MODE_TRAINING?"PRACTICE":"THE LAST DUEL",C_GOLD_HI,16u,RW_UI_ALIGN_CENTER);
    txt(l,0.77f,0.55f,"LEFT / RIGHT TO SELECT",C_MUTED,10u,RW_UI_ALIGN_CENTER);
}
static void draw_settings(const RwUiState *ui,RwUiDrawList *l)
{
    size_t i;char val[48];uint8_t count=setting_count(ui->settings_tab);
    bg(l);put(l,RW_UI_DRAW_RECT,0.08f,0.14f,0.84f,0.73f,C_PANEL,2u,NULL);put(l,RW_UI_DRAW_FRAME,0.08f,0.14f,0.84f,0.73f,C_GOLD,3u,NULL);
    txt(l,0.11f,0.18f,"SETTINGS",C_TEXT,24u,RW_UI_ALIGN_LEFT);
    for(i=0;i<RW_UI_TAB_COUNT;++i)txt(l,0.12f+(float)i*0.15f,0.25f,tabs[i],i==(size_t)ui->settings_tab?C_GOLD_HI:C_MUTED,10u,RW_UI_ALIGN_LEFT);
    for(i=1u;i<=count;++i){float y=0.34f+(float)(i-1u)*0.073f;if(ui->focus==i)put(l,RW_UI_DRAW_RECT,0.115f,y-0.014f,0.77f,0.058f,C_FOCUS,3u,NULL);txt(l,0.14f,y,label_text(ui->settings_tab,(uint8_t)i),ui->focus==i?C_GOLD_HI:C_TEXT,14u,RW_UI_ALIGN_LEFT);txt(l,0.86f,y,value_text(ui,(uint8_t)i,val,sizeof(val)),ui->focus==i?C_GOLD_HI:C_MUTED,13u,RW_UI_ALIGN_RIGHT);}
    txt(l,0.5f,0.83f,ui->awaiting_binding?"PRESS A KEY OR BUTTON TO ASSIGN / ESC TO CANCEL":"UP / DOWN SELECT / LEFT / RIGHT CHANGE / ESC BACK",ui->awaiting_binding?C_GOLD_HI:C_MUTED,10u,RW_UI_ALIGN_CENTER);
}
static void draw_hud(const RwUiState *ui,const RwState *duel,RwUiDrawList *l)
{
    char text[72];float boss=0.0f,player=0.0f;
    if(duel!=NULL){if(duel->boss_max_health!=0u)boss=(float)duel->boss_health/(float)duel->boss_max_health;if(duel->player_max_health!=0u)player=(float)duel->player_health/(float)duel->player_max_health;}
    put(l,RW_UI_DRAW_RECT,0.31f,0.045f,0.38f,0.076f,UINT32_C(0x101116D9),2u,NULL);txt(l,0.5f,0.052f,"THE RIFT WARDEN",C_TEXT,14u,RW_UI_ALIGN_CENTER);put(l,RW_UI_DRAW_BAR,0.34f,0.085f,0.32f,0.012f,C_RED,3u,NULL);l->commands[l->count-1u].value=boss;
    if(duel!=NULL){txt(l,0.5f,0.132f,rw_phase_name((RwPhase)duel->phase),C_GOLD,10u,RW_UI_ALIGN_CENTER);(void)snprintf(text,sizeof(text),"PLAYER %u / %u",(unsigned)duel->player_health,(unsigned)duel->player_max_health);txt(l,0.075f,0.82f,text,C_TEXT,12u,RW_UI_ALIGN_LEFT);put(l,RW_UI_DRAW_BAR,0.075f,0.855f,0.22f,0.016f,C_RED,3u,NULL);l->commands[l->count-1u].value=player;
        if(duel->counter_available)txt(l,0.5f,0.78f,"COUNTER WINDOW / STRIKE NOW",C_GOLD_HI,14u,RW_UI_ALIGN_CENTER);
        else if(ui->settings.combat_hints && duel->boss_mode==RW_BOSS_TELEGRAPH)txt(l,0.5f,0.78f,"READ THE TELL / PARRY OR SHIFT",C_TEXT,12u,RW_UI_ALIGN_CENTER);
        else if(ui->settings.combat_hints && duel->boss_mode==RW_BOSS_STAGGERED)txt(l,0.5f,0.78f,"WARDEN STAGGERED / PRESS THE ADVANTAGE",C_GOLD,11u,RW_UI_ALIGN_CENTER);
    }
    if(ui->mode==RW_UI_MODE_TRAINING && ui->settings.combat_hints)txt(l,0.92f,0.9f,"TRAINING",C_BLUE,10u,RW_UI_ALIGN_RIGHT);
    txt(l,0.92f,0.95f,"ESC / PAUSE",C_MUTED,10u,RW_UI_ALIGN_RIGHT);
}
size_t rw_ui_build_draw_list(const RwUiState *ui,const RwState *duel,uint16_t w,uint16_t h,RwUiDrawList *l)
{
    size_t i;(void)w;(void)h;if(l==NULL)return 0u;memset(l,0,sizeof(*l));if(ui==NULL)return 0u;
    switch(ui->screen){
    case RW_UI_SCREEN_TITLE:draw_title(ui,l);break;case RW_UI_SCREEN_MODE_SELECT:draw_modes(ui,l);break;
    case RW_UI_SCREEN_SETTINGS:draw_settings(ui,l);break;case RW_UI_SCREEN_GAMEPLAY:draw_hud(ui,duel,l);break;
    case RW_UI_SCREEN_PAUSE:{static const char *const items[]={"RESUME","SETTINGS","RESTART DUEL","RETURN TO TITLE"};bg(l);put(l,RW_UI_DRAW_RECT,0,0,1,1,UINT32_C(0x08090DCB),5u,NULL);put(l,RW_UI_DRAW_RECT,0.3f,0.2f,0.4f,0.6f,C_PANEL,6u,NULL);put(l,RW_UI_DRAW_FRAME,0.3f,0.2f,0.4f,0.6f,C_GOLD,7u,NULL);txt(l,0.5f,0.28f,"THE DUEL IS PAUSED",C_TEXT,23u,RW_UI_ALIGN_CENTER);for(i=0;i<4u;++i)btn(l,0.36f,0.38f+(float)i*0.083f,0.28f,items[i],ui->focus==i);break;}
    case RW_UI_SCREEN_RESULTS:bg(l);put(l,RW_UI_DRAW_RECT,0.27f,0.2f,0.46f,0.59f,C_PANEL,3u,NULL);put(l,RW_UI_DRAW_FRAME,0.27f,0.2f,0.46f,0.59f,C_GOLD,4u,NULL);txt(l,0.5f,0.3f,ui->result_victory?"THE WARDEN FALLS":"THE OATH REMAINS",C_GOLD_HI,24u,RW_UI_ALIGN_CENTER);txt(l,0.5f,0.38f,ui->result_victory?"The court is silent. For now.":"Rise. Read the tell. Try again.",C_MUTED,12u,RW_UI_ALIGN_CENTER);btn(l,0.36f,0.51f,0.28f,"FIGHT AGAIN",ui->focus==0u);btn(l,0.36f,0.6f,0.28f,"RETURN TO TITLE",ui->focus==1u);break;
    default:break;
    }
    for(i=0u;i<l->count;++i){RwUiDrawCommand *c=&l->commands[i];if(c->kind==RW_UI_DRAW_TEXT){uint32_t z=(uint32_t)c->font_px*ui->settings.text_scale/100u;c->font_px=(uint16_t)(z>UINT16_MAX?UINT16_MAX:z);if(ui->settings.high_contrast && c->color_rgba==C_MUTED)c->color_rgba=C_TEXT;}if(c->kind==RW_UI_DRAW_BAR && c->color_rgba==C_RED && ui->settings.colorblind_mode!=0u)c->color_rgba=ui->settings.colorblind_mode==1u?UINT32_C(0xD59A42FF):ui->settings.colorblind_mode==2u?UINT32_C(0x3E9FC3FF):UINT32_C(0xC17BC5FF);}
    return l->count;
}
