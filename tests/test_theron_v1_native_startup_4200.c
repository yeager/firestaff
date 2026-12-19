#include "theron_v1_startup_far_return.h"
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_track02.h"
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
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,len,f)==(size_t)len); fclose(f);
    TheronV1StartupFarSource source;
    assert(theron_v1_startup_far_source_read(track,len,md5,&source));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    size_t user=jp?0x81800u:0x82000u,raw=(user/2048u)*2352u+16u+user%2048u,ignored;
    assert(theron_v1_track02_copy_raw_user_data_range(track,len,md5,raw,262144,cd,262144,&ignored)==THERON_TRACK02_SIGNAL_OK);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,.cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x68,0x76,0x86,0x87,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1HostCpuIrqBus io={.context=&bus,.read=rd,.peek=rd,.write=wr};
    ram[0]=0x68; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    uint16_t pc=jp?0x4200:0x4203;
    TheronV1SystemIrq1Cpu cpu={0}; cpu.core.pc=pc; cpu.core.sp=0xfd;
    TheronV1StartupFarEntry state={0};
    ram[0x1fe]^=1;
    assert(theron_v1_startup_far_entry_step(&source,&state,&cpu,bus.mpr,&io)==THERON_START_FAR_INVALID);
    assert(cpu.core.pc==pc && cpu.core.sp==0xfd); ram[0x1fe]^=1;
    TheronV1StartupFarResult r=THERON_START_FAR_STEP;
    unsigned steps=0;
    while(r==THERON_START_FAR_STEP && steps++<100) {
        assert(theron_v1_startup_far_entry_cycles(cpu.core.pc,jp)>0);
        r=theron_v1_startup_far_entry_step(&source,&state,&cpu,bus.mpr,&io);
    }
    assert(r==THERON_START_FAR_CALLEE && cpu.core.pc==(jp?0xcb9a:0xcbad) &&
        cpu.core.sp==0xf8 && bus.mpr[6]==0x6a);
    assert(ram[0x1f9]==(jp?0x21:0x27) && ram[0x1fa]==0x46 &&
        ram[0x1fb]==0x69 && ram[0x1fc]==(jp?0x04:0x07) && ram[0x1fd]==0x42);
    assert(ram[0x1fe]==0x3f && ram[0x1ff]==0x40);
    assert(rd(&bus,cpu.core.pc)==0x20 && rd(&bus,cpu.core.pc+1)==(jp?0x3a:0x40));
    /* Test-only substitute for the separately owned callee's RTS. */
    cpu.core.sp=0xfa; cpu.core.pc=jp?0x4622:0x4628;
    TheronV1StartupFarReturn q=THERON_START_FRET_STEP;
    for(unsigned i=0;i<5 && q==THERON_START_FRET_STEP;i++)
        q=theron_v1_startup_far_return_step(&source,0x69,&cpu,bus.mpr,&io);
    assert(q==THERON_START_FRET_CALLER && cpu.core.pc==(jp?0x4205:0x4208) &&
        cpu.core.sp==0xfd && bus.mpr[6]==0x69);
    printf("%s %u steps through far wrapper, return %04x\n",jp?"JP":"US",steps,cpu.core.pc);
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
