#include "theron_v1_native_joy_call.h"
#include "theron_v1_scene_physical_pad.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
    const char *path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (!path) return 77;
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    assert(ftell(f)==(long)THERON_COLD_BUS_ROM_BYTES+512 && !fseek(f,512,SEEK_SET));
    uint8_t *rom=malloc(THERON_COLD_BUS_ROM_BYTES),*cd=calloc(1,THERON_COLD_BUS_CD_BYTES);
    assert(rom && cd && fread(rom,1,THERON_COLD_BUS_ROM_BYTES,f)==THERON_COLD_BUS_ROM_BYTES);
    fclose(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    TheronV1ScenePhysicalPad pad;
    theron_v1_scene_physical_pad_bind(&pad,8,NULL,NULL,NULL);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,rom,THERON_COLD_BUS_ROM_BYTES,
        theron_v1_scene_physical_pad_read,theron_v1_scene_physical_pad_write,&pad};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fe]=0xd1; ram[0x1ff]=0x40;
    TheronV1ColdCpu cpu={.pc=0xe063,.sp=0xfd,.p=0,.x=4};
    unsigned steps=0,cycles=0;
    while (cpu.pc!=0x40d2 && steps++<1000)
        assert(theron_v1_native_joy_call_step(&bus,&cpu,&cycles) && cycles);
    assert(steps<1000 && cpu.sp==0xff && cpu.a==0 && cpu.x==4 && cpu.y==5);
    assert((cpu.p&0x83u)==3 && ram[0x228]==8);
    for (unsigned i=1;i<5;i++) assert(ram[0x228+i]==0);
    free(cd); free(rom);
    puts("PASS: System Card five-port joy scan");
    return 0;
}
