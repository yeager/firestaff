#include "theron_v1_scene_a000_world.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool project(unsigned i,const TheronV1SceneA000WorldSource *source,
    const TheronV1SceneA097Calls *calls,const TheronV1SceneA097Tail *tail,
    const Theron_V1_World *world,const char *md5,TheronV1SceneA000Result *out)
{
    return i<5u ? theron_v1_scene_a000_world_project(source,calls,world,md5,out) :
                  theron_v1_scene_a000_world_tail_project(source,tail,world,md5,out);
}

static int run(const char *path, const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long size=ftell(f);
    if (size<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *media=malloc((size_t)size);
    Theron_V1_World *world=calloc(1,sizeof *world);
    if (!media || !world || fread(media,1,(size_t)size,f)!=(size_t)size) return 1;
    fclose(f);
    TheronV1SceneA000WorldSource source;
    assert(theron_v1_scene_a000_world_read(media,(size_t)size,md5,&source));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)size,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    int dungeon=world->current_dungeon, level=world->current_level;
    assert(dungeon>=1 && dungeon<=THERON_DUNGEON_COUNT);
    assert(level>=0 && level<THERON_MAX_LEVELS_PER_DUNGEON);
    const Theron_V1_Level *map=&world->levels[dungeon-1][level];
    assert(map->source_header_verified);
    static const int dx[4]={0,1,0,-1}, dy[4]={-1,0,1,0};
    uint8_t ram_bytes[0xbd]={0};
    TheronV1SceneA097Ram ram={.ram_2702=ram_bytes,.ram_size=sizeof ram_bytes};
    TheronV1SceneA097Calls calls={0};
    assert(theron_v1_scene_a097_calls_begin(&calls,&source.calls,&ram,0,false));
    TheronV1SceneA097Tail tail={0};
    bool tested_mutation=false;
    for (unsigned i=0;i<8u;++i) {
        TheronV1SceneA000Result out;
        for (int y=0;y<map->height;++y) for (int x=0;x<map->width;++x)
            for (int facing=0;facing<4;++facing) {
                world->party.leader_x=x; world->party.leader_y=y;
                world->party.leader_dir=facing;
                unsigned right=(unsigned)(facing+1)&3u;
                const uint8_t *args=source.calls.calls.calls[i];
                uint8_t tx=(uint8_t)(x+dx[facing]*args[3]+dx[right]*args[4]);
                uint8_t ty=(uint8_t)(y+dy[facing]*args[3]+dy[right]*args[4]);
                uint8_t tile=0;
                if (tx<map->width && ty<map->height)
                    assert(theron_v1_world_track02_runtime_tile(world,dungeon,level,tx,ty,&tile));
                assert(project(i,&source,&calls,&tail,world,md5,&out));
                assert(out.target.x==tx && out.target.y==ty &&
                    out.target.final_direction==right && out.tile==tile &&
                    out.returned_x==(tile&0xe0u));
                if (!tested_mutation && tx<map->width && ty<map->height) {
                    /* Format-only overlay fixture on a temporarily changed
                     * source tile. Restore the authentic map immediately. */
                    uint8_t *base=&world->levels[dungeon-1][level].source_tiles[ty][tx];
                    uint8_t saved_tile=*base;
                    *base=0x40u;
                    world->source_square_state_count=1;
                    world->source_square_states[0]=(Theron_V1_SourceSquareState){
                        .dungeon_id=dungeon,.level=level,.x=tx,.y=ty,.tile=0x48u};
                    assert(project(i,&source,&calls,&tail,world,md5,&out));
                    assert(out.tile==0x48u && out.returned_x==0x40u);
                    world->source_square_states[0].tile=0x60u;
                    TheronV1SceneA000Result saved=out;
                    assert(!project(i,&source,&calls,&tail,world,md5,&out));
                    assert(!memcmp(&out,&saved,sizeof out));
                    world->source_square_state_count=0;
                    *base=saved_tile;
                    tested_mutation=true;
                }
            }
        assert(project(i,&source,&calls,&tail,world,md5,&out));
        if (i<5u) {
            assert(theron_v1_scene_a097_calls_resume(&calls,&source.calls,&ram,out.returned_x));
            assert(ram_bytes[source.calls.offsets[i]]==out.returned_x);
            if (i==4u)
                assert(theron_v1_scene_a097_tail_begin(&tail,&source.calls,&calls,&ram,
                                                       out.returned_x));
        } else if (i<7u) {
            assert(theron_v1_scene_a097_tail_resume(&tail,&ram,out.returned_x));
        }
    }
    assert(tested_mutation);
    TheronV1SceneA000Result out, before;
    memset(&out,0x55,sizeof out); before=out;
    assert(!theron_v1_scene_a000_world_project(&source,&calls,world,md5,&out));
    assert(theron_v1_scene_a000_world_tail_project(&source,&tail,world,md5,&out));
    memset(&out,0x55,sizeof out); before=out;
    tail.active=true;
    assert(!theron_v1_scene_a000_world_tail_project(&source,&tail,world,md5,&out));
    tail.active=false; tail.next=8;
    assert(!theron_v1_scene_a000_world_tail_project(&source,&tail,world,md5,&out));
    calls=(TheronV1SceneA097Calls){0};
    assert(theron_v1_scene_a097_calls_begin(&calls,&source.calls,&ram,0,false));
    assert(!theron_v1_scene_a000_world_project(&source,&calls,world,"wrong",&out));
    Theron_Track02SpawnSource saved_media=world->track02_spawn_source;
    world->track02_spawn_source.authenticated=0;
    assert(!theron_v1_scene_a000_world_project(&source,&calls,world,md5,&out));
    world->track02_spawn_source=saved_media;
    world->track02_spawn_source.source_md5[0]^=1;
    assert(!theron_v1_scene_a000_world_project(&source,&calls,world,md5,&out));
    world->track02_spawn_source=saved_media;
    world->party.leader_dir=4;
    assert(!theron_v1_scene_a000_world_project(&source,&calls,world,md5,&out));
    world->party.leader_dir=0;
    world->source_square_state_count=THERON_MAX_SOURCE_SQUARE_STATES+1u;
    assert(!theron_v1_scene_a000_world_project(&source,&calls,world,md5,&out));
    assert(!memcmp(&out,&before,sizeof out));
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
    for (unsigned i=0;i<4u;++i) if (paths[i]) {
        if (run(paths[i],ids[i])) return 1;
        ++tested;
    }
    if (!tested) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: live world map projection at eight authenticated $A000 calls");
    return 0;
}
