#include "theron_v1_scene_ground_bridge.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; unsigned reads; uint8_t bank; } Bank;
static bool view(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx;
    ++b->reads;
    if (bank!=b->bank) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}
static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)n);
    Theron_V1_World *world=calloc(1,sizeof *world);
    assert(media && world && fread(media,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneGroundBridgeSource source,save;
    assert(theron_v1_scene_ground_bridge_read(media,(size_t)n,md5,&source));
    save=source; media[0]^=1;
    assert(!theron_v1_scene_ground_bridge_read(media,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); media[0]^=1;
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,media,
        (size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    const Theron_V1_Level *map=&world->levels[world->current_dungeon-1][world->current_level];
    Bank bank={.bank=0x74};
    assert(scene_media_copy_user(media,(size_t)n,md5,
        (source.projection.jp?0x81800u:0x82000u)+12u*8192u,bank.bytes,sizeof bank.bytes));
    size_t off=source.projection.jp?0x931u:0x905u;
    size_t dim=source.projection.jp?0x91du:0x8f1u;
    TheronV1SceneDirectionPrefix selector={0,bank.bytes[dim],bank.bytes[dim+4],0x74};
    assert(selector.extent_2d==map->width && selector.extent_2e==map->height);
    TheronV1SceneTileSetup setup={0};
    setup.route=THERON_TILE_SETUP_EXTERNAL_5678;
    setup.next_pc=source.projection.jp?0x5678:0x567a;
    for (unsigned sample=0;sample<256;++sample) {
        bank.bytes[off]=(uint8_t)sample; /* Controlled live bank value. */
        for (unsigned x=0;x<256;x+=17) for (unsigned y=0;y<256;y+=17) {
            setup.gate.target.x=(uint8_t)x; setup.gate.target.y=(uint8_t)y;
            TheronV1SceneGroundProjection got,expected;
            unsigned reads=bank.reads;
            assert(theron_v1_scene_ground_bridge_project(&source,&setup,world,&selector,
                0x68,view,&bank,true,&got));
            assert(bank.reads==reads+1);
            TheronV1SceneGroundLive live={0,selector.extent_2d,selector.extent_2e,(uint8_t)sample};
            assert(theron_v1_scene_ground_project(&source.projection,&setup,world,&live,
                0x68,view,&bank,true,&expected));
            assert(got.sample==sample && got.value_4d==(got.remainder_0b<sample ?
                got.remainder_0b+1u:0u));
            assert(got.b6_word==expected.b6_word && got.b8_word==expected.b8_word &&
                got.dividend==expected.dividend && got.value_4d==expected.value_4d &&
                got.scan_setup.next_pc==expected.scan_setup.next_pc && got.mpr3==0x74);
        }
    }
    TheronV1SceneGroundProjection out,before;
    memset(&out,0x55,sizeof out); before=out;
    bank.bank=0x75;
    assert(!theron_v1_scene_ground_bridge_project(&source,&setup,world,&selector,
        0x68,view,&bank,true,&out));
    bank.bank=0x74; ++selector.extent_2d;
    assert(!theron_v1_scene_ground_bridge_project(&source,&setup,world,&selector,
        0x68,view,&bank,true,&out));
    --selector.extent_2d;
    assert(!theron_v1_scene_ground_bridge_project(&source,&setup,world,&selector,
        0x68,view,&bank,false,&out));
    setup.route=THERON_TILE_SETUP_GROUND_SCAN;
    assert(!theron_v1_scene_ground_bridge_project(&source,&setup,world,&selector,
        0x68,view,&bank,true,&out));
    assert(!memcmp(&out,&before,sizeof out));
    free(world); free(media); return 0;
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
    if (!tested) return 77;
    puts("PASS: source ground bridge"); return 0;
}
