#include "theron_v1_native_scene_flag_map.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneFlagMapSource src={0};
    assert(theron_v1_native_scene_flag_map_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_scene_flag_map_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x71,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned i=0;i<sizeof src.code;i++)
        assert(theron_v1_scene_cold_bus_write(&bus,src.pc+i,src.code[i]));
    for (unsigned helper=0;helper<3;helper++) for (unsigned flag=0;flag<256;flag++) {
        ram[6]=(uint8_t)flag; ram[7]=0xff; ram[0x7a1]=(uint8_t)(flag^0x5a);
        ram[0x1ef]=0x34; ram[0x1f0]=0x12;
        TheronV1ColdCpu cpu={.pc=(uint16_t)(src.pc+10u*helper),.a=0x77,
            .x=0x12,.y=0x34,.p=1,.sp=0xee};
        unsigned cycles=0,total=0;
        TheronV1NativeSceneFlagMapResult r=THERON_NATIVE_FLAG_MAP_STEP;
        for (unsigned i=0;i<8 && r==THERON_NATIVE_FLAG_MAP_STEP;i++) {
            r=theron_v1_native_scene_flag_map_step(&src,&bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_FLAG_MAP_INVALID); total+=cycles;
        }
        uint8_t expected=helper==2 ? (uint8_t)(flag^0x5a) :
            (uint8_t)(((flag&1u)!=0)==(helper==0) ? 2 : 0);
        assert(r==THERON_NATIVE_FLAG_MAP_RETURN && cpu.pc==0x1235 && cpu.sp==0xf0);
        assert(cpu.a==expected && ram[7]==expected && cpu.x==0x12 && cpu.y==0x34);
        assert(total==(helper==2 ? 16u : 21u));
    }
    TheronV1ColdCpu cpu={.pc=src.pc,.p=8}; unsigned cycles=0;
    assert(theron_v1_native_scene_flag_map_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_FLAG_MAP_INVALID);
    assert(theron_v1_scene_cold_bus_write(&bus,src.pc,0));
    cpu.p=0;
    assert(theron_v1_native_scene_flag_map_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_FLAG_MAP_INVALID);
    free(track); free(ram); free(cd); return 0;
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp,"b7afb338ad31be1025b53f9aff12d73a")) return 1;
    if (us && run(us,"f23601102138f87c33025877767ebf76")) return 1;
    puts("PASS: live scene flag mapping helpers"); return 0;
}
