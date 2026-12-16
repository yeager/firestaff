#include "theron_v1_scene_startup_transition.h"
#include "theron_v1_scene_initial_bands.h"
#include "theron_v1_scene_live_stages.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exercise the bounded source events in order. Intervening drawing calls
 * and display timing remain outside this test. */
static void check_live_draw(const TheronV1SceneAssets *assets,
    TheronV1SceneStageSlot slots[4], uint8_t count)
{
    static Theron_V1_VdcDevice device;
    uint8_t previous=0xff, flags[6];
    TheronV1SceneDispatch dispatch;
    memcpy(flags,assets->neighbors.initial_flags,sizeof flags);
    theron_v1_vdc_device_init(&device);
    assert(theron_v1_scene_live_initial_bands_to_vdc(&device,assets,slots,
        count,&previous,0,flags));
    assert(previous==0);
    /* The caller admits the observed $CE55 event before $DA01. */
    assert(theron_v1_scene_stage_mark_ce55(slots,0));
    assert(theron_v1_scene_live_case1_to_vdc(&device,assets,slots,count,
        0,1,1,&dispatch));
    assert(dispatch.action==THERON_SCENE_DISPATCH_CASE1);
}

int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    bool jp=!strcmp(argv[1],"jp"), us=!strcmp(argv[1],"us");
    bool iso=!strcmp(argv[2],"iso"), bin=!strcmp(argv[2],"bin");
    if ((!jp && !us) || (!iso && !bin)) return 2;
    const char *md5=jp ? (iso ? THERON_TRACK02_MD5_JP_ISO : THERON_TRACK02_MD5_JP_BIN) :
                         (iso ? THERON_TRACK02_MD5_US_ISO : THERON_TRACK02_MD5_US_BIN);
    FILE *f=fopen(argv[3],"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length);
    Theron_V1_World *world=calloc(1,sizeof *world);
    assert(media && world && fread(media,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneStartupSource source, old;
    memset(&source,0xa5,sizeof source); old=source;
    assert(!theron_v1_scene_startup_source_read(media,32,md5,&source));
    assert(!memcmp(&source,&old,sizeof source));
    assert(theron_v1_scene_startup_source_read(media,(size_t)length,md5,&source));
    assert(source.region==(jp ? 1 : 2));
    TheronV1SceneRecordPayloadJP jp_payload;
    TheronV1SceneStageSourceUS us_source;
    if (jp) assert(theron_v1_scene_record_payload_read_jp(media,(size_t)length,md5,&jp_payload));
    else assert(theron_v1_scene_stage_source_read_us(media,(size_t)length,md5,&us_source));
    TheronV1SceneAssets assets;
    assert(theron_v1_scene_assets_read(media,(size_t)length,md5,&assets));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)length,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    TheronV1SceneRecordPayload receipt, old_receipt;
    memset(&receipt,0xa5,sizeof receipt); old_receipt=receipt;
    uint8_t override[7]={0};
    unsigned matches=0;
    const Theron_V1_Level *level=&world->levels[0][0];
    for (int y=0; y<level->height; ++y)
        for (int x=0; x<level->width; ++x) {
            uint16_t ref, ordinal;
            uint8_t table[45]={0};
            TheronV1SceneRecordReceipt record;
            if (!theron_v1_world_initial_ground_ref(world,1,0,x,y,&ref,&ordinal) ||
                ordinal==UINT16_MAX) continue;
            bool valid=jp ? theron_v1_scene_record_snapshot_bounds(&jp_payload.records,
                ref,0,table,sizeof table,&record) :
                theron_v1_scene_record_snapshot_bounds_us(&us_source.payload.records,
                ref,0,table,sizeof table,&record);
            if (!valid) continue;
            ++matches;
            if (jp) {
                TheronV1SceneStageOwnerJP s={0}, before;
                s.active_count=3; s.direction=1; before=s;
                s.busy=1;
                assert(!theron_v1_scene_startup_prepare_jp(&source,&s,&jp_payload,
                    world,1,0,x,y,0,0,0x2942,override,false,&receipt));
                s=before;
                assert(!theron_v1_scene_startup_prepare_jp(&source,&s,&jp_payload,
                    world,1,0,x,y,0,0,0x2942,override,true,&receipt));
                assert(!memcmp(&s,&before,sizeof s));
                assert(!theron_v1_scene_startup_prepare_jp(&source,&s,&jp_payload,
                    world,1,0,x,y,0,0,0x2943,override,false,&receipt));
                assert(!memcmp(&s,&before,sizeof s) &&
                    !memcmp(&receipt,&old_receipt,sizeof receipt));
                assert(theron_v1_scene_startup_prepare_jp(&source,&s,&jp_payload,
                    world,1,0,x,y,0,0,0x2942,override,false,&receipt));
                assert(s.enabled==1 && s.busy==1 && s.active_count==1 &&
                    s.random_seed==0x621a && s.words[0][0]==0x0660 &&
                    s.words[0][1]==0x063e && receipt.ground_ref==ref);
                if (matches==1) check_live_draw(&assets,s.slots,s.active_count);
            } else {
                TheronV1SceneStageOwnerUS s={0}, before;
                s.active_count=3; s.direction=1; before=s;
                s.busy=1;
                assert(!theron_v1_scene_startup_prepare_us(&source,&s,&us_source,
                    world,1,0,x,y,0,0,0x2942,override,false,&receipt));
                s=before;
                assert(!theron_v1_scene_startup_prepare_us(&source,&s,&us_source,
                    world,1,0,x,y,0,0,0x2942,override,true,&receipt));
                assert(!memcmp(&s,&before,sizeof s));
                assert(!theron_v1_scene_startup_prepare_us(&source,&s,&us_source,
                    world,1,0,x,y,0,0,0x2943,override,false,&receipt));
                assert(!memcmp(&s,&before,sizeof s) &&
                    !memcmp(&receipt,&old_receipt,sizeof receipt));
                assert(theron_v1_scene_startup_prepare_us(&source,&s,&us_source,
                    world,1,0,x,y,0,0,0x2942,override,false,&receipt));
                assert(s.enabled==1 && s.busy==1 && s.active_count==1 &&
                    s.random_seed==0x621a && s.words[0][0]==0x0660 &&
                    s.words[0][1]==0x063e && receipt.ground_ref==ref);
                if (matches==1) check_live_draw(&assets,s.slots,s.active_count);
            }
            receipt=old_receipt;
        }
    assert(matches>0);
    printf("PASS: %s cold transition, %u initial squares\n",jp ? "JP" : "US",matches);
    free(world); free(media);
    return 0;
}
