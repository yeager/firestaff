#include "theron_v1_scene_pose_lookup_world.h"
#include "theron_v1_track02.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02_dungeon_map.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; } Bank;
static bool view(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx;
    if (bank!=0x74u) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}
static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    Theron_V1_World *world=calloc(1,sizeof *world);
    Bank *bank=malloc(sizeof *bank); assert(world && bank);
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,media,
        (size_t)length,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    TheronV1ScenePoseLookupWorldSource source;
    assert(theron_v1_scene_pose_lookup_world_read(media,(size_t)length,md5,&source));
    size_t off=(jp?0x81800u:0x82000u)+12u*8192u;
    for (unsigned i=0;i<8192u;++i,++off) {
        size_t pos=raw ? off/2048u*2352u+16u+off%2048u : off-(jp?224u:225u)*2048u;
        assert(pos<(size_t)length); bank->bytes[i]=media[pos];
    }
    unsigned matched=0; bool tested_overlay=false, tested_reference=false;
    for (int level=0;level<THERON_MAX_LEVELS_PER_DUNGEON;++level) {
        if (!world->level_loaded[0][level]) continue;
        const Theron_V1_Level *map=&world->levels[0][level];
        for (int x=0;x<map->width;++x) for (int y=0;y<map->height;++y) {
            uint16_t handle,ordinal;
            assert(theron_v1_world_initial_ground_ref(world,1,level,x,y,&handle,&ordinal));
            TheronV1ScenePoseLookup result;
            bool ok=theron_v1_scene_pose_lookup_world(&source,world,md5,1,level,x,y,
                                                       view,bank,&result);
            assert(ok==(ordinal!=UINT16_MAX));
            if (!ok) continue;
            assert(result.handle==handle && result.ordinal==ordinal); ++matched;
            if (!tested_reference) {
                unsigned at=result.reference_address-0x6000u;
                bank->bytes[at]^=1u;
                assert(!theron_v1_scene_pose_lookup_world(&source,world,md5,1,level,
                    x,y,view,bank,&result));
                bank->bytes[at]^=1u; tested_reference=true;
            }
            if (!tested_overlay) {
                unsigned family=map->source_tiles[y][x]>>5u;
                unsigned mask=family==THERON_TILE_PIT?8u:family==THERON_TILE_FAKEWALL?4u:0u;
                if (mask) {
                    world->source_square_state_count=1;
                    world->source_square_states[0]=(Theron_V1_SourceSquareState){
                        .dungeon_id=1,.level=level,.x=x,.y=y,
                        .tile=(uint8_t)(map->source_tiles[y][x]^mask)};
                    assert(theron_v1_scene_pose_lookup_world(&source,world,md5,1,level,
                        x,y,view,bank,&result));
                    assert(result.handle==handle && result.ordinal==ordinal);
                    world->source_square_states[0].tile^=0x10u;
                    assert(!theron_v1_scene_pose_lookup_world(&source,world,md5,1,level,
                        x,y,view,bank,&result));
                    world->source_square_state_count=0; tested_overlay=true;
                }
            }
        }
    }
    assert(matched && tested_overlay && tested_reference);
    TheronV1ScenePoseLookup out={0x1234,0x5678,0x9abc,0xde},saved=out;
    assert(!theron_v1_scene_pose_lookup_world(&source,world,"wrong",1,0,0,0,view,bank,&out));
    world->track02_spawn_source.source_md5[0]^=1;
    assert(!theron_v1_scene_pose_lookup_world(&source,world,md5,1,0,0,0,view,bank,&out));
    world->track02_spawn_source.source_md5[0]^=1;
    world->track02_spawn_source.authenticated=0;
    assert(!theron_v1_scene_pose_lookup_world(&source,world,md5,1,0,0,0,view,bank,&out));
    assert(!memcmp(&out,&saved,sizeof out));
    free(bank); free(world); free(media);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp,raw; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true,false},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false,true},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false,false}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        check(path,variants[i].md5,variants[i].jp,variants[i].raw);
        ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authenticated runtime world descriptor lookup");
    return 0;
}
