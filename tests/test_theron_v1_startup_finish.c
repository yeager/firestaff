#include "theron_v1_startup_far_return.h"
#include "theron_v1_startup_after_bat.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t rd(void *ctx,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v; }
static void wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc(len),*ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(track && ram && cd && fread(track,1,len,f)==(size_t)len); fclose(f);
    TheronV1StartupFarSource far;
    TheronV1StartupAfterBatSource source;
    assert(theron_v1_startup_far_source_read(track,len,md5,&far));
    assert(theron_v1_startup_after_bat_read(track,len,md5,&source));
    assert(scene_media_copy_user(track,len,md5,jp?0x81800u:0x82000u,cd,262144));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,.cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1HostCpuIrqBus io={.context=&bus,.read=rd,.peek=rd,.write=wr};
    ram[0]=0x68; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    memset(ram+0x904,0xa5,6);
    TheronV1SystemIrq1Cpu cpu={0}; cpu.core.pc=jp?0x420a:0x420d; cpu.core.sp=0xfd;
    TheronV1StartupFarEntry state={0};
    ram[0x1fe]^=1;
    assert(theron_v1_startup_far_entry_step(&far,&state,&cpu,bus.mpr,&io)==THERON_START_FAR_INVALID);
    ram[0x1fe]^=1;
    TheronV1StartupFarResult r=THERON_START_FAR_STEP;
    for(unsigned i=0;i<100 && r==THERON_START_FAR_STEP;i++)
        r=theron_v1_startup_far_entry_step(&far,&state,&cpu,bus.mpr,&io);
    assert(r==THERON_START_FAR_CALLEE && cpu.core.pc==0xcc3a && cpu.core.sp==0xf8 && bus.mpr[6]==0x6d);
    TheronV1ColdCpu c={.pc=cpu.core.pc,.sp=cpu.core.sp,.a=cpu.a,.x=cpu.x,.y=cpu.y,.p=cpu.core.p};
    unsigned cycles=0,total=0;
    ram[0x1fb]^=1;
    assert(!theron_v1_startup_finish_clear_step(&source,&bus,&c,&cycles)); ram[0x1fb]^=1;
    for(unsigned i=0;i<30 && c.pc!=0x4622 && c.pc!=0x4628;i++) {
        assert(theron_v1_startup_finish_clear_step(&source,&bus,&c,&cycles)); total+=cycles;
    }
    assert(total==65);
    assert(c.pc==(jp?0x4622:0x4628) && c.sp==0xfa && c.a==1 && c.y==255);
    assert(!ram[0x904] && !ram[0x905] && !ram[0x906] && !ram[0x907] && !ram[0x908] && ram[0x909]==1);
    cpu.core.pc=c.pc;cpu.core.sp=c.sp;cpu.core.p=c.p;cpu.a=c.a;cpu.x=c.x;cpu.y=c.y;
    TheronV1StartupFarReturn q=THERON_START_FRET_STEP;
    for(unsigned i=0;i<8 && q==THERON_START_FRET_STEP;i++)
        q=theron_v1_startup_far_return_step(&far,0x69,&cpu,bus.mpr,&io);
    assert(q==THERON_START_FRET_CALLER && cpu.core.pc==(jp?0x420f:0x4212) &&
        cpu.core.sp==0xfd && bus.mpr[6]==0x69);
    c=(TheronV1ColdCpu){.pc=cpu.core.pc,.sp=cpu.core.sp,.a=cpu.a,.x=cpu.x,.y=cpu.y,.p=cpu.core.p};
    assert(theron_v1_startup_finish_return_step(&source,&bus,&c,&cycles) && cycles==7 &&
        c.pc==0x4040 && c.sp==0xff);
    ram[0x67c]=0x80;
    assert(theron_v1_startup_game_entry_step(&source,&bus,&c,&cycles) && c.pc==0x4043);
    assert(theron_v1_startup_game_entry_step(&source,&bus,&c,&cycles) && c.pc==0x4045);
    assert(!theron_v1_startup_game_entry_step(&source,&bus,&c,&cycles));
    ram[0x67c]=0; c.pc=0x4040;
    for (unsigned i=0;i<4;i++)
        assert(theron_v1_startup_game_entry_step(&source,&bus,&c,&cycles));
    assert(c.pc==0x4050 && ram[jp?0xffc:0xffd]==c.a);
    printf("%s clear, far return and RTS passed (%u cycles clear)\n",jp?"JP":"US",total);
    free(track);free(ram);free(cd);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for (unsigned i=0;i<sizeof cases/sizeof cases[0];i++) {
        const char *path=getenv(cases[i].env);
        if (path) { run(path,cases[i].md5,cases[i].jp); ran=true; }
    }
    return ran?0:77;
}
