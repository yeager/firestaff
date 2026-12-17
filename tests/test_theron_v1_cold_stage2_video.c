#include "theron_v1_cold_stage2_video.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct { unsigned writes; bool reject; } Io;
static bool write_io(void *p,uint32_t a,uint8_t v)
{
    Io *io=p;
    static const uint32_t first[]={0x1fe000,0x1fe002,0x1fe003,0x1fe402,0x1fe403};
    static const uint8_t values[]={5,0x27,0x12,0,0};
    if (io->reject || io->writes>=1029) return false;
    unsigned n=io->writes;
    if (n<5 ? a!=first[n] || v!=values[n] :
        a!=0x1fe404u+((n-5u)&1u) || v!=0) return false;
    ++io->writes; return true;
}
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
    Io io={0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,NULL,write_io,&io};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main[0xf3]=0xe7; main[0xf4]=0x12; main[0xf5]=0xff;
    TheronV1ColdCpu cpu={0x401b,0,0xff,0xff,0x85,0xff};
    unsigned cycles=0;
    for (unsigned i=0;i<3000 && cpu.pc!=0x40e3;i++) {
        if (cpu.pc==0x4026) {
            io.reject=true;
            CHECK(theron_v1_cold_stage2_video_step(&bus,&cpu,&cycles)==THERON_STAGE2_VIDEO_INVALID);
            CHECK(cpu.pc==0x4026 && !io.writes);
            io.reject=false;
        }
        CHECK(theron_v1_cold_stage2_video_step(&bus,&cpu,&cycles)==THERON_STAGE2_VIDEO_STEP);
        CHECK(cycles>0);
    }
    CHECK(cpu.pc==0x40e3 && cpu.x==3 && cpu.y==0 && cpu.sp==0xfd &&
        (cpu.p&0x87u)==3 && main[0xf3]==0x27 && main[0xf5]==0 &&
        main[0x1ff]==0x40 && main[0x1fe]==0x4f && io.writes==1029);
    CHECK(theron_v1_cold_stage2_video_step(&bus,&cpu,&cycles)==THERON_STAGE2_VIDEO_BOUNDARY && !cycles);
    main[0x1fe]^=1;
    CHECK(theron_v1_cold_stage2_video_step(&bus,&cpu,&cycles)==THERON_STAGE2_VIDEO_INVALID);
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
    puts("PASS: authentic cold video initialization and version handoff");
    return 0;
}
