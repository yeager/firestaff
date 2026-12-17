#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { unsigned count; uint8_t vdc[516]; } Io;
static bool write_io(void *ctx,uint32_t addr,uint8_t v)
{
    Io *io=ctx;
    if (addr==0x1fe002 || addr==0x1fe003) {
        assert(io->count<516 && addr==0x1fe002+(io->count&1u));
        io->vdc[io->count++]=v; return true;
    }
    return addr>=0x1fe000 && addr<=0x1fe003;
}
static void check(const char *path,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    /* Load the original user bytes into the actual mapped bank. */
    for (unsigned a=0x4932;a<=0x5110;a++) {
        unsigned off=(unsigned)(960-16+(int)a-0x4bb0);
        assert(!fseek(f,(long)(sector+off/2048)*2352+16+off%2048,SEEK_SET));
        assert(fread(cd+base+(a&0x1fff),1,1,f)==1);
    }
    fclose(f);
    Io io={0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,write_io,&io};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fe]=0xc2; ram[0x1ff]=0x49;
    TheronV1ColdCpu cpu={.pc=0x50f1,.sp=0xfd,.p=0x94,.a=0x42,.x=3,.y=4};
    unsigned cycles;
    for (unsigned i=0;i<3;i++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x49c3 && cpu.sp==0xff && cycles==7 && io.count==0);
    ram[0x1fe]=0xc2; ram[0x1ff]=0x49; ram[0x7d9]=1; ram[0xf3]=0x34; ram[0xf4]=0xff;
    cpu=(TheronV1ColdCpu){.pc=0x50f1,.sp=0xfd,.p=0x94,.x=3,.y=4};
    unsigned steps=0;
    while(cpu.pc!=0x49c3 && steps++<30)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(steps<30 && cpu.sp==0xff && cycles==7 && io.count==516);
    assert(ram[0xf4]==7 && !memcmp(io.vdc+4,cd+base+0xef1,512));
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    check(jp,0x4d0); check(us,0x4d1);
    puts("PASS JP/US IRQ tile gate, nested VDC port and 512-byte TIA"); return 0;
}
