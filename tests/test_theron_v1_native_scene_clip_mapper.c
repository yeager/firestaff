#include "theron_v1_native_scene_clip_mapper.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "theron_v1_track02.h"
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneClipMapperSource s,save;
    assert(theron_v1_native_scene_clip_mapper_read(track,(size_t)len,md5,&s));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_clip_mapper_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); free(track);
    uint8_t ram[8192]={0},cd[262144]={0},backup[2048]={0};
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    memcpy(cd+8192u+0x240u,s.calls,sizeof s.calls);
    memcpy(cd+(s.mapper_pc&0x1fffu),s.mapper,sizeof s.mapper);
    ram[0]=0x68;
    for (unsigned bank=0;bank<256;++bank) {
        TheronV1ColdCpu cpu={.pc=0xc240,.a=(uint8_t)bank,.x=0x44,.y=0x55,.p=0xc3,.sp=0xe0};
        unsigned steps=0,cycles=0;
        while (cpu.pc!=0xc247 && steps++<40) {
            TheronV1NativeClipMapperResult r=theron_v1_native_scene_clip_mapper_step(&s,&bus,&cpu,&cycles);
            assert(r==(cpu.pc==0xc247 ? THERON_NATIVE_CLIP_MAPPER_DONE : THERON_NATIVE_CLIP_MAPPER_STEP));
            assert(cycles);
        }
        assert(cpu.pc==0xc247 && cpu.a==(uint8_t)(bank+1u) &&
               cpu.x==0x44 && cpu.y==0x55 && cpu.sp==0xe0);
        assert(bus.mpr[3]==(uint8_t)(bank+0x68u) && bus.mpr[4]==(uint8_t)(bank+0x69u));
    }
    TheronV1ColdCpu cpu={.pc=0xc240,.p=0x20}; unsigned cycles;
    assert(theron_v1_native_scene_clip_mapper_step(&s,&bus,&cpu,&cycles)==THERON_NATIVE_CLIP_MAPPER_INVALID);
    cpu.p=0; cd[8192u+0x240u]^=1;
    assert(theron_v1_native_scene_clip_mapper_step(&s,&bus,&cpu,&cycles)==THERON_NATIVE_CLIP_MAPPER_INVALID);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene clip mapper"); return 0;
}
