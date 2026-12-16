#include "theron_v1_scene_object_slot.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define OBJECT_SLOT_TAG UINT32_C(0x4f534c31)

bool theron_v1_scene_object_slot_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectSlotSource *out)
{
    static const uint8_t store[] = {
        0x20,0x3a,0x45,0x07,0x85,0xbb,0x86,0xba,0x8a,0x1a,0x85,0xb7,
        0x73,0x36,0x20,0xb5,0x20,0x02,0x00,0xa5,0x36,0xc9,0xff,
        0xd0,0x01,0x60,0xa5,0xbb,0xc9,0x1e,0x90,0x13,0xa5,0xbb,
        0x38,0xe9,0x1e,0x0a,0xaa,0xa5,0x36,0x9d,0x0a,0x2e,
        0xa5,0x37,0x9d,0x0b,0x2e,0x80,0x0f,0xa6,0xba,0x20,
        0x8d,0x5b,0xa5,0x36,0x99,0x0b,0x2c,0xa5,0x37,0x99,
        0x83,0x2c,0xa6,0xba,0x20,0x63,0xd6
    };
    TheronV1SceneObjectSlotSource result;
    uint8_t bytes[sizeof store];
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_scene_object_selector_read(track,size,md5,&result.selectors) ||
        !theron_v1_scene_slot_read(track,size,md5,&result.slots) ||
        !scene_media_copy_user(track,size,md5,
            0x81800u + 2u * 0x2000u + (0xd7d7u & 0x1fffu),
            bytes,sizeof bytes))
        return false;
    if (memcmp(bytes, store, sizeof store)) return false;
    result.tag = OBJECT_SLOT_TAG;
    *out = result;
    return true;
}

bool theron_v1_scene_object_slot_store_jp(
    const TheronV1SceneObjectSlotSource *source, uint16_t handle,
    uint8_t record_byte2, uint8_t direction, uint8_t cursor,
    uint8_t *ram, size_t ram_size, TheronV1SceneObjectSlotReceipt *receipt)
{
    TheronV1SceneObjectSlotReceipt result;
    TheronV1SceneSlotSelection slot;
    if (!source || source->tag != OBJECT_SLOT_TAG || !ram || !receipt ||
        ram_size < THERON_SCENE_OBJECT_SLOT_RAM_SIZE || direction >= 4u ||
        (handle & 0xffu) == 0xffu ||
        !theron_v1_scene_object_selector_resolve(&source->selectors,
            handle,record_byte2,&result.selector) ||
        theron_v1_scene_slot_select(&source->slots,result.selector.descriptor,5u,
            direction,cursor,ram,ram+0x78u,256u,&slot) != THERON_SCENE_SLOT_SELECTED ||
        slot.stage >= 30u)
        return false;
    result.handle = handle;
    result.stage = slot.stage;
    result.index = slot.index;
    result.next_cursor = slot.next_cursor;
    /* $D80A..$D818. Both addresses are indexed by (4*stage+direction). */
    ram[slot.index] = (uint8_t)handle;
    ram[0x78u + slot.index] = (uint8_t)(handle >> 8u);
    *receipt = result;
    return true;
}
