#include "theron_v1_scene_cold_schedule_jp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    TheronV1SceneClock *clock;
    uint8_t *mode;
    bool fail,skip,ignore;
    unsigned outer,inner;
} Context;
static void tick(TheronV1SceneClock *clock)
{
    Theron_V1_CddaSequence sequence={0};
    assert(theron_v1_scene_clock_irq_begin(clock,&sequence,0));
    assert(theron_v1_scene_clock_irq_route(clock,1)==THERON_V1_CDDA_IRQ_BUSY);
    assert(theron_v1_scene_clock_irq_finish(clock));
}
static bool inner(void *opaque,TheronV1SceneColdScheduleJP *s)
{
    Context *c=opaque;
    ++c->inner;
    assert(theron_v1_scene_cold_schedule_in_4200_jp(s));
    assert(theron_v1_scene_startup_in_4190(&s->startup) && *c->mode==1);
    assert(!theron_v1_scene_cold_schedule_allocator_jp(s,inner,c));
    tick(c->clock);
    return !c->fail;
}
static bool outer(void *opaque,TheronV1SceneColdScheduleJP *s)
{
    Context *c=opaque;
    ++c->outer;
    assert(theron_v1_scene_startup_in_4190(&s->startup) && !*c->mode);
    assert(!theron_v1_scene_cold_schedule_in_4200_jp(s));
    if (c->skip) return true;
    bool result=theron_v1_scene_cold_schedule_allocator_jp(s,inner,c);
    assert(!*c->mode && !theron_v1_scene_cold_schedule_in_4200_jp(s));
    assert(!theron_v1_scene_cold_schedule_allocator_jp(s,inner,c));
    return c->ignore || result;
}
static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneStartupSource source={0};
    TheronV1SceneVblankWaitSource timer={0};
    assert(theron_v1_scene_startup_source_read(raw,(size_t)len,md5,&source));
    assert(theron_v1_scene_vblank_wait_source_read(raw,(size_t)len,md5,&timer));
    free(raw);
    for (unsigned scenario=0;scenario<4;++scenario) {
        TheronV1SceneClock clock={0};
        TheronV1SceneColdScheduleJP schedule={0};
        TheronV1SceneStartupWaitRam ram={.saved_42b4=0xa5};
        bool irq=false; uint8_t mode=0;
        Context c={.clock=&clock,.mode=&mode,.fail=scenario==1,
            .skip=scenario==2,.ignore=scenario==1};
        assert(theron_v1_scene_clock_seed_first(&clock));
        assert(theron_v1_scene_clock_seed_second(&clock));
        TheronV1SceneStartupWaitResult r=theron_v1_scene_cold_schedule_start_jp(
            &source,&timer,&schedule,&clock,&ram,&mode,&irq,outer,&c);
        if (!jp) {
            assert(r==THERON_STARTUP_WAIT_INVALID && !c.outer && !c.inner);
            continue;
        }
        assert(c.outer==1 && c.inner==(scenario==2?0u:1u) && !mode);
        if (scenario==1 || scenario==2) {
            assert(r==THERON_STARTUP_WAIT_INVALID);
            assert(theron_v1_scene_cold_schedule_start_jp(&source,&timer,&schedule,
                &clock,&ram,&mode,&irq,outer,&c)==THERON_STARTUP_WAIT_INVALID);
            continue;
        }
        assert(r==THERON_STARTUP_WAIT_SAMPLE && irq && ram.ram_2ffc==0xa5);
        assert(clock.timer_28b7==1 && clock.phase==THERON_SCENE_CLOCK_SEEDED);
        assert(theron_v1_scene_startup_wait_sample(&timer,&schedule.startup,&clock)==THERON_STARTUP_WAIT_PENDING);
        tick(&clock);
        assert(theron_v1_scene_startup_wait_poll(&timer,&schedule.startup,&clock,&irq)==THERON_STARTUP_WAIT_CLEAR);
        assert(theron_v1_scene_startup_wait_clear(&schedule.startup,&clock)==THERON_STARTUP_CONTINUE);
        assert(!clock.timer_28b7 && !irq);
    }
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    puts("PASS: cold source callback scheduling");
    return 0;
}
