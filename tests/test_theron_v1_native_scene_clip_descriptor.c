#include "theron_v1_native_scene_clip_descriptor.h"
#include "theron_v1_native_scene_clip_entry.h"
#include "theron_v1_native_scene_clip_mapper.h"
#include "theron_v1_scene_descriptor.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t rd(void *ctx,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v; }
static void wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static void map(void *ctx,unsigned p,uint8_t v)
{ assert(theron_v1_scene_cold_bus_set_mpr(ctx,p,v)); }
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneClipEntrySource e;
    TheronV1NativeSceneClipMapperSource m;
    TheronV1NativeSceneClipDescriptorSource s,save;
    TheronV1SceneDescriptorSource reference;
    assert(theron_v1_native_scene_clip_entry_read(track,(size_t)len,md5,&e));
    assert(theron_v1_native_scene_clip_mapper_read(track,(size_t)len,md5,&m));
    assert(theron_v1_native_scene_clip_descriptor_read(track,(size_t)len,md5,&s));
    assert(theron_v1_scene_descriptor_source_read(track,(size_t)len,md5,&reference));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_clip_descriptor_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); free(track);
    static uint8_t ram[8192],cd[262144],backup[2048],rr[8192],rc[262144],rb[2048];
    const uint8_t flags[]={0,1,2,3,4,8,16,32,0x80,0x81,0x82,0x83,0x9c,0xff};
    for (unsigned j=0;j<sizeof flags;++j) for (unsigned parity=0;parity<4;++parity) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
        static const uint8_t pre[]={0xf3,0x1d,0x41,0x62,0x20,0x20,0,0x20,0,0xc2};
        memcpy(cd+8192u+0x39eu,pre,sizeof pre);
        memcpy(cd+8192u+0x200u,e.code,sizeof e.code);
        memcpy(cd+8192u+0x240u,m.calls,sizeof m.calls);
        memcpy(cd+(m.mapper_pc&0x1fffu),m.mapper,sizeof m.mapper);
        memcpy(cd+8192u+0x247u,s.code,sizeof s.code);
        ram[0]=0x68; ram[1]=0; ram[2]=0x22; ram[7]=3; ram[0x28]=(uint8_t)parity;
        ram[0x203]=0x10; ram[0x204]=flags[j]; ram[0x205]=0; ram[0x206]=0x60;
        ram[0x207]=0x10; ram[0x208]=0x80; ram[0x209]=0x12; ram[0x20a]=0x34;
        ram[0x1e0]=0xc3; ram[0x1df]=0xa7;
        unsigned bank=0x10u*8192u;
        for (unsigned i=0;i<16;++i) cd[bank+i]=(uint8_t)(0x40u+i);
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
        TheronV1SceneDescriptorResult expected;
        assert(theron_v1_scene_descriptor_decode(&reference,&flat,map,0,0x60,false,&expected));
        TheronV1ColdCpu cpu={.pc=0xc200,.x=0,.y=0x60,.sp=0xde};
        unsigned steps=0,cycles=0;
        while (cpu.pc!=0xc240 && steps++<200) {
            assert(theron_v1_native_scene_clip_entry_step(&e,&bus,&cpu,&cycles)>=0);
        }
        assert(cpu.pc==0xc240);
        while (cpu.pc!=0xc247 && steps++<250) {
            assert(theron_v1_native_scene_clip_mapper_step(&m,&bus,&cpu,&cycles)>=0);
        }
        assert(cpu.pc==0xc247);
        TheronV1NativeClipDescriptorResult result=THERON_NATIVE_CLIP_DESCRIPTOR_STEP;
        while (result==THERON_NATIVE_CLIP_DESCRIPTOR_STEP && steps++<400)
            result=theron_v1_native_scene_clip_descriptor_step(&s,&bus,&cpu,&cycles);
        assert(result==THERON_NATIVE_CLIP_DESCRIPTOR_RETURN && cpu.pc==0xc3a8);
        assert(cpu.a==expected.a && cpu.x==expected.x && cpu.y==expected.y && cpu.sp==0xe0);
        assert(bus.mpr[3]==expected.mpr3 && bus.mpr[4]==expected.mpr4);
        assert(!memcmp(ram+0x20,rr+0x20,0x84));
        assert(!memcmp(ram+0x700,rr+0x700,0xa0));
    }
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene clip descriptor"); return 0;
}
