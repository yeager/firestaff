#include "theron_v1_cold_stage2_bank.h"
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
    /* Explicit source-return fixture at $4050. */
    TheronV1ColdCpu cpu={0x4050,0x12,3,0,3,0xff};
    unsigned cycles=0,total=0;
    for (unsigned i=0;i<64 && cpu.pc!=0xe009;i++) {
        CHECK(theron_v1_cold_stage2_bank_step(&bus,&cpu,&cycles)==THERON_STAGE2_BANK_STEP);
        total+=cycles;
    }
    CHECK(cpu.pc==0xe009 && cpu.sp==0xfb && cpu.x==3 && cpu.a==1);
    CHECK(!memcmp(bus.mpr,mpr,8) && total>1379);
    CHECK(main[0xfc]==0 && main[0xfe]==0xe3 && main[0xfd]==3 &&
        main[0xf8]==2 && main[0xfa]==0 && main[0xfb]==0x30 && main[0xff]==1);
    CHECK(main[0x1ff]==0x40 && main[0x1fe]==0x6b &&
        main[0x1fd]==0x40 && main[0x1fc]==0xcf);
    CHECK(theron_v1_cold_stage2_bank_step(&bus,&cpu,&cycles)==THERON_STAGE2_BANK_BOUNDARY && !cycles);
    main[0x1fc]^=1;
    CHECK(theron_v1_cold_stage2_bank_step(&bus,&cpu,&cycles)==THERON_STAGE2_BANK_INVALID);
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
    puts("PASS: authentic cold bank setup and CD-read boundary");
    return 0;
}
