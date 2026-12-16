#include "theron_v1_scene_initial_slots_jp.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define INITIAL_SLOTS_TAG UINT32_C(0x49534c31)

bool theron_v1_scene_initial_slots_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneInitialSlotsSource *out)
{
    static const uint8_t clear[] = {
        0xda,0xa9,0xff,0x9d,0x0b,0x2c,0xa9,0xff,0x9d,0x83,0x2c,
        0xe8,0xe8,0xe8,0xe8,0xe0,0x78,0x90,0xee,0xfa,0x60
    };
    TheronV1SceneInitialSlotsSource result;
    uint8_t bytes[sizeof clear];
    /* Bank $6C, logical $D54A, in the authenticated JP Track 02. */
    size_t off = 0x81800u + (0x6cu - 0x68u)*0x2000u + (0xd54au & 0x1fffu);
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,off,bytes,sizeof bytes) ||
        memcmp(bytes,clear,sizeof clear) ||
        !theron_v1_scene_object_slot_read_jp(track,size,md5,&result.slots))
        return false;
    result.tag=INITIAL_SLOTS_TAG;
    *out=result;
    return true;
}

bool theron_v1_scene_initial_slots_jp(const TheronV1SceneInitialSlotsSource *source,
    const Theron_V1_World *world, int dungeon, int level, int x, int y,
    uint8_t direction, uint8_t *window, size_t window_size, unsigned *count)
{
    uint8_t next[THERON_SCENE_INITIAL_SLOTS_WINDOW_SIZE];
    TheronV1SceneInitialType6 record;
    unsigned n=0;
    if (!source || source->tag!=INITIAL_SLOTS_TAG || !world || !window ||
        window_size<sizeof next || !count || direction>=4u)
        return false;
    memcpy(next,window,sizeof next);
    /* $D54A preserves X. $D54D/$D552 clear X, X+4, ... below $78. */
    for (unsigned i=direction;i<0x78u;i+=4u) {
        next[i]=0xffu;
        next[0x78u+i]=0xffu;
    }
    while (n<30u) {
        TheronV1SceneObjectSlotReceipt stored;
        uint8_t direct;
        if (!theron_v1_scene_initial_type6(world,dungeon,level,x,y,n,&record) ||
            !theron_v1_scene_object_slot_store_jp(&source->slots,record.handle,
                record.record_byte2,direction,0,next,sizeof next,&stored) ||
            !theron_v1_scene_stage_candidate(&source->slots.slots.stages,
                stored.selector.descriptor,5u,&direct) ||
            direct!=stored.stage || direct>=6u || stored.next_cursor!=0u)
            return false;
        ++n;
        if (record.next_ref==0xfffeu) {
            memcpy(window,next,sizeof next);
            *count=n;
            return true;
        }
    }
    return false;
}
