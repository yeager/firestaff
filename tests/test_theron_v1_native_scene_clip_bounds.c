#include "theron_v1_native_scene_clip_bounds.h"
#include "theron_v1_scene_clip_prefix.h"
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
    TheronV1NativeSceneClipBoundsSource s,save;
    TheronV1SceneClipSource refsource;
    assert(theron_v1_native_scene_clip_bounds_read(track,(size_t)len,md5,&s));
    assert(theron_v1_scene_clip_source_read(track,(size_t)len,md5,&refsource));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_clip_bounds_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); free(track);
    static uint8_t ram[8192],cd[262144],backup[2048],rr[8192],rc[262144],rb[2048];
    for (unsigned d=0;d<32;++d) for (unsigned flip=0;flip<2;++flip)
    for (unsigned mode=0;mode<5;++mode) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
        memcpy(cd+8192u+0x3a8u,s.bounds,sizeof s.bounds);
        memcpy(cd+8192u+0x2bfu,s.flip,sizeof s.flip);
        ram[0xa0]=0; ram[0xa1]=0x22; ram[0x203]=(uint8_t)d;
        ram[0x27]=(uint8_t)flip; ram[0x90]=mode==4?250:10; ram[0x91]=17;
        ram[0x722]=mode==4?10:2; ram[0x723]=mode==0?0x80:0;
        ram[0x71e]=mode==2?12:13;
        ram[0x1e0]=0xc1; ram[0x1df]=0xe4;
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
        TheronV1SceneClipPrefixResult expected;
        assert(theron_v1_scene_clip_prefix(&refsource,&flat,3,false,&expected));
        TheronV1ColdCpu cpu={.pc=0xc3a8,.y=3,.sp=0xde};
        unsigned steps=0,cycles=0;
        TheronV1NativeClipBoundsResult result=THERON_NATIVE_CLIP_BOUNDS_STEP;
        while (result==THERON_NATIVE_CLIP_BOUNDS_STEP && steps++<100)
            result=theron_v1_native_scene_clip_bounds_step(&s,&bus,&cpu,&cycles);
        assert(result==(expected.action==THERON_CLIP_REJECT_RETURN ?
            THERON_NATIVE_CLIP_BOUNDS_RETURN : THERON_NATIVE_CLIP_BOUNDS_CONTINUE));
        assert(cpu.a==expected.a && cpu.x==expected.x && cpu.y==expected.y);
        assert(cpu.pc==(result==THERON_NATIVE_CLIP_BOUNDS_RETURN ? 0xc1e5 : 0xc3f8));
        assert(cpu.sp==(result==THERON_NATIVE_CLIP_BOUNDS_RETURN ? 0xe0 : 0xde));
        assert(!memcmp(ram+0x20,rr+0x20,5));
        assert(ram[0x90]==rr[0x90] && ram[0x91]==rr[0x91] &&
            ram[0x9c]==rr[0x9c] && ram[0x9d]==rr[0x9d]);
    }
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene clip bounds"); return 0;
}
