#include "theron_v1_scene_record_payload_us.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t fnv(const uint8_t *p, size_t n)
{
    uint32_t h = UINT32_C(2166136261);
    while (n--) h = (h ^ *p++) * UINT32_C(16777619);
    return h;
}

int main(int argc, char **argv)
{
    static const uint32_t expected[8] = {
        0x33b873a7u,0x76e599f7u,0x58332411u,0x9c1be58eu,
        0xba29395cu,0x40b261adu,0x51c29905u,0x5141dc32u
    };
    if (argc != 3) return 2;
    const char *md5 = !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_US_ISO :
        !strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_US_BIN : NULL;
    if (!md5) return 2;
    FILE *f = fopen(argv[2],"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *media = malloc((size_t)length);
    Theron_V1_World *world = calloc(1,sizeof *world);
    assert(media && world && fread(media,1,(size_t)length,f) == (size_t)length);
    fclose(f);
    TheronV1SceneRecordPayloadUS snapshot, old;
    memset(&snapshot,0xa5,sizeof snapshot);
    old = snapshot;
    assert(!theron_v1_scene_record_payload_read_us(media,32,md5,&snapshot));
    assert(!memcmp(&snapshot,&old,sizeof snapshot));
    assert(!theron_v1_scene_record_payload_read_us(media,(size_t)length,
        THERON_TRACK02_MD5_JP_BIN,&snapshot));
    assert(!memcmp(&snapshot,&old,sizeof snapshot));
    assert(theron_v1_scene_record_payload_read_us(media,(size_t)length,md5,&snapshot));
    for (unsigned i=0; i<17; ++i) {
        assert(snapshot.records.valid_bounds[i] == (i<8));
        assert(snapshot.valid_tail[i] == (i<8));
        if (i<8) assert(fnv(snapshot.tail[i],32) == expected[i]);
        uint8_t table[64] = {0};
        TheronV1SceneRecordReceipt receipt;
        bool ok = theron_v1_scene_record_snapshot_bounds_us(&snapshot.records,
            (uint16_t)(0x0800u+i),3,table,sizeof table,&receipt);
        assert(ok == (i<8));
        if (ok) {
            uint8_t direct[64] = {0};
            TheronV1SceneRecordReceipt dr;
            assert(theron_v1_scene_record_bounds_from_handle_us(media,(size_t)length,
                md5,(uint16_t)(0x0800u+i),3,direct,sizeof direct,&dr));
            assert(!memcmp(table,direct,sizeof table));
            for (unsigned j=0; j<3; ++j) {
                unsigned k=3u+16u*j;
                assert(snapshot.records.bounds[i][j] ==
                    (uint16_t)(table[k] | (uint16_t)table[k+4u]<<8u));
            }
        }
    }
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)length,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    TheronV1SceneRecordRequestUS request = {1,0,0,0,1,0,0,0};
    TheronV1SceneRecordPayload out, before;
    memset(&out,0xa5,sizeof out); before = out;
    request.enabled = 0;
    assert(!theron_v1_scene_record_payload_bind_us(&snapshot,world,&request,&out));
    request.enabled = 1; request.busy = 1;
    assert(!theron_v1_scene_record_payload_bind_us(&snapshot,world,&request,&out));
    request.busy = 0; request.active_count = 4;
    assert(!theron_v1_scene_record_payload_bind_us(&snapshot,world,&request,&out));
    request.active_count = 0; request.stage = 4;
    assert(!theron_v1_scene_record_payload_bind_us(&snapshot,world,&request,&out));
    assert(!memcmp(&out,&before,sizeof out));
    request.stage = 0;
    const Theron_V1_Level *level = &world->levels[0][0];
    unsigned matches = 0;
    for (int y=0; y<level->height; ++y)
        for (int x=0; x<level->width; ++x) {
            request.x=x; request.y=y;
            uint16_t ref, ordinal;
            uint8_t table[45] = {0};
            TheronV1SceneRecordReceipt receipt;
            bool expected_ok = theron_v1_world_initial_ground_ref(world,1,0,x,y,
                &ref,&ordinal) && ordinal != UINT16_MAX &&
                theron_v1_scene_record_snapshot_bounds_us(&snapshot.records,ref,0,
                    table,sizeof table,&receipt);
            bool ok = theron_v1_scene_record_payload_bind_us(&snapshot,world,&request,&out);
            assert(ok == expected_ok);
            if (!ok) continue;
            unsigned i = receipt.selected_handle & 0x03ffu;
            assert(i<8 && out.ground_ref == ref && out.ground_ordinal == ordinal);
            assert(out.record.selected_handle == receipt.selected_handle);
            assert(!memcmp(out.tail,snapshot.tail[i],32));
            for (unsigned j=0; j<3; ++j)
                assert(out.bounds[j] == snapshot.records.bounds[i][j]);
            ++matches;
        }
    assert(matches > 0);
    printf("PASS: US scene text tails, 8 records, %u initial squares\n",matches);
    free(world); free(media);
    return 0;
}
