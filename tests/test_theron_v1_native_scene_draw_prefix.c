#include "theron_v1_native_scene_draw_prefix.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneDrawPrefixSource src;
    assert(theron_v1_native_scene_draw_prefix_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_scene_draw_prefix_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    memcpy(cd+8192u+0x3f8u,src.caller,sizeof src.caller);
    memcpy(cd+8192u+0x2d2u,src.clip,sizeof src.clip);
    memcpy(cd+8192u+0x312u,src.reject,sizeof src.reject);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned route=0;route<4;route++) {
        ram[0x1ef]=0xe4; ram[0x1f0]=0xc1; /* outer $C39E return */
        ram[0x91]=route==1 ? 0xfe : route==2 ? 0x30 : 0x10;
        ram[0x723]=route>=2 ? 0xff : 0;
        ram[0x722]=route==2 ? 0xf0 : route==3 ? 0xe0 : 3;
        ram[0x98]=route==2 ? 8 : 0;
        ram[0xa3]=2; ram[0x90]=0x10;
        TheronV1ColdCpu cpu={.pc=0xc3f8,.sp=0xee};
        TheronV1NativeDrawPrefixResult r=THERON_NATIVE_DRAW_PREFIX_STEP;
        unsigned cycles=0;
        for (unsigned i=0;i<80 && r==THERON_NATIVE_DRAW_PREFIX_STEP;i++) {
            r=theron_v1_native_scene_draw_prefix_step(&src,&bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_DRAW_PREFIX_INVALID && cycles);
        }
        if (route==3) {
            assert(r==THERON_NATIVE_DRAW_PREFIX_RETURN && cpu.pc==0xc1e5 &&
                cpu.sp==0xf0 && cpu.a==0);
        } else {
            assert(r==THERON_NATIVE_DRAW_PREFIX_CLIP_CALL && cpu.pc==0xc2eb &&
                cpu.sp==0xec && ram[0x1ed]==9 && ram[0x1ee]==0xc4);
            assert(ram[0x91]==(route==0 ? 0x13 : route==1 ? 0xff : 0x20));
        }
    }
    TheronV1ColdCpu cpu={.pc=0xc3f8,.sp=0xee}; unsigned cycles=0;
    cd[8192u+0x3f8u]^=1;
    assert(theron_v1_native_scene_draw_prefix_step(&src,&bus,&cpu,&cycles)==
        THERON_NATIVE_DRAW_PREFIX_INVALID);
    free(track); free(ram); free(cd);
    puts("Native draw prefix: normal, saturation and nonlocal rejection");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,"b7afb338ad31be1025b53f9aff12d73a");
    if (us) run(us,"f23601102138f87c33025877767ebf76");
    return 0;
}
