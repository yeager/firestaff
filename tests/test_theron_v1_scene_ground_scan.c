#include "theron_v1_scene_ground_scan.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; unsigned calls; bool fail; } Bank;

static bool view(void *context,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=context;
    ++b->calls;
    if (b->fail || bank!=0x74u) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}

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
    TheronV1SceneGroundScanSource source,saved;
    assert(theron_v1_scene_ground_scan_read(media,(size_t)size,md5,&source));
    saved=source; media[0]^=1;
    assert(!theron_v1_scene_ground_scan_read(media,(size_t)size,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source)); media[0]^=1;
    TheronV1SceneTileSetupSource setup_source;
    assert(theron_v1_scene_tile_setup_read(media,(size_t)size,md5,&setup_source));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)size,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    int dungeon=world->current_dungeon,level=world->current_level;
    Theron_V1_Level *map=&world->levels[dungeon-1][level];
    world->party.leader_x=map->width/2; world->party.leader_y=map->height/2;
    world->party.leader_dir=0;
    uint8_t ram[0x19]={0};
    TheronV1SceneDrawGate gate;
    assert(theron_v1_scene_draw_gate_next(&setup_source.gates,10,ram,sizeof ram,world,&gate)
        ==THERON_SCENE_DRAW_GATE_READY);
    assert(gate.target.x<map->width && gate.target.y<map->height);
    uint8_t *cell=&map->source_tiles[gate.target.y][gate.target.x], old=*cell;
    *cell=0x40u; /* Format-only fixture selecting the ground-scan branch. */
    TheronV1SceneTileSetup setup;
    assert(theron_v1_scene_tile_setup_next(&setup_source,10,ram,sizeof ram,world,&setup)
        ==THERON_SCENE_DRAW_GATE_READY && setup.route==THERON_TILE_SETUP_GROUND_SCAN);
    *cell=old;

    Bank bank={0};
    size_t base=(source.jp ? 0x81800u : 0x82000u)+12u*8192u;
    assert(scene_media_copy_user(media,(size_t)size,md5,base,bank.bytes,sizeof bank.bytes));
    unsigned table=source.jp ? 0x9e3u : 0x9b7u;
    for (unsigned h=0;h<=0xffffu;++h) {
        TheronV1SceneGroundScan state={0};
        assert(theron_v1_scene_ground_scan_begin(&state,&source,&setup,world,h,0x68,0x77));
        TheronV1SceneGroundScanStep out,before;
        memset(&out,0x55,sizeof out); before=out;
        unsigned type=(h>>10)&15u;
        uint16_t start=0,ptr=0;
        bool valid=false;
        if (type<4u && h!=0xfffeu) {
            start=(uint16_t)(bank.bytes[table+16u+type] |
                (unsigned)bank.bytes[table+32u+type]<<8u);
            ptr=(uint16_t)(start+(h&1023u)*bank.bytes[table+type]);
            unsigned last=type==3u ? 5u : 1u;
            valid=ptr>=0x6000u && ptr<=0x7fffu-last;
        }
        bank.calls=0;
        TheronV1SceneGroundScanResult result=
            theron_v1_scene_ground_scan_step(&state,&source,view,&bank,&out);
        if (type>=4u || h==0xfffeu) {
            assert(result==THERON_GROUND_SCAN_DONE && !state.active &&
                out.next_pc==(source.jp ? 0x5705u : 0x5707u) && !out.resolved &&
                state.handle==h && state.mpr3==0x77 && bank.calls==0);
        } else if (!valid) {
            assert(result==THERON_GROUND_SCAN_INVALID && state.active &&
                state.handle==h && state.mpr3==0x77 && !memcmp(&out,&before,sizeof out));
        } else {
            unsigned off=ptr-0x6000u;
            uint16_t next=(uint16_t)(bank.bytes[off] | (unsigned)bank.bytes[off+1]<<8u);
            assert(result==THERON_GROUND_SCAN_FOLLOW && state.active &&
                state.handle==next && state.mpr3==0x74 && out.handle==h &&
                out.next_handle==next && out.pointer==ptr && out.bank==0x74 &&
                out.type==type && out.resolved && out.write_4d==(type==3u) &&
                out.next_pc==(source.jp ? 0x568du : 0x568fu));
            if (type==3u) assert(out.value_4d==bank.bytes[off+5]>>4u);
        }
    }
    TheronV1SceneGroundScan state={0};
    assert(theron_v1_scene_ground_scan_begin(&state,&source,&setup,world,0,0x68,0x77));
    TheronV1SceneGroundScan saved_state=state;
    TheronV1SceneGroundScanStep out,before;
    memset(&out,0x55,sizeof out); before=out;
    bank.fail=true;
    assert(theron_v1_scene_ground_scan_step(&state,&source,view,&bank,&out)==THERON_GROUND_SCAN_INVALID);
    assert(!memcmp(&state,&saved_state,sizeof state) && !memcmp(&out,&before,sizeof out));
    state=(TheronV1SceneGroundScan){0};
    world->track02_spawn_source.source_md5[0]^=1;
    assert(!theron_v1_scene_ground_scan_begin(&state,&source,&setup,world,0,0x68,0x77));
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
    puts("PASS: source ground scan over all handle values");
    return 0;
}
