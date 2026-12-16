#include "theron_v1_scene_slot.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define SLOT_TAG UINT32_C(0x534c5431)

static bool read_jp(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, uint8_t *out, size_t length)
{
    size_t user = 0x81800u + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    return scene_media_copy_user(track,size,md5,user,out,length);
}

bool theron_v1_scene_slot_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneSlotSource *out)
{
    static const uint8_t retry[] = {
        0xa9,0x0a,0x85,0xb6,0xa6,0xba,0x20,0x8a,0xcb,0xd0,0x10,
        0xa0,0x14,0xa5,0xb3,0x39,0x7a,0x77,0xd0,0xc2,
        0xa5,0xb4,0x39,0x7b,0x77,0xd0,0xbb,
        0xa5,0xb9,0x85,0xb6,0xe6,0xb9,0x4c,0x82,0xcc};
    static const uint8_t index[] = {
        0x0a,0x0a,0x85,0x8a,0x8a,0x18,0x65,0x8a,0xa8,0x60};
    static const uint8_t init_cursor[] = {0xa9,0x0d,0x85,0xb9};
    static const uint8_t select[] = {
        0xa5,0xb6,0xa6,0xba,0x20,0x8a,0xcb,0xf0,0x03,0x4c,0x1b,0xcd};
    uint8_t check[sizeof retry];
    TheronV1SceneSlotSource result = {0};
    if (!out || !theron_v1_scene_stage_read(track,size,md5,&result.stages) ||
        !read_jp(track,size,md5,0x6a,0xcd1b,check,sizeof retry) ||
        memcmp(check,retry,sizeof retry) ||
        !read_jp(track,size,md5,0x68,0x5b8d,check,sizeof index) ||
        memcmp(check,index,sizeof index) ||
        !read_jp(track,size,md5,0x6a,0xcc32,check,sizeof init_cursor) ||
        memcmp(check,init_cursor,sizeof init_cursor) ||
        !read_jp(track,size,md5,0x6a,0xcc82,check,sizeof select) ||
        memcmp(check,select,sizeof select))
        return false;
    result.tag = SLOT_TAG;
    *out = result;
    return true;
}

static uint8_t slot_index(uint8_t stage, uint8_t direction)
{
    return (uint8_t)(4u * stage + direction);
}

static bool empty(const uint8_t *low, const uint8_t *high, uint8_t index)
{
    return low[index] == 0xff && high[index] == 0xff;
}

static TheronV1SceneSlotResult selected(uint8_t stage, uint8_t cursor,
    uint8_t direction, TheronV1SceneSlotSelection *out)
{
    TheronV1SceneSlotSelection result = {stage,cursor,slot_index(stage,direction)};
    *out = result;
    return THERON_SCENE_SLOT_SELECTED;
}

TheronV1SceneSlotResult theron_v1_scene_slot_select(
    const TheronV1SceneSlotSource *source, const uint8_t *descriptor,
    size_t descriptor_length, uint8_t direction, uint8_t cursor,
    const uint8_t *low, const uint8_t *high, size_t slot_count,
    TheronV1SceneSlotSelection *out)
{
    uint8_t stage;
    if (!source || source->tag != SLOT_TAG || !descriptor ||
        descriptor_length < 5u || !low || !high || slot_count < 256u || !out)
        return THERON_SCENE_SLOT_INVALID;
    if (theron_v1_scene_stage_candidate(&source->stages,descriptor,
                                        descriptor_length,&stage) &&
        empty(low,high,slot_index(stage,direction)))
        return selected(stage,cursor,direction,out);
    /* $CD1B checks stage 10 before each retry. $CD36 increments the
     * cursor after taking its old value as the next stage. */
    for (unsigned attempt=0; attempt<64u; ++attempt) {
        uint8_t ten_index = slot_index(10,direction);
        if (empty(low,high,ten_index) &&
            ((descriptor[3] & source->stages.masks[10][0]) ||
             (descriptor[4] & source->stages.masks[10][1])))
            return selected(10,cursor,direction,out);
        stage = cursor;
        cursor = (uint8_t)(cursor + 1u);
        if (empty(low,high,slot_index(stage,direction)))
            return selected(stage,cursor,direction,out);
    }
    return THERON_SCENE_SLOT_EXHAUSTED;
}
