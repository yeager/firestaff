#include "theron_v1_boot_scene_initializing_us.h"
#include "theron_v1_scene_stage_words.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool accept;
static unsigned calls;
bool theron_v1_boot_scene_begin_cold_at_gate(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,TheronV1BootSceneRuntime *runtime,
    const TheronV1BootSceneGate *gate,TheronV1SceneRecordPayload *receipt)
{
    assert(profile && world && runtime && gate && receipt);
    ++calls;
    runtime->region=2;
    runtime->owner.us.random_seed=gate->gate_seed;
    uint16_t words[2];
    assert(theron_v1_scene_stage_words(&runtime->owner.us.random_seed,false,words));
    memset(receipt,0x35,sizeof *receipt);
    return accept;
}
int main(int argc,char **argv)
{
    if (argc!=5) return 77;
    for (unsigned i=1;i<5;i+=2) {
        FILE *f=fopen(argv[i],"rb"); assert(f && !fseek(f,0,SEEK_END));
        long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
        uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
        fclose(f);
        Theron_V1_BootProfile *p=calloc(1,sizeof *p);
        Theron_V1_World *world=calloc(1,sizeof *world);
        TheronV1BootSceneRuntime *runtime=calloc(1,sizeof *runtime);
        TheronV1BootSceneRuntime *zero=calloc(1,sizeof *zero);
        assert(p && world && runtime && zero);
        TheronV1SceneVblankWaitSource timer={0};
        assert(theron_v1_scene_startup_source_read(raw,(size_t)len,argv[i+1],&p->scene_startup_source));
        assert(theron_v1_scene_vblank_wait_source_read(raw,(size_t)len,argv[i+1],&timer));
        free(raw);
        p->assets_verified=true;
        strcpy(p->graphics_md5,argv[i+1]);
        p->scene_cold_pose_source.ready=true;
        p->scene_cold_pose_source.jp=false;
        TheronV1SceneClock clock={0};
        assert(theron_v1_scene_clock_seed_first(&clock));
        assert(theron_v1_scene_clock_seed_second(&clock));
        Theron_V1_CddaSequence sequence={0};
        for (unsigned tick=0;tick<7;++tick) {
            assert(theron_v1_scene_clock_irq_begin(&clock,&sequence,0));
            assert(theron_v1_scene_clock_irq_route(&clock,1)==THERON_V1_CDDA_IRQ_BUSY);
            assert(theron_v1_scene_clock_irq_finish(&clock));
        }
        assert(clock.rng.state_28b9==0x42 && clock.rng.state_28ba==0x29);
        TheronV1SceneStartupWait startup={0};
        TheronV1SceneStartupWaitRam ram={0};
        TheronV1SceneRecordPayload receipt,original;
        memset(&receipt,0xa5,sizeof receipt); original=receipt;
        const uint8_t override[7]={0};
        assert(!theron_v1_boot_scene_initializing_us(p,world,runtime,&startup,&clock,override,false,&receipt));
        assert(theron_v1_scene_startup_wait_begin(&p->scene_startup_source,&timer,&startup,&clock,&ram)==THERON_STARTUP_CALL_4190);
        TheronV1SceneClock before=clock;
        startup.region=1u;
        assert(!theron_v1_boot_scene_initializing_us(p,world,runtime,&startup,&clock,override,false,&receipt));
        startup.region=2u;
        p->scene_cold_pose_source.jp=true;
        assert(!theron_v1_boot_scene_initializing_us(p,world,runtime,&startup,&clock,override,false,&receipt));
        p->scene_cold_pose_source.jp=false;
        accept=false;
        assert(!theron_v1_boot_scene_initializing_us(p,world,runtime,&startup,&clock,override,false,&receipt));
        assert(!memcmp(&clock,&before,sizeof clock) && !memcmp(runtime,zero,sizeof *runtime) && !memcmp(&receipt,&original,sizeof receipt));
        accept=true;
        assert(theron_v1_boot_scene_initializing_us(p,world,runtime,&startup,&clock,override,false,&receipt));
        assert(clock.phase==THERON_SCENE_CLOCK_SEEDED && clock.timer_28b7==7);
        assert((uint16_t)(clock.rng.state_28b9 | (uint16_t)clock.rng.state_28ba<<8)==runtime->owner.us.random_seed);
        assert(clock.rng.state_28bb==before.rng.state_28bb);
        assert(clock.rng.state_28b9==0x1a && clock.rng.state_28ba==0x62);
        assert(!theron_v1_boot_scene_initializing_us(p,world,runtime,&startup,&clock,override,false,&receipt));
        free(zero); free(runtime); free(world); free(p);
    }
    assert(calls==4);
    puts("PASS: cold initializer gate owns live RNG before timer clear");
    return 0;
}
