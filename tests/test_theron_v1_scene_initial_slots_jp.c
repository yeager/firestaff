#include "theron_v1_scene_initial_slots_jp.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *kind,const char *path)
{
    const char *md5=!strcmp(kind,"bin") ? THERON_TRACK02_MD5_JP_BIN :
                    !strcmp(kind,"iso") ? THERON_TRACK02_MD5_JP_ISO : NULL;
    FILE *f;
    if (!md5 || !(f=fopen(path,"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long length=ftell(f);
    if (length<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    uint8_t *track=malloc((size_t)length);
    Theron_V1_World *world=calloc(1,sizeof *world);
    if (!track || !world || fread(track,1,(size_t)length,f)!=(size_t)length) {
        fclose(f); free(track); free(world); return 2;
    }
    fclose(f);
    TheronV1SceneInitialSlotsSource source;
    assert(theron_v1_scene_initial_slots_read_jp(track,(size_t)length,md5,&source));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(
        world,track,(size_t)length,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    uint8_t ram[THERON_SCENE_INITIAL_SLOTS_WINDOW_SIZE], expected[sizeof ram];
    memset(ram,0xa5,sizeof ram);
    memcpy(expected,ram,sizeof ram);
    for (unsigned i=0;i<0x78u;i+=4u) expected[i]=expected[0x78u+i]=0xff;
    /* Cold JP trace: stage 3/4/5 contain $D808/$D807/$D806. */
    for (unsigned i=0;i<3u;++i) {
        unsigned index=4u*(3u+i);
        expected[index]=(uint8_t)(8u-i);
        expected[0x78u+index]=0xd8;
    }
    unsigned count=99;
    assert(theron_v1_scene_initial_slots_jp(&source,world,1,0,1,0,0,
                                            ram,sizeof ram,&count));
    assert(count==3 && !memcmp(ram,expected,sizeof ram));
    assert(!theron_v1_scene_initial_slots_jp(&source,world,1,0,1,0,4,
                                             ram,sizeof ram,&count));
    assert(!theron_v1_scene_initial_slots_jp(&source,world,1,0,1,0,0,
                                             ram,sizeof ram-1,&count));
    assert(!theron_v1_scene_initial_slots_jp(&source,world,1,0,-1,0,0,
                                             ram,sizeof ram,&count));
    assert(count==3 && !memcmp(ram,expected,sizeof ram));
    track[0]^=1u;
    assert(!theron_v1_scene_initial_slots_read_jp(track,(size_t)length,md5,&source));
    free(track); free(world);
    puts("PASS: authenticated JP initial slot window and preserved directions");
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
                         getenv("FIRESTAFF_THERON_TRACK02_JP_ISO")};
    bool ran=false;
    for (unsigned i=0;i<2;++i) {
        if (paths[i]) {
            int result=run(i?"iso":"bin",paths[i]);
            if (result) return 1;
            ran=true;
        }
    }
    return ran?0:77;
}
