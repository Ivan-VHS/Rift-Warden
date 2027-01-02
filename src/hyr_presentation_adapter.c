#include "rift_warden/hyr_presentation_adapter.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

#define RW_HYR_PARTICLE_BURST_MAX 24u
#define RW_HYR_Q16(value) ((int32_t)(value))

static uint32_t darken_argb(uint32_t color)
{
    const uint32_t alpha = color & UINT32_C(0xff000000);
    const uint32_t red = ((color >> 16u) & 255u) * 3u / 5u;
    const uint32_t green = ((color >> 8u) & 255u) * 3u / 5u;
    const uint32_t blue = (color & 255u) * 3u / 5u;
    return alpha | (red << 16u) | (green << 8u) | blue;
}

static int surface_valid(HyrRenderSurface surface)
{
    size_t pixels;
    if (surface.pixels == NULL || surface.width == 0u || surface.height == 0u ||
        surface.width > HYR_RENDER_MAX_DIMENSION ||
        surface.height > HYR_RENDER_MAX_DIMENSION ||
        surface.pitch_pixels < surface.width) {
        return 0;
    }
    if ((size_t)surface.pitch_pixels > SIZE_MAX / (size_t)surface.height)
        return 0;
    pixels = (size_t)surface.pitch_pixels * (size_t)surface.height;
    return pixels <= surface.buffer_bytes / sizeof(uint32_t);
}

static int rect_inside(
    HyrRenderSurface surface,
    int32_t x,
    int32_t y,
    int32_t width,
    int32_t height)
{
    const int64_t right = (int64_t)x + width;
    const int64_t bottom = (int64_t)y + height;
    return x >= 0 && y >= 0 && width > 0 && height > 0 &&
        right <= (int64_t)surface.width &&
        bottom <= (int64_t)surface.height;
}

static HyrRenderStatus draw_line(
    HyrRenderSurface surface,
    int32_t x0,
    int32_t y0,
    int32_t x1,
    int32_t y1,
    uint32_t color)
{
    const Hyr2DPointQ8 a = {x0 * 256, y0 * 256};
    const Hyr2DPointQ8 b = {x1 * 256, y1 * 256};
    return hyr2d_line_aa(&surface, a, b, color);
}

static HyrRenderStatus draw_glyph(
    HyrRenderSurface surface,
    const RwHyrOverlayLayout *layout,
    const RwPresentationFrame *frame)
{
    const int32_t x = layout->tell_center_x;
    const int32_t y = layout->tell_center_y;
    const int32_t r = layout->tell_radius;
    const int32_t half = r / 2;
    const int32_t quarter = r / 4;
    HyrRenderStatus status = HYR_RENDER_OK;

#define RW_DRAW_SEG(ax, ay, bx, by) do { \
    status = draw_line(surface, (ax), (ay), (bx), (by), frame->telegraph_argb); \
    if (status != HYR_RENDER_OK) return status; \
} while (0)

    switch ((RwVisualGlyph)frame->telegraph_glyph) {
    case RW_VISUAL_GLYPH_HIGH_ARC:
        RW_DRAW_SEG(x - r, y + quarter, x - half, y - quarter);
        RW_DRAW_SEG(x - half, y - quarter, x, y - half);
        RW_DRAW_SEG(x, y - half, x + half, y - quarter);
        RW_DRAW_SEG(x + half, y - quarter, x + r, y + quarter);
        break;
    case RW_VISUAL_GLYPH_THRUST_LINE:
        RW_DRAW_SEG(x, y - r, x, y + r);
        RW_DRAW_SEG(x, y + r, x - quarter, y + half);
        RW_DRAW_SEG(x, y + r, x + quarter, y + half);
        break;
    case RW_VISUAL_GLYPH_SWEEP_ARC:
        RW_DRAW_SEG(x - r, y, x - (r * 3) / 4, y - half);
        RW_DRAW_SEG(x - (r * 3) / 4, y - half, x - quarter, y - (r * 3) / 4);
        RW_DRAW_SEG(x - quarter, y - (r * 3) / 4, x + quarter, y - (r * 3) / 4);
        RW_DRAW_SEG(x + quarter, y - (r * 3) / 4, x + (r * 3) / 4, y - half);
        RW_DRAW_SEG(x + (r * 3) / 4, y - half, x + r, y);
        break;
    case RW_VISUAL_GLYPH_RIFT_PROJECTILE:
        RW_DRAW_SEG(x, y - r, x + half, y);
        RW_DRAW_SEG(x + half, y, x, y + r);
        RW_DRAW_SEG(x, y + r, x - half, y);
        RW_DRAW_SEG(x - half, y, x, y - r);
        RW_DRAW_SEG(x - r, y, x - half, y);
        break;
    case RW_VISUAL_GLYPH_VOID_MARK:
        RW_DRAW_SEG(x - half, y - half, x + half, y + half);
        RW_DRAW_SEG(x - half, y + half, x + half, y - half);
        RW_DRAW_SEG(x, y - r, x, y + r);
        RW_DRAW_SEG(x - r, y, x + r, y);
        break;
    case RW_VISUAL_GLYPH_BAIT_SEAL:
        RW_DRAW_SEG(x, y - r, x + r, y);
        RW_DRAW_SEG(x + r, y, x, y + r);
        RW_DRAW_SEG(x, y + r, x - r, y);
        RW_DRAW_SEG(x - r, y, x, y - r);
        RW_DRAW_SEG(x - quarter, y, x + quarter, y);
        break;
    case RW_VISUAL_GLYPH_NONE:
    default:
        return HYR_RENDER_OK;
    }

    /* The lower marker brightens as the attack enters a defense window. */
    if (frame->tell_intensity_permille >= 740u) {
        RW_DRAW_SEG(x - half, y + r + 5, x + half, y + r + 5);
    }
#undef RW_DRAW_SEG
    return status;
}

static uint32_t particle_count_for_cues(uint32_t cues)
{
    if ((cues & (RW_CUE_WARDEN_DEFEATED | RW_CUE_PLAYER_DEFEATED |
                 RW_CUE_PHASE_TRANSITION)) != 0u) return 24u;
    if ((cues & RW_CUE_COUNTER) != 0u) return 18u;
    if ((cues & (RW_CUE_PERFECT_PARRY | RW_CUE_PERFECT_SHIFT)) != 0u) return 14u;
    if ((cues & (RW_CUE_PLAYER_IMPACT | RW_CUE_WARDEN_IMPACT)) != 0u) return 10u;
    if ((cues & (RW_CUE_RAGE_AWAKENED | RW_CUE_ECHO_AFTERIMAGE)) != 0u) return 8u;
    return 0u;
}

static uint32_t particle_color_for_cues(
    uint32_t cues,
    const RwPresentationFrame *frame)
{
    if ((cues & RW_CUE_PLAYER_IMPACT) != 0u) return UINT32_C(0xffffc27e);
    if ((cues & RW_CUE_COUNTER) != 0u) return UINT32_C(0xffffedbd);
    if ((cues & (RW_CUE_PERFECT_PARRY | RW_CUE_PERFECT_SHIFT)) != 0u)
        return UINT32_C(0xfff5e7c8);
    if ((cues & (RW_CUE_PHASE_TRANSITION | RW_CUE_WARDEN_DEFEATED |
                 RW_CUE_RAGE_AWAKENED | RW_CUE_ECHO_AFTERIMAGE)) != 0u)
        return frame->telegraph_argb;
    return frame->impact_argb;
}

RwHyrPresentationStatus rw_hyr_presentation_apply(
    const RwPresentationFrame *frame,
    const RwHyrPresentationContext *context)
{
    if (frame == NULL || context == NULL ||
        rw_presentation_validate(frame) != RW_PRESENTATION_OK ||
        (context->camera == NULL && context->particles == NULL)) {
        return RW_HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    if (frame->camera_shake_permille != 0u && context->camera != NULL) {
        const int64_t amplitude = ((int64_t)RW_Q16_ONE *
            frame->camera_shake_permille) / 10000;
        uint64_t seed = context->effect_seed ^ frame->tick ^
            ((uint64_t)frame->cue_mask * UINT64_C(0x9e3779b97f4a7c15));
        const uint64_t stable_seed = seed == 0u ? UINT64_C(0x57415244454e) : seed;
        if (hyr_camera_rig_shake(
                context->camera,
                (int32_t)amplitude,
                frame->camera_shake_ticks,
                stable_seed) != HYR_CAMERA_OK) {
            return RW_HYR_PRESENTATION_ENGINE_ERROR;
        }
    }

    if (context->particles != NULL && frame->reduced_motion == 0u) {
        const uint32_t count = particle_count_for_cues(frame->cue_mask);
        if (count != 0u && count <= RW_HYR_PARTICLE_BURST_MAX) {
            HyrParticleConfig config;
            memset(&config, 0, sizeof(config));
            config.origin_x_q16 = context->impact_screen_x_q16;
            config.origin_y_q16 = context->impact_screen_y_q16;
            config.origin_jitter_x_q16 = RW_Q16_ONE / 14;
            config.origin_jitter_y_q16 = RW_Q16_ONE / 14;
            config.velocity_x_min_q16 = -RW_Q16_ONE / 3;
            config.velocity_x_max_q16 = RW_Q16_ONE / 3;
            config.velocity_y_min_q16 = -RW_Q16_ONE / 2;
            config.velocity_y_max_q16 = RW_Q16_ONE / 5;
            config.gravity_y_q16 = RW_Q16_ONE / 5;
            config.size_min_q16 = RW_Q16_ONE / 90;
            config.size_max_q16 = RW_Q16_ONE / 28;
            config.lifetime_min_ticks = 8u;
            config.lifetime_max_ticks = 22u;
            config.color_argb = particle_color_for_cues(frame->cue_mask, frame);
            config.layer = 20;
            if (hyr_particles_emit(context->particles, &config, count) != HYR_PARTICLE_OK)
                return RW_HYR_PRESENTATION_ENGINE_ERROR;
        }
    }

    return RW_HYR_PRESENTATION_OK;
}

RwHyrPresentationStatus rw_hyr_presentation_draw_overlay(
    HyrRenderSurface surface,
    const RwHyrOverlayLayout *layout,
    const RwPresentationFrame *frame)
{
    HyrRenderStatus status;
    uint32_t boss_width;
    uint32_t player_width;
    Hyr2DRect boss_background;
    Hyr2DRect player_background;

    if (!surface_valid(surface) || layout == NULL || frame == NULL ||
        rw_presentation_validate(frame) != RW_PRESENTATION_OK ||
        !rect_inside(surface, layout->boss_bar_x, layout->boss_bar_y,
            layout->boss_bar_width, layout->boss_bar_height) ||
        !rect_inside(surface, layout->player_bar_x, layout->player_bar_y,
            layout->player_bar_width, layout->player_bar_height) ||
        layout->tell_radius < 4 ||
        layout->tell_center_x - layout->tell_radius < 0 ||
        layout->tell_center_y - layout->tell_radius < 0 ||
        layout->tell_center_x + layout->tell_radius >= (int32_t)surface.width ||
        layout->tell_center_y + layout->tell_radius + 6 >= (int32_t)surface.height) {
        return RW_HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    boss_background = (Hyr2DRect){
        layout->boss_bar_x, layout->boss_bar_y,
        layout->boss_bar_width, layout->boss_bar_height
    };
    player_background = (Hyr2DRect){
        layout->player_bar_x, layout->player_bar_y,
        layout->player_bar_width, layout->player_bar_height
    };

    status = hyr2d_fill_gradient_v(
        surface, boss_background, UINT32_C(0xff30313a), UINT32_C(0xff12131a));
    if (status != HYR_RENDER_OK) return RW_HYR_PRESENTATION_ENGINE_ERROR;
    status = hyr2d_fill_gradient_v(
        surface, player_background, UINT32_C(0xff30313a), UINT32_C(0xff12131a));
    if (status != HYR_RENDER_OK) return RW_HYR_PRESENTATION_ENGINE_ERROR;

    boss_width = (uint32_t)(((uint64_t)(uint32_t)layout->boss_bar_width *
        frame->boss_health_permille) / 1000u);
    player_width = (uint32_t)(((uint64_t)(uint32_t)layout->player_bar_width *
        frame->player_health_permille) / 1000u);

    if (boss_width != 0u) {
        const Hyr2DRect fill = {
            layout->boss_bar_x, layout->boss_bar_y,
            (int32_t)boss_width, layout->boss_bar_height
        };
        status = hyr2d_fill_gradient_v(
            surface, fill, frame->boss_bar_argb, darken_argb(frame->boss_bar_argb));
        if (status != HYR_RENDER_OK) return RW_HYR_PRESENTATION_ENGINE_ERROR;
    }
    if (player_width != 0u) {
        const Hyr2DRect fill = {
            layout->player_bar_x, layout->player_bar_y,
            (int32_t)player_width, layout->player_bar_height
        };
        status = hyr2d_fill_gradient_v(
            surface, fill, frame->player_bar_argb, darken_argb(frame->player_bar_argb));
        if (status != HYR_RENDER_OK) return RW_HYR_PRESENTATION_ENGINE_ERROR;
    }

    status = draw_glyph(surface, layout, frame);
    return status == HYR_RENDER_OK
        ? RW_HYR_PRESENTATION_OK : RW_HYR_PRESENTATION_ENGINE_ERROR;
}
