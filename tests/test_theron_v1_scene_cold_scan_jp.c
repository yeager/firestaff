#include "theron_v1_scene_cold_scan_jp.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; } Bank;
static bool get(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx;
    if (bank!=0x74) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}
static void slot(uint8_t *ram,unsigned row,uint16_t handle)
{
    ram[4u*row]=(uint8_t)handle;
    ram[0x78u+4u*row]=(uint8_t)(handle>>8);
}

static void test(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneColdScanSource source;
    assert(theron_v1_scene_cold_scan_read_jp(media,(size_t)len,md5,&source));
    Bank bank;
    assert(scene_media_copy_user(media,(size_t)len,md5,0x81800u+12u*8192u,
                                 bank.bytes,sizeof bank.bytes));
    media[0]^=1;
    assert(!theron_v1_scene_cold_scan_read_jp(media,(size_t)len,md5,&source));
    free(media);
    /* Slot values and order from the cold JP replay at frame 4233. */
    uint8_t ram[THERON_SCENE_RENDER_SLOT_RAM_SIZE]; memset(ram,0xff,sizeof ram);
    slot(ram,3,0xd808); slot(ram,4,0xd807); slot(ram,5,0xd806);
    TheronV1SceneColdScan r;
    assert(!theron_v1_scene_cold_scan_begin_jp(&source,0,1,0,0,1,ram,sizeof ram,&r));
    assert(theron_v1_scene_cold_scan_begin_jp(&source,1,1,0,0,1,ram,sizeof ram,&r));
    assert(r.route==THERON_COLD_SCAN_HANDLER && r.handle==0xd808 &&
           r.x==1 && r.y==0 && r.cursor==3 && r.direction==0);
    assert(theron_v1_scene_cold_scan_resume_jp(&source,&r,1,ram,sizeof ram,&r));
    assert(r.handle==0xd807 && r.cursor==4);
    assert(theron_v1_scene_cold_scan_resume_jp(&source,&r,1,ram,sizeof ram,&r));
    assert(r.handle==0xd806 && r.cursor==5);
    assert(theron_v1_scene_cold_scan_resume_jp(&source,&r,1,ram,sizeof ram,&r));
    assert(r.route==THERON_COLD_SCAN_GROUND && r.cursor==30 && r.x==1 && r.y==0);
    Theron_V1_World *world=calloc(1,sizeof *world); assert(world);
    world->source_initial_ground_verified[0]=1;
    world->level_loaded[0][0]=1;
    world->levels[0][0].source_header_verified=1;
    world->levels[0][0].width=2; world->levels[0][0].height=1;
    const uint8_t column[]={0x10}; const uint16_t refs[]={0xcc02};
    TheronV1ScenePostGroundState post={1,0,0xff,1,{1,2,3},{4,5,6}};
    uint8_t mpr=0x42, before=bank.bytes[0x17a5];
    assert(theron_v1_scene_cold_scan_ground_jp(&source,&r,world,1,0,column,1,
        0,refs,1,get,&bank,&mpr,&post,&r));
    assert(r.route==THERON_COLD_SCAN_DRAW_C807 && r.handle==0xcc02 &&
           mpr==0x74 && bank.bytes[0x17a5]==(before&0x80) &&
           !memcmp(post.old_292b,post.new_292e,3));
    free(world);
    /* A changed live slot is observed after the preceding handler. */
    slot(ram,4,0xd808);
    assert(theron_v1_scene_cold_scan_begin_jp(&source,1,1,0,0,1,ram,sizeof ram,&r));
    slot(ram,4,0xffff);
    assert(theron_v1_scene_cold_scan_resume_jp(&source,&r,1,ram,sizeof ram,&r));
    assert(r.handle==0xd806);
    slot(ram,4,0xdc00); /* unsupported handler type */
    assert(theron_v1_scene_cold_scan_begin_jp(&source,1,1,0,0,1,ram,sizeof ram,&r));
    assert(!theron_v1_scene_cold_scan_resume_jp(&source,&r,1,ram,sizeof ram,&r));
}

int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    if (!raw && !iso) return 77;
    if (raw) test(raw,THERON_TRACK02_MD5_JP_BIN);
    if (iso) test(iso,THERON_TRACK02_MD5_JP_ISO);
    puts("PASS: cold scan, live slot resumes, ground and draw handoff");
    return 0;
}
