#include "theron_v1_cold_stage2_psg_return.h"
#include "theron_v1_cold_stage2_psg.h"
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
    if (io->reject || a!=0x1fec01u || v!=0) return false;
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
    for (unsigned scenario=0;scenario<3;scenario++) {
        memset(main,0,8192); io=(Io){0};
        TheronV1SceneColdMappedBus bus;
        CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        main[0xff]=1; main[0xf8]=0x9a; main[0xe7]=scenario==0 ? 0x80 : scenario==1 ? 0x81 : 0;
        TheronV1ColdCpu cpu={0x4018,1,0x34,0x56,0x85,0xff};
        unsigned cycles=0;
        for (unsigned i=0;i<32 && cpu.pc!=0xc019;i++)
            CHECK(theron_v1_cold_stage2_psg_step(&bus,&cpu,&cycles)==THERON_STAGE2_PSG_STEP);
        CHECK(cpu.pc==0xc019 && cpu.sp==0xf8 && bus.mpr[6]==2);
        for (unsigned i=0;i<32 && cpu.pc!=0x401b && cpu.pc!=0xc01d;i++) {
            if (cpu.pc==0xc026) {
                io.reject=true;
                CHECK(theron_v1_cold_stage2_psg_return_step(&bus,&cpu,&cycles)==THERON_STAGE2_PSG_RETURN_INVALID);
                CHECK(cpu.pc==0xc026 && !io.writes);
                io.reject=false;
            }
            CHECK(theron_v1_cold_stage2_psg_return_step(&bus,&cpu,&cycles)==THERON_STAGE2_PSG_RETURN_STEP);
            CHECK(cycles>0);
        }
        CHECK(theron_v1_cold_stage2_psg_return_step(&bus,&cpu,&cycles)==THERON_STAGE2_PSG_RETURN_BOUNDARY && !cycles);
        if (scenario==2) {
            CHECK(cpu.pc==0xc01d && cpu.sp==0xf8 && bus.mpr[6]==2 && !io.writes);
        } else {
            CHECK(cpu.pc==0x401b && cpu.a==scenario && cpu.x==0x34 && cpu.y==0x56 &&
                cpu.sp==0xff && bus.mpr[6]==0x84 && io.writes==(scenario==0));
            CHECK((cpu.p&0x82u)==0);
        }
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
    puts("PASS: authentic cold PSG return path");
    return 0;
}
