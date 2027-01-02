#include <windows.h>
#include <shellapi.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "rift_warden/art_catalog.h"
#include "rift_warden/campaign.h"
#include "rift_warden/fixed_duel.h"
#include "rift_warden/hyr_world_render.h"
#include "rift_warden/world_visual_assets.h"

#ifndef RW_BUILD_GIT_SHA
#define RW_BUILD_GIT_SHA "local"
#endif

#define RW_FRAME_WIDTH 1280u
#define RW_FRAME_HEIGHT 720u
#define RW_FRAME_PIXELS ((size_t)RW_FRAME_WIDTH * (size_t)RW_FRAME_HEIGHT)
#define RW_FRAME_BYTES (RW_FRAME_PIXELS * sizeof(uint32_t))
#define RW_WINDOW_CLASS L"RiftWardenNativeWindow"
#define RW_STATUS_TICKS 720u

typedef enum RwAppScreen {
    RW_SCREEN_MENU = 0,
    RW_SCREEN_HUB,
    RW_SCREEN_ROOM_MAP,
    RW_SCREEN_COMBAT,
    RW_SCREEN_PAUSE,
    RW_SCREEN_INVENTORY,
    RW_SCREEN_ROOM_CLEAR,
    RW_SCREEN_PLAYER_DOWN,
    RW_SCREEN_ENDING,
    RW_SCREEN_CONTROLS
} RwAppScreen;

typedef struct RwDesktopApp {
    HINSTANCE instance;
    HWND window;
    HDC frame_dc;
    HBITMAP frame_bitmap;
    HGDIOBJ old_bitmap;
    HFONT title_font;
    HFONT subtitle_font;
    HFONT body_font;
    HFONT small_font;
    uint32_t *pixels;
    uint32_t *depth;
    Hyr3DTarget render_target;

    RwWorldVisualAssets visual_assets;
    RwArtCatalog art_catalog;
    RwWorldRenderState render_state;
    RwCampaignState campaign;
    RwState duel;
    RwConfig duel_config;

    RwAppScreen screen;
    RwAppScreen inventory_origin;
    int menu_selection;
    int room_selection;
    int inventory_selection;
    int inventory_service;
    int world_assets_ready;
    int art_ready;
    int duel_ready;
    int running;
    uint64_t simulation_tick;
    wchar_t status[160];
    uint32_t status_ticks;
} RwDesktopApp;

static const wchar_t *const kRoomNames[RW_CAMPAIGN_ROOM_COUNT] = {
    L"Ступени колокольни",
    L"Пепельный сад",
    L"Затопленная галерея",
    L"Дорога сборщика пошлин",
    L"Часовня узловатых клятв",
    L"Бескоронный двор",
    L"Последние врата"
};

static const wchar_t *const kGuardianNames[RW_CAMPAIGN_ROOM_COUNT] = {
    L"Колокольный звонарь",
    L"Пепельная матрона",
    L"Утонувший рыцарь",
    L"Сборщик пошлин",
    L"Пожиратель клятв",
    L"Безкоронный регент",
    L"RIFT WARDEN"
};

static int write_bmp_file(const RwDesktopApp *app, const wchar_t *path);
static int ensure_directory_recursive(const wchar_t *path);

static const wchar_t *const kPhaseNames[4] = {
    L"—",
    L"ИСПЫТАНИЕ",
    L"РАСКОЛ",
    L"ПОСЛЕДНИЙ ХРАНИТЕЛЬ"
};

static void set_status(RwDesktopApp *app, const wchar_t *message)
{
    if (app == NULL) return;
    if (message == NULL) message = L"";
    lstrcpynW(app->status, message, (int)(sizeof(app->status) / sizeof(app->status[0])));
    app->status_ticks = message[0] == L'\0' ? 0u : RW_STATUS_TICKS;
}

static void set_status_from_utf8(RwDesktopApp *app, const char *message)
{
    wchar_t converted[160];
    int count;
    if (message == NULL) {
        set_status(app, L"");
        return;
    }
    count = MultiByteToWideChar(CP_UTF8, 0, message, -1, converted, (int)(sizeof(converted) / sizeof(converted[0])));
    if (count <= 0) {
        set_status(app, L"Операция не выполнена");
        return;
    }
    set_status(app, converted);
}

static void set_current_directory_to_executable(void)
{
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
    DWORD index;
    if (length == 0u || length >= MAX_PATH) return;
    index = length;
    while (index > 0u) {
        if (path[index - 1u] == L'\\' || path[index - 1u] == L'/') {
            path[index - 1u] = L'\0';
            (void)SetCurrentDirectoryW(path);
            return;
        }
        --index;
    }
}

static int create_fonts(RwDesktopApp *app)
{
    app->title_font = CreateFontW(-50, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Georgia");
    app->subtitle_font = CreateFontW(-30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Georgia");
    app->body_font = CreateFontW(-23, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    app->small_font = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    return app->title_font != NULL && app->subtitle_font != NULL &&
        app->body_font != NULL && app->small_font != NULL;
}

static int create_backbuffer(RwDesktopApp *app)
{
    BITMAPINFO info;
    app->frame_dc = CreateCompatibleDC(NULL);
    if (app->frame_dc == NULL) return 0;

    ZeroMemory(&info, sizeof(info));
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = (LONG)RW_FRAME_WIDTH;
    info.bmiHeader.biHeight = -(LONG)RW_FRAME_HEIGHT;
    info.bmiHeader.biPlanes = 1u;
    info.bmiHeader.biBitCount = 32u;
    info.bmiHeader.biCompression = BI_RGB;

    app->frame_bitmap = CreateDIBSection(app->frame_dc, &info, DIB_RGB_COLORS,
        (void **)&app->pixels, NULL, 0u);
    if (app->frame_bitmap == NULL || app->pixels == NULL) return 0;
    app->old_bitmap = SelectObject(app->frame_dc, app->frame_bitmap);
    if (app->old_bitmap == NULL || app->old_bitmap == HGDI_ERROR) return 0;

    app->depth = (uint32_t *)calloc(RW_FRAME_PIXELS, sizeof(uint32_t));
    if (app->depth == NULL) return 0;

    app->render_target.color_argb = app->pixels;
    app->render_target.depth24 = app->depth;
    app->render_target.color_bytes = RW_FRAME_BYTES;
    app->render_target.depth_bytes = RW_FRAME_BYTES;
    app->render_target.width = RW_FRAME_WIDTH;
    app->render_target.height = RW_FRAME_HEIGHT;
    app->render_target.pitch_pixels = RW_FRAME_WIDTH;

    return 1;
}

static int initialize_desktop_app(RwDesktopApp *app)
{
    RwWorldAssetsStatus world_status;
    RwArtStatus art_status;
    if (app == NULL) return 0;
    ZeroMemory(app, sizeof(*app));
    app->screen = RW_SCREEN_MENU;
    app->room_selection = 0;
    app->inventory_service = -1;
    set_current_directory_to_executable();

    if (!create_backbuffer(app) || !create_fonts(app)) return 0;
    if (rw_campaign_init(&app->campaign) != RW_CAMPAIGN_OK) return 0;

    world_status = rw_world_visual_assets_load(&app->visual_assets, "assets");
    app->world_assets_ready = world_status == RW_WORLD_ASSETS_OK &&
        rw_world_visual_assets_ready(&app->visual_assets) != 0;

    art_status = rw_art_catalog_load(&app->art_catalog, NULL);
    app->art_ready = art_status == RW_ART_OK &&
        rw_art_catalog_is_complete(&app->art_catalog) != 0;
    if (!app->art_ready) rw_art_catalog_destroy(&app->art_catalog);

    if (app->world_assets_ready == 0)
        set_status(app, L"Модели сцены не найдены. Используется резервная геометрия.");
    return 1;
}

static void destroy_desktop_app(RwDesktopApp *app)
{
    if (app == NULL) return;
    rw_art_catalog_destroy(&app->art_catalog);
    rw_world_visual_assets_destroy(&app->visual_assets);
    if (app->frame_dc != NULL && app->old_bitmap != NULL && app->old_bitmap != HGDI_ERROR)
        (void)SelectObject(app->frame_dc, app->old_bitmap);
    if (app->frame_bitmap != NULL) (void)DeleteObject(app->frame_bitmap);
    if (app->frame_dc != NULL) (void)DeleteDC(app->frame_dc);
    if (app->title_font != NULL) (void)DeleteObject(app->title_font);
    if (app->subtitle_font != NULL) (void)DeleteObject(app->subtitle_font);
    if (app->body_font != NULL) (void)DeleteObject(app->body_font);
    if (app->small_font != NULL) (void)DeleteObject(app->small_font);
    free(app->depth);
    app->depth = NULL;
    app->pixels = NULL;
}

static void draw_panel(HDC dc, int left, int top, int right, int bottom, int highlighted)
{
    RECT rect = { left, top, right, bottom };
    HBRUSH brush = CreateSolidBrush(RGB(10, 13, 20));
    HPEN pen = CreatePen(PS_SOLID, highlighted != 0 ? 3 : 1,
        highlighted != 0 ? RGB(232, 184, 81) : RGB(105, 91, 72));
    HGDIOBJ old_brush;
    HGDIOBJ old_pen;
    if (brush == NULL || pen == NULL) {
        if (brush != NULL) (void)DeleteObject(brush);
        if (pen != NULL) (void)DeleteObject(pen);
        return;
    }
    old_brush = SelectObject(dc, brush);
    old_pen = SelectObject(dc, pen);
    (void)Rectangle(dc, rect.left, rect.top, rect.right, rect.bottom);
    (void)SelectObject(dc, old_brush);
    (void)SelectObject(dc, old_pen);
    (void)DeleteObject(brush);
    (void)DeleteObject(pen);
}

static void draw_text(HDC dc, HFONT font, COLORREF color, const wchar_t *text,
    int left, int top, int right, int bottom, UINT flags)
{
    RECT rect = { left, top, right, bottom };
    HGDIOBJ old_font;
    if (font == NULL || text == NULL) return;
    old_font = SelectObject(dc, font);
    (void)SetBkMode(dc, TRANSPARENT);
    (void)SetTextColor(dc, color);
    (void)DrawTextW(dc, text, -1, &rect, flags);
    (void)SelectObject(dc, old_font);
}

static void draw_bar(HDC dc, int left, int top, int width, int height,
    uint32_t value, uint32_t maximum, COLORREF fill)
{
    RECT background = { left, top, left + width, top + height };
    RECT inner;
    RECT foreground;
    HBRUSH bg = CreateSolidBrush(RGB(21, 23, 28));
    HBRUSH fg = CreateSolidBrush(fill);
    int fill_width = 0;
    if (maximum != 0u) {
        fill_width = (int)(((uint64_t)value * (uint64_t)(width - 4)) / maximum);
    }
    if (fill_width < 0) fill_width = 0;
    if (fill_width > width - 4) fill_width = width - 4;
    inner.left = left + 2;
    inner.top = top + 2;
    inner.right = left + width - 2;
    inner.bottom = top + height - 2;
    foreground = inner;
    foreground.right = foreground.left + fill_width;
    if (bg != NULL) {
        (void)FillRect(dc, &background, bg);
        (void)DeleteObject(bg);
    }
    if (fg != NULL && fill_width > 0) {
        (void)FillRect(dc, &foreground, fg);
        (void)DeleteObject(fg);
    }
    (void)FrameRect(dc, &background, (HBRUSH)GetStockObject(GRAY_BRUSH));
}

static void draw_footer(RwDesktopApp *app, const wchar_t *text)
{
    draw_text(app->frame_dc, app->small_font, RGB(205, 194, 175), text,
        42, 674, 1238, 705, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    if (app->status_ticks > 0u && app->status[0] != L'\0') {
        draw_text(app->frame_dc, app->small_font, RGB(242, 194, 91), app->status,
            42, 636, 1238, 663, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
}

static void draw_menu(RwDesktopApp *app)
{
    static const wchar_t *const entries[] = {
        L"НОВАЯ ИГРА",
        L"ПРОДОЛЖИТЬ",
        L"УПРАВЛЕНИЕ",
        L"ВЫХОД"
    };
    int i;
    draw_panel(app->frame_dc, 52, 48, 500, 668, 0);
    draw_text(app->frame_dc, app->title_font, RGB(240, 232, 218), L"RIFT",
        86, 86, 465, 150, DT_LEFT | DT_SINGLELINE);
    draw_text(app->frame_dc, app->title_font, RGB(240, 232, 218), L"WARDEN",
        86, 138, 470, 204, DT_LEFT | DT_SINGLELINE);
    draw_text(app->frame_dc, app->small_font, RGB(224, 180, 78),
        L"СЕМЬ ПЕЧАТЕЙ ПОСЛЕДНЕГО ОЧАГА",
        90, 214, 465, 247, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    for (i = 0; i < 4; ++i) {
        int top = 282 + i * 76;
        draw_panel(app->frame_dc, 82, top, 455, top + 58, app->menu_selection == i);
        draw_text(app->frame_dc, app->body_font,
            app->menu_selection == i ? RGB(255, 221, 139) : RGB(226, 220, 211),
            entries[i], 105, top + 3, 430, top + 55,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    draw_text(app->frame_dc, app->small_font, RGB(158, 151, 143),
        L"НАТИВНАЯ СБОРКА • HOPEYOURISE",
        86, 604, 465, 632, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    draw_footer(app, L"↑/↓ — выбор     ENTER — подтвердить     ESC — выход");
}

static void draw_room_list(RwDesktopApp *app, int x, int y, int row_height, int show_details)
{
    unsigned room;
    for (room = 0u; room < RW_CAMPAIGN_ROOM_COUNT; ++room) {
        int top = y + (int)room * row_height;
        int unlocked = (app->campaign.unlocked_rooms_mask & (uint8_t)(1u << room)) != 0u;
        int cleared = (app->campaign.cleared_rooms_mask & (uint8_t)(1u << room)) != 0u;
        wchar_t row[128];
        const wchar_t *state = cleared != 0 ? L"  ✓" : (unlocked != 0 ? L"  ОТКРЫТО" : L"  ЗАКРЫТО");
        (void)swprintf(row, sizeof(row) / sizeof(row[0]), L"%u. %ls%ls",
            room + 1u, kRoomNames[room], state);
        draw_panel(app->frame_dc, x, top, x + 495, top + row_height - 7,
            app->room_selection == (int)room);
        draw_text(app->frame_dc, app->body_font,
            unlocked != 0 ? RGB(226, 220, 211) : RGB(118, 116, 116),
            row, x + 18, top + 2, x + 478, top + row_height - 10,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    if (show_details != 0 && app->room_selection >= 0 &&
        app->room_selection < (int)RW_CAMPAIGN_ROOM_COUNT) {
        unsigned selected = (unsigned)app->room_selection;
        const RwRoomDefinition *definition = rw_campaign_room_definition((RwRoomId)selected);
        if (definition != NULL) {
            RECT panel = { 770, 140, 1215, 485 };
            draw_panel(app->frame_dc, panel.left, panel.top, panel.right, panel.bottom, 0);
            draw_text(app->frame_dc, app->subtitle_font, RGB(242, 207, 133),
                kGuardianNames[selected], 795, 168, 1190, 218,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            draw_text(app->frame_dc, app->body_font, RGB(226, 220, 211),
                kRoomNames[selected], 795, 228, 1190, 270,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            draw_text(app->frame_dc, app->small_font, RGB(192, 184, 170),
                L"ЗАДАЧА", 795, 294, 1190, 322, DT_LEFT | DT_SINGLELINE);
            draw_text(app->frame_dc, app->body_font, RGB(224, 218, 207),
                L"Прочитать замах хранителя, выбрать момент защиты и нанести ответный удар.",
                795, 326, 1185, 398, DT_LEFT | DT_WORDBREAK);
            draw_text(app->frame_dc, app->small_font, RGB(232, 184, 81),
                (app->campaign.unlocked_rooms_mask & (uint8_t)(1u << selected)) != 0u
                    ? L"ENTER — ВОЙТИ В ЧЕРТОГ"
                    : L"ЧЕРТОГ ОТКРОЕТСЯ ПОСЛЕ ПРЕДЫДУЩЕЙ ПЕЧАТИ",
                795, 425, 1190, 470, DT_LEFT | DT_WORDBREAK);
        }
    }
}

static void draw_hub(RwDesktopApp *app)
{
    wchar_t economy[128];
    draw_panel(app->frame_dc, 42, 40, 600, 655, 0);
    draw_text(app->frame_dc, app->subtitle_font, RGB(239, 228, 208),
        L"ПОСЛЕДНИЙ ОЧАГ", 72, 66, 565, 124,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    (void)swprintf(economy, sizeof(economy) / sizeof(economy[0]),
        L"Монеты: %lu     Известность: %lu",
        (unsigned long)app->campaign.coins,
        (unsigned long)app->campaign.renown);
    draw_text(app->frame_dc, app->body_font, RGB(232, 190, 100),
        economy, 76, 130, 555, 168, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    draw_text(app->frame_dc, app->small_font, RGB(194, 185, 170),
        L"ВЫБЕРИТЕ СЛЕДУЮЩИЙ ЧЕРТОГ", 76, 184, 555, 212,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    draw_room_list(app, 72, 222, 53, 0);
    draw_panel(app->frame_dc, 640, 40, 1235, 655, 0);
    draw_text(app->frame_dc, app->subtitle_font, RGB(239, 228, 208),
        L"ПОДГОТОВКА К ПОХОДУ", 680, 74, 1192, 120,
        DT_LEFT | DT_SINGLELINE);
    draw_text(app->frame_dc, app->body_font, RGB(221, 214, 199),
        L"B  — кузня: улучшить оружие и броню\nM  — торговец: купить зелья\nA  — архив: записи о хранителях\nR  — передохнуть у очага\nI  — снаряжение\nTAB — карта чертогов",
        684, 148, 1180, 360, DT_LEFT | DT_WORDBREAK);
    draw_text(app->frame_dc, app->small_font, RGB(232, 184, 81),
        L"ПЕЧАТИ", 684, 405, 1160, 432, DT_LEFT | DT_SINGLELINE);
    draw_text(app->frame_dc, app->body_font, RGB(226, 220, 211),
        L"Соберите семь печатей. Последние врата откроются после шести побед.",
        684, 438, 1175, 500, DT_LEFT | DT_WORDBREAK);
    draw_footer(app, L"↑/↓ — чертог     ENTER — начать бой     B/M/A — службы     ESC — меню");
}

static void draw_room_map(RwDesktopApp *app)
{
    draw_panel(app->frame_dc, 42, 40, 640, 655, 0);
    draw_text(app->frame_dc, app->title_font, RGB(239, 228, 208),
        L"КАРТА ЧЕРТОГОВ", 72, 65, 590, 125,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    draw_room_list(app, 72, 146, 68, 1);
    draw_footer(app, L"ENTER — войти в открытый чертог     ESC / TAB — назад");
}

static void draw_combat_hud(RwDesktopApp *app)
{
    wchar_t health_text[96];
    wchar_t boss_health[96];
    wchar_t attack_text[128];
    uint32_t player_max = app->duel.player_max_health;
    uint32_t boss_max = app->duel.boss_max_health;
    unsigned phase = app->duel.phase <= RW_PHASE_LAST_WARDEN ? app->duel.phase : 0u;
    unsigned room = app->campaign.current_room < RW_CAMPAIGN_ROOM_COUNT
        ? app->campaign.current_room : 0u;
    (void)swprintf(health_text, sizeof(health_text) / sizeof(health_text[0]),
        L"ХРАНИТЕЛЬ ПЕЧАТИ  %lu / %lu",
        (unsigned long)app->duel.player_health, (unsigned long)player_max);
    (void)swprintf(boss_health, sizeof(boss_health) / sizeof(boss_health[0]),
        L"%ls  %lu / %lu",
        kGuardianNames[room], (unsigned long)app->duel.boss_health,
        (unsigned long)boss_max);

    draw_panel(app->frame_dc, 24, 22, 465, 126, 0);
    draw_text(app->frame_dc, app->small_font, RGB(231, 222, 207),
        health_text, 44, 35, 444, 64, DT_LEFT | DT_SINGLELINE);
    draw_bar(app->frame_dc, 44, 76, 392, 24, app->duel.player_health,
        player_max, RGB(161, 48, 47));

    draw_panel(app->frame_dc, 660, 22, 1256, 126, 0);
    draw_text(app->frame_dc, app->small_font, RGB(241, 226, 204),
        boss_health, 682, 34, 1234, 64, DT_LEFT | DT_SINGLELINE);
    draw_bar(app->frame_dc, 682, 76, 552, 24, app->duel.boss_health,
        boss_max, RGB(154, 42, 48));
    draw_text(app->frame_dc, app->small_font, RGB(230, 190, 108),
        phase < 4u ? kPhaseNames[phase] : L"—",
        682, 101, 1234, 122, DT_LEFT | DT_SINGLELINE);

    if (app->duel.boss_mode == RW_BOSS_TELEGRAPH) {
        (void)swprintf(attack_text, sizeof(attack_text) / sizeof(attack_text[0]),
            L"ТЕЛЕГРАФ: %hs  •  %u мс",
            rw_attack_name((RwBossAttack)app->duel.boss_attack),
            (unsigned)((uint32_t)app->duel.telegraph_remaining * 1000u / RW_TICK_RATE_HZ));
        draw_panel(app->frame_dc, 390, 145, 890, 202, 1);
        draw_text(app->frame_dc, app->body_font, RGB(255, 220, 142),
            L"ПРИГОТОВЬТЕСЬ К УДАРУ", 410, 154, 870, 181,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        draw_text(app->frame_dc, app->small_font, RGB(236, 228, 213),
            attack_text, 410, 182, 870, 198, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else if (app->duel.counter_available != 0u) {
        draw_panel(app->frame_dc, 390, 145, 890, 197, 1);
        draw_text(app->frame_dc, app->body_font, RGB(255, 220, 142),
            L"ОТВЕТНЫЙ УДАР ОТКРЫТ — F", 410, 151, 870, 191,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    draw_panel(app->frame_dc, 24, 604, 1256, 700, 0);
    draw_text(app->frame_dc, app->small_font, RGB(222, 214, 199),
        L"J / ЛКМ — удар    K / ПКМ — парирование    Q — уклонение    E — разворот",
        44, 616, 1235, 641, DT_LEFT | DT_SINGLELINE);
    draw_text(app->frame_dc, app->small_font, RGB(222, 214, 199),
        L"SHIFT — сдвиг Разлома    F — контрудар    R — зелье    ESC — пауза",
        44, 646, 1235, 672, DT_LEFT | DT_SINGLELINE);
    if (app->status_ticks > 0u && app->status[0] != L'\0') {
        draw_text(app->frame_dc, app->small_font, RGB(255, 208, 113),
            app->status, 44, 678, 1235, 698, DT_LEFT | DT_SINGLELINE);
    }
}

static void draw_pause(RwDesktopApp *app)
{
    draw_panel(app->frame_dc, 370, 140, 910, 590, 0);
    draw_text(app->frame_dc, app->title_font, RGB(241, 229, 209),
        L"ПАУЗА", 410, 182, 870, 242, DT_CENTER | DT_SINGLELINE);
    draw_text(app->frame_dc, app->body_font, RGB(229, 218, 196),
        L"ENTER — продолжить\nI — снаряжение\nH — вернуться в Последний Очаг",
        445, 292, 840, 430, DT_CENTER | DT_WORDBREAK);
    draw_footer(app, L"Игра приостановлена. Состояние дуэли сохранено.");
}

static void draw_inventory(RwDesktopApp *app)
{
    wchar_t line[160];
    draw_panel(app->frame_dc, 250, 70, 1030, 650, 0);
    draw_text(app->frame_dc, app->title_font, RGB(241, 229, 209),
        app->inventory_service == RW_HUB_BLACKSMITH ? L"КУЗНЯ" :
        app->inventory_service == RW_HUB_MERCHANT ? L"ТОРГОВЕЦ" : L"СНАРЯЖЕНИЕ",
        300, 94, 980, 152, DT_CENTER | DT_SINGLELINE);
    (void)swprintf(line, sizeof(line) / sizeof(line[0]),
        L"Монеты: %lu     Зелья: %u",
        (unsigned long)app->campaign.coins, (unsigned)app->campaign.potions);
    draw_text(app->frame_dc, app->body_font, RGB(232, 190, 100),
        line, 310, 160, 970, 198, DT_CENTER | DT_SINGLELINE);

    if (app->inventory_service == RW_HUB_BLACKSMITH) {
        (void)swprintf(line, sizeof(line) / sizeof(line[0]),
            L"Оружие хранителя  •  уровень %u / %u",
            (unsigned)app->campaign.weapon_level, RW_CAMPAIGN_MAX_UPGRADE_LEVEL);
        draw_panel(app->frame_dc, 330, 230, 950, 305, app->inventory_selection == 0);
        draw_text(app->frame_dc, app->body_font, RGB(230, 220, 205),
            line, 360, 240, 920, 292, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        (void)swprintf(line, sizeof(line) / sizeof(line[0]),
            L"Броня  •  уровень %u / %u",
            (unsigned)app->campaign.armor_level, RW_CAMPAIGN_MAX_UPGRADE_LEVEL);
        draw_panel(app->frame_dc, 330, 325, 950, 400, app->inventory_selection == 1);
        draw_text(app->frame_dc, app->body_font, RGB(230, 220, 205),
            line, 360, 335, 920, 388, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        draw_text(app->frame_dc, app->small_font, RGB(188, 178, 162),
            L"ENTER — улучшить выбранную часть экипировки",
            360, 432, 920, 468, DT_LEFT | DT_SINGLELINE);
    } else if (app->inventory_service == RW_HUB_MERCHANT) {
        draw_panel(app->frame_dc, 330, 240, 950, 360, 1);
        draw_text(app->frame_dc, app->body_font, RGB(230, 220, 205),
            L"Лечебное зелье  •  +300 здоровья  •  30 монет",
            360, 256, 920, 340, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        draw_text(app->frame_dc, app->small_font, RGB(188, 178, 162),
            L"ENTER — купить зелье",
            360, 390, 920, 430, DT_CENTER | DT_SINGLELINE);
    } else {
        draw_panel(app->frame_dc, 330, 240, 950, 430, 0);
        draw_text(app->frame_dc, app->body_font, RGB(230, 220, 205),
            L"Оружие, броня и припасы хранителя.\n\nУлучшения доступны в кузне и у торговца Последнего Очагa.",
            365, 262, 915, 408, DT_CENTER | DT_WORDBREAK);
    }
    draw_footer(app, app->inventory_origin == RW_SCREEN_COMBAT
        ? L"ESC — вернуться к дуэли"
        : L"↑/↓ — выбор     ENTER — купить     ESC — вернуться в очаг");
}

static unsigned count_bits_u8(uint8_t value)
{
    unsigned count = 0u;
    while (value != 0u) {
        count += (unsigned)(value & 1u);
        value = (uint8_t)(value >> 1u);
    }
    return count;
}

static void draw_room_clear(RwDesktopApp *app)
{
    unsigned room = app->campaign.current_room < RW_CAMPAIGN_ROOM_COUNT
        ? app->campaign.current_room : 0u;
    const RwRoomDefinition *definition = rw_campaign_room_definition((RwRoomId)room);
    wchar_t reward[128];
    draw_panel(app->frame_dc, 320, 112, 960, 596, 1);
    draw_text(app->frame_dc, app->subtitle_font, RGB(255, 222, 142),
        L"ХРАНИТЕЛЬ ПОВЕРЖЕН", 360, 158, 920, 216,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    draw_text(app->frame_dc, app->subtitle_font, RGB(239, 229, 212),
        kGuardianNames[room], 360, 240, 920, 288,
        DT_CENTER | DT_SINGLELINE);
    if (definition != NULL) {
        (void)swprintf(reward, sizeof(reward) / sizeof(reward[0]),
            L"Награда: %lu монет   •   Печати: %u / %u",
            (unsigned long)definition->coin_reward,
            (unsigned)count_bits_u8(app->campaign.sigils_mask),
            RW_CAMPAIGN_ROOM_COUNT);
    } else {
        lstrcpynW(reward, L"Печать получена", (int)(sizeof(reward) / sizeof(reward[0])));
    }
    draw_text(app->frame_dc, app->body_font, RGB(231, 202, 136),
        reward, 380, 326, 900, 372, DT_CENTER | DT_SINGLELINE);
    draw_text(app->frame_dc, app->body_font, RGB(218, 211, 198),
        L"Враг отступил. Путь к следующему чертогу открыт.",
        370, 384, 910, 492, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
    draw_footer(app, L"ENTER — вернуться в Последний Очаг");
}

static void draw_player_down(RwDesktopApp *app)
{
    draw_panel(app->frame_dc, 350, 150, 930, 575, 1);
    draw_text(app->frame_dc, app->title_font, RGB(230, 205, 190),
        L"ХРАНИТЕЛЬ ПАЛ", 390, 190, 890, 252,
        DT_CENTER | DT_SINGLELINE);
    draw_text(app->frame_dc, app->body_font, RGB(221, 211, 197),
        L"Последний Очаг всё ещё ждёт.\nВернитесь, отдохните и попробуйте снова.",
        420, 292, 860, 396, DT_CENTER | DT_WORDBREAK);
    draw_footer(app, L"ENTER — вернуться в очаг     R — попытаться отдохнуть");
}

static void draw_ending(RwDesktopApp *app)
{
    draw_panel(app->frame_dc, 250, 120, 1030, 600, 1);
    draw_text(app->frame_dc, app->title_font, RGB(255, 225, 151),
        L"РАЗЛОМ ЗАПЕЧАТАН", 300, 174, 980, 244,
        DT_CENTER | DT_SINGLELINE);
    draw_text(app->frame_dc, app->body_font, RGB(240, 229, 210),
        L"СЕМЬ ПЕЧАТЕЙ. ОДИН ПОСЛЕДНИЙ СТРАЖ.", 300, 268, 980, 312,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    draw_text(app->frame_dc, app->body_font, RGB(221, 212, 196),
        L"Хранитель освобождён от древней клятвы.\nРазлом затихает, а Последний Очаг снова наполнен голосами.",
        320, 350, 960, 494, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
    draw_footer(app, L"ENTER — вернуться в Последний Очаг");
}

static void draw_controls(RwDesktopApp *app)
{
    draw_panel(app->frame_dc, 270, 70, 1010, 650, 0);
    draw_text(app->frame_dc, app->title_font, RGB(241, 229, 209),
        L"УПРАВЛЕНИЕ", 320, 95, 960, 156, DT_CENTER | DT_SINGLELINE);
    draw_text(app->frame_dc, app->body_font, RGB(226, 217, 201),
        L"J / ЛКМ — удар\nK / ПКМ — парирование\nQ — уклонение\nE — разворот\nЛЕВЫЙ SHIFT — сдвиг Разлома\nF — контрудар\nR — лечебное зелье\nW / A / S / D — смещение стойки\nI — снаряжение\nTAB — карта чертогов\nESC — пауза / назад",
        360, 190, 920, 590, DT_LEFT | DT_WORDBREAK);
    draw_footer(app, L"ESC — назад в главное меню");
}

static void draw_overlay(RwDesktopApp *app)
{
    HDC dc = app->frame_dc;
    switch (app->screen) {
    case RW_SCREEN_MENU:
        draw_menu(app);
        break;
    case RW_SCREEN_HUB:
        draw_hub(app);
        break;
    case RW_SCREEN_ROOM_MAP:
        draw_room_map(app);
        break;
    case RW_SCREEN_COMBAT:
        if (app->duel_ready != 0) draw_combat_hud(app);
        break;
    case RW_SCREEN_PAUSE:
        if (app->duel_ready != 0) draw_combat_hud(app);
        draw_pause(app);
        break;
    case RW_SCREEN_INVENTORY:
        if (app->inventory_origin == RW_SCREEN_COMBAT && app->duel_ready != 0)
            draw_combat_hud(app);
        draw_inventory(app);
        break;
    case RW_SCREEN_ROOM_CLEAR:
        draw_room_clear(app);
        break;
    case RW_SCREEN_PLAYER_DOWN:
        draw_player_down(app);
        break;
    case RW_SCREEN_ENDING:
        draw_ending(app);
        break;
    case RW_SCREEN_CONTROLS:
        draw_controls(app);
        break;
    default:
        draw_text(dc, app->body_font, RGB(255, 255, 255),
            L"Неизвестный экран", 40, 40, 500, 90, DT_LEFT | DT_SINGLELINE);
        break;
    }
}

static int screen_world(RwDesktopApp *app, uint8_t *room_id, const RwState **duel_state)
{
    *duel_state = NULL;
    switch (app->screen) {
    case RW_SCREEN_MENU:
    case RW_SCREEN_CONTROLS:
        *room_id = RW_WORLD_MAIN_MENU;
        return 1;
    case RW_SCREEN_HUB:
    case RW_SCREEN_ROOM_MAP:
        *room_id = RW_WORLD_HOME_HUB;
        return 1;
    case RW_SCREEN_INVENTORY:
        if (app->inventory_origin == RW_SCREEN_COMBAT && app->duel_ready != 0 &&
            app->campaign.current_room < RW_CAMPAIGN_ROOM_COUNT) {
            *room_id = app->campaign.current_room;
            *duel_state = &app->duel;
        } else {
            *room_id = RW_WORLD_HOME_HUB;
        }
        return 1;
    case RW_SCREEN_ENDING:
        *room_id = RW_WORLD_ENDING_SCREEN;
        return 1;
    case RW_SCREEN_COMBAT:
    case RW_SCREEN_PAUSE:
    case RW_SCREEN_ROOM_CLEAR:
    case RW_SCREEN_PLAYER_DOWN:
        if (app->campaign.current_room >= RW_CAMPAIGN_ROOM_COUNT || app->duel_ready == 0)
            return 0;
        *room_id = app->campaign.current_room;
        *duel_state = &app->duel;
        return 1;
    default:
        return 0;
    }
}

static int render_frame(RwDesktopApp *app)
{
    uint8_t room_id;
    const RwState *duel_state;
    RwWorldRenderStatus status;
    const RwArtCatalog *art = app->art_ready != 0 ? &app->art_catalog : NULL;
    const RwWorldVisualAssets *assets = app->world_assets_ready != 0
        ? &app->visual_assets : NULL;

    if (screen_world(app, &room_id, &duel_state) == 0) return 0;
    status = rw_hyr_world_render_with_assets(
        app->render_target,
        room_id,
        duel_state,
        app->simulation_tick,
        art,
        assets,
        &app->render_state);
    if (status != RW_WORLD_RENDER_OK) {
        HBRUSH brush = CreateSolidBrush(RGB(20, 10, 16));
        RECT rect = { 0, 0, (LONG)RW_FRAME_WIDTH, (LONG)RW_FRAME_HEIGHT };
        if (brush != NULL) {
            (void)FillRect(app->frame_dc, &rect, brush);
            (void)DeleteObject(brush);
        }
        draw_text(app->frame_dc, app->title_font, RGB(245, 225, 210),
            L"ОШИБКА РЕНДЕРЕРА", 80, 80, 900, 150, DT_LEFT | DT_SINGLELINE);
        draw_text(app->frame_dc, app->body_font, RGB(235, 220, 202),
            L"Не удалось построить кадр HopeYouRise.",
            84, 168, 1000, 220, DT_LEFT | DT_SINGLELINE);
        return 0;
    }
    draw_overlay(app);
    return 1;
}

static void begin_room(RwDesktopApp *app, RwRoomId room)
{
    RwCampaignStatus status;
    if (app == NULL) return;
    status = rw_campaign_enter_room(&app->campaign, room);
    if (status != RW_CAMPAIGN_OK) {
        set_status_from_utf8(app, rw_campaign_status_name(status));
        return;
    }
    status = rw_campaign_start_duel(&app->campaign, &app->duel);
    if (status != RW_CAMPAIGN_OK) {
        (void)rw_campaign_return_to_hub(&app->campaign);
        set_status_from_utf8(app, rw_campaign_status_name(status));
        return;
    }
    app->duel_config = rw_campaign_duel_config(&app->campaign);
    app->duel_ready = 1;
    app->simulation_tick = app->duel.tick;
    app->screen = RW_SCREEN_COMBAT;
    app->inventory_service = -1;
    ZeroMemory(&app->render_state, sizeof(app->render_state));
    set_status(app, L"Дуэль началась. Читайте телеграфы и берегите момент контрудара.");
}

static void return_to_hub(RwDesktopApp *app)
{
    RwCampaignStatus status;
    if (app == NULL) return;
    if (app->campaign.in_hub == 0u) {
        status = rw_campaign_return_to_hub(&app->campaign);
        if (status != RW_CAMPAIGN_OK) {
            set_status_from_utf8(app, rw_campaign_status_name(status));
            return;
        }
    }
    app->screen = RW_SCREEN_HUB;
    app->duel_ready = 0;
    app->inventory_service = -1;
    if (app->campaign.campaign_complete != 0u)
        set_status(app, L"Все семь печатей собраны. Последние врата закрыты.");
}

static void open_inventory(RwDesktopApp *app, int service)
{
    app->inventory_origin = app->screen;
    app->inventory_service = service;
    app->inventory_selection = 0;
    if (app->campaign.in_hub != 0u && service >= 0 &&
        service < (int)RW_HUB_SERVICE_COUNT) {
        RwCampaignStatus status = rw_campaign_open_service(
            &app->campaign, (RwHubService)service);
        if (status != RW_CAMPAIGN_OK) {
            set_status_from_utf8(app, rw_campaign_status_name(status));
            return;
        }
    }
    app->screen = RW_SCREEN_INVENTORY;
}

static void purchase_selected(RwDesktopApp *app)
{
    RwCampaignStatus status;
    if (app->campaign.in_hub == 0u || app->inventory_service < 0) {
        set_status(app, L"Покупки доступны только в Последнем Очаге.");
        return;
    }
    if (app->inventory_service == RW_HUB_BLACKSMITH) {
        status = rw_campaign_purchase_upgrade(&app->campaign,
            app->inventory_selection == 0 ? RW_UPGRADE_WEAPON : RW_UPGRADE_ARMOR);
    } else if (app->inventory_service == RW_HUB_MERCHANT) {
        status = rw_campaign_purchase_upgrade(&app->campaign, RW_UPGRADE_POTION);
    } else {
        set_status(app, L"В архиве доступны только записи и заметки.");
        return;
    }
    if (status == RW_CAMPAIGN_OK) set_status(app, L"Покупка завершена.");
    else set_status_from_utf8(app, rw_campaign_status_name(status));
}

static void use_potion(RwDesktopApp *app)
{
    uint32_t restored = 0u;
    RwCampaignStatus status = rw_campaign_use_potion(
        &app->campaign, &app->duel, &restored);
    if (status == RW_CAMPAIGN_OK) {
        wchar_t message[96];
        (void)swprintf(message, sizeof(message) / sizeof(message[0]),
            L"Здоровье восстановлено на %lu.", (unsigned long)restored);
        set_status(app, message);
    } else {
        set_status_from_utf8(app, rw_campaign_status_name(status));
    }
}

static void submit_action(RwDesktopApp *app, RwAction action, RwShiftKind shift)
{
    RwStatus status;
    if (app->screen != RW_SCREEN_COMBAT || app->duel_ready == 0) return;
    status = rw_submit_action(&app->duel, action, shift);
    if (status != RW_OK) set_status(app, L"Действие не принято: очередь ввода занята.");
}

static void simulation_tick(RwDesktopApp *app)
{
    RwStatus duel_status;
    RwCampaignStatus campaign_status;
    if (app->screen != RW_SCREEN_COMBAT || app->duel_ready == 0) return;

    duel_status = rw_step(&app->duel, &app->duel_config);
    if (duel_status != RW_OK) {
        set_status(app, L"Ошибка состояния дуэли. Бой приостановлен.");
        app->screen = RW_SCREEN_PAUSE;
        return;
    }
    app->simulation_tick = app->duel.tick;
    campaign_status = rw_campaign_sync_duel(&app->campaign, &app->duel);
    if (campaign_status != RW_CAMPAIGN_OK) {
        set_status_from_utf8(app, rw_campaign_status_name(campaign_status));
        app->screen = RW_SCREEN_PAUSE;
        return;
    }

    if (app->duel.boss_mode == RW_BOSS_DEFEATED && app->duel.boss_health == 0u) {
        campaign_status = rw_campaign_report_duel(&app->campaign, &app->duel);
        if (campaign_status == RW_CAMPAIGN_OK) {
            app->screen = app->campaign.campaign_complete != 0u
                ? RW_SCREEN_ENDING : RW_SCREEN_ROOM_CLEAR;
            set_status(app, L"Печать получена.");
        } else {
            set_status_from_utf8(app, rw_campaign_status_name(campaign_status));
            app->screen = RW_SCREEN_PAUSE;
        }
    } else if (app->duel.player_health == 0u) {
        app->screen = RW_SCREEN_PLAYER_DOWN;
        set_status(app, L"Вы повержены. Вернитесь в очаг, чтобы восстановиться.");
    }
    if (app->status_ticks > 0u) --app->status_ticks;
}

static void handle_combat_key(RwDesktopApp *app, WPARAM key)
{
    switch (key) {
    case 'J':
        submit_action(app, RW_ACTION_STRIKE, RW_SHIFT_NONE);
        break;
    case 'K':
        submit_action(app, RW_ACTION_PARRY, RW_SHIFT_NONE);
        break;
    case 'Q':
        submit_action(app, RW_ACTION_SHIFT, RW_SHIFT_SLIP);
        break;
    case 'E':
        submit_action(app, RW_ACTION_SHIFT, RW_SHIFT_PIVOT);
        break;
    case VK_SHIFT:
        submit_action(app, RW_ACTION_SHIFT, RW_SHIFT_RIFT);
        break;
    case 'F':
        submit_action(app, RW_ACTION_COUNTER, RW_SHIFT_NONE);
        break;
    case 'W':
        submit_action(app, RW_ACTION_SPACING_FORWARD, RW_SHIFT_NONE);
        break;
    case 'A':
        submit_action(app, RW_ACTION_SPACING_LEFT, RW_SHIFT_NONE);
        break;
    case 'S':
        submit_action(app, RW_ACTION_SPACING_BACK, RW_SHIFT_NONE);
        break;
    case 'D':
        submit_action(app, RW_ACTION_SPACING_RIGHT, RW_SHIFT_NONE);
        break;
    case 'R':
        use_potion(app);
        break;
    case 'I':
        open_inventory(app, -1);
        break;
    case VK_ESCAPE:
        app->screen = RW_SCREEN_PAUSE;
        break;
    default:
        break;
    }
}

static void handle_key(RwDesktopApp *app, WPARAM key)
{
    if (app == NULL) return;
    if (key == VK_F12) {
        (void)render_frame(app);
        if (ensure_directory_recursive(L"screenshots") != 0 &&
            write_bmp_file(app, L"screenshots\\latest.bmp") != 0) {
            set_status(app, L"Кадр сохранён: screenshots\\latest.bmp");
        } else {
            set_status(app, L"Не удалось сохранить кадр.");
        }
        return;
    }

    if (app->screen == RW_SCREEN_COMBAT) {
        handle_combat_key(app, key);
        return;
    }

    if (app->screen == RW_SCREEN_MENU) {
        if (key == VK_UP && app->menu_selection > 0) --app->menu_selection;
        else if (key == VK_DOWN && app->menu_selection < 3) ++app->menu_selection;
        else if (key == VK_RETURN) {
            if (app->menu_selection == 0) {
                (void)rw_campaign_init(&app->campaign);
                app->room_selection = 0;
                app->screen = RW_SCREEN_HUB;
            } else if (app->menu_selection == 1) {
                app->screen = RW_SCREEN_HUB;
            } else if (app->menu_selection == 2) {
                app->screen = RW_SCREEN_CONTROLS;
            } else if (app->menu_selection == 3) {
                PostMessageW(app->window, WM_CLOSE, 0u, 0);
            }
        } else if (key == VK_ESCAPE) {
            PostMessageW(app->window, WM_CLOSE, 0u, 0);
        }
        return;
    }

    if (app->screen == RW_SCREEN_CONTROLS) {
        if (key == VK_ESCAPE || key == VK_RETURN) app->screen = RW_SCREEN_MENU;
        return;
    }

    if (app->screen == RW_SCREEN_HUB || app->screen == RW_SCREEN_ROOM_MAP) {
        if (key == VK_UP && app->room_selection > 0) --app->room_selection;
        else if (key == VK_DOWN && app->room_selection < (int)RW_CAMPAIGN_ROOM_COUNT - 1)
            ++app->room_selection;
        else if (key == VK_RETURN && app->room_selection >= 0 &&
            app->room_selection < (int)RW_CAMPAIGN_ROOM_COUNT) {
            begin_room(app, (RwRoomId)app->room_selection);
        } else if (key == VK_TAB) {
            app->screen = app->screen == RW_SCREEN_ROOM_MAP
                ? RW_SCREEN_HUB : RW_SCREEN_ROOM_MAP;
        } else if (key == 'B') {
            open_inventory(app, RW_HUB_BLACKSMITH);
        } else if (key == 'M') {
            open_inventory(app, RW_HUB_MERCHANT);
        } else if (key == 'A') {
            open_inventory(app, RW_HUB_ARCHIVE);
        } else if (key == 'I') {
            open_inventory(app, -1);
        } else if (key == 'R') {
            RwCampaignStatus status = rw_campaign_rest(&app->campaign);
            if (status == RW_CAMPAIGN_OK) set_status(app, L"Вы отдохнули. Здоровье восстановлено.");
            else set_status_from_utf8(app, rw_campaign_status_name(status));
        } else if (key == VK_ESCAPE) {
            app->screen = RW_SCREEN_MENU;
        }
        return;
    }

    if (app->screen == RW_SCREEN_INVENTORY) {
        if (key == VK_UP && app->inventory_selection > 0) --app->inventory_selection;
        else if (key == VK_DOWN && app->inventory_selection < 1) ++app->inventory_selection;
        else if (key == VK_RETURN) purchase_selected(app);
        else if (key == VK_ESCAPE) {
            app->screen = app->inventory_origin;
            app->inventory_service = -1;
        }
        return;
    }

    if (app->screen == RW_SCREEN_PAUSE) {
        if (key == VK_ESCAPE || key == VK_RETURN) app->screen = RW_SCREEN_COMBAT;
        else if (key == 'I') open_inventory(app, -1);
        else if (key == 'H') return_to_hub(app);
        return;
    }

    if (app->screen == RW_SCREEN_ROOM_CLEAR || app->screen == RW_SCREEN_PLAYER_DOWN ||
        app->screen == RW_SCREEN_ENDING) {
        if (key == 'R' && app->screen == RW_SCREEN_PLAYER_DOWN) {
            return_to_hub(app);
            if (rw_campaign_rest(&app->campaign) == RW_CAMPAIGN_OK)
                set_status(app, L"Здоровье восстановлено. Вы готовы к новой попытке.");
        } else if (key == VK_RETURN || key == VK_ESCAPE) {
            return_to_hub(app);
        }
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    RwDesktopApp *app = (RwDesktopApp *)GetWindowLongPtrW(window, GWLP_USERDATA);
    switch (message) {
    case WM_NCCREATE: {
        CREATESTRUCTW *create = (CREATESTRUCTW *)lparam;
        app = (RwDesktopApp *)create->lpCreateParams;
        (void)SetWindowLongPtrW(window, GWLP_USERDATA, (LONG_PTR)app);
        if (app != NULL) app->window = window;
        return TRUE;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        RECT client;
        if (app != NULL && app->frame_dc != NULL && GetClientRect(window, &client) != 0) {
            (void)SetStretchBltMode(dc, COLORONCOLOR);
            (void)StretchBlt(dc, 0, 0, client.right, client.bottom,
                app->frame_dc, 0, 0, (int)RW_FRAME_WIDTH, (int)RW_FRAME_HEIGHT, SRCCOPY);
        }
        EndPaint(window, &paint);
        return 0;
    }
    case WM_KEYDOWN:
        if ((lparam & (LPARAM)(1u << 30u)) == 0) {
            if (app != NULL) handle_key(app, wparam);
            if (app != NULL) (void)InvalidateRect(window, NULL, FALSE);
        }
        return 0;
    case WM_LBUTTONDOWN:
        if (app != NULL && app->screen == RW_SCREEN_COMBAT)
            submit_action(app, RW_ACTION_STRIKE, RW_SHIFT_NONE);
        if (app != NULL) (void)InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_RBUTTONDOWN:
        if (app != NULL && app->screen == RW_SCREEN_COMBAT)
            submit_action(app, RW_ACTION_PARRY, RW_SHIFT_NONE);
        if (app != NULL) (void)InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        if (app != NULL) app->running = 0;
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(window, message, wparam, lparam);
    }
}

static int register_window_class(HINSTANCE instance)
{
    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = RW_WINDOW_CLASS;
    wc.hIconSm = wc.hIcon;
    if (RegisterClassExW(&wc) == 0u && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return 0;
    return 1;
}

static int run_interactive(HINSTANCE instance)
{
    RwDesktopApp app;
    WNDCLASSW unused_class;
    RECT window_rect = { 0, 0, (LONG)RW_FRAME_WIDTH, (LONG)RW_FRAME_HEIGHT };
    DWORD style = WS_OVERLAPPEDWINDOW;
    LARGE_INTEGER frequency;
    LARGE_INTEGER last_counter;
    LARGE_INTEGER last_render;
    uint64_t accumulator = 0u;
    uint64_t tick_threshold;
    uint64_t render_threshold;
    MSG message;

    ZeroMemory(&unused_class, sizeof(unused_class));
    if (!initialize_desktop_app(&app)) {
        MessageBoxW(NULL, L"Не удалось создать графическую поверхность RIFT WARDEN.",
            L"RIFT WARDEN", MB_OK | MB_ICONERROR);
        destroy_desktop_app(&app);
        return 1;
    }
    app.instance = instance;
    if (!register_window_class(instance)) {
        destroy_desktop_app(&app);
        return 1;
    }
    (void)AdjustWindowRect(&window_rect, style, FALSE);
    app.window = CreateWindowExW(0, RW_WINDOW_CLASS, L"RIFT WARDEN — The Seven Seals of the Last Hearth",
        style, CW_USEDEFAULT, CW_USEDEFAULT,
        window_rect.right - window_rect.left, window_rect.bottom - window_rect.top,
        NULL, NULL, instance, &app);
    if (app.window == NULL) {
        destroy_desktop_app(&app);
        return 1;
    }
    app.running = 1;
    ShowWindow(app.window, SW_SHOW);
    UpdateWindow(app.window);

    if (QueryPerformanceFrequency(&frequency) == 0 ||
        QueryPerformanceCounter(&last_counter) == 0) {
        DestroyWindow(app.window);
        destroy_desktop_app(&app);
        return 1;
    }
    last_render = last_counter;
    tick_threshold = (uint64_t)frequency.QuadPart / RW_TICK_RATE_HZ;
    if (tick_threshold == 0u) tick_threshold = 1u;
    render_threshold = (uint64_t)frequency.QuadPart / 60u;
    if (render_threshold == 0u) render_threshold = 1u;

    while (app.running != 0) {
        while (PeekMessageW(&message, NULL, 0u, 0u, PM_REMOVE) != 0) {
            if (message.message == WM_QUIT) {
                app.running = 0;
                break;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (app.running == 0) break;

        {
            LARGE_INTEGER now;
            uint64_t delta;
            if (QueryPerformanceCounter(&now) == 0) break;
            delta = (uint64_t)(now.QuadPart - last_counter.QuadPart);
            last_counter = now;
            if (delta > (uint64_t)frequency.QuadPart / 4u)
                delta = (uint64_t)frequency.QuadPart / 4u;
            accumulator += delta;
            while (accumulator >= tick_threshold) {
                simulation_tick(&app);
                accumulator -= tick_threshold;
            }
            if ((uint64_t)(now.QuadPart - last_render.QuadPart) >= render_threshold) {
                (void)render_frame(&app);
                (void)InvalidateRect(app.window, NULL, FALSE);
                last_render = now;
            }
        }
        Sleep(1u);
    }

    destroy_desktop_app(&app);
    return 0;
}

static void reset_campaign(RwDesktopApp *app)
{
    (void)rw_campaign_init(&app->campaign);
    app->duel_ready = 0;
    app->simulation_tick = 0u;
    app->room_selection = 0;
    app->inventory_selection = 0;
    app->inventory_service = -1;
    ZeroMemory(&app->duel, sizeof(app->duel));
    ZeroMemory(&app->render_state, sizeof(app->render_state));
}

static int prepare_combat_fixture(RwDesktopApp *app, int victory)
{
    unsigned tick;
    reset_campaign(app);
    if (rw_campaign_enter_room(&app->campaign, RW_ROOM_BELLFOUNDRY) != RW_CAMPAIGN_OK ||
        rw_campaign_start_duel(&app->campaign, &app->duel) != RW_CAMPAIGN_OK)
        return 0;
    app->duel_config = rw_campaign_duel_config(&app->campaign);
    app->duel_ready = 1;
    app->screen = RW_SCREEN_COMBAT;
    app->simulation_tick = 0u;
    for (tick = 0u; tick < 180u; ++tick) {
        if (tick == 42u || tick == 96u || tick == 144u)
            (void)rw_submit_action(&app->duel, RW_ACTION_STRIKE, RW_SHIFT_NONE);
        if (rw_step(&app->duel, &app->duel_config) != RW_OK) return 0;
        app->simulation_tick = app->duel.tick;
        if (rw_campaign_sync_duel(&app->campaign, &app->duel) != RW_CAMPAIGN_OK) return 0;
        if (app->duel.player_health == 0u || app->duel.boss_mode == RW_BOSS_DEFEATED) break;
    }
    if (victory != 0) {
        app->duel.boss_health = 0u;
        app->duel.boss_mode = RW_BOSS_DEFEATED;
        if (rw_campaign_report_duel(&app->campaign, &app->duel) != RW_CAMPAIGN_OK)
            return 0;
        app->screen = RW_SCREEN_ROOM_CLEAR;
    }
    return 1;
}

static int seed_complete_campaign(RwDesktopApp *app)
{
    unsigned room;
    reset_campaign(app);
    app->campaign.unlocked_rooms_mask = RW_CAMPAIGN_ALL_ROOMS_MASK;
    app->campaign.cleared_rooms_mask = RW_CAMPAIGN_ALL_ROOMS_MASK;
    app->campaign.sigils_mask = RW_CAMPAIGN_ALL_ROOMS_MASK;
    app->campaign.campaign_complete = 1u;
    app->campaign.coins = 1375u;
    app->campaign.renown = 1600u;
    for (room = 0u; room < RW_CAMPAIGN_ROOM_COUNT; ++room)
        app->campaign.room_victories[room] = 1u;
    return rw_campaign_validate(&app->campaign) == RW_CAMPAIGN_OK;
}

static void write_u16le(uint8_t *destination, uint16_t value)
{
    destination[0] = (uint8_t)value;
    destination[1] = (uint8_t)(value >> 8u);
}

static void write_u32le(uint8_t *destination, uint32_t value)
{
    destination[0] = (uint8_t)value;
    destination[1] = (uint8_t)(value >> 8u);
    destination[2] = (uint8_t)(value >> 16u);
    destination[3] = (uint8_t)(value >> 24u);
}

static int write_bmp_file(const RwDesktopApp *app, const wchar_t *path)
{
    uint8_t header[54];
    uint32_t image_bytes = (uint32_t)RW_FRAME_BYTES;
    uint32_t file_bytes = 54u + image_bytes;
    FILE *file;
    int ok;
    if (app == NULL || app->pixels == NULL || path == NULL) return 0;

    ZeroMemory(header, sizeof(header));
    header[0] = (uint8_t)'B';
    header[1] = (uint8_t)'M';
    write_u32le(&header[2], file_bytes);
    write_u32le(&header[10], 54u);
    write_u32le(&header[14], 40u);
    write_u32le(&header[18], RW_FRAME_WIDTH);
    write_u32le(&header[22], (uint32_t)(-(int32_t)RW_FRAME_HEIGHT));
    write_u16le(&header[26], 1u);
    write_u16le(&header[28], 32u);
    write_u32le(&header[30], BI_RGB);
    write_u32le(&header[34], image_bytes);

#ifdef _MSC_VER
    if (_wfopen_s(&file, path, L"wb") != 0) file = NULL;
#else
    file = _wfopen(path, L"wb");
#endif
    if (file == NULL) return 0;
    ok = fwrite(header, 1u, sizeof(header), file) == sizeof(header) &&
        fwrite(app->pixels, 1u, (size_t)image_bytes, file) == (size_t)image_bytes;
    if (fclose(file) != 0) ok = 0;
    return ok;
}

static int ensure_directory_recursive(const wchar_t *path)
{
    wchar_t buffer[MAX_PATH];
    size_t length;
    size_t index = 1u;
    if (path == NULL || path[0] == L'\\0') return 0;
    lstrcpynW(buffer, path, MAX_PATH);
    length = wcslen(buffer);
    if (length == 0u || length >= MAX_PATH) return 0;

    /* Do not try to create a drive root such as "D:". */
    if (length >= 3u && buffer[1] == L':' &&
        (buffer[2] == L'\\' || buffer[2] == L'/')) {
        index = 3u;
    } else if (length >= 2u && buffer[0] == L'\\\\' && buffer[1] == L'\\\\') {
        /* Keep the UNC server/share root intact. */
        index = 2u;
        while (index < length && buffer[index] != L'\\' && buffer[index] != L'/')
            ++index;
        if (index < length) ++index;
        while (index < length && buffer[index] != L'\\' && buffer[index] != L'/')
            ++index;
        if (index < length) ++index;
    }

    for (; index < length; ++index) {
        if (buffer[index] == L'\\' || buffer[index] == L'/') {
            wchar_t saved = buffer[index];
            buffer[index] = L'\\0';
            if (buffer[0] != L'\\0' && CreateDirectoryW(buffer, NULL) == 0 &&
                GetLastError() != ERROR_ALREADY_EXISTS) return 0;
            buffer[index] = saved;
        }
    }
    if (CreateDirectoryW(buffer, NULL) == 0 && GetLastError() != ERROR_ALREADY_EXISTS)
        return 0;
    return 1;
}

static int capture_one(RwDesktopApp *app, const wchar_t *directory, const wchar_t *filename)
{
    wchar_t path[MAX_PATH];
    int count;
    count = _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%ls\\%ls", directory, filename);
    if (count < 0) return 0;
    if (render_frame(app) == 0) return 0;
    if (app->window != NULL) {
        (void)InvalidateRect(app->window, NULL, FALSE);
        UpdateWindow(app->window);
    }
    (void)GdiFlush();
    return write_bmp_file(app, path);
}

static int run_capture_all(RwDesktopApp *app, const wchar_t *directory)
{
    static const struct {
        const wchar_t *file;
        const char *screen;
    } captures[] = {
        { L"01_main_menu.bmp", "main_menu" },
        { L"02_last_hearth.bmp", "last_hearth" },
        { L"03_room_map.bmp", "room_map" },
        { L"04_combat_arena.bmp", "combat_arena" },
        { L"05_pause.bmp", "pause" },
        { L"06_inventory.bmp", "inventory" },
        { L"07_room_clear.bmp", "room_clear" },
        { L"08_campaign_ending.bmp", "campaign_ending" }
    };
    wchar_t manifest_path[MAX_PATH];
    FILE *manifest;
    size_t index;

    if (ensure_directory_recursive(directory) == 0) return 0;
    for (index = 0u; index < sizeof(captures) / sizeof(captures[0]); ++index) {
        reset_campaign(app);
        switch (index) {
        case 0u:
            app->screen = RW_SCREEN_MENU;
            app->menu_selection = 0;
            break;
        case 1u:
            app->screen = RW_SCREEN_HUB;
            break;
        case 2u:
            app->screen = RW_SCREEN_ROOM_MAP;
            app->room_selection = 3;
            break;
        case 3u:
            if (prepare_combat_fixture(app, 0) == 0) return 0;
            break;
        case 4u:
            if (prepare_combat_fixture(app, 0) == 0) return 0;
            app->screen = RW_SCREEN_PAUSE;
            break;
        case 5u:
            app->screen = RW_SCREEN_HUB;
            if (rw_campaign_open_service(&app->campaign, RW_HUB_BLACKSMITH) != RW_CAMPAIGN_OK)
                return 0;
            app->inventory_origin = RW_SCREEN_HUB;
            app->inventory_service = RW_HUB_BLACKSMITH;
            app->screen = RW_SCREEN_INVENTORY;
            app->inventory_selection = 0;
            break;
        case 6u:
            if (prepare_combat_fixture(app, 1) == 0) return 0;
            break;
        case 7u:
            if (seed_complete_campaign(app) == 0) return 0;
            app->screen = RW_SCREEN_ENDING;
            break;
        default:
            return 0;
        }
        ZeroMemory(&app->render_state, sizeof(app->render_state));
        if (capture_one(app, directory, captures[index].file) == 0) return 0;
    }

    (void)_snwprintf_s(manifest_path, MAX_PATH, _TRUNCATE,
        L"%ls\\capture_manifest.json", directory);
#ifdef _MSC_VER
    if (_wfopen_s(&manifest, manifest_path, L"wb") != 0) manifest = NULL;
#else
    manifest = _wfopen(manifest_path, L"wb");
#endif
    if (manifest == NULL) return 0;
    (void)fprintf(manifest,
        "{\n"
        "  \"schema\": \"rift-warden.capture.v1\",\n"
        "  \"build_sha\": \"%s\",\n"
        "  \"renderer\": \"HopeYouRise software 3D + native GDI compositor\",\n"
        "  \"capture_mode\": \"native Win32 window; deterministic runtime screen-state fixtures\",\n"
        "  \"world_assets_ready\": %s,\n"
        "  \"runtime_art_ready\": %s,\n"
        "  \"width\": %u,\n"
        "  \"height\": %u,\n"
        "  \"bits_per_pixel\": 32,\n"
        "  \"captures\": [\n",
        RW_BUILD_GIT_SHA,
        app->world_assets_ready != 0 ? "true" : "false",
        app->art_ready != 0 ? "true" : "false",
        RW_FRAME_WIDTH, RW_FRAME_HEIGHT);
    for (index = 0u; index < sizeof(captures) / sizeof(captures[0]); ++index) {
        (void)fprintf(manifest,
            "    { \"screen\": \"%s\", \"file\": \"%ls\", \"width\": %u, \"height\": %u }%s\n",
            captures[index].screen, captures[index].file,
            RW_FRAME_WIDTH, RW_FRAME_HEIGHT,
            index + 1u == sizeof(captures) / sizeof(captures[0]) ? "" : ",");
    }
    (void)fprintf(manifest, "  ]\n}\n");
    if (fclose(manifest) != 0) return 0;
    return 1;
}

static int run_self_test(RwDesktopApp *app)
{
    unsigned tick;
    if (rw_campaign_validate(&app->campaign) != RW_CAMPAIGN_OK) return 0;
    if (rw_campaign_enter_room(&app->campaign, RW_ROOM_ASH_ORCHARD) != RW_CAMPAIGN_ROOM_LOCKED)
        return 0;
    if (rw_campaign_enter_room(&app->campaign, RW_ROOM_BELLFOUNDRY) != RW_CAMPAIGN_OK)
        return 0;
    if (rw_campaign_start_duel(&app->campaign, &app->duel) != RW_CAMPAIGN_OK)
        return 0;
    app->duel_config = rw_campaign_duel_config(&app->campaign);
    app->duel_ready = 1;
    if (rw_submit_action(&app->duel, RW_ACTION_STRIKE, RW_SHIFT_NONE) != RW_OK)
        return 0;
    for (tick = 0u; tick < RW_TICK_RATE_HZ; ++tick) {
        if (rw_step(&app->duel, &app->duel_config) != RW_OK) return 0;
        if (rw_campaign_sync_duel(&app->campaign, &app->duel) != RW_CAMPAIGN_OK)
            return 0;
    }
    if (app->duel.tick != RW_TICK_RATE_HZ || rw_validate_state(&app->duel) != RW_OK)
        return 0;
    app->screen = RW_SCREEN_COMBAT;
    app->simulation_tick = app->duel.tick;
    if (render_frame(app) == 0) return 0;
    app->screen = RW_SCREEN_HUB;
    app->duel_ready = 0;
    if (render_frame(app) == 0) return 0;
    return 1;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show_command)
{
    int argc = 0;
    LPWSTR *argv;
    int result = 0;
    RwDesktopApp app;
    (void)previous;
    (void)command_line;
    (void)show_command;

    argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv != NULL && argc >= 2 && wcscmp(argv[1], L"--self-test") == 0) {
        if (!initialize_desktop_app(&app)) {
            destroy_desktop_app(&app);
            result = 1;
        } else {
            result = run_self_test(&app) != 0 ? 0 : 2;
            destroy_desktop_app(&app);
        }
    } else if (argv != NULL && argc >= 3 && wcscmp(argv[1], L"--capture-all") == 0) {
        if (!initialize_desktop_app(&app)) {
            destroy_desktop_app(&app);
            result = 1;
        } else {
            RECT window_rect = { 0, 0, (LONG)RW_FRAME_WIDTH, (LONG)RW_FRAME_HEIGHT };
            DWORD style = WS_OVERLAPPEDWINDOW;
            app.instance = instance;
            if (register_window_class(instance) == 0) {
                result = 4;
            } else {
                (void)AdjustWindowRect(&window_rect, style, FALSE);
                app.window = CreateWindowExW(0, RW_WINDOW_CLASS,
                    L"RIFT WARDEN — Native Frame Capture",
                    style, CW_USEDEFAULT, CW_USEDEFAULT,
                    window_rect.right - window_rect.left,
                    window_rect.bottom - window_rect.top,
                    NULL, NULL, instance, &app);
                if (app.window == NULL) {
                    result = 5;
                } else {
                    ShowWindow(app.window, SW_SHOW);
                    UpdateWindow(app.window);
                    result = run_capture_all(&app, argv[2]) != 0 ? 0 : 3;
                    DestroyWindow(app.window);
                    app.window = NULL;
                }
            }
            destroy_desktop_app(&app);
        }
    } else {
        result = run_interactive(instance);
    }
    if (argv != NULL) LocalFree(argv);
    return result;
}
