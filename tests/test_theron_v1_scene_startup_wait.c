#include "theron_v1_scene_startup_wait.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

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
    TheronV1SceneClock clock={0};
    TheronV1SceneStartupWait wait={0};
    TheronV1SceneStartupWaitRam ram={.zp_db=1,.ram_2e09=2,.saved_42b4=0xa5,
        .ram_2ffc=0x55,.ram_2e0a=3,.saved_42b7=0xb6,.ram_2ffd=0x66};
    bool irq_enabled=false;
    assert(theron_v1_scene_clock_seed_first(&clock));
    assert(theron_v1_scene_clock_seed_second(&clock));
    TheronV1SceneVblankWaitSource other={true,!jp};
    assert(theron_v1_scene_startup_wait_begin(&source,&other,&wait,&clock,&ram)==THERON_STARTUP_WAIT_INVALID);
    assert(ram.zp_db==1 && ram.ram_2e09==2 && ram.ram_2e0a==3);
    assert(theron_v1_scene_startup_wait_begin(&source,&timer,&wait,&clock,&ram)==THERON_STARTUP_CALL_4190);
    assert(!ram.zp_db && (jp ? !ram.ram_2e09 && ram.ram_2e0a==3 :
        ram.ram_2e09==2 && !ram.ram_2e0a));
    assert(theron_v1_scene_startup_wait_after_4190(&other,&wait,&ram,&irq_enabled)==THERON_STARTUP_WAIT_INVALID);
    assert(theron_v1_scene_startup_wait_after_4190(&timer,&wait,&ram,&irq_enabled)==THERON_STARTUP_WAIT_SAMPLE);
    assert(irq_enabled && (jp ? ram.ram_2ffc==0xa5 && ram.ram_2ffd==0x66 :
        ram.ram_2ffc==0x55 && ram.ram_2ffd==0xb6));
    assert(theron_v1_scene_startup_wait_sample(&other,&wait,&clock)==THERON_STARTUP_WAIT_INVALID);
    assert(theron_v1_scene_startup_wait_sample(&timer,&wait,&clock)==THERON_STARTUP_WAIT_PENDING);
    assert(theron_v1_scene_startup_wait_poll(&timer,&wait,&clock,&irq_enabled)==THERON_STARTUP_WAIT_PENDING);
    Theron_V1_CddaSequence sequence={0};
    assert(theron_v1_scene_clock_irq_begin(&clock,&sequence,0));
    assert(theron_v1_scene_clock_irq_route(&clock,1)==THERON_V1_CDDA_IRQ_BUSY);
    assert(theron_v1_scene_startup_wait_poll(&timer,&wait,&clock,&irq_enabled)==THERON_STARTUP_WAIT_INVALID);
    assert(theron_v1_scene_clock_irq_finish(&clock));
    assert(theron_v1_scene_startup_wait_poll(&timer,&wait,&clock,&irq_enabled)==THERON_STARTUP_WAIT_CLEAR);
    assert(!irq_enabled && clock.timer_28b7==1);
    assert(theron_v1_scene_startup_wait_clear(&wait,&clock)==THERON_STARTUP_CONTINUE);
    assert(clock.timer_28b7==0 && clock.phase==THERON_SCENE_CLOCK_RUNNING);
    assert(theron_v1_scene_startup_wait_clear(&wait,&clock)==THERON_STARTUP_WAIT_INVALID);
    /* The alternate source branch delegates $45DD and never waits. */
    clock=(TheronV1SceneClock){0}; wait=(TheronV1SceneStartupWait){0};
    ram=(TheronV1SceneStartupWaitRam){.zp_db=1,.ram_2e09=2,.saved_42b4=0xa5,
        .ram_2ffc=0x55,.override_first=0x80,.ram_2e0a=3,.saved_42b7=0xb6,.ram_2ffd=0x66};
    assert(theron_v1_scene_clock_seed_first(&clock));
    assert(theron_v1_scene_clock_seed_second(&clock));
    assert(theron_v1_scene_startup_wait_begin(&source,&timer,&wait,&clock,&ram)==THERON_STARTUP_CALL_4190);
    assert(theron_v1_scene_startup_wait_after_4190(&timer,&wait,&ram,&irq_enabled)==THERON_STARTUP_CALL_45DD_EXIT);
    assert(ram.ram_2ffc==0x55 && ram.ram_2ffd==0x66 && !irq_enabled &&
        clock.phase==THERON_SCENE_CLOCK_SEEDED);
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    puts("PASS: authenticated cold startup wait sequencing");
    return 0;
}
