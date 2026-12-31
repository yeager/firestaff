/* Compare the generated JP plane with the qualified reference owner.
 * The Python driver authenticates the ISO before invoking this probe. */
#define THERON_TEST_PLANE_REFERENCE 1
#include "../src/theron/theron_v1_native_scene_jp_blookup.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void reset_frame(TheronV1SceneColdMappedBus *bus,uint8_t *ram)
{
    static const uint8_t frame[]={0xd6,0xcb,0xc0,0x2b,0xd2,0xc1,0x70,0x4d,
        0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
    assert(theron_v1_scene_cold_bus_set_mpr(bus,3,0x77));
    assert(theron_v1_scene_cold_bus_set_mpr(bus,4,0x78));
    assert(theron_v1_scene_cold_bus_set_mpr(bus,5,0x69));
    memcpy(ram+0x1ef,frame,sizeof frame);
    ram[0]=0x68; ram[0xc1]=0x0f; ram[0xbe]=0; ram[0xbf]=0x60;
}

static bool same_cpu(const TheronV1ColdCpu *a,const TheronV1ColdCpu *b)
{
    return a->pc==b->pc && a->sp==b->sp && a->a==b->a &&
        a->x==b->x && a->y==b->y && a->p==b->p;
}

static bool compare_step(TheronV1SceneColdMappedBus *bus,uint8_t *ram,
    TheronV1ColdCpu *cpu)
{
    uint8_t before[8192],after[8192],map[8],aftermap[8];
    TheronV1ColdCpu ref=*cpu,gen=*cpu;
    unsigned rc=123,gc=123;
    memcpy(before,ram,sizeof before); memcpy(map,bus->mpr,sizeof map);
    bool gok=jblookup_plane_step(bus,&gen,&gc);
    memcpy(after,ram,sizeof after); memcpy(aftermap,bus->mpr,sizeof aftermap);
    memcpy(ram,before,sizeof before); memcpy(bus->mpr,map,sizeof map);
    bool rok=jblookup_plane_reference_step(bus,&ref,&rc);
    if(gok!=rok || !same_cpu(&gen,&ref) || gc!=rc ||
        memcmp(ram,after,sizeof after) || memcmp(bus->mpr,aftermap,sizeof aftermap)) {
        fprintf(stderr,"plane differential mismatch at $%04x\n",cpu->pc);
        abort();
    }
    *cpu=ref;
    return rok;
}

int main(int argc,char **argv)
{
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb"); assert(f);
    uint8_t ram[8192]={0},cd[262144]={0},bram[2048]={0};
    assert(!fseek(f,0x11800,SEEK_SET));
    assert(fread(cd,1,sizeof cd,f)==sizeof cd); fclose(f);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
    const uint8_t mpr[]={0xff,0xf8,0x68,0x77,0x78,0x69,0x69,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    unsigned steps=0;
    for(unsigned a=0;a<9;a++) for(unsigned y=0;y<8;y++) {
        reset_frame(&bus,ram); ram[0xc0]=(uint8_t)y; ram[0xc3]=(uint8_t)a;
        TheronV1ColdCpu cpu={.pc=0xcbf9,.sp=0xee,.a=(uint8_t)a,.p=0};
        unsigned n=0;
        while(cpu.pc!=0xcbd7 && n++<3000) assert(compare_step(&bus,ram,&cpu));
        assert(cpu.pc==0xcbd7); steps+=n;
    }
    /* Exercise every byte address, including operands, with both branch
     * conditions and bit values. Mapper and RTS exits retain the owner. */
    unsigned cases=0;
    for(unsigned pc=0xcbf9;pc<0xcc38;pc++) for(unsigned flags=0;flags<8;flags++)
        for(unsigned bits=0;bits<4;bits++) {
            reset_frame(&bus,ram);
            ram[0xc0]=3; ram[0xc3]=7; ram[0x9e]=(uint8_t)(bits<<5);
            TheronV1ColdCpu cpu={.pc=(uint16_t)pc,.sp=0xee,.a=0x83,.x=3,.y=0xc9,
                .p=(uint8_t)((flags&3u)|((flags&4u)?0x80u:0u))};
            compare_step(&bus,ram,&cpu); cases++;
        }
    reset_frame(&bus,ram);
    TheronV1ColdCpu cpu={.pc=0xcbf9,.sp=0xee},before=cpu; unsigned n=123;
    cd[0x2bf9]^=1;
    assert(!jblookup_plane_step(&bus,&cpu,&n) && same_cpu(&cpu,&before) && n==123);
    cd[0x2bf9]^=1;
    cpu.p=0x08; before=cpu;
    assert(!jblookup_plane_step(&bus,&cpu,&n) && same_cpu(&cpu,&before) && n==123);
    cpu.p=0; before=cpu; ram[0x1f3]^=1;
    assert(!jblookup_plane_step(&bus,&cpu,&n) && same_cpu(&cpu,&before) && n==123);
    /* The direct frame has a separate bounded high byte. Both paths
     * must reject it before executing generated instructions. */
    reset_frame(&bus,ram);
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
    ram[0x1f0]=0x80; ram[0x1f1]=0xcb; ram[0x1f2]=1;
    const uint8_t suffix[]={0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0};
    memcpy(ram+0x1f3,suffix,sizeof suffix);
    cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xef,.p=0};
    assert(compare_step(&bus,ram,&cpu));
    for(unsigned high=0;high<=5;high+=5) {
        ram[0x1f2]=(uint8_t)high;
        cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xef,.p=0}; before=cpu; n=123;
        assert(!jblookup_plane_step(&bus,&cpu,&n) && same_cpu(&cpu,&before) && n==123);
        assert(!jblookup_plane_reference_step(&bus,&cpu,&n) && same_cpu(&cpu,&before) && n==123);
    }
    printf("PASS: JP plane lift, %u routine steps and %u single-step cases\n",steps,cases);
    return 0;
}
