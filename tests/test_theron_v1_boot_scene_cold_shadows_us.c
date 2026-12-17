#include "theron_v1_boot_scene_cold_shadows_us.h"
#include "theron_v1_startup_display.h"
#include "theron_v1_startup_bat_wait.h"
#include "theron_v1_boot_scene_initializing_us.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_draw_gate_source.h"
#include "theron_v1_startup_runtime_entry.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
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

static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)n); assert(raw && fread(raw,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneColdShadowsSource source={0};
    assert(theron_v1_scene_cold_shadows_read_us(raw,(size_t)n,md5,&source));
    raw[0]^=1; assert(!theron_v1_scene_cold_shadows_read_us(raw,(size_t)n,md5,&source)); raw[0]^=1;
    Theron_V1_BootStartupLaunch launch;
    assert(theron_v1_boot_startup_launch_alloc(".",path,md5,NULL,&launch));
    theron_v1_world_init(launch.world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(launch.world,
        raw,(size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    TheronV1SceneColdBank87 expected_bank;
    assert(theron_v1_scene_cold_bank87_read(raw,(size_t)n,md5,&expected_bank));
    assert(launch.profile->scene_cold_bank87.ready);
    assert(!memcmp(launch.profile->scene_cold_bank87.bytes,expected_bank.bytes,sizeof expected_bank.bytes));
    TheronV1SceneColdBanks84To86 expected_banks;
    assert(theron_v1_scene_cold_banks84_86_read(raw,(size_t)n,md5,&expected_banks));
    assert(launch.profile->scene_cold_banks84_86.ready);
    assert(!memcmp(launch.profile->scene_cold_banks84_86.bytes,expected_banks.bytes,sizeof expected_banks.bytes));
    TheronV1SceneColdBanks80To83 earlier_banks;
    assert(theron_v1_scene_cold_banks80_83_read(raw,(size_t)n,md5,&earlier_banks));
    assert(launch.profile->scene_cold_banks80_83.ready);
    assert(!memcmp(launch.profile->scene_cold_banks80_83.bytes,earlier_banks.bytes,sizeof earlier_banks.bytes));
    TheronV1SceneColdBanks7CTo7F first_banks;
    assert(theron_v1_scene_cold_banks7c_7f_read(raw,(size_t)n,md5,&first_banks));
    assert(launch.profile->scene_cold_banks7c_7f.ready);
    assert(!memcmp(launch.profile->scene_cold_banks7c_7f.bytes,first_banks.bytes,sizeof first_banks.bytes));
    TheronV1SceneColdBanks78To7B preceding_banks;
    assert(theron_v1_scene_cold_banks78_7b_read(raw,(size_t)n,md5,&preceding_banks));
    assert(launch.profile->scene_cold_banks78_7b.ready);
    assert(!memcmp(launch.profile->scene_cold_banks78_7b.bytes,preceding_banks.bytes,sizeof preceding_banks.bytes));
    TheronV1SceneColdBanks74To77 lower_banks;
    assert(theron_v1_scene_cold_banks74_77_read(raw,(size_t)n,md5,&lower_banks));
    assert(launch.profile->scene_cold_banks74_77.ready);
    assert(!memcmp(launch.profile->scene_cold_banks74_77.bytes,lower_banks.bytes,sizeof lower_banks.bytes));
    TheronV1SceneColdBanks70To73 earliest_banks;
    assert(theron_v1_scene_cold_banks70_73_read(raw,(size_t)n,md5,&earliest_banks));
    assert(launch.profile->scene_cold_banks70_73.ready);
    assert(!memcmp(launch.profile->scene_cold_banks70_73.bytes,earliest_banks.bytes,sizeof earliest_banks.bytes));
    TheronV1SceneColdBanks6CTo6F group_6c;
    assert(theron_v1_scene_cold_banks6c_6f_read(raw,(size_t)n,md5,&group_6c));
    assert(launch.profile->scene_cold_banks6c_6f.ready);
    assert(!memcmp(launch.profile->scene_cold_banks6c_6f.bytes,group_6c.bytes,sizeof group_6c.bytes));
    TheronV1SceneColdBanks68To6B group_68;
    assert(theron_v1_scene_cold_banks68_6b_read(raw,(size_t)n,md5,&group_68));
    assert(launch.profile->scene_cold_banks68_6b.ready);
    assert(!memcmp(launch.profile->scene_cold_banks68_6b.bytes,group_68.bytes,sizeof group_68.bytes));
    free(raw);
    Theron_V1_BootStartupRuntimeReceipt receipt;
    assert(theron_v1_boot_startup_launch_detach_runtime(&launch,&receipt));
    TheronV1SceneClock clock={0}; TheronV1SceneStartupWait startup={0};
    TheronV1SceneStartupWaitRam ram={0}; TheronV1BootSceneRuntime runtime={0};
    TheronV1SceneRecordPayload payload; uint8_t overrides[7]={0};
    assert(theron_v1_scene_clock_seed_first(&clock));
    assert(theron_v1_scene_clock_seed_second(&clock));
    assert(theron_v1_scene_startup_wait_begin(&receipt.profile->scene_startup_source,
        &receipt.profile->scene_vblank_wait_source,&startup,&clock,&ram)==THERON_STARTUP_CALL_4190);
    assert(theron_v1_boot_scene_initializing_us(receipt.profile,receipt.world,
        &runtime,&startup,&clock,overrides,false,&payload));
    theron_v1_vdc_device_init(&vdc); theron_v1_vce_palette_init(&vce);
    initialize_display(receipt.profile);
    TheronV1SceneColdShadows shadows; memset(&shadows,0xa5,sizeof shadows);
    assert(theron_v1_scene_cold_shadows_start_us(&source,&shadows));
    assert(shadows.previous_stage==0xff && shadows.rows[0]==0xa5);
    assert(!theron_v1_scene_cold_shadows_stage_us(&source,&shadows,4));
    assert(theron_v1_scene_cold_shadows_stage_us(&source,&shadows,0));
    uint8_t flags[6]; memcpy(flags,receipt.profile->scene_assets.neighbors.initial_flags,sizeof flags);
    assert(!theron_v1_boot_scene_cold_draw_us(&source,receipt.profile,receipt.world,
        &runtime,&vdc,&shadows,flags,0,0));
    TheronV1SceneDrawGate gate={.mode=1,.count_00da=runtime.owner.us.active_count,
        .busy=runtime.owner.us.busy,.x_0040=(uint8_t)runtime.x,
        .y_0041=(uint8_t)runtime.y,.direction_003f=(uint8_t)runtime.direction};
    TheronV1SceneDrawGateCall call;
    assert(theron_v1_scene_draw_gate_source(&gate,false,&call) &&
        call.route==THERON_SCENE_DRAW_GATE_CALL_50AF);
    runtime.owner.us.busy=gate.busy;
    assert(theron_v1_boot_scene_cold_draw_us(&source,receipt.profile,receipt.world,
        &runtime,&vdc,&shadows,flags,1,0));
    assert(shadows.previous_stage==0 && shadows.rows[1]==0xa5);
    assert(!theron_v1_boot_scene_cold_draw_us(&source,receipt.profile,receipt.world,
        &runtime,&vdc,&shadows,flags,1,0));
    theron_v1_boot_runtime_release(&receipt.profile,&receipt.world,&receipt.viewport,&receipt.assets);
}
int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_US_ISO");
    if (!raw || !iso) return 77;
    run(raw,THERON_TRACK02_MD5_US_BIN); run(iso,THERON_TRACK02_MD5_US_ISO);
    puts("PASS: authentic US cold scene draw"); return 0;
}
