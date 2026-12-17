#include "theron_v1_cold_stage2_prefix.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static bool run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    uint8_t *track=NULL,*main=NULL,*cd=NULL;
    uint8_t backup[2048]={0};
    bool ok=false;
    CHECK(f && !fseek(f,0,SEEK_END));
    long len=ftell(f);
    CHECK(len>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)len); main=calloc(1,8192); cd=calloc(1,262144);
    CHECK(track && main && cd && fread(track,1,(size_t)len,f)==(size_t)len);
    TheronV1SceneColdBootstrap bootstrap;
    CHECK(theron_v1_scene_cold_bootstrap_read(track,(size_t)len,md5,&bootstrap));
    memcpy(cd+24u*8192u,bootstrap.bytes,sizeof bootstrap.bytes);
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Explicit test-owned CPU/RAM state. No captured CPU is installed. */
    TheronV1ColdCpu cpu={0x4002,0x12,0x34,0x56,0x85,0xff};
    for (unsigned i=0;i<256;i++) main[i]=(uint8_t)(i^0xa5u);
    unsigned cycles=0;
    cd[24u*8192u+2u]^=1;
    CHECK(theron_v1_cold_stage2_prefix_step(&bus,&cpu,&cycles)==THERON_STAGE2_PREFIX_INVALID);
    CHECK(cpu.pc==0x4002 && main[1]==(uint8_t)(1^0xa5u));
    cd[24u*8192u+2u]^=1;
    CHECK(theron_v1_cold_stage2_prefix_step(&bus,&cpu,&cycles)==THERON_STAGE2_PREFIX_STEP);
    CHECK(cycles==107 && cpu.pc==0x4009 && cpu.a==0x12 && cpu.x==0x34 &&
        cpu.y==0x56 && cpu.sp==0xff && cpu.p==0x85);
    for (unsigned i=0;i<16;i++) CHECK(main[i]==0xa5);
    CHECK(main[0x1ff]==0x56 && main[0x1fe]==0x12 && main[0x1fd]==0x34);
    CHECK(theron_v1_cold_stage2_prefix_step(&bus,&cpu,&cycles)==THERON_STAGE2_PREFIX_STEP);
    CHECK(cycles==785 && cpu.pc==0x4010);
    for (unsigned i=0;i<128;i++) CHECK(main[0x700+i]==main[i]);
    CHECK(theron_v1_cold_stage2_prefix_step(&bus,&cpu,&cycles)==THERON_STAGE2_PREFIX_STEP);
    CHECK(cycles==2 && cpu.pc==0x4011 && cpu.a==0 && cpu.p==0x85);
    CHECK(theron_v1_cold_stage2_prefix_step(&bus,&cpu,&cycles)==THERON_STAGE2_PREFIX_BOUNDARY && !cycles);
    bus.mpr[2]=0x81;
    CHECK(theron_v1_cold_stage2_prefix_step(&bus,&cpu,&cycles)==THERON_STAGE2_PREFIX_INVALID);
    ok=true;
done:
    if (f) fclose(f);
    free(track); free(main); free(cd); return ok;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        if (!run(paths[i],ids[i])) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: authentic cold stage-two prefix");
    return 0;
}
