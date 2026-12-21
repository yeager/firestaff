#include "theron_v1_native_scene_subbody.h"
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
    TheronV1NativeSceneSubbodySource s;
    assert(theron_v1_native_scene_subbody_read(track,(size_t)len,md5,&s));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    assert(scene_media_copy_user(track,(size_t)len,md5,(jp?0x81800u:0x82000u)+8u*8192u,
        cd+8u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint8_t vals[]={0,1,0x80,0xff};
    for (unsigned i=0;i<4;i++) for (unsigned j=0;j<4;j++) for (unsigned k=0;k<4;k++) {
        ram[0x704]=vals[i]; ram[0x707]=vals[j]; ram[0x70d]=vals[k];
        uint16_t ret=(uint16_t)(s.wrapper_pc+11u);
        ram[0x1ef]=(uint8_t)ret; ram[0x1f0]=(uint8_t)(ret>>8);
        TheronV1ColdCpu cpu={.pc=0xa01b,.a=0x5a,.x=0x33,.y=0x44,.p=0x45,.sp=0xee};
        unsigned cycles=0,total=0,steps=0;
        TheronV1NativeSceneSubbodyResult r=THERON_NATIVE_SUBBODY_STEP;
        while (r==THERON_NATIVE_SUBBODY_STEP && steps++<20) {
            r=theron_v1_native_scene_subbody_step(&s,&bus,&cpu,&cycles); total+=cycles;
        }
        uint8_t expected=vals[i] && vals[j] ? vals[k] : 0;
        assert(r==THERON_NATIVE_SUBBODY_RETURN && cpu.pc==s.wrapper_pc+12u && cpu.sp==0xf0);
        assert(cpu.a==expected && cpu.x==0x33 && cpu.y==0x44);
        assert((cpu.p&0x82u)==((expected&0x80u)|(expected?0u:2u)));
        assert(total==(vals[i] ? (vals[j] ? 31u : 23u) : 16u));
    }
    /* Independently follow the authenticated bank's branch graph from every
     * inline entry, including branches into shared RTS instructions. */
    TheronV1NativeSceneSubentrySource entry;
    assert(theron_v1_native_scene_subentry_read(track,(size_t)len,md5,&entry));
    for (unsigned k=0;k<14;k++) for (unsigned pattern=0;pattern<256;pattern++) {
        for (unsigned j=0;j<16;j++) ram[0x704+j]=(uint8_t)((pattern>>((j-4u)&7u))&1u);
        uint8_t lo,hi;
        uint16_t caller=(uint16_t)(entry.caller_pc+9u*k);
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(caller+3u),&lo));
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(caller+4u),&hi));
        uint16_t pc=(uint16_t)(lo|((unsigned)hi<<8));
        assert(theron_v1_native_scene_subentry_is_target(&entry,pc));
        uint16_t target=pc,ret=(uint16_t)(s.wrapper_pc+11u);
        ram[0x1ef]=(uint8_t)ret; ram[0x1f0]=(uint8_t)(ret>>8);
        TheronV1ColdCpu cpu={.pc=pc,.a=0x5a,.x=0x33,.y=0x44,.p=0x45,.sp=0xee};
        uint8_t a=cpu.a,flags=cpu.p;
        unsigned total=0,steps=0;
        for (;;) {
            assert(pc>=0xa01b && pc<=0xa096 && steps++<40);
            uint8_t op=cd[8u*8192u+pc-0xa000u];
            if (op==0x60) { total+=7; break; }
            if (op==0xad) {
                unsigned addr=cd[8u*8192u+pc-0xa000u+1u]|
                    ((unsigned)cd[8u*8192u+pc-0xa000u+2u]<<8);
                assert(addr>=0x2704 && addr<0x2714);
                a=ram[addr-0x2000u]; pc+=3; total+=5;
                flags=(uint8_t)((flags&~0x82u)|(a&0x80u)|(a?0u:2u));
            } else if (op==0xf0 || op==0xd0) {
                int8_t delta=(int8_t)cd[8u*8192u+pc-0xa000u+1u];
                bool take=op==0xf0 ? (flags&2u)!=0 : (flags&2u)==0;
                pc=(uint16_t)(pc+2u+(take?delta:0)); total+=take?4u:2u;
            } else if (op==0xa9) {
                a=cd[8u*8192u+pc-0xa000u+1u]; pc+=2; total+=2;
                flags=(uint8_t)((flags&~0x82u)|(a&0x80u)|(a?0u:2u));
            } else assert(0);
        }
        unsigned got=0,n=0; TheronV1NativeSceneSubbodyResult r=THERON_NATIVE_SUBBODY_STEP;
        while (r==THERON_NATIVE_SUBBODY_STEP && n++<40) {
            unsigned cycles=0; r=theron_v1_native_scene_subbody_step(&s,&bus,&cpu,&cycles);
            got+=cycles;
        }
        if (r!=THERON_NATIVE_SUBBODY_RETURN) fprintf(stderr,"target %04x stopped %04x\n",target,cpu.pc);
        assert(r==THERON_NATIVE_SUBBODY_RETURN && cpu.pc==s.wrapper_pc+12u && cpu.sp==0xf0);
        assert(cpu.a==a && cpu.p==flags && cpu.x==0x33 && cpu.y==0x44 && got==total);
    }
    TheronV1ColdCpu bad={.pc=0xa01b,.sp=0xee}; unsigned cycles=0;
    cd[8u*8192u+0x1bu]^=1;
    assert(theron_v1_native_scene_subbody_step(&s,&bus,&bad,&cycles)==THERON_NATIVE_SUBBODY_INVALID);
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: live scene subbody"); return 0;
}
