#include "theron_v1_native_irq_vdc.h"
#include "theron_v1_native_irq_scroll.h"
#include "theron_v1_native_irq_5111.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void check(const char *path,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t caller[3],code[44],scroll_caller[3],scroll[16],tile_caller[3],tile[16];
    assert(!fseek(f,(long)sector*2352+0x1ca,SEEK_SET));
    assert(fread(caller,1,sizeof caller,f)==sizeof caller);
    assert(!fseek(f,(long)(sector+1u)*2352+0x6ee,SEEK_SET));
    assert(fread(code,1,sizeof code,f)==sizeof code);
    assert(!fseek(f,(long)sector*2352+0x1df,SEEK_SET));
    assert(fread(scroll_caller,1,sizeof scroll_caller,f)==sizeof scroll_caller);
    assert(!fseek(f,(long)(sector+1u)*2352+0x71a,SEEK_SET));
    assert(fread(scroll,1,sizeof scroll,f)==sizeof scroll);
    assert(!fseek(f,(long)sector*2352+0x1dc,SEEK_SET));
    assert(fread(tile_caller,1,sizeof tile_caller,f)==sizeof tile_caller);
    assert(!fseek(f,(long)(sector+1u)*2352+0x120,SEEK_SET));
    assert(fread(tile,1,sizeof tile,f)==sizeof tile); fclose(f);
    assert(caller[0]==0x20 && caller[1]==0xde && caller[2]==0x56);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    memcpy(cd+base+0x9ba,caller,sizeof caller);
    memcpy(cd+base+0x16de,code,sizeof code);
    memcpy(cd+base+0x9cf,scroll_caller,sizeof scroll_caller);
    memcpy(cd+base+0x170a,scroll,sizeof scroll);
    memcpy(cd+base+0x9cc,tile_caller,sizeof tile_caller);
    memcpy(cd+base+0x1110,tile,sizeof tile);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fe]=0xbc; ram[0x1ff]=0x49;
    TheronV1ColdCpu cpu={.pc=0x56de,.sp=0xfd,.p=0x16};
    unsigned cycles,total=0;
    for (unsigned i=0;i<3;i++) {
        assert(theron_v1_native_irq_vdc_step(&bus,&cpu,&cycles)); total+=cycles;
    }
    assert(cpu.pc==0x49bd && cpu.sp==0xff && total==16 && !memcmp(mpr,bus.mpr,8));
    ram[0x1fe]=0xd1; ram[0x1ff]=0x49;
    cpu=(TheronV1ColdCpu){.pc=0x570a,.sp=0xfd,.p=0x16};
    total=0;
    for (unsigned i=0;i<3;i++) {
        assert(theron_v1_native_irq_scroll_step(&bus,&cpu,&cycles)); total+=cycles;
    }
    assert(cpu.pc==0x49d2 && cpu.sp==0xff && total==16);
    const uint16_t targets[]={0x49d2,0x49d2,0x5756,0x57c2};
    for (unsigned mode=1;mode<4;mode++) {
        cd[base+0x18db]=(uint8_t)mode;
        ram[0x1fe]=0xd1; ram[0x1ff]=0x49;
        cpu=(TheronV1ColdCpu){.pc=0x570a,.sp=0xfd,.p=0x16};
        unsigned steps=0;
        while (cpu.pc!=targets[mode] && steps++<20)
            assert(theron_v1_native_irq_scroll_step(&bus,&cpu,&cycles));
        assert(steps<20 && cpu.pc==targets[mode] &&
            cpu.sp==(mode==1 ? 0xff : 0xfd));
    }
    memset(cd+base+0xef1,0x55,0x200);
    ram[0x1fe]=0xce; ram[0x1ff]=0x49;
    cpu=(TheronV1ColdCpu){.pc=0x5111,.sp=0xfd,.p=0x16};
    total=0;
    for (unsigned i=0;i<5;i++) {
        assert(theron_v1_native_irq_5111_step(&bus,&cpu,&cycles)); total+=cycles;
    }
    assert(cpu.pc==0x49cf && cpu.sp==0xff && total==3104);
    for (unsigned i=0;i<0x200;i++) assert(cd[base+0xef1+i]==0);
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    check(jp,0x4d0); check(us,0x4d1);
    puts("PASS JP/US IRQ VDC return"); return 0;
}
