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
    static const uint16_t returns[]={0x40d1,0x6e43,0x5d37,0x5cb5,0x7569,0x7567,0x7578,0x7576,0x7587,0x7585,0x5049,0x5042};
    for (unsigned i=0;i<sizeof returns/sizeof returns[0];i++) {
        theron_v1_scene_physical_pad_bind(&pad,8,NULL,NULL,NULL);
        memset(ram,0,sizeof ram);
        ram[0x1fe]=(uint8_t)returns[i]; ram[0x1ff]=(uint8_t)(returns[i]>>8);
        TheronV1ColdCpu cpu={.pc=0xe063,.sp=0xfd,.p=0,.x=4};
        unsigned steps=0,cycles=0;
        while (cpu.pc!=(uint16_t)(returns[i]+1u) && steps++<1000)
            assert(theron_v1_native_joy_call_step(&bus,&cpu,&cycles) && cycles);
        assert(steps<1000 && cpu.sp==0xff && cpu.a==0 && cpu.x==4 && cpu.y==5);
        assert((cpu.p&0x83u)==3 && ram[0x228]==8);
        for (unsigned j=1;j<5;j++) assert(ram[0x228+j]==0);
    }
    /* Reject adjacent return addresses at both the vector and final RTS.
     * The new callers are JP $7567 and US $7565 in the source projection. */
    const uint16_t invalid[]={0x1234,0x7566,0x7568,0x756a,0x7577,0x7579,0x7584,0x7586,0x7588};
    for (unsigned i=0;i<sizeof invalid/sizeof invalid[0];i++) {
        ram[0x1fe]=(uint8_t)invalid[i]; ram[0x1ff]=(uint8_t)(invalid[i]>>8);
        for (unsigned phase=0;phase<2;phase++) {
            TheronV1ColdCpu rejected={.pc=phase ? 0xe503 : 0xe063,.sp=0xfd,.p=0,.x=4};
            TheronV1ColdCpu before=rejected;
            unsigned cycles=123;
            assert(!theron_v1_native_joy_call_step(&bus,&rejected,&cycles));
            assert(rejected.pc==before.pc && rejected.a==before.a && rejected.x==before.x &&
                rejected.y==before.y && rejected.p==before.p && rejected.sp==before.sp && cycles==123u);
        }
    }
    free(cd); free(rom);
    puts("PASS: System Card five-port joy scan");
    return 0;
}
