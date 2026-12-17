#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const char *path,unsigned sector,unsigned mode)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    for (unsigned a=0x517a;a<=0x519e;a++) {
        unsigned off=(unsigned)(944+(int)a-0x4bb0);
        assert(!fseek(f,(long)(sector+off/2048)*2352+16+off%2048,SEEK_SET));
        assert(fread(cd+base+(a&0x1fff),1,1,f)==1);
    }
    fclose(f);
    ram[0x48]=0; ram[0x49]=0x22;
    ram[0x200]=mode ? 0x80 : 0x02;
    for(unsigned i=1;i<=5;i++) ram[0x200+i]=(uint8_t)(0x30+i);
    ram[0x1fb]=0x67; ram[0x1fc]=0x51; ram[0x1fd]=7;
    ram[0x1fe]=0xce; ram[0x1ff]=0x49;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x517a,.sp=0xfa,.p=0x94};
    unsigned n,steps=0;
    while(cpu.pc!=0x555e && cpu.pc!=0x5168 && steps++<40)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP && n);
    assert(steps<40);
    if(mode) {
        assert(cpu.pc==0x555e && cpu.sp==0xf8);
        for(unsigned i=0;i<4;i++) assert(ram[0x3a+i]==0x31+i);
        assert(ram[0x38]==0x35 && (ram[0x100u+(uint8_t)(cpu.sp+1)]==0x9d && ram[0x100u+(uint8_t)(cpu.sp+2)]==0x51));
        /* Return state after the separately owned $555E service. */
        cpu.pc=0x519e; cpu.sp=0xfa;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0x5168 && cpu.sp==0xfc);
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    for(unsigned m=0;m<2;m++) { check(jp,0x4d0,m); check(us,0x4d1,m); }
    puts("PASS JP/US $517A high-bit branch, workspace and $555E call/return frame"); return 0;
}
