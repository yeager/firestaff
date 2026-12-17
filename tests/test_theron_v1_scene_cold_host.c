#include "theron_v1_scene_cold_host.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The external service is not executed here. Supply only the two observed
 * cold results, then perform the actual mapped RTS stack pulls. */
static bool captured_return(TheronV1SceneColdHost *h, uint8_t a)
{
    TheronV1ColdCpu c=h->cpu;
    uint8_t lo,hi;
    if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
        return false;
    c.sp=(uint8_t)(c.sp+2u);
    c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
    c.a=a;
    return theron_v1_scene_cold_host_resume(h,&c);
}

typedef struct { unsigned calls, last, total; } ClockProbe;
static void advance(void *context,unsigned cycles)
{
    ClockProbe *clock=context;
    ++clock->calls;
    clock->last=cycles;
    clock->total+=cycles;
}

static bool check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) { if (f) fclose(f); return false; }
    long length=ftell(f);
    if (length<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return false; }
    uint8_t *track=malloc((size_t)length), *cd=calloc(1,THERON_COLD_BUS_CD_BYTES);
    uint8_t *main=calloc(1,THERON_COLD_BUS_MAIN_BYTES);
    uint8_t backup[THERON_COLD_BUS_BACKUP_BYTES]={0};
    TheronV1SceneColdBootstrap bootstrap;
    TheronV1SceneColdMappedBus bus;
    TheronV1SceneColdHost host;
    TheronV1ColdCpu cpu={0x40fa,0,0x55,0x77,4,0xff};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0x00};
    TheronV1SceneColdBusStorage storage={main,THERON_COLD_BUS_MAIN_BYTES,cd,
        THERON_COLD_BUS_CD_BYTES,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    bool ok=false;
    if (!track || !cd || !main || fread(track,1,(size_t)length,f)!=(size_t)length ||
        !theron_v1_scene_cold_bootstrap_read(track,(size_t)length,md5,&bootstrap)) goto done;
    memcpy(cd+24u*8192u,bootstrap.bytes,sizeof bootstrap.bytes);
    if (!theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false) ||
        !theron_v1_scene_cold_host_bind(&host,&bus,&cpu)) goto done;
    /* A changed live instruction must fail before any architectural effect. */
    cd[24u*8192u+0xfau]^=1u;
    if (theron_v1_scene_cold_host_step(&host)!=THERON_COLD_HOST_INVALID ||
        host.cpu.pc!=0x40fa || host.cpu.sp!=0xff) goto done;
    cd[24u*8192u+0xfau]^=1u;
    unsigned external=0;
    ClockProbe clock={0};
    for (unsigned i=0;i<200u;++i) {
        uint16_t pc=host.cpu.pc;
        unsigned before=clock.calls;
        TheronV1ColdHostResult result=theron_v1_scene_cold_host_step_timed(&host,advance,&clock);
        if (result==THERON_COLD_HOST_STEP || result==THERON_COLD_HOST_EXTERNAL) {
            if (clock.calls!=before+1u || !clock.last ||
                (pc==0x4181u && clock.last!=2465u)) goto done;
        } else if (clock.calls!=before) goto done;
        if (pc==0x4181u && result==THERON_COLD_HOST_STEP) {
            uint8_t y,a,x;
            if (!theron_v1_scene_cold_bus_read(&host.bus,0x21fdu,&y) ||
                !theron_v1_scene_cold_bus_read(&host.bus,0x21fcu,&a) ||
                !theron_v1_scene_cold_bus_read(&host.bus,0x21fbu,&x) ||
                y!=0x77u || a!=6u || x!=0x55u ||
                host.cpu.x!=0x55u || host.cpu.y!=0x77u) goto done;
        }
        if (result==THERON_COLD_HOST_STEP) continue;
        if (result==THERON_COLD_HOST_INVALID) goto done;
        if (result==THERON_COLD_HOST_BOUNDARY) {
            uint8_t v=1;
            if (external!=3u || host.cpu.pc!=0x41ab ||
                !theron_v1_scene_cold_bus_read(&host.bus,jp ? 0x4ec5u : 0x5180u,&v) || v) goto done;
            for (unsigned n=0;n<409u;++n)
                if (!theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)((jp ? 0x4ec5u : 0x5180u)+n),&v) || v)
                    goto done;
            ok=true; break;
        }
        if (result!=THERON_COLD_HOST_EXTERNAL) goto done;
        if (!external && host.external_target==0xe057u) {
            if (!theron_v1_scene_cold_bus_write(&host.bus,0x20f8,0) || !captured_return(&host,1)) goto done;
        } else if (external==1u && host.external_target==0xe04bu) {
            if (!theron_v1_scene_cold_bus_write(&host.bus,0x20fc,0xde) ||
                !theron_v1_scene_cold_bus_write(&host.bus,0x20fd,7) || !captured_return(&host,0)) goto done;
        } else if (external==2u && host.external_target==0xe051u) {
            /* The third service is deliberately left pending. */
            unsigned calls=clock.calls;
            if (host.external_resume!=0x41abu || host.cpu.pc!=0xe051u ||
                theron_v1_scene_cold_host_step_timed(&host,advance,&clock)!=THERON_COLD_HOST_EXTERNAL ||
                clock.calls!=calls) goto done;
            TheronV1ColdCpu wrong=host.cpu;
            if (theron_v1_scene_cold_host_resume(&host,&wrong)) goto done;
            /* Boundary is reached only after an actual external return. */
            if (!captured_return(&host,0)) goto done;
        } else goto done;
        ++external;
    }
done:
    fclose(f); free(track); free(cd); free(main);
    return ok;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4u;++i) if (paths[i]) {
        if (!check(paths[i],ids[i],i<2u)) return 1;
        ++tested;
    }
    if (!tested) return 77;
    puts("PASS: persistent cold startup host on authentic regional media");
    return 0;
}
