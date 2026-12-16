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
    static const uint8_t dispatch_code[] = {
        0xf0,0x58,0x20,0x0c,0x51,0xc9,0x04,0x90,0x4c,0x85,0xb7,0x20,
        0x04,0x51,0xc5,0xb8,0xd0,0x43,0x20,0xef,0x53,0x20,0x34,0x54,
        0xa0,0x03,0xb1,0x14,0x85,0xb3,0xc8,0xb1,0x14,0x85,0xb4
    };
    static const uint8_t slots_code[] = {
        0xa9,0x02,0x85,0xb6,0x0a,0xa8,0xa5,0xb3,0x39,0x7a,0x77,0xd0,
        0x2d,0xa5,0xb4,0x39,0x7b,0x77,0xd0,0x26,0xe6,0xb6,0xa5,0xb6,
        0xc9,0x06,0x90,0xe8,0xa9,0x0a,0x85,0xb6,0xa6,0xba,0x20,0x8a,
        0xcb,0xd0,0x3d,0xa0,0x14,0xa5,0xb3,0x39,0x7a,0x77,0xd0,0x0a,
        0xa5,0xb4,0x39,0x7b,0x77,0xd0,0x03,0x4c,0x1b,0xcd
    };
    static const uint8_t empty_code[] = {
        0x20,0x8d,0x5b,0xb9,0x0b,0x2c,0xc9,0xff,0xd0,0x05,
        0xb9,0x83,0x2c,0xc9,0xff,0x60
    };
    uint8_t buffer[sizeof slots_code], mask[2];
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
    if (!jp_read(track,size,md5,0x6a,0xcc40,buffer,sizeof dispatch_code) ||
        memcmp(buffer,dispatch_code,sizeof dispatch_code) ||
        !jp_read(track,size,md5,0x6a,0xccb7,buffer,sizeof slots_code) ||
        memcmp(buffer,slots_code,sizeof slots_code) ||
        !jp_read(track,size,md5,0x6a,0xccad,mask,2u) ||
        mask[0] != 0xb7 || mask[1] != 0xcc ||
        !jp_read(track,size,md5,0x6a,0xcb8a,buffer,sizeof empty_code) ||
        memcmp(buffer,empty_code,sizeof empty_code))
        return false;
#undef CHECK_CODE
    static const unsigned slots[5] = {2u,3u,4u,5u,10u};
    for (unsigned i = 0; i < 5u; ++i) {
        if (!jp_read(track,size,md5,0x6b,0x777au+2u*slots[i],mask,2u))
            return false;
        result.slot_masks[i] = (uint16_t)(mask[0] | (uint16_t)mask[1] << 8u);
    }
    for (unsigned i = 0; i < THERON_SCENE_OBJECT_SELECTOR_ENTRIES; ++i) {
        uint8_t value, selector;
        unsigned address;
        if (!jp_read(track,size,md5,0x75,0x7abcu+0x45u+i,&value,1u))
            return false;
        address = 0x7b70u + 5u * value;
        result.table_values[i] = value;
        if (address > 0x8000u - 5u) continue;
        if (!jp_read(track,size,md5,0x75,address,result.descriptors[i],5u))
            return false;
        selector = result.descriptors[i][0];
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
    memcpy(result.descriptor, source->descriptors[i], sizeof result.descriptor);
    *out = result;
    return true;
}

bool theron_v1_scene_object_selector_slot(
    const TheronV1SceneObjectSelectorSource *source,
    const TheronV1SceneObjectSelector *resolved, bool stage_slot_empty,
    uint8_t *out)
{
    static const uint8_t slots[5] = {2u,3u,4u,5u,10u};
    if (!source || !resolved || !out || !stage_slot_empty ||
        source->tag != SELECTOR_TAG || resolved->table_index < 0x45u)
        return false;
    unsigned i = (unsigned)resolved->table_index - 0x45u;
    if (i >= THERON_SCENE_OBJECT_SELECTOR_ENTRIES || !source->available[i] ||
        resolved->descriptor_address != 0x7b70u + 5u * source->table_values[i] ||
        resolved->selector != source->selectors[i] ||
        memcmp(resolved->descriptor,source->descriptors[i],5u))
        return false;
    uint16_t bits = (uint16_t)(resolved->descriptor[3] |
                              (uint16_t)resolved->descriptor[4] << 8u);
    for (unsigned j = 0; j < 5u; ++j) {
        if (bits & source->slot_masks[j]) {
            *out = slots[j];
            return true;
        }
    }
    return false;
}
