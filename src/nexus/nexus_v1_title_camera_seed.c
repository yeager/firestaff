#include "nexus_v1_title_camera_seed.h"
#include <limits.h>

static uint16_t camera_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t camera_long(const uint8_t *p)
{
    return ((uint32_t)camera_word(p) << 16) | camera_word(p + 2);
}

static int32_t camera_signed(uint32_t v)
{
    return v <= INT32_MAX ? (int32_t)v : -1 - (int32_t)(UINT32_MAX - v);
}

static const uint8_t *camera_pointer(const uint8_t *ram, uint32_t address, size_t n)
{
    if (address < UINT32_C(0x06000000) || (address & 3u)) return NULL;
    size_t off = address - UINT32_C(0x06000000);
    if (off > 0x100000u || n > 0x100000u - off) return NULL;
    return ram + off;
}

int nexus_v1_title_camera_seed(const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneCamera *previous, Nexus_V1_SceneCamera *output)
{
    Nexus_V1_SceneCamera result;
    const uint8_t *pose, *height;
    if (!verified || !ram || size != 0x100000u || !previous || !output)
        return 0;
    pose = camera_pointer(ram, camera_long(ram + 0x6455c), 18);
    height = camera_pointer(ram, camera_long(ram + 0x64564), 20);
    if (!pose || !height) return 0;
    result = *previous;
    for (size_t i = 0; i < 3; ++i) {
        uint32_t position = camera_long(pose + i*4);
        if (i == 1) position += camera_long(height + 16);
        result.origin_translation[i] = camera_signed(position);
        result.angles[i] = camera_word(pose + 12 + i*2);
    }
    result.order = 0; /* R7 at 06010d36, stored at 060893b2. */
    *output = result;
    return 1;
}
