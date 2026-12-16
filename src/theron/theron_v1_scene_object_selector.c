#include "theron_v1_scene_object_selector.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define SELECTOR_TAG UINT32_C(0x53454c36)

static size_t jp_bank_user(unsigned bank, unsigned address)
{
    return 0x81800u + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
}

static bool jp_read(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, uint8_t *out, size_t length)
{
    if (bank < 0x68u || bank > 0x75u || length > 0x2000u - (address & 0x1fffu))
        return false;
    return scene_media_copy_user(track, size, md5, jp_bank_user(bank, address),
                                 out, length);
}

bool theron_v1_scene_object_selector_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectSelectorSource *out)
{
    static const uint8_t type_code[] = {0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    static const uint8_t record_code[] = {0x48,0xda,0x20,0x42,0x51,0xfa,0x7a,0xb1,0x3a,0x60};
    static const uint8_t field_code[] = {0xa9,0x02,0x20,0xc5,0x51,0x29,0x7f,0x60};
    static const uint8_t type6_code[] = {0xe0,0x06,0xd0,0x07,0x20,0x62,0x52,0x18,0x69,0x45,0x60};
    static const uint8_t descriptor_code[] = {
        0xaa,0xa9,0x0d,0x20,0xe7,0x44,0xbd,0xbc,0x7a,0x85,0x14,0x64,0x15,
        0x0a,0x26,0x15,0x0a,0x26,0x15,0x18,0x65,0x14,0x85,0x14,0x62,
        0x65,0x15,0x85,0x15,0xa9,0x70,0x18,0x65,0x14,0x85,0x14,
        0xa9,0x7b,0x65,0x15,0x85,0x15,0x60};
    static const uint8_t selector_code[] = {
        0x20,0xc6,0x5b,0xc9,0xff,0xd0,0x01,0x60,0x85,0x8a};
    TheronV1SceneObjectSelectorSource result = {0};
    uint8_t buffer[sizeof descriptor_code];
    if (!track || !md5 || !out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5))
        return false;
#define CHECK_CODE(address, code) \
    do { \
        if (!jp_read(track,size,md5,0x68u,address,buffer,sizeof(code)) || \
            memcmp(buffer,code,sizeof(code))) return false; \
    } while (0)
    CHECK_CODE(0x510c, type_code);
    CHECK_CODE(0x51c5, record_code);
    CHECK_CODE(0x5262, field_code);
    CHECK_CODE(0x541b, type6_code);
    CHECK_CODE(0x5434, descriptor_code);
    CHECK_CODE(0x5be4, selector_code);
#undef CHECK_CODE
    for (unsigned i = 0; i < THERON_SCENE_OBJECT_SELECTOR_ENTRIES; ++i) {
        uint8_t value, selector;
        unsigned address;
        if (!jp_read(track,size,md5,0x75,0x7abcu+0x45u+i,&value,1u))
            return false;
        address = 0x7b70u + 5u * value;
        result.table_values[i] = value;
        if (address >= 0x8000u) continue;
        if (!jp_read(track,size,md5,0x75,address,&selector,1u))
            return false;
        result.selectors[i] = selector;
        result.available[i] = 1u;
    }
    result.tag = SELECTOR_TAG;
    *out = result;
    return true;
}

bool theron_v1_scene_object_selector_resolve(
    const TheronV1SceneObjectSelectorSource *source, uint16_t handle,
    uint8_t record_byte2, TheronV1SceneObjectSelector *out)
{
    TheronV1SceneObjectSelector result;
    unsigned i = record_byte2 & 0x7fu;
    uint8_t selector;
    if (!source || !out || source->tag != SELECTOR_TAG ||
        ((handle >> 10) & 15u) != 6u || !source->available[i])
        return false;
    selector = source->selectors[i];
    /* These values branch into additional state-dependent logic in $5BE4,
     * or signal the end of the chain. $40 also has a separate draw route. */
    switch (selector) {
    case 0x00: case 0x04: case 0x08: case 0x0a: case 0x0c:
    case 0x0e: case 0x40: case 0xfa: case 0xff:
        return false;
    default: break;
    }
    result.descriptor_address = (uint16_t)(0x7b70u + 5u * source->table_values[i]);
    if (result.descriptor_address >= 0x8000u) return false;
    result.table_index = (uint8_t)(0x45u + i);
    result.selector = selector;
    *out = result;
    return true;
}
