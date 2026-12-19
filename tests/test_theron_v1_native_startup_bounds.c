#include "theron_v1_native_startup_bounds.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void project(uint8_t *cd,const uint8_t *track,size_t n,bool jp,
    unsigned bank,uint16_t pc,size_t count)
{
    for (size_t i=0;i<count;i++) {
        size_t user=(jp?0x81800u:0x82000u)+(bank-0x68u)*8192u+((pc+i)&8191u);
        size_t raw=user/2048u*2352u+16u+user%2048u;
        assert(raw<n);
        cd[(bank-0x68u)*8192u+((pc+i)&8191u)]=track[raw];
    }
}
static void expected_update(uint8_t *m,bool jp)
{
    unsigned gate=m[0x67c];
    if (!gate || (gate&127u)>=7u) return;
    unsigned d=jp?0u:1u;
    for (unsigned i=0;i<3;i++) {
        uint8_t a=m[0x67d+2u*i],b=m[0x67e + 2u*i];
        m[0x977+d+16u*i]=a; m[0x97f+d+16u*i]=a;
        m[0x97b+d+16u*i]=b; m[0x983+d+16u*i]=b;
    }
    for (unsigned i=0;i<7;i++) {
        uint8_t a=m[0x683+i];
        m[0x9f3+d+4u*i]=a; m[0xa0f+d+4u*i]=a;
    }
    const unsigned src[]={0x68a,0x69e,0x6b2,0x6c6,0x6da,0x6ee};
    const unsigned dst[]={0xa2b,0xa7b,0xacb,0xb1b,0xb6b,0xbbb};
    for (unsigned i=0;i<20;i++)
        for (unsigned k=0;k<6;k++) m[dst[k]+d+4u*i]=m[src[k]+i];
}
static void run(const char *path,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length),*cd=calloc(1,262144);
    assert(track && cd && fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1NativeStartupBoundsSource source;
    assert(theron_v1_native_startup_bounds_read(track,(size_t)length,
        jp?THERON_TRACK02_MD5_JP_BIN:THERON_TRACK02_MD5_US_BIN,&source));
    uint16_t entry=jp?0x4245:0x4248,caller=jp?0xcbf7:0xcc0a;
    project(cd,track,(size_t)length,jp,0x68,entry,sizeof source.code);
    project(cd,track,(size_t)length,jp,0x6a,caller,sizeof source.call);
    uint8_t ram[8192],expected[8192],backup[2048]={0};
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=sizeof backup};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x6a,0x70,0x6a,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const unsigned gates[]={0,7,0x87,1,6,0x80,0x81};
    for (unsigned g=0;g<sizeof gates/sizeof gates[0];g++) {
        for (unsigned i=0;i<sizeof ram;i++) ram[i]=(uint8_t)(i*37u+11u);
        ram[0x67c]=(uint8_t)gates[g];
        const uint8_t frame[]={jp?0xf9:0x0c,jp?0xcb:0xcc,jp?0x77:0x7d,0x45,
            jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1f5,frame,sizeof frame);
        memcpy(expected,ram,sizeof ram); expected_update(expected,jp);
        TheronV1ColdCpu cpu={.pc=entry,.sp=0xf4,.p=4,.a=0x5a,.x=0x37,.y=0x29};
        TheronV1ColdCpu before=cpu;
        unsigned cycles=0;
        for (unsigned i=0;i<sizeof frame;i++) {
            ram[0x1f5+i]^=1;
            assert(!theron_v1_native_startup_bounds_step(&source,&bus,&cpu,&cycles));
            assert(!memcmp(&cpu,&before,sizeof cpu)); ram[0x1f5+i]^=1;
        }
        cd[entry&8191u]^=1;
        assert(!theron_v1_native_startup_bounds_step(&source,&bus,&cpu,&cycles));
        cd[entry&8191u]^=1;
        unsigned steps=0;
        do {
            uint8_t op=source.code[(uint16_t)(cpu.pc-entry)];
            unsigned expected_cycles=(op==0xad || op==0xbd || op==0x99)?5u:
                op==0x60?7u:op==0xf0?((cpu.p&2u)?4u:2u):
                op==0x90?((cpu.p&1u)?2u:4u):2u;
            assert(theron_v1_native_startup_bounds_step(&source,&bus,&cpu,&cycles));
            assert(cycles==expected_cycles && ++steps<1000);
        } while (cpu.pc!=(uint16_t)(caller+3u));
        assert(cpu.sp==0xf6 && !memcmp(ram,expected,sizeof ram));
        if (!g) assert(steps==3);
        if (gates[g]==7u || gates[g]==0x87u) assert(steps<=6);
    }
    free(track); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,true);
    if (us) run(us,false);
    return 0;
}
