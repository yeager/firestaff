#include "theron_v1_native_transfer_37d8.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    for (unsigned a=0x36d2;a<0x3836;a++) {
        size_t off=(size_t)(sector+(a-0x3000u)/2048u)*2352u+16u+(a&2047u);
        assert(off<(size_t)len); ram[a-0x2000u]=raw[off];
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* The recorded first index $D8 resolves $2803 + 6*$D8 = $2D13.
     * Byte values at that address exercise carry propagation. */
    ram[0x17cc]=0xd8;
    ram[0xd13]=0x11; ram[0xd14]=0xfe; ram[0xd15]=0x33;
    ram[0xd16]=0x44; ram[0xd17]=0x55;
    ram[0x1ed]=0xd4; ram[0x1ee]=0x36; ram[0x1ef]=0x41; ram[0x1f0]=0x31;
    TheronV1ColdCpu cpu={.pc=0x37d8,.sp=0xec,.p=0};
    unsigned cycles=0;
    for (unsigned n=0;cpu.pc!=0x36d5 && n<300;n++)
        assert(theron_v1_native_transfer_37d8_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x36d5 && cpu.sp==0xee);
    assert(ram[0]==0x13 && ram[1]==0x2d && ram[0x24]==0x10 &&
        ram[0x23]==0x02 && ram[0x22]==1 && ram[0x1e]==0x33);
    assert(ram[0x17d0]==0x44 && ram[0x17d1]==0x55 && ram[0x25]==1);
    cpu.pc=0x37d8; cpu.sp=0xec; ram[0x1ed]^=1;
    assert(!theron_v1_native_transfer_37d8_step(&bus,&cpu,&cycles));
    ram[0x1ed]^=1; ram[0x17d8]^=1;
    assert(!theron_v1_native_transfer_37d8_step(&bus,&cpu,&cycles));
    free(cd); free(raw);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,THERON_TRACK02_MD5_JP_BIN,0x4c3);
    if (us) check(us,THERON_TRACK02_MD5_US_BIN,0x4c4);
    puts("PASS: authentic transfer setup and live index multiplication");
    return 0;
}
