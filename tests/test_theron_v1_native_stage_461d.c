#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const char *path,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len),*ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(media && ram && cd && fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(media,(size_t)len,
        jp?THERON_TRACK02_MD5_JP_BIN:THERON_TRACK02_MD5_US_BIN));
    assert(scene_media_copy_user(media,(size_t)len,jp?THERON_TRACK02_MD5_JP_BIN:THERON_TRACK02_MD5_US_BIN,jp?0x263800u:0x264000u,cd+24u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,.cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint16_t entries[]={0x461d,0x4623,0x4629,0x462f,0x4635};
    const uint8_t values[]={9,11,12,13,14};
    for(unsigned j=0;j<5;j++) {
        ram[0x1fa]=0xbc; ram[0x1fb]=0x42; ram[0x1fc]=0x9c; ram[0x1fd]=0x42;
        ram[0x1fe]=0x60; ram[0x1ff]=0x80;
        ram[0x1c]=0; ram[0x1d]=0x22; ram[0x201]=0x55; ram[0x0e]=0;
        TheronV1ColdCpu cpu={.pc=entries[j],.sp=0xf9,.a=0x2e,.x=0x2e};
        unsigned cycles;
        ram[0x1fa]^=1;
        assert(!theron_v1_native_stage_45f8_bank80_step(&bus,&cpu,&cycles));
        ram[0x1fa]^=1;
        cd[24u*8192u+0x61d]^=1;
        assert(!theron_v1_native_stage_45f8_bank80_step(&bus,&cpu,&cycles));
        cd[24u*8192u+0x61d]^=1;
        unsigned total=0;
        for(unsigned i=0;i<8 && cpu.pc!=0x4641;i++) {
            assert(theron_v1_native_stage_45f8_bank80_step(&bus,&cpu,&cycles));
            total+=cycles;
        }
        assert(cpu.pc==0x4641 && cpu.sp==0xf9 && cpu.a==values[j] &&
            cpu.y==1 && ram[0x0e]==0x55 && ram[0x1fa]==0xbc && total>=25);
    }
    free(media);free(ram);free(cd);
    printf("%s $461D five source paths and negative guards passed\n",jp?"JP":"US");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,true);
    if (us) check(us,false);
    return 0;
}
