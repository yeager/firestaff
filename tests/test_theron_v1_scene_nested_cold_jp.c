#include "theron_v1_boot_scene_initializing_jp.h"
#include "theron_v1_boot_scene_c807_jp.h"
#include "theron_v1_boot_scene_cold_shadows_jp.h"
#include "theron_v1_scene_cold_schedule_jp.h"
#include "theron_v1_scene_draw_gate_source.h"
#include "theron_v1_scene_render_slot_scan.h"
#include "theron_v1_scene_live_stages.h"
#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_startup_display.h"
#include "theron_v1_startup_bat_wait.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Theron_V1_VdcDevice vdc,reference_vdc;
static void initialize_display(const Theron_V1_BootProfile *profile)
{
    /* Exercise the source display initialization and its two DMA waits
     * before publishing the scene. The BIOS shadows are explicit inputs. */
    Theron_V1_StartupDisplay display = {0};
    Theron_V1_DisplayGeometryShadows geometry = {0};
    Theron_V1_ColdDisplayShadows cold = {.cr_low = 8};
    uint8_t control = 0;
    assert(theron_v1_startup_display_begin(&display, &profile->scene_assets,
        &geometry, &cold, &vdc, &control));
    assert(theron_v1_startup_display_vblank(&display, &cold, &vdc));
    assert(theron_v1_startup_display_vblank(&display, &cold, &vdc));
    assert(theron_v1_startup_display_bat_call(&display, &profile->scene_assets, &vdc));
    TheronV1SceneClock display_clock = {0};
    Theron_V1_CddaSequence display_sequence = {0};
    TheronV1StartupBatWait wait = {0};
    bool irq_enabled = false;
    for (unsigned pass = 0; pass < 2; ++pass) {
        assert(theron_v1_startup_bat_wait_enter(&wait, &display,
            &profile->scene_vblank_wait_source, &irq_enabled) == THERON_VBLANK_WAIT_SAMPLE);
        assert(irq_enabled);
        assert(theron_v1_scene_vblank_wait_sample(&profile->scene_vblank_wait_source,
            &wait.wait, &display_clock) == THERON_VBLANK_WAIT_PENDING);
        assert(theron_v1_startup_bat_wait_poll(&wait, &display,
            &profile->scene_vblank_wait_source, &display_clock, &irq_enabled,
            &profile->scene_assets, &vdc) == THERON_VBLANK_WAIT_PENDING);
        if (pass) {
            while (vdc.dma.running)
                assert(theron_v1_vdc_device_dma_cycle(&vdc) != THERON_V1_DMA_INVALID);
        }
        assert(theron_v1_scene_clock_irq_begin(&display_clock, &display_sequence, 0));
        (void)theron_v1_scene_clock_irq_route(&display_clock, 0);
        assert(theron_v1_scene_clock_irq_finish(&display_clock));
        assert(theron_v1_startup_bat_wait_poll(&wait, &display,
            &profile->scene_vblank_wait_source, &display_clock, &irq_enabled,
            &profile->scene_assets, &vdc) == THERON_VBLANK_WAIT_DONE);
        assert(!irq_enabled);
    }
    assert(theron_v1_startup_bat_wait_enter(&wait, &display,
        &profile->scene_vblank_wait_source, &irq_enabled) == THERON_VBLANK_WAIT_INVALID);
    assert(display.phase == THERON_STARTUP_DISPLAY_READY);
}

typedef struct {
    const Theron_V1_BootProfile *profile;
    const Theron_V1_World *world;
    const TheronV1SceneRenderSlotScanSource *scan;
    TheronV1BootSceneRuntime *runtime;
    TheronV1SceneClock *clock;
    TheronV1SceneRecordPayload *receipt;
    unsigned outer,inner,writes;
    uint64_t hash;
    const TheronV1SceneColdShadowsSource *shadow_source;
    TheronV1SceneColdShadows shadows;
    uint8_t flags[6],mode;
} Context;
static void tick(TheronV1SceneClock *clock)
{
    Theron_V1_CddaSequence sequence={0};
    assert(theron_v1_scene_clock_irq_begin(clock,&sequence,0));
    assert(theron_v1_scene_clock_irq_route(clock,1)==THERON_V1_CDDA_IRQ_BUSY);
    assert(theron_v1_scene_clock_irq_finish(clock));
}
static void observe(void *opaque,uint16_t address,uint16_t word)
{
    Context *c=opaque;
    c->hash=(c->hash ^ (((uint32_t)address<<16)|word))*UINT64_C(1099511628211);
    ++c->writes;
}
static bool allocator(void *opaque,TheronV1SceneColdScheduleJP *s)
{
    Context *c=opaque;
    ++c->inner;
    assert(theron_v1_scene_cold_schedule_in_4200_jp(s) && c->mode==1);
    const uint8_t overrides[7]={0};
    assert(theron_v1_boot_scene_initializing_jp(c->profile,c->world,c->runtime,
        &s->startup,c->clock,overrides,false,c->receipt));
    TheronV1SceneStageOwnerJP *owner=&c->runtime->owner.jp;
    assert(owner->busy==1 && owner->active_count==1 && owner->slots[0].flags==4);
    assert(theron_v1_scene_cold_shadows_stage_jp(c->shadow_source,&c->shadows,0));
    assert(c->clock->rng.state_28b9==0x1a && c->clock->rng.state_28ba==0x62);
    /* The source has not yet reached the $CD8C busy clear. */
    assert(!theron_v1_boot_scene_draw_c807_jp(c->profile,c->world,c->runtime,
        &vdc,c->mode,0,&c->shadows.previous_stage,c->flags,0,c->shadows.rows));
    assert(c->shadows.previous_stage==0xff && !c->writes);
    TheronV1SceneDrawGate gate={.mode=c->mode,.count_00da=owner->active_count,
        .busy=owner->busy,.x_0040=(uint8_t)c->runtime->x,
        .y_0041=(uint8_t)c->runtime->y,.direction_003f=(uint8_t)c->runtime->direction};
    TheronV1SceneDrawGateCall call;
    assert(theron_v1_scene_draw_gate_source(&gate,false,&call));
    assert(call.route==THERON_SCENE_DRAW_GATE_CALL_50AF && gate.selector_00bb==0xa0 &&
           gate.index_00ba==0 && !gate.busy);
    owner->busy=gate.busy; /* $CD8C clears $2DF9 before $50AF. */
    TheronV1SceneRenderSlotScanStart scan;
    assert(theron_v1_scene_render_slot_scan_begin_jp(c->scan,c->mode,
        owner->active_count,gate.x_0040,gate.y_0041,gate.direction_003f,&scan));
    assert(!scan.busy && !scan.direction && !scan.cursor);
    /* The authenticated cold trace supplies the scan's $CE07 continuation.
     * The map scan itself is outside this test's bounded composition. */
    tick(c->clock); tick(c->clock);
    assert(c->clock->timer_28b7==9 && c->mode==1);
    /* Compare the adapter's ordered writes and final device with the
     * independent direct source-ordered draw at the same live boundary. */
    reference_vdc=vdc;
    Context reference={0};
    uint8_t ref_previous=c->shadows.previous_stage,ref_flags[6];
    memcpy(ref_flags,c->flags,sizeof ref_flags);
    theron_v1_vdc_device_set_vwr_observer(&reference_vdc,observe,&reference);
    assert(theron_v1_scene_initial_draw_with_ram_jp(&reference_vdc,
        &c->profile->scene_assets,&c->profile->compact_font,
        &c->profile->scene_stage_text_source,&c->runtime->text_ram_jp,
        owner->slots,owner->active_count,&ref_previous,0,ref_flags,0,c->shadows.rows));
    assert(theron_v1_boot_scene_cold_draw_jp(c->shadow_source,c->profile,c->world,
        c->runtime,&vdc,&c->shadows,c->flags,c->mode,0));
    assert(c->shadows.previous_stage==0 && c->writes==3392 && owner->slots[0].flags==4);
    assert(c->writes==reference.writes && c->hash==reference.hash &&
        c->shadows.previous_stage==ref_previous && !memcmp(c->flags,ref_flags,sizeof ref_flags));
    assert(!memcmp(vdc.vram,reference_vdc.vram,sizeof vdc.vram) &&
        !memcmp(&vdc.ports,&reference_vdc.ports,sizeof vdc.ports));
    tick(c->clock);
    assert(theron_v1_scene_stage_mark_ce55(owner->slots,0));
    assert(owner->slots[0].flags==0x5f && c->mode==1);
    return true;
}
static bool startup(void *opaque,TheronV1SceneColdScheduleJP *s)
{
    Context *c=opaque;
    ++c->outer;
    return theron_v1_scene_cold_schedule_allocator_jp(s,allocator,c);
}
int main(int argc,char **argv)
{
    if (argc!=3) return 77;
    bool iso=!strcmp(argv[1],"iso");
    if (!iso && strcmp(argv[1],"bin")) return 77;
    const char *md5=iso?THERON_TRACK02_MD5_JP_ISO:THERON_TRACK02_MD5_JP_BIN;
    FILE *f=fopen(argv[2],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneRenderSlotScanSource scan;
    TheronV1SceneColdShadowsSource shadow_source;
    assert(theron_v1_scene_cold_shadows_read_jp(raw,(size_t)len,md5,&shadow_source));
    assert(theron_v1_scene_render_slot_scan_read_jp(raw,(size_t)len,md5,&scan));
    Theron_V1_BootStartupLaunch launch;
    assert(theron_v1_boot_startup_launch_alloc(".",argv[2],md5,NULL,&launch));
    Theron_V1_BootProfile *profile=launch.profile;
    Theron_V1_World *world=launch.world;
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,raw,
        (size_t)len,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    free(raw);
    theron_v1_vdc_device_init(&vdc);
    initialize_display(profile);
    TheronV1SceneClock clock={0};
    assert(theron_v1_scene_clock_seed_first(&clock));
    assert(theron_v1_scene_clock_seed_second(&clock));
    for (unsigned i=0;i<7;++i) tick(&clock);
    TheronV1SceneColdScheduleJP schedule={0};
    TheronV1SceneStartupWaitRam ram={0};
    TheronV1BootSceneRuntime runtime={0};
    TheronV1SceneRecordPayload receipt;
    Context c={.profile=profile,.world=world,.scan=&scan,.runtime=&runtime,
        .clock=&clock,.receipt=&receipt,.shadow_source=&shadow_source};
    assert(theron_v1_scene_cold_shadows_start_jp(&shadow_source,&c.shadows));
    memcpy(c.flags,profile->scene_assets.neighbors.initial_flags,sizeof c.flags);
    bool irq=false;
    theron_v1_vdc_device_set_vwr_observer(&vdc,observe,&c);
    assert(theron_v1_scene_cold_schedule_start_jp(&profile->scene_startup_source,
        &profile->scene_vblank_wait_source,&schedule,&clock,&ram,&c.mode,&irq,
        startup,&c)==THERON_STARTUP_WAIT_SAMPLE);
    assert(c.outer==1 && c.inner==1 && c.mode==0 && c.shadows.previous_stage==0 && c.writes);
    assert(clock.timer_28b7==10 && clock.phase==THERON_SCENE_CLOCK_SEEDED);
    assert(theron_v1_scene_startup_wait_sample(&profile->scene_vblank_wait_source,
        &schedule.startup,&clock)==THERON_STARTUP_WAIT_PENDING);
    tick(&clock);
    assert(theron_v1_scene_startup_wait_poll(&profile->scene_vblank_wait_source,
        &schedule.startup,&clock,&irq)==THERON_STARTUP_WAIT_CLEAR);
    assert(theron_v1_scene_startup_wait_clear(&schedule.startup,&clock)==THERON_STARTUP_CONTINUE);
    assert(!clock.timer_28b7 && !irq);
    theron_v1_boot_startup_launch_cleanup(&launch);
    printf("PASS: %s cold nested scene, %u VWR commits\n",argv[1],c.writes);
    return 0;
}
