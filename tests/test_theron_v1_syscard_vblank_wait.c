#include "theron_v1_syscard_vblank_wait.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct { unsigned count; bool bad; } Ports;
static bool port_write(void *ctx,uint32_t a,uint8_t v)
{
    Ports *p=ctx;
    if (p->count>=2 || a!=0x1fe000u+2u*p->count || v!=(p->count ? 0x88 : 5)) p->bad=true;
    ++p->count; return !p->bad;
}
static bool run(void)
{
    uint8_t *cd=calloc(1,262144),*ram=calloc(1,8192),backup[2048]={0};
    bool ok=false;
    CHECK(cd && ram);
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    Ports ports={0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,port_write,&ports};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned scenario=0;scenario<3;scenario++) {
        memset(ram,0,8192); ports=(Ports){0};
        ram[0xf5]=scenario==0 ? 2 : 0;
        ram[0xf3]=scenario==1 ? 0x8c : 0x80;
        ram[0x1fe]=0xf9; ram[0x1ff]=0x40; /* real caller return $40FA */
        ram[0x241]=0x31;
        TheronV1ColdCpu cpu={0xe07b,0x61,0x42,0x24,4,0xfd};
        unsigned cycles=0,total=0,comparisons=0;
        for (unsigned i=0;i<32 && cpu.pc!=0x40fa;i++) {
            if (scenario && cpu.pc==0xe3c1 && ++comparisons==(scenario==1 ? 1u : 2u)) {
                /* A live IRQ updates the timer between LDA and CMP. */
                ram[0x241]=0x32;
            }
            unsigned pc=cpu.pc;
            uint8_t prior_a=cpu.a;
            bool branch_taken=pc==0xe3c4 && (cpu.p&2u);
            bool step=theron_v1_syscard_vblank_wait_step(&bus,&cpu,&cycles);
            if (!step) fprintf(stderr,"scenario %u pc %04x sp %02x\n",scenario,pc,cpu.sp);
            CHECK(step);
            if (pc==0xe3d9 || pc==0xe3de) CHECK(cycles==6);
            if (branch_taken) CHECK(cpu.pc==0xe3c1 && cpu.a==prior_a);
            total+=cycles;
        }
        CHECK(cpu.pc==0x40fa && cpu.sp==0xff && cpu.x==0x42 && cpu.y==0x24);
        if (!scenario) CHECK(total==19 && (cpu.p&4u) && cpu.a==0x61 && !ports.count);
        if (scenario==1) CHECK(total==39 && !(cpu.p&4u) && cpu.a==0x31 && !ports.count);
        if (scenario==2) CHECK(!(cpu.p&4u) && cpu.a==0x31 && ram[0xf3]==0x88 &&
            ram[0xf7]==5 && ports.count==2 && !ports.bad);
    }
    TheronV1ColdCpu cpu={0xe07b,0,0,0,0,0xfd};
    unsigned cycles=99;
    bus.mpr[7]=1;
    CHECK(!theron_v1_syscard_vblank_wait_step(&bus,&cpu,&cycles) && cpu.pc==0xe07b && cycles==99);
    ok=true;
done:
    free(cd); free(ram); return ok;
}
int main(void)
{
    if (!run()) return 1;
    puts("PASS: authentic System Card VBlank wait");
    return 0;
}
