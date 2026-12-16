#include "theron_v1_scene_slot.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define SLOT_TAG UINT32_C(0x534c5431)

static bool read_region(const uint8_t *track, size_t size, const char *md5,
    size_t base, unsigned bank, unsigned address, uint8_t *out, size_t length)
{
    size_t user = base + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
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
    static const uint8_t retry_us[] = {
        0xa9,0x0a,0x85,0xb6,0xa6,0xba,0x20,0x9d,0xcb,0xd0,0x10,
        0xa0,0x14,0xa5,0xb3,0x39,0x88,0x77,0xd0,0xc2,
        0xa5,0xb4,0x39,0x89,0x77,0xd0,0xbb,
        0xa5,0xb9,0x85,0xb6,0xe6,0xb9,0x4c,0x95,0xcc};
    static const uint8_t select_us[] = {
        0xa5,0xb6,0xa6,0xba,0x20,0x9d,0xcb,0xf0,0x03,0x4c,0x2e,0xcd};
    static const uint8_t occupancy[] = {
        0x20,0x8d,0x5b,0xb9,0x0b,0x2c,0xc9,0xff,0xd0,0x05,0xb9,0x83,0x2c,0xc9,0xff,0x60};
    static const uint8_t occupancy_us[] = {
        0x20,0x8f,0x5b,0xb9,0x0c,0x2c,0xc9,0xff,0xd0,0x05,0xb9,0x84,0x2c,0xc9,0xff,0x60};
    uint8_t check[sizeof retry];
    TheronV1SceneSlotSource result = {0};
    if (!out || !theron_v1_scene_stage_read(track,size,md5,&result.stages))
        return false;
    bool jp = scene_media_jp(md5);
    size_t base = jp ? 0x81800u : 0x82000u;
    if (!read_region(track,size,md5,base,0x6a,jp ? 0xcd1b : 0xcd2e,check,sizeof retry) ||
        memcmp(check,jp ? retry : retry_us,sizeof retry) ||
        !read_region(track,size,md5,base,0x68,jp ? 0x5b8d : 0x5b8f,check,sizeof index) ||
        memcmp(check,index,sizeof index) ||
        !read_region(track,size,md5,base,0x6a,jp ? 0xcc32 : 0xcc45,check,sizeof init_cursor) ||
        memcmp(check,init_cursor,sizeof init_cursor) ||
        !read_region(track,size,md5,base,0x6a,jp ? 0xcc82 : 0xcc95,check,sizeof select) ||
        memcmp(check,jp ? select : select_us,sizeof select) ||
        !read_region(track,size,md5,base,0x6a,jp ? 0xcb8a : 0xcb9d,check,sizeof occupancy) ||
        memcmp(check,jp ? occupancy : occupancy_us,sizeof occupancy))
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
