#include "theron_v1_boot_scene_present_us.h"
#include "theron_v1_host_scene_scan.h"
#include "theron_v1_display_frame.h"
#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_startup_display.h"
#include "theron_v1_startup_bat_wait.h"
#include "theron_v1_boot_scene_initializing_us.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_draw_gate_source.h"
#include "theron_v1_startup_runtime_entry.h"
#ifdef THERON_TEST_M11_BRIDGE
#include "theron_v1_m11_scene_scan.h"
#endif
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Theron_V1_VdcDevice vdc;
/* Source capture frame 5135 covers the final words written by this bounded
 * cold draw. Track addresses so unrelated VDC state remains outside the check. */
static uint8_t drawn_words[THERON_V1_VDC_VRAM_WORDS];
static void observe_draw(void *context,uint16_t address,uint16_t value)
{
    (void)context; (void)value;
    if (address < THERON_V1_VDC_VRAM_WORDS) drawn_words[address]=1;
}
static void check_cold_draw_words(void)
{
    uint64_t hash=UINT64_C(14695981039346656037);
    size_t count=0;
    for (unsigned address=0;address<THERON_V1_VDC_VRAM_WORDS;++address) {
        if (!drawn_words[address]) continue;
        ++count;
        const uint8_t bytes[]={ (uint8_t)address,(uint8_t)(address>>8),
            vdc.vram[2u*address],vdc.vram[2u*address+1u] };
        for (size_t i=0;i<sizeof bytes;++i)
            hash=(hash^bytes[i])*UINT64_C(1099511628211);
    }
    assert(count==960u && hash==UINT64_C(0x1c63f14c168c2570));
}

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

typedef struct {
    TheronV1VdcDisplayClock *clock;
    Theron_V1_World *world;
    uint16_t *background_y;
    bool move, stop;
    unsigned active;
} ColdAudit;

static bool cold_audit(void *opaque,TheronV1HostScanEvent event,unsigned line,int flags)
{
    ColdAudit *a=opaque;
    (void)flags;
    if (event==THERON_HOST_SCAN_BEFORE_LINE) {
        unsigned dc=a->clock->scan.display_counter;
        unsigned first=a->clock->scan.display_start_counter;
        if (dc>=first && dc-first<a->clock->scan.display_height) {
            *a->background_y=(uint16_t)((a->clock->device->ports.registers[8]&0x1ffu)+dc-first);
            ++a->active;
        }
    }
    if (event==THERON_HOST_SCAN_BEFORE_LINE_END && line==250u) {
        if (a->move) ++a->world->party.leader_x;
        if (a->stop) return false;
    }
    return true;
}

typedef struct {
    TheronV1VdcDisplayClock *clock;
    TheronV1BootScenePresentationUS *presentation;
    unsigned starts, samples, commits;
} ScanAudit;
static bool audit_scan(void *context,TheronV1HostScanEvent event,
    unsigned line,int scan_event)
{
    ScanAudit *a=context;
    (void)line;
    if (event==THERON_HOST_SCAN_LINE_STARTED &&
        theron_v1_vdc_display_at_start(a->clock)) {
        ++a->starts;
        assert(!a->presentation->drawn);
        assert(a->presentation->viewport->native_vdc_frame_ready);
    }
    if (event==THERON_HOST_SCAN_VBLANK_SAMPLED) {
        assert(scan_event & THERON_V1_SCAN_VBLANK); ++a->samples;
    }
    if (event==THERON_HOST_SCAN_VBLANK_COMMITTED) ++a->commits;
    return true;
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
    TheronV1BootScenePresentationUS present={0};
    memset(drawn_words,0,sizeof drawn_words);
    theron_v1_vdc_device_set_vwr_observer(&vdc,observe_draw,NULL);
    assert(theron_v1_boot_scene_present_draw_us(&present,&receipt,&runtime,
        &source,&vdc,&shadows,flags,1,0));
    assert(shadows.previous_stage==0 && shadows.rows[1]==0xa5 && present.drawn);
    theron_v1_vdc_device_set_vwr_observer(&vdc,NULL,NULL);
    check_cold_draw_words();
    assert(!theron_v1_boot_scene_present_draw_us(&present,&receipt,&runtime,
        &source,&vdc,&shadows,flags,1,0));
    unsigned char *frame=calloc(320*200,1); assert(frame);
    TheronV1VdcDisplayClock scan={0};
    uint8_t control=0;
    TheronV1HostSceneScan scene={.region=THERON_HOST_SCENE_US,
        .presentation.us=&present,.vce=&vce,.vce_control=&control,
        .publish_only=true};
    TheronV1HostScenePublication publication=THERON_HOST_SCENE_NO_PUBLICATION;
    ScanAudit audit={.clock=&scan,.presentation=&present};
    ++receipt.world->party.leader_x;
    assert(!theron_v1_host_scene_scan_frame(&scene,&scan,&vdc,audit_scan,&audit,
        &publication));
    assert(publication==THERON_HOST_SCENE_PUBLICATION_FAILED);
    assert(present.drawn && !receipt.viewport->native_vdc_frame_ready);
    --receipt.world->party.leader_x;
    memset(&scan,0,sizeof scan);
    uint16_t background_y=0;
    uint32_t *staging=calloc(320u*200u,sizeof *staging); assert(staging);
    TheronV1HostScanout scanout={.viewport=receipt.viewport,.vce=&vce,
        .vce_control=&control,.background_y=&background_y,.staging_rgba=staging,
        .stride=320,.capacity=320u*200u,.width=320,.height=200};
    ColdAudit live={.clock=&scan,.world=receipt.world,.background_y=&background_y,.move=true};
    uint8_t *old_fb=receipt.viewport->fb.data;
    assert(!theron_v1_host_cold_scanout_frame(&scene,&scanout,&scan,&vdc,
        cold_audit,&live,&publication));
    assert(publication==THERON_HOST_SCENE_PUBLICATION_FAILED && present.drawn);
    assert(receipt.viewport->fb.data==old_fb && !receipt.viewport->native_vdc_frame_ready);
    --receipt.world->party.leader_x;
    memset(&scan,0,sizeof scan);
    live=(ColdAudit){.clock=&scan,.world=receipt.world,.background_y=&background_y,.stop=true};
    assert(!theron_v1_host_cold_scanout_frame(&scene,&scanout,&scan,&vdc,
        cold_audit,&live,&publication));
    assert(present.drawn && receipt.viewport->fb.data==old_fb);
    memset(&scan,0,sizeof scan);
    live=(ColdAudit){.clock=&scan,.world=receipt.world,.background_y=&background_y};
#ifdef THERON_TEST_M11_BRIDGE
    M11_GameViewState *view=calloc(1,sizeof *view); assert(view);
    view->active=1;
    view->sourceKind=M11_GAME_SOURCE_THERON_TRACK02;
    view->theronState.startup_phase=THERON_STARTUP_PHASE_IN_DUNGEON;
    view->theronState.level_loaded=1;
    view->theronWorld=receipt.world; view->theronViewport=receipt.viewport;
    view->theronBootProfile=receipt.profile; view->theronAssets=receipt.assets;
    view->pauseReasons=1;
    assert(!M11_GameView_TheronPublishColdScanout(view,&scene,&scanout,&scan,
        &vdc,cold_audit,&live,&publication));
    assert(publication==THERON_HOST_SCENE_NO_PUBLICATION && !scan.device);
    view->pauseReasons=0; view->theronViewport=NULL;
    assert(!M11_GameView_TheronPublishColdScanout(view,&scene,&scanout,&scan,
        &vdc,cold_audit,&live,&publication));
    view->theronViewport=receipt.viewport;
    assert(M11_GameView_TheronPublishColdScanout(view,&scene,&scanout,&scan,
        &vdc,cold_audit,&live,&publication));
    free(view);
#else
    assert(theron_v1_host_cold_scanout_frame(&scene,&scanout,&scan,&vdc,
        cold_audit,&live,&publication));
#endif
    assert(publication==THERON_HOST_SCENE_PUBLISHED && !present.drawn && live.active==200);
    free(staging);
    assert(receipt.viewport->native_vdc_frame_ready);
    assert(receipt.viewport->native_cold_pose_bound);
    assert(theron_v1_boot_runtime_render_frame(receipt.world,receipt.viewport,
        receipt.assets,0,0,frame,320,200));
    /* The production renderer must reject a cold snapshot after movement,
     * even if the party later returns before another publication. */
    ++receipt.world->party.leader_x;
    assert(!theron_v1_boot_runtime_render_frame(receipt.world,receipt.viewport,
        receipt.assets,0,0,frame,320,200));
    assert(!receipt.viewport->native_vdc_frame_ready);
    --receipt.world->party.leader_x;
    assert(!theron_v1_boot_runtime_render_frame(receipt.world,receipt.viewport,
        receipt.assets,0,0,frame,320,200));
    /* Restore readiness by publishing the same device as an independent
     * native producer. Its frame is not subject to the cold-pose contract. */
    assert(theron_vp_publish_native_display_start(receipt.viewport,&vdc,&vce));
    assert(!receipt.viewport->native_cold_pose_bound);
    /* The M11 draw path supplies its framebuffer after the scan. */
    assert(theron_v1_boot_runtime_render_frame(receipt.world,receipt.viewport,
        receipt.assets,0,0,frame,320,200));
    /* Compare the published indexed snapshot with the live VDC/VCE source. */
    unsigned width=((vdc.ports.registers[0x0b]&0x7fu)+1u)*8u;
    unsigned height=(vdc.ports.registers[0x0d]&0x1ffu)+1u;
    size_t count=(size_t)width*height;
    uint16_t *source_pixels=malloc(count*sizeof *source_pixels);
    uint8_t *indexed=malloc(count);
    TheronV1HostPalette palette;
    assert(source_pixels && indexed);
    assert(theron_v1_vdc_device_render_frame(&vdc,vdc.ports.registers[7]&0x3ffu,
        vdc.ports.registers[8]&0x1ffu,width,height,source_pixels,width,count));
    assert(theron_v1_vce_compact_frame(&vce,source_pixels,count,indexed,&palette));
    assert(receipt.viewport->fb.w==(int)width && receipt.viewport->fb.h==(int)height);
    for (size_t i=0;i<count;++i) {
        unsigned slot=receipt.viewport->fb.data[i];
        assert(slot<receipt.viewport->host_palette_source_count);
        unsigned color=receipt.viewport->host_palette_source_indices[slot];
        assert(receipt.viewport->palette.entries[color].rgba==
            tqr_bgr333_to_rgba(vce.colors[source_pixels[i]&0x1ffu]));
    }
    free(indexed); free(source_pixels);

    free(frame);
    theron_v1_boot_runtime_release(&receipt.profile,&receipt.world,&receipt.viewport,&receipt.assets);
}
int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_US_ISO");
    if (!raw || !iso) return 77;
    run(raw,THERON_TRACK02_MD5_US_BIN); run(iso,THERON_TRACK02_MD5_US_ISO);
    puts("PASS: authentic US cold scene display-start publication"); return 0;
}
