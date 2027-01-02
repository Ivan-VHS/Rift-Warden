#include "rift_warden/presentation.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    enum { WIDTH = 320, HEIGHT = 180 };
    uint32_t color_a[WIDTH * HEIGHT];
    uint32_t color_b[WIDTH * HEIGHT];
    uint32_t depth_a[WIDTH * HEIGHT];
    uint32_t depth_b[WIDTH * HEIGHT];
    RwConfig config = rw_default_config();
    RwState state;
    Hyr3DTarget target_a = {
        color_a, depth_a, sizeof(color_a), sizeof(depth_a),
        WIDTH, HEIGHT, WIDTH
    };
    Hyr3DTarget target_b = {
        color_b, depth_b, sizeof(color_b), sizeof(depth_b),
        WIDTH, HEIGHT, WIDTH
    };
    RwPresentationOptions options = rw_presentation_default_options();
    uint64_t before_hash;
    size_t colored = 0u;
    size_t depth_written = 0u;

    assert(rw_init(&state, &config) == RW_OK);
    before_hash = rw_state_hash(&state);

    assert(rw_presentation_render(&state, target_a, &options) == RW_PRESENTATION_OK);
    assert(rw_state_hash(&state) == before_hash);

    assert(rw_presentation_render(&state, target_b, &options) == RW_PRESENTATION_OK);
    assert(memcmp(color_a, color_b, sizeof(color_a)) == 0);
    assert(memcmp(depth_a, depth_b, sizeof(depth_a)) == 0);
    assert(rw_state_hash(&state) == before_hash);

    for (size_t i = 0u; i < WIDTH * HEIGHT; ++i) {
        if (color_a[i] != UINT32_C(0xff111923)) ++colored;
        if (depth_a[i] != 0u) ++depth_written;
    }
    assert(colored > 1000u);
    assert(depth_written > 1000u);

    options.exposure = -1.0f;
    assert(rw_presentation_render(&state, target_a, &options) ==
           RW_PRESENTATION_INVALID_ARGUMENT);

    target_a.color_bytes = 4u;
    assert(rw_presentation_render(&state, target_a, NULL) ==
           RW_PRESENTATION_INVALID_ARGUMENT);
    assert(rw_state_hash(&state) == before_hash);

    puts("RIFT WARDEN 3D PRESENTATION TESTS: PASS");
    return 0;
}
