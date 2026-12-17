#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const char *path,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    const unsigned ranges[][2]={{0x5163,0x5179},{0x5206,0x5213},{0x55f4,0x55fe}};
    for (unsigned j=0;j<3;j++) for (unsigned a=ranges[j][0];a<=ranges[j][1];a++) {
        unsigned off=(unsigned)(944+(int)a-0x4bb0);
        assert(!fseek(f,(long)(sector+off/2048)*2352+16+off%2048,SEEK_SET));
        assert(fread(cd+base+(a&0x1fff),1,1,f)==1);
    }
    fclose(f);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fd]=7; ram[0x1fe]=0xce; ram[0x1ff]=0x49;
    TheronV1ColdCpu cpu={.pc=0x5163,.sp=0xfc,.p=0x94};
    unsigned n;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x533d && cpu.sp==0xfa && ram[0x1fb]==0x65 && ram[0x1fc]==0x51 && n==7);
    ram[0x48]=0xf0; ram[0x49]=0x22;
    cpu.pc=0x5168; cpu.sp=0xfc;
    for(unsigned k=0;k<15 && cpu.pc!=0x49cf;k++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP && n);
    assert(cpu.pc==0x49cf && cpu.sp==0xff && ram[0x48]==0x10 && ram[0x49]==0x23 && cpu.y==8);
    ram[0x1fb]=0x62; ram[0x1fc]=0x51; ram[0x1fd]=7;
    ram[0x48]=0; ram[0x49]=0x22; ram[0x4a]=0x40; ram[0x4b]=0x22;
    ram[0x3e]=3; ram[0x200]=0x12; ram[0x243]=0x37;
    cpu.pc=0x5206; cpu.sp=0xfa;
    for(unsigned k=0;k<20 && cpu.pc!=0x51bf;k++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP && n);
    assert(cpu.pc==0x51bf && cpu.sp==0xfa && ram[0x3e]==4);
    assert(ram[0x200]==0x92 && ram[0x205]==0x37 && ram[0x38]==0x37);
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    check(jp,0x4d0); check(us,0x4d1);
    puts("PASS JP/US $5163 call, $5168 carry/return and $5206 live record writer"); return 0;
}
