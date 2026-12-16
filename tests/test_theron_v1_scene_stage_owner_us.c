#include "theron_v1_scene_stage_owner_us.h"
#include "theron_v1_scene_bounds.h"
#include "theron_v1_scene_stage_words.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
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
    TheronV1SceneStageSourceUS source, old;
    memset(&source,0xa5,sizeof source); old=source;
    assert(!theron_v1_scene_stage_source_read_us(media,32,md5,&source));
    assert(!memcmp(&source,&old,sizeof source));
    assert(!theron_v1_scene_stage_source_read_us(media,(size_t)length,
        THERON_TRACK02_MD5_JP_BIN,&source));
    assert(!memcmp(&source,&old,sizeof source));
    assert(theron_v1_scene_stage_source_read_us(media,(size_t)length,md5,&source));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)length,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    TheronV1SceneStageOwnerUS state = {0}, before;
    TheronV1SceneRecordPayload receipt, previous;
    state.enabled=1; state.direction=1; state.random_seed=0x2942;
    before=state;
    memset(&receipt,0xa5,sizeof receipt); previous=receipt;
    uint8_t override[7]={0};
    assert(!theron_v1_scene_stage_prepare_us(&state,&source,world,
        1,0,0,0,override,true,&receipt));
    assert(!memcmp(&state,&before,sizeof state) &&
           !memcmp(&receipt,&previous,sizeof receipt));
    const Theron_V1_Level *level = &world->levels[0][0];
    unsigned matches=0;
    for (int y=0; y<level->height; ++y)
        for (int x=0; x<level->width; ++x) {
            TheronV1SceneRecordRequestUS req={1,0,x,y,1,0,0,0};
            TheronV1SceneRecordPayload payload;
            if (!theron_v1_scene_record_payload_bind_us(&source.payload,world,
                    &req,&payload)) continue;
            ++matches;
            if (matches == 1) {
                Theron_V1_Party party = world->party;
                world->party.leader_x=x;
                world->party.leader_y=y;
                world->party.leader_dir=1;
                TheronV1SceneStageOwnerUS projected=before;
                TheronV1SceneRecordPayload projected_receipt;
                assert(!theron_v1_scene_stage_prepare_party_us(&projected,&source,
                    world,THERON_TRACK02_MD5_JP_BIN,override,false,&projected_receipt));
                assert(!memcmp(&projected,&before,sizeof projected));
                assert(theron_v1_scene_stage_prepare_party_us(&projected,&source,
                    world,md5,override,false,&projected_receipt));
                assert(projected_receipt.ground_ref==payload.ground_ref);
                world->party=party;
            }
            state=before;
            assert(theron_v1_scene_stage_prepare_us(&state,&source,world,
                1,0,x,y,override,false,&receipt));
            assert(receipt.ground_ref == payload.ground_ref &&
                receipt.record.selected_handle == payload.record.selected_handle &&
                !memcmp(receipt.tail,payload.tail,32));
            assert(state.active_count==1 && state.busy==1 &&
                state.slots[0].direction==1 && state.slots[0].flags==4 &&
                state.slots[0].initial_direction==1);
            assert(state.random_seed==0x621a && state.words[0][0]==0x0660 &&
                state.words[0][1]==0x063e);
            uint8_t bounds[48]={0};
            assert(theron_v1_scene_bounds_store(bounds,sizeof bounds,0,payload.bounds));
            assert(!memcmp(state.bounds,bounds,sizeof bounds));
            TheronV1SceneStagePost post={0};
            uint32_t sum;
            assert(theron_v1_scene_stage_post(&post,0,payload.tail,false,&sum));
            assert(!memcmp(&state.post,&post,sizeof post) && state.sum==sum);
            TheronV1SceneStageOwnerUS busy=state;
            assert(!theron_v1_scene_stage_prepare_us(&state,&source,world,
                1,0,x,y,override,false,&receipt));
            assert(!memcmp(&state,&busy,sizeof state));
            state.busy=0;
            assert(theron_v1_scene_stage_prepare_us(&state,&source,world,
                1,0,x,y,override,false,&receipt));
            assert(state.active_count==2 && state.busy==2 &&
                state.slots[1].direction==2);
            state=before;
            override[0]=1;
            for (unsigned j=0; j<3; ++j) {
                override[1+2*j]=(uint8_t)payload.bounds[j];
                override[2+2*j]=(uint8_t)(payload.bounds[j]>>8u);
            }
            assert(theron_v1_scene_stage_prepare_us(&state,&source,world,
                1,0,x,y,override,false,&receipt));
            assert(!memcmp(state.bounds,bounds,sizeof bounds));
            override[0]=0;
        }
    assert(matches==8);
    old=source;
    media[(size_t)length/2]^=1u;
    assert(!theron_v1_scene_stage_source_read_us(media,(size_t)length,md5,&source));
    assert(!memcmp(&source,&old,sizeof source));
    printf("PASS: US source stage owner, %u initial squares\n",matches);
    free(world); free(media);
    return 0;
}
