#include "theron_v1_native_startup_digits.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void project(uint8_t *cd,const uint8_t *track,size_t n,bool jp,
    uint16_t pc,size_t count)
{
    for (size_t i=0;i<count;i++) {
        size_t user=(jp?0x81800u:0x82000u)+4u*8192u+((pc+i)&8191u);
        size_t raw=user/2048u*2352u+16u+user%2048u;
        assert(raw<n);
        cd[4u*8192u+((pc+i)&8191u)]=track[raw];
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
    project(cd,track,(size_t)length,jp,0xd4ba,42);
    const uint16_t returns[]={0xd59c,0xd5b3,0xd5ca,0xd600};
    for (unsigned i=0;i<4;i++) project(cd,track,(size_t)length,jp,(uint16_t)(returns[i]-2u),3);
    uint8_t ram[8192]={0},backup[2048]={0};
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=sizeof backup};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x6a,0x70,0x6c,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned caller=0;caller<4;caller++) for (unsigned count=1;count<=4;count++) {
        memset(ram,0,sizeof ram);
        cd[0x36]=jp?0x4a:0x50;
        const uint8_t digits[]={0x39,0x30,0x46,0x2f};
        memcpy(ram+0x7f3,digits,sizeof digits);
        uint8_t sp=caller==3?0xee:0xef;
        put(ram,0x100u+(uint8_t)(sp+1u),returns[caller]);
        put(ram,0x1f2,jp?0x4577:0x457d);
        put(ram,0x1f4,jp?0x4621:0x4627); ram[0x1f6]=0x6a;
        put(ram,0x1f7,jp?0xcbef:0xcc04); put(ram,0x1f9,jp?0x4577:0x457d);
        put(ram,0x1fb,jp?0x4621:0x4627); ram[0x1fd]=0x69;
        put(ram,0x1fe,jp?0x4204:0x4207); put(ram,0x100,0x403f);
        TheronV1ColdCpu cpu={.pc=0xd4ba,.sp=sp,.x=0,.y=(uint8_t)count};
        TheronV1ColdCpu before=cpu;
        unsigned n=0;
        ram[0x1f2]^=1;
        assert(!theron_v1_native_startup_digits_step(&bus,&cpu,&n,jp));
        assert(!memcmp(&cpu,&before,sizeof cpu)); ram[0x1f2]^=1;
        cd[4u*8192u+(0xd4bau&8191u)]^=1;
        assert(!theron_v1_native_startup_digits_step(&bus,&cpu,&n,jp));
        cd[4u*8192u+(0xd4bau&8191u)]^=1;
        unsigned expected=0;
        for (unsigned i=0;i<count;i++) {
            expected=(expected+(uint8_t)(digits[i]-0x41u))&65535u;
            if (i+1u<count) expected=(expected<<4)&65535u;
        }
        unsigned steps=0;
        while (cpu.pc!=(uint16_t)(returns[caller]+1u)) {
            bool ok=theron_v1_native_startup_digits_step(&bus,&cpu,&n,jp);
            if (!ok) fprintf(stderr,"digits %s caller=%u count=%u pc=%04x sp=%02x step=%u\n",
                jp?"JP":"US",caller,count,cpu.pc,cpu.sp,steps);
            assert(ok);
            assert(n && ++steps<200);
        }
        assert(cpu.sp==(uint8_t)(sp+2u) && cpu.x==count && cpu.y==0);
        assert((unsigned)(ram[0x8c]|((unsigned)ram[0x8d]<<8))==expected);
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
