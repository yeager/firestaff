#include "theron_v1_native_scene_main_init.h"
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
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(track,len,md5,&source));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    size_t user=jp?0x81800u:0x82000u,raw=(user/2048u)*2352u+16u+user%2048u,ignored;
    assert(theron_v1_track02_copy_raw_user_data_range(track,len,md5,raw,262144,cd,262144,&ignored)==THERON_TRACK02_SIGNAL_OK);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,.cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x68,0x76,0x86,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0]=0x68; ram[0x1fc]=jp?0xe8:0xeb; ram[0x1fd]=0x41; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    TheronV1ColdCpu cpu={.pc=0x418a,.sp=0xfb,.a=0x17,.y=0x83};
    TheronV1NativeMainInit state={0}; unsigned cycles=0;
    cd[0x18d]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    assert(cpu.pc==0x418a && cpu.sp==0xfb && cycles==0); cd[0x18d]^=1;
    TheronV1NativeMainInitResult result=THERON_MAIN_INIT_STEP;
    unsigned steps=0;
    while(result==THERON_MAIN_INIT_STEP && steps++<200) {
        result=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
        if(cpu.pc==0xdd99) {
            assert(bus.mpr[6]==0x6e && cpu.sp==0xf6);
            cd[6u*8192u+0x1d99u]^=1;
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
            cd[6u*8192u+0x1d99u]^=1;
        }
    }
    assert(result==THERON_MAIN_INIT_RETURN && cpu.pc==0x418f && cpu.sp==0xfb && bus.mpr[6]==0x69);
    unsigned off=jp?0xdf3u:0xdf4u;
    assert(ram[off]==0xff && ram[off+1]==0xff && ram[off+2]==0xff && ram[off+3]==0xff && ram[off+4]==1);
    assert(ram[0x1fc]==(jp?0xe8:0xeb) && ram[0x1fd]==0x41 && ram[0x1fe]==0x3f && ram[0x1ff]==0x40);
    printf("%s %u steps return $%04X\n",jp?"JP":"US",steps,cpu.pc);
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
