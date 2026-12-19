#include "theron_v1_startup_after_bat.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,len,f)==(size_t)len); fclose(f);
    TheronV1StartupAfterBatSource source;
    assert(theron_v1_startup_after_bat_read(track,len,md5,&source));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    size_t user=jp?0x81800u:0x82000u,raw=(user/2048u)*2352u+16u+user%2048u,ignored;
    assert(theron_v1_track02_copy_raw_user_data_range(track,len,md5,raw,262144,cd,262144,&ignored)==THERON_TRACK02_SIGNAL_OK);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,.cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x68,0x76,0x86,0x87,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fc]=jp?0xe8:0xeb; ram[0x1fd]=0x41; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    TheronV1ColdCpu initial={.pc=0x418f,.sp=0xfb,.a=0x12,.x=0x34,.y=0x56,.p=0x83},cpu=initial;
    unsigned cycles=0;
    cd[0x18f]^=1;
    assert(!theron_v1_startup_scene_return_step(&source,&bus,&cpu,&cycles));
    cd[0x18f]^=1;
    unsigned next=(jp?0x41e9u:0x41ecu)&8191u;
    cd[next]^=1;
    assert(!theron_v1_startup_scene_return_step(&source,&bus,&cpu,&cycles));
    cd[next]^=1;
    ram[0x1fe]^=1;
    assert(!theron_v1_startup_scene_return_step(&source,&bus,&cpu,&cycles));
    ram[0x1fe]^=1;
    bus.mpr[6]^=1;
    assert(!theron_v1_startup_scene_return_step(&source,&bus,&cpu,&cycles));
    bus.mpr[6]^=1;
    assert(!memcmp(&cpu,&initial,sizeof cpu) && cycles==0);
    assert(theron_v1_startup_scene_return_step(&source,&bus,&cpu,&cycles));
    assert(cpu.pc==(jp?0x41e9:0x41ec) && cpu.sp==0xfd && cycles==7);
    assert(cpu.a==initial.a && cpu.x==initial.x && cpu.y==initial.y && cpu.p==initial.p);
    assert(ram[0x1fe]==0x3f && ram[0x1ff]==0x40);
    printf("%s RTS -> %04x, 7 cycles\n",jp?"JP":"US",cpu.pc);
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
