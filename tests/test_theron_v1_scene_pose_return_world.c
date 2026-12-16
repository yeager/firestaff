#include "theron_v1_scene_pose_return_world.h"
#include "theron_v1_track02.h"
#include "theron_v1_startup_runtime_entry.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; unsigned reads; } Bank;
static bool view(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx;
    if (!b || bank!=0x74u) return false;
    ++b->reads;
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
    Bank *bank=calloc(1,sizeof *bank); assert(world && bank);
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,media,
        (size_t)length,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    TheronV1ScenePoseReturnWorldSource source,unused;
    assert(theron_v1_scene_pose_return_world_read(media,(size_t)length,md5,&source));
    assert(!theron_v1_scene_pose_return_world_read(media,(size_t)length,"wrong",&unused));
    for (unsigned i=0;i<8192u;++i) {
        size_t off=(jp?0x81800u:0x82000u)+12u*8192u+i;
        size_t pos=raw ? off/2048u*2352u+16u+off%2048u : off-(jp?224u:225u)*2048u;
        assert(pos<(size_t)length); bank->bytes[i]=media[pos];
    }
    TheronV1ScenePoseReturnLive live={{0,0,0,1},0,4,3,0x68,false};
    TheronV1ScenePoseReturnResult out,saved;
    unsigned reads=bank->reads;
    assert(theron_v1_scene_pose_return_world(&source,world,md5,&live,view,bank,&out)==
        THERON_POSE_RETURN_EXIT_C446);
    assert(!out.scanned && out.counter_b8_b9==0 && bank->reads==reads);
    live.pose.repeat_00a6=0; live.counter_b8_b9=1;
    assert(theron_v1_scene_pose_return_world(&source,world,md5,&live,view,bank,&out)==
        THERON_POSE_RETURN_EXIT_C446);
    assert(!out.scanned && out.counter_b8_b9==0 && bank->reads==reads);
    unsigned other=0,exit=0,decoded=0,invalid=0;
    for (int level=0;level<THERON_MAX_LEVELS_PER_DUNGEON;++level) {
        if (!world->level_loaded[0][level]) continue;
        world->current_dungeon=1; world->current_level=level;
        const Theron_V1_Level *map=&world->levels[0][level];
        for (int x=0;x<map->width;++x) for (int y=0;y<map->height;++y) {
            live.pose.x_00b4=(uint8_t)x; live.pose.y_00b5=(uint8_t)y;
            for (unsigned test=0;test<2;++test) {
                live.counter_b8_b9=test ? 2u : 0u;
                uint16_t counter=live.counter_b8_b9;
                assert(theron_v1_scene_pose_continue_resume(&source.continuation,0,&counter)==
                    THERON_POSE_CONTINUE_SCAN);
                TheronV1ScenePoseWorldStep step;
                TheronV1ScenePoseLoopRoute expected=theron_v1_scene_pose_world_step(
                    &source.world,world,md5,1,level,x,y,live.ad,live.b3,live.base_0000,
                    counter,&live.pose,view,bank,&step);
                memset(&out,0x55,sizeof out); saved=out;
                TheronV1ScenePoseReturnRoute actual=theron_v1_scene_pose_return_world(
                    &source,world,md5,&live,view,bank,&out);
                if (expected==THERON_POSE_LOOP_INVALID) {
                    assert(actual==THERON_POSE_RETURN_INVALID &&
                           !memcmp(&out,&saved,sizeof out)); ++invalid; continue;
                }
                assert(out.scanned && out.counter_b8_b9==counter && out.step.tile==step.tile);
                if (expected==THERON_POSE_LOOP_OTHER_C332) {
                    assert(actual==THERON_POSE_RETURN_OTHER_C332); ++other;
                } else if (expected==THERON_POSE_LOOP_EXIT_C446) {
                    assert(actual==THERON_POSE_RETURN_EXIT_C446); ++exit;
                } else {
                    assert(expected==THERON_POSE_LOOP_DECODE_C27A &&
                           actual==THERON_POSE_RETURN_DECODE_C27A);
                    assert(out.step.lookup.handle==step.lookup.handle &&
                           out.step.descriptor.pointer_3a==step.descriptor.pointer_3a &&
                           out.step.descriptor.counter_after_lookup==counter &&
                           !memcmp(&out.step.descriptor.pose,&step.descriptor.pose,
                                   sizeof step.descriptor.pose)); ++decoded;
                }
            }
        }
    }
    assert(other && decoded);
    memset(&out,0x55,sizeof out); saved=out;
    live.counter_b8_b9=2; live.decimal_mode=true;
    assert(theron_v1_scene_pose_return_world(&source,world,md5,&live,view,bank,&out)==
        THERON_POSE_RETURN_INVALID && !memcmp(&out,&saved,sizeof out));
    live.decimal_mode=false;
    assert(theron_v1_scene_pose_return_world(&source,world,"wrong",&live,view,bank,&out)==
        THERON_POSE_RETURN_INVALID && !memcmp(&out,&saved,sizeof out));
    world->track02_spawn_source.source_md5[0]^=1;
    assert(theron_v1_scene_pose_return_world(&source,world,md5,&live,view,bank,&out)==
        THERON_POSE_RETURN_INVALID && !memcmp(&out,&saved,sizeof out));
    (void)exit; (void)invalid;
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
    puts("PASS: authenticated post-draw world continuation");
    return 0;
}
