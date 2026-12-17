#include "theron_v1_cold_startup_call.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct { unsigned reads,writes,speeds; } Probe;
static bool read_io(void *ctx,uint32_t a,uint8_t *v)
{
    Probe *p=ctx;
    if (a==0x1ff803u) { *v=0; return true; }
    static const uint8_t statuses[]={0x20,0,0,0x20};
    if (a!=0x1fe000u || p->reads>=sizeof statuses) return false;
    *v=statuses[p->reads++]; return true;
}
static bool write_io(void *ctx,uint32_t a,uint8_t v)
{
    Probe *p=ctx; (void)a; (void)v; ++p->writes; return true;
}
static bool speed(void *ctx,bool high)
{
    Probe *p=ctx;
    if (high!=(p->speeds==1)) return false;
    ++p->speeds; return true;
}
static bool run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    uint8_t *track=NULL,*ram=NULL,*cd=NULL,backup[2048]={0};
    bool ok=false;
    CHECK(f && !fseek(f,0,SEEK_END));
    long len=ftell(f);
    CHECK(len>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)len); ram=calloc(1,8192); cd=calloc(1,262144);
    CHECK(track && ram && cd && fread(track,1,(size_t)len,f)==(size_t)len);
    TheronV1SceneColdBootstrap bootstrap;
    CHECK(theron_v1_scene_cold_bootstrap_read(track,(size_t)len,md5,&bootstrap));
    memcpy(cd+24u*8192u,bootstrap.bytes,sizeof bootstrap.bytes);
    /* Cold formatted test-owned backup directory for the bounded service. */
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    Probe probe={0};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,read_io,write_io,&probe};
    TheronV1SceneColdMappedBus bus;
    TheronV1SceneColdHost host;
    TheronV1ColdCpu cpu={0x40fa,0,0x55,0x77,4,0xfd};
    ram[0x1ff]=0x40; ram[0x1fe]=0x4f;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    CHECK(theron_v1_scene_cold_host_bind(&host,&bus,&cpu));
    unsigned cycles;
    for (unsigned i=0;i<32 && host.cpu.pc!=0x42d1;i++) {
        CHECK(theron_v1_scene_cold_host_cycles(&host,&cycles) && cycles);
        CHECK(theron_v1_scene_cold_host_step(&host)==THERON_COLD_HOST_STEP);
    }
    CHECK(host.cpu.pc==0x42d1 && host.cpu.sp==0xfb);
    TheronV1SceneColdHost call;
    TheronV1ColdCpu wrong=host.cpu; ++wrong.sp;
    CHECK(!theron_v1_cold_startup_call_bind(&call,&host.bus,&wrong));
    CHECK(theron_v1_cold_startup_call_bind(&call,&host.bus,&host.cpu));
    host=call;
    for (unsigned i=0;i<16 && host.cpu.pc!=0xe057;i++) {
        TheronV1ColdHostResult r=theron_v1_scene_cold_host_step(&host);
        CHECK(r==THERON_COLD_HOST_STEP || r==THERON_COLD_HOST_EXTERNAL);
    }
    CHECK(host.waiting && host.external_target==0xe057 && host.external_resume==0x42e3);
    TheronV1ColdService service={0};
    CHECK(theron_v1_cold_service_begin(&service,&host,speed,&probe)==THERON_COLD_SERVICE_HIGH);
    CHECK(theron_v1_cold_service_poll(&service)==THERON_COLD_SERVICE_HIGH);
    CHECK(theron_v1_cold_service_poll(&service)==THERON_COLD_SERVICE_LOW);
    CHECK(theron_v1_cold_service_poll(&service)==THERON_COLD_SERVICE_LOW);
    CHECK(theron_v1_cold_service_poll(&service)==THERON_COLD_SERVICE_RETURNED);
    CHECK(!host.waiting && host.cpu.pc==0x42e3 && host.cpu.a==1 && probe.speeds==2);
    for (unsigned i=0;i<8 && host.cpu.pc!=0x413f;i++)
        CHECK(theron_v1_scene_cold_host_step(&host)==THERON_COLD_HOST_STEP);
    CHECK(host.cpu.pc==0x413f && host.cpu.sp==0xfd && (host.cpu.p&2));
    ok=true;
done:
    if (f) fclose(f);
    free(track); free(ram); free(cd); return ok;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        if (!run(paths[i],ids[i])) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: authentic cold call and BM_FILES service"); return 0;
}
