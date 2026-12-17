#include "theron_v1_cold_stage2_fade.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct { unsigned writes; uint8_t value; bool reject; } Io;
static bool write_io(void *p,uint32_t a,uint8_t v)
{
    Io *io=p;
    if (a!=0x1ff80fu || io->reject) return false;
    ++io->writes; io->value=v; return true;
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
    /* Explicit fixture matching observed entry registers, with test-owned P. */
    TheronV1ColdCpu cpu={0x4011,0,0xff,0xff,0x85,0xff};
    unsigned cycles=0;
    const uint16_t pcs[]={0xe02d,0xf379,0xf37b,0xf37e,0x4014,0x4016,0x4018};
    const unsigned times[]={7,4,2,5,7,2,4};
    for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
        if (cpu.pc==0xf37eu) {
            uint8_t old=main[0x1fe]; main[0x1fe]^=1;
            CHECK(theron_v1_cold_stage2_fade_step(&bus,&cpu,&cycles)==THERON_STAGE2_FADE_INVALID);
            CHECK(cpu.pc==0xf37e); main[0x1fe]=old;
        }
        CHECK(theron_v1_cold_stage2_fade_step(&bus,&cpu,&cycles)==THERON_STAGE2_FADE_STEP);
        CHECK(cpu.pc==pcs[i] && cycles==times[i]);
    }
    CHECK(io.writes==1 && io.value==0 && main[0xff]==1 &&
        main[0x1ff]==0x40 && main[0x1fe]==0x13 && cpu.sp==0xff && cpu.a==1);
    CHECK(theron_v1_cold_stage2_fade_step(&bus,&cpu,&cycles)==THERON_STAGE2_FADE_BOUNDARY && !cycles);
    cpu.pc=0x4011; cpu.a=0; cpu.sp=0xff; io.reject=true;
    for (unsigned i=0;i<3;i++)
        CHECK(theron_v1_cold_stage2_fade_step(&bus,&cpu,&cycles)==THERON_STAGE2_FADE_STEP);
    CHECK(cpu.pc==0xf37b);
    CHECK(theron_v1_cold_stage2_fade_step(&bus,&cpu,&cycles)==THERON_STAGE2_FADE_INVALID);
    CHECK(cpu.pc==0xf37b && io.writes==1);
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
    puts("PASS: authentic stage-two CD fade handoff");
    return 0;
}
