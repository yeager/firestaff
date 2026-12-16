#include "theron_v1_scene_object_call.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *media=malloc((size_t)n);
    Theron_V1_World *world=calloc(1,sizeof *world);
    if (!media || !world || fread(media,1,(size_t)n,f)!=(size_t)n) return 1;
    fclose(f);
    TheronV1SceneObjectCallSource source,save;
    assert(theron_v1_scene_object_call_read(media,(size_t)n,md5,&source));
    save=source; media[0]^=1;
    assert(!theron_v1_scene_object_call_read(media,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); media[0]^=1;
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    const uint16_t entries[2][3]={{0xb322,0xb3eb,0xb4b4},{0xb29f,0xb368,0xb431}};
    const uint16_t calls[2][3]={{0xb334,0xb3fd,0xb4ba},{0xb2b1,0xb37a,0xb437}};
    const uint16_t skips[2][3]={{0xb355,0xb41e,0xb4d1},{0xb2d2,0xb39b,0xb44e}};
    unsigned region=jp ? 1u : 0u;
    size_t base=(jp ? 0x81800u : 0x82000u)+8u*8192u;
    for (unsigned i=0;i<3;++i) {
        TheronV1SceneTileSetup setup={0};
        setup.gate.index=5u+i; setup.gate.draw_entry=entries[region][i];
        uint8_t code[7],ram[8192],original[8192];
        unsigned count=i==2 ? 4u : 7u;
        assert(scene_media_copy_user(media,(size_t)n,md5,
            base+((calls[region][i]+3u)&8191u),code,count));
        for (unsigned flag=0;flag<256;++flag) {
            for (unsigned j=0;j<sizeof ram;++j) ram[j]=(uint8_t)(j*13u+flag);
            ram[0x47]=(uint8_t)flag; memcpy(original,ram,sizeof ram);
            TheronV1SceneObjectCall out;
            assert(theron_v1_scene_object_call_begin(&source,&setup,world,0x70,
                                                     ram,sizeof ram,&out));
            if (i<2) {
                unsigned lo=i ? 0x713u : 0x710u, hi=i ? 0x719u : 0x716u;
                original[0x71d]=original[lo]; original[0x71e]=original[hi];
            }
            assert(!memcmp(ram,original,sizeof ram));
            if (flag) {
                assert(out.next_pc==skips[region][i] && !out.call_pc &&
                    !out.inline_pc && !out.inline_size);
            } else {
                assert(out.next_pc==0xc1df && out.call_pc==calls[region][i] &&
                    out.inline_pc==calls[region][i]+3u && out.inline_size==count &&
                    !memcmp(out.inline_bytes,code,count));
            }
        }
        TheronV1SceneObjectCall out,before;
        memset(&out,0x55,sizeof out); before=out;
        memcpy(ram,original,sizeof ram);
        assert(!theron_v1_scene_object_call_begin(&source,&setup,world,0x71,ram,sizeof ram,&out));
        assert(!memcmp(ram,original,sizeof ram) && !memcmp(&out,&before,sizeof out));
        setup.gate.draw_entry^=1;
        assert(!theron_v1_scene_object_call_begin(&source,&setup,world,0x70,ram,sizeof ram,&out));
        assert(!memcmp(ram,original,sizeof ram) && !memcmp(&out,&before,sizeof out));
    }
    world->track02_spawn_source.source_md5[0]^=1;
    TheronV1SceneTileSetup setup={0}; setup.gate.index=5; setup.gate.draw_entry=entries[region][0];
    uint8_t ram[8192]={0};
    TheronV1SceneObjectCall out;
    assert(!theron_v1_scene_object_call_begin(&source,&setup,world,0x70,ram,sizeof ram,&out));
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
        if (run(paths[i],ids[i],i<2)) return 1;
        ++tested;
    }
    if (!tested) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: source-selected object call entries");
    return 0;
}
