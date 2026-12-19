#include "theron_v1_syscard_ad_trans.h"
#include "theron_v1_syscard_ad_read.h"
#include "theron_v1_syscard_cdda_play_continue.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_syscard_cdda_pause_continue.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_host_inventory_target.h"
#include "theron_v1_native_game_entry_io.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_native_cd_coordinator.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_game_ram_irq.h"
#include "theron_v1_native_irq_graphics.h"
#include "theron_v1_native_irq_vdc.h"
#include "theron_v1_native_cdda.h"
#include "theron_v1_syscard_cdda_fade.h"
#include "theron_v1_syscard_ad_stop.h"
#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_syscard_cdda_play_handshake.h"
#include "theron_v1_jp_original_disc.h"
#include "theron_v1_track02.h"
#include "theron_v1_native_irq_history.h"
#include <stdlib.h>
#include <string.h>

enum { BOOT_GAME, BOOT_STARTUP, BOOT_COLORS, BOOT_BM, BOOT_BM_WAIT,
       BOOT_CD, BOOT_LOADED, BOOT_LOADED_DRAIN, BOOT_RAM_IRQ };
struct TheronV1NativeBootBridge {
    TheronV1NativePowerOn *power;
    TheronV1NativeCdda cdda;
    TheronV1NativeColdStage2 stage;
    TheronV1ColdMemoryValidity validity;
    TheronV1NativeGameTimed game;
    TheronV1NativeBmCoordinator bm;
    TheronV1NativeCdCoordinator cd;
    TheronV1NativeResetIrqEntry irq,outer_irq;
    TheronV1GameRamIrqSource ram_irq_source;
    TheronV1GameRamIrq ram_irq;
    TheronV1NativeLoadedTia tia;
    TheronV1ColdCpu interrupted,outer_interrupted;
    uint8_t mpr[8],outer_mpr[8],previous,irq2_previous_p;
    uint64_t remaining;
    uint16_t vector;
    TheronV1CpuClockSpeed speed;
    unsigned phase,irq_return_phase,pause_phase;
    bool ram_graphics,ram_done,bm_loaded,irq2_active,irq2_nested;
    TheronV1CddaPlayContinuation play_continuation;
    unsigned seek_transport;
    bool seek_active,ad_active,ad_read_active,irq_active,boundary,failed,poll_due,started,fade_active,play_active,play_handoff,play_done,play_continuing;
    TheronV1NativeTraceEntry *trace;
    unsigned trace_head,trace_count;
    bool trace_enabled;
    TheronV1NativeCdEvent *cd_events;
    unsigned cd_event_count,cd_event_seen;
    bool cd_event_active;

    char track_md5[33];
};

bool theron_v1_native_boot_bridge_set_trace(TheronV1NativeBootBridge *b,bool enabled)
{
    if (!b) return false;
    if (enabled==b->trace_enabled) return true;
    if (enabled && !b->trace) b->trace=calloc(THERON_NATIVE_LOADED_TRACE_MAX,sizeof *b->trace);
    if (enabled && !b->cd_events)
        b->cd_events=calloc(THERON_NATIVE_CD_EVENTS_MAX,sizeof *b->cd_events);
    if (enabled && (!b->trace || !b->cd_events)) return false;
    b->cd_event_count=b->cd_event_seen=0; b->cd_event_active=false;
    b->trace_head=0; b->trace_count=0; b->trace_enabled=enabled;
    return true;
}

size_t theron_v1_native_boot_bridge_trace(const TheronV1NativeBootBridge *b,
    TheronV1NativeTraceEntry *out,size_t capacity)
{
    if (!b || !b->trace_enabled || !out || !capacity) return 0;
    size_t count=b->trace_count<capacity ? b->trace_count : capacity;
    for (size_t i=0;i<count;i++) {
        unsigned index=(b->trace_head+THERON_NATIVE_LOADED_TRACE_MAX-(unsigned)count+(unsigned)i)
            %THERON_NATIVE_LOADED_TRACE_MAX;
        out[i]=b->trace[index];
    }
    return count;
}

size_t theron_v1_native_boot_bridge_cd_events(const TheronV1NativeBootBridge *b,
    TheronV1NativeCdEvent *out,size_t cap)
{
    if (!b || !b->trace_enabled || !out || !cap) return 0;
    size_t n=b->cd_event_count<cap ? b->cd_event_count : cap;
    if (n) memcpy(out,b->cd_events,n*sizeof *out);
    return n;
}
/* Observe only at instruction/debt boundaries. Ignore per-byte REQ/ACK
 * toggles unless the phase, IRQ or a selected instruction also changed. */
static void trace_cd_event(TheronV1NativeBootBridge *b,const TheronV1SceneColdHost *h)
{
    if (!b->trace_enabled || !b->cd_events) return;
    uint16_t pc=h->cpu.pc;
    if (pc==0xf3c8u && !b->irq_active) {
        b->cd_event_count=b->cd_event_seen=0; b->cd_event_active=true;
    }
    if (!b->cd_event_active) return;
    /* VBlank IRQ1 runs every frame. Keep the CD transaction's IRQ2
     * transitions without filling the bounded trace with IRQ1 entries. */
    if (b->irq_active && !b->irq2_active) return;
    const TheronV1CdDrive *cd=b->stage.runtime.cd;
    if (!cd) return;
    static const uint16_t pcs[]={0xf3c8,0xf3cb,0xf3cd,0xf3d0,0xf3d4,
        0xf3d6,0xf3d9,0xf3db,0xf3dd,0xe7c8,0xe7d1,0xe7e8,0xe866,
        0xe9a4,0xe9b8,0xe9bf,0xe9c1,0xe9c4,0xe9a7,0xe9bd,0xe7c2};
    bool first=false;
    for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
        if (pc==pcs[i] && !(b->cd_event_seen&(1u<<i))) {
            b->cd_event_seen|=1u<<i; first=true; break;
        }
    }
    TheronV1NativeCdEvent e={.now=cd->now,.cpu=h->cpu,.next_lba=cd->next_lba,
        .phase=cd->phase,.sector_pos=cd->sector_pos,.sectors_left=cd->sectors_left,
        .flags=cd->irq_flags,.mask=cd->port2,.dma=b->power->adpcm_dma,
        .irq=b->irq_active || b->cd.irq_active || b->bm.irq_active || b->phase==BOOT_RAM_IRQ,
        .nested=b->irq2_nested || b->cd.irq2_nested,.req=cd->req,.ack=cd->ack,
        .write_pending=b->power->adpcm_bus.write_pending};
    if (b->cd_event_count) {
        const TheronV1NativeCdEvent *last=&b->cd_events[b->cd_event_count-1u];
        if (!first && e.phase==last->phase && e.flags==last->flags &&
            e.mask==last->mask && e.dma==last->dma && e.irq==last->irq &&
            e.nested==last->nested) return;
    }
    if (b->cd_event_count==THERON_NATIVE_CD_EVENTS_MAX) {
        b->cd_event_active=false; return;
    }
    b->cd_events[b->cd_event_count++]=e;
    if (pc==0xf3ddu && !b->irq_active) b->cd_event_active=false;
}
static void trace_loaded(TheronV1NativeBootBridge *b,const TheronV1SceneColdHost *h)
{
    if (!b->trace_enabled) return;
    TheronV1NativeTraceEntry *entry=&b->trace[b->trace_head];
    entry->cpu=h->cpu;
    memcpy(entry->mpr,h->bus.mpr,sizeof entry->mpr);
    entry->irq=b->phase==BOOT_RAM_IRQ;
    b->trace_head=(b->trace_head+1u)%THERON_NATIVE_LOADED_TRACE_MAX;
    if (b->trace_count<THERON_NATIVE_LOADED_TRACE_MAX) ++b->trace_count;
}

static bool speed_change(void *ctx,bool high)
{
    TheronV1NativeBootBridge *b=ctx;
    if (!b) return false;
    b->speed=high ? THERON_CPU_CLOCK_HIGH : THERON_CPU_CLOCK_LOW;
    return true;
}
static bool sample_irq(void *ctx,uint8_t p,TheronV1CpuIrqSample *s)
{
    TheronV1NativeBootBridge *b=ctx;
    uint8_t mask,status;
    if (!b || !s || !theron_v1_scene_cold_bus_read(&b->stage.runtime.host.bus,0x1402,&mask) ||
        !theron_v1_scene_cold_bus_read(&b->stage.runtime.host.bus,0x1403,&status)) return false;
    *s=(TheronV1CpuIrqSample){p,(uint8_t)(~mask&7u),(uint8_t)(status&7u)};
    *s=theron_v1_native_cold_runtime_cd_irq_sample(&b->stage.runtime,*s);
    return true;
}
static TheronV1BootBridgeResult boundary(TheronV1NativeBootBridge *b,uint16_t vector)
{ b->boundary=true; b->vector=vector; return THERON_BOOT_BRIDGE_BOUNDARY; }
static TheronV1BootBridgeResult fail(TheronV1NativeBootBridge *b)
{ b->failed=true; return THERON_BOOT_BRIDGE_ERROR; }
static TheronV1BootBridgeResult advance_result(TheronV1NativeBootBridge *b,
    TheronV1ColdStage2TimedResult r)
{
    if (r==THERON_STAGE2_TIMED_FRAME) return THERON_BOOT_BRIDGE_FRAME;
    if (r==THERON_STAGE2_TIMED_READY || r==THERON_STAGE2_TIMED_STEP ||
        r==THERON_STAGE2_TIMED_WAIT) return THERON_BOOT_BRIDGE_STEP;
    return fail(b);
}
static bool resume_game(TheronV1NativeBootBridge *b)
{
    b->previous=b->stage.runtime.host.cpu.p;
    if (!theron_v1_native_game_timed_service_resume(&b->game,b->previous)) return false;
    b->phase=BOOT_GAME;
    return true;
}
/* Borrow the interrupted live CPU until the game RAM IRQ returns. */
static bool begin_ram_irq(TheronV1NativeBootBridge *b,unsigned return_phase)
{
    if (!theron_v1_native_game_ram_irq_begin(&b->ram_irq,&b->ram_irq_source,
            &b->stage.runtime.host)) return false;
    b->irq_return_phase=return_phase;
    b->ram_graphics=false; b->ram_done=false; b->phase=BOOT_RAM_IRQ;
    return true;
}
/* IRQ1 arbitration for source fragments outside the game timed owner. */
static TheronV1BootBridgeResult fragment_irq(TheronV1NativeBootBridge *b,
    TheronV1CpuIrqSample *sample,bool *handled,uint64_t budget)
{
    TheronV1ColdStage2Timed *t=&b->stage.stage2;
    TheronV1SceneColdHost *h=t->host;
    *handled=true;
    if (b->irq_active) {
        bool instruction=!b->irq.remaining_master && !b->irq.completed;
        if (b->irq2_active && instruction) {
            /* Sample after debt drains, using the pre-instruction P.
             * Own one nested IRQ2; further nesting remains a boundary. */
            if (!sample_irq(b,b->irq2_previous_p,sample)) return fail(b);
            uint16_t vec=theron_v1_cpu_irq_vector(*sample);
            if (vec==0xfff6u && !b->irq2_nested) {
                b->outer_irq=b->irq; b->outer_interrupted=b->interrupted;
                memcpy(b->outer_mpr,b->mpr,8);
                b->interrupted=h->cpu; memcpy(b->mpr,h->bus.mpr,8);
                b->irq=(TheronV1NativeResetIrqEntry){0};
                if (!theron_v1_native_irq2_enter_live(&h->bus,&h->cpu,t->audio,
                    b->speed,*sample,&b->irq,budget)) return fail(b);
                b->irq2_nested=true; b->irq2_previous_p=h->cpu.p;
                return t->audio->line->between_frames ? THERON_BOOT_BRIDGE_FRAME :
                    THERON_BOOT_BRIDGE_STEP;
            }
            if (vec) return boundary(b,vec);
        }
        uint8_t previous=h->cpu.p;
        int r=b->irq2_active ?
            theron_v1_native_irq2_step_live(&h->bus,&h->cpu,t->audio,b->speed,&b->irq,budget) :
            theron_v1_native_irq1_step_live(&h->bus,&h->cpu,t->audio,b->speed,&b->irq,budget);
        if (r<0) return fail(b);
        if (b->irq2_active && instruction && r==0) b->irq2_previous_p=previous;
        if (t->audio->line->between_frames) return THERON_BOOT_BRIDGE_FRAME;
        if (r==2 && b->irq2_active) return boundary(b,0xfff6u);
        if (r==1) {
            if (!b->irq.completed) {
                if (h->cpu.pc==0x3b36u && begin_ram_irq(b,b->phase))
                    return THERON_BOOT_BRIDGE_STEP;
                return boundary(b,0);
            }
            TheronV1ColdCpu *a=&b->interrupted,*c=&h->cpu;
            /* Hardware IRQ pushes B clear, so RTI may clear the synthetic B bit. */
            if (a->pc!=c->pc || a->sp!=c->sp || a->a!=c->a || a->x!=c->x ||
                a->y!=c->y || ((a->p^c->p)&~0x10u) || memcmp(b->mpr,h->bus.mpr,8)) return fail(b);
            if (b->irq2_nested) {
                b->irq=b->outer_irq; b->interrupted=b->outer_interrupted;
                memcpy(b->mpr,b->outer_mpr,8);
                b->irq2_nested=false; b->irq2_previous_p=c->p;
            } else {
                b->irq_active=false; b->irq2_active=false;
                b->irq=(TheronV1NativeResetIrqEntry){0};
                b->previous=c->p;
            }
        }
        return THERON_BOOT_BRIDGE_STEP;
    }
    if (!sample_irq(b,b->previous,sample)) return fail(b);
    uint16_t vec=theron_v1_cpu_irq_vector(*sample);
    if (!vec) { *handled=false; return THERON_BOOT_BRIDGE_STEP; }
    if (vec!=0xfff8 && vec!=0xfff6) return boundary(b,vec);
    b->interrupted=h->cpu; memcpy(b->mpr,h->bus.mpr,8);
    b->irq2_active=vec==0xfff6;
    bool entered=b->irq2_active ?
        theron_v1_native_irq2_enter_live(&h->bus,&h->cpu,t->audio,b->speed,*sample,&b->irq,budget) :
        theron_v1_native_irq1_enter_live(&h->bus,&h->cpu,t->audio,b->speed,*sample,&b->irq,budget);
    if (!entered) return fail(b);
    b->irq_active=true;
    if (b->irq2_active) b->irq2_previous_p=h->cpu.p;
    return t->audio->line->between_frames ? THERON_BOOT_BRIDGE_FRAME : THERON_BOOT_BRIDGE_STEP;
}
TheronV1NativeBootBridge *theron_v1_native_boot_bridge_open(
    TheronV1NativePowerOn *power,const Theron_V1_BootProfile *profile,
    const TheronV1NativeGameEntryIo *io,uint16_t phase,uint8_t mask)
{
    if (!power || !profile || !io) return NULL;
    TheronV1NativeBootBridge *b=calloc(1,sizeof *b);
    if (!b) return NULL;
    b->power=power; b->speed=THERON_CPU_CLOCK_HIGH;
    if (!theron_v1_native_game_abi_power_init(power,&b->validity,profile,phase,mask) ||
        !theron_v1_native_game_entry_io_init(&power->bus,io) ||
        !theron_v1_native_power_on_stage2_handoff(power,&b->stage,profile,speed_change,b,b->speed) ||
        !theron_v1_native_game_timed_bind(&b->game,&b->stage.stage2,sample_irq,b,power->cpu.p)) {
        if (power->handed_off) power->io_line=NULL;
        free(b); return NULL;
    }
    b->previous=power->cpu.p;
    memcpy(b->track_md5,profile->graphics_md5,sizeof b->track_md5);
    return b;
}
TheronV1NativeBootBridge *theron_v1_native_boot_bridge_open_power(
    TheronV1NativePowerMachine *machine,const Theron_V1_BootProfile *profile)
{
    if (!machine || !machine->bound || !machine->boundary || machine->vector ||
        !machine->owner || !profile || machine->owner->cpu.pc!=0x4002u)
        return NULL;
    const TheronV1SceneColdBootstrap *receipt=theron_v1_boot_cold_bootstrap(profile);
    if (!receipt || !receipt->ready) return NULL;
    TheronV1NativePowerOn *power=machine->owner;
    /* A profile from another disc must never authorize the live handoff.
     * Verify the loaded bootstrap before transferring any device ownership. */
    const char *id=receipt->track02_md5;
    unsigned region=(!strcmp(id,THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(id,THERON_TRACK02_MD5_JP_ISO)) ? 1u :
        (!strcmp(id,THERON_TRACK02_MD5_US_BIN) ||
         !strcmp(id,THERON_TRACK02_MD5_US_ISO)) ? 2u : 0u;
    if (!region || !power->line.cd ||
        theron_v1_cd_media_region(power->line.cd->media)!=region) return NULL;
    for (unsigned i=0;i<sizeof receipt->bytes;i++) {
        uint8_t byte;
        if (!theron_v1_scene_cold_bus_read(&power->bus,(uint16_t)(0x4000u+i),&byte) ||
            byte!=receipt->bytes[i]) return NULL;
    }
    TheronV1NativeBootBridge *b=calloc(1,sizeof *b);
    if (!b) return NULL;
    b->power=power; b->speed=power->reset.speed;
    if (!theron_v1_native_power_on_stage2_handoff(power,&b->stage,profile,
            speed_change,b,b->speed) ||
        !theron_v1_native_game_timed_bind(&b->game,&b->stage.stage2,
            sample_irq,b,b->stage.runtime.host.cpu.p)) {
        if (power->handed_off) power->io_line=NULL;
        free(b); return NULL;
    }
    b->previous=b->stage.runtime.host.cpu.p;
    memcpy(b->track_md5,receipt->track02_md5,sizeof b->track_md5);
    return b;
}

TheronV1NativeBootBridge *theron_v1_native_boot_bridge_open_live(
    TheronV1NativePowerOn *power,const Theron_V1_BootProfile *profile,
    const TheronV1NativeBootTransport *transport,TheronV1CpuClockSpeed speed)
{
    if (!power || !profile || !transport ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        power->scanout.active || power->reset.busy || power->reset.pending_master ||
        power->audio.busy || power->line.between_frames || power->reset.speed!=speed)
        return NULL;
    TheronV1CpuIrqSample irq;
    if (!theron_v1_native_power_on_irq_sample(power,power->cpu.p,&irq) ||
        theron_v1_cpu_irq_vector(irq)) return NULL;
    TheronV1NativeBootBridge *b=calloc(1,sizeof *b);
    if (!b) return NULL;
    b->power=power; b->speed=speed;
    if (!theron_v1_native_boot_power_handoff(&b->stage,profile,transport,power,
            speed_change,b,speed) ||
        !theron_v1_native_game_timed_bind(&b->game,&b->stage.stage2,
            sample_irq,b,b->stage.runtime.host.cpu.p)) {
        if (power->handed_off) power->io_line=NULL;
        free(b); return NULL;
    }
    const TheronV1SceneColdBootstrap *receipt=theron_v1_boot_cold_bootstrap(profile);
    memcpy(b->track_md5,receipt->track02_md5,sizeof b->track_md5);
    b->previous=b->stage.runtime.host.cpu.p;
    return b;
}
bool theron_v1_native_boot_bridge_enable_game_sources(
    TheronV1NativeBootBridge *b,const uint8_t *track,size_t n,const char *md5)
{
    if (!b || b->started || !track || !md5 || strlen(md5)!=32 ||
        memcmp(b->track_md5,md5,33)) return false;
    TheronV1GameRamIrqSource ram_irq_source={0};
    TheronV1NativeScenePreludeSource prelude={0};
    TheronV1NativeSceneMainSource scene_main={0};
    TheronV1NativeMainInitSource scene_init={0};
    TheronV1NativeSceneA000ReturnSource scene_return={0};
    TheronV1NativeSceneFlagMapSource scene_flag_map={0};
    TheronV1NativeSceneA000Source a000={0};
    TheronV1NativeSceneCameraSource camera={0};
    TheronV1NativeSceneTileGateSource gate={0};
    TheronV1NativeSceneTileLookupSource lookup={0};
    TheronV1NativeSceneFarCallSource far={0};
    TheronV1NativeSceneClipEntrySource clip={0};
    TheronV1NativeSceneClipMapperSource mapper={0};
    TheronV1NativeSceneClipDescriptorSource descriptor={0};
    TheronV1NativeSceneClipBoundsSource bounds={0};
    TheronV1NativeSceneDrawPrefixSource draw={0};
    TheronV1NativeSceneClipFinishSource finish={0};
    TheronV1NativeSceneBitmapSetupSource bitmap={0};
    TheronV1NativeSceneTileEntrySource tile={0};
    TheronV1NativeSceneTilePlanesSource planes={0};
    TheronV1NativeSceneTileAddressSource address={0};
    TheronV1NativeSceneVdcKernelSource kernel={0};
    TheronV1NativeSceneTileCursorSource cursor={0};
    TheronV1NativeSceneRowCallSource row={0};
    TheronV1NativeSceneRowResumeSource row_resume={0};
    TheronV1NativeSceneSubentrySource subentry={0};
    TheronV1NativeSceneSubbodySource subbody={0};
    TheronV1NativeSceneSubwrapSource subwrap={0};
    TheronV1NativeSceneTileHelperSource tile_helper={0};
    TheronV1NativeSceneReferenceSource reference={0};
    TheronV1NativeGameRasterSource raster={0};
    TheronV1NativeGamePaletteSource palette={0};
    TheronV1NativeGameDisplaySource display={0};
    TheronV1NativeGameSpriteSource sprite={0};
    TheronV1NativeGameDisplayTailSource tail={0};
    TheronV1NativeGameIrqReturnSource irq_return={0};
    TheronV1HostPadSource pad={0};
    TheronV1HostIrqTailSource pad_tail={0};
    TheronV1NativeJoypadSource joy={0};
    TheronV1NativeGameDirectionSource direction={0};
    if (!theron_v1_native_game_ram_irq_source(track,n,md5,&ram_irq_source) ||
        !theron_v1_native_scene_prelude_read(track,n,md5,&prelude) ||
        !theron_v1_native_scene_main_read(track,n,md5,&scene_main) ||
        !theron_v1_native_main_init_read(track,n,md5,&scene_init) ||
        !theron_v1_native_scene_a000_read(track,n,md5,&a000) ||
        !theron_v1_native_scene_a000_return_read(track,n,md5,&scene_return) ||
        !theron_v1_native_scene_flag_map_read(track,n,md5,&scene_flag_map) ||
        !theron_v1_native_scene_camera_read(track,n,md5,&camera) ||
        !theron_v1_native_scene_tile_gate_read(track,n,md5,&gate) ||
        !theron_v1_native_scene_tile_lookup_read(track,n,md5,&lookup) ||
        !theron_v1_native_scene_far_call_read(track,n,md5,&far) ||
        !theron_v1_native_scene_clip_entry_read(track,n,md5,&clip) ||
        !theron_v1_native_scene_clip_mapper_read(track,n,md5,&mapper) ||
        !theron_v1_native_scene_clip_descriptor_read(track,n,md5,&descriptor) ||
        !theron_v1_native_scene_clip_bounds_read(track,n,md5,&bounds) ||
        !theron_v1_native_scene_draw_prefix_read(track,n,md5,&draw) ||
        !theron_v1_native_scene_clip_finish_read(track,n,md5,&finish) ||
        !theron_v1_native_scene_bitmap_setup_read(track,n,md5,&bitmap) ||
        !theron_v1_native_scene_tile_entry_read(track,n,md5,&tile) ||
        !theron_v1_native_scene_tile_planes_read(track,n,md5,&planes) ||
        !theron_v1_native_scene_tile_address_read(track,n,md5,&address) ||
        !theron_v1_native_scene_vdc_kernel_read(track,n,md5,&kernel) ||
        !theron_v1_native_scene_tile_cursor_read(track,n,md5,&cursor) ||
        !theron_v1_native_scene_row_call_read(track,n,md5,&row) ||
        !theron_v1_native_scene_row_resume_read(track,n,md5,&row_resume) ||
        !theron_v1_native_scene_subentry_read(track,n,md5,&subentry) ||
        !theron_v1_native_scene_subbody_read(track,n,md5,&subbody) ||
        !theron_v1_native_scene_subwrap_read(track,n,md5,&subwrap) ||
        !theron_v1_native_scene_tile_helper_read(track,n,md5,&tile_helper) ||
        !theron_v1_native_scene_reference_read(track,n,md5,&reference) ||
        !theron_v1_native_game_raster_source(track,n,md5,&raster) ||
        !theron_v1_native_game_palette_source(track,n,md5,&palette) ||
        !theron_v1_native_game_display_source(track,n,md5,&display) ||
        !theron_v1_native_game_sprite_source(track,n,md5,&sprite) ||
        !theron_v1_native_game_display_tail_source(track,n,md5,&tail) ||
        !theron_v1_native_game_irq_return_source(track,n,md5,&irq_return) ||
        !theron_v1_host_pad_source_read(track,n,md5,&pad) ||
        !theron_v1_host_irq_tail_source_read(track,n,md5,&pad_tail) ||
        !theron_v1_native_joypad_source_read(track,n,md5,&joy) ||
        !theron_v1_native_game_direction_source(track,n,md5,&direction)) return false;
    TheronV1NativeGameTimed game=b->game;
    if (!theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude) ||
        !theron_v1_native_game_timed_enable_scene_main(&game,&scene_main) ||
        !theron_v1_native_game_timed_enable_scene_init(&game,&scene_init) ||
        !theron_v1_native_game_timed_enable_scene_chain(&game,&a000,&camera,&gate,&lookup) ||
        !theron_v1_native_game_timed_enable_scene_tail(&game,&scene_return) ||
        !theron_v1_native_game_timed_enable_scene_setup(&game,&scene_flag_map) ||
        !theron_v1_native_game_timed_enable_scene_far(&game,&far,&clip) ||
        !theron_v1_native_game_timed_enable_scene_clip_chain(&game,&mapper,&descriptor,&bounds,&draw,&finish) ||
        !theron_v1_native_game_timed_enable_scene_bitmap_chain(&game,&bitmap,&tile) ||
        !theron_v1_native_game_timed_enable_scene_tile_planes(&game,&planes) ||
        !theron_v1_native_game_timed_enable_scene_tile_render(&game,&address,&kernel,&cursor) ||
        !theron_v1_native_game_timed_enable_scene_row_call(&game,&row) ||
        !theron_v1_native_game_timed_enable_scene_row_resume(&game,&row_resume) ||
        !theron_v1_native_game_timed_enable_scene_far_sequence(&game) ||
        !theron_v1_native_game_timed_enable_scene_subentry(&game,&subentry) ||
        !theron_v1_native_game_timed_enable_scene_subwrap(&game,&subbody,&subwrap) ||
        !theron_v1_native_game_timed_enable_scene_subcalls(&game,&tile_helper) ||
        !theron_v1_native_game_timed_enable_scene_reference(&game,&reference) ||
        !theron_v1_native_game_timed_enable_scene_scan_prefix(&game) ||
        !theron_v1_native_game_timed_enable_colors_wait(&game) ||
        !theron_v1_native_game_timed_enable_raster(&game,&raster) ||
        !theron_v1_native_game_timed_enable_pad(&game,&pad,&pad_tail) ||
        !theron_v1_native_game_timed_enable_joypad(&game,&joy) ||
        !theron_v1_native_game_timed_enable_direction(&game,&direction) ||
        !theron_v1_native_game_timed_enable_palette(&game,&palette) ||
        !theron_v1_native_game_timed_enable_display(&game,&display,&sprite) ||
        !theron_v1_native_game_timed_enable_display_tail(&game,&tail) ||
        !theron_v1_native_game_timed_enable_irq_return(&game,&irq_return)) return false;
    b->game=game;
    b->ram_irq_source=ram_irq_source;
    return true;
}
bool theron_v1_native_boot_bridge_bind_cdda_jp_original(TheronV1NativeBootBridge *b,
    const uint8_t *a,size_t na,const uint8_t *c,size_t nc)
{
    if (!b || b->started || b->failed || b->boundary ||
        (strcmp(b->track_md5,THERON_TRACK02_MD5_JP_BIN) &&
         strcmp(b->track_md5,THERON_TRACK02_MD5_JP_ISO))) return false;
    return theron_v1_native_cdda_bind_jp_original(&b->cdda,b->stage.runtime.cd,
        &b->power->adpcm_bus,a,na,c,nc);
}
bool theron_v1_native_boot_bridge_enable_cdda_jp_zip(TheronV1NativeBootBridge *b,
    const char *path)
{
    return b && !b->started && !b->failed && !b->boundary &&
        theron_v1_native_cdda_enable_jp_zip(&b->cdda,path);
}
bool theron_v1_native_boot_bridge_bind_cdda_cue(TheronV1NativeBootBridge *b,const char *cue)
{
    if (!b || b->started || b->failed || b->boundary || !cue ||
        (strcmp(b->track_md5,THERON_TRACK02_MD5_JP_BIN) &&
         strcmp(b->track_md5,THERON_TRACK02_MD5_JP_ISO))) return false;
    return theron_v1_native_cdda_bind(&b->cdda,b->stage.runtime.cd,
        &b->power->adpcm_bus,cue,THERON_TRACK02_MD5_JP_ISO);
}
bool theron_v1_native_boot_bridge_bind_cdda_clonecd_bytes(TheronV1NativeBootBridge *b,
    const uint8_t *ccd,size_t ccd_size,const uint8_t *img,size_t img_size)
{
    if (!b || b->started || b->failed || b->boundary ||
        (strcmp(b->track_md5,THERON_TRACK02_MD5_US_BIN) &&
         strcmp(b->track_md5,THERON_TRACK02_MD5_US_ISO))) return false;
    return theron_v1_native_cdda_bind_us_clonecd_bytes(&b->cdda,b->stage.runtime.cd,
        &b->power->adpcm_bus,ccd,ccd_size,img,img_size);
}
bool theron_v1_native_boot_bridge_bind_cdda_clonecd(TheronV1NativeBootBridge *b,
    const char *ccd,const char *img)
{
    if (!b || b->started || b->failed || b->boundary || !ccd || !img ||
        (strcmp(b->track_md5,THERON_TRACK02_MD5_US_BIN) &&
         strcmp(b->track_md5,THERON_TRACK02_MD5_US_ISO))) return false;
    return theron_v1_native_cdda_bind_us_clonecd(&b->cdda,b->stage.runtime.cd,
        &b->power->adpcm_bus,ccd,img);
}

/* No IRQ arbitration occurs while a TIA is in flight, including across
 * frame boundaries. Device clocks and scanout continue on every bus cycle. */
static TheronV1BootBridgeResult step_loaded_tia(TheronV1NativeBootBridge *b,
    uint64_t budget)
{
    TheronV1SceneColdHost *h=b->stage.stage2.host;
    TheronV1NativeTiaResult r;
    /* No guest instruction can run between TIA bus phases. Keep the
     * transfer here until it completes or the next host frame is ready. */
    do {
        r=theron_v1_native_loaded_tia_step(
            &b->tia,&h->bus,&h->cpu,b->stage.stage2.audio,budget);
    } while (r==THERON_NATIVE_TIA_STEP);
    if (r==THERON_NATIVE_TIA_FRAME) return THERON_BOOT_BRIDGE_FRAME;
    if (r==THERON_NATIVE_TIA_ERROR) return fail(b);
    if (r==THERON_NATIVE_TIA_DONE) b->previous=h->cpu.p;
    return THERON_BOOT_BRIDGE_STEP;
}

static bool begin_loaded_tia(TheronV1NativeBootBridge *b)
{
    TheronV1SceneColdHost *h=b->stage.stage2.host;
    return theron_v1_native_loaded_tia_begin(&b->tia,&h->bus,&h->cpu,
        b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
}

TheronV1BootBridgeResult theron_v1_native_boot_bridge_step(TheronV1NativeBootBridge *b,uint64_t budget)
{
    if (!b || b->failed || budget<32u) return THERON_BOOT_BRIDGE_ERROR;
    if (b->boundary) return THERON_BOOT_BRIDGE_BOUNDARY;
    b->started=true;
    TheronV1ColdStage2Timed *t=&b->stage.stage2;
    TheronV1SceneColdHost *h=t->host;
    if (t->audio->line->between_frames) return THERON_BOOT_BRIDGE_FRAME;
    trace_cd_event(b,h);
    if (b->phase==BOOT_GAME) {
        /* CD loading can replace the code at $4014 while the game owner
         * retains the caller. Transfer only after its clock debt drains. */
        if (h->cpu.pc==0x4014u && !t->pending_master && !b->game.service_pending) {
            uint8_t op;
            if (theron_v1_scene_cold_bus_read(&h->bus,0x4014,&op) && op==0x68u) {
                b->previous=b->game.previous_p; b->phase=BOOT_LOADED;
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        uint16_t vec=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(&b->game,b->speed,budget,&vec);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME) return THERON_BOOT_BRIDGE_FRAME;
        if (r==THERON_NATIVE_GAME_TIMED_STEP) return THERON_BOOT_BRIDGE_STEP;
        if (r==THERON_NATIVE_GAME_TIMED_SERVICE) {
            uint16_t pc=h->cpu.pc;
            b->previous=b->game.previous_p;
            if (pc==0xe057 || pc==0xe04b || pc==0xe051 || pc==0xe048) {
                if (!theron_v1_native_startup_bm_begin(&b->bm,t,b->speed)) return fail(b);
                b->phase=BOOT_BM;
            } else if (pc==0xe07b) b->phase=BOOT_COLORS;
            else if (pc==0xe04e || pc==0xe054) {
                if (!theron_v1_native_bm_begin(&b->bm,t,pc==0xe054,b->speed)) return fail(b);
                b->previous=b->game.previous_p; b->phase=BOOT_BM;
            } else if (pc==0xe009 || pc==0xe00f || pc==0xec05 || pc==0xf104) {
                if (!theron_v1_native_cd_begin(&b->cd,t)) return fail(b);
                b->previous=b->game.previous_p; b->phase=BOOT_CD;
            } else return boundary(b,0);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_SCENE_CALL) return boundary(b,0);
        /* The main-loop service body is still an external owner. Preserve
         * its live JSR frame and expose the existing boundary. */
        if (r==THERON_NATIVE_GAME_TIMED_MAIN_CALL) return boundary(b,0);
        if (r==THERON_NATIVE_GAME_TIMED_UNSUPPORTED || r==THERON_NATIVE_GAME_TIMED_IRQ_OTHER ||
            r==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) return boundary(b,vec);
        return fail(b);
    }
    if (b->phase==BOOT_STARTUP) {
        TheronV1ColdStage2TimedResult r=theron_v1_cold_stage2_timed_startup_wait_step(
            t,b->speed,budget,&b->previous);
        if (r==THERON_STAGE2_TIMED_READY)
            return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
        return advance_result(b,r);
    }
    if (b->phase==BOOT_BM_WAIT) {
        /* These existing service owners hold I set during their VBlank wait.
         * Advance in bounded slices so frame and input publication remain live. */
        if (!(h->cpu.p&4u)) return boundary(b,0);
        TheronV1ColdStage2TimedResult r;
        if (!b->poll_due) {
            uint64_t used=0;
            r=theron_v1_cold_stage2_timed_service_advance(t,1000,budget,&used);
            if (r!=THERON_STAGE2_TIMED_READY && r!=THERON_STAGE2_TIMED_FRAME) return fail(b);
            b->poll_due=true;
            if (r==THERON_STAGE2_TIMED_FRAME) return THERON_BOOT_BRIDGE_FRAME;
        }
        b->poll_due=false;
        if (b->bm_loaded) {
            TheronV1BmReadResult q=theron_v1_syscard_bm_read_empty_poll(&t->bm_read,&h->cpu);
            if (q==THERON_BM_READ_RETURNED) {
                t->bm_read=(TheronV1BmReadEmpty){0};
                t->bm_active=false; t->service_wait=false;
                b->bm_loaded=false; b->previous=h->cpu.p; b->phase=BOOT_LOADED;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (q==THERON_BM_READ_HIGH || q==THERON_BM_READ_LOW) return THERON_BOOT_BRIDGE_STEP;
            return fail(b);
        }
        r=b->bm.prefix.deleting ? theron_v1_cold_stage2_timed_bm_delete_poll(t) :
            theron_v1_cold_stage2_timed_bm_read_poll(t);
        if (r==THERON_STAGE2_TIMED_READY) return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
        return advance_result(b,r);
    }
    if (b->phase==BOOT_BM || b->phase==BOOT_CD) {
        TheronV1CpuIrqSample s;
        if (!sample_irq(b,b->previous,&s)) return fail(b);
        uint8_t p=h->cpu.p;
        if (b->phase==BOOT_BM) {
            bool debt=b->bm.prefix.draining || (b->bm.body.bound && b->bm.body.remaining);
            bool irq=b->bm.irq_active;
            TheronV1NativeBmResult r=theron_v1_native_bm_step(&b->bm,s,speed_change,b,budget);
            theron_v1_native_irq_history_update(&b->previous,p,h->cpu.p,debt,irq,b->bm.irq_active);
            if (r==THERON_NATIVE_BM_FRAME) return THERON_BOOT_BRIDGE_FRAME;
            if (r==THERON_NATIVE_BM_STEP) return THERON_BOOT_BRIDGE_STEP;
            if (r==THERON_NATIVE_BM_WAIT) {
                b->phase=b->bm.prefix.startup_target ? BOOT_STARTUP : BOOT_BM_WAIT;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (r==THERON_NATIVE_BM_IRQ_EXTERNAL) return boundary(b,theron_v1_cpu_irq_vector(s));
            return fail(b);
        }
        uint16_t vec=0;
        bool debt=t->pending_master!=0;
        bool irq=b->cd.irq_active;
        TheronV1NativeCdResult r=theron_v1_native_cd_step(&b->cd,b->speed,s,budget,&vec);
        theron_v1_native_irq_history_update(&b->previous,p,h->cpu.p,debt,irq,b->cd.irq_active);
        if (r==THERON_NATIVE_CD_FRAME) return THERON_BOOT_BRIDGE_FRAME;
        if (r==THERON_NATIVE_CD_STEP) return THERON_BOOT_BRIDGE_STEP;
        if (r==THERON_NATIVE_CD_READY) {
            /* The RAM helper resumes in its own timed source owner. */
            if (h->cpu.pc==0x3843u ||
                (h->cpu.pc==0x3a07u && theron_v1_syscard_cd_inline_source(&h->bus)) ||
                (h->cpu.pc==0x4093u && theron_v1_syscard_cd_reset_call(&h->bus))) {
                b->phase=BOOT_LOADED; b->previous=h->cpu.p;
                return THERON_BOOT_BRIDGE_STEP;
            }
            return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
        }
        if (r==THERON_NATIVE_CD_HANDOFF) { b->previous=h->cpu.p; b->phase=BOOT_LOADED; return THERON_BOOT_BRIDGE_STEP; }
        if (r==THERON_NATIVE_CD_IRQ_EXTERNAL) {
            if (!vec && h->cpu.pc==0x3b36u && begin_ram_irq(b,BOOT_CD))
                return THERON_BOOT_BRIDGE_STEP;
            return boundary(b,vec);
        }
        if (r==THERON_NATIVE_CD_UNSUPPORTED) return boundary(b,0);
        return fail(b);
    }
    if (b->phase==BOOT_RAM_IRQ) {
        if (b->remaining) {
            uint64_t used=0;
            /* A block instruction can exceed the audio queue capacity.
             * Drain its clock debt in at most one scanline at a time.
             * No IRQ is sampled until all debt has drained. */
            uint64_t ticks=b->remaining<THERON_MASTER_TICKS_PER_LINE ?
                b->remaining : THERON_MASTER_TICKS_PER_LINE;
            TheronV1HostAudioClockResult z;
            do {
                z=theron_v1_host_audio_clock_advance(t->audio,ticks,budget,&used);
                if (z!=THERON_V1_CLOCK_BRIDGE_BACKPRESSURE || ticks==1u) break;
                ticks=(ticks+1u)/2u;
            } while (true);

            if (used>b->remaining) return fail(b);
            b->remaining-=used;
            if (z==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BOOT_BRIDGE_FRAME;
            if (z!=THERON_V1_CLOCK_BRIDGE_ADVANCED) return fail(b);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->tia.active) return step_loaded_tia(b,budget);
        if (b->ram_graphics && h->cpu.pc==0x372eu) {
            if (!begin_loaded_tia(b)) return boundary(b,0);
            return step_loaded_tia(b,budget);
        }
        if (b->ram_done) {
            if (b->irq_return_phase==BOOT_CD) {
                if (!theron_v1_native_cd_irq_resume(&b->cd)) return fail(b);
            } else {
                TheronV1ColdCpu *a=&b->interrupted,*c=&h->cpu;
                /* B is cleared in the hardware IRQ's stacked status. */
                if (a->pc!=c->pc || a->sp!=c->sp || a->a!=c->a || a->x!=c->x ||
                    a->y!=c->y || ((a->p^c->p)&~0x10u) || memcmp(b->mpr,h->bus.mpr,8))
                    return fail(b);
                b->irq_active=false; b->irq=(TheronV1NativeResetIrqEntry){0};
            }
            b->phase=b->irq_return_phase; b->previous=h->cpu.p;
            return THERON_BOOT_BRIDGE_STEP;
        }
        uint8_t p=h->cpu.p;
        unsigned cycles=0;
        if (b->ram_graphics && h->cpu.pc!=0x3b47u) {
            if (theron_v1_native_irq_vdc_tail_owns(&h->bus,&h->cpu)) {
                if (!theron_v1_native_irq_vdc_step(&h->bus,&h->cpu,&cycles))
                    return boundary(b,0);
            } else if ((h->cpu.pc>=0x4943u && h->cpu.pc<=0x4a08u) ||
                theron_v1_native_irq_scene_owns(&h->bus,&h->cpu)) {
                if (!theron_v1_native_irq_graphics_step(&h->bus,&h->cpu,&cycles))
                    return boundary(b,0);
            } else {
                trace_loaded(b,h);
                TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(
                    &h->bus,&h->cpu,&cycles);
                if (r==THERON_LOADED_ENTRY_INVALID) return boundary(b,0);
            }
        } else {
            b->ram_graphics=false;
            TheronV1GameRamIrqResult r=theron_v1_native_game_ram_irq_step(
                &b->ram_irq,&h->bus,&h->cpu,&cycles);
            if (r==THERON_GAME_RAM_IRQ_INVALID) return boundary(b,0);
            if (r==THERON_GAME_RAM_IRQ_CALL) b->ram_graphics=true;
            if (r==THERON_GAME_RAM_IRQ_RETURN) b->ram_done=true;
        }
        if (!cycles) return fail(b);
        b->previous=p;
        b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        return THERON_BOOT_BRIDGE_STEP;
    }
    if (b->phase==BOOT_COLORS || b->phase==BOOT_LOADED) {
        if (t->pending_master) {
            TheronV1ColdStage2TimedResult r=theron_v1_cold_stage2_timed_drain(t,budget);
            return advance_result(b,r);
        }
        if (b->remaining) {
            uint64_t used=0;
            /* Large source instructions may exceed the scanline budget. */
            uint64_t ticks=b->remaining<THERON_MASTER_TICKS_PER_LINE ?
                b->remaining : THERON_MASTER_TICKS_PER_LINE;
            TheronV1HostAudioClockResult z;
            do {
                z=theron_v1_host_audio_clock_advance(t->audio,ticks,budget,&used);
                if (z!=THERON_V1_CLOCK_BRIDGE_BACKPRESSURE || ticks==1u) break;
                ticks=(ticks+1u)/2u;
            } while (true);
            if (used>b->remaining) return fail(b);
            b->remaining-=used;
            if (z==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BOOT_BRIDGE_FRAME;
            if (z!=THERON_V1_CLOCK_BRIDGE_ADVANCED) return fail(b);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->tia.active) return step_loaded_tia(b,budget);
        if (b->play_done) {
            /* The $440F caller resumes at its original $4412 JMP after
             * CD_PLAY. Other callers retain their explicit boundary. */
            static const uint8_t code[]={0x4c,0xf5,0x40};
            static const uint8_t frame[]={0xbc,0x42,0x9c,0x42};
            bool resume=b->phase==BOOT_LOADED && h->cpu.pc==0x4412u &&
                h->bus.mpr[0]==0xffu && h->bus.mpr[1]==0xf8u &&
                h->bus.mpr[2]==0x80u && h->bus.mpr[3]==0x81u &&
                h->bus.mpr[4]==0x69u && h->bus.mpr[5]==0x6au &&
                h->bus.mpr[6]==0x6bu && h->bus.mpr[7]==0;
            uint8_t v;
            for (unsigned j=0;resume && j<sizeof code;j++)
                resume=theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x4412u+j),&v) &&
                    v==code[j];
            for (unsigned j=0;resume && j<sizeof frame;j++)
                resume=theron_v1_scene_cold_bus_read(&h->bus,
                    (uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u+j)),&v) && v==frame[j];
            if (!resume || !theron_v1_native_stage_root_frame(&h->bus,h->cpu.sp,0))
                return boundary(b,0);
            b->play_done=false;
        }
        TheronV1CpuIrqSample s; bool handled=false;
        TheronV1BootBridgeResult q=fragment_irq(b,&s,&handled,budget);
        if (handled) return q;
        /* Include System Card and other source owners in the optional
         * instruction history, before dispatch changes the live CPU. */
        if (b->phase==BOOT_LOADED) trace_loaded(b,h);
        if (b->phase==BOOT_LOADED && (b->seek_active || h->cpu.pc==0xe00cu)) {
            uint8_t previous=h->cpu.p;
            unsigned cycles=0;
            bool transport=b->seek_transport!=0;
            TheronV1CdSeekResult r=transport ?
                theron_v1_syscard_cd_seek_transport_step(&h->bus,&h->cpu,&b->seek_transport,&cycles) :
                theron_v1_syscard_cd_seek_step(&h->bus,&h->cpu,&cycles);
            if (r==THERON_CD_SEEK_INVALID) return b->seek_active ? fail(b) : boundary(b,0);
            if (!transport && r==THERON_CD_SEEK_HANDOFF) b->seek_transport=1;
            b->seek_active=!(transport && r==THERON_CD_SEEK_HANDOFF);
            if (!b->seek_active) b->seek_transport=0;
            b->previous=previous;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* AD_STOP is a source-owned System Card routine. Keep IRQ sampling
         * above this step and drain each instruction before the next one. */
        if (b->phase==BOOT_LOADED && (h->cpu.pc==0xe042u ||
            (h->cpu.pc>=0xf6c1u && h->cpu.pc<=0xf6dau))) {
            unsigned cycles=0;
            uint8_t previous=h->cpu.p;
            TheronV1AdStopResult r=theron_v1_syscard_ad_stop_step(&h->bus,&h->cpu,&cycles);
            if (r==THERON_AD_STOP_INVALID) return boundary(b,0);
            b->previous=previous;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* A loaded routine may return to the game-owned main loop.
         * MPR2 distinguishes it from the startup loader at the same PC. */
        if (b->phase==BOOT_LOADED && h->cpu.pc==0x4050u &&
            theron_v1_native_scene_main_owns(&b->game.scene_main_source,&h->bus,h->cpu.pc)) {
            if (!theron_v1_native_game_timed_scene_main_handoff(&b->game,b->previous))
                return fail(b);
            b->phase=BOOT_GAME;
            return THERON_BOOT_BRIDGE_STEP;
        }
        uint8_t p=h->cpu.p;
        if (b->phase==BOOT_LOADED && (b->ad_read_active || h->cpu.pc==0xe036u)) {
            unsigned cycles=0;
            TheronV1AdReadResult r=theron_v1_syscard_ad_read_step(
                &h->bus,&h->cpu,&cycles);
            if (r==THERON_AD_READ_INVALID) return b->ad_read_active ? fail(b) : boundary(b,0);
            b->ad_read_active=r!=THERON_AD_READ_RETURN;
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && (b->ad_active || h->cpu.pc==0xe033u)) {
            unsigned cycles=0;
            TheronV1AdTransResult r=theron_v1_syscard_ad_trans_step(
                &h->bus,&h->cpu,&cycles);
            if (r==THERON_AD_TRANS_INVALID) return b->ad_active ? fail(b) : boundary(b,0);
            b->ad_active=r!=THERON_AD_TRANS_RETURN;
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && h->cpu.pc==0xe009u) {
            if (theron_v1_syscard_cd_service_context(&h->bus,h->cpu.sp,0) &&
                theron_v1_syscard_cd_inline_source(&h->bus) &&
                theron_v1_syscard_ad_frame(&h->bus,h->cpu.sp,0,0x3a06)) {
                if (t->service_wait) return fail(b);
                t->service_wait=true;
                if (!theron_v1_native_cd_begin(&b->cd,t)) {
                    t->service_wait=false; return fail(b);
                }
                b->phase=BOOT_CD; b->previous=p;
                return THERON_BOOT_BRIDGE_STEP;
            }

            if (theron_v1_syscard_cd_reset_context(&h->bus,h->cpu.sp,0)) {
                uint8_t count,mode,lo,hi;
                if (h->cpu.sp!=0xfdu || t->service_wait ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x20f8,&count) || count!=1 ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x20ff,&mode) || mode!=1 ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x20fa,&lo) || lo!=0 ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x20fb,&hi) || hi!=0x38)
                    return fail(b);
                t->service_wait=true;
                if (!theron_v1_native_cd_begin(&b->cd,t)) {
                    t->service_wait=false; return fail(b);
                }
                b->phase=BOOT_CD; b->previous=p;
                return THERON_BOOT_BRIDGE_STEP;
            }
            uint8_t v[4];
            for (unsigned i=0;i<4;i++)
                if (!theron_v1_scene_cold_bus_read(&h->bus,
                    (uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u+i)),&v[i]))
                    return fail(b);
            bool original_caller=v[2]==0x40 && v[3]==0x48;
            bool descriptor_caller=false, stage_caller=false;
            /* The idle transfer retains the selected CD RAM window.
             * Its $3141 caller frame distinguishes this RAM service. */
            bool idle_bank=theron_v1_syscard_cd_stage_bank(&h->bus) &&
                h->bus.mpr[3]!=0x68;
            if (v[2]==0xfa && v[3]==0x32 && h->bus.mpr[2]==0x80 &&
                (h->bus.mpr[3]==0x68 || idle_bank)) {
                uint8_t call[3];
                for (unsigned i=0;i<3;i++)
                    if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x32f8u+i),&call[i]))
                        return fail(b);
                bool parent=true;
                if (idle_bank) {
                    uint8_t lo,hi;
                    parent=theron_v1_scene_cold_bus_read(&h->bus,
                        (uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+5u)),&lo) &&
                        theron_v1_scene_cold_bus_read(&h->bus,
                        (uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+6u)),&hi) &&
                        lo==0x41 && hi==0x31;
                }
                stage_caller=parent && call[0]==0x20 && call[1]==0x3e && call[2]==0x38;
            }
            if (v[2]==0xf7 && v[3]==0x36 && h->bus.mpr[2]==0x80) {
                uint8_t call[3];
                descriptor_caller=true;
                for (unsigned i=0;i<3;i++)
                    if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x36f5u+i),&call[i]))
                        return fail(b);
                descriptor_caller=call[0]==0x20 && call[1]==0x3e && call[2]==0x38;
            }
            if (v[0]!=0x42 || v[1]!=0x38 ||
                (!original_caller && !descriptor_caller && !stage_caller) || t->service_wait) return fail(b);
            t->service_wait=true;
            if (!theron_v1_native_cd_begin(&b->cd,t)) {
                t->service_wait=false; return fail(b);
            }
            b->phase=BOOT_CD; b->previous=p;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_COLORS) {
            TheronV1ColdStage2TimedResult r=theron_v1_cold_stage2_timed_colors_wait_step(t,b->speed,budget);
            b->previous=p;
            if (r==THERON_STAGE2_TIMED_READY)
                return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
            return advance_result(b,r);
        }
        if (b->phase==BOOT_LOADED && (h->cpu.pc==0xe04eu || h->cpu.pc==0xe054u || h->cpu.pc==0xe051u)) {
            /* The loaded game retains its own caller frame across the
             * source-owned backup service and resumes there after polling. */
            if (t->service_wait) return fail(b);
            t->service_wait=true;
            if (!theron_v1_native_bm_begin(&b->bm,t,h->cpu.pc==0xe054u,b->speed)) {
                t->service_wait=false; return boundary(b,0);
            }
            b->bm_loaded=true; b->previous=p; b->phase=BOOT_BM;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && (b->fade_active || h->cpu.pc==0xe02du)) {
            unsigned cycles=0;
            TheronV1CddaFadeResult r=theron_v1_syscard_cdda_fade_step(
                &h->bus,&h->cpu,&cycles);
            if (r==THERON_CDDA_FADE_INVALID) return fail(b);
            b->fade_active=r!=THERON_CDDA_FADE_RETURN;
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && (b->pause_phase ||
            (h->cpu.pc==0xe01eu && h->bus.mpr[2]==0x80u &&
             theron_v1_syscard_cdda_pause_caller(&h->bus,h->cpu.sp,0u)) ||
            (h->cpu.pc==0xe018u && (h->bus.mpr[2]==0x68u ||
             (h->bus.mpr[2]==0x80u &&
              theron_v1_syscard_cdda_pause_caller(&h->bus,h->cpu.sp,0u)))))) {
            unsigned cycles=0;
            if (!b->pause_phase) {
                if (!b->stage.runtime.cd->subchannel) return boundary(b,0);
                b->pause_phase=1;
            }
            if (b->pause_phase==1) {
                TheronV1CddaPausePrefixResult r=theron_v1_syscard_cdda_pause_prefix_step(
                    &h->bus,&h->cpu,&cycles);
                if (r==THERON_CDDA_PAUSE_PREFIX_INVALID) return fail(b);
                if (r==THERON_CDDA_PAUSE_PREFIX_SUBQ) b->pause_phase=2;
            } else if (b->pause_phase==2) {
                TheronV1CddaPlayHandshakeResult r=theron_v1_syscard_cdda_play_handshake_step(
                    &h->bus,&h->cpu,&cycles);
                if (r==THERON_CDDA_PLAY_HANDSHAKE_INVALID) return fail(b);
                if (h->cpu.pc==0xefd2u || h->cpu.pc==0xefb2u) b->pause_phase=3;
            } else if (b->pause_phase==6) {
                TheronV1CddaPlayHandshakeResult r=theron_v1_syscard_cdda_play_handshake_step(
                    &h->bus,&h->cpu,&cycles);
                if (r==THERON_CDDA_PLAY_HANDSHAKE_INVALID) return fail(b);
                if (h->cpu.pc==0xf066u) b->pause_phase=5;
            } else if (b->pause_phase==5) {
                TheronV1CddaPauseContinueResult r=theron_v1_syscard_cdda_pause_continue_step(
                    &h->bus,&h->cpu,&cycles);
                if (r==THERON_CDDA_PAUSE_CONTINUE_BOUNDARY) return boundary(b,0);
                if (r==THERON_CDDA_PAUSE_CONTINUE_INVALID) return fail(b);
                if (h->cpu.pc==0xe900u) b->pause_phase=6;
            } else if (b->pause_phase==4) {
                TheronV1CddaPlayHandshakeResult r=theron_v1_syscard_cdda_play_handshake_step(
                    &h->bus,&h->cpu,&cycles);
                if (r==THERON_CDDA_PLAY_HANDSHAKE_INVALID) return fail(b);
                if (h->cpu.pc==0xefb2u) b->pause_phase=3;
            } else {
                uint16_t step_pc=h->cpu.pc;
                TheronV1CddaPauseContinueResult r=theron_v1_syscard_cdda_pause_continue_step(
                    &h->bus,&h->cpu,&cycles);
                if (r==THERON_CDDA_PAUSE_CONTINUE_INVALID) return fail(b);
                if (r==THERON_CDDA_PAUSE_CONTINUE_BOUNDARY) return boundary(b,0);
                if (r==THERON_CDDA_PAUSE_CONTINUE_DONE) b->pause_phase=0;
                else if (h->cpu.pc==0xe900u) b->pause_phase=step_pc==0xf063u ? 6 : 4;
                else if (h->cpu.pc==0xef94u || h->cpu.pc==0xefc2u) b->pause_phase=1;
            }
            if (!cycles) return fail(b);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->play_continuing) {
            unsigned cycles=0;
            TheronV1CddaPlayContinueResult r=theron_v1_syscard_cdda_play_continue_step(
                &b->play_continuation,&h->bus,&h->cpu,&cycles);
            if (r==THERON_CDDA_CONTINUE_INVALID) return fail(b);
            if (r==THERON_CDDA_CONTINUE_BOUNDARY) return boundary(b,0);
            if (r==THERON_CDDA_CONTINUE_DONE) {
                b->play_continuing=false; b->play_done=true;
            }
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->play_handoff) {
            unsigned cycles=0;
            TheronV1CddaPlayHandshakeResult r=theron_v1_syscard_cdda_play_handshake_step(
                &h->bus,&h->cpu,&cycles);
            if (r==THERON_CDDA_PLAY_HANDSHAKE_INVALID) return fail(b);
            if (r==THERON_CDDA_PLAY_HANDSHAKE_RETURN) {
                b->play_handoff=false; b->play_continuing=true;
            }
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && (b->play_active ||
            (h->cpu.pc==0xe012u && (h->bus.mpr[2]==0x68u ||
             (h->bus.mpr[2]==0x80u &&
              theron_v1_syscard_cdda_play_caller(&h->bus,h->cpu.sp,0)))))) {
            unsigned cycles=0;
            TheronV1CddaPlayPrefixResult r=theron_v1_syscard_cdda_play_prefix_step(
                &h->bus,&h->cpu,&cycles);
            if (r==THERON_CDDA_PLAY_PREFIX_INVALID)
                return b->play_active ? fail(b) : boundary(b,0);
            b->play_active=r!=THERON_CDDA_PLAY_PREFIX_HANDOFF;
            b->play_handoff=r==THERON_CDDA_PLAY_PREFIX_HANDOFF;
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && h->cpu.pc==0x372eu) {
            if (!begin_loaded_tia(b)) return boundary(b,0);
            return step_loaded_tia(b,budget);
        }
        unsigned cycles=0;
        if (b->phase!=BOOT_LOADED) trace_loaded(b,h);
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&h->bus,&h->cpu,&cycles);
        if (r==THERON_LOADED_ENTRY_INVALID) return boundary(b,0);
        b->previous=p;
        b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        if (r==THERON_LOADED_ENTRY_RETURN) {
            /* The RTS clock must drain before exposing the next owner. */
            b->phase=BOOT_LOADED_DRAIN;
        }
        return THERON_BOOT_BRIDGE_STEP;
    }
    if (b->phase==BOOT_LOADED_DRAIN) {
        if (b->remaining) {
            uint64_t used=0;
            TheronV1HostAudioClockResult z=theron_v1_host_audio_clock_advance(
                t->audio,b->remaining,budget,&used);
            if (used>b->remaining) return fail(b);
            b->remaining-=used;
            if (z==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BOOT_BRIDGE_FRAME;
            if (z!=THERON_V1_CLOCK_BRIDGE_ADVANCED) return fail(b);
        }
        if (h->cpu.pc==0x4050u &&
            theron_v1_native_scene_main_owns(&b->game.scene_main_source,&h->bus,h->cpu.pc)) {
            if (!theron_v1_native_game_timed_scene_main_handoff(&b->game,b->previous))
                return fail(b);
            b->phase=BOOT_GAME;
            return THERON_BOOT_BRIDGE_STEP;
        }
        return boundary(b,0);
    }
    return fail(b);
}
bool theron_v1_native_boot_bridge_scanout_begin(TheronV1NativeBootBridge *b,
    const TheronV1HostScanout *input)
{
    return b && !b->failed && !b->boundary &&
        theron_v1_native_cold_runtime_scanout_begin(&b->stage.runtime,input);
}
bool theron_v1_native_boot_bridge_scanout_finish(TheronV1NativeBootBridge *b)
{
    return b && theron_v1_native_cold_runtime_scanout_finish(&b->stage.runtime);
}
bool theron_v1_native_boot_bridge_scanout_abort(TheronV1NativeBootBridge *b)
{
    return b && theron_v1_native_cold_runtime_scanout_abort(&b->stage.runtime);
}
bool theron_v1_native_boot_bridge_next_frame(TheronV1NativeBootBridge *b)
{
    return b && !b->failed && !b->boundary && !b->stage.runtime.scanout.active &&
        theron_v1_cold_stage2_timed_next_frame(&b->stage.stage2);
}
TheronV1NativeColdStage2 *theron_v1_native_boot_bridge_stage(TheronV1NativeBootBridge *b)
{ return b ? &b->stage : NULL; }
bool theron_v1_native_boot_bridge_snapshot(const TheronV1NativeBootBridge *b,
    TheronV1NativeSnapshot *out)
{
    if (!out) return false;
    *out=(TheronV1NativeSnapshot){0};
    if (!b) return false;
    static const TheronV1NativePhase phases[]={
        [BOOT_GAME]=THERON_NATIVE_PHASE_GAME, [BOOT_STARTUP]=THERON_NATIVE_PHASE_STARTUP,
        [BOOT_COLORS]=THERON_NATIVE_PHASE_COLORS, [BOOT_BM]=THERON_NATIVE_PHASE_BM,
        [BOOT_BM_WAIT]=THERON_NATIVE_PHASE_BM_WAIT, [BOOT_CD]=THERON_NATIVE_PHASE_CD,
        [BOOT_LOADED]=THERON_NATIVE_PHASE_LOADED,
        [BOOT_LOADED_DRAIN]=THERON_NATIVE_PHASE_LOADED_DRAIN,
        [BOOT_RAM_IRQ]=THERON_NATIVE_PHASE_RAM_IRQ
    };
    if (b->phase<sizeof phases/sizeof phases[0] &&
        phases[b->phase]!=THERON_NATIVE_PHASE_UNKNOWN) {
        out->phase=phases[b->phase]; out->phase_valid=true;
    }
    const TheronV1SceneColdHost *h=&b->stage.runtime.host;
    if (h->bound && h->bus.bound) {
        out->cpu=h->cpu; memcpy(out->mpr,h->bus.mpr,sizeof out->mpr);
        out->cpu_valid=true;
    }
    out->irq_active=b->irq_active || b->phase==BOOT_RAM_IRQ;
    out->boundary=b->boundary; out->failed=b->failed; out->vector=b->vector;
    return out->cpu_valid || out->phase_valid;
}

bool theron_v1_native_boot_bridge_world_mode(const TheronV1NativeBootBridge *b)
{
    if (!b || b->failed || b->boundary || b->phase!=BOOT_GAME ||
        !b->game.sprite_source.ready ||
        b->game.sprite.host!=&b->stage.runtime.host ||
        b->stage.runtime.pad.mouse_clock) return false;
    const TheronV1SceneColdBusStorage *storage=&b->stage.runtime.host.bus.storage;
    return theron_v1_host_pointer_world_mode(storage->main_ram,storage->main_size,true);
}

TheronV1HostPointerCursor theron_v1_native_boot_bridge_cursor(const TheronV1NativeBootBridge *b)
{
    if (!b || b->failed || b->boundary || b->phase!=BOOT_GAME ||
        !b->game.sprite_source.ready ||
        b->game.sprite.host!=&b->stage.runtime.host ||
        b->stage.runtime.pad.mouse_clock)
        return (TheronV1HostPointerCursor){0};
    const TheronV1SceneColdBusStorage *storage=&b->stage.runtime.host.bus.storage;
    return theron_v1_host_pointer_cursor(storage->main_ram,storage->main_size,
        b->game.sprite_source.jp,true);
}
bool theron_v1_native_boot_bridge_inventory(TheronV1NativeBootBridge *b,
    TheronV1HostInventoryView *out)
{
    if (!out) return false;
    *out=(TheronV1HostInventoryView){0};
    if (!b || b->failed || b->boundary || b->phase!=BOOT_GAME ||
        !b->game.sprite_source.ready ||
        b->game.sprite.host!=&b->stage.runtime.host ||
        b->stage.runtime.pad.mouse_clock) return false;
    return theron_v1_host_inventory_read(&b->stage.runtime.host.bus,
        b->game.sprite_source.jp,out);
}

TheronV1ScenePhysicalPad *theron_v1_native_boot_bridge_pad(TheronV1NativeBootBridge *b)
{ return b ? &b->stage.runtime.pad : NULL; }
uint16_t theron_v1_native_boot_bridge_vector(const TheronV1NativeBootBridge *b)
{ return b ? b->vector : 0; }
void theron_v1_native_boot_bridge_close(TheronV1NativeBootBridge *b)
{
    if (!b) return;
    if (b->stage.runtime.scanout.active &&
        !theron_v1_native_cold_runtime_scanout_abort(&b->stage.runtime)) return;
    theron_v1_native_cdda_close(&b->cdda);
    if (b->power && b->power->handed_off) b->power->io_line=NULL;
    free(b->trace);
    free(b->cd_events);
    free(b);
}
