#include "theron_v1_scene_a097_late.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long size=ftell(f);
    if (size<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *media=malloc((size_t)size);
    Theron_V1_World *world=calloc(1,sizeof *world);
    if (!media || !world || fread(media,1,(size_t)size,f)!=(size_t)size) return 1;
    fclose(f);
    TheronV1SceneA097LateSource source;
    assert(theron_v1_scene_a097_late_read(media,(size_t)size,md5,&source));
    TheronV1SceneA097LateSource saved=source;
    media[0]^=1u;
    assert(!theron_v1_scene_a097_late_read(media,(size_t)size,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source));
    media[0]^=1u;
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)size,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    int dungeon=world->current_dungeon,level=world->current_level;
    assert(dungeon>=1 && dungeon<=THERON_DUNGEON_COUNT);
    assert(level>=0 && level<THERON_MAX_LEVELS_PER_DUNGEON);
    const Theron_V1_Level *map=&world->levels[dungeon-1][level];
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    static const uint8_t store[6]={0x0b,8,5,0x0c,0x0a,7};
    for (unsigned zero=0;zero<2;++zero) {
        uint8_t bytes[0xbd],expected[0xbd];
        memset(bytes,0x55,sizeof bytes); memcpy(expected,bytes,sizeof bytes);
        TheronV1SceneA097Ram ram={.ram_2702=bytes,.ram_size=sizeof bytes};
        TheronV1SceneA097Tail tail={.next=7,.active=false};
        TheronV1SceneA097Late state={0};
        uint8_t x=zero?0:0xe0;
        assert(theron_v1_scene_a097_late_begin(&state,&source,&tail,&ram,x));
        expected[store[0]]=x;
        if (!x) expected[0x0d]=expected[0x0e]=expected[0x0f]=0x20;
        assert(!memcmp(bytes,expected,sizeof bytes));
        TheronV1SceneA000Result rejected,unchanged;
        memset(&rejected,0x55,sizeof rejected); unchanged=rejected;
        world->track02_spawn_source.authenticated=0;
        assert(!theron_v1_scene_a097_late_project(&state,&source,world,md5,&rejected));
        assert(!memcmp(&rejected,&unchanged,sizeof rejected));
        world->track02_spawn_source.authenticated=1;
        for (unsigned i=0;i<5;++i) {
            assert(state.next==i+8 && state.active);
            for (int y=0;y<map->height;++y) for (int px=0;px<map->width;++px)
                for (int d=0;d<4;++d) {
                    world->party.leader_x=px; world->party.leader_y=y;
                    world->party.leader_dir=d;
                    unsigned right=(unsigned)(d+1)&3u;
                    const uint8_t *args=source.args[i];
                    uint8_t tx=(uint8_t)(px+dx[d]*args[3]+dx[right]*args[4]);
                    uint8_t ty=(uint8_t)(y+dy[d]*args[3]+dy[right]*args[4]);
                    uint8_t tile=0;
                    if (tx<map->width && ty<map->height)
                        assert(theron_v1_world_track02_runtime_tile(world,dungeon,level,tx,ty,&tile));
                    TheronV1SceneA000Result out;
                    assert(theron_v1_scene_a097_late_project(&state,&source,world,md5,&out));
                    assert(out.target.x==tx && out.target.y==ty &&
                        out.target.final_direction==right && out.tile==tile &&
                        out.returned_x==(tile&0xe0));
                }
            assert(theron_v1_scene_a097_late_resume(&state,&source,&ram,x));
            expected[store[i+1]]=x;
            if (!x) switch (i) {
            case 0: expected[0x0e]=expected[0x0f]=0x38; break;
            case 1: expected[0x0f]=0x48; break;
            case 2: expected[0x16]=expected[0x17]=expected[0x18]=0xbf; break;
            case 3: expected[0x17]=expected[0x18]=0xa7; break;
            case 4: expected[0x18]=0x97; break;
            }
            assert(!memcmp(bytes,expected,sizeof bytes));
        }
        TheronV1SceneA000Result out,before;
        memset(&out,0x55,sizeof out); before=out;
        assert(!theron_v1_scene_a097_late_project(&state,&source,world,md5,&out));
        assert(!memcmp(&out,&before,sizeof out));
        assert(!theron_v1_scene_a097_late_resume(&state,&source,&ram,x));
    }
    free(world); free(media);
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        if (run(paths[i],ids[i])) return 1;
        ++tested;
    }
    if (!tested) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: live world and $A097 late return branches");
    return 0;
}
