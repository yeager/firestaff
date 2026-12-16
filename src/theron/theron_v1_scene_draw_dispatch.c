#include "theron_v1_scene_draw_dispatch.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

static bool read_user(const uint8_t *track, size_t size, const char *md5,
    size_t user, uint8_t *out, size_t length)
{
    return scene_media_copy_user(track, size, md5, user, out, length);
}

bool theron_v1_scene_draw_dispatch_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneDrawDispatchSource *out)
{
    static const uint8_t jp_code[] = {0xa8,0xa9,0x0b,0x20,0xf1,0x44,
        0xb9,0xc5,0x94,0x85,0x8a,0xb9,0x1e,0x95,0x85,0x8b,0x20,0xdd,0x45,
        0x7a,0x45,0xa9,0xf3,0x8d,0xb7,0x5c,0xa9,0x27,0x8d,0xb8,0x5c};
    static const uint8_t us_code[] = {0xa8,0xa9,0x0b,0x20,0xf7,0x44,
        0xb9,0x65,0x94,0x85,0x8a,0xb9,0xbe,0x94,0x85,0x8b,0x20,0xe3,0x45,
        0x5c,0x45,0xa9,0xf3,0x8d,0xb9,0x5c,0xa9,0x27,0x8d,0xba,0x5c};
    static const uint8_t copy_code[] = {
        0x82,0xc2,0xb1,0x8a,0x9d,0xf3,0x27,0xf0,0x04,0xe8,0xc8,0x80,0xf5,0x60};
    uint8_t code[sizeof jp_code], copy[sizeof copy_code];
    uint8_t low[THERON_SCENE_DRAW_DISPATCH_ENTRIES];
    uint8_t high[THERON_SCENE_DRAW_DISPATCH_ENTRIES];
    TheronV1SceneDrawDispatchSource result = {0};
    size_t base, table_user, copy_user;
    unsigned entry, table, first = 0xffffu, end = 0u;
    const uint8_t *expected;
    if (!track || !md5 || !out) return false;
    if (!scene_media_authenticate_iso(track,size,md5)) return false;
    switch (theron_v1_track02_variant_for_md5(md5)) {
    case THERON_TRACK02_VARIANT_JP_REV1_ISO:
        if (!scene_media_jp_iso(md5)) return false;
        /* fall through */
    case THERON_TRACK02_VARIANT_JP_BIN:
        base = 0x81800u; entry = 0x5c8cu; table = 0x94c5u;
        copy_user = base + 0x457au; expected = jp_code; break;
    case THERON_TRACK02_VARIANT_US_ISO:
        if (!scene_media_us_iso(md5)) return false;
        /* The authenticated ISO shares the US BIN user-data coordinates. */
        /* fall through */
    case THERON_TRACK02_VARIANT_US_BIN:
        base = 0x82000u; entry = 0x5c8eu; table = 0x9465u;
        copy_user = base + 0x455cu; expected = us_code; break;
    default: return false;
    }
    /* The far call enters $6A:C57A (US relocated), which copies the
     * zero-terminated bytes addressed by $8A into $27F3. The pointer
     * addresses the mapped data bank, not an executable far target. */
    table_user = base + 0x0bu * 0x2000u + (table & 0x1fffu);
    if (!read_user(track, size, md5, base + entry - 0x4000u, code, sizeof code) ||
        memcmp(code, expected, sizeof code) ||
        !read_user(track, size, md5, copy_user, copy, sizeof copy) ||
        memcmp(copy, copy_code, sizeof copy) ||
        !read_user(track, size, md5, table_user, low, sizeof low) ||
        !read_user(track, size, md5, table_user + sizeof low, high, sizeof high))
        return false;
    for (size_t i = 0; i < THERON_SCENE_DRAW_DISPATCH_ENTRIES; ++i) {
        unsigned pointer = (unsigned)low[i] | ((unsigned)high[i] << 8);
        uint8_t record[256];
        size_t length = 0, available;
        if (pointer < 0x8000u || pointer >= 0xa000u) return false;
        available = 0xa000u - pointer;
        if (available > sizeof record) available = sizeof record;
        if (!read_user(track, size, md5, base + 0x0bu * 0x2000u +
                       (pointer & 0x1fffu), record, available))
            return false;
        while (length < available && record[length]) ++length;
        if (length == available) return false;
        result.pointers[i] = (uint16_t)pointer;
        if (pointer < first) first = pointer;
        if (pointer + length + 1u > end) end = (unsigned)(pointer + length + 1u);
    }
    if (end < first || end - first > sizeof result.bytes) return false;
    result.first_address = (uint16_t)first;
    result.byte_count = (uint16_t)(end - first);
    if (!read_user(track, size, md5, base + 0x0bu * 0x2000u +
                   (first & 0x1fffu), result.bytes, result.byte_count))
        return false;
    *out = result;
    return true;
}

bool theron_v1_scene_draw_dispatch_record(
    const TheronV1SceneDrawDispatchSource *source, uint8_t selector,
    const uint8_t **record, size_t *length)
{
    if (!source || !record || !length || selector == 0x40u ||
        selector >= THERON_SCENE_DRAW_DISPATCH_ENTRIES ||
        !source->byte_count || source->byte_count > sizeof source->bytes)
        return false;
    unsigned pointer = source->pointers[selector];
    if (pointer < source->first_address ||
        pointer - source->first_address >= source->byte_count)
        return false;
    size_t offset = pointer - source->first_address, n = 0;
    while (offset + n < source->byte_count && source->bytes[offset + n]) ++n;
    if (offset + n >= source->byte_count || n >= 256u) return false;
    *record = source->bytes + offset;
    *length = n;
    return true;
}


bool theron_v1_scene_draw_dispatch_copy(
    const TheronV1SceneDrawDispatchSource *source, uint8_t selector,
    uint8_t *scratch, size_t capacity, size_t *written)
{
    const uint8_t *record;
    size_t length;
    if (!scratch || !written ||
        !theron_v1_scene_draw_dispatch_record(source, selector, &record, &length) ||
        capacity <= length)
        return false;
    memmove(scratch, record, length + 1u);
    *written = length + 1u;
    return true;
}
