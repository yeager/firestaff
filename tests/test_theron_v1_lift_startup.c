#include "theron_v1_cold_startup_boot.h"
#include "theron_v1_lift_startup.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    TheronV1SceneColdHost *host;
    unsigned count,cycles;
    uint16_t pc;
} ClockProbe;

static void tick(void *context,unsigned cycles)
{
    ClockProbe *clock=context;
    ++clock->count;
    clock->cycles+=cycles;
    clock->pc=clock->host->cpu.pc;
    /* Exercise caller-owned state changes at an instruction boundary. */
    if (clock->count==3u) clock->host->cpu.p^=1u;
}

static void same_cpu(TheronV1ColdCpu a,TheronV1ColdCpu b)
{
    assert(a.pc==b.pc && a.a==b.a && a.x==b.x && a.y==b.y &&
        a.p==b.p && a.sp==b.sp);
}

static bool check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) { if (f) fclose(f); return false; }
    long length=ftell(f);
    if (length<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return false; }
    uint8_t *track=malloc((size_t)length);
    TheronV1SceneColdBootstrap bootstrap;
    bool ok=track && fread(track,1,(size_t)length,f)==(size_t)length &&
        theron_v1_scene_cold_bootstrap_read(track,(size_t)length,md5,&bootstrap);
    fclose(f);
    free(track);
    if (!ok) return false;

    static uint8_t mainram[2][8192],cd[2][262144],backup[2][2048];
    memset(mainram,0,sizeof mainram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
    memcpy(cd[0]+24u*8192u,bootstrap.bytes,sizeof bootstrap.bytes);
    memcpy(cd[1],cd[0],sizeof cd[0]);
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdHost host[2];
    for (unsigned i=0;i<2;i++) {
        TheronV1SceneColdBusStorage storage={mainram[i],sizeof mainram[i],
            cd[i],sizeof cd[i],backup[i],sizeof backup[i],0,0,0,0,0};
        TheronV1SceneColdMappedBus bus;
        TheronV1ColdCpu cpu={.pc=0x40fa,.a=0x81,.x=0x27,.y=0x13,.p=0x83,.sp=0xff};
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        assert(theron_v1_scene_cold_host_bind(&host[i],&bus,&cpu));
    }
    ClockProbe clock[2]={{.host=&host[0]},{.host=&host[1]}};
    if (!jp) {
        /* Other regional code remains with the existing qualified owner. */
        assert(!theron_v1_lift_startup_matches(&host[1]));
        unsigned cycles=0;
        assert(theron_v1_cold_startup_boot_step(&host[1].bus,&host[1].cpu,&cycles)==THERON_COLD_HOST_STEP);
        assert(cycles==5u && host[1].cpu.pc==0x40fdu);
        return true;
    }
    cd[0][24u*8192u+0xfa]^=1; cd[1][24u*8192u+0xfa]^=1;
    assert(!theron_v1_lift_startup_matches(&host[1]));
    unsigned cycles=0;
    assert(theron_v1_scene_cold_host_step_timed(&host[0],tick,&clock[0])==THERON_COLD_HOST_INVALID);
    assert(theron_v1_cold_startup_boot_step(&host[1].bus,&host[1].cpu,&cycles)==THERON_COLD_HOST_INVALID);
    assert(!clock[0].count && host[1].cpu.pc==0x40fa);
    cd[0][24u*8192u+0xfa]^=1; cd[1][24u*8192u+0xfa]^=1;
    unsigned steps=0;
    while (host[0].cpu.pc!=0x411eu) {
        assert(++steps<=36u && theron_v1_lift_startup_matches(&host[1]));
        assert(theron_v1_scene_cold_host_step_timed(&host[0],tick,&clock[0])==THERON_COLD_HOST_STEP);
        assert(theron_v1_cold_startup_boot_step(&host[1].bus,&host[1].cpu,&cycles)==THERON_COLD_HOST_STEP);
        tick(&clock[1],cycles);
        same_cpu(host[0].cpu,host[1].cpu);
        assert(clock[0].count==clock[1].count && clock[0].cycles==clock[1].cycles &&
            clock[0].pc==clock[1].pc);
        assert(!memcmp(mainram[0],mainram[1],sizeof mainram[0]));
        assert(!memcmp(cd[0],cd[1],sizeof cd[0]));
        assert(!memcmp(backup[0],backup[1],sizeof backup[0]));
        if (steps==3u) {
            cd[0][24u*8192u+0xfa]^=1; cd[1][24u*8192u+0xfa]^=1;
            assert(!theron_v1_lift_startup_matches(&host[1]));
            assert(theron_v1_scene_cold_host_step_timed(&host[0],tick,&clock[0])==THERON_COLD_HOST_INVALID);
            assert(theron_v1_cold_startup_boot_step(&host[1].bus,&host[1].cpu,&cycles)==THERON_COLD_HOST_INVALID);
            assert(clock[0].count==steps && clock[1].count==steps);
            cd[0][24u*8192u+0xfa]^=1; cd[1][24u*8192u+0xfa]^=1;
        }
    }
    assert(host[1].cpu.pc==0x411eu && steps==14u && clock[0].cycles==52u);
    return true;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        if (!check(paths[i],ids[i],i<2)) return 1;
        ++tested;
    }
    if (!tested) return 77;
    puts("PASS qualified startup lift and regional fallback");
    return 0;
}
