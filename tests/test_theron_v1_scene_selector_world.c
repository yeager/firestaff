#include "theron_v1_scene_selector_world.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f);
    assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)n);
    Theron_V1_World *world=calloc(1,sizeof *world);
    assert(media && world && fread(media,1,(size_t)n,f)==(size_t)n);
    fclose(f);
    TheronV1SceneSelectorWorldSource source;
    assert(theron_v1_scene_selector_world_read(media,(size_t)n,md5,&source));
    bool jp=scene_media_jp(md5);
    uint8_t bytes[8192];
    assert(scene_media_copy_user(media,(size_t)n,md5,
        (jp?0x81800u:0x82000u)+12u*8192u,bytes,sizeof bytes));
    TheronV1ScenePaletteBank bank={0x74,bytes,sizeof bytes};
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    const Theron_V1_Level *map=&world->levels[world->current_dungeon-1][world->current_level];
    size_t off=jp?0x91du:0x8f1u;
    /* Cold source caller X=$00, while party facing is $01. */
    world->party.leader_dir=1;
    assert(map->width==bytes[off] && map->height==bytes[off+4]);
    TheronV1SceneDirectionPrefix state={0xff,0,0,0};
    assert(theron_v1_scene_selector_world_prefix(&source,world,0,0x68,&bank,&state)==
           THERON_PALETTE_DIRECTION_CONTINUE_4F83);
    assert(state.direction_29==0 && state.extent_2d==bytes[off] &&
           state.extent_2e==bytes[off+4] && state.mpr3==0x74);
    TheronV1SceneDirectionPrefix saved=state;
    assert(theron_v1_scene_selector_world_prefix(&source,world,0,0x68,NULL,&state)==
           THERON_PALETTE_DIRECTION_UNCHANGED);
    assert(!memcmp(&state,&saved,sizeof state));
    assert(theron_v1_scene_selector_world_prefix(&source,world,1,0x68,&bank,&state)==
           THERON_PALETTE_DIRECTION_INVALID);
    assert(!memcmp(&state,&saved,sizeof state));
    bank.bank=0x75;
    assert(theron_v1_scene_selector_world_prefix(&source,world,1,0x68,&bank,&state)==
           THERON_PALETTE_DIRECTION_INVALID);
    assert(!memcmp(&state,&saved,sizeof state));
    bank.bank=0x74;
    assert(theron_v1_scene_selector_world_prefix(&source,world,4,0x68,&bank,&state)==
           THERON_PALETTE_DIRECTION_INVALID);
    world->track02_spawn_source.source_md5[0]^=1;
    assert(theron_v1_scene_selector_world_prefix(&source,world,0,0x68,NULL,&state)==
           THERON_PALETTE_DIRECTION_INVALID);
    assert(!memcmp(&state,&saved,sizeof state));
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
    puts("PASS: source world selector mapping");
    return 0;
}
