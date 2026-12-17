#include "theron_v1_native_irq_dispatch.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void check(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    for (unsigned a=0x4800;a<0x563d;a++) {
        unsigned sec=sector+(a-0x4800u)/2048u;
        size_t off=(size_t)sec*2352u+16u+(a&2047u);
        assert(off<(size_t)len);
        cd[(0x82u-0x68u)*8192u+(a&8191u)]=raw[off];
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1f9]=0x65; ram[0x1fa]=0x51; ram[0x1fb]=0x77;
    ram[0x1fc]=0xce; ram[0x1fd]=0x49;
    ram[0x3e]=1; ram[0x48]=0; ram[0x49]=0x26;
    ram[0x4a]=0; ram[0x4b]=0x22;
    ram[0x201]=0x12; ram[0x202]=0x34; ram[0x203]=0x56; ram[0x204]=0x78;
    TheronV1ColdCpu cpu={.pc=0x53cd,.sp=0xf8,.p=4,.y=0x77};
    unsigned cycles=0;
    for (unsigned n=0;cpu.pc!=0x535d && n<100;n++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles);
    assert(cpu.pc==0x535d && cpu.sp==0xf8 && ram[0x3e]==5);
    assert(ram[0x601]==0x12 && ram[0x602]==0x34 && ram[0x603]==0x56 && ram[0x604]==0x78);
    assert(!theron_v1_native_irq_dispatch_step(&bus,&cpu,&cycles));
    /* Execute the real nested $55FF JSR and its RTS. */
    ram[0x3e]=1; ram[0x201]=0x10;
    cpu=(TheronV1ColdCpu){.pc=0x5536,.sp=0xf8,.p=4};
    for (unsigned n=0;cpu.pc!=0x5376 && n<100;n++)
        assert(theron_v1_native_irq_dispatch_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x5376 && cpu.sp==0xf8 && ram[0x3e]==2);
    uint8_t v=0;
    assert(theron_v1_scene_cold_bus_read(&bus,0x4deb,&v) && v==1);
    cpu.pc=0x53cd; ram[0x1f9]^=1;
    assert(!theron_v1_native_irq_dispatch_step(&bus,&cpu,&cycles));
    ram[0x1f9]^=1; cd[(0x82u-0x68u)*8192u+(0x53cdu&8191u)]^=1;
    assert(!theron_v1_native_irq_dispatch_step(&bus,&cpu,&cycles));
    free(cd); free(raw);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,THERON_TRACK02_MD5_JP_BIN,0x4d0);
    if (us) check(us,THERON_TRACK02_MD5_US_BIN,0x4d1);
    puts("PASS: authentic IRQ command dispatch and nested helper");
    return 0;
}
