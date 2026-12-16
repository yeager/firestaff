#include "theron_v1_scene_record_payload_us.h"
#include "theron_v1_scene_text_us_internal.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define PAYLOAD_US_TAG UINT32_C(0x55535031)

bool theron_v1_scene_record_payload_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordPayloadUS *snapshot)
{
    TheronV1SceneRecordPayloadUS result;
    uint8_t bank[8192];
    if (!track || !md5 || !snapshot ||
        !theron_v1_scene_record_snapshot_read_us(track,size,md5,&result.records) ||
        !scene_media_copy_user(track,size,md5,0x82000u + 13u * 8192u,
                               bank,sizeof bank))
        return false;
    memset(result.tail,0,sizeof result.tail);
    memset(result.valid_tail,0,sizeof result.valid_tail);
    for (unsigned i=0; i<17u; ++i) {
        uint16_t words[3];
        bool valid = false;
        if (result.records.valid_bounds[i] &&
            theron_v1_scene_text_decode_us(bank,result.records.entries[99u+i],
                words,result.tail[i],&valid) &&
            !memcmp(words,result.records.bounds[i],sizeof words) && valid)
            result.valid_tail[i] = 1;
    }
    result.tag = PAYLOAD_US_TAG;
    *snapshot = result;
    return true;
}

bool theron_v1_scene_record_payload_bind_us(
    const TheronV1SceneRecordPayloadUS *snapshot, const Theron_V1_World *world,
    const TheronV1SceneRecordRequestUS *request, TheronV1SceneRecordPayload *out)
{
    if (!snapshot || snapshot->tag != PAYLOAD_US_TAG || !world || !request ||
        !out || !request->enabled || request->busy ||
        request->active_count >= 4u || request->stage >= 4u)
        return false;
    TheronV1SceneRecordPayload result = {0};
    uint8_t table[45] = {0};
    if (!theron_v1_world_initial_ground_ref(world,request->dungeon,
            request->level,request->x,request->y,&result.ground_ref,
            &result.ground_ordinal) || result.ground_ordinal == UINT16_MAX ||
        !theron_v1_scene_record_snapshot_bounds_us(&snapshot->records,
            result.ground_ref,0,table,sizeof table,&result.record))
        return false;
    unsigned index = result.record.selected_handle & 0x03ffu;
    if (index >= 17u || !snapshot->valid_tail[index]) return false;
    for (unsigned i=0; i<3u; ++i)
        result.bounds[i] = (uint16_t)(table[16u*i] |
            (uint16_t)table[16u*i+4u] << 8u);
    memcpy(result.tail,snapshot->tail[index],sizeof result.tail);
    result.stage = request->stage;
    *out = result;
    return true;
}
