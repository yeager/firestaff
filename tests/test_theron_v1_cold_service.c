#include "theron_v1_scene_cold_service.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned reads, writes, speeds;
    uint32_t addresses[16];
    uint8_t values[16];
    bool high[8];
} Probe;
static bool read_io(void *p,uint32_t a,uint8_t *v)
{
    Probe *q=p;
    if (a==0x1ff803u) { *v=0; return true; }
    if (a!=0x1fe000u) return false;
    static const uint8_t statuses[]={0,0x20,0x20,0};
    if (q->reads>=sizeof statuses) return false;
    *v=statuses[q->reads++]; return true;
}
static bool write_io(void *p,uint32_t a,uint8_t v)
{
    Probe *q=p;
    if (q->writes>=16) return false;
    q->addresses[q->writes]=a; q->values[q->writes++]=v; return true;
}
static bool speed(void *p,bool high)
{
    Probe *q=p;
    if (q->speeds>=8) return false;
    q->high[q->speeds++]=high; return true;
}
static bool read_file(const char *path,uint8_t **out,size_t *size)
{
    FILE *f=fopen(path,"rb"); if (!f) return false;
    if (fseek(f,0,SEEK_END)) { fclose(f); return false; }
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return false; }
    uint8_t *p=malloc((size_t)n);
    bool ok=p && fread(p,1,(size_t)n,f)==(size_t)n;
    fclose(f);
    if (!ok) { free(p); return false; }
    *out=p; *size=(size_t)n; return true;
}
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static bool run(const char *path,const char *md5)
{
    uint8_t *track=NULL,*main=NULL,*cd=NULL;
    size_t size=0;
    uint8_t backup[2048]={0};
    /* Test-owned live hardware fixture, never a game save. */
    memcpy(backup,"HUBM",4);
    backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    Probe q={0};
    TheronV1SceneColdBootstrap bootstrap;
    TheronV1SceneColdMappedBus bus;
    TheronV1SceneColdHost host;
    TheronV1ColdCpu cpu={0x40fa,0,0x55,0x77,4,0xff};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdBusStorage storage={NULL,8192,NULL,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,&q};
    bool ok=false;
    CHECK(read_file(path,&track,&size));
    CHECK(theron_v1_scene_cold_bootstrap_read(track,size,md5,&bootstrap));
    main=calloc(1,8192); cd=calloc(1,262144); CHECK(main && cd);
    storage.main_ram=main; storage.cd_ram=cd;
    memcpy(cd+24u*8192u,bootstrap.bytes,sizeof bootstrap.bytes);
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    CHECK(theron_v1_scene_cold_host_bind(&host,&bus,&cpu));
    for (unsigned i=0,services=0;i<200;++i) {
        TheronV1ColdHostResult r=theron_v1_scene_cold_host_step(&host);
        if (r==THERON_COLD_HOST_STEP) continue;
        CHECK(r==THERON_COLD_HOST_EXTERNAL);
        if (services==2) { CHECK(host.external_target==0xe051); ok=true; break; }
        CHECK(host.external_target==(services ? 0xe04b : 0xe057));
        TheronV1ColdService s={0};
        unsigned old_writes=q.writes,old_speeds=q.speeds;
        backup[0]^=1;
        CHECK(theron_v1_cold_service_begin(&s,&host,speed,&q)==THERON_COLD_SERVICE_UNSUPPORTED);
        CHECK(q.writes==old_writes && q.speeds==old_speeds && host.waiting);
        backup[0]^=1;
        q.reads=0;
        CHECK(theron_v1_cold_service_begin(&s,&host,speed,&q)==THERON_COLD_SERVICE_HIGH);
        CHECK(host.cpu.pc==0xfcb8 && (host.cpu.p&4) && !host.bus.backup_enabled);
        CHECK(q.speeds==old_speeds+2 && !q.high[old_speeds] && q.high[old_speeds+1]);
        CHECK(q.writes==old_writes+3);
        CHECK(q.addresses[old_writes]==0x1ff807u && q.values[old_writes]==0x80);
        CHECK(q.addresses[old_writes+1]==0x1fe000u && q.values[old_writes+1]==5);
        CHECK(q.addresses[old_writes+2]==0x1fe002u && q.values[old_writes+2]==8);
        CHECK(theron_v1_cold_service_poll(&s)==THERON_COLD_SERVICE_HIGH);
        CHECK(theron_v1_cold_service_poll(&s)==THERON_COLD_SERVICE_LOW);
        CHECK(theron_v1_cold_service_poll(&s)==THERON_COLD_SERVICE_LOW);
        CHECK(theron_v1_cold_service_poll(&s)==THERON_COLD_SERVICE_RETURNED);
        CHECK(!host.waiting && host.cpu.a==(services ? 0 : 1) &&
            host.cpu.x==255 && !(host.cpu.p&4) && (host.cpu.p&1));
        CHECK(q.addresses[old_writes+3]==0x1fe002u &&
            q.addresses[old_writes+4]==0x1fe000u);
        CHECK(memcmp(host.bus.mpr,mpr,8)==0);
        if (services) CHECK(main[0xfc]==0xde && main[0xfd]==7);
        CHECK(theron_v1_cold_service_poll(&s)==THERON_COLD_SERVICE_ERROR);
        ++services;
    }
done:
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
    puts("PASS: cold empty-HUBM service handoffs on authentic game media");
    return 0;
}
