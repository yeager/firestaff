#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void check(const char *path,unsigned sector,unsigned mode)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    for (unsigned a=0x519f;a<=0x5206;a++) {
        unsigned off=(unsigned)(944+(int)a-0x4bb0);
        assert(!fseek(f,(long)(sector+off/2048)*2352+16+off%2048,SEEK_SET));
        assert(fread(cd+base+(a&0x1fff),1,1,f)==1);
    }
    fclose(f);
    ram[0x48]=0; ram[0x49]=0x22;
    ram[0x200]=mode==0 ? 0 : 2;
    ram[0x208]=mode==1 ? 2 : 0;
    ram[0x20c]=0x40; ram[0x20d]=0x22; ram[0x240]=0;
    ram[0x1fb]=0x62; ram[0x1fc]=0x51; ram[0x1fd]=0x77;
    ram[0x1fe]=0xce; ram[0x1ff]=0x49;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x519f,.sp=0xfa,.p=0x94};
    unsigned cycles,steps=0;
    while(cpu.pc!=0x5163 && cpu.pc!=0x5206 && steps++<80)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles);
    assert(steps<80);
    if (mode==2) {
        assert(cpu.pc==0x5206 && cpu.sp==0xfa);
        assert(ram[0x3e]==1 && ram[0x3f]==0 && ram[0x38]==0xe8 && ram[0x39]==0x51);
    } else {
        assert(cpu.pc==0x5163 && cpu.sp==0xfc);
        if (mode==1) assert(ram[0x208]==1);
    }
    assert(ram[0x1fd]==0x77 && ram[0x1fe]==0xce && ram[0x1ff]==0x49);
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    for(unsigned m=0;m<3;m++) { check(jp,0x4d0,m); check(us,0x4d1,m); }
    puts("PASS JP/US IRQ $519F zero, decrement and computed dispatch"); return 0;
}
