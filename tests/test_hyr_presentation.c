#include "rift_warden/hyr_presentation.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_duel_camera_is_presentation_only(void) {
    float view[16], projection[16], view_projection[16];
    Hyr3DVec4 player_clip, boss_clip;
    assert(rw_hyr_build_duel_camera(16.0f / 9.0f, view, projection) == HYR_RENDER_OK);
    assert(hyr3d_mat4_multiply(projection, view, view_projection) == HYR_RENDER_OK);

    assert(hyr3d_mat4_transform(view_projection,
        (Hyr3DVec4){0.0f, 0.0f, 0.0f, 1.0f}, &player_clip) == HYR_RENDER_OK);
    assert(hyr3d_mat4_transform(view_projection,
        (Hyr3DVec4){0.0f, 0.0f, -4.5f, 1.0f}, &boss_clip) == HYR_RENDER_OK);
    assert(player_clip.w > 0.0f && boss_clip.w > 0.0f);

    /* Both fixed duel anchors remain inside the cinematic view volume. */
    assert(fabsf(player_clip.x / player_clip.w) < 1.0f);
    assert(fabsf(player_clip.y / player_clip.w) < 1.0f);
    assert(fabsf(boss_clip.x / boss_clip.w) < 1.0f);
    assert(fabsf(boss_clip.y / boss_clip.w) < 1.0f);
    assert(player_clip.z / player_clip.w >= 0.0f &&
        player_clip.z / player_clip.w <= 1.0f);
    assert(boss_clip.z / boss_clip.w >= 0.0f &&
        boss_clip.z / boss_clip.w <= 1.0f);

    assert(rw_hyr_build_duel_camera(0.0f, view, projection) == HYR_RENDER_INVALID);
}

int main(void) {
    test_duel_camera_is_presentation_only();
    puts("RIFT WARDEN HopeYouRise presentation tests: OK");
    return 0;
}
