#include "theron_v1_native_scene_subentry.h"
#include "theron_v1_native_scene_subwrap.h"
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
    for (unsigned pass=0;pass<14;++pass) {
        uint16_t caller=(uint16_t)(s.caller_pc+9u*pass);
        assert(theron_v1_native_scene_subentry_is_caller(&s,caller));
        uint8_t tlo,thi;
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(caller+3u),&tlo));
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(caller+4u),&thi));
        ram[1]=0x76; ram[2]=0x98;
        ram[0x1f0]=(uint8_t)((caller+2u)>>8);
        ram[0x1ef]=(uint8_t)(caller+2u);
        TheronV1ColdCpu cpu={.pc=s.wrapper_pc,.sp=0xee};
        TheronV1NativeSceneSubentryResult r=THERON_NATIVE_SUBENTRY_STEP;
        unsigned cycles=0,steps=0;
        while (r==THERON_NATIVE_SUBENTRY_STEP && steps++<100) {
            uint16_t pc=cpu.pc;
            r=theron_v1_native_scene_subentry_step(&s,&far,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_SUBENTRY_INVALID) fprintf(stderr,"invalid %04x sp %02x pass %u\n",pc,cpu.sp,pass);
            assert(cycles);
        }
        assert(r==THERON_NATIVE_SUBENTRY_CALL && cpu.pc==(uint16_t)(tlo|((unsigned)thi<<8)) && cpu.sp==0xec);
        assert(ram[1]==(uint8_t)(caller+2u) && ram[2]==(uint8_t)((caller+2u)>>8));
        assert(ram[0x1f0]==0x98 && ram[0x1ef]==0x76);
        uint8_t lo,hi;
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(s.wrapper_pc+10u),&lo) &&
            theron_v1_scene_cold_bus_read(&bus,(uint16_t)(s.wrapper_pc+11u),&hi));
        assert(lo==tlo && hi==thi);
    }
    /* The actual inline callers are adjacent, with four descriptor bytes
     * skipped by the far return. Exercise that return rather than assigning
     * the next PC in the test. Nonzero bodies have separate callees. */
    TheronV1NativeSceneSubbodySource body;
    TheronV1NativeSceneSubwrapSource wrap;
    assert(theron_v1_native_scene_subbody_read(track,(size_t)len,md5,&body));
    assert(theron_v1_native_scene_subwrap_read(track,(size_t)len,md5,&wrap));
    memset(ram+0x704,0,16); ram[1]=0x76; ram[2]=0x98;
    TheronV1ColdCpu live={.pc=s.caller_pc,.sp=0xf0,.p=4};
    for (unsigned index=0;index<10;index++) {
        assert(live.pc==(uint16_t)(s.caller_pc+9u*index) && live.sp==0xf0);
        unsigned steps=0,cycles=0;
        TheronV1NativeSceneSubentryResult er=THERON_NATIVE_SUBENTRY_STEP;
        while (er==THERON_NATIVE_SUBENTRY_STEP && steps++<100)
            er=theron_v1_native_scene_subentry_step(&s,&far,&bus,&live,&cycles);
        assert(er==THERON_NATIVE_SUBENTRY_CALL && live.sp==0xec);
        TheronV1NativeSceneSubbodyResult br=THERON_NATIVE_SUBBODY_STEP;
        while (br==THERON_NATIVE_SUBBODY_STEP && steps++<150)
            br=theron_v1_native_scene_subbody_step(&body,&bus,&live,&cycles);
        assert(br==THERON_NATIVE_SUBBODY_RETURN);
        TheronV1NativeSceneSubwrapResult wr=THERON_NATIVE_SUBWRAP_STEP;
        while (wr==THERON_NATIVE_SUBWRAP_STEP && steps++<200)
            wr=theron_v1_native_scene_subwrap_step(&wrap,&bus,&live,&cycles);
        assert(wr==THERON_NATIVE_SUBWRAP_RESUME);
        TheronV1NativeSceneFarCallResult fr=THERON_NATIVE_FAR_STEP;
        while (fr==THERON_NATIVE_FAR_STEP && steps++<250)
            fr=theron_v1_native_scene_far_call_step(&far,&bus,&live,&cycles);
        assert(fr==THERON_NATIVE_FAR_RETURN);
        assert(live.pc==(uint16_t)(s.caller_pc+9u*(index+1u)) && live.sp==0xf0);
    }
    uint16_t end=(uint16_t)(s.caller_pc+14u*9u);
    uint16_t raw=jp ? 0x4229u : 0x422cu;
    ram[0x1f1]=(uint8_t)raw; ram[0x1f2]=(uint8_t)(raw>>8);
    live=(TheronV1ColdCpu){.pc=end,.sp=0xf0,.a=0x5a,.p=0x45};
    unsigned total=0,steps=0,cycles=0;
    TheronV1NativeSceneSubentryResult result=THERON_NATIVE_SUBENTRY_STEP;
    while (result==THERON_NATIVE_SUBENTRY_STEP && steps++<10) {
        result=theron_v1_native_scene_subentry_step(&s,&far,&bus,&live,&cycles);
        total+=cycles;
    }
    assert(result==THERON_NATIVE_SUBENTRY_RETURN && total==36u &&
        live.pc==(uint16_t)(raw+1u) && live.sp==0xf2 && live.a==0xff && live.p==0xc5);
    assert(ram[0x71f]==0 && ram[0x71d]==0 && ram[0x71e]==0xdf &&
        ram[0x79d]==0xff && ram[0x79e]==0xff);
    ram[5]=0xff; ram[6]=0x7f;
    total=0; steps=0; result=THERON_NATIVE_SUBENTRY_STEP;
    while (result==THERON_NATIVE_SUBENTRY_STEP && steps++<8) {
        result=theron_v1_native_scene_subentry_step(&s,&far,&bus,&live,&cycles);
        total+=cycles;
    }
    assert(result==THERON_NATIVE_SUBENTRY_IRQ_RETURN && total==30u &&
        live.pc==(uint16_t)(raw+4u) && live.sp==0xf2 && !(live.p&4u) &&
        (live.p&0x82u)==0x80u && ram[5]==0 && ram[6]==0x80);
    live=(TheronV1ColdCpu){.pc=end,.sp=0xf0,.p=4};
    ram[0x1f1]^=1;
    assert(theron_v1_native_scene_subentry_step(&s,&far,&bus,&live,&cycles)==THERON_NATIVE_SUBENTRY_INVALID);
    ram[0x1f1]^=1;
    cd[8u*8192u+(end&8191u)]^=1;
    assert(theron_v1_native_scene_subentry_step(&s,&far,&bus,&live,&cycles)==THERON_NATIVE_SUBENTRY_INVALID);
    cd[8u*8192u+(end&8191u)]^=1;
    assert(!theron_v1_native_scene_subentry_is_caller(&s,(uint16_t)(s.caller_pc+1u)));
    assert(!theron_v1_native_scene_subentry_is_caller(&s,(uint16_t)(s.caller_pc+14u*9u)));
    TheronV1ColdCpu bad={.pc=s.wrapper_pc,.sp=0xee};
    ram[0x1ef]^=1; cycles=0;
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
