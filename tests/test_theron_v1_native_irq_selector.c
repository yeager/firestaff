#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void check(const char *path,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,(long)sector*2352+0x64d,SEEK_SET));
    uint8_t bytes[10]; assert(fread(bytes,1,sizeof bytes,f)==sizeof bytes); fclose(f);
    static const uint8_t expected[]={0xad,0xc7,0x27,0xd0,0x01,0x60,0xad,0xc6,0x27,0xd0};
    assert(!memcmp(bytes,expected,sizeof expected));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    memcpy(cd+(0x82-0x68)*8192+0x163d,bytes,sizeof bytes);
    cd[(0x82-0x68)*8192+0x1647]=0x1d;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fe]=0xbf; ram[0x1ff]=0x49;
    TheronV1ColdCpu cpu={.pc=0x563d,.sp=0xfd,.p=0x94};
    unsigned cycles;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles==5 && cpu.pc==0x5640);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles==2 && cpu.pc==0x5642);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles==7 && cpu.pc==0x49c0 && cpu.sp==0xff);
    ram[0x1fe]=0xbf; ram[0x1ff]=0x49; ram[0x7c7]=1; ram[0x7c6]=1;
    cpu=(TheronV1ColdCpu){.pc=0x563d,.sp=0xfd,.p=0x94};
    for (unsigned i=0;i<4;i++) assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x5665 && cycles==4 && cpu.sp==0xfd);
    ram[0x7c6]=0; cpu.pc=0x5643;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cpu.pc==0x5648 && cycles==2);
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    check(jp,0x4d1); check(us,0x4d2);
    puts("PASS JP/US IRQ selector zero, nonzero and nested branches"); return 0;
}
