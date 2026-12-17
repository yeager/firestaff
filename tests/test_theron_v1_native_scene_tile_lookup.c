#include "theron_v1_native_scene_tile_lookup.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneTileLookupSource src={0};
    assert(theron_v1_native_scene_tile_lookup_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_scene_tile_lookup_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    uint8_t *ram=calloc(1,8192),*cd=malloc(262144),backup[2048]={0};
    assert(ram && cd);
    /* Copy the authenticated original user sectors into the test CD banks. */
    size_t base=jp ? 0x81800u : 0x82000u;
    for (size_t i=0;i<262144u;i++) {
        size_t u=base+i, raw=(u/2048u)*2352u+16u+u%2048u;
        assert(raw<(size_t)len); cd[i]=track[raw];
    }
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x71,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned x=0;x<8;x++) for (unsigned y=0;y<8;y++) {
        memcpy(bus.mpr,mpr,8); memset(ram,0,8192);
        ram[0]=0x68; ram[0x2a]=0; ram[0x2b]=0x60; ram[0x2c]=8;
        uint16_t ret=(uint16_t)((jp ? 0x50f1u : 0x50f6u)+11u);
        ram[0x1fe]=(uint8_t)ret; ram[0x1ff]=(uint8_t)(ret>>8);
        TheronV1ColdCpu cpu={.pc=src.lookup_pc,.x=(uint8_t)x,.y=(uint8_t)y,
            .p=0,.sp=0xfd};
        unsigned raw_low=cd[8u*8192u+2u*x]+y;
        uint8_t high=(uint8_t)(cd[8u*8192u+2u*x+1u]+(raw_low>>8));
        unsigned bank=8;
        while (high&0x80u) { high=(uint8_t)(high-0x20u); ++bank; }
        TheronV1NativeSceneTileLookupResult r=THERON_NATIVE_TILE_LOOKUP_STEP;
        unsigned cycles=0;
        for (unsigned i=0;i<200 && r==THERON_NATIVE_TILE_LOOKUP_STEP;i++) {
            r=theron_v1_native_scene_tile_lookup_step(&src,&bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_TILE_LOOKUP_INVALID && cycles);
        }
        assert(r==THERON_NATIVE_TILE_LOOKUP_RETURN && cpu.pc==(uint16_t)(ret+1u));
        assert(cpu.sp==0xff && cpu.x==x && ram[0x14]==(uint8_t)raw_low &&
            ram[0x15]==high && bus.mpr[3]==(uint8_t)(0x68u+bank) && bus.mpr[4]==0x6a);
    }
    free(track); free(ram); free(cd); return 0;
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp,"b7afb338ad31be1025b53f9aff12d73a",true)) return 1;
    if (us && run(us,"f23601102138f87c33025877767ebf76",false)) return 1;
    puts("PASS: live tile lookup and bank normalization"); return 0;
}
