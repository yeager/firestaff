#include "nexus_v1_scene_face_live.h"
#include "nexus_v1_scene_depth_bucket.h"

#include <limits.h>

static uint16_t live_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t live_long(const uint8_t *p)
{
    return ((uint32_t)live_word(p) << 16) | live_word(p + 2);
}

static int32_t live_signed(uint32_t v)
{
    return v <= INT32_MAX ? (int32_t)v : -1 - (int32_t)(UINT32_MAX - v);
}

static void live_reject(uint8_t *p)
{
    p[0] = p[1] = p[2] = p[3] = 0xffu;
}

static int live_coordinate(uint16_t v)
{
    return v < 0x8000u ? (int)v : (int)v - 65536;
}

static int live_span(uint32_t address, uint64_t offset, size_t length,
    unsigned alignment, size_t *result)
{
    const uint32_t base = UINT32_C(0x06000000);
    uint64_t start;
    if (address < base || address % alignment || length > 0x100000u ||
        offset > 0x100000u) return 0;
    start = (uint64_t)(address - base) + offset;
    if (start > 0x100000u - length || start % alignment) return 0;
    *result = (size_t)start;
    return 1;
}

int nexus_v1_scene_face_prepare_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count,
    Nexus_V1_LiveFace *output)
{
    Nexus_V1_LiveFace result = {0};
    size_t node, face, visibility, screen[4], camera[4];
    uint32_t face_base, visibility_base, screen_base, camera_base, mode;
    int32_t bounds[4], maximum;
    int outside[4] = {1,1,1,1};
    if (!verified || !ram || size != 0x100000u || !output || !vertex_count ||
        !live_span(node_address, 0, 48, 4, &node) ||
        face_index >= live_long(ram + node) || face_index > 0x100000u / 12u)
        return 0;
    face_base = live_long(ram + node + 4);
    visibility_base = live_long(ram + node + 8);
    if (!live_span(face_base, (uint64_t)face_index * 12u, 12, 2, &face) ||
        !live_span(visibility_base, (uint64_t)face_index * 4u, 4, 4, &visibility)) return 0;
    result.face_address = UINT32_C(0x06000000) + (uint32_t)face;
    result.visibility = live_long(ram + visibility);
    mode = live_long(ram + 0x96880 + 48);
    if ((result.visibility & UINT32_C(0x80000000)) && !(mode & 0x1000u)) {
        result.stage = NEXUS_V1_LIVE_FACE_VISIBILITY;
        *output = result;
        return 1;
    }
    camera_base = live_long(ram + 0x96880 + 40);
    screen_base = live_long(ram + 0x96880 + 44);
    for (unsigned i = 0; i < 4; ++i) {
        uint16_t index = live_word(ram + face + i * 2u);
        if (index >= vertex_count ||
            !live_span(screen_base, (uint64_t)index * 4u, 4, 4, &screen[i]) ||
            !live_span(camera_base, (uint64_t)index * 12u, 12, 4, &camera[i])) return 0;
        result.corners[i] = live_long(ram + screen[i]);
    }
    for (unsigned i = 0; i < 4; ++i)
        bounds[i] = live_signed(live_long(ram + 0x97450 + i * 4u));
    for (unsigned i = 0; i < 4; ++i) {
        int x = live_coordinate((uint16_t)(result.corners[i] >> 16));
        int y = live_coordinate((uint16_t)result.corners[i]);
        if (x >= bounds[0]) outside[0] = 0;
        if (x <= bounds[1]) outside[1] = 0;
        if (y >= bounds[2]) outside[2] = 0;
        if (y <= bounds[3]) outside[3] = 0;
    }
    if (outside[0] || outside[1] || outside[2] || outside[3]) {
        result.stage = NEXUS_V1_LIVE_FACE_SCREEN;
        live_reject(ram + visibility);
        *output = result;
        return 1;
    }
    maximum = INT32_MIN;
    for (unsigned i = 0; i < 4; ++i) {
        result.depths[i] = live_signed(live_long(ram + camera[i] + 8));
        if (result.depths[i] > maximum) maximum = result.depths[i];
    }
    if (maximum >= 0) {
        result.stage = NEXUS_V1_LIVE_FACE_DEPTH;
        live_reject(ram + visibility);
        *output = result;
        return 1;
    }
    if (!nexus_v1_scene_face_material_apply(ram, size, 1, node_address,
            result.face_address, &result.material)) return 0;
    if (!result.material.continue_candidate) live_reject(ram + visibility);
    result.stage = NEXUS_V1_LIVE_FACE_MATERIAL;
    *output = result;
    return 1;
}

int nexus_v1_scene_face_bucket_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count,
    Nexus_V1_LiveFaceBucket *output)
{
    Nexus_V1_LiveFaceBucket result = {0};
    uint32_t count, mode;
    int32_t near_depth, shift;
    size_t node, face;
    uint16_t flags;
    if (!verified || !ram || size != 0x100000u || !output ||
        !live_span(node_address, 0, 48, 4, &node)) return 0;
    count = live_long(ram + 0x96888);
    if (!count || count > 32768u) return 0;
    mode = live_long(ram + node + 40);
    near_depth = live_signed(live_long(ram + 0x96880));
    shift = live_signed(live_long(ram + 0x96884));
    if (!nexus_v1_scene_face_prepare_live(ram, size, verified, node_address,
            face_index, vertex_count, &result.face)) return 0;
    if (result.face.stage == NEXUS_V1_LIVE_FACE_MATERIAL &&
        result.face.material.continue_candidate) {
        face = result.face.face_address - UINT32_C(0x06000000);
        flags = live_word(ram + face + 8);
        /* The visibility gate has already accepted the face. */
        result.has_bucket = nexus_v1_scene_depth_bucket(result.face.depths,
            result.face.visibility, 1, flags, mode, near_depth, shift, count,
            &result.bucket);
    }
    *output = result;
    return 1;
}
