#include "theron_v1_scene_tile_dispatch.h"
#include "theron_v1_track02.h"
#include <string.h>

static bool read_user(const uint8_t *track, size_t size, const char *md5,
    size_t user, uint8_t *out, size_t length)
{
    size_t ignored;
    size_t raw = (user / 2048u) * 2352u + 16u + user % 2048u;
    return theron_v1_track02_copy_raw_user_data_range(track, size, md5,
        raw, length, out, length, &ignored) == THERON_TRACK02_SIGNAL_OK;
}

bool theron_v1_scene_tile_dispatch_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneTileDispatchSource *out)
{
    static const uint8_t jp_code[] = {0xa8,0xa9,0x0b,0x20,0xf1,0x44,
        0xb9,0xc5,0x94,0x85,0x8a,0xb9,0x1e,0x95,0x85,0x8b,0x20,0xdd,0x45,
        0x7a,0x45,0xa9,0xf3,0x8d,0xb7,0x5c,0xa9,0x27,0x8d,0xb8,0x5c};
    static const uint8_t us_code[] = {0xa8,0xa9,0x0b,0x20,0xf7,0x44,
        0xb9,0x65,0x94,0x85,0x8a,0xb9,0xbe,0x94,0x85,0x8b,0x20,0xe3,0x45,
        0x5c,0x45,0xa9,0xf3,0x8d,0xb9,0x5c,0xa9,0x27,0x8d,0xba,0x5c};
    uint8_t code[sizeof jp_code], low[THERON_SCENE_TILE_DISPATCH_ENTRIES];
    uint8_t high[THERON_SCENE_TILE_DISPATCH_ENTRIES];
    TheronV1SceneTileDispatchSource result;
    size_t base;
    unsigned entry, table;
    const uint8_t *expected;
    if (!track || !md5 || !out) return false;
    switch (theron_v1_track02_variant_for_md5(md5)) {
    case THERON_TRACK02_VARIANT_JP_BIN:
        base = 0x81800u; entry = 0x5c8cu; table = 0x94c5u;
        expected = jp_code; break;
    case THERON_TRACK02_VARIANT_US_BIN:
        base = 0x82000u; entry = 0x5c8eu; table = 0x9465u;
        expected = us_code; break;
    default: return false;
    }
    /* $44F1 maps source base + $0B into MPR4. The adjacent columns
     * are 89 bytes apart. $45DD calls through the pointer at $8A. */
    size_t table_user = base + 0x0bu * 0x2000u + (table & 0x1fffu);
    if (!read_user(track, size, md5, base + entry - 0x4000u, code, sizeof code) ||
        memcmp(code, expected, sizeof code) ||
        !read_user(track, size, md5, table_user, low, sizeof low) ||
        !read_user(track, size, md5, table_user + sizeof low, high, sizeof high))
        return false;
    for (size_t i = 0; i < THERON_SCENE_TILE_DISPATCH_ENTRIES; ++i)
        result.pointers[i] = (uint16_t)low[i] | ((uint16_t)high[i] << 8);
    *out = result;
    return true;
}

bool theron_v1_scene_tile_dispatch_target(
    const TheronV1SceneTileDispatchSource *source, uint8_t selector,
    TheronV1SceneTileDispatchTarget *out)
{
    if (!source || !out || selector == 0x40u ||
        selector >= THERON_SCENE_TILE_DISPATCH_ENTRIES) return false;
    uint16_t pointer = source->pointers[selector];
    unsigned relative_bank = pointer >> 13;
    /* The observed table points into bank $6C, mapped at $C000. */
    if (relative_bank != 4u) return false;
    *out = (TheronV1SceneTileDispatchTarget){
        pointer, (uint8_t)(0x68u + relative_bank),
        (uint16_t)(0xc000u | (pointer & 0x1fffu))
    };
    return true;
}
