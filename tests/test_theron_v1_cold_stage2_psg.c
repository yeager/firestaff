#include "theron_v1_cold_stage2_psg.h"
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
    /* Explicit source-input fixture. The $F8 byte remains live. */
    main[0xff]=1; main[0xf8]=0x9a;
    TheronV1ColdCpu cpu={0x4018,1,0x34,0x56,0x85,0xff};
    unsigned cycles=0;
    for (unsigned i=0;i<32 && cpu.pc!=0xc019;i++) {
        if (cpu.pc==0xfe1f) {
            uint8_t old=main[0x1fe]; main[0x1fe]^=1;
            CHECK(theron_v1_cold_stage2_psg_step(&bus,&cpu,&cycles)==THERON_STAGE2_PSG_INVALID);
            CHECK(cpu.pc==0xfe1f); main[0x1fe]=old;
        }
        CHECK(theron_v1_cold_stage2_psg_step(&bus,&cpu,&cycles)==THERON_STAGE2_PSG_STEP);
        CHECK(cycles>0);
    }
    CHECK(cpu.pc==0xc019 && cpu.a==0x9a && cpu.x==2 && cpu.y==0x56 &&
        cpu.sp==0xf8 && bus.mpr[6]==2 && (cpu.p&0x83)==0x80);
    CHECK(main[0x1ff]==0x40 && main[0x1fe]==0x1a && main[0x1fd]==0x34 &&
        main[0x1fc]==0x56 && main[0x1fb]==0x84 && main[0x1fa]==0xfe &&
        main[0x1f9]==0x21);
    CHECK(theron_v1_cold_stage2_psg_step(&bus,&cpu,&cycles)==THERON_STAGE2_PSG_BOUNDARY && !cycles);
    bus.mpr[6]=0x84; cpu.pc=0x4018; cpu.sp=0xff; main[0xff]=2;
    CHECK(theron_v1_cold_stage2_psg_step(&bus,&cpu,&cycles)==THERON_STAGE2_PSG_INVALID);
    CHECK(cpu.pc==0x4018 && cpu.sp==0xff);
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
    puts("PASS: authentic cold PSG dispatcher boundary");
    return 0;
}
