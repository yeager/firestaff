#include "nexus_v1_title_scene_state.h"

#include <limits.h>
#include <string.h>

static uint16_t title_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t title_long(const uint8_t *p)
{
    return ((uint32_t)title_word(p) << 16) | title_word(p + 2);
}

static int32_t title_signed_long(const uint8_t *p)
{
    uint32_t value = title_long(p);
    return value <= INT32_MAX ? (int32_t)value : -1 - (int32_t)(UINT32_MAX - value);
}

static int title_dm_verified(const uint8_t *dm, size_t size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!dm || size != 555144U) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0x8d82bb551f4c5b67);
}

int nexus_v1_title_scene_state_decode(const uint8_t *ram, size_t size,
    int verified, const uint8_t *dm, size_t dm_size, Nexus_V1_TitleSceneState *output)
{
    Nexus_V1_TitleSceneState state = {0};
    int32_t bounds[4];
    uint32_t table, palette;
    if (!verified || !ram || size != 0x100000U || !output ||
        !title_dm_verified(dm, dm_size) ||
        /* The title's static root is copied from DM.BIN before linking its
         * child. The direction pointer binds this renderer's state block. */
        memcmp(ram + 0x49b10, dm + 0x39b10, 32) ||
        title_long(ram + 0x968c0) != UINT32_C(0x06097070) ||
        !nexus_v1_scene_camera_decode(ram + 0x9707c, size - 0x9707c, &state.camera))
        return 0;
    state.root_child = title_long(ram + 0x49b30);
    if (state.root_child < UINT32_C(0x06000000) ||
        state.root_child > UINT32_C(0x060fffff) - 0x33U ||
        (state.root_child & 3U)) return 0;
    for (size_t i = 0; i < 3; ++i) {
        state.light.angles[i] = title_word(ram + 0x9705c + i*2);
        state.light.vector[i] = title_signed_long(ram + 0x97440 + i*4);
        state.direction[i] = title_signed_long(ram + 0x97070 + i*4);
    }
    for (size_t i = 0; i < 4; ++i) {
        bounds[i] = title_signed_long(ram + 0x97450 + i*4);
        if (bounds[i] < INT16_MIN || bounds[i] > INT16_MAX) return 0;
    }
    if (bounds[0] >= bounds[1] || bounds[2] >= bounds[3]) return 0;
    state.bounds = (Nexus_V1_SceneClipBounds){
        (int16_t)bounds[0], (int16_t)bounds[1], (int16_t)bounds[2], (int16_t)bounds[3]};
    state.near_depth = title_signed_long(ram + 0x96880);
    state.depth_shift = title_signed_long(ram + 0x96884);
    state.bucket_count = title_long(ram + 0x96888);
    table = title_long(ram + 0x95230);
    state.shading.table_base = title_word(ram + 0x95234);
    /* SH-2 0608f450 supplies the signed depth bias. */
    state.shading.depth_bias = title_signed_long(dm + 0x7f450);
    if (state.shading.depth_bias <= 0 ||
        table != UINT32_C(0x25c00000) + (uint32_t)state.shading.table_base * 8U ||
        (uint32_t)state.shading.table_base * 8U > 0x80000U - 256U) return 0;
    state.projection_mode = title_signed_long(ram + 0x970e0);
    state.dividend_x = title_signed_long(ram + 0x970ec);
    state.dividend_y = title_signed_long(ram + 0x970f0);
    state.scale_x = title_signed_long(ram + 0x970f4);
    state.scale_y = title_signed_long(ram + 0x970f8);
    state.depth_min = title_signed_long(ram + 0x970fc);
    state.depth_max = title_signed_long(ram + 0x97100);
    palette = title_long(ram + 0x95218);
    if (state.projection_mode < 0 || state.projection_mode > UINT16_MAX ||
        state.depth_shift < 0 || state.depth_shift > 31 ||
        state.depth_min >= state.depth_max || state.depth_max >= 0 ||
        !state.scale_x || !state.scale_y || state.dividend_x <= 0 || state.dividend_y <= 0 ||
        !state.bucket_count || state.bucket_count > INT16_MAX ||
        palette < UINT32_C(0x25c00000) ||
        palette - UINT32_C(0x25c00000) >= 0x80000U || (palette & 7U)) return 0;
    state.palette_base = palette - UINT32_C(0x25c00000);
    state.palette_index_base = title_word(ram + 0x49b06);
    state.material_base = title_word(ram + 0x49b0a);
    state.descriptor_count = title_word(ram + 0x49b0c);
    if (!state.descriptor_count ||
        (uint32_t)state.material_base + state.descriptor_count > UINT16_MAX + 1U) return 0;
    state.remap = ram + 0x747a8;
    state.remap_size = 0x8000U;
    *output = state;
    return 1;
}
