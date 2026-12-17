#include "theron_v1_native_boot_pointer.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void check(const char *path,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,(long)sector*2352+960,SEEK_SET));
    uint8_t bytes[96],selector[8]; assert(fread(bytes,1,sizeof bytes,f)==sizeof bytes);
    assert(!fseek(f,(long)(sector-8)*2352+0x76e,SEEK_SET));
    assert(fread(selector,1,sizeof selector,f)==sizeof selector); fclose(f);
    uint64_t hash=UINT64_C(14695981039346656037);
    for (unsigned i=0;i<93;i++) { hash^=bytes[i]; hash*=UINT64_C(1099511628211); }
    assert(hash==UINT64_C(0x9e75a8a513fb0994));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    memcpy(cd+(0x82-0x68)*8192+0xbb0,bytes,sizeof bytes);
    memcpy(cd+(0x80-0x68)*8192+0xf5e,selector,sizeof selector);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Return frame from the actual JSR $4BB0 at $4984. */
    ram[0x1fe]=0x86; ram[0x1ff]=0x49;
    TheronV1ColdCpu cpu={.pc=0x4bb0,.sp=0xfd,.p=4};
    unsigned cycles,steps=0;
    cd[(0x82-0x68)*8192+0xc11]=0;
    while(cpu.pc!=0x4987 && steps++<100) {
        if (!theron_v1_native_boot_return_step(&bus,&cpu,&cycles) || !cycles) { fprintf(stderr,"failed pc=%04x p=%02x step=%u\n",cpu.pc,cpu.p,steps); abort(); }
    }
    assert(steps==3 && cpu.sp==0xff);
    cd[(0x82-0x68)*8192+0xc11]=1;
    cd[(0x82-0x68)*8192+0xc10]=1;
    cd[(0x82-0x68)*8192+0xc0f]=1;
    cd[(0x82-0x68)*8192+0xc0d]=1;
    cd[(0x82-0x68)*8192+0xc0e]=0xff;
    ram[0x1fe]=0x86; ram[0x1ff]=0x49;
    cpu=(TheronV1ColdCpu){.pc=0x4bb0,.sp=0xfd,.p=4};
    steps=0;
    while(cpu.pc!=0x4987 && steps++<100) {
        if (!theron_v1_native_boot_return_step(&bus,&cpu,&cycles) || !cycles) { fprintf(stderr,"failed pc=%04x p=%02x step=%u\n",cpu.pc,cpu.p,steps); abort(); }
    }
    assert(steps<100 && cpu.sp==0xff && cpu.a==1);
    /* Selector call pushes a genuine nested frame in bank $80. */
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,2,0x80));
    ram[0x1fe]=0x86; ram[0x1ff]=0x49;
    cpu=(TheronV1ColdCpu){.pc=0x4f5e,.sp=0xfd,.p=4};
    for (unsigned i=0;i<3;i++)
        assert(theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x3114 && cpu.x==0xc1 && cpu.y==0x4e && cpu.sp==0xfb);
    assert(ram[0x1fc]==0x64 && ram[0x1fd]==0x4f);
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    check(jp,0x4d0); check(us,0x4d1);
    puts("PASS JP/US authentic scroll early/full and selector entry"); return 0;
}
