#include "theron_v1_cold_startup_colors.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct { const uint8_t *table; unsigned count; bool bad; } Ports;
static bool port_write(void *ctx,uint32_t physical,uint8_t value)
{
    Ports *p=ctx;
    unsigned n=p->count++;
    unsigned port=n<2 ? 2+n : 4+((n-2)&1u);
    if (n>=66 || physical!=0x1fe400u+port || value!=p->table[n]) p->bad=true;
    return !p->bad;
}
static bool run(const char *path,const char *md5,bool jp)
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
    unsigned base=jp ? 0x4bb2 : 0x4b4d;
    Ports ports={bootstrap.bytes+base-0x4000+31,0,false};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,NULL,port_write,&ports};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main[0x1ff]=0x40; main[0x1fe]=0x4f;
    TheronV1ColdCpu cpu={0x40f7,0x81,0x42,0x24,0x01,0xfd};
    unsigned cycles=0;
    for (unsigned i=0;i<5 && cpu.pc!=0xe07b;i++)
        CHECK(theron_v1_cold_startup_colors_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP);
    CHECK(cpu.pc==0xe07b && cpu.sp==0xf6);
    CHECK(theron_v1_cold_startup_colors_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_BOUNDARY && !cycles);
    /* Test-owned wait return. Real callers execute the System Card wait. */
    TheronV1ColdCpu returned=cpu;
    returned.pc=(uint16_t)(base+6); returned.sp+=2;
    TheronV1ColdCpu invalid=returned; ++invalid.sp;
    CHECK(!theron_v1_cold_startup_colors_resume(&bus,&cpu,&invalid));
    CHECK(theron_v1_cold_startup_colors_resume(&bus,&cpu,&returned));
    for (unsigned i=0;i<16 && cpu.pc!=0x40fa;i++)
        CHECK(theron_v1_cold_startup_colors_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP);
    CHECK(cpu.pc==0x40fa && cpu.sp==0xfd && cpu.a==0x81 && cpu.x==0x42 &&
        cpu.y==0x24 && ports.count==66 && !ports.bad);
    CHECK(theron_v1_cold_startup_colors_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_BOUNDARY);
    cd[24u*8192u+base-0x4000]^=1;
    CHECK(theron_v1_cold_startup_colors_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_INVALID);
    ok=true;
done:
    if (f) fclose(f);
    free(track); free(main); free(cd); return ok;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        if (!run(paths[i],ids[i],i<2)) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: authentic startup color upload");
    return 0;
}
