#include "theron_v1_native_scene_tile_gate.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneTileGateSource src={0};
    assert(theron_v1_native_scene_tile_gate_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_scene_tile_gate_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    unsigned delta=src.gate_pc-0x50f1u;
    memcpy(cd+(src.gate_pc&0x1fffu),src.gate,sizeof src.gate);
    memcpy(cd+((0x4fb2u+delta)&0x1fffu),src.bounds,sizeof src.bounds);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x71,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    static const uint8_t values[]={0,1,2,3,4,0x7f,0x80,0xff};
    for (unsigned x=0;x<sizeof values;x++) for (unsigned y=0;y<sizeof values;y++) {
        memset(ram,0,8192); ram[0x2d]=3; ram[0x2e]=4;
        ram[0x1fe]=0x12; ram[0x1ff]=0xa0;
        TheronV1ColdCpu cpu={.pc=src.gate_pc,.a=0x55,.x=values[x],.y=values[y],
            .p=0,.sp=0xfd};
        TheronV1NativeSceneTileGateResult r=THERON_NATIVE_TILE_GATE_STEP;
        unsigned cycles=0;
        for (unsigned i=0;i<100 && r==THERON_NATIVE_TILE_GATE_STEP;i++) {
            r=theron_v1_native_scene_tile_gate_step(&src,&bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_TILE_GATE_INVALID && cycles);
        }
        bool inside=values[x]<3 && values[y]<4;
        if (inside) {
            assert(r==THERON_NATIVE_TILE_GATE_LOOKUP &&
                cpu.pc==0x50c7u+delta && cpu.sp==0xfb);
            assert(ram[0x1fc]==(uint8_t)(0x50fcu+delta) && ram[0x1fd]==(uint8_t)((0x50fcu+delta)>>8));
        } else {
            assert(r==THERON_NATIVE_TILE_GATE_RETURN && cpu.pc==0xa013 &&
                cpu.sp==0xff && cpu.a==0);
        }
    }
    free(track); free(ram); free(cd); return 0;
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp,"b7afb338ad31be1025b53f9aff12d73a")) return 1;
    if (us && run(us,"f23601102138f87c33025877767ebf76")) return 1;
    puts("PASS: live tile gate bounds and source call frames"); return 0;
}
