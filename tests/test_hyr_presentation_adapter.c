#include "rift_warden/hyr_presentation_adapter.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_overlay_and_effect_adapters(void)
{
    RwConfig config = rw_default_config();
    RwState state;
    RwPresentationFrame frame;
    RwHyrOverlayLayout layout = {
        60, 10, 200, 8,
        12, 154, 72, 8,
        160, 94, 20
    };
    uint32_t pixels[320u * 180u];
    HyrRenderSurface surface = {
        pixels, sizeof(pixels), 320u, 180u, 320u
    };
    HyrCameraRig camera;
    HyrParticleSystem particles;
    uint32_t ring_color[320u * 180u];
    uint32_t ring_depth[320u * 180u];
    Hyr3DTarget ring_target = {
        ring_color, ring_depth, sizeof(ring_color), sizeof(ring_depth),
        320u, 180u, 320u
    };
    const RwHyrRiftRing ring = {160, 90, 22, 30, UINT32_C(0x00800000)};
    RwHyrPresentationContext context;
    uint32_t guard = 0u;

    assert(rw_init(&state, &config) == RW_OK);
    assert(rw_step(&state, &config) == RW_OK);
    assert(rw_presentation_build(&state, &config, NULL, &frame) == RW_PRESENTATION_OK);
    assert(frame.telegraph_glyph == RW_VISUAL_GLYPH_HIGH_ARC);

    memset(pixels, 0, sizeof(pixels));
    assert(rw_hyr_presentation_draw_overlay(surface, &layout, &frame) ==
        RW_HYR_PRESENTATION_OK);
    assert(pixels[10u * 320u + 60u] != 0u);
    {
        size_t lit = 0u;
        for (uint32_t y = 70u; y < 112u; ++y) {
            for (uint32_t x = 130u; x < 190u; ++x)
                if (pixels[(size_t)y * 320u + x] != 0u) ++lit;
        }
        assert(lit > 0u);
    }

    assert(hyr_camera_rig_init(
        &camera, 320 * RW_Q16_ONE, 180 * RW_Q16_ONE, RW_Q16_ONE) == HYR_CAMERA_OK);
    assert(hyr_particles_init(&particles, RW_TICK_RATE_HZ, UINT64_C(0x57415244454e)) ==
        HYR_PARTICLE_OK);

    while (state.player_health == state.player_max_health && guard < 300u) {
        assert(rw_step(&state, &config) == RW_OK);
        ++guard;
    }
    assert(guard < 300u);
    assert(rw_presentation_build(&state, &config, NULL, &frame) == RW_PRESENTATION_OK);

    memset(&context, 0, sizeof(context));
    context.camera = &camera;
    context.particles = &particles;
    context.impact_screen_x_q16 = 160 * RW_Q16_ONE;
    context.impact_screen_y_q16 = 90 * RW_Q16_ONE;
    context.effect_seed = UINT64_C(0x5249465457415244);
    assert(rw_hyr_presentation_apply(&frame, &context) == RW_HYR_PRESENTATION_OK);
    assert(camera.shake_remaining_ticks > 0u);
    assert(particles.active_count > 0u);

    memset(ring_color, 0, sizeof(ring_color));
    memset(ring_depth, 0, sizeof(ring_depth));
    assert(rw_hyr_presentation_draw_rift_ring(ring_target, &ring, &frame) ==
        RW_HYR_PRESENTATION_OK);
    {
        size_t written = 0u;
        for (size_t i = 0u; i < 320u * 180u; ++i) {
            if (ring_depth[i] != 0u && ring_color[i] != 0u) ++written;
        }
        assert(written > 0u);
    }
}

int main(void)
{
    test_overlay_and_effect_adapters();
    puts("RIFT WARDEN HopeYouRise presentation tests: OK");
    return 0;
}
