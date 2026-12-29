/* Compare the generated child against the source-qualified native owner.
 * The builder return is controlled here. No gameplay state is claimed. */
#include "theron_v1_lift_index_child.h"
#include "theron_v1_native_game_command.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void putword(uint8_t *ram,unsigned offset,uint16_t v)
{ ram[offset]=(uint8_t)v; ram[offset+1]=(uint8_t)(v>>8); }

int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb"); assert(f);
    uint8_t *media=malloc(0x1f800u); assert(media);
    assert(fread(media,1,0x1f800u,f)==0x1f800u); fclose(f);
    static uint8_t ram[2][8192],cd[2][262144],bram[2][2048];
    TheronV1SceneColdMappedBus bus[2];
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6e,0};
    for (unsigned sample=0;sample<256;sample++) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(bram,0,sizeof bram);
        for (unsigned i=0;i<2;i++) {
            memcpy(cd[i],media+0x11800u,8192u);
            memcpy(cd[i]+6u*8192u,media+0x1d800u,8192u);
            for (unsigned j=0;j<256;j++) ram[i][j]=(uint8_t)(j*17u+sample);
            ram[i][0x3a]=0; ram[i][0x3b]=0x20;
            putword(ram[i],0x1d1,0x5330);
            putword(ram[i],0x1d3,0x5333);
            putword(ram[i],0x1d5,0xc230);
            TheronV1SceneColdBusStorage storage={.main_ram=ram[i],.main_size=sizeof ram[i],
                .cd_ram=cd[i],.cd_size=sizeof cd[i],.backup_ram=bram[i],
                .backup_size=sizeof bram[i]};
            assert(theron_v1_scene_cold_bus_bind(&bus[i],&storage,mpr,false));
        }
        TheronV1ColdCpu cpu[2]={{.pc=0x51c5,.a=(uint8_t)sample,
            .x=(uint8_t)(sample^0x55),.y=(uint8_t)(sample^0xaa),
            .p=(uint8_t)(sample&0xc7),.sp=0xd0}};
        cpu[1]=cpu[0];
        unsigned count=0;
        while (cpu[0].pc!=0x5331u) {
            assert(count++<10u);
            if (cpu[0].pc==0x5142u) {
                /* Return from the separately owned builder. Clobber its
                 * caller-saved registers to exercise the real restore. */
                for (unsigned i=0;i<2;i++) {
                    cpu[i].pc=0x51ca; cpu[i].sp=(uint8_t)(cpu[i].sp+2u);
                    cpu[i].a=0x99; cpu[i].x=0x88; cpu[i].y=0x77;
                }
            }
            unsigned n[2]={0};
            assert(theron_v1_lift_index_child_step(&bus[0],&cpu[0],&n[0]));
            assert(theron_v1_native_game_command_step(&bus[1],&cpu[1],true,&n[1]));
            assert(n[0]==n[1] && cpu[0].pc==cpu[1].pc && cpu[0].a==cpu[1].a &&
                cpu[0].x==cpu[1].x && cpu[0].y==cpu[1].y && cpu[0].p==cpu[1].p &&
                cpu[0].sp==cpu[1].sp && !memcmp(ram[0],ram[1],sizeof ram[0]) &&
                !memcmp(bus[0].mpr,bus[1].mpr,8));
        }
        assert(count==7u && cpu[0].x==(uint8_t)(sample^0x55) &&
            cpu[0].y==(uint8_t)sample && cpu[0].a==ram[0][sample]);
    }
    TheronV1ColdCpu cpu={.pc=0x51c5,.sp=0xd0};
    unsigned n=0;
    cd[0][0x11c5]^=1;
    assert(!theron_v1_lift_index_child_step(&bus[0],&cpu,&n) && cpu.pc==0x51c5);
    cd[0][0x11c5]^=1;
    ram[0][0x1d1]^=1;
    assert(!theron_v1_lift_index_child_step(&bus[0],&cpu,&n) && cpu.pc==0x51c5);
    free(media); puts("PASS 256 index-child differential cases and rejection");
    return 0;
}
