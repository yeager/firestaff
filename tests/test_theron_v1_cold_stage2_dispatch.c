#include "theron_v1_cold_stage2_dispatch.h"
#include "theron_v1_cold_stage2_entry.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct { unsigned fade,psg,video; } Io;
static bool write_io(void *ctx,uint32_t a,uint8_t v)
{
    Io *io=ctx;
    if (a==0x1ff80fu && v==0) { ++io->fade; return true; }
    if (a==0x1fec01u && v==0) { ++io->psg; return true; }
    static const uint32_t first[]={0x1fe000,0x1fe002,0x1fe003,0x1fe402,0x1fe403};
    static const uint8_t values[]={5,0x27,0x12,0,0};
    unsigned n=io->video;
    if (n<1029 && (n<5 ? a==first[n] && v==values[n] :
        a==0x1fe404u+((n-5u)&1u) && v==0)) { ++io->video; return true; }
    return false;
}
static bool run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    uint8_t *track=NULL,*main=NULL,*cd=NULL,backup[2048]={0};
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
    Io io={0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,NULL,write_io,&io};
    for (unsigned scenario=0;scenario<2;scenario++) {
        memset(main,0,8192); io=(Io){0}; main[0xe7]=scenario ? 0 : 0x80;
        main[0xf3]=0x27; main[0xf4]=0x12;
        TheronV1SceneColdMappedBus bus;
        CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        TheronV1ColdCpu cpu={0x4002,0,0x34,0x56,0x85,0xff};
        unsigned cycles=0,steps=0;
        TheronStage2DispatchResult r=THERON_STAGE2_DISPATCH_STEP;
        while (steps++<3000 && r==THERON_STAGE2_DISPATCH_STEP) {
            r=theron_v1_cold_stage2_dispatch_step(&bus,&cpu,&cycles);
            if (r==THERON_STAGE2_DISPATCH_STEP) CHECK(cycles>0);
            if (r==THERON_STAGE2_DISPATCH_SERVICE && cpu.pc==0xe04e) {
                /* Explicit test-owned successful service return. */
                TheronV1ColdCpu returned=cpu;
                returned.pc=0x4166; returned.sp=(uint8_t)(cpu.sp+2u);
                returned.a=0;
                CHECK(theron_v1_cold_stage2_entry_resume(&bus,&cpu,&returned));
                r=THERON_STAGE2_DISPATCH_STEP;
            }
        }
        CHECK(steps<3000 && io.fade==1);
        if (scenario) CHECK(r==THERON_STAGE2_DISPATCH_UNSUPPORTED && cpu.pc==0xc01d && !io.psg);
        else CHECK(r==THERON_STAGE2_DISPATCH_SERVICE && cpu.pc==0xe009 &&
            !cycles && cpu.sp==0xfb && bus.mpr[6]==0x84 && io.psg==1 && io.video==1029 &&
            main[0xfc]==0 && main[0xfe]==0xe3 && main[0xfd]==3 && main[0xf8]==2);
    }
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
    puts("PASS: authentic stage-two source dispatch");
    return 0;
}
