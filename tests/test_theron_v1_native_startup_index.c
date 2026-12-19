#include "theron_v1_native_startup_index.h"
#include "theron_v1_dungeon_handoff.h"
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
static void put(uint8_t *ram,unsigned offset,uint16_t v)
{ ram[offset]=(uint8_t)v; ram[offset+1u]=(uint8_t)(v>>8); }
static void run(const char *path,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length),*cd=calloc(1,262144);
    assert(track && cd && fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)length,
        jp?THERON_TRACK02_MD5_JP_BIN:THERON_TRACK02_MD5_US_BIN));
    uint16_t base=jp?0x5b8d:0x5b8f;
    project(cd,track,(size_t)length,jp,0x68,base,10);
    const uint16_t returns[]={0xd5e9,0xd61e,0xd65f,0xd68c};
    for (unsigned i=0;i<4;i++) project(cd,track,(size_t)length,jp,0x6c,returns[i]-2u,3);
    uint8_t ram[8192]={0},backup[2048]={0};
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=sizeof backup};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x6a,0x70,0x6c,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned caller=0;caller<4;caller++) for (unsigned value=0;value<256;value++) {
        memset(ram,0,sizeof ram); cd[0x36]=jp?0x4a:0x50;
        uint8_t sp=caller<2?0xee:0xef;
        put(ram,0x100u+(uint8_t)(sp+1u),returns[caller]);
        put(ram,0x1f2,jp?0x4577:0x457d); put(ram,0x1f4,jp?0x4621:0x4627);
        ram[0x1f6]=0x6a; put(ram,0x1f7,jp?0xcbef:0xcc04);
        put(ram,0x1f9,jp?0x4577:0x457d); put(ram,0x1fb,jp?0x4621:0x4627);
        ram[0x1fd]=0x69; put(ram,0x1fe,jp?0x4204:0x4207); put(ram,0x100,0x403f);
        TheronV1ColdCpu cpu={.pc=base,.sp=sp,.a=(uint8_t)value,.x=(uint8_t)(255u-value)};
        TheronV1ColdCpu before=cpu; unsigned n=0;
        ram[0x1f2]^=1;
        assert(!theron_v1_native_startup_index_step(&bus,&cpu,&n,jp));
        assert(!memcmp(&cpu,&before,sizeof cpu)); ram[0x1f2]^=1;
        unsigned steps=0;
        while (cpu.pc!=(uint16_t)(returns[caller]+1u)) {
            assert(theron_v1_native_startup_index_step(&bus,&cpu,&n,jp));
            assert(n && ++steps<10);
        }
        assert(steps==8 && cpu.sp==(uint8_t)(sp+2u) &&
            cpu.y==(uint8_t)((uint8_t)(value<<2)+(uint8_t)(255u-value)));
    }
    /* Selected scene references call the occupancy wrapper from six
     * source JSR sites. The index has both frames live. */
    const uint16_t refs_jp[]={0xcc88,0xccdb,0xccfc,0xcd0a,0xcd15,0xcd23};
    const uint16_t refs_us[]={0xcc9b,0xccee,0xcd0f,0xcd1d,0xcd28,0xcd36};
    const uint16_t *refs=jp?refs_jp:refs_us;
    uint16_t call=jp?0xcb8a:0xcb9d, ret=jp?0xcb8c:0xcb9f;
    project(cd,track,(size_t)length,jp,0x6a,call,3);
    for(unsigned i=0;i<6;i++) project(cd,track,(size_t)length,jp,0x6a,refs[i]-2u,3);
    bus.mpr[6]=0x6a;
    for(unsigned caller=0;caller<6;caller++) for(unsigned value=0;value<256;value++) {
        memset(ram,0,sizeof ram);
        put(ram,0x1f3,ret); put(ram,0x1f5,refs[caller]);
        put(ram,0x1f7,jp?0x4577:0x457d); put(ram,0x1f9,jp?0x4621:0x4627);
        ram[0x1fb]=0x69; put(ram,0x1fc,jp?0x4204:0x4207); put(ram,0x1fe,0x403f);
        TheronV1ColdCpu cpu={.pc=base,.sp=0xf2,.a=(uint8_t)value,.x=(uint8_t)(255u-value)};
        TheronV1ColdCpu before=cpu; unsigned n=0;
        if(value==0) {
            for(unsigned k=0xf3;k<=0xff;k++) {
                ram[0x100u+k]^=1;
                assert(!theron_v1_native_startup_index_step(&bus,&cpu,&n,jp));
                assert(!memcmp(&cpu,&before,sizeof cpu)); ram[0x100u+k]^=1;
            }
            for(unsigned k=0;k<10;k++) {
                unsigned a=(base&8191u)+k;
                cd[a]^=1; assert(!theron_v1_native_startup_index_step(&bus,&cpu,&n,jp)); cd[a]^=1;
            }
            for(unsigned k=0;k<3;k++) {
                unsigned a=2u*8192u+(call&8191u)+k;
                cd[a]^=1; assert(!theron_v1_native_startup_index_step(&bus,&cpu,&n,jp)); cd[a]^=1;
                a=2u*8192u+((refs[caller]-2u)&8191u)+k;
                cd[a]^=1; assert(!theron_v1_native_startup_index_step(&bus,&cpu,&n,jp)); cd[a]^=1;
            }
        }
        unsigned steps=0;
        while(cpu.pc!=ret+1u) {
            assert(theron_v1_native_startup_index_step(&bus,&cpu,&n,jp));
            assert(n && ++steps<10);
        }
        assert(steps==8 && cpu.sp==0xf4 &&
            cpu.y==(uint8_t)((uint8_t)(value<<2)+(uint8_t)(255u-value)));
    }
    project(cd,track,(size_t)length,jp,0x6a,call,16);
    for(unsigned caller=0;caller<6;caller++) for(unsigned mode=0;mode<3;mode++) {
        memset(ram,0,sizeof ram);
        put(ram,0x1f5,refs[caller]);
        put(ram,0x1f7,jp?0x4577:0x457d); put(ram,0x1f9,jp?0x4621:0x4627);
        ram[0x1fb]=0x69; put(ram,0x1fc,jp?0x4204:0x4207); put(ram,0x1fe,0x403f);
        ram[(jp?0xc0b:0xc0c)+0x20]=mode?0xff:0x42;
        ram[(jp?0xc83:0xc84)+0x20]=mode==1?0xff:0x31;
        TheronV1ColdCpu cpu={.pc=call,.sp=0xf4,.a=0,.x=0x20};
        TheronV1ColdCpu before=cpu; unsigned n=0,total=0;
        if(!caller && !mode) {
            for(unsigned k=0xf5;k<=0xff;k++) {
                ram[0x100u+k]^=1;
                assert(!theron_v1_native_startup_reference_occupancy_step(&bus,&cpu,&n,jp));
                assert(!memcmp(&cpu,&before,sizeof cpu)); ram[0x100u+k]^=1;
            }
            for(unsigned k=0;k<16;k++) {
                unsigned a=2u*8192u+(call&8191u)+k; cd[a]^=1;
                assert(!theron_v1_native_startup_reference_occupancy_step(&bus,&cpu,&n,jp));
                cd[a]^=1;
            }
        }
        unsigned steps=0;
        while(cpu.pc!=refs[caller]+1u) {
            bool ok=cpu.pc>=base && cpu.pc<base+10u ?
                theron_v1_native_startup_index_step(&bus,&cpu,&n,jp) :
                theron_v1_native_startup_reference_occupancy_step(&bus,&cpu,&n,jp);
            assert(ok && n && ++steps<20); total+=n;
        }
        assert(cpu.sp==0xf6 && cpu.y==0x20 && total==(mode?55u:50u));
        assert(!!(cpu.p&2u)==(mode==1));
        assert(!!(cpu.p&1u)==(mode==1));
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
