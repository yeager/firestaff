#include "theron_v1_scene_record_payload_jp.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define PAYLOAD_TAG UINT32_C(0x54515032)

static bool text_tail(const uint8_t bank[8192], uint16_t packed, uint8_t out[32])
{
    /* The observed $CBE4 mode copies plain text from bank $75.
     * Other packed flags require their own source mode handling. */
    if (packed & 7u) return false;
    unsigned start = 0x11d8u + (packed >> 3u);
    unsigned pos = 0, lines = 0;
    while (pos < 256u && start + pos < 8192u) {
        uint8_t c = bank[start + pos++];
        if (!c || (c & 0x80u)) return false;
        if (c == 0x0au && ++lines == 3u) break;
    }
    if (lines != 3u || pos + 46u > 256u || start + pos + 46u > 8192u)
        return false;
    /* Two skipped bytes, twelve bound digits, then the $D5DD tail. */
    for (unsigned i = 0; i < 46u; ++i) {
        uint8_t c = bank[start + pos + i];
        if (!c || (c & 0x80u)) return false;
    }
    for (unsigned i = 2; i < 14; ++i) {
        uint8_t c = bank[start + pos + i];
        if (c < 0x41u || c > 0x50u) return false;
    }
    memcpy(out, bank + start + pos + 14u, 32);
    return true;
}

bool theron_v1_scene_record_payload_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordPayloadJP *snapshot)
{
    if (!track || !md5 || !snapshot) return false;
    TheronV1SceneRecordPayloadJP result;
    uint8_t bank[8192];
    if (!theron_v1_scene_record_snapshot_read_jp(track, size, md5,
            &result.records) ||
        !scene_media_copy_user(track, size, md5,
            0x81800u + 13u * 8192u, bank, sizeof bank)) return false;
    memset(result.tail, 0, sizeof result.tail);
    memset(result.valid_tail, 0, sizeof result.valid_tail);
    for (unsigned i = 0; i < 17; ++i) {
        if (result.records.valid_bounds[i] &&
            text_tail(bank, result.records.entries[99u+i], result.tail[i]))
            result.valid_tail[i] = 1;
    }
    result.tag = PAYLOAD_TAG;
    *snapshot = result;
    return true;
}

bool theron_v1_scene_record_payload_bind_jp(
    const TheronV1SceneRecordPayloadJP *snapshot, const Theron_V1_World *world,
    const TheronV1SceneRecordRequestJP *request,
    TheronV1SceneRecordPayload *out)
{
    if (!snapshot || snapshot->tag != PAYLOAD_TAG || !world || !request ||
        !out || !request->enabled || request->busy ||
        request->active_count >= 4u || request->stage >= 4u) return false;
    TheronV1SceneRecordPayload result = {0};
    uint8_t table[45] = {0};
    if (!theron_v1_world_initial_ground_ref(world, request->dungeon,
            request->level, request->x, request->y, &result.ground_ref,
            &result.ground_ordinal) || result.ground_ordinal == UINT16_MAX ||
        !theron_v1_scene_record_snapshot_bounds(&snapshot->records,
            result.ground_ref, 0, table, sizeof table, &result.record))
        return false;
    unsigned index = result.record.selected_handle & 0x03ffu;
    if (index >= 17u || !snapshot->valid_tail[index]) return false;
    for (unsigned i = 0; i < 3; ++i)
        result.bounds[i] = (uint16_t)(table[16u*i] |
            (uint16_t)table[16u*i+4u] << 8u);
    memcpy(result.tail, snapshot->tail[index], sizeof result.tail);
    result.stage = request->stage;
    *out = result;
    return true;
}
