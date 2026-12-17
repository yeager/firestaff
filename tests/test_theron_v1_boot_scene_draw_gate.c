#include "theron_v1_boot_scene_draw_gate.h"
#include "theron_v1_boot_scene_initializing_jp.h"
#include "theron_v1_boot_scene_initializing_us.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    Theron_V1_BootStartupLaunch launch;
    TheronV1BootSceneRuntime runtime;
    TheronV1SceneClock clock;
    TheronV1SceneRecordPayload receipt;
    uint8_t mode;
    unsigned calls;
} Test;

static void check_gate(Test *t, const TheronV1BootSceneDrawDispatch *d)
{
    assert(d->gate.mode==1 && d->gate.count_00da==1);
    assert(d->gate.selector_00bb==0xa0 && d->gate.index_00ba==0 && !d->gate.busy);
    assert(d->call.route==THERON_SCENE_DRAW_GATE_CALL_50AF);
    assert(d->call.x==t->runtime.x && d->call.y==t->runtime.y &&
        d->call.a==t->runtime.direction && d->call.y_valid);
    assert(t->mode==1 && t->clock.phase==THERON_SCENE_CLOCK_SEEDED);
}

static bool allocate_jp(void *p,TheronV1SceneColdScheduleJP *s)
{
    Test *t=p;
    ++t->calls;
    const uint8_t overrides[7]={0};
    assert(theron_v1_boot_scene_initializing_jp(t->launch.profile,t->launch.world,
        &t->runtime,&s->startup,&t->clock,overrides,false,&t->receipt));
    TheronV1BootSceneDrawDispatch d={0}, before=d;
    assert(!theron_v1_boot_scene_draw_gate_jp(t->launch.profile,t->launch.world,
        &t->runtime,s,&t->clock,true,&d));
    assert(!memcmp(&d,&before,sizeof d) && t->runtime.owner.jp.busy==1);
    ++t->launch.world->party.leader_x;
    assert(!theron_v1_boot_scene_draw_gate_jp(t->launch.profile,t->launch.world,
        &t->runtime,s,&t->clock,false,&d));
    --t->launch.world->party.leader_x;
    assert(theron_v1_boot_scene_draw_gate_jp(t->launch.profile,t->launch.world,
        &t->runtime,s,&t->clock,false,&d));
    check_gate(t,&d);
    assert(!t->runtime.owner.jp.busy);
    assert(!theron_v1_boot_scene_draw_gate_jp(t->launch.profile,t->launch.world,
        &t->runtime,s,&t->clock,false,&d));
    return true;
}
static bool start_jp(void *p,TheronV1SceneColdScheduleJP *s)
{
    return theron_v1_scene_cold_schedule_allocator_jp(s,allocate_jp,p);
}
static bool allocate_us(void *p,TheronV1SceneColdScheduleUS *s)
{
    Test *t=p;
    ++t->calls;
    const uint8_t overrides[7]={0};
    assert(theron_v1_boot_scene_initializing_us(t->launch.profile,t->launch.world,
        &t->runtime,&s->startup,&t->clock,overrides,false,&t->receipt));
    TheronV1BootSceneDrawDispatch d={0}, before=d;
    assert(!theron_v1_boot_scene_draw_gate_us(t->launch.profile,t->launch.world,
        &t->runtime,s,&t->clock,true,&d));
    assert(!memcmp(&d,&before,sizeof d) && t->runtime.owner.us.busy==1);
    ++t->launch.world->party.leader_x;
    assert(!theron_v1_boot_scene_draw_gate_us(t->launch.profile,t->launch.world,
        &t->runtime,s,&t->clock,false,&d));
    --t->launch.world->party.leader_x;
    assert(theron_v1_boot_scene_draw_gate_us(t->launch.profile,t->launch.world,
        &t->runtime,s,&t->clock,false,&d));
    check_gate(t,&d);
    assert(!t->runtime.owner.us.busy);
    assert(!theron_v1_boot_scene_draw_gate_us(t->launch.profile,t->launch.world,
        &t->runtime,s,&t->clock,false,&d));
    return true;
}
static bool start_us(void *p,TheronV1SceneColdScheduleUS *s)
{
    return theron_v1_scene_cold_schedule_allocator_us(s,allocate_us,p);
}

static int run(const char *kind,const char *path)
{
    bool jp=!strcmp(kind,"jp-bin") || !strcmp(kind,"jp-iso");
    bool us=!strcmp(kind,"us-bin") || !strcmp(kind,"us-iso");
    if (!jp && !us) return 77;
    bool iso=strstr(kind,"iso")!=NULL;
    const char *md5=jp?(iso?THERON_TRACK02_MD5_JP_ISO:THERON_TRACK02_MD5_JP_BIN):
        (iso?THERON_TRACK02_MD5_US_ISO:THERON_TRACK02_MD5_US_BIN);
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    Test t={0};
    assert(theron_v1_boot_startup_launch_alloc(".",path,md5,NULL,&t.launch));
    theron_v1_world_init(t.launch.world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(t.launch.world,
        raw,(size_t)len,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    free(raw);
    assert(theron_v1_scene_clock_seed_first(&t.clock));
    assert(theron_v1_scene_clock_seed_second(&t.clock));
    TheronV1SceneStartupWaitRam ram={0};
    bool irq=false;
    TheronV1BootSceneDrawDispatch d;
    if (jp) {
        TheronV1SceneColdScheduleJP schedule={0};
        assert(!theron_v1_boot_scene_draw_gate_jp(t.launch.profile,t.launch.world,
            &t.runtime,&schedule,&t.clock,false,&d));
        assert(theron_v1_scene_cold_schedule_start_jp(
            &t.launch.profile->scene_startup_source,&t.launch.profile->scene_vblank_wait_source,
            &schedule,&t.clock,&ram,&t.mode,&irq,start_jp,&t)==THERON_STARTUP_WAIT_SAMPLE);
        assert(!theron_v1_boot_scene_draw_gate_jp(t.launch.profile,t.launch.world,
            &t.runtime,&schedule,&t.clock,false,&d));
    } else {
        TheronV1SceneColdScheduleUS schedule={0};
        assert(!theron_v1_boot_scene_draw_gate_us(t.launch.profile,t.launch.world,
            &t.runtime,&schedule,&t.clock,false,&d));
        assert(theron_v1_scene_cold_schedule_start_us(
            &t.launch.profile->scene_startup_source,&t.launch.profile->scene_vblank_wait_source,
            &schedule,&t.clock,&ram,&t.mode,&irq,start_us,&t)==THERON_STARTUP_WAIT_SAMPLE);
        assert(!theron_v1_boot_scene_draw_gate_us(t.launch.profile,t.launch.world,
            &t.runtime,&schedule,&t.clock,false,&d));
    }
    assert(t.calls==1 && t.mode==0 && irq);
    theron_v1_boot_startup_launch_cleanup(&t.launch);
    puts("PASS: cold scene draw gate bound to nested boot state");
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *kinds[]={"jp-bin","jp-iso","us-bin","us-iso"};
    unsigned count=0;
    for (unsigned i=0;i<4u;++i) {
        if (!paths[i]) continue;
        if (run(kinds[i],paths[i])) return 1;
        ++count;
    }
    return count ? 0 : 77;
}
