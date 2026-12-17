#include "theron_v1_native_scene_clip_finish.h"
#include "theron_v1_scene_clip_finish.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t rd(void *ctx,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v; }
static void wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneClipFinishSource s,save;
    TheronV1SceneClipFinishSource refsource;
    assert(theron_v1_native_scene_clip_finish_read(track,(size_t)len,md5,&s));
    assert(theron_v1_scene_clip_finish_source_read(track,(size_t)len,md5,&refsource));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_clip_finish_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); free(track);
    static uint8_t ram[8192],cd[262144],backup[2048],rr[8192],rc[262144],rb[2048];
    unsigned draws=0,rejects=0;
    for (unsigned flags=0;flags<256;++flags) for (unsigned mode=0;mode<4;++mode) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
        memcpy(cd+8192u+0x2d2u,s.clip,sizeof s.clip);
        memcpy(cd+8192u+0x3f8u,s.continuation,sizeof s.continuation);
        memcpy(cd+(s.multiply_pc&0x1fffu),s.multiply,sizeof s.multiply);
        ram[0x90]=10; ram[0x91]=30; ram[0x92]=5; ram[0x93]=20;
        ram[0x98]=(uint8_t)flags; ram[0xa2]=3; ram[0xa3]=25; ram[0x25]=40;
        ram[0x71b]=30; ram[0x71d]=mode==1?50:0; ram[0x71e]=mode==2?7:200;
        ram[0x71f]=mode==3?15:0; ram[0x720]=3; ram[0x721]=mode==3?0xff:0;
        ram[0x722]=mode==3?0xf0:0; ram[0x723]=mode==3?0xff:0;
        ram[0x724]=mode==3?0xff:0; ram[0x1e0]=0xc1; ram[0x1df]=0xe4;
        memcpy(rr,ram,sizeof ram); memcpy(rc,cd,sizeof cd); memcpy(rb,backup,sizeof backup);
        TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
        TheronV1SceneColdBusStorage rst={.main_ram=rr,.main_size=sizeof rr,
            .cd_ram=rc,.cd_size=sizeof rc,.backup_ram=rb,.backup_size=sizeof rb};
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
        TheronV1SceneColdMappedBus bus,ref;
        assert(theron_v1_scene_cold_bus_bind(&bus,&st,mpr,false));
        assert(theron_v1_scene_cold_bus_bind(&ref,&rst,mpr,false));
        TheronV1BitmapBlockBus flat={.context=&ref,.read=rd,.write=wr};
        TheronV1SceneClipFinishAction expected;
        assert(theron_v1_scene_clip_finish(&refsource,&flat,false,&expected));
        TheronV1ColdCpu cpu={.pc=0xc3f8,.sp=0xde};
        unsigned steps=0,cycles=0;
        TheronV1NativeSceneClipFinishResult r=THERON_NATIVE_CLIP_FINISH_STEP;
        while (r==THERON_NATIVE_CLIP_FINISH_STEP && steps++<2000)
            r=theron_v1_native_scene_clip_finish_step(&s,&bus,&cpu,&cycles);
        assert(r==(expected==THERON_CLIP_FINISH_DRAW ? THERON_NATIVE_CLIP_FINISH_DRAW :
                    THERON_NATIVE_CLIP_FINISH_REJECT));
        assert(cpu.pc==0xc1e5 && cpu.sp==0xe0 && cpu.a==(expected==THERON_CLIP_FINISH_DRAW));
        if (r==THERON_NATIVE_CLIP_FINISH_DRAW) {
            ++draws;
            const unsigned addresses[]={0x21,0x22,0x23,0x24,0x8e,0x8f,0x90,0x91,0x92,0x93,0x94,0x95,0x96};
            for (unsigned i=0;i<sizeof addresses/sizeof *addresses;++i)
                assert(ram[addresses[i]]==rr[addresses[i]]);
        } else ++rejects;
    }
    assert(draws && rejects);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene clip finish"); return 0;
}
