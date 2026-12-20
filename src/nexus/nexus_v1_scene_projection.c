#include "nexus_v1_scene_projection.h"
#include <limits.h>

static int projection_dm_verified(const uint8_t *dm, size_t size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!dm || size != 555144U) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0x8d82bb551f4c5b67);
}

static int32_t projection_divisor(uint16_t word)
{
    /* 060873d8 shifts the word left 16 before signed SH-2 division. */
    return word < 0x8000u ? (int32_t)word : (int32_t)word - 65536;
}

int nexus_v1_scene_projection_axes(const uint8_t *dm, size_t size, int32_t mode,
    uint16_t x, uint16_t y, const Nexus_V1_SceneProjectionAxes *previous,
    Nexus_V1_SceneProjectionAxes *output)
{
    Nexus_V1_SceneProjectionAxes result;
    uint32_t bits;
    int32_t numerator;
    if (!output || !projection_dm_verified(dm, size) ||
        (mode < 2 && !previous) || (mode >= 2 && (!x || !y))) return 0;
    result = mode < 2 ? *previous : (Nexus_V1_SceneProjectionAxes){0};
    result.dividend_x = x;
    result.dividend_y = y;
    if (mode >= 2) {
        /* 060896c2 and 060896d4 use the signed literal at 06089774.
         * The SH-2 division helper truncates toward zero. */
        bits = ((uint32_t)dm[0x79774] << 24) | ((uint32_t)dm[0x79775] << 16) |
            ((uint32_t)dm[0x79776] << 8) | dm[0x79777];
        numerator = bits <= INT32_MAX ? (int32_t)bits : -1 - (int32_t)(UINT32_MAX - bits);
        result.scale_x = numerator / projection_divisor(x);
        result.scale_y = numerator / projection_divisor(y);
    }
    *output = result;
    return 1;
}

int nexus_v1_scene_projection_mode(const uint8_t *dm, size_t size, uint16_t mode,
    int32_t depth_min, int32_t depth_max, const Nexus_V1_SceneProjectionAxes *axes,
    Nexus_V1_SceneProjectionMode *output)
{
    Nexus_V1_SceneProjectionMode result = {0};
    Nexus_V1_SceneProjectionAxes calculated;
    if (!output || !projection_dm_verified(dm, size)) return 0;
    /* 06089644 zero-extends the mode, resets both scales, and installs
     * the signed depth limits only for modes of at least one. */
    result.mode = mode;
    result.depth_min = mode ? depth_min : INT32_MIN;
    result.depth_max = mode ? depth_max : INT32_MAX;
    if (mode >= 2u) {
        if (!axes || !nexus_v1_scene_projection_axes(dm, size, mode,
                (uint16_t)axes->dividend_x, (uint16_t)axes->dividend_y, NULL, &calculated))
            return 0;
        result.scale_x = calculated.scale_x;
        result.scale_y = calculated.scale_y;
    }
    *output = result;
    return 1;
}

static uint16_t projection_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

int nexus_v1_gameplay_projection_initial(const uint8_t *dm, size_t size,
    int32_t mode, const Nexus_V1_SceneProjectionAxes *previous,
    Nexus_V1_GameplayProjectionInitial *output)
{
    Nexus_V1_GameplayProjectionInitial result;
    if (!output || !projection_dm_verified(dm, size)) return 0;
    /* 06025226 sets R0 to 112. The following MOV.W literals supply
     * 06049af8 and 06049b00. The source subtracts 64 from the width
     * before storing 06049b04 and tail-calling 060896a0. */
    result.center_x = projection_word(dm + 0x152e0);
    result.center_y = (uint16_t)(dm[0x15227]);
    result.origin_x = result.origin_y = 0;
    result.width = projection_word(dm + 0x152e2);
    result.height = projection_word(dm + 0x152e4);
    if (result.width <= 64u) return 0;
    result.root = (uint16_t)(result.width - 64u);
    if (!nexus_v1_scene_projection_axes(dm, size, mode, result.root, result.root,
            previous, &result.axes)) return 0;
    *output = result;
    return 1;
}
