#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run(const char *path,const char *md5,size_t base)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*ram=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && ram && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    for (size_t i=0;i<8192;i++) {
        size_t u=base+0x4000u+i, off=(u/2048u)*2352u+16u+u%2048u;
        assert(off<(size_t)len); cd[(0x80u-0x68u)*8192u+i]=raw[off];
    }
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Source-derived frame from $402C and the $4319 trampoline. */
    ram[0x1fa]=0x2e; ram[0x1fb]=0x40; ram[0x1fc]=0x2a; ram[0x1fd]=0x43;
    ram[0x1fe]=0x60; ram[0x1ff]=0xac;
    ram[0xfc]=0x56; ram[0xfd]=0x34; ram[0xfe]=0x12; ram[0xff]=0x9a;
    TheronV1ColdCpu c={0xe00c,0x71,0x82,0x93,0x41,0xf9};
    unsigned cycles=0;
    ram[0x1fa]^=1;
    assert(theron_v1_syscard_cd_seek_step(&bus,&c,&cycles)==THERON_CD_SEEK_INVALID);
    assert(c.pc==0xe00c && c.sp==0xf9);
    ram[0x1fa]^=1;
    TheronV1CdSeekResult r=THERON_CD_SEEK_STEP;
    unsigned steps=0;
    while (r==THERON_CD_SEEK_STEP && steps<300) {
        r=theron_v1_syscard_cd_seek_step(&bus,&c,&cycles);
        assert(cycles); ++steps;
    }
    assert(r==THERON_CD_SEEK_HANDOFF && c.pc==0xe900 && c.sp==0xf7);
    assert(ram[0x1f8]==0xea && ram[0x1f9]==0xed);
    assert(ram[0x24c]==8 && ram[0x24d]==0x56 && ram[0x24e]==0x34 &&
        ram[0x24f]==0x12 && ram[0x250]==1 && ram[0x251]==0);
    assert(ram[0x260+4]==0x56 && ram[0x260+5]==0x34 &&
        ram[0x260+6]==0x12 && ram[0x260+7]==0x9a);
    free(raw); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,0x25f800u);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,0x260000u);
    puts("PASS: authentic CD_SEEK prefix and command handoff"); return 0;
}
