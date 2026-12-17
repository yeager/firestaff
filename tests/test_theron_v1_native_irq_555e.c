#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static bool dir_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (lo|((uint16_t)hi<<8))==ret;
}
static void check(const char *path,unsigned sector,unsigned mode)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    for (unsigned a=0x555e;a<=0x55f3;a++) {
        unsigned off=(unsigned)(944+(int)a-0x4bb0);
        assert(!fseek(f,(long)(sector+off/2048)*2352+16+off%2048,SEEK_SET));
        assert(fread(cd+base+(a&0x1fff),1,1,f)==1);
    }
    fclose(f);
    cd[base+0xded]=0x40; cd[base+0xdee]=0x22;
    cd[base+0xeef]=0; cd[base+0xef0]=0x23;
    ram[0x240]=0x20; ram[0x241]=0;
    const uint8_t row[]={0xf8,1,0x10,2,0x44,0x55,0x66,0x77};
    memcpy(ram+0x260,row,sizeof row);
    ram[0x266]=mode ? 0x66 : 0xff; ram[0x26e]=0xff;
    ram[0x3c]=0x10; ram[0x3d]=2; ram[0x3a]=3; ram[0x3b]=4;
    ram[0x1f9]=0x9d; ram[0x1fa]=0x51;
    ram[0x1fb]=0x67; ram[0x1fc]=0x51; ram[0x1fd]=7;
    ram[0x1fe]=0xce; ram[0x1ff]=0x49;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x555e,.sp=0xf8,.p=0x94};
    unsigned n,steps=0;
    while(cpu.pc!=0x519e && steps++<200)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP && n);
    assert(steps<200 && cpu.pc==0x519e && cpu.sp==0xfa);
    assert(cd[base+0xeef]==(mode ? 8 : 0) && cd[base+0xef0]==0x23);
    if(mode) {
        const uint8_t expected[]={8,4,0x13,6,0x44,0x55,0x66,0x77};
        assert(!memcmp(ram+0x300,expected,8));
    } else assert(ram[0x300]==0);
    assert(dir_frame(&bus,cpu.sp,0,0x5167) && dir_frame(&bus,cpu.sp,3,0x49ce));
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    for(unsigned m=0;m<2;m++) { check(jp,0x4d0,m); check(us,0x4d1,m); }
    puts("PASS JP/US $555E sentinel, live record addition, pointer advance and RTS"); return 0;
}
