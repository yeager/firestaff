#include "theron_v1_native_scene_subentry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneSubentrySource s;
    TheronV1NativeSceneFarCallSource far;
    assert(theron_v1_native_scene_subentry_read(track,(size_t)len,md5,&s));
    assert(theron_v1_native_scene_far_call_read(track,(size_t)len,md5,&far));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    size_t base=jp ? 0x81800u : 0x82000u;
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(track,(size_t)len,md5,base+8192u*i,cd+8192u*i,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned pass=0;pass<2;++pass) {
        ram[1]=0x76; ram[2]=0x98;
        ram[0x1f0]=(uint8_t)((s.caller_pc+2u)>>8);
        ram[0x1ef]=(uint8_t)(s.caller_pc+2u);
        TheronV1ColdCpu cpu={.pc=s.wrapper_pc,.sp=0xee};
        TheronV1NativeSceneSubentryResult r=THERON_NATIVE_SUBENTRY_STEP;
        unsigned cycles=0,steps=0;
        while (r==THERON_NATIVE_SUBENTRY_STEP && steps++<100) {
            uint16_t pc=cpu.pc;
            r=theron_v1_native_scene_subentry_step(&s,&far,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_SUBENTRY_INVALID) fprintf(stderr,"invalid %04x sp %02x\n",pc,cpu.sp);
            assert(cycles);
        }
        assert(r==THERON_NATIVE_SUBENTRY_CALL && cpu.pc==0xa01b && cpu.sp==0xec);
        assert(ram[1]==(uint8_t)(s.caller_pc+2u) && ram[2]==0xa1);
        assert(ram[0x1f0]==0x98 && ram[0x1ef]==0x76);
        uint8_t lo,hi;
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(s.wrapper_pc+10u),&lo) &&
            theron_v1_scene_cold_bus_read(&bus,(uint16_t)(s.wrapper_pc+11u),&hi));
        assert(lo==0x1b && hi==0xa0);
    }
    TheronV1ColdCpu bad={.pc=s.wrapper_pc,.sp=0xee};
    ram[0x1ef]^=1; unsigned cycles=0;
    assert(theron_v1_native_scene_subentry_step(&s,&far,&bus,&bad,&cycles)==THERON_NATIVE_SUBENTRY_INVALID);
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: live scene subentry"); return 0;
}
