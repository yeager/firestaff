#include "theron_v1_native_scene_clip_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneClipEntrySource s,save;
    assert(theron_v1_native_scene_clip_entry_read(track,(size_t)len,md5,&s));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_clip_entry_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); track[0]^=1;
    bool jp=scene_media_jp(md5);
    size_t base=jp ? 0x81800u : 0x82000u;
    uint8_t ram[8192]={0},cd[262144]={0},backup[2048]={0};
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    memcpy(cd+8192u+0x200u,s.code,sizeof s.code);
    static const uint8_t pre[]={0xf3,0x1d,0x41,0x62,0x20,0x20,0,0x20,0,0xc2};
    memcpy(cd+8192u+0x39eu,pre,sizeof pre);
    uint8_t pair[2],args[4];
    assert(scene_media_copy_user(track,(size_t)len,md5,base+0x11du,pair,2));
    assert(scene_media_copy_user(track,(size_t)len,md5,base+8u*8192u+0x1d4u,args,4));
    memcpy(cd+0x11d,pair,2);
    memcpy(cd+8u*8192u+0x1d4u,args,4);
    for (unsigned parity=0;parity<2;++parity) {
        memset(ram,0,sizeof ram);
        ram[1]=0xd3; ram[2]=0xa1; ram[0x28]=(uint8_t)parity;
        TheronV1ColdCpu cpu={.pc=0xc39e,.a=0x44,.x=args[0],.y=args[1],.sp=0xf0};
        unsigned cycles=0;
        assert(theron_v1_native_scene_clip_entry_step(&s,&bus,&cpu,&cycles)==THERON_NATIVE_CLIP_ENTRY_STEP);
        assert(cycles==209 && cpu.pc==0xc3a5 && cpu.sp==0xf0 && cpu.a==0x44);
        for (unsigned i=0;i<32;++i) assert(ram[0x62+i]==pair[i&1]);
        assert(theron_v1_native_scene_clip_entry_step(&s,&bus,&cpu,&cycles)==THERON_NATIVE_CLIP_ENTRY_STEP);
        assert(cpu.pc==0xc200 && cpu.sp==0xee && ram[0x1f0]==0xc3 && ram[0x1ef]==0xa7);
        unsigned steps=0;
        while (cpu.pc!=0xc240 && steps++<40) {
            TheronV1NativeClipEntryResult r=theron_v1_native_scene_clip_entry_step(&s,&bus,&cpu,&cycles);
            assert(r==(cpu.pc==0xc240 ? THERON_NATIVE_CLIP_ENTRY_MAPPER : THERON_NATIVE_CLIP_ENTRY_STEP));
            assert(cycles>0);
        }
        assert(cpu.pc==0xc240 && cpu.a==args[2] && cpu.x==args[2] && cpu.y==4);
        assert(ram[0x27]==(jp ? parity : (parity^1)) && ram[0x98]==args[3] && ram[0x9f]==args[2]);
    }
    TheronV1ColdCpu cpu={.pc=0xc39e}; unsigned cycles;
    bus.mpr[6]=0x68;
    assert(theron_v1_native_scene_clip_entry_step(&s,&bus,&cpu,&cycles)==THERON_NATIVE_CLIP_ENTRY_INVALID);
    bus.mpr[6]=0x69; cd[8192u+0x200u]^=1;
    assert(theron_v1_native_scene_clip_entry_step(&s,&bus,&cpu,&cycles)==THERON_NATIVE_CLIP_ENTRY_INVALID);
    free(track);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene clip entry"); return 0;
}
