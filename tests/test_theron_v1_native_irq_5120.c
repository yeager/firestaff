#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void check(const char *path,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    for (unsigned a=0x5120;a<=0x5162;a++) {
        unsigned off=(unsigned)(944+(int)a-0x4bb0);
        assert(!fseek(f,(long)(sector+off/2048)*2352+16+off%2048,SEEK_SET));
        assert(fread(cd+base+(a&0x1fff),1,1,f)==1);
    }
    fclose(f);
    cd[base+0xde9]=0; cd[base+0xdea]=0x22;
    cd[base+0xde3]=1; cd[base+0xde4]=0;
    ram[0x200]=0x34; ram[0x201]=0x12;
    ram[0x1fe]=0xce; ram[0x1ff]=0x49;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x5120,.sp=0xfd,.p=0x94};
    unsigned cycles,steps=0;
    while(cpu.pc!=0x519f && steps++<40)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles);
    assert(steps<40 && cpu.pc==0x519f && cpu.sp==0xfa && cpu.x==8 && cpu.y==1);
    assert(cd[base+0xded]==0x35 && cd[base+0xdee]==0x12);
    assert(ram[0x1fb]==0x62 && ram[0x1fc]==0x51 &&
           ram[0x1fd]==0 && ram[0x1fe]==0xce && ram[0x1ff]==0x49);
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    check(jp,0x4d0); check(us,0x4d1);
    puts("PASS JP/US IRQ $5120 builder through $519F call"); return 0;
}
