#include "theron_v1_startup_after_bat.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_native_scene_main_gate.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t rd(void *ctx,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v; }
static void wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static void nested_calls(const TheronV1StartupFarSource *source,
    TheronV1SceneColdMappedBus *bus,uint8_t *ram,bool jp)
{
    TheronV1HostCpuIrqBus io={.context=bus,.read=rd,.peek=rd,.write=wr};
    ram[0]=0x68;
    for (unsigned k=0;k<2;k++) {
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1f7,frame,sizeof frame); bus->mpr[6]=0x6a;
        TheronV1SystemIrq1Cpu cpu={0}; cpu.core.pc=k?(jp?0xcbbf:0xcbd2):(jp?0xcbb5:0xcbc8);
        cpu.core.sp=0xf6;
        TheronV1StartupFarEntry state={0};
        ram[0x1f9]^=1;
        assert(theron_v1_startup_far_entry_step(source,&state,&cpu,bus->mpr,&io)==THERON_START_FAR_INVALID);
        ram[0x1f9]^=1;
        TheronV1StartupFarResult r=THERON_START_FAR_STEP;
        for (unsigned i=0;i<100 && r==THERON_START_FAR_STEP;i++)
            r=theron_v1_startup_far_entry_step(source,&state,&cpu,bus->mpr,&io);
        assert(r==THERON_START_FAR_CALLEE && cpu.core.pc==(k?0xd4e4:0xd3d7) &&
            bus->mpr[6]==0x6c && cpu.core.sp==0xf1);
        /* Supply the independently tested target's RTS. */
        cpu.core.sp+=2; cpu.core.pc=jp?0x4622:0x4628;
        TheronV1StartupFarReturn q=THERON_START_FRET_STEP;
        for (unsigned i=0;i<8 && q==THERON_START_FRET_STEP;i++)
            q=theron_v1_startup_far_return_step(source,0x6a,&cpu,bus->mpr,&io);
        assert(q==THERON_START_FRET_CALLER && cpu.core.pc==(k?(jp?0xcbc4:0xcbd7):(jp?0xcbba:0xcbcd)) &&
            bus->mpr[6]==0x6a && cpu.core.sp==0xf6 && !memcmp(ram+0x1f7,frame,sizeof frame));
    }
}
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,len,f)==(size_t)len); fclose(f);
    TheronV1StartupAfterBatSource source;
    TheronV1NativeSceneMainSource main_source;
    assert(theron_v1_startup_after_bat_read(track,len,md5,&source));
    assert(theron_v1_native_scene_main_read(track,len,md5,&main_source));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    size_t user=jp?0x81800u:0x82000u,raw=(user/2048u)*2352u+16u+user%2048u,ignored;
    assert(theron_v1_track02_copy_raw_user_data_range(track,len,md5,raw,262144,cd,262144,&ignored)==THERON_TRACK02_SIGNAL_OK);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,.cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40; ram[0x40]=0x83; ram[0x41]=0x71;
    TheronV1ColdCpu cpu={.pc=jp?0x4205:0x4208,.sp=0xfd,.p=0x81,.a=0x53,.x=0x17,.y=0x29};
    unsigned cycles=0;
    ram[0x1fe]^=1;
    assert(!theron_v1_startup_scene_refresh_step(&source,&bus,&cpu,&cycles));
    ram[0x1fe]^=1;
    size_t off=(jp?0x4205u:0x4208u)&8191u;
    cd[off]^=1;
    assert(!theron_v1_startup_scene_refresh_step(&source,&bus,&cpu,&cycles));
    cd[off]^=1;
    ram[0xefb+(jp?0:1)]=0x7f;
    assert(theron_v1_startup_scene_refresh_step(&source,&bus,&cpu,&cycles) && cycles==5);
    assert(ram[0xefb+(jp?0:1)]==0 && cpu.p==0x81 && cpu.sp==0xfd);
    assert(theron_v1_startup_scene_refresh_step(&source,&bus,&cpu,&cycles) && cycles==8);
    assert(cpu.pc==(jp?0x4210:0x4213) && cpu.sp==0xfb);
    assert(ram[0x1fc]==(jp?9:12) && ram[0x1fd]==0x42 && ram[0x1fe]==0x3f && ram[0x1ff]==0x40);
    const unsigned expected[]={29,2,2,4};
    for(unsigned i=0;i<4;i++) {
        assert(theron_v1_native_scene_main_step(&main_source,&bus,&cpu,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(cycles==expected[i]);
    }
    assert(cpu.pc==(jp?0x5d7b:0x5d7d) && cpu.sp==0xfb && cpu.a==0x53 &&
        cpu.x==0xff && cpu.y==0 && cpu.p==0x81 && ram[0x45]==0x83 && ram[0x46]==0x71);
    printf("%s startup refresh -> %04x, cycles 5+8+29+2+2+4\n",jp?"JP":"US",cpu.pc);
    TheronV1StartupFarSource far;
    assert(theron_v1_startup_far_source_read(track,len,md5,&far));
    nested_calls(&far,&bus,ram,jp);
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    return 0;
}
