#include "theron_v1_native_idle_call.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    /* Bank $80 starts at the authenticated stage-2 sector. */
    for (unsigned i=0;i<0x4000;i++) {
        size_t off=(size_t)(sector+i/2048u)*2352u+16u+i%2048u;
        assert(off<(size_t)len);
        cd[(0x80u-0x68u)*8192u+i]=raw[off];
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fd]=0x1d; ram[0x1fe]=0x40;
    ram[0x1c]=0; ram[0x1d]=0x22; ram[0x201]=1;
    TheronV1ColdCpu cpu={.pc=0x4291,.sp=0xfc,.p=0,.y=0};
    unsigned cycles=0;
    for (unsigned n=0;cpu.pc!=0x40cc && n<50;n++)
        assert(theron_v1_native_idle_call_step(&bus,&cpu,&cycles) && cycles);
    uint8_t lo,hi;
    assert(theron_v1_scene_cold_bus_read(&bus,0x6802,&lo));
    assert(theron_v1_scene_cold_bus_read(&bus,0x6803,&hi));
    assert(cpu.pc==0x40cc && cpu.sp==0xf6 && ram[0x1c]==lo && ram[0x1d]==hi);
    assert(ram[0x1f7]==0xbc && ram[0x1f8]==0x42);
    /* The nested dispatcher owns its RTS. Resume at the live frame. */
    cpu.sp+=2; cpu.pc=0x42bd;
    for (unsigned n=0;cpu.pc!=0x40f5 && n<20;n++)
        assert(theron_v1_native_idle_call_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x40f5 && cpu.sp==0xfc && ram[0x1c]==0 && ram[0x1d]==0x22);
    cpu.pc=0x4291; ram[0x1fd]^=1;
    assert(!theron_v1_native_idle_call_step(&bus,&cpu,&cycles));
    free(cd); free(raw);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,THERON_TRACK02_MD5_JP_BIN,0x4c7);
    if (us) check(us,THERON_TRACK02_MD5_US_BIN,0x4c8);
    puts("PASS: authentic idle dispatch wrapper and cursor restoration");
    return 0;
}
