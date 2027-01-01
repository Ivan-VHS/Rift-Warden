#include "rift_warden/hyr_world_render.h"

#include "rift_warden/campaign.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct RwVec3 {
    float x;
    float y;
    float z;
} RwVec3;

typedef struct RwPalette {
    uint32_t sky_top;
    uint32_t sky_bottom;
    uint32_t floor;
    uint32_t wall;
    uint32_t trim;
    uint32_t accent;
    uint32_t glow;
} RwPalette;

static const RwPalette kPalettes[8] = {
    /* Home hub */
    { 0xFF171A22u, 0xFF43352Fu, 0xFF655545u, 0xFF55483Du, 0xFFA88758u, 0xFFBF9654u, 0xFFFFC66Au },
    /* Bellfoundry */
    { 0xFF131720u, 0xFF553A2Bu, 0xFF4F4B47u, 0xFF39383Au, 0xFF9A6A35u, 0xFFBA7B34u, 0xFFFFB957u },
    /* Ash Orchard */
    { 0xFF18151Au, 0xFF58353Au, 0xFF484047u, 0xFF403039u, 0xFF70504Au, 0xFF973F3Bu, 0xFFFF784Cu },
    /* Drowned Gallery */
    { 0xFF101B29u, 0xFF385B68u, 0xFF3B5961u, 0xFF344A55u, 0xFF75969Au, 0xFF4D8F9Au, 0xFF9BE5E8u },
    /* Tollkeeper's Causeway */
    { 0xFF171B28u, 0xFF394654u, 0xFF52544Fu, 0xFF41494Au, 0xFF7A705D, 0xFF9A7845u, 0xFFFFC66Au },
    /* Chapel of Knotted Vows */
    { 0xFF1C1621u, 0xFF4D3342u, 0xFF53464Au, 0xFF483B43u, 0xFF9C7774u, 0xFFB66A57u, 0xFFFFD28Eu },
    /* Crownless Court */
    { 0xFF141925u, 0xFF3C4050u, 0xFF4D4B4Du, 0xFF363946u, 0xFF8D7D70u, 0xFF8A3D49u, 0xFFFFB45Eu },
    /* The Last Gate */
    { 0xFF0D1020u, 0xFF29283F, 0xFF343342u, 0xFF292B3Au, 0xFF6D6680u, 0xFF6650A1u, 0xFFC2A8FFu }
};

static const uint32_t kAccentFrameIds[4] = { 0u, 1u, 2u, 1u };
static const uint32_t kAccentFrameEvents[4] = { 0u, 1u, 2u, 1u };
static const HyrAnimClip kAccentClip = {
    kAccentFrameIds,
    kAccentFrameEvents,
    4u,
    12u,
    (uint8_t)HYR_ANIM_LOOP,
    0u
};

static uint32_t shade_material(uint32_t argb, RwVec3 normal, float roughness, float metallic)
{
    const Hyr3DVec3 n = { normal.x, normal.y, normal.z };
    const Hyr3DVec3 view = { 0.0f, 0.7071f, 0.7071f };
    const Hyr3DVec3 light = { -0.4082f, 0.8165f, 0.4082f };
    const Hyr3DVec3 albedo = {
        (float)((argb >> 16u) & 0xFFu) / 255.0f,
        (float)((argb >> 8u) & 0xFFu) / 255.0f,
        (float)(argb & 0xFFu) / 255.0f
    };
    Hyr3DVec3 lit;
    uint32_t result = argb;
    if (hyr3d_ggx_lighting(n, view, light, albedo, roughness, metallic, &lit) == HYR_RENDER_OK) {
        (void)hyr3d_tonemap_aces(lit, 1.25f, &result);
    }
    return result;
}

static uint32_t depth_for(RwVec3 point)
{
    float normalized = 0.5f + (point.x + point.z) * 0.018f;
    if (normalized < 0.05f) normalized = 0.05f;
    if (normalized > 0.95f) normalized = 0.95f;
    return 1u + (uint32_t)(normalized * 16777214.0f);
}

static Hyr3DVertex project_vertex(Hyr3DTarget target, RwVec3 point, uint32_t color)
{
    const float smaller = (float)(target.width < target.height ? target.width : target.height);
    const float scale = smaller / 18.0f;
    const float screen_x = (float)target.width * 0.5f + (point.x - point.z) * 0.7071067f * scale;
    const float screen_y = (float)target.height * 0.72f + ((point.x + point.z) * 0.34f - point.y) * scale * 0.78f;
    Hyr3DVertex vertex;
    vertex.x_q8 = (int32_t)(screen_x * 256.0f);
    vertex.y_q8 = (int32_t)(screen_y * 256.0f);
    vertex.depth24 = depth_for(point);
    vertex.reciprocal_w = 1.0f;
    vertex.color_argb = color;
    return vertex;
}

static int draw_triangle(
    Hyr3DTarget target, RwVec3 a, RwVec3 b, RwVec3 c,
    uint32_t color, RwVec3 normal, float roughness, float metallic)
{
    const uint32_t material = shade_material(color, normal, roughness, metallic);
    const Hyr3DVertex va = project_vertex(target, a, material);
    const Hyr3DVertex vb = project_vertex(target, b, material);
    const Hyr3DVertex vc = project_vertex(target, c, material);
    return hyr3d_raster_triangle(target, va, vb, vc) == HYR_RENDER_OK;
}

static int draw_box(
    Hyr3DTarget target, float x, float y, float z,
    float hx, float hy, float hz, uint32_t color,
    float roughness, float metallic)
{
    static const uint8_t triangles[12][3] = {
        {0u,2u,1u},{0u,3u,2u}, {4u,5u,6u},{4u,6u,7u},
        {0u,4u,7u},{0u,7u,3u}, {1u,2u,6u},{1u,6u,5u},
        {0u,1u,5u},{0u,5u,4u}, {3u,7u,6u},{3u,6u,2u}
    };
    static const RwVec3 normals[6] = {
        {0.0f,0.0f,-1.0f},{0.0f,0.0f,1.0f},{-1.0f,0.0f,0.0f},
        {1.0f,0.0f,0.0f},{0.0f,-1.0f,0.0f},{0.0f,1.0f,0.0f}
    };
    RwVec3 v[8];
    unsigned face;
    unsigned tri;
    v[0]=(RwVec3){x-hx,y-hy,z-hz}; v[1]=(RwVec3){x+hx,y-hy,z-hz};
    v[2]=(RwVec3){x+hx,y+hy,z-hz}; v[3]=(RwVec3){x-hx,y+hy,z-hz};
    v[4]=(RwVec3){x-hx,y-hy,z+hz}; v[5]=(RwVec3){x+hx,y-hy,z+hz};
    v[6]=(RwVec3){x+hx,y+hy,z+hz}; v[7]=(RwVec3){x-hx,y+hy,z+hz};
    for (face = 0u; face < 6u; ++face) {
        for (tri = 0u; tri < 2u; ++tri) {
            const uint8_t *idx = triangles[face * 2u + tri];
            if (!draw_triangle(target, v[idx[0]], v[idx[1]], v[idx[2]],
                               color, normals[face], roughness, metallic)) return 0;
        }
    }
    return 1;
}

static int draw_flame(Hyr3DTarget target, float x, float y, float z, uint32_t glow, uint32_t frame)
{
    const float height = 0.16f + (float)frame * 0.055f;
    const float half = 0.08f + (float)frame * 0.012f;
    return draw_box(target, x, y + height, z, half, height, half, glow, 0.38f, 0.0f);
}

static int draw_arch(Hyr3DTarget target, const RwPalette *p)
{
    return draw_box(target, -5.4f, 3.0f, -4.0f, 0.55f, 3.0f, 0.55f, p->trim, 0.8f, 0.05f) &&
           draw_box(target,  5.4f, 3.0f, -4.0f, 0.55f, 3.0f, 0.55f, p->trim, 0.8f, 0.05f) &&
           draw_box(target,  0.0f, 6.0f, -4.0f, 5.9f, 0.55f, 0.65f, p->trim, 0.75f, 0.08f);
}

static int draw_hub(Hyr3DTarget target, const RwPalette *p, uint32_t frame)
{
    return draw_box(target, -4.2f, 1.2f, -2.9f, 1.1f, 1.15f, 0.55f, p->trim, 0.85f, 0.05f) &&
           draw_box(target, -4.2f, 0.6f, -2.25f, 0.55f, 0.45f, 0.12f, p->glow, 0.4f, 0.0f) &&
           draw_box(target,  0.1f, 0.75f, 0.9f, 1.55f, 0.75f, 0.9f, p->wall, 0.9f, 0.0f) &&
           draw_box(target,  0.1f, 1.55f, 0.9f, 1.65f, 0.1f, 1.0f, p->trim, 0.8f, 0.05f) &&
           draw_box(target,  4.5f, 0.65f, -1.8f, 1.1f, 0.65f, 0.9f, p->wall, 0.9f, 0.0f) &&
           draw_box(target,  4.5f, 1.42f, -1.8f, 1.2f, 0.12f, 1.0f, p->trim, 0.8f, 0.05f) &&
           draw_flame(target, -4.2f, 2.4f, -2.1f, p->glow, frame);
}

static int draw_bellfoundry(Hyr3DTarget target, const RwPalette *p, uint32_t frame)
{
    return draw_box(target, 0.0f, 4.0f, -2.7f, 1.25f, 1.0f, 1.0f, p->accent, 0.28f, 0.72f) &&
           draw_box(target, 0.0f, 5.7f, -2.7f, 0.22f, 0.85f, 0.22f, p->trim, 0.55f, 0.45f) &&
           draw_box(target, -3.6f, 2.2f, -3.7f, 0.55f, 2.2f, 0.55f, p->wall, 0.8f, 0.05f) &&
           draw_box(target,  3.6f, 2.2f, -3.7f, 0.55f, 2.2f, 0.55f, p->wall, 0.8f, 0.05f) &&
           draw_flame(target, -5.1f, 0.0f, -2.6f, p->glow, frame);
}

static int draw_ash_orchard(Hyr3DTarget target, const RwPalette *p, uint32_t frame)
{
    static const float tree_x[3] = {-3.7f, 0.0f, 3.8f};
    unsigned i;
    for (i=0u;i<3u;++i) {
        if (!draw_box(target, tree_x[i], 1.65f, -2.5f+(float)(i%2u), 0.34f, 1.65f, 0.34f, p->wall, 0.95f, 0.0f) ||
            !draw_box(target, tree_x[i], 3.35f, -2.5f+(float)(i%2u), 1.05f, 0.85f, 1.0f, p->accent, 0.92f, 0.0f)) return 0;
    }
    return draw_flame(target, 4.9f, 0.0f, 1.1f, p->glow, frame);
}

static int draw_drowned_gallery(Hyr3DTarget target, const RwPalette *p, uint32_t frame)
{
    return draw_box(target, -4.0f, 2.5f, -3.0f, 0.55f, 2.5f, 0.55f, p->trim, 0.18f, 0.22f) &&
           draw_box(target,  4.0f, 2.5f, -3.0f, 0.55f, 2.5f, 0.55f, p->trim, 0.18f, 0.22f) &&
           draw_box(target, -4.0f, 2.5f,  2.0f, 0.55f, 2.5f, 0.55f, p->trim, 0.18f, 0.22f) &&
           draw_box(target,  4.0f, 2.5f,  2.0f, 0.55f, 2.5f, 0.55f, p->trim, 0.18f, 0.22f) &&
           draw_box(target, 0.0f, 0.45f, -0.5f, 1.4f, 0.45f, 1.1f, p->accent, 0.22f, 0.28f) &&
           draw_flame(target, -5.0f, 0.0f, -3.0f, p->glow, frame);
}

static int draw_tollkeepers_causeway(Hyr3DTarget target, const RwPalette *p, uint32_t frame)
{
    return draw_box(target, -5.8f, 0.65f, 0.0f, 0.28f, 0.65f, 4.6f, p->trim, 0.85f, 0.0f) &&
           draw_box(target,  5.8f, 0.65f, 0.0f, 0.28f, 0.65f, 4.6f, p->trim, 0.85f, 0.0f) &&
           draw_box(target,  4.2f, 1.15f, -2.4f, 1.35f, 1.15f, 1.0f, p->wall, 0.9f, 0.0f) &&
           draw_box(target,  4.2f, 2.35f, -2.4f, 1.5f, 0.12f, 1.1f, p->accent, 0.8f, 0.05f) &&
           draw_flame(target, -5.7f, 1.1f, -2.8f, p->glow, frame);
}

static int draw_vows_chapel(Hyr3DTarget target, const RwPalette *p, uint32_t frame)
{
    return draw_box(target, 0.0f, 0.9f, -2.8f, 1.5f, 0.9f, 0.9f, p->trim, 0.75f, 0.05f) &&
           draw_box(target, -3.3f, 1.4f, 0.2f, 0.28f, 1.4f, 0.28f, p->wall, 0.85f, 0.0f) &&
           draw_box(target,  3.3f, 1.4f, 0.2f, 0.28f, 1.4f, 0.28f, p->wall, 0.85f, 0.0f) &&
           draw_flame(target, -1.8f, 0.0f, -1.3f, p->glow, frame) &&
           draw_flame(target,  1.8f, 0.0f, -1.3f, p->glow, frame);
}

static int draw_crownless_court(Hyr3DTarget target, const RwPalette *p, uint32_t frame)
{
    return draw_box(target, 0.0f, 0.75f, -3.0f, 1.8f, 0.75f, 0.9f, p->trim, 0.75f, 0.05f) &&
           draw_box(target, 0.0f, 2.0f, -3.0f, 1.0f, 1.25f, 0.55f, p->wall, 0.85f, 0.0f) &&
           draw_box(target, -4.7f, 2.2f, -3.9f, 0.45f, 2.2f, 0.45f, p->trim, 0.8f, 0.05f) &&
           draw_box(target,  4.7f, 2.2f, -3.9f, 0.45f, 2.2f, 0.45f, p->trim, 0.8f, 0.05f) &&
           draw_flame(target, -5.1f, 0.0f, -1.8f, p->glow, frame);
}

static int draw_last_gate(Hyr3DTarget target, const RwPalette *p, uint32_t frame)
{
    return draw_box(target, -2.7f, 3.0f, -3.3f, 0.32f, 3.0f, 0.42f, p->trim, 0.36f, 0.25f) &&
           draw_box(target,  2.7f, 3.0f, -3.3f, 0.32f, 3.0f, 0.42f, p->trim, 0.36f, 0.25f) &&
           draw_box(target, 0.0f, 5.9f, -3.3f, 3.0f, 0.32f, 0.48f, p->accent, 0.3f, 0.4f) &&
           draw_box(target, 0.0f, 2.9f, -3.55f, 1.7f, 2.6f, 0.12f, p->glow, 0.3f, 0.0f) &&
           draw_flame(target, -4.6f, 0.0f, -2.7f, p->glow, frame);
}

static int draw_scene_props(Hyr3DTarget target, uint8_t room_id, const RwPalette *p, uint32_t frame)
{
    if (room_id == RW_WORLD_HOME_HUB) return draw_hub(target, p, frame);
    switch ((RwRoomId)room_id) {
    case RW_ROOM_BELLFOUNDRY: return draw_bellfoundry(target, p, frame);
    case RW_ROOM_ASH_ORCHARD: return draw_ash_orchard(target, p, frame);
    case RW_ROOM_DROWNED_GALLERY: return draw_drowned_gallery(target, p, frame);
    case RW_ROOM_TOLLKEEPERS_CAUSEWAY: return draw_tollkeepers_causeway(target, p, frame);
    case RW_ROOM_KNOTTED_VOWS_CHAPEL: return draw_vows_chapel(target, p, frame);
    case RW_ROOM_CROWNLESS_COURT: return draw_crownless_court(target, p, frame);
    case RW_ROOM_LAST_GATE: return draw_last_gate(target, p, frame);
    default: return 0;
    }
}

static int draw_character(
    Hyr3DTarget target, const RwState *duel, int boss, uint8_t room_id)
{
    const float q15 = 1.0f / 32767.0f;
    const float root_x = boss != 0 ?
        (float)duel->boss_root_q16[0] / (float)RW_Q16_ONE :
        (float)duel->player_root_q16[0] / (float)RW_Q16_ONE;
    const float root_y = boss != 0 ?
        (float)duel->boss_root_q16[1] / (float)RW_Q16_ONE :
        (float)duel->player_root_q16[1] / (float)RW_Q16_ONE;
    const float root_z = boss != 0 ?
        (float)duel->boss_root_q16[2] / (float)RW_Q16_ONE :
        (float)duel->player_root_q16[2] / (float)RW_Q16_ONE;
    const float stance = (float)duel->stance_bias_x_q15 * q15 * 0.18f;
    const float twist = (float)duel->torso_twist_q15 * q15 * 0.22f;
    const float dip = (float)duel->shoulder_dip_q15 * q15 * 0.12f;
    const float head = (float)duel->head_lean_q15 * q15 * 0.12f;
    const float weight = (float)duel->weight_shift_q15 * q15 * 0.13f;
    const float scale = boss != 0 ? 1.18f : 1.0f;
    const float x = root_x + stance + (boss != 0 ? 0.0f : weight);
    const float z = root_z;
    uint32_t armour = boss != 0 ? 0xFF282936u : 0xFF3A414Du;
    uint32_t cloth = boss != 0 ? 0xFF663D59u : 0xFF883D43u;
    uint32_t metal = boss != 0 ? 0xFF99815Cu : 0xFFB1A18Au;
    uint32_t weapon = boss != 0 ? 0xFF8270B5u : 0xFFD0D2D5u;
    if (boss != 0) {
        switch ((RwRoomId)room_id) {
        case RW_ROOM_BELLFOUNDRY: armour=0xFF66513Bu; cloth=0xFF8F4D30u; metal=0xFFB58B4Eu; weapon=0xFFC39A56u; break;
        case RW_ROOM_ASH_ORCHARD: armour=0xFF38372Fu; cloth=0xFF713A35u; metal=0xFF8E7650u; weapon=0xFF9D533Au; break;
        case RW_ROOM_DROWNED_GALLERY: armour=0xFF29464Au; cloth=0xFF365D68u; metal=0xFF87B0AEu; weapon=0xFF72BFC5u; break;
        case RW_ROOM_TOLLKEEPERS_CAUSEWAY: armour=0xFF363C40u; cloth=0xFF665C49u; metal=0xFF9A8B70u; weapon=0xFFB2A58Du; break;
        case RW_ROOM_KNOTTED_VOWS_CHAPEL: armour=0xFF544347u; cloth=0xFF803C48u; metal=0xFFC1A27Au; weapon=0xFFD0B48Du; break;
        case RW_ROOM_CROWNLESS_COURT: armour=0xFF343746u; cloth=0xFF733B4Au; metal=0xFFB39A6Cu; weapon=0xFFC5A66Fu; break;
        case RW_ROOM_LAST_GATE: armour=0xFF242433u; cloth=0xFF57385Fu; metal=0xFF8C7AAFu; weapon=0xFFA78DE5u; break;
        default: break;
        }
    }
    const float torso_y = root_y + 1.42f * scale - dip;
    const float shoulder_x = x + twist;
    const float head_y = root_y + 2.48f * scale + head;

    if (!draw_box(target, x, root_y + 0.42f * scale, z,
                  0.18f * scale, 0.43f * scale, 0.20f * scale, armour, 0.68f, 0.22f) ||
        !draw_box(target, x - 0.19f * scale, root_y + 0.43f * scale, z,
                  0.14f * scale, 0.43f * scale, 0.18f * scale, armour, 0.72f, 0.12f) ||
        !draw_box(target, x + 0.19f * scale, root_y + 0.43f * scale, z,
                  0.14f * scale, 0.43f * scale, 0.18f * scale, armour, 0.72f, 0.12f) ||
        !draw_box(target, x, torso_y, z,
                  0.42f * scale, 0.65f * scale, 0.30f * scale, armour, 0.55f, 0.28f) ||
        !draw_box(target, x - 0.03f * scale, torso_y - 0.06f * scale, z + 0.31f * scale,
                  0.33f * scale, 0.51f * scale, 0.08f * scale, cloth, 0.9f, 0.0f) ||
        !draw_box(target, shoulder_x - 0.52f * scale, torso_y + 0.05f * scale, z,
                  0.16f * scale, 0.49f * scale, 0.17f * scale, armour, 0.6f, 0.22f) ||
        !draw_box(target, shoulder_x + 0.52f * scale, torso_y + 0.08f * scale, z,
                  0.16f * scale, (0.45f - dip) * scale, 0.17f * scale, armour, 0.6f, 0.22f) ||
        !draw_box(target, x, head_y, z,
                  0.28f * scale, 0.31f * scale, 0.26f * scale, metal, 0.48f, 0.24f) ||
        !draw_box(target, x, root_y + 1.0f * scale, z,
                  0.37f * scale, 0.09f * scale, 0.31f * scale, metal, 0.42f, 0.38f)) return 0;

    if (boss != 0) {
        const uint32_t crown = duel->phase == RW_PHASE_LAST_WARDEN ? 0xFF9C75D8u : metal;
        return draw_box(target, x, root_y + 2.84f * scale, z,
                        0.34f * scale, 0.11f * scale, 0.31f * scale, crown, 0.35f, 0.55f) &&
               draw_box(target, x - 0.82f * scale, root_y + 1.25f * scale, z - 0.12f,
                        0.09f * scale, 0.95f * scale, 0.10f * scale, weapon, 0.28f, 0.65f);
    }
    return draw_box(target, x + 0.78f * scale + twist, root_y + 1.27f * scale, z - 0.12f,
                    0.065f * scale, 0.78f * scale, 0.07f * scale, weapon, 0.32f, 0.68f);
}

static int draw_battle_characters(Hyr3DTarget target, const RwState *duel, uint8_t room_id)
{
    return draw_character(target, duel, 0, room_id) &&
           draw_character(target, duel, 1, room_id);
}

static int target_valid(Hyr3DTarget target)
{
    size_t pixels;
    size_t bytes;
    if (target.color_argb == NULL || target.depth24 == NULL || target.width == 0u ||
        target.height == 0u || target.width > HYR_RENDER_MAX_DIMENSION ||
        target.height > HYR_RENDER_MAX_DIMENSION || target.pitch_pixels < target.width) return 0;
    if ((size_t)target.pitch_pixels > SIZE_MAX / (size_t)target.height) return 0;
    pixels = (size_t)target.pitch_pixels * (size_t)target.height;
    if (pixels > SIZE_MAX / sizeof(uint32_t)) return 0;
    bytes = pixels * sizeof(uint32_t);
    return target.color_bytes >= bytes && target.depth_bytes >= bytes;
}

static int advance_accent(RwWorldRenderState *state, uint8_t room_id, uint64_t tick, uint32_t *frame)
{
    uint64_t elapsed;
    size_t event_count = 0u;
    HyrAnimEvent events[16];
    HyrAnimStatus status;
    if (state->initialized == 0u || state->current_room != room_id || tick < state->last_tick) {
        if (hyr_anim_player_init(&kAccentClip, &state->accent_animation) != HYR_ANIM_OK) return 0;
        state->current_room = room_id;
        state->last_tick = tick;
        state->initialized = 1u;
    } else {
        elapsed = tick - state->last_tick;
        if (elapsed > HYR_ANIM_MAX_ADVANCE_TICKS) elapsed %= (uint64_t)(kAccentClip.frame_count * kAccentClip.frame_duration_ticks);
        status = hyr_anim_advance(&kAccentClip, &state->accent_animation, (uint32_t)elapsed,
                                  events, sizeof(events) / sizeof(events[0]), &event_count);
        if (status != HYR_ANIM_OK && status != HYR_ANIM_FINISHED) return 0;
        state->last_tick = tick;
    }
    *frame = hyr_anim_current_frame_id(&kAccentClip, &state->accent_animation);
    return 1;
}

RwWorldRenderStatus rw_hyr_world_render(
    Hyr3DTarget target,
    uint8_t room_id,
    const RwState *duel_state,
    uint64_t simulation_tick,
    RwWorldRenderState *render_state)
{
    HyrRenderSurface surface;
    Hyr2DRect full;
    const RwPalette *palette;
    size_t pixel_count;
    uint32_t y;
    uint32_t frame;
    uint32_t palette_index;
    if (!target_valid(target) || render_state == NULL ||
        (room_id != RW_WORLD_HOME_HUB && room_id >= RW_CAMPAIGN_ROOM_COUNT) ||
        (room_id != RW_WORLD_HOME_HUB && duel_state == NULL) ||
        (duel_state != NULL && rw_validate_state(duel_state) != RW_OK)) {
        return RW_WORLD_RENDER_INVALID_ARGUMENT;
    }
    for (y = 0u; y < sizeof(render_state->reserved); ++y) {
        if (render_state->reserved[y] != 0u) return RW_WORLD_RENDER_INVALID_ARGUMENT;
    }
    if (!advance_accent(render_state, room_id, simulation_tick, &frame))
        return RW_WORLD_RENDER_ENGINE_ERROR;
    palette_index = room_id == RW_WORLD_HOME_HUB ? 0u : (uint32_t)room_id + 1u;
    palette = &kPalettes[palette_index];

    surface.pixels = target.color_argb;
    surface.buffer_bytes = target.color_bytes;
    surface.width = target.width;
    surface.height = target.height;
    surface.pitch_pixels = target.pitch_pixels;
    full.x = 0;
    full.y = 0;
    full.width = (int32_t)target.width;
    full.height = (int32_t)target.height;
    if (hyr2d_fill_gradient_v(surface, full, palette->sky_top, palette->sky_bottom) != HYR_RENDER_OK)
        return RW_WORLD_RENDER_ENGINE_ERROR;

    pixel_count = (size_t)target.pitch_pixels * (size_t)target.height;
    memset(target.depth24, 0, pixel_count * sizeof(uint32_t));

    if (!draw_box(target, 0.0f, -0.25f, 0.0f, 7.0f, 0.25f, 5.2f, palette->floor, 0.92f, 0.0f) ||
        !draw_box(target, 0.0f, 3.1f, -5.0f, 7.0f, 3.1f, 0.25f, palette->wall, 0.9f, 0.0f) ||
        !draw_box(target, -7.0f, 2.6f, 0.0f, 0.25f, 2.6f, 5.0f, palette->wall, 0.9f, 0.0f) ||
        !draw_box(target, 7.0f, 2.6f, 0.0f, 0.25f, 2.6f, 5.0f, palette->wall, 0.9f, 0.0f) ||
        !draw_arch(target, palette) ||
        !draw_scene_props(target, room_id, palette, frame) ||
        (duel_state != NULL && !draw_battle_characters(target, duel_state, room_id))) {
        return RW_WORLD_RENDER_ENGINE_ERROR;
    }
    return RW_WORLD_RENDER_OK;
}
