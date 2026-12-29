#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_lift_visibility.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Controlled unit fixtures. Original media supplies all executed code. */
static void putword(uint8_t *ram,unsigned offset,uint16_t v)
{ ram[offset]=(uint8_t)v; ram[offset+1]=(uint8_t)(v>>8); }

int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb"); assert(f);
    uint8_t *media=malloc(0x51800u); assert(media);
    assert(fread(media,1,0x51800u,f)==0x51800u); fclose(f);
    static uint8_t ram[2][8192],cd[2][262144],bram[2][2048];
    TheronV1SceneColdMappedBus bus[2];
    TheronV1NativeMainInitSource source={.wrapper_pc=0x45dd,.tag=0x4d494e31u};
    memcpy(source.mapper,media+0x11800u+(0x44e7u&8191u),sizeof source.mapper);
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    for (unsigned sample=0;sample<256;sample++) {
        memset(ram,0,sizeof ram); memset(bram,0,sizeof bram);
        for (unsigned i=0;i<2;i++) {
            memcpy(cd[i],media+0x11800u,sizeof cd[i]);
            ram[i][0]=0x68;
            putword(ram[i],0x1d1,0x4621);
            ram[i][0x1d3]=0x6e;
            putword(ram[i],0x1d4,0x5d95);
            putword(ram[i],0x1d6,0x5337);
            putword(ram[i],0x1d8,0xc230);
            TheronV1SceneColdBusStorage storage={.main_ram=ram[i],.main_size=sizeof ram[i],
                .cd_ram=cd[i],.cd_size=sizeof cd[i],.backup_ram=bram[i],
                .backup_size=sizeof bram[i]};
            assert(theron_v1_scene_cold_bus_bind(&bus[i],&storage,mpr,false));
        }
        TheronV1ColdCpu cpu[2]={{.pc=0xc9c5,.a=(uint8_t)(sample*3),
            .x=0x57,.y=(uint8_t)sample,.p=(uint8_t)(sample&0xc7),.sp=0xd0}};
        cpu[1]=cpu[0];
        unsigned count=0;
        while (cpu[0].pc!=0x4622u) {
            assert(count++<100u);
            unsigned n[2]={0};
            bool mapper=cpu[0].pc>=0x44e7u && cpu[0].pc<=0x44f0u;
            if (mapper)
                assert(theron_v1_native_main_visibility_step(&source,&bus[0],&cpu[0],&n[0]));
            else if (!theron_v1_lift_visibility_step(&bus[0],&cpu[0],&n[0])) {
                fprintf(stderr,"lift failed pc=%04x sp=%02x step=%u sample=%u\n",
                    cpu[0].pc,cpu[0].sp,count,sample); abort();
            }
            assert(theron_v1_native_main_visibility_step(&source,&bus[1],&cpu[1],&n[1]));
            assert(n[0]==n[1] && cpu[0].pc==cpu[1].pc && cpu[0].a==cpu[1].a &&
                cpu[0].x==cpu[1].x && cpu[0].y==cpu[1].y && cpu[0].p==cpu[1].p &&
                cpu[0].sp==cpu[1].sp && !memcmp(bus[0].mpr,bus[1].mpr,8) &&
                !memcmp(ram[0],ram[1],sizeof ram[0]) &&
                !memcmp(cd[0],cd[1],sizeof cd[0]));
        }
        assert(count>20u);
    }
    TheronV1ColdCpu cpu={.pc=0xc9c5,.sp=0xd0};
    unsigned n=0;
    cd[0][5u*8192u+(0xc9c5u&8191u)]^=1u;
    assert(!theron_v1_lift_visibility_step(&bus[0],&cpu,&n) && cpu.pc==0xc9c5u);
    cd[0][5u*8192u+(0xc9c5u&8191u)]^=1u;
    ram[0][0x1d1]^=1u;
    assert(!theron_v1_lift_visibility_step(&bus[0],&cpu,&n) && cpu.pc==0xc9c5u);
    free(media); puts("PASS 256 source-qualified visibility cases, instruction differential and rejection");
    return 0;
}
