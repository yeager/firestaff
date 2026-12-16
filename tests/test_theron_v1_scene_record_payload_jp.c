#include "theron_v1_scene_record_payload_jp.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    assert(argc == 3);
    const char *md5 = !strcmp(argv[1], "iso") ? THERON_TRACK02_MD5_JP_ISO :
        !strcmp(argv[1], "bin") ? THERON_TRACK02_MD5_JP_BIN : NULL;
    assert(md5);
    FILE *f = fopen(argv[2], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *media = malloc((size_t)length);
    Theron_V1_World *world = calloc(1, sizeof *world);
    TheronV1SceneRecordPayloadJP snapshot, old_snapshot;
    assert(media && world && fread(media, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    memset(&snapshot, 0xa5, sizeof snapshot);
    old_snapshot = snapshot;
    assert(!theron_v1_scene_record_payload_read_jp(media, 32, md5, &snapshot));
    assert(!memcmp(&snapshot, &old_snapshot, sizeof snapshot));
    assert(theron_v1_scene_record_payload_read_jp(media, (size_t)length,
        md5, &snapshot));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media, (size_t)length, md5, THERON_DUNGEON_1_AKUTUBA, NULL, 0));
    TheronV1SceneRecordRequestJP request = {1, 0, 0, 0, 1, 0, 0, 0};
    TheronV1SceneRecordPayload payload, before;
    memset(&payload, 0xa5, sizeof payload);
    before = payload;
    request.enabled = 0;
    assert(!theron_v1_scene_record_payload_bind_jp(&snapshot, world, &request, &payload));
    request.enabled = 1; request.busy = 1;
    assert(!theron_v1_scene_record_payload_bind_jp(&snapshot, world, &request, &payload));
    request.busy = 0; request.active_count = 4;
    assert(!theron_v1_scene_record_payload_bind_jp(&snapshot, world, &request, &payload));
    request.active_count = 0; request.stage = 4;
    assert(!theron_v1_scene_record_payload_bind_jp(&snapshot, world, &request, &payload));
    assert(!memcmp(&payload, &before, sizeof payload));
    request.stage = 0;
    assert(theron_v1_scene_record_payload_bind_jp(&snapshot, world, &request, &payload));
    assert(payload.ground_ref == 0x0400 && payload.record.selected_handle == 0x0800 &&
        payload.record.followed == 1 && payload.record.descriptor_bank == 0x74 &&
        payload.record.descriptor_address == 0x774f && payload.record.packed == 0 &&
        payload.bounds[0] == 0x00af && payload.bounds[1] == 0x05dc &&
        payload.bounds[2] == 0x0032);
    const char *trace_path = getenv("FIRESTAFF_THERON_V1_STAGE_POST_TRACE");
    if (trace_path) {
        char line[2048];
        f = fopen(trace_path, "r");
        assert(f && fgets(line, sizeof line, f));
        fclose(f);
        char *text = strstr(line, "text=");
        assert(text && strstr(line, "pc=d5dd ") && strstr(line, "x=17 "));
        text += 5 + 2*0x17;
        for (unsigned i = 0; i < 32; ++i) {
            unsigned byte;
            assert(sscanf(text + 2*i, "%2x", &byte) == 1 && payload.tail[i] == byte);
        }
    }
    unsigned matched = 0;
    const Theron_V1_Level *level = &world->levels[0][0];
    for (int y = 0; y < level->height; ++y)
        for (int x = 0; x < level->width; ++x) {
            request.x = x; request.y = y;
            if (!theron_v1_scene_record_payload_bind_jp(&snapshot, world, &request, &payload))
                continue;
            uint8_t table[45] = {0};
            TheronV1SceneRecordReceipt receipt;
            assert(theron_v1_scene_record_snapshot_bounds(&snapshot.records,
                payload.ground_ref, 0, table, sizeof table, &receipt));
            assert(receipt.selected_handle == payload.record.selected_handle);
            for (unsigned i = 0; i < 3; ++i)
                assert(payload.bounds[i] == (uint16_t)(table[16*i] |
                    (uint16_t)table[16*i+4] << 8));
            ++matched;
        }
    assert(matched > 1);
    free(world); free(media);
    printf("PASS: JP initial map-to-text payload, %u squares\n", matched);
    return 0;
}
