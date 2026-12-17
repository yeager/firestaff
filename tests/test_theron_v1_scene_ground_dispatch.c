#include "theron_v1_scene_ground_dispatch.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; unsigned calls; bool fail; } Bank;
static bool view(void *ctx,uint8_t id,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx; ++b->calls;
    if (b->fail || id!=0x74) return false;
    *out=(TheronV1SceneGroundBank){id,b->bytes,sizeof b->bytes};
    return true;
}

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *media=malloc((size_t)n);
    Theron_V1_World *world=calloc(1,sizeof *world);
    if (!media || !world || fread(media,1,(size_t)n,f)!=(size_t)n) return 1;
    fclose(f);
    TheronV1SceneGroundDispatchSource source,saved;
    assert(theron_v1_scene_ground_dispatch_read(media,(size_t)n,md5,&source));
    saved=source; media[0]^=1;
    assert(!theron_v1_scene_ground_dispatch_read(media,(size_t)n,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source)); media[0]^=1;
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media,(size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    Bank bank={0};
    size_t base=source.jp ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(media,(size_t)n,md5,base+12u*8192u,
                                 bank.bytes,sizeof bank.bytes));
    uint8_t commands[30];
    assert(scene_media_copy_user(media,(size_t)n,md5,base+8u*8192u+
        ((source.jp ? 0xb0d1u : 0xb154u)&8191u),commands,sizeof commands));
    assert(commands[0]==0xa2 && commands[1]==0 && commands[2]==0x20 &&
        commands[5]==0x20 && commands[26]==0xff);
    TheronV1SceneTileSetup setup={0};
    setup.gate.draw_entry=source.jp ? 0xb09e : 0xb121;
    for (unsigned dir=0;dir<4;++dir) {
      for (unsigned selector=0;selector<4;++selector) {
        world->party.leader_dir=(int)dir;
        for (unsigned family=0x20;family<=0xe0;family+=0x20) {
            setup.value_47=(uint8_t)family;
            for (unsigned low=0;low<32;++low) {
                setup.low=(uint8_t)low;
                for (unsigned value=0;value<256;++value) {
                    TheronV1SceneGroundDispatch out,before;
                    memset(&out,0x55,sizeof out); before=out;
                    unsigned pointer=(unsigned)bank.bytes[(source.jp?0xa2bu:0x9ffu)+2*selector] |
                        (unsigned)bank.bytes[(source.jp?0xa2cu:0xa00u)+2*selector]<<8;
                    unsigned addr=(pointer+value-1u)&65535u;
                    bool valid=!value || (addr>=0x6000u && addr<0x8000u);
                    bool ok=theron_v1_scene_ground_dispatch(&source,&setup,world,0x68,(uint8_t)selector,
                        (uint8_t)value,(uint8_t)family,(uint8_t)low,view,&bank,&out);
                    assert(ok==valid);
                    if (!ok) { assert(!memcmp(&out,&before,sizeof out)); continue; }
                    assert(out.descriptor_written==(value!=0));
                    if (value) {
                        unsigned idx=(bank.bytes[source.jp?0x1039:0x100d]+
                            3u*bank.bytes[addr-0x6000u])&255u;
                        assert(out.mpr3_at_lookup==0x74 &&
                            out.descriptor[0]==bank.bytes[(source.jp?0x1042:0x1016)+idx] &&
                            out.descriptor[1]==bank.bytes[(source.jp?0x1048:0x101c)+idx] &&
                            out.descriptor[2]==bank.bytes[(source.jp?0x104e:0x1022)+idx] &&
                            out.descriptor[3]==bank.bytes[source.jp?0x1054:0x1028]);
                    }
                    unsigned count=0;
                    for (unsigned i=0;i<6;++i) {
                        unsigned pos=8+3*i, tag=commands[pos], fam=tag&0xe0;
                        if (!(fam==0xe0 ? tag==family : fam==family &&
                            (!(tag&31u) || ((tag&31u)&low)))) continue;
                        assert(count<out.count);
                        assert(out.handler[count++]==(unsigned)(commands[pos+1] | commands[pos+2]<<8));
                    }
                    assert(count==out.count);
                }
            }
        }
    }
    }
    TheronV1SceneGroundDispatch out,before;
    memset(&out,0x55,sizeof out); before=out;
    bank.fail=true; setup.value_47=0x40;
    assert(!theron_v1_scene_ground_dispatch(&source,&setup,world,0x68,4,0,0x40,0,view,&bank,&out));
    assert(!theron_v1_scene_ground_dispatch(&source,&setup,world,0x68,0,1,0x40,0,view,&bank,&out));
    assert(!memcmp(&out,&before,sizeof out));
    assert(theron_v1_scene_ground_dispatch(&source,&setup,world,0x68,0,0,0x40,0,view,&bank,&out));
    assert(!out.descriptor_written);
    world->track02_spawn_source.source_md5[0]^=1;
    assert(!theron_v1_scene_ground_dispatch(&source,&setup,world,0x68,0,0,0x40,0,view,&bank,&out));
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
    puts("PASS: source draw dispatch");
    return 0;
}
