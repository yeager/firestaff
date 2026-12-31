#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_us_third_display_tail.h"
#include "theron_v1_startup_low_divide.h"
#include "theron_v1_startup_low_us_wait_nested.h"
#include "theron_v1_startup_us_d1f2.h"
#include "theron_v1_startup_low_us_wait_bacd.h"
#include "theron_v1_startup_low_us_post_divide.h"
#include "theron_v1_startup_low_us_post_product.h"
#include "theron_v1_startup_low_us_product.h"
#include "theron_v1_startup_low_us_bat_after.h"
#include "theron_v1_startup_low_us_wait_draw.h"
#include "theron_v1_startup_low_us_bat_dispatch.h"
#include "theron_v1_startup_low_us_predicate.h"
#include "theron_v1_startup_low_us_bat_loop.h"
#include "theron_v1_startup_low_us_draw.h"
#include "theron_v1_startup_us_display_glyph.h"
#include "theron_v1_startup_us_display_caller.h"
#include "theron_v1_startup_low_us_d143.h"
#include "theron_v1_startup_low_jp_draw.h"
#include "theron_v1_startup_low_us_bat.h"
#include "theron_v1_native_scene_main_gate.h"
#include "theron_v1_native_stage_343f.h"
#include "theron_v1_startup_selected_slot.h"
#include "theron_v1_startup_selected_map.h"
#include "theron_v1_startup_nested_glyph.h"
#include "theron_v1_startup_selected_glyph.h"
#include "theron_v1_startup_selected_caller.h"
#include "theron_v1_syscard_psg_dispatch.h"
#include "theron_v1_startup_ground_renderer.h"
#include "theron_v1_startup_ground_return.h"
#include "theron_v1_startup_ground_continue.h"
#include "theron_v1_startup_ground_cont_renderer.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_us_display_second.h"
#include "theron_v1_startup_ground_next.h"
#include "theron_v1_startup_real_slot.h"
#include "theron_v1_startup_real_draw_suffix.h"
#include "theron_v1_startup_jp_nested_dispatch.h"
#include "theron_v1_startup_jp_bios_tai.h"
#include "theron_v1_startup_jp_normalize.h"
#include "theron_v1_startup_jp_glyph_copy.h"
#include "theron_v1_startup_jp_compact_address.h"
#include "theron_v1_startup_jp_compact_mapper.h"
#include "theron_v1_startup_jp_compact_rows.h"
#include "theron_v1_startup_jp_compact_tile_setup.h"
#include "theron_v1_startup_us_nested_address.h"
#include "theron_v1_startup_us_nested_mapper.h"
#include "theron_v1_startup_us_nested_rows.h"
#include "theron_v1_startup_us_tile_setup.h"
#include "theron_v1_startup_us_tile_vdc.h"
#include "theron_v1_startup_us_tile_caller.h"
#include "theron_v1_startup_us_tile_adjust.h"
#include "theron_v1_startup_us_extra_tail.h"
#include "theron_v1_startup_jp_tile_vdc.h"
#include "theron_v1_startup_jp_tile_caller.h"
#include "theron_v1_startup_jp_post_glyph.h"
#include "theron_v1_startup_jp_selected_return.h"
#include "theron_v1_startup_live_jp_far.h"
#include "theron_v1_startup_glyph_target.h"
#include "theron_v1_native_collision_glyph_address.h"
#include "theron_v1_startup_draw_ce24.h"
#include "theron_v1_startup_draw_cc87.h"
#include "theron_v1_native_command_scan.h"
#include "theron_v1_native_command_draw.h"
#include "theron_v1_startup_ground_tail.h"
#include "theron_v1_startup_reference_far_frame.h"
#include "theron_v1_syscard_ad_trans.h"
#include "theron_v1_syscard_ad_read.h"
#include "theron_v1_syscard_cdda_play_continue.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_syscard_cdda_pause_continue.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_startup_ground_second.h"
#include "theron_v1_startup_ground_second_renderer.h"
#include "theron_v1_startup_ground_second_glyph.h"
#include "theron_v1_native_save_manager.h"
#include "theron_v1_host_inventory_target.h"
#include "theron_v1_native_game_entry_io.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_native_cd_coordinator.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_startup_bounds.h"
#include "theron_v1_native_startup_d55f.h"
#include "theron_v1_native_startup_5d97.h"
#include "theron_v1_startup_cde0.h"
#include "theron_v1_startup_cf3a.h"
#include "theron_v1_startup_low_us_glyph_return.h"
#include "theron_v1_startup_low_us_render_finish.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_us_extra_tail.h"
#include "theron_v1_startup_low_jp_glyph.h"
#include "theron_v1_startup_low_jp_renderer.h"
#include "theron_v1_startup_low_jp_tile.h"
#include "theron_v1_startup_low_jp_loop.h"
#include "theron_v1_startup_low_jp_post.h"
#include "theron_v1_startup_low_jp_wait.h"
#include "theron_v1_startup_low_jp_clip.h"
#include "theron_v1_startup_low_jp_scene_bitmap.h"
#include "theron_v1_startup_low_jp_scene_threshold.h"
#include "theron_v1_startup_low_jp_scene_threshold_tail.h"
#include "theron_v1_startup_low_jp_scene_threshold_mapper.h"
#include "theron_v1_startup_low_jp_scene_threshold_next.h"
#include "theron_v1_startup_low_jp_scene_threshold_rows.h"
#include "theron_v1_startup_low_jp_scene_second.h"
#include "theron_v1_startup_low_jp_scene_reverse.h"
#include "theron_v1_startup_low_jp_scene_threshold_bitmap.h"
#include "theron_v1_startup_low_us_scene_bitmap.h"
#include "theron_v1_startup_low_us_bacd.h"
#include "theron_v1_startup_low_us_4b33.h"
#include "theron_v1_startup_low_us_4b45.h"
#include "theron_v1_startup_low_us_4b45_bitmap.h"
#include "theron_v1_startup_low_us_4b64.h"
#include "theron_v1_startup_low_us_4ba7.h"
#include "theron_v1_startup_low_us_4ba7_bitmap.h"
#include "theron_v1_startup_low_us_4b88_bitmap.h"
#include "theron_v1_startup_low_us_4b8b.h"
#include "theron_v1_startup_low_us_bb4b.h"
#include "theron_v1_startup_low_us_c12c.h"
#include "theron_v1_startup_low_us_c12c_restore.h"
#include "theron_v1_startup_low_us_ce6f_restore.h"
#include "theron_v1_startup_low_us_c653.h"
#include "theron_v1_startup_low_us_4b23.h"
#include "theron_v1_startup_low_us_4b2f.h"
#include "theron_v1_startup_low_us_4b1a.h"
#include "theron_v1_startup_low_jp_slot_render.h"
#include "theron_v1_startup_low_jp_product_setup.h"
#include "theron_v1_startup_low_jp_product_return.h"
#include "theron_v1_startup_low_jp_quotient_return.h"
#include "theron_v1_startup_slot.h"
#include "theron_v1_startup_46f9.h"
#include "theron_v1_startup_46f9_caller.h"
#include "theron_v1_startup_5b60.h"
#include "theron_v1_startup_5be4.h"
#include "theron_v1_startup_object.h"
#include "theron_v1_startup_49b4.h"
#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_selected_bitmap_tail.h"
#include "theron_v1_selected_rect_address.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_startup_sprite_clip_frame.h"
#include "theron_v1_native_startup_ddb3.h"
#include "theron_v1_native_startup_digits.h"
#include "theron_v1_native_startup_index.h"
#include "theron_v1_startup_reference_dispatch.h"
#include "theron_v1_startup_reference_scene_entry.h"
#include "theron_v1_startup_reference_d663.h"
#include "theron_v1_startup_cf91.h"
#include "theron_v1_native_game_command.h"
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
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_c7_prefix.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_native_startup_bat.h"
#include "theron_v1_startup_after_bat.h"
#include "theron_v1_startup_wait.h"
#include "theron_v1_startup_clear.h"
#include "theron_v1_startup_mapper.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

enum { BOOT_GAME, BOOT_STARTUP, BOOT_COLORS, BOOT_BM, BOOT_BM_WAIT,
       BOOT_CD, BOOT_LOADED, BOOT_LOADED_DRAIN, BOOT_RAM_IRQ };
struct TheronV1NativeBootBridge {
    TheronV1NativePowerOn *power;
    TheronV1StartupFarSource startup_far_source;
    TheronV1SelectedPixelSource startup_pixel_source;
    TheronV1SelectedBitmapSource startup_bitmap_source;
    TheronV1SelectedRectAddressSource startup_rect_source;
    bool startup_rect_active;
    TheronV1StartupC7PrefixSource startup_c7_source;
    TheronV1StartupBatCallSource startup_bat_source;
    TheronV1StartupAfterBatSource startup_after_source;
    TheronV1StartupWaitSource startup_wait_source;
    TheronV1StartupClearSource startup_clear_source;
    TheronV1StartupMapperSource startup_mapper_source;
    TheronV1NativeStartupBoundsSource startup_bounds_source;
    TheronV1StartupFarEntry startup_far;
    TheronV1StartupClear startup_clear;
    TheronV1StartupClearTail startup_clear_tail;
    unsigned startup_wait_resume;
    TheronV1StartupMapper startup_mapper;
    uint16_t startup_wait_next, startup_wait_return;
    uint8_t startup_saved_mpr6;
    unsigned startup_phase;
    bool startup_ready,startup_scene_far,startup_play_far,startup_nested_far,startup_finish_far,startup_game_far,startup_deep_far,startup_target_far;
    bool startup_ground_outer_restore;
    bool startup_reference_far, startup_c7_far, startup_c7_child_far, startup_c7_prefix_active;
    bool startup_ground_far, startup_command_far, startup_ground_renderer_active;
    TheronV1GlyphTargetSource startup_glyph_target_source;
    bool startup_ground_glyph_target_active, startup_ground_glyph_post_active, startup_ground_glyph_vdc_active;
    bool startup_ground_glyph_far, startup_ground_selected_glyph_far;
    bool startup_live_jp_glyph_far;
    bool startup_low_jp_restore, startup_low_jp_resume, startup_low_jp_deep;
    bool startup_low_jp_address;
    bool startup_low_us_restore, startup_low_us_resume, startup_low_us_advanced;
    bool startup_low_us_wait_draw_active;
    bool startup_low_us_wait_bacd_active;
    bool startup_low_us_wait_nested_active;
    bool startup_low_us_wait_finish_active;
    bool startup_low_us_wait_bitmap_active;
    bool startup_low_us_wait_tile_active;
    bool startup_low_us_wait_planes_active;
    bool startup_low_us_wait_address_active;
    bool startup_low_us_wait_vdc_active;
    bool startup_low_us_wait_cursor_active;
    bool startup_low_us_wait_row_active, startup_low_us_wait_row_resume_active;
    bool startup_low_us_wait_row_skip_active;
    bool startup_low_us_collision_far, startup_display_glyph_far, startup_us_display_caller;
    bool startup_low_us_next_inline;
    bool startup_low_us_draw_active, startup_low_jp_draw_active;
    bool startup_ba_dispatch;
    uint16_t startup_ba_dispatch_target;
    bool startup_ground_glyph_active, startup_ground_glyph_loop, startup_ground_return;
    unsigned startup_ground_cont_phase;
    bool startup_ground_caller_active;
    bool startup_c7_sprite_active, startup_c100_sprite_active;
    bool startup_sprite_child_far;
    bool startup_object_far,startup_object_inner_far,startup_object_deep_far,startup_object_lookup_far,startup_sprite_far;
    uint16_t startup_sprite_resume_target;
    uint8_t startup_sprite_saved_mpr5;
    uint8_t startup_sprite_clip_phase; /* 0 idle, 1 draw prefix, 2 clip finish, 3 caller */
    bool startup_tile_active;
    bool startup_selected_reader_active;
    bool startup_selected_map4_active;
    bool startup_reference_item_active, startup_reference_pointer_active;
    bool startup_slot_builder_active, startup_command_builder_active;
    bool startup_command_post_active;
    bool startup_command_second_active;
    bool startup_command_draw_active;
    bool startup_command_draw_builder_active;
    bool startup_command_third_pointer_builder_active;
    bool startup_command_draw_far, startup_command_collision_far;
    bool startup_draw_ce24_active, startup_draw_ce24_builder_active;
    bool startup_command_followup_far;
    bool startup_command_post_mapper_active;
    bool startup_command_scan_active;
    uint16_t startup_command_builder_return;
    bool startup_bounds_active;
    TheronV1NativeCdda cdda;
    TheronV1NativeColdStage2 stage;
    TheronV1ColdMemoryValidity validity;
    TheronV1NativeGameTimed game;
    TheronV1NativeGameTimed borrowed_game;
    TheronV1NativeGameTimed startup_scene_game;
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
    bool ram_graphics,ram_done,bm_loaded,bm_game,loaded_startup_bm,cd_save_game,irq2_active,irq2_nested,irq1_over_irq2;
    bool borrowed_game_irq,gameplay_ready;
    bool startup_scene_active,startup_scene_irq;
    uint8_t startup_scene_sp;
    TheronV1CddaPlayContinuation play_continuation;
    unsigned seek_transport;
    bool seek_active,ad_active,ad_read_active,irq_active,boundary,failed,poll_due,started,fade_active,play_active,play_handoff,play_done,play_continuing;
    bool save_boot_fade,save_boot_fade_finished,save_boot_psg,save_boot_psg_finished;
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
/* The shared bitmap phases own the qualified low-US draw frame before the
 * broad low-US resume dispatcher can interpret its instructions. */
static bool startup_low_us_draw_phase_owns(unsigned phase,TheronV1SceneColdMappedBus *bus)
{
    return phase>=26u && phase<=36u &&
        theron_v1_startup_low_us_4b33_draw_root(bus);
}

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
static TheronV1BootBridgeResult boundary_at(TheronV1NativeBootBridge *b,uint16_t vector,
    unsigned line)
{
    if (b->trace_enabled && !b->boundary) {
        const TheronV1SceneColdHost *h=&b->stage.runtime.host;
        fprintf(stderr,"WORLD bridge boundary phase=%u startup=%u pc=%04x sp=%02x "
            "p=%02x mpr3=%02x mpr6=%02x irq=%u ram-graphics=%u vector=%04x\n",
            b->phase,b->startup_phase,h->cpu.pc,h->cpu.sp,h->cpu.p,h->bus.mpr[3],
            h->bus.mpr[6],b->irq_active,b->ram_graphics,vector);
        fprintf(stderr,"WORLD bridge boundary-site line=%u clip-phase=%u scene-phase=%u\n",
            line,b->startup_sprite_clip_phase,b->game.scene_phase);
        fprintf(stderr,"WORLD bridge registers a=%02x x=%02x y=%02x mpr=",
            h->cpu.a,h->cpu.x,h->cpu.y);
        for (unsigned i=0;i<8;i++) fprintf(stderr,"%02x%s",h->bus.mpr[i],i==7?"":" ");
        fputs(" stack=",stderr);
        for (unsigned i=1;i<=8;i++) {
            uint8_t v=0;
            uint16_t address=(uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+i));
            if (h->bus.mpr[1]==0xf8u &&
                theron_v1_scene_cold_bus_read(&b->stage.runtime.host.bus,address,&v))
                fprintf(stderr,"%02x%s",v,i==8?"":" ");
            else fprintf(stderr,"??%s",i==8?"":" ");
        }
        fputc('\n',stderr);
        if (h->bus.mpr[1]==0xf8u) {
            fputs("WORLD bridge zero-page 01..04=",stderr);
            for (unsigned i=1;i<=4;i++) {
                uint8_t v=0;
                if (theron_v1_scene_cold_bus_read(&b->stage.runtime.host.bus,
                        (uint16_t)(0x2000u+i),&v))
                    fprintf(stderr,"%02x%s",v,i==4?"":" ");
                else
                    fputs(i==4?"??":"?? ",stderr);
            }
            fprintf(stderr," sprite-far=%u c7-sprite=%u scene=%u low-jp=%u\n",
                b->startup_sprite_far,b->startup_c7_sprite_active,
                b->startup_scene_active,b->startup_low_jp_resume);
            fprintf(stderr,"WORLD bridge continuation ba-dispatch=%u target=%04x "
                "transfer=%u src=%04x dst=%04x index=%u len=%u\n",
                b->startup_ba_dispatch,b->startup_ba_dispatch_target,b->tia.active,
                b->tia.src,b->tia.dst,b->tia.index,b->tia.len);
        }
    }
    b->boundary=true; b->vector=vector; return THERON_BOOT_BRIDGE_BOUNDARY;
}

/* Preserve the rejecting source location in opt-in native trace receipts. */
#define boundary(b, vector) boundary_at((b), (vector), __LINE__)

static TheronV1BootBridgeResult fail(TheronV1NativeBootBridge *b)
{
    if (b->trace_enabled) {
        const TheronV1SceneColdHost *h=&b->stage.runtime.host;
        fprintf(stderr,"WORLD bridge fault phase=%u startup=%u pc=%04x sp=%02x "
            "p=%02x mpr3=%02x mpr6=%02x scene=%u irq=%u\n",
            b->phase,b->startup_phase,h->cpu.pc,h->cpu.sp,h->cpu.p,h->bus.mpr[3],
            h->bus.mpr[6],b->startup_scene_active,b->irq_active);
    }
    b->failed=true; return THERON_BOOT_BRIDGE_ERROR;
}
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
/* The save CD service returns to the executor that issued it. */
static TheronV1BootBridgeResult finish_save_cd(TheronV1NativeBootBridge *b)
{
    if (b->cd_save_game) {
        b->cd_save_game=false;
        if (!resume_game(b)) return fail(b);
        b->game.save_boot_phase=1u;
        return THERON_BOOT_BRIDGE_STEP;
    }
    b->previous=b->stage.runtime.host.cpu.p;
    b->phase=BOOT_LOADED;
    return THERON_BOOT_BRIDGE_STEP;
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
/* Restore the suspended IRQ2 owner only after the nested IRQ1 RTI has
 * restored the exact CPU and mappings. The hardware stack is shared. */
static void restore_irq2_owner(TheronV1NativeBootBridge *b)
{
    b->irq=b->outer_irq; b->interrupted=b->outer_interrupted;
    memcpy(b->mpr,b->outer_mpr,8);
    b->irq1_over_irq2=false; b->irq_active=true; b->irq2_active=true;
    b->irq2_previous_p=b->stage.runtime.host.cpu.p;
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
            if (vec==0xfff8u && !b->irq2_nested && !b->irq1_over_irq2) {
                b->outer_irq=b->irq; b->outer_interrupted=b->interrupted;
                memcpy(b->outer_mpr,b->mpr,8);
                b->interrupted=h->cpu; memcpy(b->mpr,h->bus.mpr,8);
                b->irq=(TheronV1NativeResetIrqEntry){0};
                if (!theron_v1_native_irq1_enter_live(&h->bus,&h->cpu,t->audio,
                    b->speed,*sample,&b->irq,budget)) return fail(b);
                b->irq1_over_irq2=true; b->irq2_active=false;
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
                /* The live System Card IRQ1 vector may select the Track 02
                 * game prologue while startup owns the foreground CPU.
                 * Borrow the existing timed game IRQ owner through RTI. */
                if (b->phase==BOOT_LOADED && !b->irq2_active &&
                    !b->borrowed_game_irq && !b->game.irq.entered &&
                    !b->game.raster.active && !b->game.palette.active &&
                    !b->game.display_call.active && !b->game.pad_active &&
                    !b->game.irq_return.active &&
                    !b->game.map.active && !b->game.direction.active &&
                    !b->game.joy_active && !b->game.display_tail.active &&
                    !b->game.sprite.active &&
                    !b->game.scene_prelude_remaining && !b->game.colors_remaining &&
                    (h->cpu.pc==0x42bcu || h->cpu.pc==0x42bfu) &&
                    h->bus.mpr[0]==0xffu && h->bus.mpr[1]==0xf8u &&
                    h->bus.mpr[2]==0x68u) {
                    /* Retain the foreground owner's state. Completion flags
                     * belong to its last IRQ, not this new hardware frame. */
                    b->borrowed_game=b->game;
                    b->borrowed_game.display_done=false;
                    b->borrowed_game.palette_done=false;
                    b->borrowed_game.service_pending=false;
                    b->borrowed_game.irq=b->irq;
                    b->borrowed_game.game_irq_remaining=0;
                    b->borrowed_game.game_irq_base=0;
                    b->borrowed_game.game_irq_end=0;
                    b->borrowed_game.previous_p=h->cpu.p;
                    b->borrowed_game_irq=true;
                    b->irq=(TheronV1NativeResetIrqEntry){0};
                    b->irq_active=false;
                    return THERON_BOOT_BRIDGE_STEP;
                }
                return boundary(b,0);
            }
            TheronV1ColdCpu *a=&b->interrupted,*c=&h->cpu;
            /* Hardware IRQ pushes B clear, so RTI may clear the synthetic B bit. */
            if (a->pc!=c->pc || a->sp!=c->sp || a->a!=c->a || a->x!=c->x ||
                a->y!=c->y || ((a->p^c->p)&~0x10u) || memcmp(b->mpr,h->bus.mpr,8)) return fail(b);
            if (b->irq1_over_irq2) {
                restore_irq2_owner(b);
            } else if (b->irq2_nested) {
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
static TheronV1BootBridgeResult finish_ram_irq(TheronV1NativeBootBridge *b)
{
    TheronV1SceneColdHost *h=&b->stage.runtime.host;
    if (b->irq_return_phase==BOOT_CD) {
        if (!theron_v1_native_cd_irq_resume(&b->cd)) return fail(b);
    } else {
        TheronV1ColdCpu *a=&b->interrupted,*c=&h->cpu;
        /* B is cleared in the hardware IRQ's stacked status. */
        if (a->pc!=c->pc || a->sp!=c->sp || a->a!=c->a || a->x!=c->x ||
            a->y!=c->y || ((a->p^c->p)&~0x10u) || memcmp(b->mpr,h->bus.mpr,8))
            return fail(b);
        if (b->irq1_over_irq2) restore_irq2_owner(b);
        else {
            b->irq_active=false; b->irq=(TheronV1NativeResetIrqEntry){0};
        }
    }
    b->phase=b->irq_return_phase; b->previous=h->cpu.p;
    return THERON_BOOT_BRIDGE_STEP;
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
    TheronV1GlyphTargetSource startup_glyph_target={0};
    TheronV1StartupFarSource startup_far={0};
    TheronV1SelectedPixelSource startup_pixel={0};
    TheronV1SelectedBitmapSource startup_bitmap={0};
    TheronV1SelectedRectAddressSource startup_rect={0};
    TheronV1StartupC7PrefixSource startup_c7={0};
    TheronV1StartupBatCallSource startup_bat={0};
    TheronV1StartupAfterBatSource startup_after={0};
    TheronV1StartupWaitSource startup_wait={0};
    TheronV1StartupClearSource startup_clear={0};
    TheronV1StartupMapperSource startup_mapper={0};
    TheronV1NativeStartupBoundsSource startup_bounds={0};
    if (!theron_v1_startup_c7_prefix_read(track,n,md5,&startup_c7) ||
        !theron_v1_selected_pixel_read(track,n,md5,&startup_pixel) ||
        !theron_v1_selected_rect_address_read(track,n,md5,&startup_rect) ||
        !theron_v1_selected_bitmap_read(track,n,md5,&startup_bitmap) ||
        !theron_v1_startup_glyph_target_read(track,n,md5,&startup_glyph_target) ||
        !theron_v1_startup_far_source_read(track,n,md5,&startup_far) ||
        !theron_v1_startup_bat_call_read(track,n,md5,&startup_bat) ||
        !theron_v1_startup_after_bat_read(track,n,md5,&startup_after) ||
        !theron_v1_startup_wait_source_read(track,n,md5,&startup_wait) ||
        !theron_v1_startup_clear_source_read(track,n,md5,&startup_clear) ||
        !theron_v1_startup_mapper_source_read(track,n,md5,&startup_mapper) ||
        !theron_v1_native_startup_bounds_read(track,n,md5,&startup_bounds)) return false;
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
    b->startup_glyph_target_source=startup_glyph_target;
    b->startup_far_source=startup_far;
    b->startup_pixel_source=startup_pixel;
    b->startup_bitmap_source=startup_bitmap;
    b->startup_rect_source=startup_rect;
    b->startup_c7_source=startup_c7;
    b->startup_bat_source=startup_bat;
    b->startup_after_source=startup_after;
    b->startup_wait_source=startup_wait;
    b->startup_clear_source=startup_clear;
    b->startup_mapper_source=startup_mapper;
    b->startup_bounds_source=startup_bounds;
    b->startup_ready=true;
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

/* Startup's far calls execute through the same mapped bus and instruction
 * clock as the rest of the loaded game. Never sample an IRQ while debt remains. */
enum { START_IDLE, START_FAR, START_BAT, START_WAIT, START_RESTORE,
       START_AFTER, START_CLEAR, START_MAPPER, START_CLEAR_TAIL, START_POST, START_SCENE_RTS,
       START_SPRITE_RETURN, START_SCENE_REFRESH, START_FINISH_CLEAR, START_FINISH_RETURN, START_GAME_ENTRY, START_GAME_TARGET, START_GAME_HW, START_C7_PREFIX, START_LIVE_JP_RETURN };
/* The selected ground caller retains ownership while these nested
 * routines execute. Each owner checks its own source and stack frame. */
static bool ground_real_draw_step(TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t draw=jp?0x4958u:0x495eu;
    uint16_t scan=jp?0x46d4u:0x46dau, map=jp?0x44e7u:0x44edu;
    if(cpu->pc>=draw && cpu->pc<=draw+23u)
        return gr_real_draw_prefix(bus,cpu,cycles,jp);
    if(cpu->pc>=draw+24u && cpu->pc<=draw+61u)
        return gr_real_draw_suffix(bus,cpu,cycles,jp);
    if((cpu->pc>=scan && cpu->pc<=scan+44u) ||
       (cpu->pc>=map && cpu->pc<=map+9u))
        return theron_v1_startup_real_mask_step(bus,cpu,cycles,jp);
    if ((cpu->pc>=(jp?0x48a8u:0x48aeu) && cpu->pc<=(jp?0x48adu:0x48b3u)) ||
        (cpu->pc>=(jp?0x44fbu:0x4501u) && cpu->pc<=(jp?0x4504u:0x450au)) ||
        theron_v1_startup_row_bitmap_owns(bus,cpu,jp))
        return theron_v1_startup_46f9_caller_step(bus,cpu,cycles,jp);
    return false;
}
static bool ground_nested_glyph_step(TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp)
{
    uint16_t glyph=jp?0xa120u:0xa110u;
    uint16_t address=jp?0xa415u:0xa291u, helper=jp?0xa407u:0xa283u;
    uint16_t mapper=jp?0x5de6u:0x5de8u;
    uint8_t glyph_sp=(uint8_t)(entry_sp-3u);
    if(cpu->pc>=glyph && cpu->pc<(uint16_t)(glyph+(jp?22u:20u)))
        return gr_nested_glyph_step(bus,cpu,cycles,jp,entry_sp);
    if(cpu->pc>=(jp?0xa13cu:0xa12au) && cpu->pc<=(jp?0xa142u:0xa130u))
        return gr_nested_glyph_tail_step(bus,cpu,cycles,jp,entry_sp);
    if(jp && cpu->pc>=0xa33eu && cpu->pc<=0xa356u)
        return gr_jp_third_tile_step(bus,cpu,cycles,entry_sp);
    if(jp && ((cpu->pc>=0xa496u && cpu->pc<=0xa4dau) ||
              (cpu->pc>=0xa3fbu && cpu->pc<=0xa406u &&
               cpu->sp==(uint8_t)(entry_sp-6u))))
        return gr_jp_post_glyph_step(bus,cpu,cycles,entry_sp);
    if(jp && ((cpu->pc>=0xa2feu && cpu->pc<=0xa33du) ||
              (cpu->pc>=0xa3fbu && cpu->pc<=0xa414u)))
        return gr_jp_tile_caller_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0xa209u && cpu->pc<=0xa236u)
        return gr_jp_glyph_copy_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0xa19au && cpu->pc<=0xa208u)
        return gr_jp_normalize_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0xa37bu && cpu->pc<=0xa3fau)
        return gr_jp_tile_vdc_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0xa357u && cpu->pc<=0xa37au)
        return gr_jp_compact_tile_setup_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0xa2dau && cpu->pc<0xa2f6u)
        return gr_jp_compact_rows_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0xa2f6u && cpu->pc<=0xa2fcu)
        return gr_jp_compact_tile_entry_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0xa2b6u && cpu->pc<0xa2d9u)
        return gr_jp_compact_address_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0x44f1u && cpu->pc<=0x44fau)
        return gr_jp_compact_mapper_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc==0xa197u)
        return gr_jp_bios_call_step(bus,cpu,cycles,entry_sp);
    if(jp && cpu->pc>=0xa144u && cpu->pc<0xa190u)
        return gr_jp_nested_dispatch_step(bus,cpu,cycles,entry_sp);
    if(!jp && (cpu->pc==0xa32cu || cpu->pc==0xa340u))
        return gr_us_direct_glyph_return_step(bus,cpu,cycles,entry_sp);
    if(!jp && ((cpu->pc>=0xa332u && cpu->pc<=0xa336u) ||
               (cpu->pc>=0xa342u && cpu->pc<=0xa361u) ||
               (cpu->pc>=0xa277u && cpu->pc<=0xa282u)) &&
       gr_us_extra_tail_step(bus,cpu,cycles,entry_sp))
        return true;
    if(!jp && cpu->pc>=0xa1bau && cpu->pc<=0xa1d1u)
        return gr_us_tile_adjust_step(bus,cpu,cycles,entry_sp);
    if(!jp && ((cpu->pc>=0xa17au && cpu->pc<=0xa1b9u) ||
               (cpu->pc>=0xa277u && cpu->pc<=0xa290u)))
        return gr_us_tile_caller_step(bus,cpu,cycles,entry_sp);
    if(!jp && cpu->pc>=0xa1f7u && cpu->pc<=0xa276u)
        return gr_us_tile_vdc_step(bus,cpu,cycles,entry_sp);
    if(!jp && cpu->pc>=0xa1d3u && cpu->pc<0xa1f7u)
        return gr_us_nested_tile_setup_step(bus,cpu,cycles,entry_sp);
    if(!jp && cpu->pc>=0xa172u && cpu->pc<=0xa178u)
        return gr_us_nested_tile_entry_step(bus,cpu,cycles,entry_sp);
    if(!jp && cpu->pc>=0xa156u && cpu->pc<0xa172u)
        return gr_us_nested_rows_step(bus,cpu,cycles,entry_sp);
    if(!jp && cpu->pc>=0x44f7u && cpu->pc<=0x4500u)
        return gr_us_nested_mapper_step(bus,cpu,cycles,entry_sp);
    if(!jp && cpu->pc>=0xa132u && cpu->pc<=0xa153u)
        return gr_us_nested_glyph_address_step(bus,cpu,cycles,entry_sp);
    if((cpu->pc>=address && cpu->pc<(uint16_t)(address+(jp?104u:109u))) ||
       (cpu->pc>=helper && cpu->pc<helper+14u))
        return theron_v1_collision_glyph_address_step(bus,cpu,cycles,jp,glyph_sp);
    if(cpu->pc>=mapper && cpu->pc<=mapper+(jp?8u:18u)) {
        /* The far gateway owns its JSR. Leave it unexecuted here. */
        if(cpu->pc==mapper+3u) return false;
        return theron_v1_collision_glyph_mapper_step(bus,cpu,cycles,jp,glyph_sp);
    }
    return gr_extra_glyph_step(bus,cpu,cycles,jp,entry_sp);
}
typedef struct { TheronV1SceneColdMappedBus *bus; bool failed; } StartupBus;
static uint8_t startup_read(void *ctx,uint16_t address)
{
    StartupBus *b=ctx; uint8_t v=0;
    if (!theron_v1_scene_cold_bus_read(b->bus,address,&v)) b->failed=true;
    return v;
}
static void startup_write(void *ctx,uint16_t address,uint8_t v)
{
    StartupBus *b=ctx;
    if (!theron_v1_scene_cold_bus_write(b->bus,address,v)) b->failed=true;
}
static TheronV1SystemIrq1Cpu startup_cpu(TheronV1ColdCpu c)
{
    return (TheronV1SystemIrq1Cpu){.core={c.pc,c.p,c.sp},.a=c.a,.x=c.x,.y=c.y};
}
static TheronV1ColdCpu startup_cold(TheronV1SystemIrq1Cpu c)
{
    return (TheronV1ColdCpu){c.core.pc,c.a,c.x,c.y,c.core.p,c.core.sp};
}
static void startup_nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{ c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static uint16_t startup_stack(uint8_t sp,unsigned n)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+n)); }

/* The selected scene resumes with its gateway frame, without the
 * additional reference return used by the general scene entry. */
static bool startup_selected_tail_frame(TheronV1SceneColdMappedBus *bus,
    uint8_t sp,bool jp)
{
    const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
        jp?0x04:0x07,0x42,0x3f,0x40};
    uint8_t v;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(bus,startup_stack(sp,i+1u),&v) ||
            v!=frame[i]) return false;
    return true;
}

static bool startup_jp_eq(TheronV1SceneColdMappedBus *bus,uint16_t addr,uint8_t v)
{
    uint8_t actual;
    return theron_v1_scene_cold_bus_read(bus,addr,&actual) && actual==v;
}

static bool startup_jp_stack_word(TheronV1SceneColdMappedBus *bus,uint16_t addr,uint16_t v)
{
    return startup_jp_eq(bus,addr,(uint8_t)v) &&
        startup_jp_eq(bus,(uint16_t)(addr+1u),(uint8_t)(v>>8));
}

static bool startup_ba_vertical_owns(TheronV1SceneColdMappedBus *bus,const TheronV1ColdCpu *c)
{
    bool next=theron_v1_startup_4e2c_next_pixel_frame(bus);
    if (!c || (!theron_v1_startup_4e2c_pixel_frame(bus) && !next)) return false;
    /* The second outline retains the same caller stack four bytes lower. */
    unsigned shift=next?4u:0u;
    /* The direct $4A93 bitmap retains bank $6A and raw $4AA5.
     * Its second rectangle uses $BA85 below the horizontal writer. */
    bool direct=bus->mpr[6]==0x6au &&
        startup_jp_stack_word(bus,0x21e8u,0x4aa5u);
    bool outer=startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xbaa1) ||
               startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xbab0);
    if (c->sp==(uint8_t)(0xe6u-shift) && c->pc>=0xba86 && c->pc<=0xbab2) return true;
    if (c->sp==(uint8_t)(0xe7u-shift) && c->pc==0xbab2) return true;
    if (c->sp==(uint8_t)(0xe4u-shift)) {
        if ((c->pc>=0xbabf && c->pc<=0xbae4) ||
            (c->pc>=0xb8b7 && c->pc<=0xb8c2))
            return startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xba93);
        if (c->pc>=0xbb5d && c->pc<=0xbb7d) return outer;
    }
    if (c->sp==(uint8_t)(0xe2u-shift)) {
        if (c->pc>=0xb8df && c->pc<=0xb91f)
            return (startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbac7) &&
                    startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xba93)) ||
                   (startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbb65) && outer);
        if (c->pc>=0xbae5 && c->pc<0xbb5d)
            return startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbace) &&
                   (startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xba93) ||
                    (direct && startup_jp_stack_word(bus,0x21e5u,0xba85)));
        if (c->pc>=0xbb86 && c->pc<0xbb86+55u)
            return startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbb67) && outer;
        if (c->pc>=0xb8a9 && c->pc<=0xb8c2) {
            bool sub=startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xb8f4) ||
                     startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xb908);
            return (startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbae1) &&
                    startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xba93)) ||
                (sub && (startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xba93) ||
                            startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xbac7))) ||
                (startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbb7a) && outer);
        }
    }
    if (c->sp==(uint8_t)(0xe0u-shift)) {
        if (direct && c->pc>=0xb8b7 && c->pc<=0xb8c2 &&
            startup_jp_stack_word(bus,0x21e1u,0xbae1) &&
            startup_jp_stack_word(bus,0x21e5u,0xba85)) return true;
        if (c->pc>=0xba05 && c->pc<=0xba49)
            return startup_jp_stack_word(bus,(uint16_t)(0x21e1u-shift),0xbba7) &&
                startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbb67) && outer;
        if (c->pc>=0xb8a9 && c->pc<=0xb8c2)
            return (startup_jp_stack_word(bus,(uint16_t)(0x21e1u-shift),0xb8f4) ||
                    startup_jp_stack_word(bus,(uint16_t)(0x21e1u-shift),0xb908)) &&
                ((startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbac7) &&
                  startup_jp_stack_word(bus,(uint16_t)(0x21e5u-shift),0xba93)) ||
                 (startup_jp_stack_word(bus,(uint16_t)(0x21e3u-shift),0xbb65) && outer));
    }
    return false;
}
static bool startup_jp_direct_frame(TheronV1SceneColdMappedBus *bus,uint8_t sp)
{
    static const uint8_t frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
        0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    if (!bus || !bus->bound || sp!=0xee || bus->mpr[0]!=0xff ||
        bus->mpr[1]!=0xf8 || bus->mpr[2]!=0x68 || bus->mpr[5]!=0x70 ||
        bus->mpr[6]!=0x6a || bus->mpr[7]!=0 ||
        !startup_jp_eq(bus,0x4036,0x4a)) return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!startup_jp_eq(bus,(uint16_t)(0x21efu+i),frame[i])) return false;
    return true;
}
static bool startup_jp_d13f_frame(TheronV1SceneColdMappedBus *b)
{
    static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
        0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[6]!=0x6c || b->mpr[5]!=0x70 ||
        b->mpr[7]!=0 || !startup_jp_eq(b,0x4036,0x4a)) return false;
    for (unsigned i=0;i<sizeof outer;i++)
        if (!startup_jp_eq(b,(uint16_t)(0x21ef+i),outer[i])) return false;
    return
        startup_jp_stack_word(b,0x21ea,0x4621u) &&
        startup_jp_eq(b,0x21ec,0x6a) &&
        startup_jp_stack_word(b,0x21ed,0xdb30u) &&
        startup_jp_stack_word(b,0xd13f,0x3a20u) &&
        startup_jp_eq(b,0xd141,0x45) &&
        startup_jp_stack_word(b,0xd142,0x8601u) &&
        startup_jp_eq(b,0xd144,0xbb);
}
static bool startup_jp_d13f_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0x3a,0x45,0x01,0x86,0xbb,
        0xbd,0x77,0x29,0x85,0x8a,0xbd,0x7b,0x29,0x85,0x8b,
        0xbd,0x7f,0x29,0x85,0x8c,0xbd,0x83,0x29,0x85,0x8d,
        0xa0,0x72,0x44,0x45};
    if (!cpu || !cycles || (cpu->p&0x28u) || !startup_jp_d13f_frame(b) ||
        cpu->pc<0xd143u || cpu->pc>0xd15bu || cpu->sp!=0xe7u ||
        !startup_jp_stack_word(b,0x21e8,0x4577u)) return false;
    for(unsigned i=0;i<sizeof code;i++)
        if (!startup_jp_eq(b,(uint16_t)(0xd13fu+i),code[i])) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t v;
    switch(c.pc) {
    case 0xd143:
        if (!theron_v1_scene_cold_bus_write(b,0x20bb,c.x)) return false;
        c.pc+=2; n=4; break;
    case 0xd145: case 0xd14a: case 0xd14f: case 0xd154: {
        uint16_t src=(uint16_t)(0x2977u+4u*((c.pc-0xd145u)/5u)+c.x);
        if (!theron_v1_scene_cold_bus_read(b,src,&c.a)) return false;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
        c.pc+=3; n=5; break;
    }
    case 0xd148: case 0xd14d: case 0xd152: case 0xd157:
        v=code[c.pc-0xd13fu+1u];
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|v),c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0xd159:
        c.y=0x72; c.p=(uint8_t)((c.p&~0x82u)|(c.y&0x80u)|(c.y?0u:2u));
        c.pc+=2; n=2; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool startup_jp_d1a6_frame(TheronV1SceneColdMappedBus *b)
{
    return startup_jp_d13f_frame(b) &&
        startup_jp_stack_word(b,0x21e6,0xd15cu) &&
        startup_jp_stack_word(b,0x21e8,0x4577u) &&
        startup_jp_stack_word(b,0xd1a6,0x3a20u) &&
        startup_jp_stack_word(b,0xd1a8,0x0245u);
}
static bool startup_jp_d1a6_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x0a,0x0a,0x0a,0x0a,0x09,0x01,0x85,0x09};
    if (!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe3u ||
        !startup_jp_d1a6_frame(b) ||
        !startup_jp_stack_word(b,0x21e4,0x4577u)) return false;
    for(unsigned i=0;i<sizeof code;i++)
        if (!startup_jp_eq(b,(uint16_t)(0xd1aau+i),code[i])) return false;
    TheronV1ColdCpu c=*cpu;
    if(c.pc>=0xd1aau && c.pc<=0xd1adu) {
        uint8_t old=c.a; c.a=(uint8_t)(old<<1u);
        c.p=(uint8_t)((c.p&~0x83u)|(old>>7u)|(c.a&0x80u)|(c.a?0u:2u));
        ++c.pc; *cycles=2;
    } else if(c.pc==0xd1aeu) {
        c.a|=1u; c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u));
        c.pc+=2; *cycles=2;
    } else if(c.pc==0xd1b0u) {
        if(!theron_v1_scene_cold_bus_write(b,0x2009,c.a)) return false;
        c.pc+=2; *cycles=4;
    } else return false;
    *cpu=c; return true;
}

/* The JP rectangle patches its local operands before copying the two
 * main-RAM bytes. The next hardware JSR remains a separate handoff. */
static bool startup_jp_d1b2_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x8c,0xec,0xd1,0x8c,0xd2,0xd1,0x8a,
        0x8d,0xeb,0xd1,0x18,0x69,0x12,0x8d,0xd1,0xd1,
        0x73,0x8c,0x20,0xba,0x20,0x02,0x00,0x20,0xbf,0x43};
    if (!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe3u ||
        !startup_jp_d1a6_frame(b) ||
        !startup_jp_stack_word(b,0x21e4,0x4577u)) return false;
    for(unsigned i=0;i<sizeof code;i++)
        if (!startup_jp_eq(b,(uint16_t)(0xd1b2u+i),code[i])) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(c.pc) {
    case 0xd1b2: case 0xd1b5:
        if(!theron_v1_scene_cold_bus_write(b,c.pc==0xd1b2?0xd1ec:0xd1d2,c.y))
            return false;
        c.pc+=3; n=5; break;
    case 0xd1b8:
        c.a=c.x; c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
        ++c.pc; n=2; break;
    case 0xd1b9: case 0xd1bf:
        if(!theron_v1_scene_cold_bus_write(b,c.pc==0xd1b9?0xd1eb:0xd1d1,c.a))
            return false;
        c.pc+=3; n=5; break;
    case 0xd1bc: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xd1bd: {
        uint8_t old=c.a; unsigned sum=(unsigned)old+0x12u+(c.p&1u);
        c.a=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0xc3u)|(sum>255u?1u:0u)|
            ((~(old^0x12u)&(old^c.a)&0x80u)?0x40u:0u)|
            (c.a&0x80u)|(c.a?0u:2u));
        c.pc+=2; n=2; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool startup_jp_display_wrapper_frame(TheronV1SceneColdMappedBus *b);

/* The selected display's outer far call returns directly to $4204.
 * It shares the decimal helper with the deeper $DB30 scene frame. */
static bool startup_jp_display_divide_frame(TheronV1SceneColdMappedBus *b)
{
    static const uint8_t outer[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && (b->mpr[5]==0x70 || b->mpr[5]==0x71) &&
        b->mpr[6]==0x6c && b->mpr[7]==0 && startup_jp_eq(b,0x4036,0x4a) &&
        startup_jp_stack_word(b,0x21e2,0xd1cdu) &&
        startup_jp_stack_word(b,0x21e4,0x4577u) &&
        startup_jp_stack_word(b,0x21e6,0xd15cu) &&
        gr_code(b,0x21e8,outer,sizeof outer);
}

static bool startup_jp_display_divide_frame(TheronV1SceneColdMappedBus *b);
/* The selected scene's second nested far call retains the outer
 * $D5C7 frame. depth counts temporary bytes above the far frame. */
static bool selected_display_frame(TheronV1SceneColdMappedBus *b,bool jp,
    uint8_t sp,unsigned depth)
{
    const uint8_t frame[]={jp?0x21:0x27,0x46,0x6e,0x57,0xd6,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
    uint8_t v;
    if (!b || !b->bound || b->mpr[2]!=0x68 || b->mpr[6]!=0x6c) return false;
    /* The post-reverse coordinate display calls $D0EA directly.
     * Its JSR and reverse gateway remain above the selected outer frame. */
    uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp+depth+1u));
    if (!jp && gr_word(b,at,0xd1e7u) && lus_ninth_post_frame(b) &&
        gr_word(b,(uint16_t)(at+2u),0xd1cdu) &&
        gr_word(b,(uint16_t)(at+4u),0x457du) &&
        (gr_word(b,(uint16_t)(at+6u),0xd184u) ||
         gr_word(b,(uint16_t)(at+6u),0xd19eu)) &&
        gr_code(b,0xd1ccu,(const uint8_t[]){0x44,0x17,0x20,0x60,0x5e},5) &&
        gr_code(b,0xd1e5u,(const uint8_t[]){0x20,0xea,0xd0},3))
        return true;
    if (jp && gr_word(b,at,0xd1e7u)) {
        /* The second live coordinate calls directly from $D1E5
         * after the local BSR frame has been consumed. */
        if (gr_jp_selected_live_caller(b) && gr_word(b,at,0xd1e7u) &&
            gr_word(b,(uint16_t)(at+2u),0x4577u) &&
            (gr_word(b,(uint16_t)(at+4u),0xd184u) ||
             gr_word(b,(uint16_t)(at+4u),0xd19eu))) return true;
        /* The second selected coordinate reaches $D0EA through a
         * local BSR, leaving $D1CD above the inline gateway frame.
         * The enclosing BSR can be either $D184 or $D19E. */
        if (gr_jp_selected_post_reverse_frame(b) &&
            gr_word(b,(uint16_t)(at+2u),0xd1cdu) &&
            gr_word(b,(uint16_t)(at+4u),0x4577u) &&
            (gr_word(b,(uint16_t)(at+6u),0xd184u) ||
             gr_word(b,(uint16_t)(at+6u),0xd19eu)) &&
            gr_code(b,0xd1ccu,(const uint8_t[]){0x44,0x17},2) &&
            gr_code(b,0xd1e5u,(const uint8_t[]){0x20,0xea,0xd0},3))
            return true;
        return gr_jp_selected_post_reverse_frame(b) &&
            gr_word(b,(uint16_t)(at+2u),0x4577u) &&
            gr_word(b,(uint16_t)(at+4u),0xd15cu) &&
            gr_word(b,(uint16_t)(at+6u),0x4577u) &&
            gr_code(b,0xd1e5u,(const uint8_t[]){0x20,0xea,0xd0},3);
    }
    for(unsigned i=0;i<sizeof frame;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|
            (uint8_t)(sp+depth+i+1u)),&v) || v!=frame[i]) return false;
    return true;
}
static bool selected_display_divide_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
    /* The selected US rectangle has a local BSR below the display
     * return. The divide's JSR and optional PHY sit above that return. */
    if (!jp && lus_ninth_post_frame(b)) {
        bool temp=c->pc>=0x5a90u && c->pc<=0x5aabu;
        uint8_t d=temp?1u:0u;
        uint16_t at=(uint16_t)(0x2100u|(uint8_t)(c->sp+d+1u));
        return gr_word(b,at,0xd12cu) &&
            selected_display_frame(b,false,c->sp,3u+d) &&
            gr_code(b,0xd12au,(const uint8_t[]){0x20,0x76,0x5a},3);
    }
    bool temporary=jp ? (c->pc>=0x5a8eu && c->pc<=0x5aa9u) :
                         (c->pc>=0x5a90u && c->pc<=0x5aabu);
    unsigned d=temporary?1u:0u; uint8_t lo,hi;
    return selected_display_frame(b,jp,c->sp,3u+d) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+d+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+d+2u)),&hi) &&
        (lo|((unsigned)hi<<8))==0xd12cu && startup_jp_eq(b,0xd12a,jp?0x20:0x20) &&
        startup_jp_eq(b,0xd12b,jp?0x74:0x76) && startup_jp_eq(b,0xd12c,0x5a);
}
/* $5A74 is distinct from the $5ABD divider. Execute its actual
 * instructions, including the temporary PHY/PLY stack slot. */
static inline bool startup_jp_display_divide_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool selected)
{
    static const uint8_t code[]={0xc9, 0x00, 0xf0, 0x42, 0x84, 0x0d, 0xa0, 0xff, 0x84, 0x13, 0xc2, 0xc5, 0x0d, 0x90, 0x02, 0xd0, 0x06, 0xc8, 0x0a, 0x06, 0x13, 0x80, 0xf4, 0x85, 0x11, 0x5a, 0x98, 0x18, 0x69, 0x08, 0xa8, 0xa5, 0x0d, 0x22, 0x0a, 0x22, 0x2a, 0xb0, 0x04, 0xc5, 0x11, 0x90, 0x03, 0xe5, 0x11, 0xe8, 0x88, 0xd0, 0xf0, 0x85, 0x0d, 0x25, 0x13, 0x7a, 0xf0, 0x04, 0x4a, 0x88, 0xd0, 0xfc, 0x85, 0x0b, 0xa5, 0x13, 0x49, 0xff, 0x25, 0x0d, 0xa8, 0x60, 0xaa, 0xa8, 0x60};
    if (!cpu || !cycles || (cpu->p&0x28u)) return false;
    bool post_reverse=selected && gr_jp_selected_post_reverse_divide(b,cpu);
    if (selected) {
        if (!post_reverse && !selected_display_divide_frame(b,cpu,true)) return false;
    } else if ((!startup_jp_d1a6_frame(b) && !startup_jp_display_divide_frame(b)) ||
        !startup_jp_stack_word(b,0x21dd,0xd12cu) ||
        !startup_jp_stack_word(b,0x21e0,0xd1e7u) ||
        !startup_jp_stack_word(b,0x21e2,0xd1cdu) ||
        !startup_jp_stack_word(b,0x21e4,0x4577u) ||
        !startup_jp_stack_word(b,0xd12a,0x7420u) ||
        !startup_jp_eq(b,0xd12c,0x5a)) return false;
    unsigned off=(uint16_t)(cpu->pc-0x5a74u);
    switch(off) { case 0x00u: case 0x02u: case 0x04u: case 0x06u: case 0x08u: case 0x0au: case 0x0bu: case 0x0du: case 0x0fu: case 0x11u: case 0x12u: case 0x13u: case 0x15u: case 0x17u: case 0x19u: case 0x1au: case 0x1bu: case 0x1cu: case 0x1eu: case 0x1fu: case 0x21u: case 0x22u: case 0x23u: case 0x24u: case 0x25u: case 0x27u: case 0x29u: case 0x2bu: case 0x2du: case 0x2eu: case 0x2fu: case 0x31u: case 0x33u: case 0x35u: case 0x36u: case 0x38u: case 0x39u: case 0x3au: case 0x3cu: case 0x3eu: case 0x40u: case 0x42u: case 0x44u: case 0x45u: case 0x46u: case 0x47u: case 0x48u: break; default: return false; }
    uint8_t sp=cpu->pc>=0x5a8eu && cpu->pc<=0x5aa9u?0xdbu:0xdcu;
    if((!selected && cpu->sp!=sp) || !gr_code(b,cpu->pc,code+off,(code[off]==0xc2 || code[off]==0xc8 || code[off]==0x0a || code[off]==0x5a || code[off]==0x98 || code[off]==0x18 || code[off]==0xa8 || code[off]==0x22 || code[off]==0x2a || code[off]==0xe8 || code[off]==0x88 || code[off]==0x7a || code[off]==0x4a || code[off]==0x60 || code[off]==0xaa ? 1u : 2u))) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=2; uint8_t v=0,lo=0,hi=0;
    uint8_t op=code[off], arg=off+1u<sizeof code?code[off+1u]:0;
#define R(dst) do { if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|arg),&(dst))) return false; } while(0)
#define W(val) do { if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|arg),(val))) return false; } while(0)
    switch(op) {
    case 0xc9: c.p=(uint8_t)((c.p&~1u)|(c.a>=arg?1u:0u)); gr_nz(&c,(uint8_t)(c.a-arg)); c.pc+=2; break;
    case 0xf0: case 0x90: case 0xd0: case 0xb0: case 0x80: {
        bool take=op==0x80 || (op==0xf0?!!(c.p&2u):op==0xd0?!(c.p&2u):
                  op==0x90?!(c.p&1u):!!(c.p&1u));
        c.pc+=2; if(take) c.pc=(uint16_t)(c.pc+(int8_t)arg);
        n=take?4:2; break;
    }
    case 0x84: W(c.y); c.pc+=2; n=4; break;
    case 0x85: W(c.a); c.pc+=2; n=4; break;
    case 0xa0: c.y=arg; gr_nz(&c,c.y); c.pc+=2; break;
    case 0xc2: c.y=0; ++c.pc; break;
    case 0xc5: R(v); c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); gr_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
    case 0xc8: ++c.y; gr_nz(&c,c.y); ++c.pc; break;
    case 0x0a: case 0x2a: {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|(op==0x2a?carry:0u)); gr_nz(&c,c.a); ++c.pc; break;
    }
    case 0x06: R(v); c.p=(uint8_t)((c.p&~1u)|(v>>7)); v<<=1;
        W(v); gr_nz(&c,v); c.pc+=2; n=6; break;
    case 0x5a: if(!gr_push(b,&c,c.y)) return false; ++c.pc; n=3; break;
    case 0x7a: if(!gr_pop(b,&c,&c.y)) return false; gr_nz(&c,c.y); ++c.pc; n=4; break;
    case 0x98: c.a=c.y; gr_nz(&c,c.a); ++c.pc; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; break;
    case 0x69: gr_adc(&c,arg); c.pc+=2; break;
    case 0xa8: c.y=c.a; gr_nz(&c,c.y); ++c.pc; break;
    case 0xa5: R(c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x22: v=c.a; c.a=c.x; c.x=v; ++c.pc; n=3; break;
    case 0xe5: {
        R(v); uint8_t old=c.a; unsigned borrow=(c.p&1u)?0u:1u;
        c.a=(uint8_t)(old-v-borrow);
        c.p=(uint8_t)((c.p&~0x41u)|((unsigned)old>=(unsigned)v+borrow?1u:0u)|
            (((old^v)&(old^c.a)&0x80u)?0x40u:0u));
        gr_nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xe8: ++c.x; gr_nz(&c,c.x); ++c.pc; break;
    case 0x88: --c.y; gr_nz(&c,c.y); ++c.pc; break;
    case 0x25: R(v); c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; gr_nz(&c,c.a); ++c.pc; break;
    case 0x49: c.a^=arg; gr_nz(&c,c.a); c.pc+=2; break;
    case 0xaa: c.x=c.a; gr_nz(&c,c.x); ++c.pc; break;
    case 0x60: if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
        { uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
          if(post_reverse ? (raw!=0xd16au && raw!=0xd17cu) : raw!=0xd12cu) return false;
          c.pc=(uint16_t)(raw+1u); n=7; } break;
    default: return false;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return true;
}

/* The second display retains the outer caller at $21E4, with the
 * $D1E7 return immediately above it while the decimal helper runs. */
static bool startup_us_second_divide_frame(TheronV1SceneColdMappedBus *b)
{
 return lus_second_finish_outer(b) && b->mpr[5]==0x70u &&
  startup_jp_stack_word(b,0x21e2,0xd1e7u) &&
  startup_jp_stack_word(b,0xd12a,0x7620u) && startup_jp_eq(b,0xd12c,0x5a);
}
/* Both coordinate divides retain their own live return above the
 * enclosing selected-display frame. */
/* The third display uses the same decimal helper with its own
 * selected BSR below the $457D frame. */
static bool startup_us_third_divide_frame(TheronV1SceneColdMappedBus *b)
{
 return lus_third_finish_outer(b) && b->mpr[5]==0x70u &&
  startup_jp_stack_word(b,0x21e2,0xd1e7u) &&
  startup_jp_stack_word(b,0x21df,0xd12cu) &&
  startup_jp_stack_word(b,0xd12a,0x7620u) && startup_jp_eq(b,0xd12c,0x5a);
}
static bool startup_us_post_divide_frame(TheronV1SceneColdMappedBus *b)
{
 return lus_second_post_frame(b) &&
  ((startup_jp_stack_word(b,0x21e6,0xd16au) &&
    startup_jp_stack_word(b,0xd168,0x7620u) && startup_jp_eq(b,0xd16a,0x5a)) ||
   (startup_jp_stack_word(b,0x21e6,0xd17cu) &&
    startup_jp_stack_word(b,0xd17a,0x7620u) && startup_jp_eq(b,0xd17c,0x5a)));
}
static bool startup_us_display_divide_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[5]==0x70 && lusdt_frame(b,false) &&
  startup_jp_stack_word(b,0x21e0,0xd1e7) &&
  startup_jp_stack_word(b,0x21e2,0xd1cd) &&
  startup_jp_stack_word(b,0x21e4,0x457d) &&
  startup_jp_stack_word(b,0x21e6,0xd15c) &&
  (gr_code(b,0x21e8,outer,sizeof outer) ||
   (startup_jp_stack_word(b,0x21e8,0x457du) &&
    startup_jp_stack_word(b,0x21ea,0x4627u) &&
    startup_jp_eq(b,0x21ec,0x6au) && startup_jp_stack_word(b,0x21ed,0xdb43u)));
}
static inline bool startup_us_display_divide_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool selected)
{
    static const uint8_t code[]={0xc9, 0x00, 0xf0, 0x42, 0x84, 0x0d, 0xa0, 0xff, 0x84, 0x13, 0xc2, 0xc5, 0x0d, 0x90, 0x02, 0xd0, 0x06, 0xc8, 0x0a, 0x06, 0x13, 0x80, 0xf4, 0x85, 0x11, 0x5a, 0x98, 0x18, 0x69, 0x08, 0xa8, 0xa5, 0x0d, 0x22, 0x0a, 0x22, 0x2a, 0xb0, 0x04, 0xc5, 0x11, 0x90, 0x03, 0xe5, 0x11, 0xe8, 0x88, 0xd0, 0xf0, 0x85, 0x0d, 0x25, 0x13, 0x7a, 0xf0, 0x04, 0x4a, 0x88, 0xd0, 0xfc, 0x85, 0x0b, 0xa5, 0x13, 0x49, 0xff, 0x25, 0x0d, 0xa8, 0x60, 0xaa, 0xa8, 0x60};
    if (!cpu || !cycles || (cpu->p&0x28u)) return false;
    bool post= !selected && startup_us_post_divide_frame(b);
    if (selected) {
        if (!selected_display_divide_frame(b,cpu,false)) return false;
    } else if (post) {
        /* The caller return is checked by startup_us_post_divide_frame. */
    } else if (startup_us_third_divide_frame(b)) {
        /* The complete live frame includes the $D12C return. */
    } else if (startup_us_second_divide_frame(b)) {
        if (!startup_jp_stack_word(b,0x21df,0xd12cu)) return false;
    } else if (!startup_us_display_divide_frame(b) ||
        !startup_jp_stack_word(b,0x21dd,0xd12cu) ||
        !startup_jp_stack_word(b,0x21e0,0xd1e7u) ||
        !startup_jp_stack_word(b,0x21e2,0xd1cdu) ||
        !startup_jp_stack_word(b,0x21e4,0x457du) ||
        !startup_jp_stack_word(b,0xd12a,0x7620u) ||
        !startup_jp_eq(b,0xd12c,0x5a)) return false;
    unsigned off=(uint16_t)(cpu->pc-0x5a76u);
    switch(off) { case 0x00u: case 0x02u: case 0x04u: case 0x06u: case 0x08u: case 0x0au: case 0x0bu: case 0x0du: case 0x0fu: case 0x11u: case 0x12u: case 0x13u: case 0x15u: case 0x17u: case 0x19u: case 0x1au: case 0x1bu: case 0x1cu: case 0x1eu: case 0x1fu: case 0x21u: case 0x22u: case 0x23u: case 0x24u: case 0x25u: case 0x27u: case 0x29u: case 0x2bu: case 0x2du: case 0x2eu: case 0x2fu: case 0x31u: case 0x33u: case 0x35u: case 0x36u: case 0x38u: case 0x39u: case 0x3au: case 0x3cu: case 0x3eu: case 0x40u: case 0x42u: case 0x44u: case 0x45u: case 0x46u: case 0x47u: case 0x48u: break; default: return false; }
    uint8_t sp=cpu->pc>=0x5a90u && cpu->pc<=0x5aabu?0xdbu:0xdcu;
    if(post) sp=(uint8_t)(sp+9u);
    else if(!selected && startup_us_third_divide_frame(b)) sp=(uint8_t)(sp+2u);
    else if(!selected && startup_us_second_divide_frame(b)) sp=(uint8_t)(sp+2u);
    if((!selected && cpu->sp!=sp) || !gr_code(b,cpu->pc,code+off,(code[off]==0xc2 || code[off]==0xc8 || code[off]==0x0a || code[off]==0x5a || code[off]==0x98 || code[off]==0x18 || code[off]==0xa8 || code[off]==0x22 || code[off]==0x2a || code[off]==0xe8 || code[off]==0x88 || code[off]==0x7a || code[off]==0x4a || code[off]==0x60 || code[off]==0xaa ? 1u : 2u))) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=2; uint8_t v=0,lo=0,hi=0;
    uint8_t op=code[off], arg=off+1u<sizeof code?code[off+1u]:0;
#define R(dst) do { if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|arg),&(dst))) return false; } while(0)
#define W(val) do { if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|arg),(val))) return false; } while(0)
    switch(op) {
    case 0xc9: c.p=(uint8_t)((c.p&~1u)|(c.a>=arg?1u:0u)); gr_nz(&c,(uint8_t)(c.a-arg)); c.pc+=2; break;
    case 0xf0: case 0x90: case 0xd0: case 0xb0: case 0x80: {
        bool take=op==0x80 || (op==0xf0?!!(c.p&2u):op==0xd0?!(c.p&2u):
                  op==0x90?!(c.p&1u):!!(c.p&1u));
        c.pc+=2; if(take) c.pc=(uint16_t)(c.pc+(int8_t)arg);
        n=take?4:2; break;
    }
    case 0x84: W(c.y); c.pc+=2; n=4; break;
    case 0x85: W(c.a); c.pc+=2; n=4; break;
    case 0xa0: c.y=arg; gr_nz(&c,c.y); c.pc+=2; break;
    case 0xc2: c.y=0; ++c.pc; break;
    case 0xc5: R(v); c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); gr_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
    case 0xc8: ++c.y; gr_nz(&c,c.y); ++c.pc; break;
    case 0x0a: case 0x2a: {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|(op==0x2a?carry:0u)); gr_nz(&c,c.a); ++c.pc; break;
    }
    case 0x06: R(v); c.p=(uint8_t)((c.p&~1u)|(v>>7)); v<<=1;
        W(v); gr_nz(&c,v); c.pc+=2; n=6; break;
    case 0x5a: if(!gr_push(b,&c,c.y)) return false; ++c.pc; n=3; break;
    case 0x7a: if(!gr_pop(b,&c,&c.y)) return false; gr_nz(&c,c.y); ++c.pc; n=4; break;
    case 0x98: c.a=c.y; gr_nz(&c,c.a); ++c.pc; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; break;
    case 0x69: gr_adc(&c,arg); c.pc+=2; break;
    case 0xa8: c.y=c.a; gr_nz(&c,c.y); ++c.pc; break;
    case 0xa5: R(c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x22: v=c.a; c.a=c.x; c.x=v; ++c.pc; n=3; break;
    case 0xe5: {
        R(v); uint8_t old=c.a; unsigned borrow=(c.p&1u)?0u:1u;
        c.a=(uint8_t)(old-v-borrow);
        c.p=(uint8_t)((c.p&~0x41u)|((unsigned)old>=(unsigned)v+borrow?1u:0u)|
            (((old^v)&(old^c.a)&0x80u)?0x40u:0u));
        gr_nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xe8: ++c.x; gr_nz(&c,c.x); ++c.pc; break;
    case 0x88: --c.y; gr_nz(&c,c.y); ++c.pc; break;
    case 0x25: R(v); c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; gr_nz(&c,c.a); ++c.pc; break;
    case 0x49: c.a^=arg; gr_nz(&c,c.a); c.pc+=2; break;
    case 0xaa: c.x=c.a; gr_nz(&c,c.x); ++c.pc; break;
    case 0x60: if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
        if(post) {
            unsigned ret=lo|((unsigned)hi<<8);
            if(ret!=0xd16au && ret!=0xd17cu) return false;
            c.pc=(uint16_t)(ret+1u);
        } else {
            if((lo|((unsigned)hi<<8))!=0xd12cu) return false;
            c.pc=0xd12du;
        }
        n=7; break;
    default: return false;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return true;
}

static bool startup_jp_display_wrapper_frame(TheronV1SceneColdMappedBus *b);

/* $A47D copies the display cells into the tile buffer. Its enclosing
 * wrapper retains the selected $D1E8 return, distinct from the ground frame. */
/* The second selected wrapper keeps its glyph return two slots above
 * the first wrapper. Each called owner still validates the full frame. */
static uint8_t startup_jp_selected_glyph_sp(TheronV1SceneColdMappedBus *b)
{
    return gr_word(b,0x21dcu,0x5e54u)?0xdbu:0xd9u;
}

static bool startup_jp_display_tile_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
    static const uint8_t code[]={0x73,0x8e,0x20,0x2c,0x2f,0x18,0x00,
        0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,0x95};
    return gr_jp_selected_tile_frame(b,c) ||
        (c && !(c->p&0x28u) && (c->sp==0xd9u ||
        (c->sp==0xd7u && c->pc>=0xa407u && c->pc<=0xa414u)) &&
        startup_jp_display_wrapper_frame(b) && b->mpr[5]==0x71u &&
        startup_jp_stack_word(b,0x21da,0x5e51u) &&
        startup_jp_eq(b,0x21de,b->mpr[4]) && startup_jp_eq(b,0x21df,0x70u) &&
        startup_jp_stack_word(b,0x2003,0x5e3du) &&
        gr_code(b,0xa47d,code,sizeof code));
}
static bool startup_jp_display_tile_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !startup_jp_display_tile_frame(b,cpu)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n;
    switch(c.pc) {
    case 0xa484: case 0xa486:
        if(!theron_v1_scene_cold_bus_write(b,c.pc==0xa484u?0x209d:0x209e,
            c.pc==0xa484u?c.x:c.y)) return false;
        c.pc+=2; n=4; break;
    case 0xa488:
        if(!theron_v1_scene_cold_bus_read(b,0x2007,&c.a)) return false;
        gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xa48a: c.pc=0xa421; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The JP display wrapper consumes the descriptor after $D1E8.
 * The inline helper rewrites both return words before the mapper call. */
static bool startup_jp_display_wrapper_frame(TheronV1SceneColdMappedBus *b)
{
    static const uint8_t outer[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
        0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,
        0x69,0x04,0x42,0x3f,0x40};
    return startup_jp_display_divide_frame(b) ||
        (b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && (b->mpr[5]==0x70 || b->mpr[5]==0x71) &&
        b->mpr[6]==0x6c && b->mpr[7]==0 && startup_jp_eq(b,0x4036,0x4a) &&
        startup_jp_stack_word(b,0x21e2,0xd1cdu) &&
        startup_jp_stack_word(b,0x21e4,0x4577u) &&
        startup_jp_stack_word(b,0x21e6,0xd15cu) &&
        gr_code(b,0x21e8,outer,sizeof outer));
}
static bool startup_jp_display_wrapper_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t wrapper[]={0x20,0x81,0x59,0x43,0x20,0x48,0xa9,0x09,
        0x20,0xfb,0x44,0x43,0x10,0x48,0xad,0x73,0x28,0x48,0xa5,0x9f,
        0x48,0x20,0x7d,0xa4};
    static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
        0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
        0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
    if(!cpu || !cycles || (cpu->p&0x28u) || !startup_jp_display_wrapper_frame(b) ||
        !gr_code(b,0x5e3a,wrapper,sizeof wrapper) ||
        !gr_code(b,0x5981,helper,sizeof helper) ||
        !gr_code(b,0x44fb,mapper,sizeof mapper)) return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t pc=c.pc; unsigned n=0; uint8_t lo,hi,v,sp;
    if(pc==0x5e3a) {
        if(c.sp!=0xdf || b->mpr[5]!=0x70 ||
            !startup_jp_stack_word(b,0x21e0,0xd1eau) ||
            !gr_jsr(b,&c,0x5981)) return false;
        n=7;
    } else if(pc>=0x5981 && pc<=0x59a2) {
        sp=pc==0x5981?0xddu:pc==0x5982?0xdeu:
            pc<=0x598fu?0xdfu:pc<=0x5992u?0xe0u:
            pc<=0x5995u?0xe1u:pc==0x5996u?0xe0u:0xdfu;
        if(c.sp!=sp || b->mpr[5]!=0x70 ||
            (pc==0x5981 && !startup_jp_stack_word(b,0x21de,0x5e3cu))) return false;
        switch(pc) {
        case 0x5981: case 0x5982:
            if(!gr_pop(b,&c,pc==0x5981?&c.x:&c.y)) return false;
            gr_nz(&c,pc==0x5981?c.x:c.y); ++c.pc; n=4; break;
        case 0x5983: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
        case 0x5984: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
        case 0x5986: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
        case 0x5987: case 0x5989:
            if(!theron_v1_scene_cold_bus_write(b,pc==0x5987?0x2003:0x2004,
                pc==0x5987?c.x:c.y)) return false;
            c.pc+=2; n=4; break;
        case 0x598b: case 0x598d:
            if(!theron_v1_scene_cold_bus_read(b,pc==0x598b?0x2001:0x2002,
                pc==0x598b?&c.x:&c.y)) return false;
            gr_nz(&c,pc==0x598b?c.x:c.y); c.pc+=2; n=4; break;
        case 0x598f: case 0x5992:
            if(!gr_pop(b,&c,&c.a)) return false;
            gr_nz(&c,c.a); ++c.pc; n=4; break;
        case 0x5990: case 0x5993:
            if(!theron_v1_scene_cold_bus_write(b,pc==0x5990?0x2001:0x2002,c.a))
                return false;
            c.pc+=2; n=4; break;
        case 0x5995: case 0x5996:
            if(!gr_push(b,&c,pc==0x5995?c.y:c.x)) return false;
            ++c.pc; n=3; break;
        case 0x5997: c.y=1; gr_nz(&c,c.y); c.pc+=2; n=2; break;
        case 0x5999: case 0x599d:
            if(!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x2002,&hi) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a))
                return false;
            gr_nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x599b: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
        case 0x599c: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
        case 0x599f: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
        case 0x59a0:
            if(!startup_jp_stack_word(b,0x2003,0x5e3du)) return false;
            c.pc=0x5e3d; n=7; break;
        default: return false;
        }
    } else if(pc>=0x44fb && pc<=0x4504) {
        unsigned d=pc-0x44fb;
        sp=d==0?0xdcu:d==1?0xdbu:d<=7?0xdau:d==8?0xdbu:0xdcu;
        if(c.sp!=sp || !startup_jp_stack_word(b,0x21dd,0x5e44u) ||
            b->mpr[5]!=(d>=7?0x71:0x70)) return false;
        switch(d) {
        case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
            ++c.pc; n=3; break;
        case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: if(!theron_v1_scene_cold_bus_read(b,0x2000,&v)) return false;
            gr_adc(&c,v); c.pc+=2; n=4; break;
        case 5: if(c.a!=0x71 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a))
                return false;
            c.pc+=2; n=5; break;
        case 7: if(!gr_pop(b,&c,&c.a)) return false;
            gr_nz(&c,c.a); ++c.pc; n=4; break;
        case 8: if(!gr_pop(b,&c,&c.p)) return false;
            c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9:
            if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
                (lo|((unsigned)hi<<8))!=0x5e44u) return false;
            c.pc=0x5e45; n=7; break;
        default: return false;
        }
    } else if(pc>=0x5e3d && pc<=0x5e4f) {
        sp=pc<=0x5e3f?0xdfu:pc<=0x5e47?0xdeu:
            pc<=0x5e4bu?0xddu:pc<=0x5e4eu?0xdcu:0xdbu;
        /* The helper saves the previous $2001/$2002 on the stack;
         * $2003/$2004 holds the adjusted wrapper continuation. */
        if(c.sp!=sp || !startup_jp_stack_word(b,0x2003,0x5e3du) ||
            b->mpr[5]!=(pc<=0x5e42?0x70:0x71)) return false;
        switch(pc) {
        case 0x5e3d: case 0x5e45:
            c.a=b->mpr[pc==0x5e3d?5:4]; c.pc+=2; n=4; break;
        case 0x5e3f: case 0x5e47: case 0x5e4b: case 0x5e4e:
            if(!gr_push(b,&c,c.a)) return false;
            ++c.pc; n=3; break;
        case 0x5e40: c.a=9; gr_nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5e42: if(!gr_jsr(b,&c,0x44fb)) return false; n=7; break;
        case 0x5e48: case 0x5e4c:
            if(!theron_v1_scene_cold_bus_read(b,pc==0x5e48?0x2873:0x209f,&c.a))
                return false;
            gr_nz(&c,c.a); c.pc+=pc==0x5e48?3u:2u; n=pc==0x5e48?5:4; break;
        case 0x5e4f: if(!gr_jsr(b,&c,0xa47d)) return false; n=7; break;
        default: return false;
        }
    } else return false;
    *cpu=c; *cycles=n; return true;
}

/* $D0EA prepares the five display cells and bounds the live 16-bit
 * value before the decimal helper. Stop before its JSR. */
static bool startup_jp_d0ea_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool selected)
{
    static const uint8_t code[]={0xa9,0x20,0x8d,0xf3,0x27,0x8d,0xf4,0x27,0x8d,0xf5,0x27,0x8d,0xf6,0x27,0x9c,0xf7,0x27,0xa2,0x03,0xa9,0x0f,0xc5,0x8a,0xa9,0x27,0xe5,0x8b,0xb0,0x08,0xa9,0x0f,0x85,0x8a,0xa9,0x27,0x85,0x8b,0xa5,0x8a,0x05,0x8b,0xd0,0x08,0xa9,0x30,0x9d,0xf3,0x27,0xca,0x80,0x20,0xa5,0x8a,0x05,0x8b,0xf0,0x1a,0xda,0xa6,0x8a,0xa4,0x8b,0xa9,0x0a,0x20,0x74,0x5a,0x86,0x8a,0x84,0x8b,0xfa,0xa5,0x0b,0x18,0x69,0x30,0x9d,0xf3,0x27,0xca,0x80,0xe0,0xe8,0x60};
    if (!cpu || !cycles || (cpu->p&0x28u)) return false;
    if (selected) {
        unsigned depth=cpu->pc>=0xd124u && cpu->pc<=0xd131u ? 1u:0u;
        if (!selected_display_frame(b,true,cpu->sp,depth)) return false;
    } else if ((!startup_jp_d1a6_frame(b) && !startup_jp_display_divide_frame(b)) ||
        !startup_jp_stack_word(b,0x21e0,0xd1e7u) ||
        !startup_jp_stack_word(b,0x21e2,0xd1cdu) ||
        !startup_jp_stack_word(b,0x21e4,0x4577u)) return false;
    for(unsigned i=0;i<sizeof code;i++)
        if(!startup_jp_eq(b,(uint16_t)(0xd0eau+i),code[i])) return false;
    TheronV1ColdCpu c=*cpu;
    bool saved_x=(c.pc>=0xd124u && c.pc<=0xd131u);
    if(!selected && c.sp!=(saved_x?0xdeu:0xdfu)) return false;
    unsigned n=0;
    uint8_t v;
    switch(c.pc) {
    case 0xd0ea: c.a=0x20; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd0ec: case 0xd0ef: case 0xd0f2: case 0xd0f5: case 0xd0f8: {
        uint16_t dst=(uint16_t)(0x27f3u+(c.pc-0xd0ecu)/3u);
        if(!theron_v1_scene_cold_bus_write(b,dst,c.pc==0xd0f8u?0:c.a)) return false;
        c.pc+=3; n=5; break;
    }
    case 0xd0fb: c.x=3; gr_nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xd0fd: c.a=15; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd0ff: {
        if(!theron_v1_scene_cold_bus_read(b,0x208a,&v)) return false;
        uint8_t diff=(uint8_t)(c.a-v);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); gr_nz(&c,diff);
        c.pc+=2; n=4; break;
    }
    case 0xd101: c.a=0x27; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd103:
        if(!theron_v1_scene_cold_bus_read(b,0x208b,&v)) return false;
        gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
    case 0xd105: c.pc+=(c.p&1u)?10u:2u; n=(c.p&1u)?4:2; break;
    case 0xd107: case 0xd10b:
        c.a=c.pc==0xd107u?15u:0x27u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd109: case 0xd10d:
        if(!theron_v1_scene_cold_bus_write(b,c.pc==0xd109u?0x208a:0x208b,c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0xd10f: case 0xd11d:
        if(!theron_v1_scene_cold_bus_read(b,0x208a,&c.a)) return false;
        gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd111: case 0xd11f:
        if(!theron_v1_scene_cold_bus_read(b,0x208b,&v)) return false;
        c.a|=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd113: c.pc+=(c.p&2u)?2u:10u; n=(c.p&2u)?2:4; break;
    case 0xd115: c.a=0x30; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd117:
        if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x27f3u+c.x),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xd11a: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd11b: c.pc=0xd13d; n=4; break;
    case 0xd121: c.pc+=(c.p&2u)?28u:2u; n=(c.p&2u)?4:2; break;
    case 0xd123: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 0xd124:
        if(!theron_v1_scene_cold_bus_read(b,0x208a,&c.x)) return false;
        gr_nz(&c,c.x); c.pc+=2; n=4; break;
    case 0xd126:
        if(!theron_v1_scene_cold_bus_read(b,0x208b,&c.y)) return false;
        gr_nz(&c,c.y); c.pc+=2; n=4; break;
    case 0xd128: c.a=10; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd12a:
        if(!gr_jsr(b,&c,0x5a74u)) return false;
        n=7; break;
    case 0xd12d: case 0xd12f:
        if(!theron_v1_scene_cold_bus_write(b,c.pc==0xd12du?0x208a:0x208b,
                c.pc==0xd12du?c.x:c.y)) return false;
        c.pc+=2; n=4; break;
    case 0xd131:
        if(!gr_pop(b,&c,&c.x)) return false;
        gr_nz(&c,c.x); ++c.pc; n=4; break;
    case 0xd132:
        if(!theron_v1_scene_cold_bus_read(b,0x200b,&c.a)) return false;
        gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd134: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xd135: gr_adc(&c,0x30); c.pc+=2; n=2; break;
    case 0xd137:
        if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x27f3u+c.x),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xd13a: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd13b: c.pc=0xd11d; n=4; break;
    case 0xd13d: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd13e: {
        uint8_t lo,hi;
        if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
            (lo|((unsigned)hi<<8))!=(selected ?
                ((gr_jp_selected_post_reverse_frame(b) || gr_jp_selected_live_caller(b)) && gr_code(b,0xd1e5u,
                 (const uint8_t[]){0x20,0xea,0xd0},3) ? 0xd1e7u : 0x4621u) :
                0xd1e7u))
            return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool startup_us_d0ea_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool selected)
{
    static const uint8_t code[]={0xa9,0x20,0x8d,0xf3,0x27,0x8d,0xf4,0x27,0x8d,0xf5,0x27,0x8d,0xf6,0x27,0x9c,0xf7,0x27,0xa2,0x03,0xa9,0x0f,0xc5,0x8a,0xa9,0x27,0xe5,0x8b,0xb0,0x08,0xa9,0x0f,0x85,0x8a,0xa9,0x27,0x85,0x8b,0xa5,0x8a,0x05,0x8b,0xd0,0x08,0xa9,0x30,0x9d,0xf3,0x27,0xca,0x80,0x20,0xa5,0x8a,0x05,0x8b,0xf0,0x1a,0xda,0xa6,0x8a,0xa4,0x8b,0xa9,0x0a,0x20,0x76,0x5a,0x86,0x8a,0x84,0x8b,0xfa,0xa5,0x0b,0x18,0x69,0x30,0x9d,0xf3,0x27,0xca,0x80,0xe0,0xe8,0x60};
    if (!cpu || !cycles || (cpu->p&0x28u)) return false;
    bool live_finish=lus_live_finish_outer(b) ||
        ((lus_second_finish_outer(b) || lus_third_finish_outer(b)) &&
         startup_jp_stack_word(b,0x21e2,0xd1e7u));
    if (selected) {
        unsigned depth=cpu->pc>=0xd124u && cpu->pc<=0xd131u ? 1u:0u;
        if (!selected_display_frame(b,false,cpu->sp,depth)) return false;
    } else if (live_finish) {
        bool temp=cpu->pc>=0xd124u && cpu->pc<=0xd131u;
        if (b->mpr[5]!=0x70u || cpu->sp!=(temp?0xe0u:0xe1u) ||
            !startup_jp_stack_word(b,0x21e2,0xd1e7u)) return false;
    } else if (!lusdt_frame(b,false) || !startup_jp_stack_word(b,0x21e6,0xd15cu) ||
        !startup_jp_stack_word(b,0x21e0,0xd1e7u) ||
        !startup_jp_stack_word(b,0x21e2,0xd1cdu) ||
        !startup_jp_stack_word(b,0x21e4,0x457du)) return false;
    for(unsigned i=0;i<sizeof code;i++)
        if(!startup_jp_eq(b,(uint16_t)(0xd0eau+i),code[i])) return false;
    TheronV1ColdCpu c=*cpu;
    bool saved_x=(c.pc>=0xd124u && c.pc<=0xd131u);
    if(!selected && !live_finish && c.sp!=(saved_x?0xdeu:0xdfu)) return false;
    unsigned n=0;
    uint8_t v;
    switch(c.pc) {
    case 0xd0ea: c.a=0x20; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd0ec: case 0xd0ef: case 0xd0f2: case 0xd0f5: case 0xd0f8: {
        uint16_t dst=(uint16_t)(0x27f3u+(c.pc-0xd0ecu)/3u);
        if(!theron_v1_scene_cold_bus_write(b,dst,c.pc==0xd0f8u?0:c.a)) return false;
        c.pc+=3; n=5; break;
    }
    case 0xd0fb: c.x=3; gr_nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xd0fd: c.a=15; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd0ff: {
        if(!theron_v1_scene_cold_bus_read(b,0x208a,&v)) return false;
        uint8_t diff=(uint8_t)(c.a-v);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); gr_nz(&c,diff);
        c.pc+=2; n=4; break;
    }
    case 0xd101: c.a=0x27; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd103:
        if(!theron_v1_scene_cold_bus_read(b,0x208b,&v)) return false;
        gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
    case 0xd105: c.pc+=(c.p&1u)?10u:2u; n=(c.p&1u)?4:2; break;
    case 0xd107: case 0xd10b:
        c.a=c.pc==0xd107u?15u:0x27u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd109: case 0xd10d:
        if(!theron_v1_scene_cold_bus_write(b,c.pc==0xd109u?0x208a:0x208b,c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0xd10f: case 0xd11d:
        if(!theron_v1_scene_cold_bus_read(b,0x208a,&c.a)) return false;
        gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd111: case 0xd11f:
        if(!theron_v1_scene_cold_bus_read(b,0x208b,&v)) return false;
        c.a|=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd113: c.pc+=(c.p&2u)?2u:10u; n=(c.p&2u)?2:4; break;
    case 0xd115: c.a=0x30; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd117:
        if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x27f3u+c.x),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xd11a: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd11b: c.pc=0xd13d; n=4; break;
    case 0xd121: c.pc+=(c.p&2u)?28u:2u; n=(c.p&2u)?4:2; break;
    case 0xd123: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 0xd124:
        if(!theron_v1_scene_cold_bus_read(b,0x208a,&c.x)) return false;
        gr_nz(&c,c.x); c.pc+=2; n=4; break;
    case 0xd126:
        if(!theron_v1_scene_cold_bus_read(b,0x208b,&c.y)) return false;
        gr_nz(&c,c.y); c.pc+=2; n=4; break;
    case 0xd128: c.a=10; gr_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd12a:
        if(!gr_jsr(b,&c,0x5a76u)) return false;
        n=7; break;
    case 0xd12d: case 0xd12f:
        if(!theron_v1_scene_cold_bus_write(b,c.pc==0xd12du?0x208a:0x208b,
                c.pc==0xd12du?c.x:c.y)) return false;
        c.pc+=2; n=4; break;
    case 0xd131:
        if(!gr_pop(b,&c,&c.x)) return false;
        gr_nz(&c,c.x); ++c.pc; n=4; break;
    case 0xd132:
        if(!theron_v1_scene_cold_bus_read(b,0x200b,&c.a)) return false;
        gr_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd134: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xd135: gr_adc(&c,0x30); c.pc+=2; n=2; break;
    case 0xd137:
        if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x27f3u+c.x),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xd13a: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd13b: c.pc=0xd11d; n=4; break;
    case 0xd13d: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd13e: {
        uint8_t lo,hi;
        if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
            (lo|((unsigned)hi<<8))!=(selected ?
                (lus_ninth_post_frame(b)?0xd1e7u:0x4627u) : 0xd1e7u))
            return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_selected_display_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!cpu) return false;
    if (cpu->pc>=0x5a74u && cpu->pc<=0x5aeeu)
        return jp ? startup_jp_display_divide_step(b,cpu,cycles,true) :
                    startup_us_display_divide_step(b,cpu,cycles,true);
    return jp ? startup_jp_d0ea_step(b,cpu,cycles,true) :
                startup_us_d0ea_step(b,cpu,cycles,true);
}

/* $D1C9 calls the live mapper before entering the short local BSR
 * routine. Its inline descriptor was patched by $D1B2. */
static bool startup_jp_d1c9_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xbf,0x43,0x44,0x17,0x20,0x3a,0x5e};
    static const uint8_t mapper[]={0xad,0xa1,0x27,0x85,0x07,0x60};
    static const uint8_t child[]={0x20,0xea,0xd0,0x20,0x3a,0x5e};
    if (!cpu || !cycles || (cpu->p&0x28u) || !startup_jp_d1a6_frame(b) ||
        !startup_jp_stack_word(b,0x21e4,0x4577u)) return false;
    for(unsigned i=0;i<sizeof call;i++)
        if(!startup_jp_eq(b,(uint16_t)(0xd1c9u+i),call[i])) return false;
    for(unsigned i=0;i<sizeof mapper;i++)
        if(!startup_jp_eq(b,(uint16_t)(0x43bfu+i),mapper[i])) return false;
    for(unsigned i=0;i<sizeof child;i++)
        if(!startup_jp_eq(b,(uint16_t)(0xd1e5u+i),child[i])) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    bool sub=c.pc==0x43bfu || c.pc==0x43c2u || c.pc==0x43c4u;
    if(c.sp!=((sub || c.pc==0xd1e5u)?0xe1u:0xe3u)) return false;
    if(sub && !startup_jp_stack_word(b,0x21e2u,0xd1cbu)) return false;
    switch(c.pc) {
    case 0xd1c9:
        if(!gr_jsr(b,&c,0x43bf)) return false;
        n=7; break;
    case 0x43bf:
        if(!theron_v1_scene_cold_bus_read(b,0x27a1,&c.a)) return false;
        gr_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x43c2:
        if(!theron_v1_scene_cold_bus_write(b,0x2007,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x43c4: {
        uint8_t lo,hi;
        if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
            (lo|((unsigned)hi<<8))!=0xd1cbu) return false;
        c.pc=0xd1cc; n=7; break;
    }
    case 0xd1cc:
        /* BSR pushes the address of its displacement byte. */
        if(!gr_push(b,&c,0xd1) || !gr_push(b,&c,0xcdu)) return false;
        c.pc=0xd1e5; n=8; break;
    case 0xd1e5:
        if(!startup_jp_stack_word(b,0x21e2,0xd1cdu) ||
            !gr_jsr(b,&c,0xd0ea)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected JP bitmap's first rectangle calls the local $D1A2
 * routine. Keep the synthetic inline return below the BSR frame. */
static bool startup_jp_d15b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x44,0x45,0xa6,0xbb};
    static const uint8_t entry[]={0xa2,0x37,0xa9,0x04,0x20,0x3a,0x45,0x02};
    if (!cpu || !cycles || (cpu->p&0x28u) || !startup_jp_d13f_frame(b) ||
        !startup_jp_stack_word(b,0x21e8,0x4577u)) return false;
    for(unsigned i=0;i<sizeof call;i++)
        if (!startup_jp_eq(b,(uint16_t)(0xd15bu+i),call[i])) return false;
    for(unsigned i=0;i<sizeof entry;i++)
        if (!startup_jp_eq(b,(uint16_t)(0xd1a2u+i),entry[i])) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    if (c.pc==0xd15bu && c.sp==0xe7u) {
        if (!theron_v1_scene_cold_bus_write(b,0x21e7,0xd1) ||
            !theron_v1_scene_cold_bus_write(b,0x21e6,0x5c)) return false;
        c.sp=0xe5; c.pc=0xd1a2; n=8;
    } else {
        if (c.sp!=0xe5u || !startup_jp_stack_word(b,0x21e6,0xd15cu)) return false;
        if (c.pc==0xd1a2u) { c.x=0x37; ++c.pc; ++c.pc; }
        else if (c.pc==0xd1a4u) { c.a=4; c.pc+=2; }
        else return false;
        uint8_t v=c.pc==0xd1a4u?c.x:c.a;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v?0u:2u)); n=2;
    }
    *cpu=c; *cycles=n; return true;
}

/* $DB07 selects the next bitmap descriptor using the live table and
 * coordinate. The far JSR at $DB25 remains a separate handoff. */
static bool startup_jp_bitmap_repeat_step(TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xa0,0x01,0xa9,0x04,0x18,0x65,0xbb,0xaa,0xbd,0xf3,0x29,
        0xdd,0x0f,0x2a,0xb0,0x02,0xa0,0x0c,0x8a,0x18,0x69,0x04,
        0xc9,0x1c,0x90,0xed,0xa9,0x0b,0xa2,0x1c,0x20,0xdd,0x45,0x93,0x0a};
    if (!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
        cpu->pc<0xdb07u || cpu->pc>=0xdb25u ||
        !startup_jp_direct_frame(bus,0xeeu)) return false;
    for (unsigned j=0;j<sizeof code;j++)
        if (!startup_jp_eq(bus,(uint16_t)(0xdb07u+j),code[j])) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v=0;
    unsigned n=0;
    switch(c.pc) {
    case 0xdb07: case 0xdb17:
        c.y=code[c.pc-0xdb07u+1u];
        c.p=(uint8_t)((c.p&~0x82u)|(c.y&0x80u)|(c.y?0u:2u));
        c.pc+=2; n=2; break;
    case 0xdb09: case 0xdb21: case 0xdb23:
        v=code[c.pc-0xdb07u+1u];
        if(c.pc==0xdb23) c.x=v; else c.a=v;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v?0u:2u));
        c.pc+=2; n=2; break;
    case 0xdb0b: case 0xdb1a: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xdb0c: case 0xdb1b: {
        if(c.pc==0xdb0c) {
            if(!theron_v1_scene_cold_bus_read(bus,0x20bb,&v)) return false;
        } else v=4;
        unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t result=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0xc3u)|(sum>255u?1u:0u)|
            ((~(c.a^v)&(c.a^result)&0x80u)?0x40u:0u)|
            (result&0x80u)|(result?0u:2u));
        c.a=result; c.pc+=2; n=c.pc==0xdb0eu?4u:2u; break;
    }
    case 0xdb0e:
        c.x=c.a; c.p=(uint8_t)((c.p&~0x82u)|(c.x&0x80u)|(c.x?0u:2u));
        ++c.pc; n=2; break;
    case 0xdb0f:
        if(!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x29f3u+c.x),&c.a)) return false;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
        c.pc+=3; n=5; break;
    case 0xdb12:
        if(!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2a0fu+c.x),&v)) return false;
        goto compare;
    case 0xdb1d: v=0x1c;
    compare:
        c.p=(uint8_t)((c.p&~0x83u)|(c.a>=v?1u:0u)|
            (((uint8_t)(c.a-v))&0x80u)|(c.a==v?2u:0u));
        n=c.pc==0xdb12?5u:2u; c.pc+=c.pc==0xdb12?3u:2u; break;
    case 0xdb15: case 0xdb1f: {
        bool take=c.pc==0xdb15?(c.p&1u)!=0:(c.p&1u)==0;
        int8_t delta=(int8_t)code[c.pc-0xdb07u+1u];
        c.pc=(uint16_t)(c.pc+2u+(take?delta:0)); n=take?4u:2u; break;
    }
    case 0xdb19:
        c.a=c.x; c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
        ++c.pc; n=2; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool startup_selected_direction_frame(TheronV1SceneColdMappedBus *bus,bool jp)
{
    const uint8_t expected[]={(uint8_t)(jp?0x4621u:0x4627u),0x46,0x6a,
        (uint8_t)(jp?0xd699u:0xd6acu),0xd6};
    uint8_t v;
    for (unsigned i=0;i<sizeof expected;i++)
        if (!theron_v1_scene_cold_bus_read(bus,startup_stack(0xe8u,1u+i),&v) ||
            v!=expected[i]) return false;
    return theron_v1_startup_reference_d663_frame(bus,0xe8u,6u,jp);
}

/* The BAT wait is a real PHP/CLI/LDA/CMP/BEQ/PLP/RTS loop. The
 * timer is incremented by the live IRQ owner, not by a synthetic poll. */
static bool startup_wait_instruction(TheronV1NativeBootBridge *b,
    TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *io,unsigned *cycles,
    bool *returned)
{
    static const uint8_t code[]={0x08,0x58,0xad,0xb7,0x28,0xcd,0xb7,0x28,0xf0,0xfb,0x28,0x60};
    bool jp=b->startup_wait_source.wait.jp;
    uint16_t base=jp?0x4526u:0x452cu;
    TheronV1SceneColdMappedBus *bus=((StartupBus *)io->context)->bus;
    if (!b->startup_wait_source.wait.ready || bus->mpr[0]!=0xff ||
        bus->mpr[1]!=0xf8 || bus->mpr[2]!=0x68 ||
        (bus->mpr[6]!=0x6d && !(b->startup_target_far && bus->mpr[6]==0x6b) &&
         !(b->startup_low_us_resume && bus->mpr[6]==0x6a) &&
         !(b->startup_low_jp_resume && jp && bus->mpr[6]==0x6a)) ||
        bus->mpr[7]!=0 || (c->core.p&0x28u)) return false;
    unsigned off=(uint16_t)(c->core.pc-base);
    if ((!b->startup_wait_next && off!=0) ||
        (b->startup_wait_next && c->core.pc!=b->startup_wait_next) ||
        off>=sizeof code) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (io->peek(io->context,(uint16_t)(base+i))!=code[i]) return false;
    *returned=false;
    switch (off) {
    case 0: {
        uint16_t ret=io->peek(io->context,startup_stack(c->core.sp,1));
        ret|=(uint16_t)io->peek(io->context,startup_stack(c->core.sp,2))<<8u;
        bool target_wait=b->startup_target_far && bus->mpr[6]==0x6b &&
            ret==(jp?0xcdedu:0xcdfbu);
        if (target_wait) {
            /* The wait is nested inside the $6B child of the $6A caller. */
            const uint8_t frame[]={jp?0x21:0x27,0x46,0x6a,jp?0x14:0x27,0xcc,
                jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
                jp?0x04:0x07,0x42,0x3f,0x40};
            for (unsigned i=0;i<sizeof frame;i++)
                if (io->peek(io->context,startup_stack(c->core.sp,i+3u))!=frame[i])
                    return false;
        }
        bool low_us_nested_wait=b->startup_low_us_resume && !jp &&
            bus->mpr[6]==0x6a && ret==0xcaceu && c->core.sp==0xe8u;
        if(low_us_nested_wait) {
            static const uint8_t frame[]={0xba,0xc6,0xbf,0xdb,0x7d,0x45,0x6f,0xce,
                0x7d,0x45,0xbc,0xcc,0x7d,0x45,
                0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
            for(unsigned i=0;i<sizeof frame;i++)
                if(io->peek(io->context,startup_stack(c->core.sp,i+3u))!=frame[i])
                    return false;
        }
        bool low_us_wait=b->startup_low_us_resume && !jp &&
            bus->mpr[6]==0x6a && ret==0x48bau;
        if (low_us_wait) {
            static const uint8_t frame[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
                0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
                0x07,0x42,0x3f,0x40};
            for(unsigned i=0;i<sizeof frame;i++)
                if(io->peek(io->context,startup_stack(c->core.sp,i+3u))!=frame[i])
                    return false;
        }
        bool low_jp_c643_wait=jp && b->startup_low_jp_resume &&
            ret==0x4b20u && c->core.sp==0xe2u && gr_low_jp_4b1d_frame(bus);
        bool low_us_c656_wait=!jp && b->startup_low_us_resume &&
            ret==0x4b26u && c->core.sp==0xe2u &&
            theron_v1_startup_low_us_4b23_frame(bus) &&
            lus_c12c_word(bus,0x21e3u,0x4b26u);
        bool low_jp_display_wait=jp && b->startup_low_jp_resume &&
            ret==0xcabbu && c->core.sp==0xe8u &&
            gr_low_jp_return_outer(bus) && bus->mpr[5]==0x70u &&
            gr_word(bus,0x21ebu,0xc6a7u) && gr_word(bus,0x21edu,0xdbacu);
        bool low_jp_wait=jp && b->startup_low_jp_resume &&
            ret==0x48b4u && c->core.sp==0xe7u && gr_low_jp_48b0_frame(bus);
        if (!target_wait && !low_us_wait && !low_us_nested_wait && !low_us_c656_wait && !low_jp_wait && !low_jp_display_wait && !low_jp_c643_wait && ret!=(jp?0xd87au:0xd8b5u) && ret!=(jp?0xd893u:0xd8ceu) &&
            ret!=0xd636u && ret!=0xd648u && ret!=(jp?0xd9e8u:0xda23u) &&
            ret!=(jp?0xd9fdu:0xda38u))
            return false;
        if (io->peek(io->context,(uint16_t)(ret-2u))!=0x20u ||
            io->peek(io->context,(uint16_t)(ret-1u))!=(uint8_t)base ||
            io->peek(io->context,ret)!=(uint8_t)(base>>8u)) return false;
        b->startup_wait_return=(uint16_t)(ret+1u);
        c->core.p&=(uint8_t)~0x20u;
        io->write(io->context,startup_stack(c->core.sp,0),(uint8_t)(c->core.p|0x10u));
        --c->core.sp; ++c->core.pc; *cycles=3; break;
    }
    case 1: c->core.p&=(uint8_t)~4u; ++c->core.pc; *cycles=2; break;
    case 2:
        c->a=io->read(io->context,0x28b7u); startup_nz(c,c->a);
        c->core.pc+=3; *cycles=5; break;
    case 5: {
        uint8_t v=io->read(io->context,0x28b7u), a=c->a;
        c->core.p=(uint8_t)((c->core.p&~1u)|(a>=v?1u:0u));
        startup_nz(c,(uint8_t)(a-v)); c->core.pc+=3; *cycles=5; break;
    }
    case 8:
        if (c->core.p&2u) { c->core.pc=(uint16_t)(base+5u); *cycles=4; }
        else { c->core.pc+=2; *cycles=2; }
        break;
    case 10:
        ++c->core.sp; c->core.p=io->read(io->context,startup_stack(c->core.sp,0));
        ++c->core.pc; *cycles=4; break;
    case 11: {
        uint16_t ret=(uint16_t)(b->startup_wait_return-1u);
        if (!b->startup_wait_return ||
            io->peek(io->context,startup_stack(c->core.sp,1))!=(uint8_t)ret ||
            io->peek(io->context,startup_stack(c->core.sp,2))!=(uint8_t)(ret>>8u))
            return false;
        ++c->core.sp; uint16_t lo=io->read(io->context,startup_stack(c->core.sp,0));
        ++c->core.sp; uint16_t hi=io->read(io->context,startup_stack(c->core.sp,0));
        c->core.pc=(uint16_t)((lo|(hi<<8u))+1u); *cycles=7;
        b->startup_wait_next=b->startup_wait_return=0; *returned=true; return true;
    }
    default: return false;
    }
    b->startup_wait_next=c->core.pc; return true;
}
static unsigned startup_restore_cycles(uint16_t pc,bool jp)
{
    switch ((uint16_t)(pc-(jp?0x4622u:0x4628u))) {
    case 0: case 2: case 5: return 4;
    case 3: return 5;
    case 7: return 7;
    default: return 0;
    }
}
/* Returns false only if this instruction belongs to another owner. */
static bool step_startup_scene(TheronV1NativeBootBridge *b,TheronV1BootBridgeResult *out)
{
    TheronV1SceneColdHost *h=b->stage.stage2.host;
    if (!b->startup_ready) return false;
    /* The selected low-US callees return through the common far wrapper.
     * Only reclaim its live frame for the three authenticated inline calls. */
    if (b->startup_phase==START_IDLE && b->startup_low_us_restore &&
        !b->startup_far_source.jp && h->cpu.pc==0x4628u && h->cpu.sp==0xebu) {
        uint8_t saved,lo,hi,toplo,tophi;
        if (theron_v1_scene_cold_bus_read(&h->bus,0x21ecu,&saved) &&
            theron_v1_scene_cold_bus_read(&h->bus,0x21edu,&lo) &&
            theron_v1_scene_cold_bus_read(&h->bus,0x21eeu,&hi) &&
            theron_v1_scene_cold_bus_read(&h->bus,0x21eau,&toplo) &&
            theron_v1_scene_cold_bus_read(&h->bus,0x21ebu,&tophi) &&
            saved==0x6a && hi==0xdb && (lo==0x19 || lo==0x3c || lo==0x43 || lo==0x97) &&
            toplo==0x27 && tophi==0x46) {
            b->startup_low_us_resume=false;
            b->startup_phase=START_RESTORE;
        }
    }
    if (b->startup_phase==START_GAME_HW) {
        /* Let the normal System Card owner run until its RTS returns to
         * this exact helper. IRQ arbitration remains with the bridge. */
        uint16_t tile=b->startup_far_source.jp?0x447bu:0x4481u;
        uint16_t pc=h->cpu.pc;
        if (pc!=tile+29u && pc!=tile+46u && pc!=tile+50u) return false;
        b->startup_phase=START_GAME_TARGET;
    }
    /* The row callback's reverse trampoline belongs to the timed row
     * owner, not the generic startup far-return owner. */
    if (b->startup_sprite_clip_phase==11u &&
        (b->startup_sprite_far || b->startup_c7_sprite_active || b->startup_c100_sprite_active) &&
        (b->startup_c100_sprite_active ?
         theron_v1_startup_c100_sprite_row_restore(&h->bus,&h->cpu,
            b->startup_far_source.jp,b->startup_sprite_saved_mpr5) :
         theron_v1_startup_sprite_row_restore(&h->bus,&h->cpu,
            b->startup_far_source.jp,b->startup_sprite_saved_mpr5)))
        return false;
    if (b->startup_phase==START_IDLE) {
        uint8_t lo,hi;
        bool scene_call=h->cpu.pc==0x4159u && h->bus.mpr[2]==0x68u &&
            h->bus.mpr[3]==0x76u && h->bus.mpr[6]==0x6bu &&
            theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,1),&lo) &&
            theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,2),&hi) &&
            lo==(b->startup_far_source.jp?0xe8u:0xebu) && hi==0x41u &&
            theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,3),&lo) &&
            theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,4),&hi) &&
            lo==0x3fu && hi==0x40u;
        if (h->cpu.pc==0x4040u && h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x69u &&
            h->cpu.sp==0xffu && !b->startup_finish_far && !b->startup_play_far &&
            !b->startup_scene_far && !b->startup_nested_far) {
            b->startup_phase=START_GAME_ENTRY;
        } else if (b->startup_far_source.jp && h->cpu.pc==0x4622u &&
            h->cpu.sp==0xebu && h->bus.mpr[6]==0x6au &&
            startup_jp_eq(&h->bus,0x21ec,0x6a) &&
            (startup_jp_stack_word(&h->bus,0x21ed,0xdb06u) ||
             startup_jp_stack_word(&h->bus,0x21ed,0xdb29u))) {
            b->startup_saved_mpr6=0x6au; b->startup_phase=START_RESTORE;
        } else if (b->startup_far_source.jp && h->cpu.pc==0x4622u &&
            h->cpu.sp==0xe7u && h->bus.mpr[6]==0x69u &&
            startup_jp_eq(&h->bus,0x21e8,0x6a) &&
            startup_jp_stack_word(&h->bus,0x21e9,0xd9c0u)) {
            b->startup_saved_mpr6=0x6au; b->startup_phase=START_RESTORE;
        } else if (b->startup_game_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (b->startup_finish_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (b->startup_finish_far && h->cpu.pc==(b->startup_far_source.jp?0x420fu:0x4212u)) {
            b->startup_phase=START_FINISH_RETURN;
        } else if (b->startup_sprite_far && !b->startup_sprite_child_far &&
            h->bus.mpr[6]==0x69u &&
            (h->cpu.pc==(b->startup_far_source.jp?0x49fbu:0x4a01u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x4a01u:0x4a07u))) {
            b->startup_sprite_child_far=true; b->startup_phase=START_FAR;
        } else if (b->startup_target_far && !b->startup_object_far &&
            h->bus.mpr[6]==0x6du &&
            (h->cpu.pc==0xcf2du || h->cpu.pc==0xcf57u ||
             h->cpu.pc==(b->startup_far_source.jp?0x5d50u:0x5d52u))) {
            b->startup_object_far=true; b->startup_phase=START_FAR;
        } else if (b->startup_object_deep_far && !b->startup_object_lookup_far &&
            h->bus.mpr[6]==0x6eu && h->cpu.pc==0xd75eu) {
            b->startup_object_lookup_far=true; b->startup_phase=START_FAR;
        } else if (b->startup_object_inner_far && !b->startup_object_deep_far &&
            h->bus.mpr[6]==0x6cu && h->cpu.pc==0xd304u) {
            b->startup_object_deep_far=true; b->startup_phase=START_FAR;
        } else if (!b->startup_object_inner_far && h->bus.mpr[6]==0x6au &&
            ((b->startup_object_far &&
              h->cpu.pc==(b->startup_far_source.jp?0x5d9du:0x5d9fu)) ||
             ((b->startup_object_far || (b->startup_play_far && !b->startup_nested_far)) &&
              h->cpu.pc==(b->startup_far_source.jp?0xd695u:0xd6a8u)))) {
            b->startup_object_inner_far=true; b->startup_phase=START_FAR;
        } else if (b->startup_target_far && !b->startup_sprite_far &&
            h->bus.mpr[6]==0x6bu &&
            h->cpu.pc==(b->startup_far_source.jp?0x5dd3u:0x5dd5u)) {
            b->startup_sprite_far=true; b->startup_phase=START_FAR;
        } else if (b->startup_sprite_child_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (b->startup_target_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (b->startup_ground_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (b->startup_deep_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (b->startup_nested_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (b->startup_play_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (!b->startup_play_far && !b->startup_scene_far &&
            h->cpu.pc==(b->startup_far_source.jp?0x420au:0x420du)) {
            if (h->bus.mpr[6]!=0x69u) return false;
            b->startup_finish_far=true;
            b->startup_saved_mpr6=h->bus.mpr[6];
            b->startup_phase=START_FAR;
        } else if (b->startup_play_far && b->startup_reference_far &&
            !b->startup_nested_far && !b->startup_target_far &&
            h->bus.mpr[6]==0x6au && h->cpu.sp==0xf2u &&
            h->cpu.pc==(b->startup_far_source.jp?0xd858u:0xd86bu)) {
            b->startup_target_far=true;
            b->startup_phase=START_FAR;
        } else if (b->startup_play_far && !b->startup_nested_far &&
            !b->startup_target_far && h->bus.mpr[6]==0x6au &&
            (h->cpu.pc==(b->startup_far_source.jp?0xcc09u:0xcc1cu) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcc10u:0xcc23u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcc18u:0xcc2bu))) {
            b->startup_target_far=true;
            b->startup_phase=START_FAR;
        } else if (b->startup_c7_prefix_active) {
            b->startup_phase=START_C7_PREFIX;
        } else if (b->startup_c7_far && !b->startup_c7_child_far &&
            h->bus.mpr[6]==0x6bu &&
            h->cpu.pc==(b->startup_far_source.jp?0x4927u:0x492du)) {
            b->startup_c7_child_far=true;
            b->startup_phase=START_FAR;
        } else if (b->startup_nested_far && !b->startup_c7_far &&
            h->bus.mpr[6]==0x6bu &&
            h->cpu.pc==(b->startup_far_source.jp?0xc7e5u:0xc7f3u)) {
            b->startup_c7_far=true;
            b->startup_phase=START_FAR;
        } else if (b->startup_reference_far && !b->startup_nested_far &&
            h->bus.mpr[6]==0x6au && h->cpu.pc==(b->startup_far_source.jp?0xce07u:0xce1au)) {
            b->startup_nested_far=true;
            b->startup_phase=START_FAR;
        } else if (b->startup_reference_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (b->startup_play_far && !b->startup_nested_far && !b->startup_target_far &&
            h->bus.mpr[6]==0x6au && h->cpu.sp==0xeeu &&
            h->cpu.pc==(b->startup_far_source.jp?0x5d9du:0x5d9fu)) {
            b->startup_nested_far=true;
            b->startup_phase=START_FAR;
        } else if (b->startup_play_far && !b->startup_nested_far && !b->startup_target_far &&
            h->bus.mpr[6]==0x6au && h->cpu.sp==0xf2u &&
            h->cpu.pc==(b->startup_far_source.jp?0xd839u:0xd84cu)) {
            b->startup_reference_far=true;
            b->startup_saved_mpr6=h->bus.mpr[6];
            b->startup_phase=START_FAR;
        } else if (b->startup_play_far && !b->startup_nested_far &&
            !b->startup_deep_far && !b->startup_target_far && h->bus.mpr[6]==0x6au &&
            h->cpu.sp==0xefu && h->cpu.pc==(b->startup_far_source.jp?0x5d8bu:0x5d8du)) {
            b->startup_deep_far=true;
            b->startup_phase=START_FAR;
        } else if (b->startup_nested_far && !b->startup_deep_far &&
            h->bus.mpr[6]==0x6cu &&
            h->cpu.pc==(b->startup_far_source.jp?0x5d97u:0x5d99u)) {
            b->startup_deep_far=true;
            b->startup_phase=START_FAR;
        } else if (b->startup_play_far && !b->startup_nested_far &&
            (h->cpu.pc==(b->startup_far_source.jp?0xcbb5u:0xcbc8u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xce02u:0xce15u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xce07u:0xce1au) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcbbfu:0xcbd2u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcbe6u:0xcbf9u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcbedu:0xcc00u))) {
            if (h->bus.mpr[6]!=0x6au) return false;
            b->startup_nested_far=true;
            b->startup_phase=START_FAR;
        } else if (h->cpu.pc==(b->startup_far_source.jp?0x4200u:0x4203u) &&
            !b->startup_scene_far && !b->startup_play_far) {
            uint8_t lo,hi;
            if (h->bus.mpr[2]!=0x68u || h->bus.mpr[6]!=0x69u ||
                !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,1),&lo) ||
                !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,2),&hi) ||
                lo!=0x3fu || hi!=0x40u) return false;
            b->startup_play_far=true;
            b->startup_saved_mpr6=h->bus.mpr[6]; b->startup_phase=START_FAR;
        } else if (h->cpu.pc==(b->startup_far_source.jp?0x4205u:0x4208u) &&
                   h->bus.mpr[2]==0x68 && h->bus.mpr[6]==0x69 &&
                   !b->startup_scene_far && !b->startup_play_far) {
            b->startup_phase=START_SCENE_REFRESH;
        } else if (h->cpu.pc==0x418fu && h->bus.mpr[2]==0x68 &&
            h->bus.mpr[6]==0x69 && !b->startup_scene_far) {
            b->startup_phase=START_SCENE_RTS;
        } else if (b->startup_target_far && h->bus.mpr[6]==0x6bu &&
            h->cpu.pc==(b->startup_far_source.jp?0x4526u:0x452cu)) {
            b->startup_wait_resume=START_IDLE; b->startup_phase=START_WAIT;
        } else if (b->startup_scene_far && h->cpu.pc==(b->startup_far_source.jp?0x4526u:0x452cu)) {
            b->startup_wait_resume=START_IDLE; b->startup_phase=START_WAIT;
        } else if (b->startup_scene_far && h->cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u)) {
            b->startup_phase=START_RESTORE;
        } else if (scene_call) {
            b->startup_scene_far=true;
            b->startup_saved_mpr6=h->bus.mpr[6]; b->startup_phase=START_FAR;
        } else {
            if (h->cpu.pc!=0x41a7u || h->bus.mpr[2]!=0x68u ||
                !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,1),&lo) ||
                !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,2),&hi) ||
                lo!=0x3fu || hi!=0x40u) return false;
            b->startup_saved_mpr6=h->bus.mpr[6]; b->startup_phase=START_FAR;
        }
    }
    StartupBus ctx={&h->bus,false};
    TheronV1HostCpuIrqBus io={.context=&ctx,.read=startup_read,.peek=startup_read,
        .write=startup_write};
    TheronV1SystemIrq1Cpu c=startup_cpu(h->cpu);
    uint8_t previous=h->cpu.p; unsigned cycles=0;
    switch (b->startup_phase) {
    case START_C7_PREFIX: {
        /* The ground branch calls the inline-copy helper with the
         * selected C7 caller still stacked. */
        uint16_t helper=b->startup_far_source.jp?0x453au:0x4540u;
        if (h->cpu.pc>=helper && h->cpu.pc<=helper+61u) {
            uint8_t prior=h->cpu.p;
            if (!theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,
                    b->startup_far_source.jp,&cycles) || !cycles) goto invalid;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            *out=THERON_BOOT_BRIDGE_STEP; return true;
        }
        if (h->cpu.pc==(b->startup_far_source.jp?0xba4au:0xbacdu)) {
            if (!theron_v1_startup_c7_transfer_begin(&b->tia,&b->startup_c7_source,
                    &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                goto invalid;
            *out=THERON_BOOT_BRIDGE_STEP; return true;
        }
        TheronV1StartupC7PrefixResult r=theron_v1_startup_c7_prefix_step(
            &b->startup_c7_source,&io,&c,h->bus.mpr,&cycles);
        if (r==THERON_START_C7_INVALID) goto invalid;
        if (r==THERON_START_C7_GROUND_5D97_CALL) {
            if (c.core.sp!=0xe5u || h->bus.mpr[6]!=0x6bu ||
                b->startup_ground_far || b->startup_far.active) goto invalid;
            b->startup_c7_prefix_active=false;
            b->startup_ground_far=true; b->startup_phase=START_FAR;
        } else if (r==THERON_START_C7_BITMAP || r==THERON_START_C7_SPRITE ||
            r==THERON_START_C7_POST_BITMAP || r==THERON_START_C7_GROUND_BITMAP_CALL ||
            r==THERON_START_C7_GROUND_5D97_CALL || r==THERON_START_C7_GROUND_RETURN) {
            b->startup_c7_prefix_active=false; b->startup_phase=START_IDLE;
            if (r==THERON_START_C7_SPRITE) b->startup_c7_sprite_active=true;
        } else if (r==THERON_START_C7_INLINE) {
            TheronV1NativeGameTimed *g=&b->game;
            bool ok=g->bound && !g->faulted && g->scene_main_enabled &&
                !g->irq.entered && !g->scene_main_active && !g->scene_main_waiting &&
                !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                !g->scene_prelude_call && !g->scene_prelude_remaining &&
                !g->colors_active && !g->colors_remaining &&
                !b->stage.stage2.service_wait && !b->stage.stage2.pending_master &&
                c.core.sp==0xe4u && h->bus.mpr[6]==0x6bu &&
                theron_v1_native_scene_main_owns(&g->scene_main_source,&h->bus,c.core.pc);
            if (!ok) goto invalid;
            b->startup_c7_prefix_active=false; b->startup_phase=START_IDLE;
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_main_active=true;
            b->startup_scene_game.previous_p=previous;
            /* The inline helper consumed the caller JSR, retaining the
             * selected far frame below the saved zero-page pointer. */
            b->startup_scene_sp=0xe6u;
            b->startup_scene_active=true;
        }
        break;
    }
    case START_FAR: {
        cycles=theron_v1_startup_far_entry_cycles_p(c.core.pc,b->startup_far_source.jp,c.core.p);
        TheronV1StartupFarResult r=theron_v1_startup_far_entry_step(
            &b->startup_far_source,&b->startup_far,&c,h->bus.mpr,&io);
        if (r==THERON_START_FAR_INVALID) {
            if (b->trace_enabled)
                fprintf(stderr,"WORLD startup far rejected pc=%04x active=%u next=%04x "
                    "caller=%04x mpr2=%02x mapper-base=%02x\n",
                    c.core.pc,b->startup_far.active,b->startup_far.next_pc,
                    b->startup_far.caller,h->bus.mpr[2],startup_read(&ctx,0x2000u));
            goto invalid;
        }
        if (r==THERON_START_FAR_CALLEE) {
            if (b->startup_far_source.jp && c.core.pc==0x4b1du) {
                /* The $C643 gateway leaves the live caller frame for
                 * the bank-$68 callee. */
                b->startup_low_jp_resume=true;
                b->startup_phase=START_IDLE;
            } else if (!b->startup_far_source.jp && c.core.pc==0x4b23u) {
                /* The $C656 gateway retains the US caller frame. */
                b->startup_low_us_resume=true;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_far_source.jp && c.core.pc==0xd221u) {
                b->startup_low_jp_resume=true;
                b->startup_phase=START_IDLE;
            }
            else if (!b->startup_far_source.jp && c.core.pc==0xd22fu) {
                b->startup_low_us_resume=true;
                b->startup_phase=START_IDLE;
            }
            else if (!b->startup_far_source.jp && c.core.pc==0xd765u) {
                b->startup_low_us_resume=true;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_far_source.jp && c.core.pc==0xd765u) {
                b->startup_low_jp_resume=true;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_far_source.jp && c.core.pc==0x48b0u) {
                b->startup_low_jp_resume=true;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_far_source.jp && c.core.pc==0x4a93u) {
                b->startup_low_jp_draw_active=true;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_far_source.jp && c.core.pc==0xd13fu) {
                /* The third JP bitmap call enters its separate bank. */
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_low_us_restore && c.core.pc==0xd1f2u) {
                /* The $DBB6 inline call enters the bank-$6C callee. */
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_low_us_restore && c.core.pc==0x48b6u) {
                b->startup_low_us_resume=true;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_low_us_restore &&
                (c.core.pc==0x4a99u || c.core.pc==0xd13fu)) {
                b->startup_low_us_draw_active=true;
                b->startup_phase=START_IDLE;
            }
            else if (c.core.pc==(b->startup_far_source.jp?0x4e2cu:0x4e31u))
                b->startup_phase=START_IDLE;
            else if ((b->startup_ground_glyph_far || b->startup_ground_selected_glyph_far || b->startup_low_us_collision_far || b->startup_display_glyph_far || b->startup_live_jp_glyph_far) &&
                c.core.pc==(b->startup_far_source.jp?0xda2cu:0xda67u)) {
                b->startup_ground_glyph_target_active=true;
                b->startup_phase=START_IDLE;
            } else if (b->startup_command_collision_far && c.core.pc==0xd12fu) {
                b->startup_phase=START_IDLE;
            } else if (b->startup_command_draw_far && c.core.pc==0xce24u) {
                b->startup_draw_ce24_active=true;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_command_far &&
                (c.core.pc==0xdac3u || c.core.pc==0xd07fu || c.core.pc==0xd0b0u))
                b->startup_phase=START_IDLE;
            else if ((b->startup_ground_far || b->startup_low_jp_deep ||
                (b->startup_ground_selected_glyph_far && b->startup_deep_far)) &&
                c.core.pc==0xddb3u)
                b->startup_phase=START_IDLE;
            else if (c.core.pc==0xd5fau) b->startup_phase=START_CLEAR;
            else if (c.core.pc==(b->startup_far_source.jp?0xd9b5u:0xd9f0u))
                b->startup_phase=START_IDLE;
            else if (b->startup_game_far && c.core.pc==(b->startup_far_source.jp?0xdc60u:0xde12u))
                b->startup_phase=START_GAME_TARGET;
            else if (b->startup_finish_far && c.core.pc==0xcc3au)
                b->startup_phase=START_FINISH_CLEAR;
            else if (b->startup_object_lookup_far &&
                c.core.pc==(b->startup_far_source.jp?0xd2b7u:0xd2cau))
                b->startup_phase=START_IDLE;
            else if (b->startup_object_deep_far && c.core.pc==0xd73bu)
                b->startup_phase=START_IDLE;
            else if (b->startup_sprite_child_far &&
                (c.core.pc==0xd909u || c.core.pc==0xd944u || c.core.pc==0xd70cu))
                b->startup_phase=START_IDLE;
            else if (b->startup_sprite_far && (c.core.pc==0x49b4u || c.core.pc==0x49bau))
                b->startup_phase=START_IDLE;
            else if (b->startup_object_far &&
                (c.core.pc==0xd9fbu || c.core.pc==0xda0eu || c.core.pc==0xd663u || c.core.pc==0xd676u || c.core.pc==0xd689u ||
                 c.core.pc==0xd3fdu || c.core.pc==0xd2edu))
                b->startup_phase=START_IDLE;
            else if (b->startup_low_us_restore && c.core.pc==0xcc85u &&
                c.core.sp==0xe9u && h->bus.mpr[6]==0x6bu) {
                b->startup_low_us_resume=true; b->startup_phase=START_IDLE;
            }
            else if (b->startup_target_far &&
                (c.core.pc==0xcf02u || c.core.pc==0xcde0u || c.core.pc==0xcdeeu ||
                 c.core.pc==0xcc77u || c.core.pc==0xcc85u))
                b->startup_phase=START_IDLE;
            else if (b->startup_object_inner_far && b->startup_play_far && c.core.pc==0xd2edu)
                b->startup_phase=START_IDLE;
            else if (b->startup_c7_child_far &&
                c.core.pc==(b->startup_far_source.jp?0xc7f5u:0xc803u)) {
                b->startup_c7_prefix_active=true; b->startup_phase=START_IDLE;
            }
            else if (b->startup_c7_far && c.core.pc==(b->startup_far_source.jp?0x4927u:0x492du))
                b->startup_phase=START_IDLE;
            else if (b->startup_nested_far &&
                c.core.pc==(b->startup_far_source.jp?0xc7c6u:0xc7d4u)) {
                uint8_t lo,hi,saved;
                if (h->bus.mpr[6]!=0x6bu || c.core.sp!=0xedu ||
                    !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(c.core.sp,1),&lo) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(c.core.sp,2),&hi) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(c.core.sp,3),&saved) ||
                    lo!=(b->startup_far_source.jp?0x21u:0x27u) || hi!=0x46u || saved!=0x6au ||
                    !theron_v1_startup_selected_slot_far_frame(&io,c.core.sp,5u,
                        b->startup_far_source.jp)) goto invalid;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_nested_far && c.core.pc==0xcf02u) {
                if (!theron_v1_startup_selected_cf02_callee(&io,h->bus.mpr,
                        c.core.sp,b->startup_far_source.jp)) goto invalid;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_reference_far && c.core.pc==0xcf91u)
                b->startup_phase=START_IDLE;
            else if (b->startup_deep_far && !b->startup_nested_far && c.core.pc==0xca9au)
                b->startup_phase=START_IDLE;
            else if (b->startup_nested_far && b->startup_play_far && c.core.pc==0xd3fdu)
                b->startup_phase=START_IDLE;
            else if (b->startup_nested_far &&
                (c.core.pc==0xddb3u || c.core.pc==0xd3d7u || c.core.pc==0xd4e4u ||
                 c.core.pc==0xda6du || c.core.pc==0xdb9fu || c.core.pc==0xd55fu))
                b->startup_phase=START_IDLE;
            else if (b->startup_play_far &&
                c.core.pc==(b->startup_far_source.jp?0xcb9au:0xcbadu))
                b->startup_phase=START_IDLE;
            else b->startup_phase=START_BAT;
        }
        break;
    }
    case START_BAT: {
        TheronV1ColdCpu cpu=startup_cold(c);
        TheronV1NativeStartupBatResult r=theron_v1_native_startup_bat_step(
            &b->startup_bat_source,&h->bus,&cpu,&cycles);
        if (r==THERON_NATIVE_BAT_INVALID) goto invalid;
        c=startup_cpu(cpu);
        if (r==THERON_NATIVE_BAT_WAIT) {
            b->startup_wait_resume=START_BAT; b->startup_phase=START_WAIT;
        }
        if (r==THERON_NATIVE_BAT_RESTORE) b->startup_phase=START_RESTORE;
        break;
    }
    case START_WAIT: {
        bool returned=false;
        if (!startup_wait_instruction(b,&c,&io,&cycles,&returned)) goto invalid;
        if (returned) {
            b->startup_phase=b->startup_wait_resume;
            if (b->startup_low_us_resume && !b->startup_far_source.jp &&
                c.core.pc==0x48bbu) b->startup_low_us_wait_draw_active=true;
        }
        break;
    }
    case START_SPRITE_RETURN:
        if (!theron_v1_startup_sprite_resume_step(b->startup_far_source.jp,&c,&io))
            goto invalid;
        cycles=7; b->startup_sprite_far=false; b->startup_phase=START_IDLE;
        break;
    case START_RESTORE: {
        if (b->startup_low_us_collision_far &&
            (c.core.pc==0x5df0u || c.core.pc==0x5df7u || c.core.pc==0x5dfau)) {
            TheronV1ColdCpu cpu=startup_cold(c);
            if (cpu.pc==0x5df0u) {
                if(cpu.sp!=0xe1u || !collision_glyph_mapper_frame(&h->bus,false,0xe3u) ||
                   !theron_v1_startup_low_us_collision_tii(&b->tia,&h->bus,&cpu,
                       b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) goto invalid;
                *out=THERON_BOOT_BRIDGE_STEP; return true;
            }
            if (!theron_v1_startup_low_us_collision_resume(&h->bus,&cpu,&cycles))
                goto invalid;
            c=startup_cpu(cpu);
            if(c.core.pc==0xa294u) {
                b->startup_low_us_collision_far=false; b->startup_phase=START_IDLE;
            }
            break;
        }
        if (b->startup_ground_selected_glyph_far) {
            bool jp=b->startup_far_source.jp;
            uint16_t start=jp?0xce2eu:0xce41u, empty=jp?0xce55u:0xce68u;
            if (c.core.pc==(jp?0x5d97u:0x5d99u) && c.core.sp==0xf0u &&
                h->bus.mpr[6]==0x6au) {
                b->startup_deep_far=true;
                b->startup_phase=START_FAR;
                *out=THERON_BOOT_BRIDGE_STEP; return true;
            }
            if (c.core.pc==(jp?0x45ddu:0x45e3u) || c.core.pc==(jp?0x4578u:0x457eu))
                return boundary(b,0); /* unowned reverse gateway */
            uint16_t follow=jp?0xd9fbu:0xda0eu, helper=jp?0x453au:0x4540u;
            if (c.core.pc>=helper && c.core.pc<=helper+61u &&
                h->bus.mpr[6]==0x6au && sc_frame(&h->bus,jp)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_native_game_command_helper_step(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if (c.core.sp==0xeeu && c.core.pc>=follow+3u &&
                c.core.pc<=follow+16u) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_empty_step(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if (c.core.pc==(jp?0x5ba3u:0x5ba5u) ||
                c.core.pc==(jp?0x5ba6u:0x5ba8u) ||
                c.core.pc==(jp?0x5ba9u:0x5babu)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_cf3a_step(&h->bus,&cpu,&cycles,jp))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((c.core.sp==0xecu && c.core.pc>=(jp?0x5b97u:0x5b99u) &&
                 c.core.pc<=(jp?0x5ba2u:0x5ba4u)) ||
                (c.core.sp==0xeeu && c.core.pc>=follow+19u &&
                 c.core.pc<=follow+37u)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_5d50_target_step(&h->bus,&cpu,&cycles,jp))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if (c.core.pc==(jp?0x4578u:0x457eu))
                return boundary(b,0); /* reverse gateway */
            if (c.core.pc==(jp?0xce3cu:0xce4fu) && c.core.sp==0xf2u) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_slot_tii(&b->tia,&h->bus,&cpu,jp,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) goto invalid;
                *out=THERON_BOOT_BRIDGE_STEP; return true;
            }
            if (c.core.pc==(jp?0xce43u:0xce56u)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_slot_next(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((jp && c.core.pc==0x5e1cu) ||
                (!jp && (c.core.pc==0x59a5u || c.core.pc==0x5e56u ||
                         c.core.pc==0xa332u)))
                return boundary(b,0); /* next enclosing caller */
            if (!jp && c.core.pc==0x5e84u) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!sc_glyph_us_finish_tii(&b->tia,&h->bus,&cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) goto invalid;
                *out=THERON_BOOT_BRIDGE_STEP; return true;
            }
            if (!jp && c.core.pc>=0x5e8bu && c.core.pc<=0x5e92u) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!sc_glyph_us_finish(&h->bus,&cpu,&cycles)) goto invalid;
                c=startup_cpu(cpu); break;
            }
            if (!jp && c.core.pc>=0xa31bu && c.core.pc<=0xa340u) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!sc_glyph_us_list(&h->bus,&cpu,&cycles)) goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((c.core.pc>=(jp?0xa120u:0xa110u) &&
                 c.core.pc<=(jp?0xa134u:0xa122u)) ||
                (c.core.pc>=(jp?0xa13cu:0xa12au) &&
                 c.core.pc<=(jp?0xa142u:0xa131u))) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!sc_glyph_wrapper(&h->bus,&cpu,jp,&cycles)) goto invalid;
                c=startup_cpu(cpu); break;
            }
            if (c.core.pc==(jp?0xa135u:0xa123u)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!sc_glyph_wrapper_tii(&b->tia,&h->bus,&cpu,jp,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) goto invalid;
                *out=THERON_BOOT_BRIDGE_STEP; return true;
            }
            if (jp && (c.core.pc==0xa4b9u ||
                       (c.core.pc>=0xa4adu && c.core.pc<=0xa4afu))) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!sc_glyph_jp_list_resume(&h->bus,&cpu,&cycles)) goto invalid;
                c=startup_cpu(cpu); break;
            }
            if (c.core.pc==(jp?0x5de9u:0x5debu) &&
                c.core.sp==(jp?0xe3u:0xe4u) && h->bus.mpr[6]==0x6au &&
                !b->startup_far.active) {
                b->startup_phase=START_FAR;
                *out=THERON_BOOT_BRIDGE_STEP; return true;
            }
            if (c.core.pc==(jp?0xa144u:0xa132u) ||
                c.core.pc==(jp?0x45ddu:0x45e3u))
                return boundary(b,0); /* nested glyph or unowned far gateway */
            if ((c.core.pc==(jp?0xa415u:0xa291u) ||
                 (c.core.pc>=(jp?0xa415u:0xa291u) &&
                  c.core.pc<=(jp?0xa47cu:0xa2fdu)) ||
                 (c.core.pc>=(jp?0xa407u:0xa283u) &&
                  c.core.pc<=(jp?0xa414u:0xa290u)))) {
                TheronV1ColdCpu cpu=startup_cold(c);
                uint8_t anchor=collision_glyph_address_frame(&h->bus,jp,0xe9u)?
                    0xe9u:jp?0xe5u:0xe6u;
                if (!theron_v1_collision_glyph_address_step(
                        &h->bus,&cpu,&cycles,jp,anchor)) goto invalid;
                c=startup_cpu(cpu); break;
            }
            if (c.core.pc>=(jp?0x5de6u:0x5de8u) &&
                c.core.pc<=(jp?0x5de9u:0x5debu)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                uint8_t anchor=collision_glyph_address_frame(&h->bus,jp,0xe9u)?
                    0xe9u:jp?0xe5u:0xe6u;
                if (!theron_v1_collision_glyph_mapper_step(
                        &h->bus,&cpu,&cycles,jp,anchor)) goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((jp && (c.core.pc==0xa4a8u ||
                         (c.core.pc>=0xa4b1u && c.core.pc<=0xa4b6u))) ||
                (!jp && c.core.pc>=0x5e1eu && c.core.pc<=0x5e5du)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_list_step(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((jp && c.core.pc>=0xa48cu && c.core.pc<=0xa4a7u) ||
                (!jp && c.core.pc>=0xa2feu && c.core.pc<=0xa309u)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_surface_step(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if (c.core.pc>=(jp?0x5e0fu:0x5e1bu) &&
                c.core.pc<=(jp?0x5e19u:0x5e1bu)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_surface_return(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((c.core.pc>=(jp?0xa418u:0xa299u) &&
                 c.core.pc<=(jp?0xa47cu:0xa2feu)) ||
                (c.core.pc>=(jp?0xa407u:0xa283u) &&
                 c.core.pc<=(jp?0xa414u:0xa290u))) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_collision_glyph_address_step(
                        &h->bus,&cpu,&cycles,jp,0xecu)) goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((c.core.pc>=(jp?0x44fbu:0x4501u) &&
                 c.core.pc<=(jp?0x4504u:0x450au)) ||
                (c.core.pc>=(jp?0x5e05u:0x5e11u) &&
                 c.core.pc<=(jp?0x5e0cu:0x5e18u))) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_map_finish(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((c.core.pc>=(jp?0x5defu:0x5dfbu) &&
                 c.core.pc<=(jp?0x5e02u:0x5e0eu)) ||
                (c.core.pc>=(jp?0x5981u:0x5983u) &&
                 c.core.pc<=(jp?0x59a0u:0x59a2u))) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_map_step(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu); break;
            }
            if ((c.core.pc>=start && c.core.pc<=start+11u) || c.core.pc==empty ||
                c.core.pc==empty+2u || c.core.pc==empty+5u ||
                c.core.pc==(jp?0xd9fbu:0xda0eu) ||
                c.core.pc==(jp?0x5d9cu:0x5d9eu) ||
                c.core.pc==(jp?0x5ba3u:0x5ba5u) ||
                c.core.pc==(jp?0x5ba6u:0x5ba8u) ||
                c.core.pc==(jp?0x5ba9u:0x5babu)) {
                TheronV1ColdCpu cpu=startup_cold(c);
                if (!theron_v1_startup_selected_slot_step(&h->bus,&cpu,jp,&cycles))
                    goto invalid;
                c=startup_cpu(cpu);
                break;
            }
        }
        if (b->startup_ground_selected_glyph_far &&
            ((c.core.pc>=(b->startup_far_source.jp?0xce19u:0xce2cu) &&
              c.core.pc<=(b->startup_far_source.jp?0xce2cu:0xce3fu)) ||
             (c.core.pc>=(b->startup_far_source.jp?0xce6cu:0xce7fu) &&
              c.core.pc<=(b->startup_far_source.jp?0xce82u:0xce95u)) ||
             (c.core.pc>=(b->startup_far_source.jp?0x44e7u:0x44edu) &&
              c.core.pc<=(b->startup_far_source.jp?0x44f0u:0x44f6u)) ||
             (c.core.pc>=(b->startup_far_source.jp?0x46d2u:0x46d8u) &&
              c.core.pc<=(b->startup_far_source.jp?0x46f8u:0x46feu)))) {
            TheronV1ColdCpu cpu=startup_cold(c);
            if (!theron_v1_startup_selected_caller_step(&h->bus,&cpu,
                    b->startup_far_source.jp,&cycles)) goto invalid;
            c=startup_cpu(cpu);
            break;
        }
        if (b->startup_ground_selected_glyph_far &&
            c.core.pc==(b->startup_far_source.jp?0x5deeu:0x5df0u)) {
            if (!b->startup_far_source.jp) {
                if (!theron_v1_startup_selected_glyph_resume_tii(&b->tia,
                        &b->startup_far_source,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) goto invalid;
                *out=THERON_BOOT_BRIDGE_STEP; return true;
            }
            if (!theron_v1_startup_selected_glyph_resume_step(&b->startup_far_source,
                    &c,h->bus.mpr,&io,&cycles)) goto invalid;
            b->startup_phase=START_RESTORE;
            break;
        }
        if (b->startup_ground_selected_glyph_far && !b->startup_far_source.jp &&
            (c.core.pc==0x5df7u || c.core.pc==0x5dfau)) {
            if (!theron_v1_startup_selected_glyph_resume_step(&b->startup_far_source,
                    &c,h->bus.mpr,&io,&cycles)) goto invalid;
            if (c.core.pc==0xce2cu) b->startup_phase=START_RESTORE;
            break;
        }
        if (b->startup_ground_outer_restore &&
            c.core.pc==(b->startup_far_source.jp?0xce0cu:0xce1fu)) {
            if (!theron_v1_startup_selected_next_resume(&b->startup_far_source,
                    &c,h->bus.mpr,&io)) goto invalid;
            cycles=4;
            break;
        }
        if (b->startup_ground_outer_restore &&
            (c.core.pc==(b->startup_far_source.jp?0xce16u:0xce29u) ||
             c.core.pc==(b->startup_far_source.jp?0x5de6u:0x5de8u))) {
            if (!theron_v1_startup_selected_mapper_step(&b->startup_far_source,
                    &c,h->bus.mpr,&io,&cycles)) goto invalid;
            if (c.core.pc==(b->startup_far_source.jp?0x5de9u:0x5debu)) {
                b->startup_ground_outer_restore=false;
                b->startup_nested_far=false; b->startup_ground_selected_glyph_far=true;
                b->startup_phase=START_FAR;
            }
            break;
        }
        /* A play caller can enclose another far call. The saved bank on
         * its live stack belongs to the current return, even while the
         * outer play flag remains set. The return helper validates the
         * caller and wrapper before it changes the mapping. */
        uint8_t play_saved=0;
        uint8_t entry_sp=(uint8_t)(c.core.sp-(c.core.pc>=0x4625u?1u:0u));
        bool direct_play=b->startup_far_source.jp && b->startup_play_far &&
            entry_sp==0xfau && gr_word(&h->bus,0x21fbu,0x0469u) &&
            gr_word(&h->bus,0x21fdu,0x3f42u) && gr_eq(&h->bus,0x21ffu,0x40u);
        bool nested_play=b->startup_far_source.jp && b->startup_play_far &&
            entry_sp==0xf3u && gr_eq(&h->bus,0x21f4u,0x6au) &&
            gr_word(&h->bus,0x21f5u,0xcbb9u) && gr_word(&h->bus,0x21f7u,0x4577u) &&
            gr_word(&h->bus,0x21f9u,0x4621u) && gr_eq(&h->bus,0x21fbu,0x69u) &&
            gr_word(&h->bus,0x21fcu,0x4204u) && gr_word(&h->bus,0x21feu,0x403fu);
        if(direct_play) play_saved=0x69u;
        if(nested_play) play_saved=0x6au;
        bool play_bank=direct_play || nested_play;
        cycles=startup_restore_cycles(c.core.pc,b->startup_far_source.jp);
        TheronV1StartupFarReturn r=theron_v1_startup_far_return_step(
            &b->startup_far_source,b->startup_finish_far?0x69u:play_bank?play_saved:(b->startup_display_glyph_far || b->startup_live_jp_glyph_far)?0x6cu:b->startup_low_us_collision_far || b->startup_low_us_restore || b->startup_low_jp_deep || b->startup_low_jp_restore || b->startup_ground_outer_restore || b->startup_ground_selected_glyph_far?0x6au:b->startup_ground_glyph_far?0x6bu:b->startup_command_draw_far?0x6fu:b->startup_command_far?0x6eu:(b->startup_ground_far || b->startup_c7_far)?0x6bu:b->startup_sprite_child_far?0x69u:b->startup_object_lookup_far?0x6eu:b->startup_object_deep_far?0x6cu:b->startup_sprite_far?0x6bu:
            b->startup_object_inner_far?0x6au:b->startup_object_far?0x6du:
            b->startup_deep_far?(b->startup_nested_far?0x6cu:0x6au):(b->startup_target_far || b->startup_nested_far)?0x6au:b->startup_saved_mpr6,
            &c,h->bus.mpr,&io);
        if (r==THERON_START_FRET_INVALID) goto invalid;
        if (r==THERON_START_FRET_CALLER) {
            if (b->startup_far_source.jp && c.core.pc==0xcab6u &&
                c.core.sp==0xeau && h->bus.mpr[6]==0x6au &&
                gr_low_jp_return_outer(&h->bus) &&
                gr_word(&h->bus,0x21ebu,0xc6a7u) &&
                gr_word(&h->bus,0x21edu,0xdbacu)) {
                b->startup_low_jp_resume=true; b->startup_phase=START_IDLE;
            } else if (b->startup_far_source.jp && c.core.pc==0xcab1u &&
                c.core.sp==0xeau && h->bus.mpr[6]==0x6au) {
                b->startup_saved_mpr6=0x6au; b->startup_phase=START_FAR;
            } else if (b->startup_live_jp_glyph_far && c.core.pc==0x5deeu &&
                c.core.sp==0xd2u && h->bus.mpr[6]==0x6cu &&
                live_jp_far_host_frame(&io)) {
                b->startup_live_jp_glyph_far=false;
                b->startup_scene_game.scene_main_waiting=false;
                b->startup_scene_game.scene_main_active=false;
                b->startup_scene_active=false;
                b->startup_phase=START_LIVE_JP_RETURN;
            } else if (b->startup_low_us_collision_far && c.core.pc==0x5df0u &&
                c.core.sp==0xe1u && h->bus.mpr[6]==0x6au) {
                b->startup_phase=START_RESTORE;
            } else if (b->startup_ground_outer_restore &&
                c.core.pc==(b->startup_far_source.jp?0xce0cu:0xce1fu) &&
                c.core.sp==0xf2u && h->bus.mpr[6]==0x6au) {
                /* Keep the restore owner until the selected BRA executes. */
                b->startup_phase=START_RESTORE;
            } else if (b->startup_ground_selected_glyph_far &&
                c.core.pc==(b->startup_far_source.jp?0x5deeu:0x5df0u) &&
                h->bus.mpr[6]==0x6au && c.core.sp==0xf0u) {
                /* Execute the mapper's RTS before releasing the selected
                 * caller frame on the next instruction boundary. */
                b->startup_phase=START_RESTORE;
            } else if (b->startup_low_jp_deep && c.core.pc==(b->startup_far_source.jp?0x5d9cu:0x5d9eu) &&
                h->bus.mpr[6]==0x6au) {
                b->startup_low_jp_restore=false; b->startup_phase=START_IDLE;
            } else if (b->startup_low_us_restore &&
                (c.core.pc==0xc65bu || c.core.pc==0xcac4u || c.core.pc==0xcac9u || c.core.pc==0xda3au || c.core.pc==0xda47u || c.core.pc==0xd9d4u ||
                 c.core.pc==0xdb1au || c.core.pc==0xdb3du || c.core.pc==0xdb44u || c.core.pc==0xdb98u || c.core.pc==0xdbbbu || c.core.pc==0xdbd8u) && h->bus.mpr[6]==0x6au) {
                b->startup_low_us_restore=false; b->startup_low_us_resume=true;
                b->startup_phase=START_IDLE;
            } else if (b->startup_far_source.jp && c.core.pc==0xdb2au &&
                c.core.sp==0xeeu && h->bus.mpr[6]==0x6au &&
                startup_jp_direct_frame(&h->bus,0xeeu)) {
                b->startup_phase=START_IDLE;
            } else if (b->startup_low_jp_restore && (c.core.pc==0xda27u || c.core.pc==0xda34u) &&
                h->bus.mpr[6]==0x6au) {
                b->startup_low_jp_restore=false; b->startup_low_jp_resume=true; b->startup_phase=START_IDLE;
            } else if (b->startup_display_glyph_far && c.core.pc==0x5df0u &&
                (c.core.sp==0xd1u || c.core.sp==0xd3u || c.core.sp==0xd4u) && h->bus.mpr[6]==0x6cu) {
                b->startup_display_glyph_far=false;
                b->startup_phase=START_IDLE;
            } else if (b->startup_ground_glyph_far &&
                c.core.pc==(b->startup_far_source.jp?0x5deeu:0x5df0u)) {
                b->startup_ground_glyph_far=false;
                b->startup_phase=START_IDLE;
            } else if (b->startup_command_draw_far && c.core.pc==0xd01du &&
                c.core.sp==0xdbu && h->bus.mpr[6]==0x6fu) {
                b->startup_command_draw_far=false;
                b->startup_command_draw_active=true; b->startup_phase=START_IDLE;
            } else if (b->startup_command_far && b->startup_command_followup_far &&
                !b->startup_far_source.jp && c.core.pc==0xc479u &&
                c.core.sp==0xe6u && h->bus.mpr[6]==0x6eu) {
                /* The third US command has returned. $C479 is a separate
                 * caller, and remains an explicit boundary. */
                b->startup_command_far=false; b->startup_command_followup_far=false;
                b->startup_phase=START_IDLE;
            } else if (b->startup_command_far && b->startup_command_followup_far &&
                c.core.pc==0xc46bu && c.core.sp==0xe6u && h->bus.mpr[6]==0x6eu) {
                b->startup_command_far=false; b->startup_command_followup_far=false;
                b->startup_phase=START_IDLE;
                b->startup_scene_game.scene_phase=77u;
                b->startup_scene_game.previous_p=c.core.p;
                b->startup_scene_sp=0xe6u; b->startup_scene_active=true;
            } else if (b->startup_command_far &&
                (c.core.pc==0xc45du || c.core.pc==0xc46bu) &&
                c.core.sp==0xe6u && h->bus.mpr[6]==0x6eu) {
                b->startup_command_far=false; b->startup_phase=START_IDLE;
                /* The scene owner yielded before the far JSR. Resume that
                 * same timed state after the real gateway restores MPR6. */
                b->startup_scene_game.scene_phase=75u;
                b->startup_scene_game.previous_p=c.core.p;
                b->startup_scene_sp=0xe6u;
                b->startup_scene_active=true;
            } else if (b->startup_ground_far &&
                c.core.pc==(b->startup_far_source.jp?0x5d9cu:0x5d9eu)) {
                b->startup_phase=START_IDLE;
            } else if (b->startup_c7_child_far &&
                c.core.pc==(b->startup_far_source.jp?0x492cu:0x4932u)) {
                b->startup_c7_child_far=false;
                b->startup_c7_prefix_active=true; b->startup_phase=START_IDLE;
            } else if (b->startup_c7_far &&
                c.core.pc==(b->startup_far_source.jp?0xc7eau:0xc7f8u)) {
                b->startup_c7_far=false; b->startup_c7_prefix_active=true;
                b->startup_phase=START_IDLE;
            } else if (b->startup_object_lookup_far && c.core.pc==0xd763u) {
                b->startup_object_lookup_far=false; b->startup_phase=START_IDLE;
            } else if (b->startup_object_deep_far && c.core.pc==0xd309u) {
                b->startup_object_deep_far=false; b->startup_phase=START_IDLE;
            } else if (b->startup_sprite_child_far &&
                (c.core.pc==(b->startup_far_source.jp?0x4a00u:0x4a06u) ||
                 c.core.pc==(b->startup_far_source.jp?0x4a06u:0x4a0cu))) {
                b->startup_sprite_child_far=false; b->startup_phase=START_IDLE;
            } else if (b->startup_sprite_far &&
                c.core.pc==(b->startup_far_source.jp?0x5dd8u:0x5ddau)) {
                b->startup_phase=START_SPRITE_RETURN;
            } else if (b->startup_object_inner_far &&
                (c.core.pc==(b->startup_far_source.jp?0x5da2u:0x5da4u) ||
                 c.core.pc==(b->startup_far_source.jp?0xd69au:0xd6adu))) {
                b->startup_object_inner_far=false; b->startup_phase=START_IDLE;
            } else if (b->startup_object_far && (c.core.pc==0xcf32u || c.core.pc==0xcf5cu ||
                c.core.pc==(b->startup_far_source.jp?0x5d55u:0x5d57u))) {
                b->startup_object_far=false; b->startup_phase=START_IDLE;
            } else if (b->startup_target_far &&
                (c.core.pc==(b->startup_far_source.jp?0xcc0eu:0xcc21u) ||
                 c.core.pc==(b->startup_far_source.jp?0xcc15u:0xcc28u) ||
                 c.core.pc==(b->startup_far_source.jp?0xcc1du:0xcc30u) ||
                 c.core.pc==(b->startup_far_source.jp?0xd85du:0xd870u))) {
                b->startup_target_far=false; b->startup_phase=START_IDLE;
            } else if (b->startup_deep_far && b->startup_ground_selected_glyph_far &&
                c.core.pc==(b->startup_far_source.jp?0x5d9cu:0x5d9eu)) {
                b->startup_deep_far=false; b->startup_phase=START_RESTORE;
            } else if (b->startup_deep_far &&
                (c.core.pc==(b->startup_far_source.jp?0x5d9cu:0x5d9eu) ||
                 c.core.pc==(b->startup_far_source.jp?0x5d90u:0x5d92u))) {
                b->startup_deep_far=false; b->startup_phase=START_IDLE;
            } else if (b->startup_game_far && c.core.pc==0x404au) {
                b->startup_game_far=false; b->startup_phase=START_GAME_ENTRY;
            } else if (c.core.pc==0x41acu) b->startup_phase=START_AFTER;
            else if (c.core.pc==(b->startup_far_source.jp?0x41e3u:0x41e6u))
                b->startup_phase=START_POST;
            else if (b->startup_finish_far &&
                c.core.pc==(b->startup_far_source.jp?0x420fu:0x4212u))
                b->startup_phase=START_FINISH_RETURN;
            else if (b->startup_reference_far &&
                c.core.pc==(b->startup_far_source.jp?0xd83eu:0xd851u)) {
                b->startup_reference_far=false; b->startup_phase=START_IDLE;
            }
            else if (b->startup_nested_far && c.core.pc==0xcf02u)
                b->startup_phase=START_IDLE;
            else if (b->startup_nested_far &&
                (c.core.pc==(b->startup_far_source.jp?0xce0cu:0xce1fu) ||
                 c.core.pc==(b->startup_far_source.jp?0xce07u:0xce1au) ||
                 c.core.pc==(b->startup_far_source.jp?0xcbbau:0xcbcdu) ||
                 c.core.pc==(b->startup_far_source.jp?0xcbc4u:0xcbd7u) ||
                 c.core.pc==(b->startup_far_source.jp?0xcbebu:0xcbfeu) ||
                 c.core.pc==(b->startup_far_source.jp?0xcbf2u:0xcc05u) ||
                 (b->startup_play_far && c.core.pc==(b->startup_far_source.jp?0x5da2u:0x5da4u)))) {
                b->startup_nested_far=false; b->startup_phase=START_IDLE;
            }
            else if (b->startup_far_source.jp && c.core.pc==0xdb31u &&
                c.core.sp==0xeeu && h->bus.mpr[6]==0x6au &&
                startup_jp_stack_word(&h->bus,0x21efu,0x4577u) &&
                startup_jp_stack_word(&h->bus,0x21f1u,0xce5cu)) {
                /* The selected display's enclosing frame resumes in
                 * bank $6A at $DB31, using the existing JP dispatcher. */
                b->startup_low_jp_resume=true;
                b->startup_phase=START_IDLE;
            }
            else if (b->startup_far_source.jp && c.core.pc==0xdb85u &&
                c.core.sp==0xeeu && h->bus.mpr[6]==0x6au &&
                gr_low_jp_return_outer(&h->bus) && h->bus.mpr[5]==0x70u) {
                b->startup_low_jp_resume=true; b->startup_phase=START_IDLE;
            }
            else if (b->startup_far_source.jp && c.core.pc==0xdb07u &&
                c.core.sp==0xeeu && h->bus.mpr[6]==0x6au)
                b->startup_phase=START_IDLE;
            else if (b->startup_far_source.jp && c.core.pc==0xd9c1u &&
                c.core.sp==0xeau && h->bus.mpr[6]==0x6au)
                b->startup_phase=START_IDLE;
            else if (b->startup_low_us_resume && !b->startup_far_source.jp &&
                c.core.pc==0x4208u && c.core.sp==0xfdu && h->bus.mpr[6]==0x69u) {
                b->startup_low_us_resume=false; b->startup_phase=START_SCENE_REFRESH;
            } else if (b->startup_play_far && c.core.pc==(b->startup_far_source.jp?0x4205u:0x4208u)) {
                b->startup_play_far=false; b->startup_phase=START_SCENE_REFRESH;
            } else if (b->startup_scene_far && c.core.pc==0x415eu) {
                b->startup_scene_far=false; b->startup_phase=START_IDLE;
            } else goto invalid;
        }
        break;
    }
    case START_AFTER: {
        TheronV1ColdCpu cpu=startup_cold(c);
        TheronV1StartupAfterBatResult r=theron_v1_startup_after_bat_timed_step(
            &b->startup_after_source,&h->bus,&cpu,&cycles);
        if (r==THERON_AFTER_BAT_INVALID) goto invalid;
        if (r==THERON_AFTER_BAT_FAR_CALL) {
            b->startup_saved_mpr6=h->bus.mpr[6]; b->startup_phase=START_FAR;
            /* No instruction was executed. The next step samples the same
             * boundary before the far owner performs its JSR. */
            *out=THERON_BOOT_BRIDGE_STEP; return true;
        }
        c=startup_cpu(cpu); break;
    }
    case START_CLEAR: {
        uint16_t pc=c.core.pc;
        TheronV1StartupClearResult r=theron_v1_startup_clear_step(
            &b->startup_clear_source,&b->startup_clear,&c,h->bus.mpr,&io);
        if (r==THERON_START_CLEAR_INVALID) goto invalid;
        cycles=theron_v1_startup_clear_cycles(pc,previous);
        if (r==THERON_START_CLEAR_MAPPER) b->startup_phase=START_MAPPER;
        break;
    }
    case START_MAPPER: {
        unsigned off=(uint16_t)(c.core.pc-(b->startup_mapper_source.jp?0x44e7u:0x44edu));
        TheronV1StartupMapperResult r=theron_v1_startup_mapper_step(
            &b->startup_mapper_source,&b->startup_mapper,&c,h->bus.mpr,&io);
        if (r==THERON_START_MAPPER_INVALID) goto invalid;
        switch (off) {
        case 0: cycles=3; break;
        case 1: cycles=3; break;
        case 2: cycles=2; break;
        case 3: cycles=4; break;
        case 5: cycles=5; break;
        case 7: case 8: cycles=4; break;
        case 9: cycles=7; break;
        default: goto invalid;
        }
        if (r==THERON_START_MAPPER_RETURN) b->startup_phase=START_CLEAR_TAIL;
        break;
    }
    case START_CLEAR_TAIL: {
        TheronV1StartupClearTailResult r=theron_v1_startup_clear_tail_step(
            &b->startup_clear_source,&b->startup_clear_tail,&c,h->bus.mpr,&io,&cycles);
        if (r==THERON_START_TAIL_INVALID) goto invalid;
        if (r==THERON_START_TAIL_WAIT) {
            b->startup_wait_resume=START_CLEAR_TAIL; b->startup_phase=START_WAIT;
        }
        if (r==THERON_START_TAIL_RETURN) b->startup_phase=START_RESTORE;
        break;
    }
    case START_SCENE_REFRESH: {
        TheronV1ColdCpu cpu=startup_cold(c);
        if (!theron_v1_startup_scene_refresh_step(&b->startup_after_source,
                &h->bus,&cpu,&cycles)) goto invalid;
        c=startup_cpu(cpu);
        if (cpu.pc==(b->startup_far_source.jp?0x4210u:0x4213u))
            b->startup_phase=START_IDLE;
        break;
    }
    case START_GAME_ENTRY: {
        TheronV1ColdCpu cpu=startup_cold(c);
        if (!theron_v1_startup_game_entry_step(&b->startup_after_source,
                &h->bus,&cpu,&cycles)) goto invalid;
        c=startup_cpu(cpu);
        if (cpu.pc==0x4050u) b->startup_phase=START_IDLE;
        /* $4045 is the explicit unsupported negative-flag far call. */
        else if (cpu.pc==0x4045u) {
            b->startup_game_far=true; b->startup_saved_mpr6=h->bus.mpr[6];
            b->startup_phase=START_FAR;
        }
        break;
    }
    case START_GAME_TARGET: {
        TheronV1ColdCpu cpu=startup_cold(c);
        if (!theron_v1_startup_game_target_step(&b->startup_after_source,
                &h->bus,&cpu,&cycles)) goto invalid;
        c=startup_cpu(cpu);
        if (cpu.pc==(b->startup_far_source.jp?0xdc6fu:0xde21u)) {
            /* The serializer owns the live frame from here and replaces
             * the loaded program after its CD read. */
            uint8_t lo,hi;
            if (theron_v1_scene_cold_bus_read(&h->bus,0x21fe,&lo) && lo==0x88u &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21ff,&hi) && hi==0x40u) {
                /* The subsequent CD read replaces this main-loop program.
                 * The game owner handles the serializer and post-CD boot. */
                b->game.scene_main_waiting=false;
                b->game.scene_init_active=false;
                b->game.scene_main_active=false;
                b->phase=BOOT_GAME;
            }
            b->startup_game_far=false; b->startup_phase=START_IDLE;
        } else if (cpu.pc==0xe02du || cpu.pc==0xe018u)
            b->startup_phase=START_GAME_HW;
        else if (cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u))
            b->startup_phase=START_RESTORE;
        break;
    }
    case START_FINISH_CLEAR: {
        TheronV1ColdCpu cpu=startup_cold(c);
        if (!theron_v1_startup_finish_clear_step(&b->startup_after_source,
                &h->bus,&cpu,&cycles)) goto invalid;
        c=startup_cpu(cpu);
        if (cpu.pc==(b->startup_far_source.jp?0x4622u:0x4628u))
            b->startup_phase=START_RESTORE;
        break;
    }
    case START_FINISH_RETURN: {
        TheronV1ColdCpu cpu=startup_cold(c);
        if (!theron_v1_startup_finish_return_step(&b->startup_after_source,
                &h->bus,&cpu,&cycles)) goto invalid;
        c=startup_cpu(cpu);
        b->startup_finish_far=false; b->startup_phase=START_IDLE;
        break;
    }
    case START_LIVE_JP_RETURN: {
        /* $5DEE returns to the live $A415 caller. The outer glyph frame
         * belongs to this display, rather than the scene-main dispatcher. */
        TheronV1ColdCpu cpu=startup_cold(c);
        if (!b->startup_far_source.jp || h->bus.mpr[0]!=0xff ||
            h->bus.mpr[1]!=0xf8 || h->bus.mpr[2]!=0x68 ||
            h->bus.mpr[5]!=0x71 || h->bus.mpr[6]!=0x6c || h->bus.mpr[7]!=0 ||
            !live_jp_return_host_frame(&io)) goto invalid;
        switch(cpu.pc) {
        case 0x5dee: {
            uint8_t lo,hi;
            if(cpu.sp!=0xd2 || !live_jp_far_host_frame(&io) ||
                !gr_pop(&h->bus,&cpu,&lo) || !gr_pop(&h->bus,&cpu,&hi))
                goto invalid;
            cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); cycles=7;
            break;
        }
        case 0xa418:
            if(cpu.sp!=0xd4 || !gr_code(&h->bus,0x5dee,(const uint8_t[]){0x60},1) ||
                !gr_code(&h->bus,0xa418,(const uint8_t[]){0xad,0x73,0x28,0x85,0x9d,0x64,0x9e,0xa5,0x07},9) ||
                !theron_v1_scene_cold_bus_read(&h->bus,0x2873,&cpu.a)) goto invalid;
            gr_nz(&cpu,cpu.a); cpu.pc+=3; cycles=5; break;
        case 0xa41b:
            if(cpu.sp!=0xd4 || !theron_v1_scene_cold_bus_write(&h->bus,0x209d,cpu.a))
                goto invalid;
            cpu.pc+=2; cycles=4; break;
        case 0xa41d:
            if(cpu.sp!=0xd4 || !theron_v1_scene_cold_bus_write(&h->bus,0x209e,0))
                goto invalid;
            cpu.pc+=2; cycles=4; break;
        case 0xa41f:
            if(cpu.sp!=0xd4 || !theron_v1_scene_cold_bus_read(&h->bus,0x2007,&cpu.a))
                goto invalid;
            gr_nz(&cpu,cpu.a); cpu.pc+=2; cycles=4;
            b->startup_phase=START_IDLE; break;
        default: goto invalid;
        }
        c=startup_cpu(cpu);
        break;
    }
    case START_SCENE_RTS: {
        TheronV1ColdCpu cpu=startup_cold(c);
        if (!theron_v1_startup_scene_return_step(&b->startup_after_source,
                &h->bus,&cpu,&cycles)) goto invalid;
        c=startup_cpu(cpu);
        b->startup_phase=START_IDLE;
        break;
    }
    case START_POST: {
        TheronV1StartupPostResult r=theron_v1_startup_post_clear_step(
            &b->startup_clear_source,&c,h->bus.mpr,&io,&cycles);
        if (r==THERON_START_POST_INVALID) goto invalid;
        if (r==THERON_START_POST_RETURN) b->startup_phase=START_IDLE;
        break;
    }
    default: goto invalid;
    }
    if (ctx.failed || !cycles) goto invalid;
    h->cpu=startup_cold(c); b->previous=previous;
    b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
    *out=THERON_BOOT_BRIDGE_STEP; return true;
invalid:
    if (b->trace_enabled)
        fprintf(stderr,"WORLD startup boundary phase=%u pc=%04x live-pc=%04x sp=%02x "
            "mpr3=%02x mpr6=%02x wait-next=%04x wait-return=%04x bus-failed=%u cycles=%u\n",
            b->startup_phase,c.core.pc,h->cpu.pc,c.core.sp,h->bus.mpr[3],
            h->bus.mpr[6],b->startup_wait_next,b->startup_wait_return,ctx.failed,cycles);
    if (b->trace_enabled)
        fprintf(stderr,"WORLD startup owners c7=%u c7-child=%u sprite=%u "
            "sprite-child=%u selected-sprite=%u clip-phase=%u target=%u "
            "object=%u object-inner=%u object-deep=%u object-lookup=%u\n",
            b->startup_c7_far,b->startup_c7_child_far,b->startup_sprite_far,
            b->startup_sprite_child_far,b->startup_c7_sprite_active,
            b->startup_sprite_clip_phase,b->startup_target_far,b->startup_object_far,
            b->startup_object_inner_far,b->startup_object_deep_far,b->startup_object_lookup_far);
    *out=boundary(b,0); return true;
}

/* The bridge exists before the game program is loaded. Admit the input
 * mode only at the source-owned main-loop entry, then retain it across
 * interrupt and service excursions. */
static bool gameplay_entry(const TheronV1NativeBootBridge *b)
{
    if (!b || b->failed || b->boundary || b->phase!=BOOT_GAME) return false;
    const TheronV1SceneColdHost *h=&b->stage.runtime.host;
    if (h->cpu.pc!=0x4050u ||
        !theron_v1_native_scene_main_owns(&b->game.scene_main_source,&h->bus,0x4050u))
        return false;
    TheronV1SceneColdMappedBus bus=h->bus;
    for (unsigned i=0;i<3;i++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(&bus,
                (uint16_t)(0x4050u+i),&v) || v!=b->game.scene_main_source.main[i])
            return false;
    }
    return true;
}
static void observe_gameplay_entry(TheronV1NativeBootBridge *b)
{
    if (gameplay_entry(b)) b->gameplay_ready=true;
}
bool theron_v1_native_boot_bridge_gameplay_ready(const TheronV1NativeBootBridge *b)
{
    return b && !b->failed && !b->boundary && (b->gameplay_ready || gameplay_entry(b));
}

/* The selected tile routines remap MPR5 while retaining the
 * wait caller's original bank and outer frame. */
static bool lub_wait_scene_frame(TheronV1SceneColdMappedBus *bus,
    const TheronV1ColdCpu *cpu)
{
    if (!bus || bus->mpr[5]<0x68u || bus->mpr[5]>0x87u) return false;
    TheronV1SceneColdMappedBus anchor=*bus;
    anchor.mpr[5]=0x70u;
    return lub_wait_zero_frame(&anchor,cpu);
}

TheronV1BootBridgeResult theron_v1_native_boot_bridge_step(TheronV1NativeBootBridge *b,uint64_t budget)
{
    if (!b || b->failed || budget<32u) return THERON_BOOT_BRIDGE_ERROR;
    if (b->boundary) return THERON_BOOT_BRIDGE_BOUNDARY;
    b->started=true;
    observe_gameplay_entry(b);
    TheronV1ColdStage2Timed *t=&b->stage.stage2;
    TheronV1SceneColdHost *h=t->host;
    if (t->audio->line->between_frames) return THERON_BOOT_BRIDGE_FRAME;
    trace_cd_event(b,h);
    /* A scene call may be interrupted by CD IRQ2 or a System Card
     * IRQ1 that dispatches the Track 02 RAM handler. The fragment owns
     * those clocks and the interrupted CPU until its RTI completes. */
    if (b->startup_scene_irq && b->phase!=BOOT_RAM_IRQ) {
        if (b->irq_active) {
            TheronV1CpuIrqSample sample; bool handled=false;
            TheronV1BootBridgeResult q=fragment_irq(b,&sample,&handled,budget);
            if (!handled) return fail(b);
            return q;
        }
        b->startup_scene_game.previous_p=b->previous;
        b->startup_scene_irq=false;
    }
    if (b->startup_scene_active && !b->startup_scene_irq && b->phase==BOOT_LOADED) {
        uint16_t vec=0;
        TheronV1NativeGameTimed *sg=&b->startup_scene_game;
        /* The command's inline far descriptor belongs to START_FAR.
         * Yield before its JSR so that owner pushes the actual return. */
        if (!b->remaining && sg->scene_phase==73u &&
            sg->scene_command_reference_active && b->startup_deep_far &&
            !b->startup_command_far && !b->startup_far.active &&
            h->bus.mpr[6]==0x6eu && h->cpu.sp==0xe6u &&
            (h->cpu.pc==0xc458u || h->cpu.pc==0xc466u)) {
            if (!theron_v1_native_game_command_slot_frame(&h->bus,b->startup_far_source.jp))
                return boundary(b,0);
            b->startup_scene_active=false;
            b->startup_command_far=true;
            b->startup_phase=START_FAR;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Clock drains retain the preceding PC without executing it again. */
        if (!t->pending_master && !sg->scene_prelude_remaining && !sg->colors_remaining)
            trace_loaded(b,h);
        /* The timed owner may enter IRQ1 in this step. Preserve the
         * pre-entry state for the RAM IRQ handoff. */
        TheronV1ColdCpu before=h->cpu;
        uint8_t before_mpr[8];
        memcpy(before_mpr,h->bus.mpr,8);
        bool entering=!sg->irq.entered;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            sg,b->speed,budget,&vec);
        if (entering && sg->irq.entered) {
            b->interrupted=before;
            memcpy(b->mpr,before_mpr,8);
        }
        if (r==THERON_NATIVE_GAME_TIMED_IRQ_OTHER && vec==0xfff6u) {
            b->previous=sg->previous_p;
            TheronV1CpuIrqSample sample; bool handled=false;
            TheronV1BootBridgeResult q=fragment_irq(b,&sample,&handled,budget);
            if (!handled) return fail(b);
            if (b->irq_active) b->startup_scene_irq=true;
            return q;
        }
        if (r==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER && h->cpu.pc==0x3b36u &&
            sg->irq.entered && sg->irq.dispatched && !sg->irq.remaining_master) {
            b->irq=sg->irq;
            sg->irq=(TheronV1NativeResetIrqEntry){0};
            b->irq_active=true; b->irq2_active=false;
            b->startup_scene_irq=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && sg->scene_phase==76u &&
            !sg->irq.entered && !sg->scene_prelude_remaining &&
            h->cpu.sp==0xe6u && h->bus.mpr[6]==0x6eu &&
            h->cpu.pc==(b->startup_far_source.jp?0xc466u:0xc474u)) {
            if (b->startup_command_far || b->startup_far.active ||
                !theron_v1_native_game_command_slot_frame(&h->bus,b->startup_far_source.jp))
                return boundary(b,0);
            b->startup_scene_active=false;
            b->startup_command_far=true; b->startup_command_followup_far=true;
            b->startup_phase=START_FAR;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_FRAME) return THERON_BOOT_BRIDGE_FRAME;
        if (r==THERON_NATIVE_GAME_TIMED_STEP && b->startup_play_far &&
            !b->startup_scene_game.scene_phase && !sg->scene_prelude_remaining &&
            !sg->irq.entered && h->cpu.sp==b->startup_scene_sp &&
            ((h->cpu.pc==(b->startup_far_source.jp?0xcbcbu:0xcbdeu) &&
              h->bus.mpr[6]==0x6au &&
              startup_selected_tail_frame(&h->bus,h->cpu.sp,b->startup_far_source.jp)) ||
             h->cpu.pc==0xcc70u || h->cpu.pc==0xcbebu ||
             h->cpu.pc==(b->startup_far_source.jp?0xcc32u:0xcc45u) ||
             h->cpu.pc==0xcadau || h->cpu.pc==0xcae1u || h->cpu.pc==0xcae6u ||
             h->cpu.pc==0xcafau || h->cpu.pc==0xcb14u || h->cpu.pc==0xcbafu ||
             h->cpu.pc==0xcb35u || h->cpu.pc==0xcbc7u || h->cpu.pc==0xcbd5u ||
             h->cpu.pc==0xcc75u ||
             h->cpu.pc==(b->startup_far_source.jp?0xcdcfu:0xcde2u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcde5u:0xcdf8u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcdf2u:0xce05u))) {
            b->previous=sg->previous_p;
            b->startup_scene_active=false;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_STEP &&
            h->cpu.pc==(b->startup_far_source.jp?0x494bu:0x4951u) &&
            b->startup_scene_sp==0xe6u && h->cpu.sp==0xe6u &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6bu &&
            !sg->scene_prelude_remaining && !sg->irq.entered &&
            sg->scene_main_waiting && sg->scene_main_resume_pc==h->cpu.pc &&
            sg->scene_main_resume_sp==h->cpu.sp && !t->pending_master &&
            !t->service_wait) {
            StartupBus ctx={&h->bus,false};
            TheronV1HostCpuIrqBus io={.context=&ctx,.peek=startup_read};
            if (!theron_v1_startup_selected_outline_return_frame(
                    &io,h->cpu.sp,b->startup_far_source.jp) || ctx.failed)
                return boundary(b,0);
            b->previous=sg->previous_p;
            b->startup_scene_active=false;
            b->startup_c7_prefix_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_STEP &&
            h->cpu.pc==(b->startup_far_source.jp?0x420au:0x420du) &&
            !b->startup_scene_game.scene_prelude_remaining &&
            !b->startup_scene_game.irq.entered &&
            b->startup_scene_game.scene_main_active &&
            (h->cpu.sp==b->startup_scene_sp ||
             (h->cpu.sp==0xfdu && h->bus.mpr[6]==0x69u && !sg->pose_far.phase &&
              sg->pose_far.caller==(b->startup_far_source.jp?0x5d85u:0x5d87u)))) {
            bool selected_finish=h->cpu.sp==0xfdu && h->bus.mpr[6]==0x69u &&
                !sg->pose_far.phase &&
                sg->pose_far.caller==(b->startup_far_source.jp?0x5d85u:0x5d87u);
            if (h->cpu.sp!=b->startup_scene_sp || (b->startup_play_far && selected_finish)) {
                uint8_t lo,hi;
                if (!theron_v1_scene_cold_bus_read(&h->bus,0x21feu,&lo) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x21ffu,&hi) ||
                    lo!=0x3fu || hi!=0x40u) return boundary(b,0);
            }
            /* The selected-slot return has unwound the play call and
             * reached the startup finish with the $403F frame live. */
            if (selected_finish) b->startup_play_far=false;
            b->previous=b->startup_scene_game.previous_p;
            b->startup_scene_active=false;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_STEP) return THERON_BOOT_BRIDGE_STEP;
        if (r==THERON_NATIVE_GAME_TIMED_MAIN_CALL && h->cpu.pc==0x4185u &&
            !b->startup_scene_game.scene_prelude_remaining &&
            !b->startup_scene_game.irq.entered &&
            b->startup_scene_game.scene_main_waiting && h->cpu.sp==b->startup_scene_sp) {
            b->previous=b->startup_scene_game.previous_p;
            b->startup_scene_active=false;
            if (b->trace_enabled)
                fprintf(stderr,"WORLD startup scene returned pc=%04x sp=%02x mpr3=%02x mpr4=%02x\n",
                    h->cpu.pc,h->cpu.sp,h->bus.mpr[3],h->bus.mpr[4]);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_SCENE_CALL &&
            (h->cpu.pc==0x416eu || h->cpu.pc==0x418au || h->cpu.pc==0x418fu) &&
            !b->startup_scene_game.scene_prelude_remaining &&
            !b->startup_scene_game.irq.entered &&
            !b->startup_scene_game.scene_phase &&
            h->cpu.sp==b->startup_scene_sp) {
            /* The far owner has returned through the live inline descriptor.
             * The startup caller resumes after the seven-byte call record. */
            b->previous=b->startup_scene_game.previous_p;
            b->startup_scene_active=false;
            if (b->trace_enabled)
                fprintf(stderr,"WORLD startup scene returned pc=%04x sp=%02x mpr3=%02x mpr4=%02x\n",
                    h->cpu.pc,h->cpu.sp,h->bus.mpr[3],h->bus.mpr[4]);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_FAILED) {
            if (b->trace_enabled)
                fprintf(stderr,"WORLD startup scene fault pc=%04x sp=%02x "
                    "init=%u subphase=%u main=%u wait=%u call=%u debt=%llu\n",
                    h->cpu.pc,h->cpu.sp,sg->scene_init_active,sg->scene_init_subphase,
                    sg->scene_main_active,sg->scene_main_waiting,sg->scene_prelude_call,
                    (unsigned long long)sg->scene_prelude_remaining);
            return fail(b);
        }
        if (b->trace_enabled)
            fprintf(stderr,"WORLD startup scene result=%d pc=%04x vector=%04x phase=%u "
                "main=%u wait=%u init=%u scene=%u call=%u service=%u debt=%llu\n",
                r,h->cpu.pc,vec,sg->scene_phase,sg->scene_main_active,
                sg->scene_main_waiting,sg->scene_init_active,sg->scene_phase,
                sg->scene_prelude_call,sg->service_pending,(unsigned long long)t->pending_master);
        return boundary(b,vec);
    }
    if (b->borrowed_game_irq) {
        uint16_t vec=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &b->borrowed_game,b->speed,budget,&vec);
        if (r==THERON_NATIVE_GAME_TIMED_FAILED) return fail(b);
        if (!b->borrowed_game.irq.entered && r==THERON_NATIVE_GAME_TIMED_STEP) {
            TheronV1ColdCpu *a=&b->interrupted,*c=&h->cpu;
            if (a->pc!=c->pc || a->sp!=c->sp || a->a!=c->a || a->x!=c->x ||
                a->y!=c->y || ((a->p^c->p)&~0x10u) || memcmp(b->mpr,h->bus.mpr,8))
                return fail(b);
            b->borrowed_game_irq=false;
            if (b->irq1_over_irq2) restore_irq2_owner(b);
            else b->previous=c->p;
        }
        if (r==THERON_NATIVE_GAME_TIMED_FRAME) return THERON_BOOT_BRIDGE_FRAME;
        if (r==THERON_NATIVE_GAME_TIMED_STEP) return THERON_BOOT_BRIDGE_STEP;
        if (b->trace_enabled)
            fprintf(stderr,"WORLD borrowed irq result=%d pc=%04x entered=%u dispatched=%u "
                "base=%04x end=%u display-done=%u palette-done=%u\n",
                r,h->cpu.pc,b->borrowed_game.irq.entered,b->borrowed_game.irq.dispatched,
                b->borrowed_game.game_irq_base,b->borrowed_game.game_irq_end,b->borrowed_game.display_done,
                b->borrowed_game.palette_done);
        return boundary(b,vec);
    }
    if (b->phase==BOOT_GAME) {
        /* CD loading can replace the code at $4014 while the game owner
         * retains the caller. Transfer only after its clock debt drains. */
        if (h->cpu.pc==0x4014u && !t->pending_master && !b->game.service_pending) {
            uint8_t op;
            if (theron_v1_scene_cold_bus_read(&h->bus,0x4014,&op) && op==0x68u) {
                b->previous=b->game.previous_p; b->gameplay_ready=false; b->phase=BOOT_LOADED;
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
            /* The resident DMS-SG.001 dispatcher owns its own JSR
             * frame. Resume the game executor after the real BM body returns;
             * the startup service is reserved for startup_call_active. */
            if (pc==0xe02du && b->game.save_boot_phase==3u) {
                b->save_boot_fade=true;
                b->save_boot_fade_finished=false;
                b->phase=BOOT_LOADED;
            } else if (pc==0xe0d8u && b->game.save_boot_phase==5u) {
                b->save_boot_psg=true; b->save_boot_psg_finished=false;
                b->phase=BOOT_LOADED;
            } else if ((pc==0xe04e || pc==0xe051) && h->bus.mpr[6]==0x6d &&
                !t->startup_call_active) {
                if (!theron_v1_native_bm_begin(&b->bm,t,false,b->speed)) return fail(b);
                b->bm_loaded=true; b->bm_game=true; b->phase=BOOT_BM;
            } else if (pc==0xe057 || pc==0xe04b || pc==0xe051 || pc==0xe048) {
                if (!theron_v1_native_startup_bm_begin(&b->bm,t,b->speed)) return fail(b);
                b->phase=BOOT_BM;
            } else if (pc==0xe07b) b->phase=BOOT_COLORS;
            else if (pc==0xe04e || pc==0xe054) {
                if (!theron_v1_native_bm_begin(&b->bm,t,pc==0xe054,b->speed)) return fail(b);
                b->previous=b->game.previous_p; b->phase=BOOT_BM;
            } else if (pc==0xe009 || pc==0xe00f || pc==0xec05 || pc==0xf104) {
                if (!theron_v1_native_cd_begin(&b->cd,t)) return fail(b);
                b->cd_save_game=pc==0xe009u &&
                    theron_v1_native_save_manager_cd_request(&h->bus,h->cpu.sp);
                b->previous=b->game.previous_p; b->phase=BOOT_CD;
            } else return boundary(b,0);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (r==THERON_NATIVE_GAME_TIMED_SCENE_CALL) return boundary(b,0);
        /* Admit the source-qualified save call from the main loop. Other
         * service bodies retain their existing boundary. */
        if (r==THERON_NATIVE_GAME_TIMED_MAIN_CALL) {
            if (b->startup_far_source.jp && h->cpu.pc==0x45ddu &&
                h->cpu.sp==0xd0u && h->bus.mpr[6]==0x6cu &&
                b->startup_scene_game.scene_main_waiting && b->startup_scene_game.scene_main_resume_pc==0x5deeu &&
                b->startup_scene_game.scene_main_resume_sp==0xd2u && !b->startup_scene_game.irq.entered &&
                !b->startup_scene_game.scene_prelude_remaining && !t->service_wait && !t->pending_master &&
                collision_glyph_mapper_frame(&h->bus,true,0xd8u)) {
                StartupBus ctx={&h->bus,false};
                TheronV1HostCpuIrqBus io={.context=&ctx,.peek=startup_read};
                if(!live_jp_far_host_frame(&io) || ctx.failed) return boundary(b,0);
                b->startup_scene_active=false;
                b->startup_live_jp_glyph_far=true;
                /* The glyph owner has already executed the JSR. The
                 * gateway owns its pushed return from this point. */
                b->startup_far=(TheronV1StartupFarEntry){.next_pc=0x45dd,
                    .caller=0x5de9,.saved_mpr6=0x6c,.active=true};
                b->startup_phase=START_FAR;
                return THERON_BOOT_BRIDGE_STEP;
            }
            /* The $4084 main-loop call enters the same resident program
             * as $4045. The far wrapper has already installed its frame.
             * Continue the source-qualified prologue before transferring
             * to the game-owned serializer. */
            uint16_t target=b->startup_far_source.jp?0xdc60u:0xde12u;
            uint8_t lo,hi,op,dl,dh;
            if (h->cpu.pc==target && h->cpu.sp==0xfau &&
                b->game.scene_main_waiting && !t->pending_master &&
                !b->game.scene_prelude_remaining && h->bus.mpr[2]==0x68u &&
                h->bus.mpr[6]==0x6du &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21fb,&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21fc,&hi) &&
                lo==(b->startup_far_source.jp?0x21u:0x27u) && hi==0x46u &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21fd,&op) && op==0x69u &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21fe,&lo) && lo==0x88u &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21ff,&hi) && hi==0x40u &&
                theron_v1_scene_cold_bus_read(&h->bus,0x4084,&op) && op==0x20u &&
                theron_v1_scene_cold_bus_read(&h->bus,0x4087,&dl) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x4088,&dh) &&
                dl==(b->startup_far_source.jp?0x60u:0x12u) &&
                dh==(b->startup_far_source.jp?0xbcu:0xbeu)) {
                b->previous=b->game.previous_p;
                b->startup_game_far=true;
                b->startup_phase=START_GAME_TARGET;
                b->phase=BOOT_LOADED;
                return THERON_BOOT_BRIDGE_STEP;
            }
            return boundary(b,0);
        }
        if (r==THERON_NATIVE_GAME_TIMED_UNSUPPORTED || r==THERON_NATIVE_GAME_TIMED_IRQ_OTHER ||
            r==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) return boundary(b,vec);
        return fail(b);
    }
    if (b->phase==BOOT_STARTUP) {
        TheronV1ColdStage2TimedResult r=theron_v1_cold_stage2_timed_startup_wait_step(
            t,b->speed,budget,&b->previous);
        if (r==THERON_STAGE2_TIMED_READY) {
            if (b->loaded_startup_bm) {
                b->loaded_startup_bm=false; b->phase=BOOT_LOADED;
                return THERON_BOOT_BRIDGE_STEP;
            }
            return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
        }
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
                b->bm_loaded=false;
                if (b->bm_game) {
                    b->bm_game=false;
                    return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
                }
                b->previous=h->cpu.p; b->phase=BOOT_LOADED;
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
            if ((h->cpu.pc==0xdf29u || h->cpu.pc==0xdd77u) &&
                theron_v1_native_save_manager_owns(&h->bus,h->cpu.pc))
                return finish_save_cd(b);
            if (h->cpu.pc==0x3843u ||
                (h->cpu.pc==0x3a07u && theron_v1_syscard_cd_inline_source(&h->bus)) ||
                (h->cpu.pc==0x4093u && theron_v1_syscard_cd_reset_call(&h->bus))) {
                b->phase=BOOT_LOADED; b->previous=h->cpu.p;
                return THERON_BOOT_BRIDGE_STEP;
            }
            return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
        }
        if (r==THERON_NATIVE_CD_HANDOFF) {
            /* The final save boot CD_EXEC replaced its own caller and
             * jumped into the newly loaded program. Its next game entry
             * must not retain the old serializer's terminal phase. */
            if (b->game.save_boot_phase==13u && h->cpu.pc==0x4000u &&
                h->cpu.sp==0xffu && h->bus.mpr[2]==0x80u)
                b->game.save_boot_phase=0;
            b->previous=h->cpu.p; b->phase=BOOT_LOADED;
            return THERON_BOOT_BRIDGE_STEP;
        }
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
        if (b->ram_done) return finish_ram_irq(b);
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
        if (b->phase==BOOT_LOADED && b->save_boot_psg_finished) {
            b->save_boot_psg=false; b->save_boot_psg_finished=false;
            b->game.save_boot_phase=6u; t->service_wait=false;
            return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
        }
        if (b->phase==BOOT_LOADED && b->save_boot_fade_finished) {
            b->save_boot_fade=false; b->save_boot_fade_finished=false;
            b->game.save_boot_phase=4u;
            t->service_wait=false;
            return resume_game(b) ? THERON_BOOT_BRIDGE_STEP : fail(b);
        }
        if (b->tia.active) return step_loaded_tia(b,budget);
        /* The two clip calls after the second US bitmap retain their
         * $4B35/$4B3E inline pointers. Qualify them before other clip owners. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (theron_v1_startup_low_us_4b33_frame(&h->bus) ||
             ((h->cpu.pc==0xc1f4u || h->cpu.pc==0xc1f5u) &&
              h->bus.mpr[6]==0x69u && lub_word(&h->bus,0x2003u,0xc1e2u)))) {
            uint16_t pc=h->cpu.pc;
            bool pointer=lub_word(&h->bus,0x2001u,0x4b35u) ||
                         lub_word(&h->bus,0x2001u,0x4b3eu);
            bool clip=pointer && lub_word(&h->bus,0x2003u,0xc1e2u);
            bool call=((pc==0x4b33u || pc==0x4b36u || pc==0x4b38u ||
                        pc==0x4b3au || pc==0x4b3cu) && h->cpu.sp==0xe4u) ||
                ((pc==0xc1dfu || pc==0xc1e2u) && h->cpu.sp==0xe2u &&
                 (clip || lub_word(&h->bus,0x21e3u,0x4b35u) ||
                          lub_word(&h->bus,0x21e3u,0x4b3eu)));
            bool helper=lub_wait_bitmap_helper_owns(pc) &&
                (lub_word(&h->bus,0x21e1u,0xc1e1u) || clip);
            bool post=clip && ((pc==0xc1e5u || pc==0xc1e7u || pc==0xc1eeu ||
                pc==0xc1f0u || pc==0xc1f1u || pc==0xc1f4u || pc==0xc1f5u ||
                pc==0xc1f7u || pc==0xc1fau || pc==0xc1fdu) && h->cpu.sp<=0xe2u);
            bool clear=clip && pc>=0x5919u && pc<=0x5927u &&
                lub_word(&h->bus,0x21e1u,0xc1f9u);
            bool zero=pc>=0x59a5u && pc<=0x59b8u &&
                (pointer || (lub_word(&h->bus,0x2003u,0x4b36u) ||
                             lub_word(&h->bus,0x2003u,0x4b3cu) ||
                             lub_word(&h->bus,0x2003u,0x4b45u)));
            bool clip_call=clip && pc==0xc3a5u && h->cpu.sp==0xe0u &&
                lub_word(&h->bus,0x21e1u,0xc1e4u);
            bool clip_work=clip && theron_v1_startup_low_us_4b33_clip_frame(&h->bus,&h->cpu);
            bool finish=clip && ((pc>=0xc3f8u && pc<0xc515u && h->cpu.sp<=0xe0u &&
                lub_word(&h->bus,0x21e1u,0xc1e4u)) ||
                theron_v1_startup_low_us_4b33_finish_clip_frame(&h->bus,&h->cpu) ||
                theron_v1_startup_low_us_4b33_finish_second_clip_frame(&h->bus,&h->cpu) ||
                theron_v1_startup_low_us_4b33_finish_nested_clip_frame(&h->bus,&h->cpu) ||
                theron_v1_startup_low_us_4b33_finish_final_clip_frame(&h->bus,&h->cpu) ||
                theron_v1_startup_low_us_4b33_finish_multiply_frame(&h->bus,&h->cpu));
            bool clip_tai=clip && pc==0xc39eu && h->cpu.sp==0xe0u;
            if (call || helper || post || clear || zero || clip_call || clip_work || finish || clip_tai) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if (clip_tai) {
                    if (!theron_v1_startup_low_us_4b33_clip_tai(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (post && pc==0xc1e7u) {
                    if (!theron_v1_startup_low_us_4b33_clip_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                bool ok=false;
                if (call) ok=theron_v1_startup_low_us_4b33_call(&h->bus,&h->cpu,&cycles);
                else if (helper) ok=theron_v1_startup_low_us_4b33_helper(&h->bus,&h->cpu,&cycles);
                else if (post) ok=theron_v1_startup_low_us_4b33_clip_post(&h->bus,&h->cpu,&cycles);
                else if (clear) ok=theron_v1_startup_low_us_4b33_clip_clear_step(&h->bus,&h->cpu,&cycles);
                else if (zero) ok=theron_v1_startup_low_us_4b33_zero_step(&h->bus,&h->cpu,&cycles);
                else if (clip_call) ok=theron_v1_startup_low_us_4b33_clip_call(&h->bus,&h->cpu,&cycles);
                else if (finish) {
                    TheronV1NativeSceneClipFinishResult r=theron_v1_startup_low_us_4b33_finish_step(
                        &b->game.scene_clip_finish,&h->bus,&h->cpu,&cycles);
                    ok=r!=THERON_NATIVE_CLIP_FINISH_INVALID;
                }
                else if (pc>=0xc200u && pc<0xc247u) ok=theron_v1_startup_low_us_4b33_clip_descriptor_step(
                    &h->bus,&h->cpu,&cycles);
                else if (pc>=0x44edu && pc<=0x4500u) ok=theron_v1_startup_low_us_4b33_clip_descriptor_step(
                    &h->bus,&h->cpu,&cycles);
                else if (pc>=0xc247u && pc<=0xc2beu) {
                    TheronV1NativeClipDescriptorResult r=
                        theron_v1_native_scene_clip_descriptor_step(
                            &b->game.scene_clip_descriptor,&h->bus,&h->cpu,&cycles);
                    ok=r!=THERON_NATIVE_CLIP_DESCRIPTOR_INVALID;
                }
                else {
                    TheronV1NativeClipBoundsResult r=theron_v1_startup_low_us_4b33_bounds_step(
                        &b->game.scene_clip_bounds,&h->bus,&h->cpu,&cycles);
                    ok=r!=THERON_NATIVE_CLIP_BOUNDS_INVALID;
                }
                if (!ok || !cycles) return boundary(b,0);
                if (post && pc==0xc1f1u) {
                    if (h->cpu.pc!=0xc515u || h->cpu.sp!=0xdfu ||
                        !theron_v1_startup_low_us_4b33_draw_frame(&h->bus,&h->cpu))
                        return boundary(b,0);
                    b->startup_sprite_clip_phase=26u;
                } else if (post && pc==0xc1f4u) {
                    b->startup_sprite_clip_phase=0u;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4b1au || h->cpu.pc==0x48aeu || h->cpu.pc==0x48b0u ||
             (h->cpu.pc>=0x4501u && h->cpu.pc<=0x450au) || h->cpu.pc==0x48b3u) &&
            theron_v1_startup_low_us_4b1a_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_us_4b1a_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4b23u || h->cpu.pc==0x4b24u || h->cpu.pc==0x4b27u ||
             ((h->cpu.pc==0x43c2u || h->cpu.pc==0x43c5u || h->cpu.pc==0x43c7u) &&
              h->cpu.sp==0xe2u && lub_word(&h->bus,0x21e3u,0x4b29u)) ||
             h->cpu.pc==0x4b2au || h->cpu.pc==0x4b2du) &&
            theron_v1_startup_low_us_4b23_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_us_4b23_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            if (h->cpu.pc==0x452cu) {
                b->startup_wait_resume=START_IDLE; b->startup_phase=START_WAIT;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4b2fu || h->cpu.pc==0x4b31u ||
             h->cpu.pc==0x4b12u || h->cpu.pc==0x4b14u ||
             h->cpu.pc==0x4b17u ||
             ((h->cpu.pc==0x43c2u || h->cpu.pc==0x43c5u || h->cpu.pc==0x43c7u) &&
              h->cpu.sp==0xe0u && lub_word(&h->bus,0x21e1u,0x4b19u)) ||
             (h->cpu.pc>=0x450bu && h->cpu.pc<=0x4514u)) &&
            theron_v1_startup_low_us_4b2f_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_us_4b2f_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0x4b91u && h->cpu.pc<=0x4b98u) ||
             (h->cpu.pc>=0x4501u && h->cpu.pc<=0x450au) ||
             h->cpu.pc==0xbacdu || h->cpu.pc==0xbad4u || h->cpu.pc==0xbad6u ||
             (h->cpu.pc>=0xbad9u && h->cpu.pc<=0xbaf6u) ||
             lub_wait_bitmap_helper_owns(h->cpu.pc)) &&
            theron_v1_startup_low_us_bacd_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; uint16_t pc=h->cpu.pc;
            if (pc==0xbacdu) {
                if (!theron_v1_startup_low_us_bacd_tii(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool ok=lub_wait_bitmap_helper_owns(pc) ?
                theron_v1_startup_low_us_bacd_helper(&h->bus,&h->cpu,&cycles) :
                pc>=0xbad9u ? theron_v1_startup_low_us_bacd_descriptor_step(
                    &h->bus,&h->cpu,&cycles) :
                theron_v1_startup_low_us_bacd_step(&h->bus,&h->cpu,&cycles);
            if (!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_low_us_bb4b_frame(&h->bus,&h->cpu) &&
            b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; uint16_t pc=h->cpu.pc;
            if (pc==0xbb6bu || pc==0xbb74u || pc==0xbbceu || pc==0xbbd7u) {
                if (!theron_v1_startup_low_us_bb4b_horizontal_transfer(
                    &b->game.scene_main_source,&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool ok=pc<=0xbb67u ?
                theron_v1_startup_low_us_bb4b_step(&h->bus,&h->cpu,&cycles) :
                theron_v1_startup_low_us_bb4b_horizontal_step(
                    &b->game.scene_main_source,&h->bus,&h->cpu,&cycles);
            if (!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xbb37u || h->cpu.pc==0xbb3eu || h->cpu.pc==0xbb3fu ||
             (h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u) || h->cpu.pc==0x4ba0u ||
             theron_v1_startup_low_us_bacd_vertical_frame(&h->bus,&h->cpu)) &&
            theron_v1_startup_low_us_bacd_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; uint16_t pc=h->cpu.pc;
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if (pc==0xbb37u) {
                if (!theron_v1_startup_low_us_bacd_end_tii(&b->tia,&h->bus,&h->cpu,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (theron_v1_startup_low_us_bacd_vertical_frame(&h->bus,&h->cpu) &&
                (pc==0xbc0cu || pc==0xbc15u || pc==0xbc2eu || pc==0xbc37u)) {
                if (!theron_v1_startup_low_us_bacd_vertical_transfer(
                    &b->game.scene_main_source,&b->tia,&h->bus,&h->cpu,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool ok=pc==0x4ba0u ? theron_v1_startup_low_us_bacd_return(
                    &h->bus,&h->cpu,&cycles) :
                pc>=0x59a5u && pc<=0x59b8u ? theron_v1_startup_low_us_bacd_zero_step(
                    &h->bus,&h->cpu,&cycles) :
                pc==0xbb3eu || pc==0xbb3fu ? theron_v1_startup_low_us_bacd_end_step(
                    &h->bus,&h->cpu,&cycles) :
                theron_v1_startup_low_us_bacd_vertical_step(
                    &b->game.scene_main_source,&h->bus,&h->cpu,&cycles);
            if (!ok || !cycles) return boundary(b,0);
            b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xb92cu && h->cpu.pc<=0xb9a2u) ||
             (h->cpu.pc>=0xbaf7u && h->cpu.pc<=0xbb35u) ||
             (h->cpu.pc>=0xbb42u && h->cpu.pc<=0xbb4au) ||
             (h->cpu.pc>=0xbbe0u && h->cpu.pc<=0xbc00u)) &&
            theron_v1_startup_low_us_bacd_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; uint16_t pc=h->cpu.pc;
            if (pc==0xb97bu || pc==0xb98fu) {
                if (!theron_v1_startup_low_us_bacd_scan_tii(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool ok=pc>=0xbbe0u ? theron_v1_startup_low_us_bacd_bbe0_step(
                    &h->bus,&h->cpu,&cycles) :
                pc>=0xbb42u && pc<=0xbb4au ? theron_v1_startup_low_us_bacd_bb42_step(
                    &h->bus,&h->cpu,&cycles) :
                pc>=0xbb09u && pc<=0xbb35u ? theron_v1_startup_low_us_bacd_bb09_step(
                    &h->bus,&h->cpu,&cycles) :
                pc>=0xbaf7u && pc<=0xbb08u ? theron_v1_startup_low_us_bacd_baf7_step(
                    &h->bus,&h->cpu,&cycles) :
                pc>=0xb946u && pc<=0xb961u ? theron_v1_startup_low_us_bacd_rectangle_step(
                    &h->bus,&h->cpu,&cycles) :
                theron_v1_startup_low_us_bacd_scan_step(&h->bus,&h->cpu,&cycles);
            if (!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The first US scene bitmap has a distinct caller from the wait
         * bitmap. Its shared pixel writer is dispatched separately. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xb92cu && h->cpu.pc<=0xba11u) ||
             (h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u) ||
             h->cpu.pc==0x4b22u || lub_wait_bitmap_helper_owns(h->cpu.pc)) &&
            theron_v1_startup_low_us_scene_bitmap_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; bool ok=false;
            uint16_t pc=h->cpu.pc;
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if (pc==0xb9a3u || pc==0xb9d5u || pc==0xb97bu || pc==0xb98fu ||
                pc==0xba08u) {
                if (!(pc==0xb9a3u ?
                    theron_v1_startup_low_us_scene_bitmap_begin(&b->tia,&h->bus,&h->cpu,ratio) :
                    pc==0xb9d5u ?
                    theron_v1_startup_low_us_scene_bitmap_resume_tii(&b->tia,&h->bus,&h->cpu,ratio) :
                    pc==0xba08u ?
                    theron_v1_startup_low_us_scene_bitmap_zero_tii(&b->tia,&h->bus,&h->cpu,ratio) :
                    theron_v1_startup_low_us_scene_bitmap_scan_tii(&b->tia,&h->bus,&h->cpu,ratio)))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (pc==0x4b22u)
                ok=theron_v1_startup_low_us_scene_bitmap_return(&h->bus,&h->cpu,&cycles);
            else if ((pc>=0x59a5u && pc<=0x59b8u) || pc==0xba0fu || pc==0xba11u)
                ok=theron_v1_startup_low_us_scene_bitmap_zero_step(&h->bus,&h->cpu,&cycles);
            else if (pc>=0xb9deu && pc<=0xba06u)
                ok=theron_v1_startup_low_us_scene_bitmap_tail_step(&h->bus,&h->cpu,&cycles);
            else if (pc==0xb9aau)
                ok=theron_v1_startup_low_us_scene_bitmap_call(&h->bus,&h->cpu,&cycles);
            else if (lub_wait_bitmap_helper_owns(pc))
                ok=theron_v1_startup_low_us_scene_bitmap_helper(&h->bus,&h->cpu,&cycles);
            else if ((pc>=0xb946u && pc<=0xb961u) || pc==0xb9c9u)
                ok=theron_v1_startup_low_us_scene_bitmap_rectangle_step(&h->bus,&h->cpu,&cycles);
            else if (pc<=0xb9a2u)
                ok=theron_v1_startup_low_us_scene_bitmap_scan_step(&h->bus,&h->cpu,&cycles);
            else if (pc==0xb9dcu)
                ok=theron_v1_startup_low_us_scene_bitmap_pixel_call(&h->bus,&h->cpu,&cycles);
            else
                ok=theron_v1_startup_low_us_scene_bitmap_body_step(&h->bus,&h->cpu,&cycles);
            if (!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x48a8u || h->cpu.pc==0x48aau || h->cpu.pc==0x48adu ||
             (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u)) &&
            gr_word(&h->bus,0x21e4u,0x4b84u) && gr_word(&h->bus,0x21e6u,0x4621u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_second_mapper_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x48a8u || h->cpu.pc==0x48aau || h->cpu.pc==0x48adu ||
             (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u)) &&
            gr_low_jp_scene_threshold_rows_mapper_root(&h->bus,&(uint16_t){0})) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_threshold_rows_mapper_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            gr_low_jp_scene_second_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_second_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0x4c05u && h->cpu.pc<=0x4c3bu &&
            h->cpu.sp>=0xe2u && h->cpu.sp<=0xe3u &&
            gr_low_jp_scene_threshold_rows_code(&h->bus) &&
            gr_low_jp_scene_threshold_outer(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_threshold_rows_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x48a8u || h->cpu.pc==0x48aau || h->cpu.pc==0x48adu ||
             (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u)) &&
            gr_low_jp_scene_threshold_next_mapper_root(&h->bus,&(uint16_t){0})) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_threshold_next_mapper_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4bfdu ||
             h->cpu.pc==0x4c56u || h->cpu.pc==0x4c57u) &&
            gr_low_jp_scene_caller_root(&h->bus) && gr_low_jp_scene_threshold_outer(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_threshold_next_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x48a8u || h->cpu.pc==0x48aau || h->cpu.pc==0x48adu ||
             (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u)) &&
            gr_low_jp_scene_threshold_mapper_root(&h->bus,&(uint16_t){0})) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_threshold_mapper_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            gr_low_jp_scene_reverse_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_reverse_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0xdbadu) b->startup_low_jp_resume=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (gr_low_jp_scene_threshold_tail_frame(&h->bus,&h->cpu) ||
             gr_low_jp_scene_threshold_frame(&h->bus,&h->cpu) ||
             gr_low_jp_scene_bitmap_resume_frame(&h->bus,&h->cpu) ||
             gr_low_jp_scene_bitmap_setup_frame(&h->bus,&h->cpu))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=gr_low_jp_scene_threshold_tail_frame(&h->bus,&h->cpu) ?
                gr_low_jp_scene_threshold_tail_step(&h->bus,&h->cpu,&cycles) :
                gr_low_jp_scene_threshold_frame(&h->bus,&h->cpu) ?
                gr_low_jp_scene_threshold_step(&h->bus,&h->cpu,&cycles) :
                gr_low_jp_scene_bitmap_resume_frame(&h->bus,&h->cpu) ?
                gr_low_jp_scene_bitmap_resume_step(&h->bus,&h->cpu,&cycles) :
                gr_low_jp_scene_bitmap_setup_step(&h->bus,&h->cpu,&cycles);
            if (!ok ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xb9a1u && h->cpu.pc<=0xb9ccu) ||
             (h->cpu.pc>=0xba05u && h->cpu.pc<=0xba49u &&
              (theron_v1_selected_pixel_low_jp_draw_shift(&h->bus) ||
               theron_v1_startup_4e2c_pixel_frame(&h->bus) ||
               theron_v1_startup_jp_shape_frame(&h->bus) ||
               theron_v1_startup_low_jp_48_bitmap_frame(&h->bus) ||
               (h->bus.mpr[6]==0x6bu &&
                theron_v1_selected_bitmap_frame(&h->bus,true)))))) {
            if (h->cpu.pc==0xb9bcu || h->cpu.pc==0xb9c5u) {
                if (!theron_v1_selected_pixel_transfer_begin(&b->tia,
                        &b->startup_pixel_source,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_pixel_step(&b->startup_pixel_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[5]==0x70u &&
            h->bus.mpr[6]==0x69u && (h->cpu.sp>=0xe0u && h->cpu.sp<=0xe4u) &&
            h->cpu.pc>=0x59a3u && h->cpu.pc<=0x59b6u &&
            startup_jp_stack_word(&h->bus,0x21e3u,0x4b2cu) &&
            startup_jp_stack_word(&h->bus,0x21e6u,0x4621u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (theron_v1_native_scene_main_step(&b->game.scene_main_source,
                    &h->bus,&h->cpu,&cycles)!=THERON_NATIVE_MAIN_STEP || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x69u &&
            h->cpu.pc==0x4b9au && h->cpu.sp==0xe2u &&
            startup_jp_stack_word(&h->bus,0x21e3u,0x4b2cu) &&
            startup_jp_stack_word(&h->bus,0x21e6u,0x4621u)) {
            static const uint8_t code[]={0xba,0x68,0xda,0x34,0x7b,0xff,0x60};
            for(unsigned i=0;i<sizeof code;i++) {
                uint8_t v=0;
                if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x4b94u+i),&v) ||
                    v!=code[i]) return boundary(b,0);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p,lo,hi;
            if (!gr_pop(&h->bus,&h->cpu,&lo) || !gr_pop(&h->bus,&h->cpu,&hi))
                return boundary(b,0);
            h->cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
            cycles=7; b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x69u &&
            h->cpu.pc==0x4b2du && h->cpu.sp==0xe4u &&
            startup_jp_stack_word(&h->bus,0x21e6u,0x4621u)) {
            static const uint8_t call[]={0x20,0xdf,0xc1};
            if (!gr_code(&h->bus,0x4b2du,call,sizeof call) ||
                !gr_jsr(&h->bus,&h->cpu,0xc1dfu)) return boundary(b,0);
            b->previous=h->cpu.p;
            b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP bitmap returns to its rectangle loop with the
         * saved $4B16/$4B58 caller. The mapper at $59A3 is a handoff. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xb95bu && h->cpu.pc<=0xb98eu) ||
             (h->cpu.pc>=0xb8a9u && h->cpu.pc<=0xb8c2u) ||
             (h->cpu.pc>=0x59a3u && h->cpu.pc<=0x59b6u &&
              gr_low_jp_draw_mapper_frame(&h->bus))) &&
            theron_v1_selected_bitmap_tail_owns(
                &b->startup_bitmap_source,&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xb985u) {
                if (!theron_v1_selected_bitmap_zero_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            uint16_t pc=h->cpu.pc;
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_tail_step(&b->startup_rect_source,
                    &b->startup_bitmap_source,&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (pc==0x59b6u) b->startup_low_jp_resume=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Low JP draw: the pixel setup falls through into the bitmap
         * mask routine, which calls the pixel helper with an extra BSR. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xb9cdu && h->cpu.pc<=0xba04u &&
            theron_v1_selected_pixel_low_jp_draw_shift(&h->bus)) {
            if (h->cpu.pc==0xb9f3u || h->cpu.pc==0xb9fcu) {
                if (!theron_v1_selected_bitmap_transfer_begin(
                        &b->startup_bitmap_source,&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_mask_step(&b->startup_bitmap_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xb948u && h->cpu.pc<=0xb959u &&
            gr_low_jp_draw_row_return_frame(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xb952u) {
                if (!gr_low_jp_draw_row_return_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_row_return_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xb8a9u && h->cpu.pc<=0xb8c2u) ||
             h->cpu.pc==0xb8f5u || h->cpu.pc==0xb8f6u ||
             (h->cpu.pc>=0xb8f8u && h->cpu.pc<=0xb91fu)) &&
            gr_low_jp_draw_row_loop_frame(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xb8f8u || h->cpu.pc==0xb90cu) {
                if (!gr_low_jp_draw_row_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_row_loop_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xb946u ||
             (h->cpu.pc>=0xb8dfu && h->cpu.pc<=0xb8f3u)) &&
            gr_low_jp_draw_row_prefix_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_row_prefix_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            /* The row loop retains the selected bitmap frame. */
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xb8c3u && h->cpu.pc<=0xb8deu) ||
             h->cpu.pc==0xb985u || h->cpu.pc==0xb98cu || h->cpu.pc==0xb98eu) &&
            gr_low_jp_draw_rect_frame(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xb985u) {
                if (!gr_low_jp_draw_empty_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_rect_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x59a3u) b->startup_low_jp_resume=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xb92au && h->cpu.pc<=0xb943u &&
            gr_low_jp_draw_b92a_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_b92a_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0x5981u && h->cpu.pc<=0x59a0u &&
            gr_low_jp_draw_inline_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_inline_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xb920u || h->cpu.pc==0xb927u) &&
            gr_low_jp_draw_bitmap_frame(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xb920u) {
                if (!gr_low_jp_draw_bitmap_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_bitmap_call(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4b11u || h->cpu.pc==0x43bfu ||
             h->cpu.pc==0x43c2u || h->cpu.pc==0x43c4u ||
             h->cpu.pc==0x4b14u || h->cpu.pc==0x4b4bu) &&
            ((h->cpu.pc!=0x43bfu && h->cpu.pc!=0x43c2u &&
              h->cpu.pc!=0x43c4u) || gr_word(&h->bus,0x21e1u,0x4b13u)) &&
            gr_low_jp_draw_mapper_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_continue_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0xc1dfu) b->startup_low_jp_resume=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4b8bu || h->cpu.pc==0x4b8du ||
             h->cpu.pc==0x4b90u || h->cpu.pc==0x4b92u ||
             (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u &&
              gr_word(&h->bus,0x21e1u,0x4b8fu))) &&
            gr_word(&h->bus,0x21e3u,0x4b2cu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_4b8b_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (((h->cpu.pc>=0x4505u && h->cpu.pc<=0x450eu) ||
              (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u) ||
              (h->cpu.pc>=0x48a8u && h->cpu.pc<=0x48adu))) &&
            gr_low_jp_draw_mapper_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_draw_mapper_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The bitmap's far return can relinquish the resume owner.
         * Reacquire it only from the authenticated $4B1C BSR frame. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            (b->startup_low_jp_resume ||
             (b->startup_far_source.jp && h->cpu.pc==0x4b1cu &&
              h->cpu.sp==0xe2u && h->bus.mpr[6]==0x69u &&
              gr_word(&h->bus,0x21e3u,0x4b2au))) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4b1cu || h->cpu.pc==0x4b2bu ||
             h->cpu.pc==0x4b29u || h->cpu.pc==0x4b0cu ||
             h->cpu.pc==0x4b0eu || h->cpu.pc==0x4b3fu ||
             h->cpu.pc==0x4b40u || h->cpu.pc==0x4b41u ||
             h->cpu.pc==0x4b44u || h->cpu.pc==0x4b46u ||
             h->cpu.pc==0x4b48u || h->cpu.pc==0x4b56u) &&
            gr_low_jp_4b29_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_4b29_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->startup_low_jp_resume=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4b1du || h->cpu.pc==0x4b1eu ||
             h->cpu.pc==0x4b21u || h->cpu.pc==0x43bfu ||
             h->cpu.pc==0x43c2u || h->cpu.pc==0x43c4u ||
             h->cpu.pc==0x4b24u || h->cpu.pc==0x4b27u) &&
            gr_low_jp_4b1d_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_4b1d_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x4526u) {
                b->startup_wait_resume=START_IDLE; b->startup_phase=START_WAIT;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The record builder retains its $C18B return and saved X.
         * Route its nested type/mapper instructions with the shifted stack. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_low_jp_resume && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (((h->cpu.pc>=0x5142u && h->cpu.pc<=0x515du) ||
              (h->cpu.pc>=0x510cu && h->cpu.pc<=0x5112u) ||
              (h->cpu.pc>=0x44e7u && h->cpu.pc<=0x44f0u)) &&
             gr_low_jp_c189_builder_frame(&h->bus))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool type=(h->cpu.pc>=0x5142u && h->cpu.pc<=0x5148u) ||
                      (h->cpu.pc>=0x510cu && h->cpu.pc<=0x5112u);
            bool ok=type ? gr_low_jp_wait_builder_step(&h->bus,&h->cpu,&cycles) :
                           gr_low_jp_wait_mapper_step(&h->bus,&h->cpu,&cycles);
            if (!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_low_jp_resume && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xc189u && h->cpu.pc<=0xc1c9u &&
            gr_low_jp_c189_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (h->cpu.pc==0xc1acu || h->cpu.pc==0xc1bbu) {
                if (!gr_low_jp_c189_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (!gr_low_jp_c189_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Resume the display builder after its nested product and mapper.
         * This frame retains $C63F/$C6AD beneath the inline trampoline. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_low_jp_resume && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xc14du && h->cpu.pc<=0xc187u &&
            gr_low_jp_c14d_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (h->cpu.pc==0xc14fu) {
                if (!gr_low_jp_c14f_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (!gr_low_jp_c14d_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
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
        if (b->phase==BOOT_LOADED &&
            h->cpu.pc==(b->startup_far_source.jp?0x4210u:0x4213u) &&
            !b->startup_scene_active && !b->borrowed_game_irq) {
            TheronV1NativeGameTimed *g=&b->game;
            uint8_t frame[4],v;
            const uint8_t expected[]={b->startup_far_source.jp?0x09u:0x0cu,
                0x42u,0x3fu,0x40u};
            bool ok=g->bound && !g->faulted && g->scene_main_enabled &&
                !g->irq.entered && !g->scene_main_active && !g->scene_main_waiting &&
                !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                !g->scene_prelude_call && !g->scene_prelude_remaining &&
                !g->colors_active && !g->colors_remaining && !t->service_wait &&
                !t->pending_master && h->bus.mpr[6]==0x69u &&
                theron_v1_native_scene_main_owns(&g->scene_main_source,&h->bus,h->cpu.pc);
            for (unsigned i=0;ok && i<sizeof frame;i++) {
                ok=theron_v1_scene_cold_bus_read(&h->bus,
                    startup_stack(h->cpu.sp,1u+i),&v);
                if (ok) frame[i]=v;
            }
            if (!ok || memcmp(frame,expected,sizeof frame)) return boundary(b,0);
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_main_active=true;
            b->startup_scene_game.previous_p=b->previous;
            b->startup_scene_sp=(uint8_t)(h->cpu.sp+2u);
            b->startup_scene_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && h->cpu.pc==0x4175u &&
            h->bus.mpr[3]==0x69 && h->bus.mpr[4]==0x6a &&
            h->bus.mpr[5]==0x70 && h->bus.mpr[6]==0x69 &&
            !b->startup_scene_active && !b->borrowed_game_irq) {
            TheronV1NativeGameTimed *g=&b->game;
            bool ok=g->bound && !g->faulted && g->scene_main_enabled &&
                !g->irq.entered && !g->scene_main_active && !g->scene_main_waiting &&
                !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                !g->scene_prelude_call && !g->scene_prelude_remaining &&
                !g->colors_active && !g->colors_remaining && !t->service_wait &&
                !t->pending_master && theron_v1_native_scene_main_owns(
                    &g->scene_main_source,&h->bus,h->cpu.pc);
            if (!ok) return boundary(b,0);
            /* The foreground game owner can be suspended at a serviced
             * handoff. Its service flag belongs to that owner alone. */
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_main_active=true;
            b->startup_scene_game.previous_p=b->previous;
            b->startup_scene_sp=h->cpu.sp;
            b->startup_scene_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && h->cpu.pc==0x411fu &&
            !b->startup_scene_active && !b->borrowed_game_irq && h->cpu.sp==0xf9u &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[3]==0x69u &&
            h->bus.mpr[4]==0x6au && h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x69u) {
            TheronV1NativeGameTimed *g=&b->game;
            bool ok=g->bound && !g->faulted && g->scene_init_enabled &&
                !g->irq.entered && !g->scene_main_active && !g->scene_main_waiting &&
                !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                !g->scene_prelude_call && !g->scene_prelude_remaining &&
                !g->colors_active && !g->colors_remaining && !t->service_wait &&
                !t->pending_master;
            const uint8_t call[]={0x20,0x1f,0x41};
            const uint8_t frame[]={0x89,0x41,b->startup_far_source.jp?0xe8u:0xebu,
                0x41,0x3f,0x40};
            uint8_t v;
            for (unsigned i=0;ok && i<sizeof call;i++)
                ok=theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x4187u+i),&v) && v==call[i];
            for (unsigned i=0;ok && i<sizeof frame;i++)
                ok=theron_v1_scene_cold_bus_read(&h->bus,
                    (uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u+i)),&v) && v==frame[i];
            if (!ok) return boundary(b,0);
            /* The foreground game owner can be suspended at a serviced
             * handoff. Its service flag belongs to that owner alone. */
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_init_active=true;
            b->startup_scene_game.scene_init_subphase=0;
            b->startup_scene_game.scene_init=(TheronV1NativeMainInit){0};
            b->startup_scene_game.scene_init_outer_pc=0x418a;
            b->startup_scene_game.scene_init_outer_sp=0xfb;
            b->startup_scene_game.previous_p=b->previous;
            b->startup_scene_sp=0xfb;
            b->startup_scene_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && h->cpu.pc==0x418au &&
            !b->startup_scene_active && !b->borrowed_game_irq && h->cpu.sp==0xfbu &&
            h->bus.mpr[0]==0xffu && h->bus.mpr[1]==0xf8u &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x69u && h->bus.mpr[7]==0) {
            TheronV1NativeGameTimed *g=&b->game;
            bool ok=g->bound && !g->faulted && g->scene_init_enabled &&
                !g->irq.entered && !g->scene_main_active && !g->scene_main_waiting &&
                !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                !g->scene_prelude_call && !g->scene_prelude_remaining &&
                !g->colors_active && !g->colors_remaining && !t->service_wait &&
                !t->pending_master;
            const uint8_t call[]={0x20,b->startup_far_source.jp?0xddu:0xe3u,0x45,0x99,0xdd};
            const uint8_t frame[]={b->startup_far_source.jp?0xe8u:0xebu,0x41,0x3f,0x40};
            uint8_t v;
            for (unsigned i=0;ok && i<sizeof call;i++)
                ok=theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x418au+i),&v) && v==call[i];
            for (unsigned i=0;ok && i<sizeof frame;i++)
                ok=theron_v1_scene_cold_bus_read(&h->bus,
                    (uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u+i)),&v) && v==frame[i];
            if (!ok) return boundary(b,0);
            /* The foreground game owner can be suspended at a serviced
             * handoff. Its service flag belongs to that owner alone. */
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_init_active=true;
            b->startup_scene_game.scene_init_subphase=0;
            b->startup_scene_game.scene_init=(TheronV1NativeMainInit){0};
            b->startup_scene_game.scene_init_outer_pc=0x418f;
            b->startup_scene_game.scene_init_outer_sp=h->cpu.sp;
            b->startup_scene_game.previous_p=b->previous;
            b->startup_scene_sp=h->cpu.sp;
            b->startup_scene_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected $6A scene resumes after the $6B:CDE0 far
         * return. Keep the range predicate's own JSR frame separate. */
        if (b->phase==BOOT_LOADED && b->startup_reference_far &&
            !b->startup_target_far && h->bus.mpr[6]==0x6au &&
            ((h->cpu.sp==0xf2u &&
              (h->cpu.pc==(b->startup_far_source.jp?0xd85du:0xd870u) ||
               h->cpu.pc==(b->startup_far_source.jp?0xd85fu:0xd872u) ||
               h->cpu.pc==(b->startup_far_source.jp?0xd862u:0xd875u))) ||
             (h->cpu.sp==0xf0u &&
              ((h->cpu.pc>=(b->startup_far_source.jp?0x58c6u:0x58c8u) &&
                h->cpu.pc<=(b->startup_far_source.jp?0x58d6u:0x58d8u)) ||
               (h->cpu.pc>=(b->startup_far_source.jp?0x58e4u:0x58e6u) &&
                h->cpu.pc<=(b->startup_far_source.jp?0x58e9u:0x58ebu)))))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_selected_range_step(&h->bus,&h->cpu,
                    b->startup_far_source.jp,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected far target retains the inline-copy frame while
         * executing its type test. */
        if (b->phase==BOOT_LOADED && b->startup_reference_far &&
            h->bus.mpr[6]==0x6eu && theron_v1_startup_cf91_frame(&h->bus,b->startup_far_source.jp)) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, helper=jp?0x453au:0x4540u, type=jp?0x510cu:0x5111u;
            uint16_t builder=jp?0x5142u:0x5147u, other=jp?0x52c3u:0x52c8u;
            uint16_t range_delta=jp?0u:2u;
            uint16_t restore=jp?0x4578u:0x457eu;
            if (h->cpu.sp==0xedu && pc>=restore && pc<=restore+38u) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_native_game_command_reference_restore_step(
                        &h->bus,&h->cpu,jp,&cycles) || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc==0xd047u ||
                (pc>=0x58c6u+range_delta && pc<=0x58d6u+range_delta) ||
                (pc>=0x58e6u+range_delta && pc<=0x58ebu+range_delta) ||
                (pc>=0x58fbu+range_delta && pc<=0x58feu+range_delta)) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_range_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc>=0xd060u && pc<=0xd0b6u && pc!=0xd097u && pc!=0xd0a4u) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_post_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc>=0xcfc8u && pc<=0xd05eu && pc!=0xd047u) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_fallback_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((pc>=(jp?0x52c3u:0x52c8u) && pc<=(jp?0x52cau:0x52cfu)) ||
                (pc>=(jp?0x51c5u:0x51cau) && pc<=(jp?0x51ceu:0x51d3u)) || (pc>=0xcfc0u && pc<=0xcfc6u)) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_secondary_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.sp==0xe6u || h->cpu.sp==0xe0u) && pc>=0x59b9u && pc<=0x5a44u) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (theron_v1_native_loaded_entry_step(&h->bus,&h->cpu,&cycles)!=
                    THERON_LOADED_ENTRY_STEP || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc>=builder+9u && pc<=builder+54u &&
                ( (h->cpu.sp>=0xe8u && h->cpu.sp<=0xe9u) ||
                  (h->cpu.sp>=0xe2u && h->cpu.sp<=0xe3u))) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_project_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc==builder+6u || (pc>= (jp?0x44e7u:0x44edu) &&
                pc<=(jp?0x44f0u:0x44f6u))) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_builder_map_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc==0xcfbau || pc==0xcfbdu ||
                (pc>=builder && pc<=builder+4u) || pc==other ||
                ((h->cpu.sp==0xe7u || h->cpu.sp==0xe1u) && pc>=type && pc<=type+6u)) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_lookup_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc>=0xcfa6u && pc<=0xcfb8u) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_classify_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((pc>=0xcf91u && pc<0xcfa6u) ||
                (pc>=helper && pc<=helper+61u) || (pc>=type && pc<=type+6u)) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_cf91_step(&h->bus,&h->cpu,jp,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The selected scene's coordinate arithmetic retains its
         * gateway frame through the nested predicate call. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au &&
            (h->cpu.sp==0xf0u || h->cpu.sp==0xefu || h->cpu.sp==0xedu ||
             (h->cpu.sp==0xeeu && h->cpu.pc==(b->startup_far_source.jp?0x5da2u:0x5da4u))) &&
            theron_v1_startup_reference_d663_pc(h->cpu.pc,b->startup_far_source.jp) &&
            theron_v1_startup_reference_d663_frame(&h->bus,h->cpu.sp,
                h->cpu.sp==0xf0u?0u:h->cpu.sp==0xefu?1u:h->cpu.sp==0xeeu?2u:3u,b->startup_far_source.jp)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_reference_d663_step(
                    &h->bus,&h->cpu,&cycles,b->startup_far_source.jp) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected scene also calls the shared $5BE4/$5BE6 wrapper
         * with its gateway frame still on the stack. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au &&
            (h->cpu.sp==0xf0u || h->cpu.sp==0xeeu) &&
            h->cpu.pc>=(b->startup_far_source.jp?0x5bc6u:0x5bc8u) &&
            (h->cpu.pc<=(b->startup_far_source.jp?0x5c02u:0x5c04u) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x5c1fu:0x5c21u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x5c6fu:0x5c71u)) ||
             h->cpu.pc==(b->startup_far_source.jp?0x5c70u:0x5c72u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x5c72u:0x5c74u))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_5be4_step(
                    &h->bus,&h->cpu,&cycles,b->startup_far_source.jp) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected scene's second $6C target calls the inline
         * command helper at $D2ED. Its original selected frame stays
         * anchored at $21E9 throughout the helper and its synthetic RTS. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            b->startup_object_inner_far && !b->startup_object_far &&
            !b->startup_nested_far && !b->startup_target_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6cu &&
            h->cpu.pc>=(b->startup_far_source.jp?0x453au:0x4540u) &&
            h->cpu.pc<=(b->startup_far_source.jp?0x4577u:0x457du) &&
            (startup_selected_direction_frame(&h->bus,b->startup_far_source.jp) ||
             (b->startup_far_source.jp && theron_v1_startup_object_low_jp_frame(&h->bus)))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_native_game_command_helper_step(
                    &h->bus,&h->cpu,b->startup_far_source.jp,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected scene's inline-bank gateway retains its caller
         * frame throughout both the forward and reverse transfers. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au &&
            h->cpu.pc>=0x453au && h->cpu.pc<=0x45a4u &&
            theron_v1_native_game_command_reference_gateway_frame(
                &h->bus,b->startup_far_source.jp)) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, helper=jp?0x453au:0x4540u;
            uint16_t restore=jp?0x4578u:0x457eu;
            if ((pc>=helper && pc<restore) || (pc>=restore && pc<=restore+38u)) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                bool ok=pc<restore ?
                    theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,jp,&cycles) :
                    theron_v1_native_game_command_reference_restore_step(
                        &h->bus,&h->cpu,jp,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The final US far epilogue restores the $69 scene bank and
         * returns to $4208 with only the $403F caller remaining. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc==0x4628u && h->cpu.sp==0xfau &&
            h->bus.mpr[0]==0xff && h->bus.mpr[1]==0xf8 &&
            h->bus.mpr[2]==0x68 && h->bus.mpr[5]==0x70 &&
            h->bus.mpr[6]==0x6a && h->bus.mpr[7]==0 &&
            lus_c12c_bytes(&h->bus,0x21fbu,(const uint8_t[]){0x69,0x07,0x42,0x3f,0x40},5) &&
            lus_c12c_bytes(&h->bus,0x4628u,(const uint8_t[]){0x85,0xd8,0x68,0x53,0x40,0xa5,0xd8,0x60},8)) {
            b->startup_saved_mpr6=0x69u;
            b->startup_low_us_resume=true;
            b->startup_phase=START_RESTORE;
            TheronV1BootBridgeResult q;
            if (!step_startup_scene(b,&q)) return boundary(b,0);
            return q;
        }
        /* $4B88's bitmap returns directly to the far epilogue.
         * Claim this frame before the generic low-US renderer dispatch. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc==0x4628u && h->cpu.sp==0xe7u &&
            h->bus.mpr[6]==0x69u && lub_word(&h->bus,0x21e6u,0x4627u) &&
            lub_word(&h->bus,0x21e9u,0xc65au) &&
            lub_word(&h->bus,0x21ebu,0xc6c0u) &&
            lub_word(&h->bus,0x21edu,0xdbbfu)) {
            b->startup_low_us_resume=false;
            b->startup_low_us_restore=true;
            b->startup_phase=START_RESTORE;
            TheronV1BootBridgeResult q;
            if (!step_startup_scene(b,&q)) return boundary(b,0);
            return q;
        }
        /* $CE70 consumes the synthetic $457D return after the $CE6D
         * subcall. The $CCBC caller remains for the next reverse copy. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xce70u && h->cpu.sp==0xf2u && !(h->cpu.p&0x28u) &&
            h->bus.mpr[0]==0xff && h->bus.mpr[1]==0xf8 && h->bus.mpr[2]==0x68 &&
            h->bus.mpr[5]==0x70 && h->bus.mpr[6]==0x6a && h->bus.mpr[7]==0 &&
            lus_c12c_bytes(&h->bus,0x21f3u,(const uint8_t[]){
                0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40},13) &&
            lus_c12c_bytes(&h->bus,0xce70u,(const uint8_t[]){0x60},1)) {
            h->cpu.sp+=2u; h->cpu.pc=0x457eu;
            b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* $DBC6 consumes $457D and resumes the $CE6F outer trampoline. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.sp==0xf0u || h->cpu.sp==0xf4u) &&
            h->cpu.pc>=0x457eu && h->cpu.pc<=0x45a4u &&
            ((h->cpu.sp==0xf0u && lub_word(&h->bus,0x21f1u,0xce6fu) &&
              lub_word(&h->bus,0x21f3u,0x457du)) ||
             (h->cpu.sp==0xf4u && lub_word(&h->bus,0x21f5u,0xccbcu) &&
              lub_word(&h->bus,0x21f7u,0x457du)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_us_ce6f_restore_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-US $C12C call has its own live $C652/$C6C0
         * frame. Claim it before the generic reference-exit helper. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xc12cu || (h->cpu.pc>=0x4540u && h->cpu.pc<=0x457du) ||
             (h->cpu.pc>=0xc130u && h->cpu.pc<=0xc142u)) &&
            lus_c12c_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_us_c12c_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.sp==0xe8u && h->cpu.pc>=0x457eu && h->cpu.pc<=0x45a4u &&
            lus_c12c_frame(&h->bus) && lus_c12c_word(&h->bus,0x21e9u,0xc652u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_us_c12c_restore_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.sp==0xeau && (h->cpu.pc==0xc653u || h->cpu.pc==0xc655u ||
             h->cpu.pc==0xc65bu || h->cpu.pc==0xc65du || h->cpu.pc==0xc660u) &&
            theron_v1_startup_low_us_c653_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_us_c653_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            if (h->cpu.pc==0xc656u) {
                /* The gateway consumes the inline descriptor and retains
                 * the caller frame for the $4B23 callee. */
                b->startup_low_us_resume=false;
                b->startup_phase=START_FAR;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The reference exit calls a second inline gateway. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[6]==0x6au &&
            theron_v1_native_game_command_reference_exit_frame(
                &h->bus,b->startup_far_source.jp)) {
            bool jp=b->startup_far_source.jp;
            uint16_t helper=jp?0x453au:0x4540u, restore=jp?0x4578u:0x457eu;
            uint16_t next=jp?0xcd43u:0xcd56u;
            bool in_helper=h->cpu.pc>=helper && h->cpu.pc<restore;
            bool in_exit=(h->cpu.sp==0xf2u && h->cpu.pc>=next && h->cpu.pc<=next+15u) ||
                (h->cpu.sp==0xf4u && h->cpu.pc==(jp?0xcd3fu:0xcd52u)) ||
                (h->cpu.sp==0xf2u && h->cpu.pc>=(jp?0xcd8cu:0xcd9fu) &&
                 h->cpu.pc<=(jp?0xcd9eu:0xcdb1u)) ||
                (h->cpu.sp==0xf2u && h->cpu.pc>=(jp?0xcda1u:0xcdb4u) &&
                 h->cpu.pc<=(jp?0xcdf2u:0xce05u)) ||
                (h->cpu.sp==0xf2u && ((h->cpu.pc>=(jp?0xcdf4u:0xce07u) &&
                  h->cpu.pc<=(jp?0xce01u:0xce14u)) ||
                  h->cpu.pc==(jp?0xce0eu:0xce21u))) ||
                (h->cpu.sp==0xf0u && h->cpu.pc>=(jp?0x510cu:0x5111u) &&
                 h->cpu.pc<=(jp?0x5112u:0x5117u)) ||
                (h->cpu.sp==0xf1u && (h->cpu.pc==(jp?0xcdbau:0xcdcdu) ||
                 h->cpu.pc==(jp?0xcdbdu:0xcdd0u)));
            if (in_helper || in_exit) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                bool ok=in_helper ?
                    theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,jp,&cycles) :
                    theron_v1_startup_reference_exit_step(&h->bus,&h->cpu,&cycles,jp);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* Selected scene draw retains its JSR frame while the inline
         * copy gateway runs. The following draw service is a handoff. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            theron_v1_startup_scene_draw_owns(&h->bus,h->cpu.pc,
                b->startup_far_source.jp)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_scene_draw_step(&h->bus,&h->cpu,&cycles,
                    b->startup_far_source.jp) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_pixel_frame(&h->bus) && h->cpu.pc==0xb9dcu) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4e44_pixel_call(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bbe0_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_bbe0_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bc09_owns(&h->bus,&h->cpu)) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            /* $BA88 is the vertical helper. Its BBR instructions are
             * ordinary CPU steps; surface transfers belong to $B962.
             * This owner admits only the helper and $BC09 writer. */
            bool helper=h->cpu.pc>=0xba88u && h->cpu.pc<0xbacdu;
            unsigned off=helper?0u:(unsigned)(h->cpu.pc-0xbc09u), cycles=0;
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            uint8_t prior=h->cpu.p;
            bool block=!helper && (off==3u || off==12u || off==37u || off==46u);
            if (block) {
                if (!theron_v1_native_scene_vertical_transfer_begin(
                        source,&b->tia,&h->bus,&h->cpu,ratio)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            TheronV1NativeSceneMainResult r=helper ?
                theron_v1_native_scene_main_step(source,&h->bus,&h->cpu,&cycles) :
                theron_v1_native_scene_vertical_step(source,&h->bus,&h->cpu,&cycles);
            if (r!=THERON_NATIVE_MAIN_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_pixel_frame(&h->bus) &&
            ((h->cpu.pc>=0xba24u && h->cpu.pc<=0xba4fu) ||
             (h->cpu.pc>=0xba88u && h->cpu.pc<=0xbaccu))) {
            if (h->cpu.pc==0xba3fu || h->cpu.pc==0xba48u) {
                if (!theron_v1_selected_pixel_transfer_begin(&b->tia,
                        &b->startup_pixel_source,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_pixel_step(&b->startup_pixel_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bb4b_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_bb4b_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bb52_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_bb52_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bb68_owns(&h->bus,&h->cpu)) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            unsigned off=h->cpu.pc-0xbb68u, cycles=0;
            uint8_t prior=h->cpu.p;
            if (off==3u || off==12u || off==102u || off==111u) {
                if (!theron_v1_native_scene_horizontal_transfer_begin(source,&b->tia,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (theron_v1_native_scene_horizontal_step(source,&h->bus,&h->cpu,&cycles)
                    !=THERON_NATIVE_MAIN_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bb09_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_bb09_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bb37_owns(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xbb37u) {
                if (!theron_v1_startup_bb37_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_bb37_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_row_owns(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xb97bu || h->cpu.pc==0xb98fu || h->cpu.pc==0xb9d5u) {
                if (!theron_v1_startup_4e44_row_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4e44_row_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_rect_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4e44_rect_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bb42_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_bb42_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_baf7_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_baf7_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bad9_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_bad9_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_body_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4e44_body_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_inline_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4e44_inline_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_low_jp_deep &&
            h->bus.mpr[6]==0x6au &&
            h->cpu.pc==(b->startup_far_source.jp?0x5d9cu:0x5d9eu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!(b->startup_far_source.jp?theron_v1_startup_da7b_return(&h->bus,&h->cpu,&cycles):
                  theron_v1_startup_da90_return(&h->bus,&h->cpu,&cycles))) return boundary(b,0);
            b->startup_low_jp_deep=false;
            if (b->startup_far_source.jp) b->startup_low_jp_resume=true;
            else b->startup_low_us_resume=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low renderer returns ownership before the compact JP
         * address or US second glyph. The retained wrapper frame identifies
         * these calls independently of other uses of the same code. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_sprite_clip_phase && !b->startup_ground_glyph_active &&
            !b->startup_ground_glyph_far &&
            !b->startup_low_jp_resume && !b->startup_low_us_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            ((b->startup_far_source.jp &&
              ((h->cpu.pc>=0xa2b6u && h->cpu.pc<0xa2d9u) ||
               (h->cpu.pc>=0x44f1u && h->cpu.pc<=0x44fau))) ||
             (!b->startup_far_source.jp &&
              ((h->cpu.pc>=0xa110u && h->cpu.pc<=0xa130u) ||
               (h->cpu.pc>=0xa132u && h->cpu.pc<=0xa153u) ||
               (h->cpu.pc>=0x44f7u && h->cpu.pc<=0x4500u)))) &&
            ((b->startup_far_source.jp && h->cpu.pc>=0x44f1u && h->cpu.pc<=0x44fau &&
              gr_jp_compact_mapper_frame(&h->bus,h->cpu.pc,0xe6u)) ||
             gr_nested_glyph_frame(&h->bus,b->startup_far_source.jp,0xe6u))) {
            /* The selected gateway has already returned if the live
             * frame is the low renderer's frame. */
            b->startup_ground_selected_glyph_far=false;
            bool jp=b->startup_far_source.jp;
            if (!jp && h->cpu.pc==0xa123u) {
                if (!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,false,0xe6u,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!ground_nested_glyph_step(&h->bus,&h->cpu,&cycles,jp,0xe6u) || !cycles)
                return boundary(b,0);
            if (jp && h->cpu.pc==0xa2dau) b->startup_low_jp_resume=true;
            if (!jp && h->cpu.pc==0xa156u) b->startup_low_us_resume=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.sp==0xe3u &&
            (h->cpu.pc==0xd1d5u || h->cpu.pc==0xd1d8u || h->cpu.pc==0xd1d9u ||
             h->cpu.pc==0xd1dbu || h->cpu.pc==0xd1deu || h->cpu.pc==0xd1e5u ||
             (h->cpu.pc==0xd1e8u && lus_third_finish_outer(&h->bus))) &&
            lus_live_caller_code(&h->bus)) {
            if(h->cpu.pc==0xd1deu) {
                if(!lus_live_caller_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_live_caller_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The first display's indirect dispatcher reaches the RTS at
         * $D1EF with the original $D1CD caller still on the stack. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xd1efu && h->cpu.sp==0xe3u &&
            (lus_live_finish_outer(&h->bus) || lus_second_finish_outer(&h->bus)) &&
            h->bus.mpr[5]==0x70u && gr_word(&h->bus,0x2003u,0xd1efu) && gr_eq(&h->bus,0xd1efu,0x60u)) {
            uint8_t prior=h->cpu.p,lo,hi;
            if(!gr_pop(&h->bus,&h->cpu,&lo) || !gr_pop(&h->bus,&h->cpu,&hi))
                return boundary(b,0);
            h->cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
            b->previous=prior;
            b->remaining=7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.sp==0xe7u && h->cpu.pc>=0xd15du && h->cpu.pc<=0xd17fu &&
            lus_second_post_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_second_post_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The inline helper consumes the JSR return, preserving the
         * selected BSR below its synthetic reverse-gateway frame. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_low_us_draw_active &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0x4540u && h->cpu.pc<=0x457du &&
            h->cpu.sp>=0xe1u && h->cpu.sp<=0xe5u &&
            lus_second_post_frame(&h->bus) &&
            (gr_word(&h->bus,0x21e6u,0xd184u) || gr_word(&h->bus,0x21e6u,0xd19eu))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,false,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_low_us_draw_active &&
            !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.sp<=0xe7u && h->cpu.sp>=0xe3u &&
            h->cpu.pc>=0xd181u && h->cpu.pc<=0xd1a6u &&
            lus_second_post_frame(&h->bus) &&
            !lus_third_display_tail_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_second_setup_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected US rectangle has its own BSR return below
         * $457D. Resume the actual inline helper, timed TII and mapper
         * without admitting the older $D15C caller as this frame. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_low_us_draw_active &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            lus_ninth_post_frame(&h->bus) &&
            ((h->cpu.sp==0xe3u && ((h->cpu.pc>=0xd1aau && h->cpu.pc<=0xd1c9u) ||
               h->cpu.pc==0xd1ccu)) ||
             (h->cpu.sp==0xe1u && (h->cpu.pc==0x43c2u ||
               h->cpu.pc==0x43c5u || h->cpu.pc==0x43c7u ||
               h->cpu.pc==0xd1e5u)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(h->cpu.pc==0xd1c2u) {
                static const uint8_t op[]={0x73,0x8c,0x20,0xba,0x20,0x02,0x00};
                if(b->tia.active || !lusdt_code(&h->bus,0xd1c2u,op,sizeof op))
                    return boundary(b,0);
                unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                b->tia=(TheronV1NativeLoadedTia){.src=0x208c,.dst=0x20ba,
                    .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=h->cpu,.active=true};
                memcpy(b->tia.mpr,h->bus.mpr,sizeof b->tia.mpr);
                return step_loaded_tia(b,budget);
            }
            bool ok=h->cpu.pc<0xd1c2u && h->cpu.pc>=0xd1aau ?
                lusd1aa_step(&h->bus,&h->cpu,&cycles) :
                lusd1c9_step(&h->bus,&h->cpu,&cycles);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second display's RTS consumes $457D. Restore the saved
         * context with its remaining $D15C caller still on the stack. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.sp==0xe5u || h->cpu.sp==0xe9u) &&
            h->cpu.pc>=0x457eu && h->cpu.pc<=0x45a4u &&
            ((h->cpu.sp==0xe5u &&
              (theron_v1_native_game_command_us_second_restore_frame(&h->bus) ||
               theron_v1_native_game_command_us_third_restore_frame(&h->bus))) ||
             (h->cpu.sp==0xe9u &&
              theron_v1_native_game_command_us_outer_restore_frame(&h->bus) &&
              (h->cpu.pc!=0x457eu || gr_word(&h->bus,0x21e8u,0x457du))))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_native_game_command_reference_restore_step(&h->bus,&h->cpu,false,&cycles) || !cycles)
                return boundary(b,0);
            if(h->cpu.pc==0x4628u && h->cpu.sp==0xebu &&
               theron_v1_native_game_command_us_outer_restore_frame(&h->bus)) {
                b->startup_low_us_restore=true;
                b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Restore the first display wrapper's saved video and mapper
         * state before its inline dispatcher consumes the saved pointer. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (lus_live_finish_outer(&h->bus) ||
             lus_third_finish_owns(&h->bus,&h->cpu) ||
             (h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u &&
              h->cpu.sp==((h->cpu.pc-0x59a5u)<=13u?0xe1u:
                           (h->cpu.pc-0x59a5u)<=16u?0xe2u:0xe3u) &&
              lus_third_finish_outer(&h->bus)) ||
             lus_second_finish_owns(&h->bus,&h->cpu)) &&
            ((h->cpu.pc>=0x5e7bu && h->cpu.pc<=0x5e92u) ||
             (h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(h->cpu.pc==0x5e84u) {
                if(!lus_render_finish_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool ok=h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u ?
                lus_post_map_step(&h->bus,&h->cpu,&cycles) :
                lus_render_finish_step(&h->bus,&h->cpu,&cycles);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second display calls the same glyph wrapper with its own
         * live inline return. Keep the caller owner through pointer exchange. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xd1e8u && h->cpu.sp==0xe3u &&
            h->bus.mpr[5]==0x70u && lus_second_finish_outer(&h->bus) &&
            gr_code(&h->bus,0xd1e8u,(const uint8_t[]){0x20,0x60,0x5e},3)) {
            uint8_t prior=h->cpu.p;
            if(!gr_jsr(&h->bus,&h->cpu,0x5e60u)) return boundary(b,0);
            b->startup_low_us_draw_active=false;
            b->startup_us_display_caller=true;
            b->previous=prior;
            b->remaining=7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The live first display returns to its glyph JSR with the
         * $D1CD frame still below the current stack pointer. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xd1e8u && h->cpu.sp==0xe3u &&
            h->bus.mpr[5]==0x70u && lus_live_finish_outer(&h->bus) &&
            gr_code(&h->bus,0xd1e8u,(const uint8_t[]){0x20,0x60,0x5e},3)) {
            uint8_t prior=h->cpu.p;
            if(!gr_jsr(&h->bus,&h->cpu,0x5e60u)) return boundary(b,0);
            b->previous=prior;
            b->remaining=7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected US rectangle calls the same display routine with
         * its local $D1CD return and $457D reverse frame still live. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_low_us_draw_active &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            lus_ninth_post_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            unsigned depth=pc>=0xd124u && pc<=0xd131u ? 1u:0u;
            bool display=pc>=0xd0eau && pc<=0xd13eu &&
                selected_display_frame(&h->bus,false,h->cpu.sp,depth) &&
                gr_word(&h->bus,(uint16_t)(0x2100u|
                    (uint8_t)(h->cpu.sp+depth+1u)),0xd1e7u);
            bool divide=pc>=0x5a76u && pc<=0x5abcu &&
                selected_display_divide_frame(&h->bus,&h->cpu,false);
            if(display || divide) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                bool ok=display?startup_us_d0ea_step(&h->bus,&h->cpu,&cycles,true):
                    startup_us_display_divide_step(&h->bus,&h->cpu,&cycles,true);
                if(!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if(pc==0xd1e8u && h->cpu.sp==0xe1u &&
               gr_word(&h->bus,0x21e2u,0xd1cdu) &&
               gr_code(&h->bus,pc,(const uint8_t[]){0x20,0x60,0x5e},3)) {
                uint8_t prior=h->cpu.p;
                if(!gr_jsr(&h->bus,&h->cpu,0x5e60u)) return boundary(b,0);
                b->previous=prior;
                b->remaining=7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The first display wrapper can revisit the shared glyph body
         * after the optional address glyph returns. Its saved registers
         * and enclosing inline frame remain live below $A11D. */
        /* The first display wrapper calls $D0EA directly after its
         * clocked copy. The saved $D1E7 return remains above the live
         * $D1CD caller, and PHX temporarily adds one byte. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xd0eau && h->cpu.pc<=0xd13eu &&
            (lus_display_live_finish_outer(&h->bus) || lus_third_finish_outer(&h->bus)) &&
            h->bus.mpr[5]==0x70u && startup_jp_stack_word(&h->bus,0x21e2,0xd1e7u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!startup_us_d0ea_step(&h->bus,&h->cpu,&cycles,false) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (((h->cpu.pc>=0xa283u && h->cpu.pc<=0xa290u) && h->cpu.sp==0xd3u) ||
             ((h->cpu.pc>=0xa2a4u && h->cpu.pc<=0xa2fdu) && h->cpu.sp==0xd5u)) &&
            h->bus.mpr[5]==0x71u && gr_us_display_live_outer(&h->bus) &&
            gr_word(&h->bus,0x21d6u,0xa11du) &&
            gr_word(&h->bus,0x21d9u,0xa331u) &&
            gr_word(&h->bus,0x21dcu,0x5e7au) &&
            gr_word(&h->bus,0x2001u,0xd1d0u) && gr_word(&h->bus,0x2003u,0x5e63u) &&
            gr_return_code(&h->bus,false) &&
            gr_glyph_hash(&h->bus,0xa2a4u,0x5au,0xa7a8cffdu) &&
            gr_glyph_hash(&h->bus,0xa283u,14u,0x5adb6e1au)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_glyph_loop_execute(&h->bus,&h->cpu,&cycles,false,0xd5u) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Low-US list $A328/$A33C calls $A291 directly.  It retains
         * saved Y and the list return above the low renderer frame. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xa283u && h->cpu.pc<=0xa290u) ||
             (h->cpu.pc>=0xa291u && h->cpu.pc<=0xa2fdu) ||
             h->cpu.pc==0x5de8u) &&
            collision_glyph_direct_frame(&h->bus,false,0xe3u)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            bool ok=h->cpu.pc==0x5de8u ?
                theron_v1_collision_glyph_mapper_step(&h->bus,&h->cpu,&cycles,false,0xe3u) :
                theron_v1_collision_glyph_address_step(&h->bus,&h->cpu,&cycles,false,0xe3u);
            if (!ok || !cycles) return boundary(b,0);
            if(h->cpu.pc==0x5debu) {
                b->startup_low_us_collision_far=true; b->startup_phase=START_FAR;
            }
            /* The direct glyph's RTS has returned to the low list's BRA.
             * The saved Y remains live until the list executes PLY. */
            bool list_return=h->cpu.pc==0xa32cu || h->cpu.pc==0xa340u;
            b->startup_low_us_resume=list_return;
            b->startup_low_us_advanced=list_return;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0x59bbu && h->cpu.pc<=0x5a44u &&
            lub_product_frame(&h->bus,h->cpu.sp)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (theron_v1_native_loaded_entry_step(&h->bus,&h->cpu,&cycles)!=
                THERON_LOADED_ENTRY_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xda04u && h->cpu.pc<=0xda0du && lud_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!lud_step(&h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            if (h->cpu.pc==0xd98cu || h->cpu.pc==0xd9a2u || h->cpu.pc==0xd9cau)
                b->startup_low_us_resume=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xd9efu && h->cpu.pc<=0xda01u &&
            lub_post_product_frame(&h->bus)) {
            if (h->cpu.pc==0xd9efu) {
                if (!lub_post_product_tii(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!lub_post_product_step(&h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* A nested glyph may return to the low wrapper after its owner
         * released the resume flag. Reclaim only its authenticated frame. */
        if (b->phase==BOOT_LOADED && !b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0x5e7bu && h->cpu.sp==0xe8u &&
            lus_render_finish_frame(&h->bus,&h->cpu))
            b->startup_low_us_resume=true;
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp && b->startup_phase==START_IDLE &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0x4622u && h->cpu.sp==0xfau && h->bus.mpr[6]==0x6au &&
            gr_word(&h->bus,0x21fbu,0x0469u) && gr_word(&h->bus,0x21fdu,0x3f42u) &&
            gr_eq(&h->bus,0x21ffu,0x40u)) {
            b->startup_saved_mpr6=0x69u;
            b->startup_play_far=true;
            b->startup_phase=START_RESTORE;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp && b->startup_phase==START_IDLE &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0x4622u && h->cpu.sp==0xebu && h->bus.mpr[6]==0x6cu &&
            gr_word(&h->bus,0x21ec,0x306au) &&
            gr_word(&h->bus,0x21ed,0xdb30u) && gr_word(&h->bus,0x21ef,0x4577u)) {
            b->startup_saved_mpr6=0x6au;
            b->startup_low_jp_resume=false;
            b->startup_phase=START_RESTORE;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xdb07u && h->cpu.pc<0xdb25u &&
            startup_jp_direct_frame(&h->bus,0xeeu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!startup_jp_bitmap_repeat_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xd15bu || h->cpu.pc==0xd1a2u || h->cpu.pc==0xd1a4u) &&
            startup_jp_d13f_frame(&h->bus) &&
            !((h->cpu.pc==0xd1a2u || h->cpu.pc==0xd1a4u) &&
              gr_jp_selected_post_reverse_frame(&h->bus) &&
              (gr_word(&h->bus,0x21e6,0xd184u) ||
               gr_word(&h->bus,0x21e6,0xd19eu)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!startup_jp_d15b_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The post-reverse display calls $D0EA with its own $D1E7
         * return above the synthetic $4577 and the selected outer frame.
         * Route both its instructions and its nested decimal helper here. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            uint16_t pc=h->cpu.pc;
            unsigned depth=pc>=0xd124u && pc<=0xd131u ? 1u:0u;
            bool display=pc>=0xd0eau && pc<=0xd13eu &&
                selected_display_frame(&h->bus,true,h->cpu.sp,depth) &&
                gr_word(&h->bus,(uint16_t)(0x2100u|
                    (uint8_t)(h->cpu.sp+depth+1u)),0xd1e7u);
            bool divide=pc>=0x5a74u && pc<=0x5abcu &&
                selected_display_divide_frame(&h->bus,&h->cpu,true) &&
                (gr_jp_selected_post_reverse_frame(&h->bus) ||
                 gr_jp_selected_live_caller(&h->bus));
            if(display || divide) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if(!theron_v1_native_selected_display_step(&h->bus,&h->cpu,
                        &cycles,true) || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0x5a74u && h->cpu.pc<=0x5abcu &&
            (h->cpu.sp==0xdcu || h->cpu.sp==0xdbu) && startup_jp_stack_word(&h->bus,0x21dd,0xd12cu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!startup_jp_display_divide_step(&h->bus,&h->cpu,&cycles,false) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* A selected local BSR leaves its own return below the
         * second display's $D1E8 glyph call. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xd1e8u && h->cpu.sp==0xe1u &&
            gr_jp_selected_live_caller(&h->bus) &&
            gr_word(&h->bus,0x21e2,0xd1cdu)) {
            uint8_t lo,hi,patched_lo,patched_hi;
            if(!theron_v1_scene_cold_bus_read(&h->bus,0xd1ebu,&lo) ||
               !theron_v1_scene_cold_bus_read(&h->bus,0xd1ecu,&hi) ||
               !theron_v1_scene_cold_bus_read(&h->bus,0xd1d1u,&patched_lo) ||
               !theron_v1_scene_cold_bus_read(&h->bus,0xd1d2u,&patched_hi) ||
               (uint8_t)(lo+0x12u)!=patched_lo || hi!=patched_hi)
                return boundary(b,0);
            uint8_t prior=h->cpu.p;
            if(!gr_jsr(&h->bus,&h->cpu,0x5e3au)) return boundary(b,0);
            b->previous=prior;
            b->remaining=7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The decimal display returns to the JSR immediately before
         * its two self-modified inline descriptor bytes. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->cpu.pc==0xd1e8u &&
            !(h->cpu.sp==0xe3u && gr_jp_selected_caller_outer(&h->bus)) &&
            (startup_jp_d1a6_frame(&h->bus) ||
             startup_jp_display_divide_frame(&h->bus))) {
            uint8_t lo,hi,patched_lo,patched_hi;
            const uint8_t op[]={0x20,0x3a,0x5e};
            if(h->cpu.sp!=0xe1u ||
                !startup_jp_stack_word(&h->bus,0x21e2u,0xd1cdu) ||
                !startup_jp_stack_word(&h->bus,0x21e4u,0x4577u) ||
                !gr_code(&h->bus,0xd1e8u,op,sizeof op) ||
                !theron_v1_scene_cold_bus_read(&h->bus,0xd1ebu,&lo) ||
                !theron_v1_scene_cold_bus_read(&h->bus,0xd1ecu,&hi) ||
                !theron_v1_scene_cold_bus_read(&h->bus,0xd1d1u,&patched_lo) ||
                !theron_v1_scene_cold_bus_read(&h->bus,0xd1d2u,&patched_hi) ||
                (uint8_t)(lo+0x12u)!=patched_lo || hi!=patched_hi)
                return boundary(b,0);
            uint8_t prior=h->cpu.p;
            if(!gr_jsr(&h->bus,&h->cpu,0x5e3au)) return boundary(b,0);
            b->previous=prior;
            b->remaining=7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa47du && h->cpu.pc<=0xa48au &&
            startup_jp_display_tile_frame(&h->bus,&h->cpu)) {
            if(h->cpu.pc==0xa47du) {
                if(b->tia.active) return boundary(b,0);
                unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                b->tia=(TheronV1NativeLoadedTia){.src=0x208e,.dst=0x2f2c,
                    .mode=3,.len=24,.ratio=ratio,.left=17u*ratio,.cpu=h->cpu,.active=true};
                memcpy(b->tia.mpr,h->bus.mpr,sizeof b->tia.mpr);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!startup_jp_display_tile_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.sp==0xf4u || h->cpu.sp==0xf8u) &&
            h->cpu.pc>=0x4578u && h->cpu.pc<=0x459eu && h->bus.mpr[6]==0x6au &&
            ((h->cpu.sp==0xf4u && gr_word(&h->bus,0x21f5u,0xcca9u)) ||
             (h->cpu.sp==0xf8u && gr_word(&h->bus,0x21f9u,0x4621u)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_native_game_command_reference_restore_step(&h->bus,&h->cpu,true,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xce5du || h->cpu.pc==0xccaau)) {
            bool first=h->cpu.pc==0xce5du;
            if (h->cpu.sp!=(first?0xf2u:0xf6u) || h->bus.mpr[6]!=0x6au ||
                !gr_code(&h->bus,first?0xce5du:0xccaau,(const uint8_t[]){0x60},1) ||
                !gr_word(&h->bus,first?0x21f3u:0x21f7u,0x4577u) ||
                !gr_word(&h->bus,first?0x21f5u:0x21f9u,(first?0xcca9u:0x4621u)))
                return boundary(b,0);
            uint8_t prior=h->cpu.p,lo,hi;
            if (!gr_pop(&h->bus,&h->cpu,&lo) || !gr_pop(&h->bus,&h->cpu,&hi) ||
                (lo|((unsigned)hi<<8))!=0x4577u) return boundary(b,0);
            h->cpu.pc=0x4578u; b->previous=prior;
            b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.sp==0xf0u && h->cpu.pc>=0x4578u && h->cpu.pc<=0x459eu &&
            h->bus.mpr[6]==0x6au && gr_word(&h->bus,0x21f1u,0xce5cu) &&
            gr_word(&h->bus,0x21f3u,0x4577u) && gr_word(&h->bus,0x21f5u,0xcca9u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_native_game_command_reference_restore_step(&h->bus,&h->cpu,true,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.sp==0xe9u && h->cpu.pc>=0x4578u && h->cpu.pc<=0x459eu &&
            h->bus.mpr[6]==0x6cu && gr_word(&h->bus,0x21ea,0x4621u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_native_game_command_reference_restore_step(&h->bus,&h->cpu,true,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.sp==0xe5u && h->cpu.pc>=0x4578u && h->cpu.pc<=0x459eu &&
            h->bus.mpr[6]==0x6cu && (gr_word(&h->bus,0x21e6,0xd15cu) ||
             (gr_jp_selected_post_reverse_frame(&h->bus) &&
              (gr_word(&h->bus,0x21e6,0xd184u) || gr_word(&h->bus,0x21e6,0xd19eu))))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_native_game_command_reference_restore_step(&h->bus,&h->cpu,true,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; bool ok=false;
            if(h->cpu.pc>=0xd15du && h->cpu.pc<=0xd17fu &&
               gr_jp_selected_post_reverse_frame(&h->bus))
                ok=gr_jp_selected_post_reverse_step(&h->bus,&h->cpu,&cycles);
            else if(h->cpu.pc>=0xd181u && h->cpu.pc<=0xd1a6u &&
                    gr_jp_selected_post_reverse_frame(&h->bus))
                ok=gr_jp_selected_post_setup_step(&h->bus,&h->cpu,&cycles);
            else if(h->cpu.pc>=0x5a74u && h->cpu.pc<=0x5abcu &&
                    gr_jp_selected_post_reverse_divide(&h->bus,&h->cpu))
                ok=startup_jp_display_divide_step(&h->bus,&h->cpu,&cycles,true);
            else if(h->cpu.pc>=0xd1aau && h->cpu.pc<=0xd1c9u &&
                    h->cpu.sp==0xe3u && gr_jp_selected_post_body_frame(&h->bus)) {
                if(h->cpu.pc==0xd1c2u) {
                    unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                    if(!gr_jp_selected_post_body_tii(&b->tia,&h->bus,&h->cpu,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                ok=gr_jp_selected_post_body_step(&h->bus,&h->cpu,&cycles);
            }
            else if((h->cpu.pc==0x43bfu || h->cpu.pc==0x43c2u ||
                     h->cpu.pc==0x43c4u || h->cpu.pc==0xd1ccu ||
                     h->cpu.pc==0xd1e5u) &&
                    gr_jp_selected_post_body_frame(&h->bus))
                ok=gr_jp_selected_post_map_step(&h->bus,&h->cpu,&cycles);
            else if(h->cpu.pc>=0x453au && h->cpu.pc<=0x4577u &&
                    h->cpu.sp<=0xe3u && h->cpu.sp>=0xe0u &&
                    h->bus.mpr[6]==0x6cu &&
                    gr_jp_selected_post_reverse_frame(&h->bus))
                ok=theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,true,&cycles);
            if(cycles || ok) {
                if(!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xd1efu || h->cpu.pc==0xd1ceu ||
             h->cpu.pc==0xd1d5u || h->cpu.pc==0xd1d8u ||
             h->cpu.pc==0xd1d9u || h->cpu.pc==0xd1dbu ||
             h->cpu.pc==0xd1deu || h->cpu.pc==0xd1e5u ||
             h->cpu.pc==0xd1e8u) &&
            ((h->cpu.pc!=0xd1e5u && h->cpu.pc!=0xd1e8u) || h->cpu.sp==0xe3u) &&
            (gr_jp_selected_caller_outer(&h->bus) ||
             (((h->cpu.pc==0xd1efu && (h->cpu.sp==0xe1u || h->cpu.sp==0xe3u)) ||
               (h->cpu.sp==0xe3u && (h->cpu.pc==0xd1ceu || h->cpu.pc==0xd1d5u ||
                h->cpu.pc==0xd1d8u || h->cpu.pc==0xd1d9u || h->cpu.pc==0xd1dbu ||
                h->cpu.pc==0xd1deu || h->cpu.pc==0xd1e5u || h->cpu.pc==0xd1e8u))) &&
              gr_jp_selected_live_caller(&h->bus)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(h->cpu.pc==0xd1deu) {
                unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                if(!gr_jp_selected_caller_tii(&b->tia,&h->bus,&h->cpu,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if(!gr_jp_selected_caller_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected glyph restores the wrapper's saved registers and
         * inline pointer before resuming the display caller. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0x5e55u && h->cpu.pc<=0x5e6cu) ||
             (h->cpu.pc>=0x59a3u && h->cpu.pc<=0x59b6u)) &&
            gr_jp_selected_return_outer(&h->bus)) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0x5e5eu) {
                if(!gr_jp_selected_return_tii(&b->tia,&h->bus,&h->cpu,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!gr_jp_selected_return_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Give the selected character loop priority over the shared
         * display wrapper at $A4AB and subsequent returns. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xa496u && h->cpu.pc<=0xa4dau) ||
             (h->cpu.pc>=0xa3fbu && h->cpu.pc<=0xa406u && h->cpu.sp==(uint8_t)(startup_jp_selected_glyph_sp(&h->bus)-6u))) &&
            gr_jp_post_glyph_frame(&h->bus,startup_jp_selected_glyph_sp(&h->bus))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!gr_jp_post_glyph_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* After the first glyph RTS, the selected display wrapper calls
         * its additional glyph. The consumed return slot is reused by JSR. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (gr_jp_selected_extra_frame(&h->bus) ||
             startup_jp_display_wrapper_frame(&h->bus)) && h->bus.mpr[5]==0x71u &&
            (h->cpu.pc==0x5e52u || (h->cpu.pc>=0xa48cu && h->cpu.pc<=0xa4bau))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool selected=gr_jp_selected_extra_frame(&h->bus);
            bool live=selected && gr_jp_selected_live_caller(&h->bus);
            bool short_frame=selected && (!live || gr_word(&h->bus,0x21dc,0x5e51u) ||
                gr_word(&h->bus,0x21dc,0x5e54u));
            if(h->cpu.pc==0x5e52u) {
                if(h->cpu.sp!=(short_frame?0xddu:0xdbu) ||
                   !startup_jp_stack_word(&h->bus,0x2003,0x5e3du) ||
                   !gr_return_code(&h->bus,true) ||
                   !gr_glyph_hash(&h->bus,0xa48c,47,0x51c6d0c0u) ||
                   !gr_jsr(&h->bus,&h->cpu,0xa48cu)) return boundary(b,0);
                cycles=7;
            } else if(!gr_extra_glyph_step(&h->bus,&h->cpu,&cycles,true,
                         short_frame?0xdbu:0xd9u))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected $A190 glyph calls System Card $E060. Its
         * $6C caller frame is distinct from the ordinary $6B glyphs.
         * Stop at $A19A after the firmware restores the caller windows. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xe060u || h->cpu.pc==0xf124u ||
             h->cpu.pc==0xf127u || h->cpu.pc==0xf129u || h->cpu.pc==0xf12bu ||
             (h->cpu.pc>=0xf12cu && h->cpu.pc<=0xf27du) ||
             (h->cpu.pc>=0xf2ccu && h->cpu.pc<=0xf308u)) &&
            h->bus.mpr[2]==0x68u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(theron_v1_native_loaded_entry_step(&h->bus,&h->cpu,&cycles)!=
                    THERON_LOADED_ENTRY_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* $A144 selects the glyph output path. The BIOS path uses
         * an interrupt-atomic alternating-source transfer before its JSR. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa144u && h->cpu.pc<=0xa197u &&
            gr_nested_glyph_frame(&h->bus,true,0xdbu)) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0xa190u) {
                if(!gr_jp_bios_tai_begin(&b->tia,&h->bus,&h->cpu,0xdbu,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=h->cpu.pc==0xa197u ?
                gr_jp_bios_call_step(&h->bus,&h->cpu,&cycles,0xdbu) :
                gr_jp_nested_dispatch_step(&h->bus,&h->cpu,&cycles,0xdbu);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected second display's additional glyph can call $A120.
         * Its saved Y and JSR return sit below the $5E54 wrapper return. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa120u && h->cpu.pc<=0xa142u &&
            gr_nested_glyph_frame(&h->bus,true,0xdbu)) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0xa135u) {
                if(!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,true,0xdbu,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=h->cpu.pc<=0xa134u ?
                gr_nested_glyph_step(&h->bus,&h->cpu,&cycles,true,0xdbu) :
                gr_nested_glyph_tail_step(&h->bus,&h->cpu,&cycles,true,0xdbu);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* $A144 selects the glyph output path. The BIOS path uses
         * an interrupt-atomic alternating-source transfer before its JSR. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa144u && h->cpu.pc<=0xa197u &&
            gr_nested_glyph_frame(&h->bus,true,0xd9u)) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0xa190u) {
                if(!gr_jp_bios_tai_begin(&b->tia,&h->bus,&h->cpu,0xd9u,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=h->cpu.pc==0xa197u ?
                gr_jp_bios_call_step(&h->bus,&h->cpu,&cycles,0xd9u) :
                gr_jp_nested_dispatch_step(&h->bus,&h->cpu,&cycles,0xd9u);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected display's additional glyph can call $A120.
         * Its saved Y and JSR return sit below the $5E54 wrapper return. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa120u && h->cpu.pc<=0xa142u &&
            gr_nested_glyph_frame(&h->bus,true,0xd9u)) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0xa135u) {
                if(!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,true,0xd9u,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=h->cpu.pc<=0xa134u ?
                gr_nested_glyph_step(&h->bus,&h->cpu,&cycles,true,0xd9u) :
                gr_nested_glyph_tail_step(&h->bus,&h->cpu,&cycles,true,0xd9u);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The compact address and row builders share the selected glyph
         * frame. The mapper changes MPR4 before returning to the rows. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xa2b6u && h->cpu.pc<0xa2d9u) ||
             (h->cpu.pc>=0x44f1u && h->cpu.pc<=0x44fau) ||
             (h->cpu.pc>=0xa2dau && h->cpu.pc<=0xa2fcu)) &&
            ((h->cpu.pc>=0x44f1u && h->cpu.pc<=0x44fau) ?
             gr_jp_compact_mapper_frame(&h->bus,h->cpu.pc,startup_jp_selected_glyph_sp(&h->bus)) :
             gr_nested_glyph_frame(&h->bus,true,startup_jp_selected_glyph_sp(&h->bus)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            uint16_t pc=h->cpu.pc;
            bool ok=pc>=0x44f1u && pc<=0x44fau ?
                gr_jp_compact_mapper_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)) :
                pc<0xa2d9u ? gr_jp_compact_address_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)) :
                pc<0xa2f6u ? gr_jp_compact_rows_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)) :
                gr_jp_compact_tile_entry_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus));
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected glyph may end with the inline two-byte copy or
         * enter the third tile. Its outer character loop retains the
         * selected $D9 frame after the glyph returns. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xa336u &&
            gr_jp_tile_caller_frame(&h->bus,&h->cpu,startup_jp_selected_glyph_sp(&h->bus))) {
            if(!gr_jp_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,startup_jp_selected_glyph_sp(&h->bus),
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
            return step_loaded_tia(b,budget);
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa33eu && h->cpu.pc<=0xa356u &&
            gr_nested_glyph_frame(&h->bus,true,startup_jp_selected_glyph_sp(&h->bus))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!gr_jp_third_tile_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Resume the selected first tile at $A239. The address
         * helper uses the JSR return and the second tile has a new frame. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xa239u && h->cpu.pc<=0xa23fu) ||
             (h->cpu.pc>=0xa2feu && h->cpu.pc<=0xa33du) ||
             (h->cpu.pc>=0xa3fbu && h->cpu.pc<=0xa406u)) &&
            gr_nested_glyph_frame(&h->bus,true,startup_jp_selected_glyph_sp(&h->bus))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=(h->cpu.pc>=0xa2feu && h->cpu.pc<=0xa33du) || h->cpu.pc>=0xa3fbu ?
                gr_jp_tile_caller_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)) :
                gr_jp_pose_caller_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus));
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The first tile of the selected glyph retains the JSR $A236
         * return. Clock the VDC transfers before resuming the caller. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa357u && h->cpu.pc<=0xa3fau &&
            h->cpu.sp==(uint8_t)(startup_jp_selected_glyph_sp(&h->bus)-5u) && gr_jp_tile_call_frame(&h->bus,startup_jp_selected_glyph_sp(&h->bus))) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0xa37du || h->cpu.pc==0xa386u ||
               h->cpu.pc==0xa3e9u || h->cpu.pc==0xa3f2u) {
                if(!gr_jp_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,startup_jp_selected_glyph_sp(&h->bus),ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!gr_jp_compact_tile_setup_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)) &&
               !gr_jp_tile_vdc_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)))
                return boundary(b,0);
            if(!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The live JP extra glyph directly calls the address body.
         * Its frame differs from the selected display's mapper saves. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xa421u && h->cpu.pc<=0xa47cu) ||
             (h->cpu.pc>=0xa407u && h->cpu.pc<=0xa414u)) &&
            collision_glyph_direct_frame(&h->bus,true,0xd4u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_collision_glyph_address_step(&h->bus,&h->cpu,&cycles,true,0xd4u) ||
               !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second local display retains two additional BSR bytes
         * while its $A47D tile copy and glyph loop execute. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xa47du && h->cpu.pc<=0xa48au) ||
             (h->cpu.pc>=0xa421u && h->cpu.pc<=0xa47cu) ||
             (h->cpu.pc>=0xa407u && h->cpu.pc<=0xa414u)) &&
            gr_jp_selected_live_caller(&h->bus) &&
            gr_jp_selected_tile_frame(&h->bus,&h->cpu)) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0xa47du) {
                if(!gr_jp_selected_tile_tii(&b->tia,&h->bus,&h->cpu,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!gr_jp_selected_tile_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* After System Card returns, the selected $6C glyph frame
         * normalizes and expands its bitmap before calling $A357. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa19au && h->cpu.pc<=0xa236u &&
            gr_nested_glyph_frame(&h->bus,true,startup_jp_selected_glyph_sp(&h->bus))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=h->cpu.pc<=0xa208u ?
                gr_jp_normalize_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus)) :
                gr_jp_glyph_copy_step(&h->bus,&h->cpu,&cycles,startup_jp_selected_glyph_sp(&h->bus));
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected display wrapper uses the same glyph code as the
         * low-JP caller, with a different live return frame and entry SP. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xa421u && h->cpu.pc<=0xa47cu) ||
             (h->cpu.pc>=0xa407u && h->cpu.pc<=0xa414u)) &&
            startup_jp_display_tile_frame(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xa421u &&
                (!gr_glyph_hash(&h->bus,0xa421,0x5c,0x2563eb52u) ||
                 !gr_glyph_hash(&h->bus,0xa407,14,0x5adb6e1au)))
                return boundary(b,0);
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            uint8_t entry_sp=gr_jp_selected_tile_frame(&h->bus,&h->cpu)?0xdbu:0xd9u;
            if(!gr_glyph_loop_execute(&h->bus,&h->cpu,&cycles,true,entry_sp) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            gr_jp_selected_live_caller(&h->bus)) {
            TheronV1ColdCpu normalized=h->cpu;
            if(!gr_jp_selected_wrapper_owns(&normalized))
                normalized.sp=(uint8_t)(normalized.sp+2u);
            if(gr_jp_selected_wrapper_owns(&normalized)) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if(!gr_jp_selected_wrapper_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The second selected wrapper uses the same helper with a
         * different caller return and two fewer live stack bytes. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x5e3au || (h->cpu.pc>=0x5e3du && h->cpu.pc<=0x5e4fu) ||
             (h->cpu.pc>=0x5981u && h->cpu.pc<=0x59a2u) ||
             (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u)) &&
            gr_jp_selected_wrapper_frame(&h->bus) &&
            gr_jp_selected_wrapper_owns(&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!gr_jp_selected_wrapper_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x5e3au || (h->cpu.pc>=0x5e3du && h->cpu.pc<=0x5e4fu) ||
             (h->cpu.pc>=0x5981u && h->cpu.pc<=0x59a2u) ||
             (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u)) &&
            startup_jp_display_wrapper_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!startup_jp_display_wrapper_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xd0eau && h->cpu.pc<=0xd13eu &&
            (startup_jp_d1a6_frame(&h->bus) ||
             startup_jp_display_divide_frame(&h->bus))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!startup_jp_d0ea_step(&h->bus,&h->cpu,&cycles,false) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xd1c9u || h->cpu.pc==0xd1ccu ||
             h->cpu.pc==0xd1e5u || h->cpu.pc==0x43bfu ||
             h->cpu.pc==0x43c2u || h->cpu.pc==0x43c4u) &&
            startup_jp_d1a6_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!startup_jp_d1c9_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xd1b2u && h->cpu.pc<=0xd1c2u &&
            startup_jp_d1a6_frame(&h->bus)) {
            if (h->cpu.pc==0xd1c2u) {
                if (b->tia.active || h->cpu.sp!=0xe3u ||
                    !startup_jp_stack_word(&h->bus,0x21e4,0x4577u))
                    return boundary(b,0);
                static const uint8_t op[]={0x73,0x8c,0x20,0xba,0x20,0x02,0x00};
                for(unsigned i=0;i<sizeof op;i++)
                    if(!startup_jp_eq(&h->bus,(uint16_t)(0xd1c2u+i),op[i]))
                        return boundary(b,0);
                unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                b->tia=(TheronV1NativeLoadedTia){.src=0x208c,.dst=0x20ba,
                    .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=h->cpu,.active=true};
                memcpy(b->tia.mpr,h->bus.mpr,sizeof b->tia.mpr);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!startup_jp_d1b2_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            startup_jp_d1a6_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (pc==0xd1a6u && h->cpu.sp==0xe5u) {
                if (!gr_jsr(&h->bus,&h->cpu,0x453au)) return boundary(b,0);
                cycles=7;
            } else if (pc>=0x453au && pc<=0x4577u) {
                if (!theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,true,&cycles))
                    return boundary(b,0);
            } else if (pc>=0xd1aau && pc<0xd1b2u) {
                if (!startup_jp_d1a6_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            }
            if (cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The third JP bitmap begins with a one-byte inline helper.
         * Its synthetic $4577 return remains above the far frame. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            startup_jp_d13f_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (pc==0xd13fu && h->cpu.sp==0xe9u) {
                if (!gr_jsr(&h->bus,&h->cpu,0x453au)) return boundary(b,0);
                cycles=7;
            } else if (pc>=0x453au && pc<=0x4577u) {
                if (!theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,true,&cycles))
                    return boundary(b,0);
            } else if (pc>=0xd143u && pc<0xd15bu) {
                if (!startup_jp_d13f_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            }
            if (cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The third descriptor follows the two direct bitmap calls. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xdb2au || h->cpu.pc==0xdb2cu) &&
            h->cpu.sp==0xeeu && startup_jp_direct_frame(&h->bus,0xeeu) &&
            startup_jp_stack_word(&h->bus,0xdb2au,0xbba6u) &&
            startup_jp_eq(&h->bus,0xdb2cu,0x20) &&
            startup_jp_stack_word(&h->bus,0xdb2du,0x45ddu) &&
            startup_jp_stack_word(&h->bus,0xdb2fu,0x913fu)) {
            if (h->cpu.pc==0xdb2cu) {
                b->startup_phase=START_FAR;
                if (!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            uint8_t prior=h->cpu.p, x;
            if (!theron_v1_scene_cold_bus_read(&h->bus,0x20bb,&x))
                return boundary(b,0);
            h->cpu.x=x; h->cpu.p=(uint8_t)((prior&~0x82u)|(x&0x80u)|(x?0u:2u));
            h->cpu.pc=0xdb2cu;
            b->previous=prior;
            b->remaining=(uint64_t)4u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second JP outline calls the direct bitmap through $DB02.
         * Leave the real JSR to the far gateway, then execute the bitmap
         * prefix under its retained synthetic return frame. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            (b->startup_low_jp_resume || h->cpu.pc==0xdb25u) && (h->cpu.pc==0xdb02u || h->cpu.pc==0xdb25u) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.sp==0xeeu && gr_low_jp_return_outer(&h->bus)) {
            b->startup_low_jp_resume=false;
            b->startup_saved_mpr6=h->bus.mpr[6];
            b->startup_phase=START_FAR;
            if (!step_startup_scene(b,&q)) return boundary(b,0);
            return q;
        }
        if (b->phase==BOOT_LOADED && b->startup_low_jp_draw_active &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!ljdt_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0xba4au) b->startup_low_jp_draw_active=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected US descriptor's final JMP reaches the RTS at
         * $4AB1. Its real far frame returns to $4628 for the common
         * mapper restore. The inline reader has already released it. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc==0x4ab1u && h->cpu.sp==0xe9u &&
            lub_wait_bacd_frame(&h->bus,&h->cpu) &&
            lub_eq(&h->bus,0x4ab1u,0x60u) &&
            lub_word(&h->bus,0x21eau,0x4627u)) {
            uint8_t prior=h->cpu.p,lo,hi;
            if (!lusdt_pop(&h->bus,&h->cpu,&lo) ||
                !lusdt_pop(&h->bus,&h->cpu,&hi)) return boundary(b,0);
            h->cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
            b->startup_low_us_restore=true;
            b->previous=prior;
            b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-US draw prefix calls the independently timed inline
         * bitmap reader at $BACD. Release the prefix only for its exact
         * live JSR frame so the reader can take ownership below. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_draw_active && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xbacdu && h->cpu.sp==0xe7u &&
            lub_wait_bacd_frame(&h->bus,&h->cpu) &&
            lub_word(&h->bus,0x21e8,0x4aab))
            b->startup_low_us_draw_active=false;
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            lus_display_finish_owns(&h->bus,&h->cpu)) {
            if(h->cpu.pc==0x5e84u) {
                if(!lus_display_finish_tii(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_display_finish_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Both direct and nested US display glyphs use the same mapper
         * but retain different JSR depths. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            b->startup_phase==START_IDLE && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x5de8u || h->cpu.pc==0x5debu || h->cpu.pc==0x5df0u ||
             h->cpu.pc==0x5df7u || h->cpu.pc==0x5dfau) &&
            collision_glyph_mapper_frame(&h->bus,false,0xd6u)) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0x5debu) {
                if(b->startup_far.active || b->startup_display_glyph_far ||
                   (h->cpu.sp!=0xd1u && h->cpu.sp!=0xd4u)) return boundary(b,0);
                b->startup_display_glyph_far=true; b->startup_phase=START_FAR;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if(h->cpu.pc==0x5df0u) {
                if(!theron_v1_collision_glyph_mapper_transfer_begin(&b->tia,&h->bus,&h->cpu,0xd6u,ratio)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_collision_glyph_mapper_step(&h->bus,&h->cpu,&cycles,false,0xd6u) || !cycles)
                return boundary(b,0);
            b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (lus_display_second_loop_owns(&h->bus,&h->cpu) ||
             ((h->cpu.pc==0xa32cu || h->cpu.pc==0xa334u ||
               h->cpu.pc==0xa335u || h->cpu.pc==0xa336u) &&
              h->cpu.sp==(uint8_t)(((h->cpu.pc==0xa335u || h->cpu.pc==0xa336u)?0xd9u:0xd8u)
                +(lus_display_second_live(&h->bus)?2u:0u)) && lus_display_second_frame(&h->bus)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool loop=lus_display_second_loop_owns(&h->bus,&h->cpu);
            if (!(loop ? gr_glyph_loop_execute(&h->bus,&h->cpu,&cycles,false,0xd6u) :
                 lus_display_second_list_step(&h->bus,&h->cpu,&cycles)) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            b->startup_phase==START_IDLE && !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            lus_display_nested_owns(&h->bus,&h->cpu)) {
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(h->cpu.pc==0xa123u) {
                if(!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,false,0xd9u,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if(h->cpu.pc==0xa1b2u) {
                if(!gr_us_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xd9u,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if(h->cpu.pc==0xa1f9u || h->cpu.pc==0xa202u ||
               h->cpu.pc==0xa265u || h->cpu.pc==0xa26eu) {
                if(!gr_us_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xd9u,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if(h->cpu.pc==0x5debu) {
                if(b->startup_far.active || b->startup_display_glyph_far ||
                   !collision_glyph_mapper_frame(&h->bus,false,0xd9u))
                    return boundary(b,0);
                b->startup_display_glyph_far=true;
                b->startup_phase=START_FAR;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if(h->cpu.pc==0x5df0u) {
                if(!theron_v1_collision_glyph_mapper_transfer_begin(&b->tia,&h->bus,&h->cpu,0xd6u,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            /* The address helper shares $A283..$A290 with the tile
             * caller. Its live $A2E7 return selects the address owner. */
            bool address_helper=h->cpu.pc>=0xa283u && h->cpu.pc<=0xa290u &&
                h->cpu.sp==0xd1u && gr_word(&h->bus,0x21d2u,0xa2e7u) &&
                gr_nested_glyph_frame(&h->bus,false,0xd9u);
            bool ok=address_helper ?
                theron_v1_collision_glyph_address_step(&h->bus,&h->cpu,&cycles,false,0xd6u) :
                (h->cpu.pc==0x5df7u || h->cpu.pc==0x5dfau)?
                theron_v1_collision_glyph_mapper_step(&h->bus,&h->cpu,&cycles,false,0xd6u):
                ground_nested_glyph_step(&h->bus,&h->cpu,&cycles,false,0xd9u);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u &&
            h->bus.mpr[6]==0x6cu &&
            (gr_word(&h->bus,0x21e2u,0xd1cdu) || lus_second_finish_outer(&h->bus))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_display_post_map_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa291u && h->cpu.pc<0xa2a4u && h->cpu.sp==0xd6u &&
            collision_glyph_direct_frame(&h->bus,false,0xd6u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_collision_glyph_address_step(&h->bus,&h->cpu,&cycles,false,0xd6u) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xa342u && h->cpu.pc<=0xa361u) ||
             (h->cpu.pc>=0xa277u && h->cpu.pc<=0xa282u) ||
             (h->cpu.pc>=0xa332u && h->cpu.pc<=0xa336u)) &&
            gr_us_extra_tail_parent(&h->bus,0xd9u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!gr_us_extra_tail_step(&h->bus,&h->cpu,&cycles,0xd9u) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xd1efu && h->cpu.sp==0xe1u && h->bus.mpr[6]==0x6cu &&
            gr_word(&h->bus,0x21e2u,0xd1cdu) && gr_word(&h->bus,0x2003u,0xd1efu) &&
            gr_eq(&h->bus,0xd1efu,0x60u)) {
            unsigned cycles=7; uint8_t prior=h->cpu.p,lo,hi;
            if(!gr_pop(&h->bus,&h->cpu,&lo) || !gr_pop(&h->bus,&h->cpu,&hi))
                return boundary(b,0);
            h->cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The third display's inline return dispatches to the same RTS,
         * with its selected local BSR frame still on the stack. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xd1efu && h->cpu.sp==0xe3u &&
            theron_v1_native_game_command_us_third_restore_frame(&h->bus) &&
            gr_word(&h->bus,0x21e4u,0x457du) &&
            gr_word(&h->bus,0x2003u,0xd1efu) && gr_eq(&h->bus,0xd1efu,0x60u)) {
            unsigned cycles=7; uint8_t prior=h->cpu.p,lo,hi;
            if(!gr_pop(&h->bus,&h->cpu,&lo) || !gr_pop(&h->bus,&h->cpu,&hi))
                return boundary(b,0);
            h->cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xd185u && h->cpu.pc<=0xd19fu) ||
             h->cpu.pc==0xd1a1u || h->cpu.pc==0xd1a2u || h->cpu.pc==0xd1a4u || h->cpu.pc==0xd1a6u) &&
            lus_third_display_tail_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_third_display_tail_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->startup_low_us_draw_active=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The third display's inline helper retains its own $D19E
         * BSR below the synthetic $457D return. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.sp>=0xe1u && h->cpu.sp<=0xe3u &&
            h->cpu.pc>=0x4540u && h->cpu.pc<=0x457du &&
            lus_third_display_tail_frame(&h->bus) &&
            gr_word(&h->bus,0x21e6u,0xd19eu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,false,&cycles) || !cycles)
                return boundary(b,0);
            b->startup_low_us_draw_active=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second display call has consumed $D1CD. Its inline
         * helper and mapper run with two fewer enclosing stack bytes. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xd1ceu && h->cpu.sp==0xe3u &&
            h->bus.mpr[5]==0x70u && lus_us_caller_outer(&h->bus) &&
            gr_word(&h->bus,0x2003u,0xd1efu)) {
            unsigned cycles=7; uint8_t prior=h->cpu.p;
            if(!gr_jsr(&h->bus,&h->cpu,0x5e60u)) return boundary(b,0);
            b->startup_us_display_caller=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second glyph has its own live frame. Release the wrapper
         * owner after its JSR so the qualified glyph owner can resume. */
        if (b->phase==BOOT_LOADED && b->startup_us_display_caller &&
            !b->startup_far_source.jp && h->cpu.pc==0xa319u &&
            h->cpu.sp==0xdbu && h->bus.mpr[5]==0x71u &&
            lus_us_caller_outer(&h->bus) &&
            !(gr_word(&h->bus,0x21e6,0xd184u) || gr_word(&h->bus,0x21e6,0xd19eu)) &&
            gr_word(&h->bus,0x21dc,0x5e7au) &&
            (gr_word(&h->bus,0x2001,0xd1d0u) || gr_word(&h->bus,0x2001,0xd1eau)) &&
            gr_word(&h->bus,0x2003,0x5e63u))
            b->startup_us_display_caller=false;
        /* The selected third display hands its nested glyph to the
         * shared owner with the $D184/$D19E frame still live. */
        if (b->phase==BOOT_LOADED && b->startup_us_display_caller &&
            !b->startup_far_source.jp && h->cpu.pc==0xa110u &&
            h->cpu.sp==0xd8u && gr_nested_glyph_frame(&h->bus,false,0xdbu))
            b->startup_us_display_caller=false;
        if (b->phase==BOOT_LOADED && b->startup_us_display_caller &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; bool ok=false;
            if(h->cpu.pc==0x5e60u || (h->cpu.pc>=0x5983u && h->cpu.pc<=0x59a2u))
                ok=lus_us_caller_glyph_step(&h->bus,&h->cpu,&cycles);
            else if((h->cpu.pc>=0x5e63u && h->cpu.pc<=0x5e75u) ||
                    (h->cpu.pc>=0x4501u && h->cpu.pc<=0x450au))
                ok=lus_us_caller_renderer_step(&h->bus,&h->cpu,&cycles);
            else if(h->cpu.pc==0xa30au && h->cpu.sp==0xdbu) {
                if(!lus_us_caller_tile_begin(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            } else if((h->cpu.pc>=0xa311u && h->cpu.pc<=0xa317u) ||
                      (h->cpu.pc>=0xa2a4u && h->cpu.pc<=0xa2fdu) ||
                      (h->cpu.pc>=0xa283u && h->cpu.pc<=0xa290u))
                ok=h->cpu.pc>=0xa311u && h->cpu.pc<=0xa317u ?
                    lus_us_caller_tile_step(&h->bus,&h->cpu,&cycles) :
                    lus_us_caller_loop_step(&h->bus,&h->cpu,&cycles);
            else if(h->cpu.pc==0x5e78u) {
                ok=lus_us_caller_second_glyph(&h->bus,&h->cpu,&cycles);
            } else if (((h->cpu.pc>=0xa319u && h->cpu.pc<=0xa341u) ||
                        (h->cpu.pc>=0xa2feu && h->cpu.pc<=0xa309u)) &&
                       (gr_word(&h->bus,0x21e6,0xd184u) ||
                        gr_word(&h->bus,0x21e6,0xd19eu)) &&
                       gr_word(&h->bus,0x21dc,0x5e7au) &&
                       lus_us_caller_outer(&h->bus)) {
                ok=gr_extra_glyph_step(&h->bus,&h->cpu,&cycles,false,0xdbu);
            } else if(h->cpu.pc==0xa319u && h->cpu.sp==0xdbu) {
                b->startup_us_display_caller=false;
                return boundary(b,0); /* next glyph has its own frame */
            }
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The first display call can enter the second glyph with a
         * different enclosing return than the selected display wrapper. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            b->startup_phase==START_IDLE && !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->bus.mpr[5]==0x71u && gr_us_display_live_outer(&h->bus) &&
            gr_word(&h->bus,0x21dc,0x5e7a) &&
            ((h->cpu.pc>=0xa319u && h->cpu.pc<=0xa341u) ||
             (h->cpu.pc>=0xa2feu && h->cpu.pc<=0xa309u) ||
             (h->cpu.pc>=0xa277u && h->cpu.pc<=0xa290u) ||
             (h->cpu.pc>=0xa342u && h->cpu.pc<=0xa361u) ||
             (h->cpu.pc>=0xa110u && h->cpu.pc<=0xa123u) ||
             (h->cpu.pc>=0xa12au && h->cpu.pc<=0xa153u) ||
             (h->cpu.pc>=0xa156u && h->cpu.pc<=0xa2fdu) ||
             (h->cpu.pc>=0x5de8u && h->cpu.pc<=0x5dfau) ||
             (h->cpu.pc>=0x44f7u && h->cpu.pc<=0x4500u))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(h->cpu.pc==0x5debu) {
                if(b->startup_far.active || b->startup_display_glyph_far ||
                   h->cpu.sp!=0xd3u || !collision_glyph_mapper_frame(&h->bus,false,0xd8u))
                    return boundary(b,0);
                b->startup_display_glyph_far=true; b->startup_phase=START_FAR;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if(h->cpu.pc==0x5df0u) {
                if(!theron_v1_collision_glyph_mapper_transfer_begin(&b->tia,&h->bus,&h->cpu,0xd8u,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if(h->cpu.pc==0xa1b2u) {
                if(!gr_us_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xdbu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if(h->cpu.pc==0xa1f9u || h->cpu.pc==0xa202u ||
               h->cpu.pc==0xa265u || h->cpu.pc==0xa26eu) {
                if(!gr_us_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xdbu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if(h->cpu.pc==0xa123u) {
                if(!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,false,0xdbu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool ok=(h->cpu.pc==0x5df7u || h->cpu.pc==0x5dfau) ?
                theron_v1_collision_glyph_mapper_step(&h->bus,&h->cpu,&cycles,false,0xd8u) :
                ground_nested_glyph_step(&h->bus,&h->cpu,&cycles,false,0xdbu);
            if(!ok || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xa291u && h->cpu.pc<0xa2a4u && h->cpu.sp==0xd8u &&
            collision_glyph_direct_frame(&h->bus,false,0xd8u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!theron_v1_collision_glyph_address_step(&h->bus,&h->cpu,&cycles,false,0xd8u) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            lus_display_second_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_display_second_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x5e60u || (h->cpu.pc>=0x5983u && h->cpu.pc<=0x59a2u)) &&
            lus_display_glyph_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_display_glyph_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xa30au || (h->cpu.pc>=0xa311u && h->cpu.pc<=0xa317u) ||
             (h->cpu.pc>=0xa2a4u && h->cpu.pc<=0xa2fdu) ||
             (h->cpu.pc>=0xa283u && h->cpu.pc<=0xa290u)) &&
            h->bus.mpr[6]==0x6cu && lus_display_tile_frame(&h->bus)) {
            if(h->cpu.pc==0xa30au) {
                if(!lus_display_tile_begin(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=h->cpu.pc>=0xa311u?lus_display_tile_step(&h->bus,&h->cpu,&cycles):
                lus_display_loop_step(&h->bus,&h->cpu,&cycles);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0x5e63u && h->cpu.pc<=0x5e75u) ||
             (h->cpu.pc>=0x4501u && h->cpu.pc<=0x450au)) &&
            lus_display_glyph_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if(!lus_display_renderer_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0x5a76u && h->cpu.pc<=0x5aeeu &&
            (startup_us_display_divide_frame(&h->bus) ||
             startup_us_second_divide_frame(&h->bus) ||
             startup_us_third_divide_frame(&h->bus) ||
             startup_us_post_divide_frame(&h->bus))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!startup_us_display_divide_step(&h->bus,&h->cpu,&cycles,false) || !cycles)
                return boundary(b,0);
            if(h->cpu.pc==0xd12du) b->startup_low_us_draw_active=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_low_us_draw_active &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            if (h->cpu.pc==0x4628u && h->cpu.sp==0xebu) {
                /* The real target RTS has reached the far restore. */
                b->startup_low_us_draw_active=false;
            } else {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if (h->cpu.pc>=0x4540u && h->cpu.pc<=0x457du &&
                    lusdt_frame(&h->bus,false)) {
                    if (!theron_v1_native_game_command_helper_step(
                            &h->bus,&h->cpu,false,&cycles) || !cycles)
                        return boundary(b,0);
                } else if (h->cpu.pc==0xd1c2u) {
                    static const uint8_t op[]={0x73,0x8c,0x20,0xba,0x20,0x02,0x00};
                    if (b->tia.active || h->cpu.sp!=0xe3u ||
                        !lusdt_frame(&h->bus,false) || !lub_word(&h->bus,0x21e4,0x457du) ||
                        !lub_word(&h->bus,0x21e6,0xd15cu) ||
                        !lusdt_code(&h->bus,0xd1c2,op,sizeof op)) return boundary(b,0);
                    unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                    b->tia=(TheronV1NativeLoadedTia){.src=0x208c,.dst=0x20ba,
                        .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=h->cpu,.active=true};
                    memcpy(b->tia.mpr,h->bus.mpr,sizeof b->tia.mpr);
                    return step_loaded_tia(b,budget);
                } else if (h->cpu.pc==0xd1c9u || h->cpu.pc==0xd1ccu ||
                    h->cpu.pc==0xd1e5u || (h->cpu.sp==0xe1u &&
                    lub_word(&h->bus,0x21e2,0xd1cbu) &&
                    (h->cpu.pc==0x43c2u || h->cpu.pc==0x43c5u || h->cpu.pc==0x43c7u))) {
                    if (!lusd1c9_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
                } else if (h->cpu.pc>=0xd0eau && h->cpu.pc<=0xd13eu) {
                    if (!startup_us_d0ea_step(&h->bus,&h->cpu,&cycles,false)) return boundary(b,0);
                    if (h->cpu.pc==0x5a76u)
                        b->startup_low_us_draw_active=false;
                } else if (h->cpu.pc==0xd1e8u) {
                    if (h->cpu.sp!=0xe1u || !lusdt_frame(&h->bus,false) ||
                        !lub_word(&h->bus,0x21e2,0xd1cdu) ||
                        !lub_word(&h->bus,0x21e4,0x457du) ||
                        !lub_word(&h->bus,0x21e6,0xd15cu) ||
                        !lusdt_code(&h->bus,0xd1e8,(const uint8_t[]){0x20,0x60,0x5e},3) ||
                        !lusdt_jsr(&h->bus,&h->cpu,0x5e60)) return boundary(b,0);
                    cycles=7;
                    b->startup_low_us_draw_active=false;
                } else if (h->cpu.pc>=0xd1aau && h->cpu.pc<0xd1c2u) {
                    if (!lusd1aa_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
                } else if (h->cpu.pc>=0xd1a2u && h->cpu.pc<=0xd1a6u) {
                    if (!lusd1a2_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
                } else if (h->cpu.pc>=0xd143u && h->cpu.pc<=0xd15bu) {
                    if (!lusd143_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
                } else if (!lusdt_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0); /* next callee has a separate owner */
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* $BACD has a different US descriptor and frame from the JP
         * horizontal writer. Only claim the exact low-US caller. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (b->startup_low_us_wait_bacd_active ||
             (h->cpu.pc==0xbacdu && h->cpu.sp==0xe7u &&
              lub_wait_bacd_frame(&h->bus,&h->cpu) &&
              lub_word(&h->bus,0x21e8,0x4aab)))) {
            unsigned cycles=0, ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            uint8_t prior=h->cpu.p;
            if (h->cpu.pc==0xbacdu) {
                if (!lub_wait_bacd_tii(&b->tia,&h->bus,&h->cpu,ratio))
                    return boundary(b,0);
                b->startup_low_us_wait_bacd_active=true;
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xbad4u || h->cpu.pc==0xbad6u) {
                if (!lub_wait_bacd_step(&h->bus,&h->cpu,&cycles))
                    return boundary(b,0);
            } else if (lub_wait_bitmap_helper_owns(h->cpu.pc)) {
                if (!lub_wait_bacd_helper(&h->bus,&h->cpu,&cycles))
                    return boundary(b,0);
                /* JMP ($2003) transfers ownership to the selected body. */
                if (!lub_wait_bitmap_helper_owns(h->cpu.pc))
                    b->startup_low_us_wait_bacd_active=false;
            } else return boundary(b,0);
            if (!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* $DBB6's bank-$6C target uses the inline helper before
         * its next far call. Retain the outer display frame. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_restore && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            lub_us_d1f2_frame(&h->bus) &&
            (h->cpu.pc==0xd1f2u || (h->cpu.pc>=0x4540u && h->cpu.pc<=0x457du))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool ok=h->cpu.pc==0xd1f2u ?
                lub_us_d1f2_call(&h->bus,&h->cpu,&cycles) :
                theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,false,&cycles);
            if(!ok || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !startup_low_us_draw_phase_owns(b->startup_sprite_clip_phase,&h->bus) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xc6bbu || h->cpu.pc==0xc6beu ||
             h->cpu.pc==0xc650u || h->cpu.pc==0xc6c1u || h->cpu.pc==0xc6c8u) &&
            gr_word(&h->bus,0x21edu,0xdbbfu) &&
            (h->cpu.pc!=0xc650u || h->cpu.sp==0xeau)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_us_c6bb_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !startup_low_us_draw_phase_owns(b->startup_sprite_clip_phase,&h->bus) &&
            !b->startup_low_us_wait_tile_active && !b->startup_low_us_wait_planes_active &&
            !b->startup_low_us_wait_address_active && !b->startup_low_us_wait_vdc_active &&
            !b->startup_low_us_wait_cursor_active &&
            !b->startup_low_us_wait_row_active && !b->startup_low_us_wait_row_resume_active &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xc650u || h->cpu.pc==0xc661u ||
             h->cpu.pc==0xc664u || h->cpu.pc==0xc666u ||
             h->cpu.pc==0xc668u || h->cpu.pc==0xc67au ||
             h->cpu.pc==0xc67cu || h->cpu.pc==0xc67du)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!lub_wait_clip_sub_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0xc66bu)
                b->startup_low_us_resume=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_low_us_resume &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            theron_v1_startup_5be4_pose_child_owns(&h->bus,&h->cpu,false)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_5be4_pose_child_step(&h->bus,&h->cpu,&cycles,false) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x6au &&
            h->cpu.pc>=0x5bc8u && h->cpu.pc<=0x5c74u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_5be4_step(&h->bus,&h->cpu,&cycles,false) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->bus.mpr[6]==0x6au && h->cpu.pc>=0x5b62u && h->cpu.pc<=0x5b98u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_5b60_step(&h->bus,&h->cpu,&cycles,false) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_low_us_resume &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->cpu.pc==0xcabfu && h->cpu.sp==0xeau) {
            b->startup_low_us_resume=false;
            b->startup_saved_mpr6=h->bus.mpr[6];
            b->startup_phase=START_FAR;
            TheronV1BootBridgeResult q;
            if (!step_startup_scene(b,&q)) return boundary(b,0);
            return q;
        }
        if (b->phase==BOOT_LOADED && b->startup_low_us_resume &&
            !b->startup_far_source.jp && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xc680u && h->cpu.pc<=0xc6b8u && h->cpu.sp==0xecu) ||
             (h->cpu.pc==0xcabfu && h->cpu.sp==0xeau) ||
             (h->cpu.pc>=0x5111u && h->cpu.pc<=0x5117u && h->cpu.sp==0xeau))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!lub_wait_clip_sub_return(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            lub_wait_clip_exit_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!lub_wait_clip_exit_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0xdbd0u || h->cpu.pc==0xdbd3u || h->cpu.pc==0x457eu)
                b->startup_low_us_resume=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xdb98u && h->cpu.pc<=0xdbc4u &&
            lub_wait_clip_post_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!lub_wait_clip_post_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0xdbb6u && h->cpu.sp==0xeeu &&
                lub_word(&h->bus,0x21edu,0xdbb5u)) {
                b->startup_low_us_resume=false;
                b->startup_low_us_restore=true;
                b->startup_phase=START_FAR;
            } else if (h->cpu.pc==0xdbb6u)
                b->startup_low_us_resume=false;
            /* Keep the resume owner for the C650/C661 subcall. */
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x6bu &&
            gr_low_us_d22f_outer(&h->bus) &&
            (h->cpu.pc==0x46d8u || (h->cpu.pc>=0x46dau && h->cpu.pc<=0x4706u) ||
             (h->cpu.pc>=0x44edu && h->cpu.pc<=0x44f6u))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p,sp=h->cpu.sp;
            bool scan=h->cpu.pc>=0x46dau && h->cpu.pc<=0x46ffu;
            bool mapper=h->cpu.pc>=0x44edu && h->cpu.pc<=0x44f6u;
            bool entry=h->cpu.pc>=0x46ffu && h->cpu.pc<=0x4706u;
            bool direct3=gr_word(&h->bus,0x21e4u,0xd232u) &&
                ((scan && sp==0xe3u) || (mapper && sp>=0xdfu && sp<=0xe1u));
            bool direct2=gr_word(&h->bus,0x21e3u,0xd244u) &&
                ((scan && sp==0xe2u) || (mapper && sp>=0xdeu && sp<=0xe0u));
            bool wrap2=gr_word(&h->bus,0x21e3u,0xd250u) &&
                ((scan && sp==0xdfu) || (mapper && sp>=0xdbu && sp<=0xddu) ||
                 (entry && sp>=0xe1u && sp<=0xe2u));
            bool wrap5=!gr_word(&h->bus,0x21e1u,0xd25cu) &&
                gr_word(&h->bus,0x21e6u,0x4627u) &&
                ((scan && sp==0xe2u) || (mapper && sp>=0xdeu && sp<=0xe0u) ||
                 (entry && sp>=0xe4u && sp<=0xe5u));
            bool ok=h->cpu.pc==0x46d8u ? gr_low_us_d22f_step(&h->bus,&h->cpu,&cycles) :
                direct3 || direct2 ? theron_v1_startup_46ff_direct_step(
                    &h->bus,&h->cpu,&cycles,direct3?0xe3u:0xe2u) :
                wrap2 || wrap5 ? theron_v1_startup_46ff_wrapped_step(
                    &h->bus,&h->cpu,&cycles,wrap2?0xe2u:0xe5u) :
                theron_v1_startup_46f9_step(&h->bus,&h->cpu,&cycles,false);
            if (!ok || !cycles) return boundary(b,0);
            if (h->cpu.pc==0x4628u) {
                b->startup_low_us_resume=false; b->startup_low_us_restore=true;
                b->startup_saved_mpr6=0x6au; b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x6bu &&
            h->cpu.pc>=0xd22fu && h->cpu.pc<=0xd276u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_us_d22f_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x4628u) {
                b->startup_low_us_resume=false; b->startup_low_us_restore=true;
                b->startup_saved_mpr6=0x6au; b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x6du &&
            h->cpu.pc>=0xd749u && h->cpu.pc<=0xd767u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_us_d765_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x4628u) {
                b->startup_low_us_resume=false; b->startup_low_us_restore=true;
                b->startup_saved_mpr6=0x6au; b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase!=START_WAIT &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xcac9u || h->cpu.pc==0xcaccu || h->cpu.pc==0xcacfu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_us_cac9_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x452cu) {
                b->startup_wait_resume=START_IDLE; b->startup_phase=START_WAIT;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The sprite helper invokes the bitmap with a nested $4BFD
         * return and a saved X above its own caller. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_low_us_4ba7_bitmap_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            bool caller=theron_v1_startup_low_us_4ba7_bitmap_pointer_at(&h->bus,0x21e1u);
            bool body=theron_v1_startup_low_us_4ba7_bitmap_pointer_at(&h->bus,0x2001u);
            bool wrapper=caller && (pc==0x48aeu || pc==0x48b0u ||
                pc==0x48b3u || (pc>=0x4501u && pc<=0x450au));
            uint8_t target_lo=0,target_hi=0;
            bool target=lub_r(&h->bus,0x2003u,&target_lo) &&
                lub_r(&h->bus,0x2004u,&target_hi) &&
                theron_v1_startup_low_us_4ba7_bitmap_target(
                    (uint16_t)(target_lo|((unsigned)target_hi<<8)));
            bool owned=wrapper || ((pc==0xb9a3u || pc==0xb9aau) && caller) ||
                (lub_wait_bitmap_helper_owns(pc) && (caller || body)) ||
                (body && pc>=0xb92cu && pc<=0xba11u) ||
                (pc>=0x59a5u && pc<=0x59b8u &&
                    (body || target ||
                     theron_v1_startup_low_us_4ba7_bitmap_zero_pointer(&h->bus,pc)));
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if (owned) {
                unsigned cycles=0; uint8_t prior=h->cpu.p; bool ok=false;
                if (pc==0xb9a3u || pc==0xb9d5u || pc==0xb97bu ||
                    pc==0xb98fu || pc==0xba08u) {
                    ok=pc==0xb9a3u?theron_v1_startup_low_us_4ba7_bitmap_begin(&b->tia,&h->bus,&h->cpu,ratio):
                       pc==0xb9d5u?theron_v1_startup_low_us_4ba7_bitmap_resume_tii(&b->tia,&h->bus,&h->cpu,ratio):
                       pc==0xba08u?theron_v1_startup_low_us_4ba7_bitmap_zero_tii(&b->tia,&h->bus,&h->cpu,ratio):
                                    theron_v1_startup_low_us_4ba7_bitmap_scan_tii(&b->tia,&h->bus,&h->cpu,ratio);
                    if (!ok) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (wrapper)
                    ok=theron_v1_startup_low_us_4ba7_bitmap_wrapper_step(&h->bus,&h->cpu,&cycles);
                else if (pc==0xb9dcu)
                    ok=theron_v1_startup_low_us_4ba7_bitmap_pixel_call(&h->bus,&h->cpu,&cycles);
                else if (pc==0xb9aau)
                    ok=theron_v1_startup_low_us_4ba7_bitmap_call(&h->bus,&h->cpu,&cycles);
                else if (lub_wait_bitmap_helper_owns(pc))
                    ok=theron_v1_startup_low_us_4ba7_bitmap_helper(&h->bus,&h->cpu,&cycles);
                else if ((pc>=0x59a5u && pc<=0x59b8u) || pc==0xba0fu || pc==0xba11u)
                    ok=theron_v1_startup_low_us_4ba7_bitmap_zero_step(&h->bus,&h->cpu,&cycles);
                else if (pc>=0xb9deu && pc<=0xba06u)
                    ok=theron_v1_startup_low_us_4ba7_bitmap_tail_step(&h->bus,&h->cpu,&cycles);
                else if ((pc>=0xb946u && pc<=0xb961u) || pc==0xb9c9u)
                    ok=theron_v1_startup_low_us_4ba7_bitmap_rectangle_step(&h->bus,&h->cpu,&cycles);
                else if (pc<=0xb9a2u)
                    ok=theron_v1_startup_low_us_4ba7_bitmap_scan_step(&h->bus,&h->cpu,&cycles);
                else
                    ok=theron_v1_startup_low_us_4ba7_bitmap_body_step(&h->bus,&h->cpu,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (body && theron_v1_startup_low_us_4ba7_bitmap_scan_frame(&h->bus) &&
                pc>=0xba24u && pc<=0xbaccu) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if (pc==0xba3fu || pc==0xba48u) {
                    if (!theron_v1_selected_pixel_transfer_begin(&b->tia,&b->startup_pixel_source,
                        &h->bus,&h->cpu,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (pc==0xba76u || pc==0xba7fu) {
                    if (!theron_v1_selected_bitmap_transfer_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                bool ok=pc<0xba50u || pc>=0xba88u ?
                    theron_v1_selected_pixel_step(&b->startup_pixel_source,&h->bus,&h->cpu,&cycles) :
                    theron_v1_selected_bitmap_mask_step(&b->startup_bitmap_source,&h->bus,&h->cpu,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_low_us_4ba7_bitmap_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            bool inline_pc=pc==0x4c03u || pc==0x4c0bu || pc==0x4c0eu ||
              pc==0x4c0fu || pc==0x4c11u || pc==0x4c14u || pc==0x4c17u ||
              pc==0x4c19u || pc==0x4c1cu || pc==0x4c24u || pc==0x4c26u ||
              pc==0x4c27u || pc==0x4c2au || pc==0x4c2du || pc==0x4c30u ||
              pc==0x4c38u;
            if (inline_pc && h->cpu.sp==0xe2u) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_low_us_4ba7_inline_step(&h->bus,&h->cpu,&cycles) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_low_us_4b75_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            bool loop=pc==0x4b75u || pc==0x4b78u || pc==0x4b7au ||
              pc==0x4b7du || pc==0x4b7fu || pc==0x4b81u || pc==0x4b83u ||
              pc==0x4b85u || pc==0x4b88u || pc==0x43c2u || pc==0x43c5u || pc==0x43c7u;
            if (loop) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_low_us_4b75_step(&h->bus,&h->cpu,&cycles) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_low_us_4b88_bitmap_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            bool caller=lub_word(&h->bus,0x21e4u,0x4b8au);
            bool body=lub_word(&h->bus,0x2001u,0x4b8au);
            bool wrapper=caller && (pc==0x48aeu || pc==0x48b0u ||
                pc==0x48b3u || (pc>=0x4501u && pc<=0x450au));
            bool owned=wrapper || ((pc==0xb9a3u || pc==0xb9aau) && caller) ||
                (lub_wait_bitmap_helper_owns(pc) && (caller || body)) ||
                (body && pc>=0xb92cu && pc<=0xba11u) ||
                (pc>=0x59a5u && pc<=0x59b8u &&
                    (body || lub_word(&h->bus,0x2003u,0x4b90u) ||
                             lub_word(&h->bus,0x2003u,0x4b8bu))) ||
                (pc==0x4b90u && h->cpu.sp==0xe5u);
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if (owned) {
                unsigned cycles=0; uint8_t prior=h->cpu.p; bool ok=false;
                if (pc==0xb9a3u || pc==0xb9d5u || pc==0xb97bu ||
                    pc==0xb98fu || pc==0xba08u) {
                    ok=pc==0xb9a3u?theron_v1_startup_low_us_4b88_bitmap_begin(&b->tia,&h->bus,&h->cpu,ratio):
                       pc==0xb9d5u?theron_v1_startup_low_us_4b88_bitmap_resume_tii(&b->tia,&h->bus,&h->cpu,ratio):
                       pc==0xba08u?theron_v1_startup_low_us_4b88_bitmap_zero_tii(&b->tia,&h->bus,&h->cpu,ratio):
                                    theron_v1_startup_low_us_4b88_bitmap_scan_tii(&b->tia,&h->bus,&h->cpu,ratio);
                    if (!ok) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (wrapper)
                    ok=theron_v1_startup_low_us_4b88_bitmap_wrapper_step(&h->bus,&h->cpu,&cycles);
                else if (pc==0x4b90u)
                    ok=theron_v1_startup_low_us_4b88_bitmap_return(&h->bus,&h->cpu,&cycles);
                else if (pc==0xb9dcu)
                    ok=theron_v1_startup_low_us_4b88_bitmap_pixel_call(&h->bus,&h->cpu,&cycles);
                else if (pc==0xb9aau)
                    ok=theron_v1_startup_low_us_4b88_bitmap_call(&h->bus,&h->cpu,&cycles);
                else if (lub_wait_bitmap_helper_owns(pc))
                    ok=theron_v1_startup_low_us_4b88_bitmap_helper(&h->bus,&h->cpu,&cycles);
                else if ((pc>=0x59a5u && pc<=0x59b8u) || pc==0xba0fu || pc==0xba11u)
                    ok=theron_v1_startup_low_us_4b88_bitmap_zero_step(&h->bus,&h->cpu,&cycles);
                else if (pc>=0xb9deu && pc<=0xba06u)
                    ok=theron_v1_startup_low_us_4b88_bitmap_tail_step(&h->bus,&h->cpu,&cycles);
                else if ((pc>=0xb946u && pc<=0xb961u) || pc==0xb9c9u)
                    ok=theron_v1_startup_low_us_4b88_bitmap_rectangle_step(&h->bus,&h->cpu,&cycles);
                else if (pc<=0xb9a2u)
                    ok=theron_v1_startup_low_us_4b88_bitmap_scan_step(&h->bus,&h->cpu,&cycles);
                else
                    ok=theron_v1_startup_low_us_4b88_bitmap_body_step(&h->bus,&h->cpu,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (body && theron_v1_startup_low_us_4b88_bitmap_scan_frame(&h->bus) &&
                pc>=0xba24u && pc<=0xbaccu) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if (pc==0xba3fu || pc==0xba48u) {
                    if (!theron_v1_selected_pixel_transfer_begin(&b->tia,&b->startup_pixel_source,
                        &h->bus,&h->cpu,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (pc==0xba76u || pc==0xba7fu) {
                    if (!theron_v1_selected_bitmap_transfer_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                bool ok=pc<0xba50u || pc>=0xba88u ?
                    theron_v1_selected_pixel_step(&b->startup_pixel_source,&h->bus,&h->cpu,&cycles) :
                    theron_v1_selected_bitmap_mask_step(&b->startup_bitmap_source,&h->bus,&h->cpu,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_low_us_4b8b_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            bool inline_pc=pc==0x4b8bu || pc==0x4b8du || pc==0x4b8fu ||
                pc==0x4b92u || pc==0x4b93u || pc==0x4b96u || pc==0x4b98u;
            bool mapper=pc>=0x4501u && pc<=0x450au &&
                lub_word(&h->bus,0x21e3u,0x4b95u);
            if (inline_pc || mapper) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_low_us_4b8b_step(&h->bus,&h->cpu,&cycles) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* Resident sprite helper with a source-qualified inline descriptor. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0x4ba7u && h->cpu.pc<=0x4bfbu) ||
             h->cpu.pc==0x4c40u || h->cpu.pc==0x4c41u) &&
            theron_v1_startup_low_us_4ba7_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_us_4ba7_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The alternate bitmap returns to the sprite loop without a JSR.
         * Its saved X and outer return distinguish it from other $4Bxx code. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            uint16_t pc=h->cpu.pc;
            bool loop=pc==0x4b5fu || pc==0x4b61u || pc==0x4b62u ||
                pc==0x4b64u || pc==0x4b65u || pc==0x4b68u ||
                pc==0x4b6au || pc==0x4b6du || pc==0x4b6fu ||
                pc==0x4b71u || pc==0x4b73u;
            bool before=pc==0x4b5fu || pc==0x4b61u ||
                        pc==0x4b62u || pc==0x4b64u;
            if (loop && h->cpu.sp==(before?0xe4u:0xe5u) &&
                lub_eq(&h->bus,0x21e5u,0xffu) &&
                theron_v1_startup_low_us_4b45_bank_frame(&h->bus)) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_low_us_4b64_step(&h->bus,&h->cpu,&cycles) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_low_us_4b45_bank_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            bool loop=pc==0x4b45u || pc==0x4b46u || pc==0x4b47u ||
                pc==0x4b4au || pc==0x4b4cu || pc==0x4b4eu;
            bool tail=pc==0x4b51u || pc==0x4b5cu;
            bool bank=((pc>=0x4501u && pc<=0x4514u) ||
                pc==0x48aeu || pc==0x48b0u || pc==0x48b3u) &&
                (lub_word(&h->bus,0x21e3u,0x4b50u) ||
                 lub_word(&h->bus,0x21e3u,0x4b5eu));
            if (loop || tail || bank) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                bool ok=loop?theron_v1_startup_low_us_4b45_step(&h->bus,&h->cpu,&cycles):
                    tail?theron_v1_startup_low_us_4b45_tail_step(&h->bus,&h->cpu,&cycles):
                    theron_v1_startup_low_us_4b45_bank_step(&h->bus,&h->cpu,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            !b->startup_far_source.jp && b->startup_low_us_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_low_us_4b45_bitmap_frame(&h->bus)) {
            uint16_t pc=h->cpu.pc;
            bool caller=lub_word(&h->bus,0x21e3u,0x4b5eu);
            bool body=lub_word(&h->bus,0x2001u,0x4b5eu);
            bool owned=(((pc==0xb9a3u || pc==0xb9aau) && caller) ||
                (lub_wait_bitmap_helper_owns(pc) && (caller || body)) ||
                (body && ((pc>=0xb92cu && pc<=0xb9dcu) ||
                          (pc>=0xb9deu && pc<=0xba11u))) ||
                (pc>=0x59a5u && pc<=0x59b8u &&
                    (body || lub_word(&h->bus,0x2003u,0x4b64u) ||
                             lub_word(&h->bus,0x2003u,0x4b5fu))));
            if (owned) {
                unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                unsigned cycles=0; uint8_t prior=h->cpu.p; bool ok=false;
                if (pc==0xb9a3u || pc==0xb9d5u || pc==0xb97bu ||
                    pc==0xb98fu || pc==0xba08u) {
                    ok=pc==0xb9a3u?theron_v1_startup_low_us_4b45_bitmap_begin(&b->tia,&h->bus,&h->cpu,ratio):
                       pc==0xb9d5u?theron_v1_startup_low_us_4b45_bitmap_resume_tii(&b->tia,&h->bus,&h->cpu,ratio):
                       pc==0xba08u?theron_v1_startup_low_us_4b45_bitmap_zero_tii(&b->tia,&h->bus,&h->cpu,ratio):
                                    theron_v1_startup_low_us_4b45_bitmap_scan_tii(&b->tia,&h->bus,&h->cpu,ratio);
                    if (!ok) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (pc==0xb9dcu)
                    ok=theron_v1_startup_low_us_4b45_bitmap_pixel_call(&h->bus,&h->cpu,&cycles);
                else if (pc==0xb9aau)
                    ok=theron_v1_startup_low_us_4b45_bitmap_call(&h->bus,&h->cpu,&cycles);
                else if (lub_wait_bitmap_helper_owns(pc))
                    ok=theron_v1_startup_low_us_4b45_bitmap_helper(&h->bus,&h->cpu,&cycles);
                else if ((pc>=0x59a5u && pc<=0x59b8u) || pc==0xba0fu || pc==0xba11u)
                    ok=theron_v1_startup_low_us_4b45_bitmap_zero_step(&h->bus,&h->cpu,&cycles);
                else if (pc>=0xb9deu && pc<=0xba06u)
                    ok=theron_v1_startup_low_us_4b45_bitmap_tail_step(&h->bus,&h->cpu,&cycles);
                else if ((pc>=0xb946u && pc<=0xb961u) || pc==0xb9c9u)
                    ok=theron_v1_startup_low_us_4b45_bitmap_rectangle_step(&h->bus,&h->cpu,&cycles);
                else if (pc<=0xb9a2u)
                    ok=theron_v1_startup_low_us_4b45_bitmap_scan_step(&h->bus,&h->cpu,&cycles);
                else
                    ok=theron_v1_startup_low_us_4b45_bitmap_body_step(&h->bus,&h->cpu,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (body && theron_v1_startup_low_us_4b45_bitmap_scan_frame(&h->bus) &&
                pc>=0xba24u && pc<=0xbaccu) {
                unsigned cycles=0; uint8_t prior=h->cpu.p;
                unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                if (pc==0xba3fu || pc==0xba48u) {
                    if (!theron_v1_selected_pixel_transfer_begin(&b->tia,&b->startup_pixel_source,
                        &h->bus,&h->cpu,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (pc==0xba76u || pc==0xba7fu) {
                    if (!theron_v1_selected_bitmap_transfer_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                bool ok=pc<0xba50u || pc>=0xba88u ?
                    theron_v1_selected_pixel_step(&b->startup_pixel_source,&h->bus,&h->cpu,&cycles) :
                    theron_v1_selected_bitmap_mask_step(&b->startup_bitmap_source,&h->bus,&h->cpu,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior; b->remaining=(uint64_t)cycles*ratio;
                return THERON_BOOT_BRIDGE_STEP;
            }
        }

        if (b->phase==BOOT_LOADED && b->startup_phase==START_IDLE &&
            b->startup_low_us_resume && !b->startup_scene_active && !b->borrowed_game_irq &&
            !startup_low_us_draw_phase_owns(b->startup_sprite_clip_phase,&h->bus) &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (h->cpu.pc==0xcac4u && h->cpu.sp==0xeau &&
                h->bus.mpr[6]==0x6au) {
                b->startup_low_us_resume=false;
                b->startup_saved_mpr6=0x6au; b->startup_phase=START_FAR;
                TheronV1BootBridgeResult q;
                if (!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            if (b->startup_low_us_restore && h->cpu.sp==0xe7u &&
                h->cpu.pc>=0xcc89u && h->cpu.pc<=0xcca9u &&
                theron_v1_native_game_command_us_cc85_frame(&h->bus,h->cpu.sp,2u)) {
                if (!theron_v1_startup_slot_step(&h->bus,&h->cpu,&cycles,false) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_restore && h->cpu.pc==0xcc85u &&
                h->cpu.sp==0xe9u && h->bus.mpr[6]==0x6bu) {
                if (!lub_word(&h->bus,0x21eau,0x4627u) ||
                    !lub_word(&h->bus,0x21edu,0xdbd7u) ||
                    !lub_word(&h->bus,0x21efu,0x457du)) return boundary(b,0);
                uint8_t saved;
                const uint8_t code[]={0x20,0x40,0x45,0x04,0x86,0xbb};
                if (!theron_v1_scene_cold_bus_read(&h->bus,0x21ecu,&saved) ||
                    saved!=0x6au) return boundary(b,0);
                for(unsigned i=0;i<sizeof code;i++) {
                    uint8_t v;
                    if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0xcc85u+i),&v) ||
                        v!=code[i]) return boundary(b,0);
                }
                if (!theron_v1_scene_cold_bus_write(&h->bus,0x21e9u,0xccu) ||
                    !theron_v1_scene_cold_bus_write(&h->bus,0x21e8u,0x87u))
                    return boundary(b,0);
                h->cpu.sp-=2u; h->cpu.pc=0x4540u; cycles=7;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (!b->startup_far_source.jp && h->cpu.pc==0x4628u &&
                h->cpu.sp==0xfau && h->bus.mpr[6]==0x6au) {
                static const uint8_t frame[]={0x69,0x07,0x42,0x3f,0x40};
                uint8_t value;
                for (unsigned i=0;i<sizeof frame;i++)
                    if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x21fbu+i),&value) ||
                        value!=frame[i]) return boundary(b,0);
                b->startup_saved_mpr6=0x69u;
                b->startup_phase=START_RESTORE;
                TheronV1BootBridgeResult q;
                if (!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            if (b->startup_low_us_restore && h->cpu.pc==0x4628u && h->cpu.sp==0xebu) {
                if (lub_word(&h->bus,0x21edu,0xdbd7u) &&
                    lub_word(&h->bus,0x21efu,0x457du)) b->startup_phase=START_RESTORE;
                TheronV1BootBridgeResult q;
                if (!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            if (b->startup_low_us_advanced &&
                h->cpu.pc>=0xa31bu && h->cpu.pc<=0xa340u) {
                if (!gr_low_us_list_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0xa110u || h->cpu.pc==0xa291u || h->cpu.pc==0x5e7bu) {
                    b->startup_low_us_advanced=false;
                    if (h->cpu.pc!=0x5e7bu) b->startup_low_us_resume=false;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            bool dispatch=h->cpu.pc>=0xda6eu && h->cpu.pc<=0xda8eu;
            if (h->cpu.pc==0xda9eu || h->cpu.pc==0xdaa5u) {
                if (!theron_v1_startup_da9e_tii(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xa30au) {
                if (!theron_v1_startup_low_us_copy_begin(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xa123u) {
                if (!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,false,0xe6u,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool us_post_map=h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59bau;
            bool us_next_inline=b->startup_low_us_next_inline &&
                (h->cpu.pc==0xdabau || h->cpu.pc==0x5e60u ||
                 (h->cpu.pc>=0x5983u && h->cpu.pc<=0x59a2u));
            if (b->startup_low_us_wait_nested_active &&
                ((h->cpu.pc>=0xc200u && h->cpu.pc<0xc247u) ||
                 (h->cpu.pc>=0x44edu && h->cpu.pc<=0x4500u))) {
                if (!lub_wait_clip_descriptor_frame(&h->bus,&h->cpu) ||
                    !theron_v1_startup_sprite_target_step(&h->bus,&h->cpu,&cycles,false) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_nested_active &&
                h->cpu.pc>=0xc247u && h->cpu.pc<=0xc2beu) {
                if (!lub_wait_clip_descriptor_frame(&h->bus,&h->cpu)) return boundary(b,0);
                TheronV1NativeClipDescriptorResult r=
                    theron_v1_native_scene_clip_descriptor_step(
                        &b->game.scene_clip_descriptor,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_DESCRIPTOR_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_CLIP_DESCRIPTOR_RETURN) {
                    if (h->cpu.pc!=0xc3a8u || h->cpu.sp!=0xe4u) return boundary(b,0);
                    /* Keep the nested owner through the bounds return. */
                    b->startup_low_us_wait_draw_active=false;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            /* The bounds continuation retains the wait caller's $C1E4
             * return. Qualify its outer frame while the finish helper
             * temporarily pushes its own return words. */
            if (b->startup_low_us_wait_row_skip_active) {
                if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u)) return boundary(b,0);
                TheronV1NativeBitmapSetupResult r=
                    theron_v1_native_scene_bitmap_setup_step(
                        &b->game.scene_bitmap_setup,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_BITMAP_SETUP_INVALID ||
                    r==THERON_NATIVE_BITMAP_SETUP_TILE || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0xc540u) {
                    b->startup_low_us_wait_row_skip_active=false;
                    b->startup_low_us_wait_row_resume_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_row_resume_active) {
                if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u)) return boundary(b,0);
                TheronV1NativeRowResumeResult r=theron_v1_native_scene_row_resume_step(
                    &b->game.scene_row_resume,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_ROW_RESUME_INVALID || !cycles) return boundary(b,0);
                if (r==THERON_NATIVE_ROW_RESUME_ROW) {
                    if (h->cpu.pc!=0xc518u) return boundary(b,0);
                    b->startup_low_us_wait_row_resume_active=false;
                    b->startup_low_us_wait_bitmap_active=true;
                } else if (r==THERON_NATIVE_ROW_RESUME_SKIP) {
                    if (h->cpu.pc!=0xc597u) return boundary(b,0);
                    b->startup_low_us_wait_row_resume_active=false;
                    b->startup_low_us_wait_row_skip_active=true;
                } else if (r==THERON_NATIVE_ROW_RESUME_RETURN) {
                    if (h->cpu.pc!=0xc1f4u || h->cpu.sp!=0xe5u) return boundary(b,0);
                    b->startup_low_us_wait_row_resume_active=false;
                    b->startup_low_us_wait_nested_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_row_active) {
                /* The row callback temporarily maps MPR6 to D.
                 * Validate the enclosing wait frame with its saved mapping;
                 * the row owner checks the live callback and trampoline. */
                TheronV1SceneColdMappedBus anchor=h->bus;
                if (anchor.mpr[6]==0x6du &&
                    ((h->cpu.pc>=0x45e3u && h->cpu.pc<0x4630u) ||
                     (h->cpu.pc>=0xd64du && h->cpu.pc<0xd6edu)))
                    anchor.mpr[6]=0x69u;
                if (!lub_wait_scene_frame(&anchor,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u)) return boundary(b,0);
                TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(
                    &b->game.scene_row_call,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_ROW_CALL_INVALID || !cycles) return boundary(b,0);
                if (r==THERON_NATIVE_ROW_CALL_TILE) {
                    if (h->cpu.pc!=0xc522u) return boundary(b,0);
                    b->startup_low_us_wait_row_active=false;
                    b->startup_low_us_wait_tile_active=true;
                } else if (r==THERON_NATIVE_ROW_CALL_RETURN) {
                    if (h->cpu.pc!=0xc52eu) return boundary(b,0);
                    b->startup_low_us_wait_row_active=false;
                    b->startup_low_us_wait_row_resume_active=true;
                } else if (r==THERON_NATIVE_ROW_CALL_FAR) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_cursor_active) {
                if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u))
                    return boundary(b,0);
                TheronV1NativeTileCursorResult r=
                    theron_v1_native_scene_tile_cursor_step(
                        &b->game.scene_tile_cursor,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_CURSOR_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_TILE_CURSOR_RETURN) {
                    if (h->cpu.pc!=0xc525u) return boundary(b,0);
                    b->startup_low_us_wait_cursor_active=false;
                    b->startup_low_us_wait_row_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_vdc_active) {
                /* The kernel calls the source-qualified MPR5 mapper.
                 * The mapped bank may change until its RTS. */
                if (h->cpu.pc>=0x4501u && h->cpu.pc<=0x450au) {
                    if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                        !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                        !lub_eq(&h->bus,0x21e6u,0x70u))
                        return boundary(b,0);
                    TheronV1NativeTilePlanesResult mr=
                        theron_v1_native_scene_tile_planes_step(
                            &b->game.scene_tile_planes,&h->bus,&h->cpu,&cycles);
                    if (mr==THERON_NATIVE_TILE_PLANES_INVALID || !cycles)
                        return boundary(b,0);
                    b->previous=prior;
                    b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                    return THERON_BOOT_BRIDGE_STEP;
                }

                if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u))
                    return boundary(b,0);
                TheronV1NativeVdcKernelResult r=
                    theron_v1_native_scene_vdc_kernel_step(
                        &b->game.scene_vdc_kernel,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_VDC_KERNEL_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_VDC_KERNEL_DONE) {
                    if (h->cpu.pc!=0xc71au) return boundary(b,0);
                    b->startup_low_us_wait_vdc_active=false;
                    b->startup_low_us_wait_cursor_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_address_active) {
                if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u))
                    return boundary(b,0);
                TheronV1NativeTileAddressResult r=
                    theron_v1_native_scene_tile_address_step(
                        &b->game.scene_tile_address,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_ADDRESS_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_TILE_ADDRESS_TRANSFER) {
                    if (h->cpu.pc!=0xc70du) return boundary(b,0);
                    b->startup_low_us_wait_address_active=false;
                    b->startup_low_us_wait_vdc_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_planes_active) {
                if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u))
                    return boundary(b,0);
                TheronV1NativeTilePlanesResult r=
                    theron_v1_native_scene_tile_planes_step(
                        &b->game.scene_tile_planes,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_PLANES_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_TILE_PLANES_READY) {
                    if (h->cpu.pc!=0xc6b2u) return boundary(b,0);
                    b->startup_low_us_wait_planes_active=false;
                    b->startup_low_us_wait_address_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_tile_active) {
                if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u))
                    return boundary(b,0);
                TheronV1NativeTileEntryResult r=
                    theron_v1_native_scene_tile_entry_step(
                        &b->game.scene_tile_entry,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_ENTRY_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_TILE_ENTRY_EMPTY ||
                    r==THERON_NATIVE_TILE_ENTRY_PLANES) {
                    if (h->cpu.pc!=(r==THERON_NATIVE_TILE_ENTRY_EMPTY ? 0xc612u : 0xc64du))
                        return boundary(b,0);
                    b->startup_low_us_wait_tile_active=false;
                    if (r==THERON_NATIVE_TILE_ENTRY_PLANES)
                        b->startup_low_us_wait_planes_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_bitmap_active) {
                if (!lub_wait_scene_frame(&h->bus,&h->cpu) ||
                    !lub_word(&h->bus,0x21e4u,0xc1f3u) ||
                    !lub_eq(&h->bus,0x21e6u,0x70u))
                    return boundary(b,0);
                TheronV1NativeBitmapSetupResult r=
                    theron_v1_native_scene_bitmap_setup_step(
                        &b->game.scene_bitmap_setup,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_BITMAP_SETUP_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_BITMAP_SETUP_TILE) {
                    if (h->cpu.pc!=0xc522u || h->cpu.sp!=0xe1u)
                        return boundary(b,0);
                    b->startup_low_us_wait_bitmap_active=false;
                    b->startup_low_us_wait_tile_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_finish_active) {
                TheronV1ColdCpu anchor=h->cpu;
                anchor.pc=0xc3f6u;
                anchor.sp=0xe4u;
                if (!b->startup_low_us_wait_nested_active ||
                    !lub_wait_clip_bounds_frame(&h->bus,&anchor))
                    return boundary(b,0);
                TheronV1NativeSceneClipFinishResult r=
                    theron_v1_native_scene_clip_finish_step(
                        &b->game.scene_clip_finish,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_FINISH_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_CLIP_FINISH_REJECT ||
                    r==THERON_NATIVE_CLIP_FINISH_DRAW) {
                    if (h->cpu.pc!=0xc1e5u || h->cpu.sp!=0xe6u)
                        return boundary(b,0);
                    b->startup_low_us_wait_finish_active=false;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_nested_active &&
                ((h->cpu.pc>=0xc3a8u && h->cpu.pc<=0xc3f6u) ||
                 (h->cpu.pc>=0xc2bfu && h->cpu.pc<=0xc2d1u))) {
                if (!lub_wait_clip_bounds_frame(&h->bus,&h->cpu)) return boundary(b,0);
                TheronV1NativeClipBoundsResult r=
                    theron_v1_native_scene_clip_bounds_step(
                        &b->game.scene_clip_bounds,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_BOUNDS_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_CLIP_BOUNDS_RETURN ||
                    r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE) {
                    if (r==THERON_NATIVE_CLIP_BOUNDS_RETURN ?
                        (h->cpu.pc!=0xc1e5u || h->cpu.sp!=0xe6u) :
                        (h->cpu.pc!=0xc3f8u || h->cpu.sp!=0xe4u))
                        return boundary(b,0);
                    if (r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE)
                        b->startup_low_us_wait_finish_active=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_nested_active &&
                (h->cpu.pc==0xc1e5u || h->cpu.pc==0xc1e7u ||
                 h->cpu.pc==0xc1eeu || h->cpu.pc==0xc1f0u ||
                 h->cpu.pc==0xc1f1u || h->cpu.pc==0xc1f4u ||
                 h->cpu.pc==0xc1f5u || h->cpu.pc==0xc1f7u ||
                 h->cpu.pc==0xc1fau || h->cpu.pc==0xc1fdu ||
                 (h->cpu.pc>=0x5919u && h->cpu.pc<=0x5927u) ||
                 (h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u) ||
                 h->cpu.pc==0x4917u || h->cpu.pc==0x4918u)) {
                if (h->cpu.pc==0xc1e7u) {
                    if (!lub_wait_clip_caller_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                uint16_t pc=h->cpu.pc;
                if (!lub_wait_clip_caller_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (pc==0xc1f1u && h->cpu.pc==0xc515u && h->cpu.sp==0xe3u)
                    b->startup_low_us_wait_bitmap_active=true;
                if (pc==0xc1f1u || pc==0x4918u || (pc==0x59b8u && h->cpu.pc!=0x4917u))
                    b->startup_low_us_wait_nested_active=false;
                if (pc==0x4918u && h->cpu.pc==0x4628u && h->cpu.sp==0xebu &&
                    h->bus.mpr[6]==0x69u && lub_eq(&h->bus,0x21ec,0x6a) &&
                    lub_word(&h->bus,0x21ed,0xdb97) &&
                    lub_word(&h->bus,0x21ef,0x457d)) {
                    b->startup_low_us_restore=true;
                    b->startup_saved_mpr6=0x6au;
                    b->startup_phase=START_RESTORE;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_nested_active && h->cpu.pc==0xc39eu) {
                if (!lub_wait_clip_tai(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (b->startup_low_us_wait_nested_active && h->cpu.pc==0xc3a5u) {
                if (!lub_wait_clip_call(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_nested_active &&
                (h->cpu.pc==0xc1dfu || h->cpu.pc==0xc1e2u ||
                 lub_wait_bitmap_helper_owns(h->cpu.pc))) {
                bool ok=h->cpu.pc==0xc1dfu || h->cpu.pc==0xc1e2u ?
                    lub_wait_nested_call(&h->bus,&h->cpu,&cycles) :
                    lub_wait_nested_helper(&h->bus,&h->cpu,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active &&
                (h->cpu.pc==0x490au || h->cpu.pc==0x490bu || h->cpu.pc==0x490cu ||
                 h->cpu.pc==0x490eu || h->cpu.pc==0x4917u || h->cpu.pc==0x4918u)) {
                if (!lub_wait_inline_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0xc1dfu) b->startup_low_us_wait_nested_active=true;
                if (h->cpu.pc==0x4628u) b->startup_low_us_wait_draw_active=false;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active && h->cpu.pc==0xba08u) {
                if (!lub_wait_zero_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (b->startup_low_us_wait_draw_active &&
                (h->cpu.pc==0xba0fu || h->cpu.pc==0xba11u ||
                 (h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u))) {
                if (!lub_wait_zero_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active &&
                ((h->cpu.pc>=0xb9cbu && h->cpu.pc<=0xb9d3u) ||
                 h->cpu.pc==0xb9d5u || h->cpu.pc==0xb9dcu)) {
                if(h->cpu.pc==0xb9d5u) {
                    if(!lub_wait_resume_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if(!(h->cpu.pc==0xb9dcu ? lub_wait_pixel_call(&h->bus,&h->cpu,&cycles) :
                     lub_wait_bitmap_body_step(&h->bus,&h->cpu,&cycles)) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            /* The $4B1C scene caller shares the selected pixel and mask
             * instructions with the wait bitmap, with a different stack frame. */
            if (((h->cpu.pc>=0xba24u && h->cpu.pc<=0xbaccu)) &&
                theron_v1_startup_low_us_scene_bitmap_scan_frame(&h->bus)) {
                if(h->cpu.pc==0xba3fu || h->cpu.pc==0xba48u) {
                    if(!theron_v1_selected_pixel_transfer_begin(&b->tia,&b->startup_pixel_source,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if(h->cpu.pc==0xba76u || h->cpu.pc==0xba7fu) {
                    if(!theron_v1_selected_bitmap_transfer_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if(!((h->cpu.pc<0xba50u || h->cpu.pc>=0xba88u) ?
                    theron_v1_selected_pixel_step(&b->startup_pixel_source,&h->bus,&h->cpu,&cycles) :
                    theron_v1_selected_bitmap_mask_step(&b->startup_bitmap_source,&h->bus,&h->cpu,&cycles)) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active &&
                ((h->cpu.pc>=0xba24u && h->cpu.pc<=0xba4fu) ||
                 (h->cpu.pc>=0xba50u && h->cpu.pc<=0xbaccu)) &&
                lub_wait_scan_frame(&h->bus,&h->cpu)) {
                if(h->cpu.pc==0xba3fu || h->cpu.pc==0xba48u) {
                    if(!theron_v1_selected_pixel_transfer_begin(&b->tia,&b->startup_pixel_source,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if(h->cpu.pc==0xba76u || h->cpu.pc==0xba7fu) {
                    if(!theron_v1_selected_bitmap_transfer_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if(!((h->cpu.pc<0xba50u || h->cpu.pc>=0xba88u) ?
                    theron_v1_selected_pixel_step(&b->startup_pixel_source,&h->bus,&h->cpu,&cycles) :
                    theron_v1_selected_bitmap_mask_step(&b->startup_bitmap_source,&h->bus,&h->cpu,&cycles)) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active &&
                ((h->cpu.pc>=0xb9deu && h->cpu.pc<=0xba07u) ||
                 ((h->cpu.pc>=0xb92cu && h->cpu.pc<=0xb945u) &&
                  theron_v1_selected_bitmap_tail_owns(&b->startup_bitmap_source,&h->bus,&h->cpu)))) {
                if (!theron_v1_selected_bitmap_tail_step(&b->startup_rect_source,
                    &b->startup_bitmap_source,&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active && h->cpu.pc>=0xb9adu && h->cpu.pc<=0xb9c6u) {
                if (!lub_wait_bitmap_body_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active &&
                ((h->cpu.pc>=0xb946u && h->cpu.pc<=0xb961u) || h->cpu.pc==0xb9c9u)) {
                if (!lub_wait_rectangle_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active &&
                (h->cpu.pc==0xb97bu || h->cpu.pc==0xb98fu)) {
                if (!lub_wait_scan_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (b->startup_low_us_wait_draw_active &&
                ((h->cpu.pc>=0xb962u && h->cpu.pc<=0xb9a2u) ||
                 (h->cpu.pc>=0xb92cu && h->cpu.pc<=0xb945u))) {
                if (!lub_wait_scan_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active && h->cpu.pc==0xb9a3u) {
                if (!lub_wait_bitmap_begin(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (b->startup_low_us_wait_draw_active &&
                lub_wait_bitmap_helper_owns(h->cpu.pc)) {
                if (!lub_wait_bitmap_helper(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active && h->cpu.pc==0xb9aau) {
                if (!lub_wait_bitmap_call(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active && lub_wait_draw_tail_owns(h->cpu.pc)) {
                if (!lub_wait_draw_tail(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_low_us_wait_draw_active && lub_wait_draw_owns(h->cpu.pc)) {
                if (!lub_wait_draw_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0x48b6u || h->cpu.pc==0x48b8u) {
                if (!lub_db93_target_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0x452cu) {
                    b->startup_wait_resume=START_IDLE;
                    b->startup_phase=START_WAIT;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xd6b3u && h->cpu.pc<=0xd6c4u &&
                h->cpu.sp==0xeau) {
                if (!lub_exit_draw_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xd6afu) {
                if (!lub_exit_draw_call(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (lub_predicate_owns(&h->bus,&h->cpu)) {
                if (!lub_predicate_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xdbd3u && h->cpu.sp==0xeeu &&
                lub_loop_frame(&h->bus) && lub_word(&h->bus,0x21ed,0xdbd2)) {
                b->startup_low_us_resume=false;
                b->startup_low_us_restore=true;
                b->startup_phase=START_FAR;
                TheronV1BootBridgeResult q;
                if (!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            if (h->cpu.pc==0xdb15u || h->cpu.pc==0xdb38u || h->cpu.pc==0xdb3fu || h->cpu.pc==0xdb93u) {
                b->startup_low_us_resume=false;
                b->startup_low_us_restore=true;
                b->startup_phase=START_FAR;
                TheronV1BootBridgeResult q;
                if (!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            if ((h->cpu.pc>=0xdb1au && h->cpu.pc<=0xdb36u) ||
                h->cpu.pc==0xdb3du || (h->cpu.pc>=0xdb44u && h->cpu.pc<=0xdb55u)) {
                if (!lub_loop_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xd974u ||
                (h->cpu.pc>=0xd978u && h->cpu.pc<=0xd987u)) {
                if (!lub_step(&h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xd9cfu) {
                b->startup_low_us_resume=false;
                b->startup_saved_mpr6=h->bus.mpr[6];
                b->startup_phase=START_FAR;
                TheronV1BootBridgeResult q;
                if (!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            if ((h->cpu.pc>=0xdafcu && h->cpu.pc<=0xdb13u) ||
                (h->cpu.pc>=0xdb68u && h->cpu.pc<=0xdb9cu) ||
                (h->cpu.pc>=0xdbc6u && h->cpu.pc<=0xdbe7u)) {
                if (!lub_dispatch_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xccbdu && h->cpu.sp==0xf6u && h->bus.mpr[6]==0x6au) {
                if (!theron_v1_native_game_command_reference_restore_step(
                        &h->bus,&h->cpu,false,&cycles) || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xce70u || (h->cpu.pc>=0x457eu && h->cpu.pc<=0x45a4u &&
                (h->cpu.sp==0xecu || h->cpu.sp==0xf0u || h->cpu.sp==0xf4u || h->cpu.sp==0xf8u ||
                 (h->cpu.sp==0xe9u && lub_word(&h->bus,0x21eau,0x4627u))))) {
                if (!theron_v1_native_game_command_reference_restore_step(
                        &h->bus,&h->cpu,false,&cycles) || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xd9d4u || h->cpu.pc==0xd9d6u) {
                if (!lub_after_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xd9ecu) {
                if (!lub_exit_step(&h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
                b->startup_low_us_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xd989u && h->cpu.pc<=0xd9ebu) {
                if (!lub_next_step(&h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0x4540u && h->cpu.pc<=0x457du) {
                if (!theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,false,&cycles) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0x5e84u) {
                if (!lus_render_finish_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool us_finish=(h->cpu.pc>=0x5e7bu && h->cpu.pc<=0x5e82u) ||
                           (h->cpu.pc>=0x5e8bu && h->cpu.pc<=0x5e92u);
            if (h->cpu.pc==0xa1b2u) {
                if (!gr_us_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xe6u,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xa1f9u || h->cpu.pc==0xa202u ||
                h->cpu.pc==0xa265u || h->cpu.pc==0xa26eu) {
                if (!gr_us_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xe6u,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool us_adjust=h->cpu.pc>=0xa1bau && h->cpu.pc<=0xa1d1u;
            bool us_caller=h->cpu.pc==0xa1b9u ||
                           (h->cpu.pc>=0xa17au && h->cpu.pc<=0xa1b1u) ||
                           (h->cpu.pc>=0xa277u && h->cpu.pc<=0xa290u && h->cpu.sp!=0xe0u);
            bool us_vdc=h->cpu.pc>=0xa1f7u && h->cpu.pc<=0xa276u;
            bool us_setup=h->cpu.pc>=0xa1d3u && h->cpu.pc<0xa1f7u;
            bool us_address=h->cpu.pc>=0xa132u && h->cpu.pc<=0xa153u;
            bool us_mapper=h->cpu.pc>=0x44f7u && h->cpu.pc<=0x4500u;
            bool us_rows=h->cpu.pc>=0xa156u && h->cpu.pc<=0xa171u;
            bool us_tile=h->cpu.pc>=0xa172u && h->cpu.pc<=0xa178u;
            bool nested=h->cpu.pc>=0xa110u && h->cpu.pc<=0xa122u;
            bool nested_tail=h->cpu.pc>=0xa12au && h->cpu.pc<=0xa131u;
            bool extra_tail=(h->cpu.pc>=0xa332u && h->cpu.pc<=0xa361u) ||
                            (h->cpu.pc>=0xa277u && h->cpu.pc<=0xa282u);
            bool extra_glyph=(h->cpu.pc>=0xa319u && h->cpu.pc<0xa332u) ||
                             (h->cpu.pc>=0xa338u && h->cpu.pc<=0xa341u) ||
                             (h->cpu.pc>=0xa2feu && h->cpu.pc<=0xa309u);
            if (extra_glyph) extra_tail=false;
            bool glyph_return=h->cpu.pc==0x5e78u;
            bool glyph_loop=(h->cpu.pc>=0xa2a4u && h->cpu.pc<=0xa2fdu) ||
                            (h->cpu.pc>=0xa283u && h->cpu.pc<=0xa290u);
            bool copy_tail=h->cpu.pc==0xa311u || h->cpu.pc==0xa313u ||
                           h->cpu.pc==0xa315u || h->cpu.pc==0xa317u;
            bool renderer=(h->cpu.pc>=0x5e63u && h->cpu.pc<=0x5e75u) ||
                (h->cpu.pc>=0x4501u && h->cpu.pc<=0x450au);
            bool glyph=h->cpu.pc==0xdab3u || h->cpu.pc==0x5e60u ||
                (h->cpu.pc>=0x5983u && h->cpu.pc<=0x59a2u);
            bool post=h->cpu.pc==0xdaacu || h->cpu.pc==0xdaaeu || h->cpu.pc==0xdab0u;
            bool resumed=h->cpu.pc==0xda91u || h->cpu.pc==0xda93u;
            bool draw=h->cpu.pc==0xda95u || h->cpu.pc==0xda98u ||
                h->cpu.pc==0xda9au || h->cpu.pc==0xda9cu ||
                h->cpu.pc==0x43c2u || h->cpu.pc==0x43c5u || h->cpu.pc==0x43c7u ||
                (h->cpu.pc>=0xdaf1u && h->cpu.pc<=0xdaf9u) ||
                h->cpu.pc==0xdac1u || h->cpu.pc==0xdac3u ||
                h->cpu.pc==0xdac5u || h->cpu.pc==0xdac7u;
            if (!(us_next_inline ? lus_glyph_inline_step(&h->bus,&h->cpu,&cycles,true) :
                  us_post_map ? lus_post_map_step(&h->bus,&h->cpu,&cycles) :
                  us_finish ? lus_render_finish_step(&h->bus,&h->cpu,&cycles) :
                  us_adjust ? gr_us_tile_adjust_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  us_caller ? gr_us_tile_caller_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  us_vdc ? gr_us_tile_vdc_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  us_setup ? gr_us_nested_tile_setup_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  us_address ? gr_us_nested_glyph_address_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  us_mapper ? gr_us_nested_mapper_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  us_rows ? gr_us_nested_rows_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  us_tile ? gr_us_nested_tile_entry_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  nested ? gr_nested_glyph_step(&h->bus,&h->cpu,&cycles,false,0xe6u) :
                  nested_tail ? gr_nested_glyph_tail_step(&h->bus,&h->cpu,&cycles,false,0xe6u) :
                  extra_tail ? gr_us_extra_tail_step(&h->bus,&h->cpu,&cycles,0xe6u) :
                  extra_glyph ? gr_extra_glyph_step(&h->bus,&h->cpu,&cycles,false,0xe6u) :
                  glyph_return ? theron_v1_startup_low_us_glyph_return_step(&h->bus,&h->cpu,&cycles) :
                  glyph_loop ? theron_v1_startup_low_us_glyph_loop_step(&h->bus,&h->cpu,&cycles) :
                  copy_tail ? theron_v1_startup_low_us_copy_step(&h->bus,&h->cpu,&cycles) :
                  renderer ? theron_v1_startup_low_us_renderer_step(&h->bus,&h->cpu,&cycles) :
                  glyph ? theron_v1_startup_low_us_glyph_step(&h->bus,&h->cpu,&cycles) :
                  post ? theron_v1_startup_daac_step(&h->bus,&h->cpu,&cycles) :
                  draw ? theron_v1_startup_da95_step(&h->bus,&h->cpu,&cycles) :
                  resumed ? theron_v1_startup_da91_step(&h->bus,&h->cpu,&cycles) :
                  dispatch ? theron_v1_startup_da6e_step(&h->bus,&h->cpu,&cycles) :
                             theron_v1_startup_da3a_step(&h->bus,&h->cpu,&cycles)))
                return boundary(b,0);
            if (h->cpu.pc==0xda42u) {
                b->startup_low_us_resume=false;
                b->startup_saved_mpr6=h->bus.mpr[6];
                b->startup_phase=START_FAR;
            } else if (h->cpu.pc==0x5d99u) {
                b->startup_low_us_resume=false; b->startup_low_jp_deep=true;
                b->startup_phase=START_FAR;
            } else if (extra_tail && h->cpu.pc==0xa31cu) {
                b->startup_low_us_advanced=true;
            } else if (b->startup_low_us_advanced &&
                       (h->cpu.pc==0xa110u || h->cpu.pc==0xa291u)) {
                b->startup_low_us_advanced=false;
                b->startup_low_us_resume=false;
            } else if (us_post_map && (h->cpu.pc<0x59a5u || h->cpu.pc>0x59bau)) {
                b->startup_low_us_advanced=false;
                b->startup_low_us_next_inline=true;
            } else if (us_next_inline && h->cpu.pc==0x5e63u) {
                b->startup_low_us_next_inline=false;
            } else if (h->cpu.pc==0xdaf1u) {
                b->startup_low_us_next_inline=false;
            } else if (h->cpu.pc==0xa291u ||
                       h->cpu.pc==0xdac9u ||
                       h->cpu.pc==0xdbe2u)
                b->startup_low_us_resume=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            gr_low_jp_quotient_return_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_quotient_return_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            gr_low_jp_product_return_owns(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xd9dcu) {
                if (!gr_low_jp_product_return_begin(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_product_return_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            gr_low_jp_product_setup_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_product_setup_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            gr_low_jp_slot_render_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_slot_render_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP mapper can be entered directly from a second
         * display call. Reacquire its continuation from the live JSR
         * frame rather than the earlier resume flag. */
        if (b->phase==BOOT_LOADED && b->startup_phase!=START_WAIT &&
            b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u &&
            h->cpu.sp>=0xe7u && h->cpu.sp<=0xe9u &&
            h->bus.mpr[4]==0x70u && (h->bus.mpr[5]==0x70u || h->bus.mpr[5]==0x71u) &&
            h->bus.mpr[6]==0x6au &&
            startup_jp_stack_word(&h->bus,0x21ea,0x5e44u) &&
            startup_jp_eq(&h->bus,0x21ec,0x70u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_low_jp_renderer_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            b->startup_low_jp_resume=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase!=START_WAIT &&
            b->startup_far_source.jp && b->startup_low_jp_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xcab6u || h->cpu.pc==0xcab9u || h->cpu.pc==0xcabcu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_cab6_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if(h->cpu.pc==0x4526u) {
                b->startup_wait_resume=START_IDLE; b->startup_phase=START_WAIT;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase!=START_WAIT &&
            b->startup_far_source.jp && b->startup_low_jp_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xc6a8u || h->cpu.pc==0xc6abu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_after_wait_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase!=START_WAIT &&
            b->startup_far_source.jp && b->startup_low_jp_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            ((h->cpu.pc==0xc63du && h->cpu.sp==0xeau) ||
             (h->cpu.pc==0xc12cu && h->cpu.sp==0xe8u))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_after_wait_call_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase!=START_WAIT &&
            b->startup_far_source.jp && b->startup_low_jp_resume &&
            h->bus.mpr[6]==0x6bu && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            gr_low_jp_d221_outer(&h->bus) &&
            ((h->cpu.pc>=0xd221u && h->cpu.pc<=0xd224u) ||
             (h->cpu.pc>=0xd225u && h->cpu.pc<=0xd24bu) ||
             (h->cpu.pc>=0xd24cu && h->cpu.pc<=0xd26au) ||
             (h->cpu.pc>=0x46d2u && h->cpu.pc<=0x4700u) ||
             (h->cpu.pc>=0x44e7u && h->cpu.pc<=0x44f0u))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool scan=h->cpu.pc>=0x46d4u && h->cpu.pc<=0x4700u;
            bool mapper=h->cpu.pc>=0x44e7u && h->cpu.pc<=0x44f0u;
            bool entry=h->cpu.pc>=0x46f9u && h->cpu.pc<=0x4700u;
            uint8_t sp=h->cpu.sp;
            bool direct3=gr_word(&h->bus,0x21e4u,0xd224u) &&
                ((scan && sp==0xe3u) || (mapper && sp>=0xdfu && sp<=0xe1u));
            bool direct2=gr_word(&h->bus,0x21e3u,0xd236u) &&
                ((scan && sp==0xe2u) || (mapper && sp>=0xdeu && sp<=0xe0u));
            bool wrap2=gr_word(&h->bus,0x21e3u,0xd242u) &&
                ((scan && sp==0xdfu) || (mapper && sp>=0xdbu && sp<=0xddu) ||
                 (entry && sp>=0xe1u && sp<=0xe2u));
            bool wrap5=!gr_word(&h->bus,0x21e1u,0xd25cu) &&
                gr_word(&h->bus,0x21e6u,0x4621u) &&
                ((scan && sp==0xe2u) || (mapper && sp>=0xdeu && sp<=0xe0u) ||
                 (entry && sp>=0xe4u && sp<=0xe5u));
            bool ok=direct3 || direct2?
                theron_v1_startup_46f9_direct_step(&h->bus,&h->cpu,&cycles,direct3?0xe3u:0xe2u):
                wrap2 || wrap5?
                theron_v1_startup_46f9_wrapped_step(&h->bus,&h->cpu,&cycles,wrap2?0xe2u:0xe5u):
                (scan || mapper || entry)?theron_v1_startup_46f9_step(&h->bus,&h->cpu,&cycles,true):
                gr_low_jp_d221_step(&h->bus,&h->cpu,&cycles);
            if (!ok || !cycles) return boundary(b,0);
            if (h->cpu.pc==0x4622u) {
                b->startup_low_jp_resume=false;
                b->startup_saved_mpr6=0x6au; b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_phase!=START_WAIT &&
            b->startup_far_source.jp && b->startup_low_jp_resume &&
            h->bus.mpr[6]==0x6du && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            ((h->cpu.pc>=0xd749u && h->cpu.pc<=0xd767u))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_d765_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x4622u) {
                b->startup_low_jp_resume=false;
                b->startup_saved_mpr6=0x6au; b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-bank bitmap's saved Y and $4B2C frame remain below
         * the horizontal writer and its stride helpers. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x69u &&
            startup_jp_stack_word(&h->bus,0x21e3u,0x4b2cu) &&
            startup_jp_stack_word(&h->bus,0x21e6u,0x4621u) &&
            (startup_jp_stack_word(&h->bus,0x21deu,0xba85u) ||
             startup_jp_stack_word(&h->bus,0x21deu,0xba93u)) &&
            startup_jp_stack_word(&h->bus,0x21dcu,0xbaceu) &&
            ((h->cpu.sp==0xdbu && h->cpu.pc>=0xbae5u && h->cpu.pc<0xbb5du) ||
             (h->cpu.sp==0xd9u && h->cpu.pc>=0xb8a9u && h->cpu.pc<=0xb8c2u &&
              (startup_jp_stack_word(&h->bus,0x21dau,0xbae1u) ||
               startup_jp_stack_word(&h->bus,0x21dau,0xb8f4u) ||
               startup_jp_stack_word(&h->bus,0x21dau,0xb908u))))) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            unsigned off=(uint16_t)(h->cpu.pc-0xbae5u), cycles=0;
            uint8_t prior=h->cpu.p;
            if (off==3u || off==12u || off==102u || off==111u) {
                if (!theron_v1_native_scene_horizontal_transfer_begin(source,&b->tia,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            TheronV1NativeSceneMainResult r=h->cpu.pc>=0xbae5u ?
                theron_v1_native_scene_horizontal_step(source,&h->bus,&h->cpu,&cycles) :
                theron_v1_native_scene_main_step(source,&h->bus,&h->cpu,&cycles);
            if (r!=THERON_NATIVE_MAIN_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second outline's horizontal writer retains a deeper far frame.
         * Resume its caller and clock its block transfers through the shared owner. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_bacf_owns(&h->bus,&h->cpu)) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            uint16_t pc=h->cpu.pc;
            unsigned cycles=0, ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            uint8_t prior=h->cpu.p;
            if (pc>=0xbae5u && pc<0xbb5du) {
                unsigned off=pc-0xbae5u;
                if (off==3u || off==12u || off==102u || off==111u) {
                    if (!theron_v1_native_scene_horizontal_transfer_begin(
                        source,&b->tia,&h->bus,&h->cpu,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (theron_v1_native_scene_horizontal_step(source,&h->bus,&h->cpu,
                        &cycles)!=THERON_NATIVE_MAIN_STEP) return boundary(b,0);
            } else if (pc>=0xb8b7u && pc<=0xb8c2u) {
                if (theron_v1_native_scene_main_step(source,&h->bus,&h->cpu,
                        &cycles)!=THERON_NATIVE_MAIN_STEP) return boundary(b,0);
            } else if (!theron_v1_startup_bacf_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            if (!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The horizontal caller retains the second record return above
         * the low-bank bitmap frame. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x69u &&
            startup_jp_stack_word(&h->bus,0x21deu,0xba93u) &&
            startup_jp_stack_word(&h->bus,0x21e3u,0x4b2cu) &&
            startup_jp_stack_word(&h->bus,0x21e6u,0x4621u) &&
            ((h->cpu.sp==0xddu && h->cpu.pc>=0xbabfu && h->cpu.pc<0xbae5u) ||
             (h->cpu.sp==0xdbu && h->cpu.pc>=0xb8dfu && h->cpu.pc<=0xb91fu &&
              startup_jp_stack_word(&h->bus,0x21dcu,0xbac7u)) ||
             (h->cpu.sp==0xdbu && h->cpu.pc>=0xb8b7u && h->cpu.pc<=0xb8c2u &&
              startup_jp_stack_word(&h->bus,0x21dcu,0xbae1u)) ||
             (h->cpu.sp==0xd9u && h->cpu.pc>=0xb8a9u && h->cpu.pc<=0xb8c2u &&
              startup_jp_stack_word(&h->bus,0x21dcu,0xbac7u) &&
              (startup_jp_stack_word(&h->bus,0x21dau,0xb8f4u) ||
               startup_jp_stack_word(&h->bus,0x21dau,0xb908u))))) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (h->cpu.pc==0xb8f8u || h->cpu.pc==0xb90cu) {
                if (!theron_v1_native_scene_surface_transfer_begin(source,&b->tia,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            TheronV1NativeSceneMainResult r=
                theron_v1_native_scene_main_step(source,&h->bus,&h->cpu,&cycles);
            if (r!=THERON_NATIVE_MAIN_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The vertical half of the same low-bank record retains its
         * $BAA1 return above the saved Y and $4B2C frame. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x69u &&
            (startup_jp_stack_word(&h->bus,0x21deu,0xbaa1u) ||
             startup_jp_stack_word(&h->bus,0x21deu,0xbab0u)) &&
            startup_jp_stack_word(&h->bus,0x21e3u,0x4b2cu) &&
            startup_jp_stack_word(&h->bus,0x21e6u,0x4621u) &&
            ((h->cpu.sp==0xddu && h->cpu.pc>=0xbb5du && h->cpu.pc<=0xbb7du) ||
             (h->cpu.sp==0xdbu && h->cpu.pc>=0xbb86u && h->cpu.pc<0xbb86u+55u &&
              startup_jp_stack_word(&h->bus,0x21dcu,0xbb67u)) ||
             (h->cpu.sp==0xd9u && h->cpu.pc>=0xba05u && h->cpu.pc<0xba05u+69u &&
              startup_jp_stack_word(&h->bus,0x21dau,0xbba7u) &&
              startup_jp_stack_word(&h->bus,0x21dcu,0xbb67u)) ||
             (h->cpu.sp==0xdbu && h->cpu.pc>=0xb8a9u && h->cpu.pc<=0xb8c2u &&
              startup_jp_stack_word(&h->bus,0x21dcu,0xbb7au)) ||
             (h->cpu.sp==0xdbu && h->cpu.pc>=0xb8dfu && h->cpu.pc<=0xb91fu &&
              startup_jp_stack_word(&h->bus,0x21dcu,0xbb65u)) ||
             (h->cpu.sp==0xd9u && h->cpu.pc>=0xb8a9u && h->cpu.pc<=0xb8c2u &&
              startup_jp_stack_word(&h->bus,0x21dcu,0xbb65u) &&
              (startup_jp_stack_word(&h->bus,0x21dau,0xb8f4u) ||
               startup_jp_stack_word(&h->bus,0x21dau,0xb908u))))) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (h->cpu.pc==0xbb89u || h->cpu.pc==0xbb92u ||
                h->cpu.pc==0xbbabu || h->cpu.pc==0xbbb4u) {
                if (!theron_v1_native_scene_vertical_transfer_begin(source,&b->tia,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xb8f8u || h->cpu.pc==0xb90cu) {
                if (!theron_v1_native_scene_surface_transfer_begin(source,&b->tia,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (theron_v1_native_scene_main_step(source,&h->bus,&h->cpu,&cycles)
                    !=THERON_NATIVE_MAIN_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-bank outline record resumes after the horizontal writer
         * with its saved Y and the original $4B2C frame still on the stack. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x69u &&
            ((h->cpu.sp==0xdfu && h->cpu.pc>=0xba86u && h->cpu.pc<=0xbabcu &&
              startup_jp_stack_word(&h->bus,0x21e3u,0x4b2cu) &&
              startup_jp_stack_word(&h->bus,0x21e6u,0x4621u)) ||
             (h->cpu.sp==0xe0u &&
              (h->cpu.pc==0xbab2u || h->cpu.pc==0xbab4u ||
               h->cpu.pc==0xbabbu || h->cpu.pc==0xbabcu) &&
              startup_jp_stack_word(&h->bus,0x21e3u,0x4b2cu) &&
              startup_jp_stack_word(&h->bus,0x21e6u,0x4621u)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (h->cpu.pc==0xbab4u) {
                if (!theron_v1_native_scene_outline_transfer_begin(&b->game.scene_main_source,
                        &b->tia,&h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (theron_v1_native_scene_main_step(&b->game.scene_main_source,
                    &h->bus,&h->cpu,&cycles)!=THERON_NATIVE_MAIN_STEP || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x69u &&
            gr_low_jp_scene_caller_root(&h->bus) &&
            gr_word(&h->bus,0x21e3u,0x4b58u) &&
            (((h->cpu.pc>=0x48a8u && h->cpu.pc<=0x48adu) && h->cpu.sp==0xe2u) ||
             ((h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u) &&
              gr_word(&h->bus,0x21e1u,0x48acu)))) {
            static const uint8_t setup[]={0xa9,0x08,0x20,0xfb,0x44,0x4c,0x20,0xb9};
            static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
            if (!gr_code(&h->bus,0x48a8u,setup,sizeof setup) ||
                !gr_code(&h->bus,0x44fbu,map,sizeof map) ||
                !gr_word(&h->bus,0x21e3u,0x4b58u)) return boundary(b,0);
            TheronV1ColdCpu c=h->cpu; unsigned cycles=0; uint8_t prior=c.p,v,lo,hi;
            switch(c.pc) {
            case 0x48a8:
                if(c.sp!=0xe2u) return boundary(b,0);
                c.a=8; gr_nz(&c,c.a); c.pc+=2; cycles=2; break;
            case 0x48aa:
                if(c.sp!=0xe2u || !gr_jsr(&h->bus,&c,0x44fbu)) return boundary(b,0);
                cycles=7; break;
            case 0x48ad:
                if(c.sp!=0xe2u || h->bus.mpr[5]!=0x70u) return boundary(b,0);
                c.pc=0xb920u; cycles=4; break;
            case 0x44fb:
                if(c.sp!=0xe0u || !gr_word(&h->bus,0x21e1u,0x48acu) ||
                   !gr_push(&h->bus,&c,(uint8_t)(c.p|0x10u))) return boundary(b,0);
                ++c.pc; cycles=3; break;
            case 0x44fc:
                if(c.sp!=0xdfu || !gr_push(&h->bus,&c,c.a)) return boundary(b,0);
                ++c.pc; cycles=3; break;
            case 0x44fd:
                if(c.sp!=0xdeu) return boundary(b,0);
                c.p&=(uint8_t)~1u; ++c.pc; cycles=2; break;
            case 0x44fe:
                if(c.sp!=0xdeu || !lus_r(&h->bus,0x2000u,&v)) return boundary(b,0);
                gr_adc(&c,v); c.pc+=2; cycles=4; break;
            case 0x4500:
                if(c.sp!=0xdeu || !theron_v1_scene_cold_bus_set_mpr(&h->bus,5,c.a))
                    return boundary(b,0);
                c.pc+=2; cycles=5; break;
            case 0x4502:
                if(c.sp!=0xdeu || !gr_pop(&h->bus,&c,&c.a)) return boundary(b,0);
                gr_nz(&c,c.a); ++c.pc; cycles=4; break;
            case 0x4503:
                if(c.sp!=0xdfu || !gr_pop(&h->bus,&c,&c.p)) return boundary(b,0);
                c.p&=(uint8_t)~0x10u; ++c.pc; cycles=4; break;
            case 0x4504:
                if(c.sp!=0xe0u || !gr_pop(&h->bus,&c,&lo) || !gr_pop(&h->bus,&c,&hi) ||
                   (lo|((unsigned)hi<<8))!=0x48acu) return boundary(b,0);
                c.pc=0x48adu; cycles=7; break;
            default: return boundary(b,0);
            }
            h->cpu=c; b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x69u &&
            gr_low_jp_scene_caller_root(&h->bus) &&
            (h->cpu.pc==0x4b3fu || h->cpu.pc==0x4b40u ||
             h->cpu.pc==0x4b41u || h->cpu.pc==0x4b44u ||
             h->cpu.pc==0x4b46u || h->cpu.pc==0x4b48u ||
             h->cpu.pc==0x4b4bu || h->cpu.pc==0x4b56u)) {
            static const uint8_t code[]={0xfa,0xda,0xbd,0x63,0x29,0xf0,0x10,
                0xa9,0x01,0x20,0x05,0x45,0x20,0xdf,0xc1};
            TheronV1ColdCpu c=h->cpu; unsigned cycles=0; uint8_t prior=c.p;
            if (!gr_code(&h->bus,0x4b3fu,code,sizeof code)) return boundary(b,0);
            switch(c.pc) {
            case 0x4b3f:
                if(c.sp!=0xe4u || !gr_pop(&h->bus,&c,&c.x)) return boundary(b,0);
                gr_nz(&c,c.x); ++c.pc; cycles=4; break;
            case 0x4b40:
                if(c.sp!=0xe5u || !gr_push(&h->bus,&c,c.x)) return boundary(b,0);
                ++c.pc; cycles=3; break;
            case 0x4b41:
                if(c.sp!=0xe4u || !lus_r(&h->bus,(uint16_t)(0x2963u+c.x),&c.a))
                    return boundary(b,0);
                gr_nz(&c,c.a); c.pc+=3; cycles=5; break;
            case 0x4b44:
                if(c.sp!=0xe4u) return boundary(b,0);
                c.pc=(c.p&2u)?0x4b56u:0x4b46u; cycles=(c.p&2u)?4:2; break;
            case 0x4b46:
                if(c.sp!=0xe4u) return boundary(b,0);
                c.a=1; gr_nz(&c,c.a); c.pc+=2; cycles=2; break;
            case 0x4b48: case 0x4b4b: case 0x4b56:
                if(c.sp!=0xe4u || !gr_jsr(&h->bus,&c,
                    c.pc==0x4b48u?0x4505u:c.pc==0x4b4bu?0xc1dfu:0x48a8u))
                    return boundary(b,0);
                cycles=7; break;
            default: return boundary(b,0);
            }
            h->cpu=c; b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x69u &&
            h->cpu.sp==0xe4u && gr_low_jp_scene_caller_root(&h->bus) &&
            (h->cpu.pc==0x4b36u || h->cpu.pc==0x4b4bu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; uint16_t pc=h->cpu.pc;
            if (!gr_code(&h->bus,pc,(const uint8_t[]){0x20,0xdf,0xc1},3) ||
                !gr_jsr(&h->bus,&h->cpu,0xc1dfu)) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x69u &&
            gr_word(&h->bus,0x21e6u,0x4621u) &&
            (gr_low_jp_scene_inline_word(&h->bus,0x21e3u) ||
             gr_low_jp_scene_inline_word(&h->bus,0x2001u)) &&
            (h->cpu.pc==0xc1dfu || h->cpu.pc==0xc1e2u ||
             (h->cpu.pc>=0x5981u && h->cpu.pc<=0x59a0u))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_scene_wait_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0xc39eu) b->startup_low_jp_resume=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->bus.mpr[6]==0x69u &&
            h->cpu.pc==0xc39eu && h->cpu.sp==0xe0u &&
            gr_word(&h->bus,0x21e1u,0xc1e4u) &&
            gr_low_jp_scene_inline_word(&h->bus,0x2001u) &&
            gr_word(&h->bus,0x2003u,0xc1e2u) &&
            gr_word(&h->bus,0x21e6u,0x4621u) &&
            gr_code(&h->bus,0xc39eu,(const uint8_t[]){0xf3,0x1d,0x41,0x62,0x20,0x20,0x00},7)) {
            b->tia=(TheronV1NativeLoadedTia){.src=0x411du,.dst=0x2062u,.mode=1u,
                .len=32u,.ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u,
                .cpu=h->cpu,.active=true};
            b->tia.left=17u*b->tia.ratio;
            memcpy(b->tia.mpr,h->bus.mpr,sizeof b->tia.mpr);
            return step_loaded_tia(b,budget);
        }
        /* The bitmap continuation owns its source-qualified instructions
         * before the general low-JP continuation handles shared addresses. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            b->startup_low_jp_resume && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (theron_v1_startup_ba4a_owns(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xba4au) {
                    if (!theron_v1_startup_ba4a_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_startup_ba4a_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_startup_ba74_owns(&h->bus,&h->cpu)) {
                if (!theron_v1_startup_ba74_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_startup_ba56_owns(&h->bus,&h->cpu)) {
                if (!theron_v1_startup_ba56_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_startup_b920_row_owns(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb8f8u || h->cpu.pc==0xb90cu || h->cpu.pc==0xb952u) {
                    if (!theron_v1_startup_b920_row_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_startup_b920_row_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_startup_b8c3_rect_owns(&h->bus,&h->cpu)) {
                if (!theron_v1_startup_b8c3_rect_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            }
            if (cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_phase!=START_WAIT &&
            b->startup_low_jp_resume &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (h->cpu.pc>=0xdae9u && h->cpu.pc<=0xdb00u) {
                if (!gr_low_jp_outline_resume_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0xa2dau && h->cpu.pc<=0xa2f4u) ||
                (h->cpu.pc>=0xa2f6u && h->cpu.pc<=0xa2fcu)) {
                bool ok=h->cpu.pc>=0xa2f6u ?
                    gr_jp_compact_tile_entry_step(&h->bus,&h->cpu,&cycles,0xe6u):
                    gr_jp_compact_rows_step(&h->bus,&h->cpu,&cycles,0xe6u);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xdb5bu ||
                (h->cpu.pc>=0xd68eu && h->cpu.pc<=0xd69bu && h->cpu.pc!=0xd695u) ||
                (h->cpu.pc>=0x5b97u && h->cpu.pc<=0x5ba2u)) {
                if (!gr_low_jp_local_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0xd695u) b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xdb42u) {
                if (h->cpu.sp!=0xedu || !gr_low_jp_return_outer(&h->bus) ||
                    !gr_code(&h->bus,0xdb42u,(const uint8_t[]){0x20,0x9c,0xd6},3) ||
                    !gr_jsr(&h->bus,&h->cpu,0xd69cu)) return boundary(b,0);
                b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xc63du || h->cpu.pc==0xc12cu) {
                bool inner=h->cpu.pc==0xc12cu;
                if (h->cpu.sp!=(inner?0xeau:0xecu) ||
                    !gr_low_jp_return_outer(&h->bus) || h->bus.mpr[5]!=0x70u ||
                    !gr_word(&h->bus,0x21edu,0xdb96u) ||
                    (inner && !gr_word(&h->bus,0x21ebu,0xc63fu)) ||
                    !gr_code(&h->bus,0xdb94u,(const uint8_t[]){0x20,0x3d,0xc6},3) ||
                    !gr_code(&h->bus,0xc63du,(const uint8_t[]){0x20,0x2c,0xc1},3) ||
                    !gr_code(&h->bus,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4) ||
                    !gr_jsr(&h->bus,&h->cpu,inner?0x453au:0xc12cu))
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xdba3u) {
                /* The inline descriptor belongs to the far gateway. Leave
                 * its genuine JSR frame for the next source owner. */
                if (h->cpu.sp!=0xeeu || !gr_low_jp_return_outer(&h->bus) ||
                    h->bus.mpr[5]!=0x70u ||
                    !gr_code(&h->bus,0xdba3u,(const uint8_t[]){0x20,0xdd,0x45,0xf2,0x91},5) ||
                    !gr_jsr(&h->bus,&h->cpu,0x45ddu)) return boundary(b,0);
                b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xdb94u || h->cpu.pc==0xdbaau) {
                uint16_t target=h->cpu.pc==0xdb94u?0xc63du:0xc64eu;
                if (h->cpu.sp!=0xeeu || !gr_low_jp_return_outer(&h->bus) ||
                    h->bus.mpr[5]!=0x70u ||
                    !gr_code(&h->bus,h->cpu.pc,(const uint8_t[]){0x20,(uint8_t)target,
                        (uint8_t)(target>>8)},3) || !gr_jsr(&h->bus,&h->cpu,target))
                    return boundary(b,0);
                if (target!=0xc63du && target!=0xc64eu) b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xc66au || h->cpu.pc==0xc658u) {
                bool far=h->cpu.pc==0xc658u;
                const uint8_t *code=far?(const uint8_t[]){0x20,0xdd,0x45,0xac,0x0a}:
                    (const uint8_t[]){0x20,0x60,0x5b};
                if (h->cpu.sp!=0xecu || !gr_low_jp_return_outer(&h->bus) ||
                    h->bus.mpr[5]!=0x70u || !gr_word(&h->bus,0x21edu,0xdbacu) ||
                    !gr_code(&h->bus,h->cpu.pc,code,far?5u:3u) ||
                    !gr_jsr(&h->bus,&h->cpu,far?0x45ddu:0x5b60u))
                    return boundary(b,0);
                if (far) b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (!b->startup_reference_item_active && h->cpu.pc==0x510cu &&
                h->cpu.sp==0xeau) {
                if (!b->game.scene_tile_helper.tag || b->game.faulted ||
                    !gr_low_jp_return_outer(&h->bus) ||
                    !gr_word(&h->bus,0x21ebu,0xc674u) ||
                    !gr_word(&h->bus,0x21edu,0xdbacu) ||
                    !gr_code(&h->bus,0xc672u,(const uint8_t[]){0x20,0x0c,0x51},3))
                    return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (!b->startup_reference_item_active && h->cpu.sp==0xe6u &&
                (h->cpu.pc==0x53efu || h->cpu.pc==0x5434u)) {
                if (!b->game.scene_tile_helper.tag || b->game.faulted ||
                    !gr_low_jp_5b80_frame(&h->bus,&h->cpu)) return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (!b->startup_reference_item_active && h->cpu.sp==0xe5u &&
                (h->cpu.pc==0x52bbu || h->cpu.pc==0x52a1u) &&
                (gr_word(&h->bus,0x21e6u,0x5c02u) ||
                 gr_word(&h->bus,0x21e6u,0x5c0au))) {
                uint16_t at=h->cpu.pc==0x52bbu?0x5c00u:0x5c08u;
                if (!b->game.scene_tile_helper.tag || b->game.faulted ||
                    !gr_low_jp_return_outer(&h->bus) ||
                    !gr_word(&h->bus,0x21e6u,(uint16_t)(at+2u)) ||
                    !gr_word(&h->bus,0x21e8u,0x5b7eu) ||
                    !gr_word(&h->bus,0x21ebu,0xc66cu) ||
                    !gr_word(&h->bus,0x21edu,0xdbacu) ||
                    !gr_code(&h->bus,at,(const uint8_t[]){0x20,(uint8_t)h->cpu.pc,
                        (uint8_t)(h->cpu.pc>>8)},3) ||
                    !gr_code(&h->bus,0x5b7cu,(const uint8_t[]){0x20,0xe4,0x5b},3))
                    return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (!b->startup_reference_item_active && h->cpu.pc==0x510cu &&
                h->cpu.sp==0xeau) {
                if (!b->game.scene_tile_helper.tag || b->game.faulted ||
                    !gr_low_jp_return_outer(&h->bus) ||
                    !gr_word(&h->bus,0x21ebu,0xc674u) ||
                    !gr_word(&h->bus,0x21edu,0xdbacu) ||
                    !gr_code(&h->bus,0xc672u,(const uint8_t[]){0x20,0x0c,0x51},3))
                    return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (!b->startup_reference_item_active && h->cpu.sp==0xe6u &&
                (h->cpu.pc==0x53efu || h->cpu.pc==0x5434u)) {
                if (!b->game.scene_tile_helper.tag || b->game.faulted ||
                    !gr_low_jp_5b80_frame(&h->bus,&h->cpu)) return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (!b->startup_reference_item_active && h->cpu.sp==0xe5u &&
                (h->cpu.pc==0x5287u || h->cpu.pc==0x52fcu || h->cpu.pc==0x52a1u)) {
                uint16_t at=h->cpu.pc==0x5287u?0x5c23u:
                    h->cpu.pc==0x52fcu?0x5c3du:0x5c69u;
                if (!b->game.scene_tile_helper.tag || b->game.faulted ||
                    !gr_low_jp_return_outer(&h->bus) ||
                    !gr_word(&h->bus,0x21e6u,(uint16_t)(at+2u)) ||
                    !gr_word(&h->bus,0x21e8u,0x5b7eu) ||
                    !gr_word(&h->bus,0x21ebu,0xc66cu) ||
                    !gr_word(&h->bus,0x21edu,0xdbacu) ||
                    !gr_code(&h->bus,at,(const uint8_t[]){0x20,(uint8_t)h->cpu.pc,
                        (uint8_t)(h->cpu.pc>>8)},3) ||
                    !gr_code(&h->bus,0x5b7cu,(const uint8_t[]){0x20,0xe4,0x5b},3))
                    return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (!b->startup_reference_item_active &&
                (h->cpu.pc==0x53efu || h->cpu.pc==0x5434u) &&
                h->cpu.sp==0xe3u) {
                if (!b->game.scene_tile_helper.tag || b->game.faulted ||
                    !gr_low_jp_5bd2_frame(&h->bus,&h->cpu)) return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (b->startup_reference_item_active) {
                unsigned n=0;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&n);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !n) return boundary(b,0);
                if ((h->cpu.sp==0xecu && h->cpu.pc==0xc675u) ||
                    (h->cpu.sp==0xe8u &&
                     (h->cpu.pc==0x5b83u || h->cpu.pc==0x5b86u)) ||
                    (h->cpu.sp==0xe5u &&
                     (h->cpu.pc==0x5bd5u || h->cpu.pc==0x5bdcu)) ||
                    (h->cpu.sp==0xe7u &&
                     (h->cpu.pc==0x5c26u || h->cpu.pc==0x5c40u || h->cpu.pc==0x5c6cu)) ||
                    (h->cpu.sp==0xe9u && h->cpu.pc==0x5b7fu))
                    b->startup_reference_item_active=false;
                b->previous=prior;
                b->remaining=(uint64_t)n*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xc66du && h->cpu.pc<0xc699u) {
                if (!gr_low_jp_c66d_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);

                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0xc699u && h->cpu.pc<=0xc6a5u) ||
                h->cpu.pc==0xc6b0u || h->cpu.pc==0xc6b2u) {
                if (!gr_low_jp_c699_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0xcaacu || h->cpu.pc==0xc37eu) {
                    b->startup_low_jp_resume=false;
                    if (h->cpu.pc==0xcaacu) {
                        b->startup_saved_mpr6=h->bus.mpr[6];
                        b->startup_phase=START_FAR;
                    }
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0x5be4u && h->cpu.pc<=0x5c00u) ||
                h->cpu.pc==0x5c70u || h->cpu.pc==0x5c72u ||
                (h->cpu.pc>=0x5bc6u && h->cpu.pc<=0x5be3u)) {
                if (!gr_low_jp_5be4_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0x5c1fu && h->cpu.pc<=0x5c6fu) {
                if (!theron_v1_startup_5be4_step(&h->bus,&h->cpu,&cycles,true) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0x5b60u && h->cpu.pc<=0x5b96u) {
                if (!theron_v1_startup_5b60_step(&h->bus,&h->cpu,&cycles,true) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc==0xc640u || h->cpu.pc==0xc642u) &&
                gr_low_jp_c640_frame(&h->bus)) {
                if (!gr_low_jp_c640_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0xc643u) {
                    b->startup_low_jp_resume=false;
                    b->startup_phase=START_FAR;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xc64eu && h->cpu.pc<0xc66au &&
                h->cpu.pc!=0xc658u && h->cpu.pc!=0xc667u+3u /* next JSR */) {
                if (!gr_low_jp_c64e_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xdbb3u && h->cpu.pc<=0xdbbdu) {
                if (!gr_low_jp_upper_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0xd69cu) b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0x4578u && h->cpu.pc<=0x459eu &&
                ((h->cpu.sp==0xeau && gr_word(&h->bus,0x21ebu,0xc63fu) &&
                  gr_word(&h->bus,0x21edu,0xdb96u)) ||
                 (h->cpu.sp==0xe8u && gr_word(&h->bus,0x21e9u,0xc63fu) &&
                  gr_word(&h->bus,0x21ebu,0xc6adu) &&
                  gr_word(&h->bus,0x21edu,0xdbacu))) && gr_low_jp_return_outer(&h->bus)) {
                if (!theron_v1_native_game_command_reference_restore_step(
                        &h->bus,&h->cpu,true,&cycles) || !cycles) return boundary(b,0);
                if (h->cpu.pc==0xc640u && !gr_low_jp_c640_frame(&h->bus))
                    b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0x4505u && h->cpu.pc<=0x450eu) {
                if (!gr_low_jp_4505_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0x48a8u && h->cpu.pc<=0x48adu) ||
                (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u)) {
                if (!gr_low_jp_48a8_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0xb920u) b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0x48c5u && h->cpu.pc<=0x48fcu) {
                if (!gr_low_jp_48c5_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0x48b5u && h->cpu.pc<=0x48c2u) {
                if (!gr_low_jp_48b5_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0x5142u && h->cpu.pc<=0x5148u) ||
                (h->cpu.pc>=0x510cu && h->cpu.pc<=0x5112u)) {
                if (!gr_low_jp_wait_builder_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0x44e7u && h->cpu.pc<=0x44f0u) ||
                (h->cpu.pc>=0x514bu && h->cpu.pc<=0x515du)) {
                if (!gr_low_jp_wait_mapper_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                if (h->cpu.pc==0x59b9u) b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xc130u && h->cpu.pc<=0xc142u) {
                if (!gr_low_jp_c130_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xc143u) {
                if (!gr_low_jp_c130_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xc14au) {
                if (!((h->cpu.sp==0xe8u && gr_word(&h->bus,0x21e9u,0x4577u)) ||
                      (h->cpu.sp==0xe6u && gr_word(&h->bus,0x21e7u,0x4577u))) ||
                    !gr_low_jp_c130_frame(&h->bus) ||
                    !gr_code(&h->bus,0xc14au,(const uint8_t[]){0x20,0x42,0x51},3) ||
                    !gr_jsr(&h->bus,&h->cpu,0x5142u)) return boundary(b,0);
                /* The $C6AB caller keeps the nested builder frame live. */
                if (!gr_low_jp_wait_builder_frame(&h->bus))
                    b->startup_low_jp_resume=false;
                b->previous=prior;
                b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0x48b0u || h->cpu.pc==0x48b2u) {
                if (h->cpu.sp!=0xe9u || !gr_low_jp_48b0_frame(&h->bus))
                    return boundary(b,0);
                if (h->cpu.pc==0x48b0u) {
                    if (!lus_w(&h->bus,0x208au,h->cpu.a)) return boundary(b,0);
                    h->cpu.pc+=2; cycles=4;
                } else {
                    if (!gr_jsr(&h->bus,&h->cpu,0x4526u)) return boundary(b,0);
                    b->startup_wait_resume=START_IDLE; b->startup_phase=START_WAIT;
                    cycles=7;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0x453au && h->cpu.pc<=0x4577u) {
                if (h->bus.mpr[5]!=0x70u || h->bus.mpr[6]!=0x6au ||
                    !gr_low_jp_return_outer(&h->bus) ||
                    !((gr_word(&h->bus,0x21ebu,0xc63fu) &&
                       gr_word(&h->bus,0x21edu,0xdb96u)) ||
                      (gr_word(&h->bus,0x21e9u,0xc63fu) &&
                       gr_word(&h->bus,0x21ebu,0xc6adu) &&
                       gr_word(&h->bus,0x21edu,0xdbacu))) ||
                    !gr_code(&h->bus,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4) ||
                    !theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,true,&cycles) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xdb80u) {
                if (h->cpu.sp!=0xeeu || !gr_low_jp_return_outer(&h->bus) ||
                    h->bus.mpr[5]!=0x70u ||
                    !gr_code(&h->bus,0xdb80u,(const uint8_t[]){0x20,0xdd,0x45,0xb0,0x08},5) ||
                    h->bus.mpr[6]!=0x6au) return boundary(b,0);
                /* The far owner executes the real JSR and the gateway. */
                b->startup_low_jp_resume=false;
                b->startup_phase=START_FAR;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xdb76u && h->cpu.pc<=0xdbb1u) {
                if (h->cpu.pc==0xdb80u || h->cpu.pc==0xdb94u ||
                    h->cpu.pc==0xdba3u) {
                    b->startup_low_jp_resume=false;
                    return boundary(b,0);
                }
                if (!gr_low_jp_command_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0xdb31u && h->cpu.pc<=0xdb41u) ||
                (h->cpu.pc>=0xdb55u && h->cpu.pc<=0xdb74u)) {
                if (!gr_low_jp_dispatch_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0x5e5eu) {
                if (!gr_low_jp_return_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if ((h->cpu.pc>=0x5e55u && h->cpu.pc<=0x5e6cu) ||
                (h->cpu.pc>=0x59a3u && h->cpu.pc<=0x59b6u) || h->cpu.pc==0xdaaeu) {
                if (!gr_low_jp_return_step(&h->bus,&h->cpu,&cycles) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xa47du) {
                if (!theron_v1_startup_low_jp_tile_begin(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xa190u) {
                if (!gr_jp_bios_tai_begin(&b->tia,&h->bus,&h->cpu,0xe6u,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xe060u || h->cpu.pc==0xf124u ||
                h->cpu.pc==0xf127u || h->cpu.pc==0xf129u || h->cpu.pc==0xf12bu ||
                (h->cpu.pc>=0xf12cu && h->cpu.pc<=0xf27du) ||
                (h->cpu.pc>=0xf2ccu && h->cpu.pc<=0xf308u)) {
                if (theron_v1_native_loaded_entry_step(&h->bus,&h->cpu,&cycles)!=
                        THERON_LOADED_ENTRY_STEP || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xa29du && h->cpu.pc<=0xa2abu) {
                if (!gr_jp_pose_last_step(&h->bus,&h->cpu,&cycles,0xe6u) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0xa28au && h->cpu.pc<=0xa29au) ||
                (h->cpu.pc>=0xa33eu && h->cpu.pc<=0xa356u)) {
                bool ok=h->cpu.pc>=0xa33eu ?
                    gr_jp_third_tile_step(&h->bus,&h->cpu,&cycles,0xe6u):
                    gr_jp_pose_rest_step(&h->bus,&h->cpu,&cycles,0xe6u);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xa2aeu) {
                unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                if (!gr_jp_pose_address_transfer(&b->tia,&h->bus,&h->cpu,0xe6u,ratio) &&
                    !gr_jp_pose_tail_transfer(&b->tia,&h->bus,&h->cpu,0xe6u,ratio))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if ((h->cpu.pc>=0xa27cu && h->cpu.pc<=0xa284u) ||
                h->cpu.pc==0xa287u || h->cpu.pc==0xa2b5u) {
                if ((!gr_jp_pose_address_step(&h->bus,&h->cpu,&cycles,0xe6u) &&
                     !gr_jp_pose_tail_step(&h->bus,&h->cpu,&cycles,0xe6u)) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xa26bu && h->cpu.pc<=0xa279u) {
                if (!gr_jp_pose_fourth_step(&h->bus,&h->cpu,&cycles,0xe6u) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0xa258u && h->cpu.pc<=0xa268u) ||
                (h->cpu.pc>=0xa33eu && h->cpu.pc<=0xa356u)) {
                bool ok=h->cpu.pc>=0xa33eu ?
                    gr_jp_third_tile_step(&h->bus,&h->cpu,&cycles,0xe6u):
                    gr_jp_pose_tiles_step(&h->bus,&h->cpu,&cycles,0xe6u);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xa336u) {
                if (!gr_jp_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xe6u,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if ((h->cpu.pc>=0xa2feu && h->cpu.pc<=0xa33du) ||
                (h->cpu.pc>=0xa407u && h->cpu.pc<=0xa414u)) {
                if (!gr_jp_tile_caller_step(&h->bus,&h->cpu,&cycles,0xe6u) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xa2aeu) {
                if (!gr_jp_pose_address_transfer(&b->tia,&h->bus,&h->cpu,0xe6u,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xa253u || h->cpu.pc==0xa255u || h->cpu.pc==0xa2b5u) {
                if (!gr_jp_pose_address_step(&h->bus,&h->cpu,&cycles,0xe6u) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xa242u && h->cpu.pc<=0xa250u) {
                if (!gr_jp_pose_next_step(&h->bus,&h->cpu,&cycles,0xe6u) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            /* The selected post-glyph JSR shares $A3FB with the
             * tile caller. Its live $A4D4 return belongs to the glyph loop. */
            if (h->cpu.pc>=0xa3fbu && h->cpu.pc<=0xa406u &&
                h->cpu.sp==0xe0u && gr_jp_post_glyph_frame(&h->bus,0xe6u)) {
                if (!gr_jp_post_glyph_step(&h->bus,&h->cpu,&cycles,0xe6u) || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0xa239u && h->cpu.pc<=0xa23fu) ||
                (h->cpu.pc>=0xa3fbu && h->cpu.pc<=0xa406u)) {
                bool ok=h->cpu.pc>=0xa3fbu ?
                    gr_jp_tile_caller_step(&h->bus,&h->cpu,&cycles,0xe6u):
                    gr_jp_pose_caller_step(&h->bus,&h->cpu,&cycles,0xe6u);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xa357u && h->cpu.pc<=0xa3fau) {
                unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                if (h->cpu.pc==0xa37du || h->cpu.pc==0xa386u ||
                    h->cpu.pc==0xa3e9u || h->cpu.pc==0xa3f2u) {
                    if (!gr_jp_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xe6u,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!gr_jp_compact_tile_setup_step(&h->bus,&h->cpu,&cycles,0xe6u) &&
                    !gr_jp_tile_vdc_step(&h->bus,&h->cpu,&cycles,0xe6u))
                    return boundary(b,0);
                if (!cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*ratio;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xa19au && h->cpu.pc<=0xa236u) {
                bool ok=h->cpu.pc<=0xa208u ?
                    gr_jp_normalize_step(&h->bus,&h->cpu,&cycles,0xe6u):
                    gr_jp_glyph_copy_step(&h->bus,&h->cpu,&cycles,0xe6u);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xa135u) {
                if (!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,true,0xe6u,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xda8bu || h->cpu.pc==0xda92u) {
                if (!theron_v1_startup_da8b_tii(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            bool owned;
            if (h->cpu.pc==0xa197u)
                owned=gr_jp_bios_call_step(&h->bus,&h->cpu,&cycles,0xe6u);
            else if (b->startup_low_jp_address && (h->cpu.pc==0x5de6u || h->cpu.pc==0x5de9u))
                owned=theron_v1_collision_glyph_mapper_step(&h->bus,&h->cpu,&cycles,true,0xe3u);
            else if (b->startup_low_jp_address && ((h->cpu.pc>=0xa415u && h->cpu.pc<=0xa47cu) || (h->cpu.pc>=0xa407u && h->cpu.pc<=0xa414u)))
                owned=theron_v1_collision_glyph_address_step(&h->bus,&h->cpu,&cycles,true,0xe3u);
            else if (h->cpu.pc>=0xa144u && h->cpu.pc<=0xa18eu)
                owned=gr_jp_nested_dispatch_step(&h->bus,&h->cpu,&cycles,0xe6u);
            else if (h->cpu.pc>=0xa120u && h->cpu.pc<=0xa134u)
                owned=gr_nested_glyph_step(&h->bus,&h->cpu,&cycles,true,0xe6u);
            else if (h->cpu.pc>=0xa13cu && h->cpu.pc<=0xa142u)
                owned=gr_nested_glyph_tail_step(&h->bus,&h->cpu,&cycles,true,0xe6u);
            else if (h->cpu.pc>=0xa496u && h->cpu.pc<=0xa4dau && gr_jp_post_glyph_frame(&h->bus,0xe6u))
                owned=gr_jp_post_glyph_step(&h->bus,&h->cpu,&cycles,0xe6u);
            else if (h->cpu.pc==0x5e52u || (h->cpu.pc>=0xa48cu && h->cpu.pc<=0xa4dau) || (h->cpu.pc>=0xa3fbu && h->cpu.pc<=0xa406u))
                owned=theron_v1_startup_low_jp_post_step(&h->bus,&h->cpu,&cycles);
            else if ((h->cpu.pc>=0xa421u && h->cpu.pc<=0xa47cu) || (h->cpu.pc>=0xa407u && h->cpu.pc<=0xa414u))
                owned=theron_v1_startup_low_jp_loop_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc>=0xa484u && h->cpu.pc<=0xa48au)
                owned=theron_v1_startup_low_jp_tile_step(&h->bus,&h->cpu,&cycles);
            else if ((h->cpu.pc>=0x5e3du && h->cpu.pc<=0x5e4fu) || (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u))
                owned=theron_v1_startup_low_jp_renderer_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc==0xdaa0u || h->cpu.pc==0xdaa7u || h->cpu.pc==0x5e3au || (h->cpu.pc>=0x5981u && h->cpu.pc<=0x59a0u))
                owned=theron_v1_startup_low_jp_glyph_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc==0xda85u || h->cpu.pc==0xda87u || h->cpu.pc==0xda89u)
                owned=theron_v1_startup_da85_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc==0xda99u || h->cpu.pc==0xda9bu || h->cpu.pc==0xda9du)
                owned=theron_v1_startup_da99_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc==0xda7eu || h->cpu.pc==0xda80u || h->cpu.pc==0xda82u || h->cpu.pc==0x43bfu || h->cpu.pc==0x43c2u || h->cpu.pc==0x43c4u)
                owned=theron_v1_startup_da7e_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc==0xda7bu || (h->cpu.pc>=0xdbcfu && h->cpu.pc<=0xdbd4u) || (h->cpu.pc>=0xdadeu && h->cpu.pc<=0xdae6u))
                owned=theron_v1_startup_da7b_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc>=0xda5bu && h->cpu.pc<=0xda79u)
                owned=theron_v1_startup_da5b_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc>=0xda34u && h->cpu.pc<=0xda42u)
                owned=theron_v1_startup_da34_step(&h->bus,&h->cpu,&cycles);
            else owned=theron_v1_startup_da27_step(&h->bus,&h->cpu,&cycles);
            if (!owned) return boundary(b,0);
            if (h->cpu.pc==0x5d97u) {
                b->startup_low_jp_deep=true; b->startup_phase=START_FAR;
            }
            if (h->cpu.pc==0xa415u) b->startup_low_jp_address=true;
            if (h->cpu.pc==0x45ddu ||
                h->cpu.pc==0xa2b6u) {
                b->startup_low_jp_address=false;
                b->startup_low_jp_resume=false;
            }
            if (h->cpu.pc==0xdab0u ||
                h->cpu.pc==0xda2fu || h->cpu.pc==0x5d97u || h->cpu.pc==0xd961u ||
                h->cpu.pc==0x4578u) b->startup_low_jp_resume=false;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_jp_c100_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_jp_c100_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_us_c100_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_us_c100_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-bank JP bitmap returns through the enclosing far
         * gateway, or enters a second bitmap through $BA4A. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (theron_v1_startup_4f0e_owns(&h->bus,&h->cpu) ||
             theron_v1_startup_ba4a_owns(&h->bus,&h->cpu))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (h->cpu.pc==0xba4au) {
                if (!theron_v1_startup_ba4a_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0x4f0eu || h->cpu.pc==0x4f10u) {
                if (!theron_v1_startup_4f0e_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
                if (h->cpu.pc==0x4622u) {
                    b->startup_low_jp_restore=true; b->startup_phase=START_RESTORE;
                }
            } else if (!theron_v1_startup_ba4a_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The sprite bitmap's dispatcher restores its caller's pointer
         * from the stack before resuming the second $C100 JSR. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            b->startup_ba_dispatch && b->startup_ba_dispatch_target>=0xc135u &&
            b->startup_ba_dispatch_target<=0xc13du) {
            uint16_t pc=h->cpu.pc;
            unsigned off=pc-0x59a3u, cycles=0;
            unsigned sp=off<=13u?0xe4u:off<=16u?0xe5u:0xe6u;
            if (pc<0x59a3u || pc>0x59b6u || h->cpu.sp!=sp ||
                !theron_v1_startup_jp_c100_bitmap_frame(&h->bus) ||
                (pc==0x59b6u && !startup_jp_stack_word(
                    &h->bus,0x2003,b->startup_ba_dispatch_target)))
                return boundary(b,0);
            uint8_t prior=h->cpu.p;
            if (theron_v1_native_scene_main_step(&b->game.scene_main_source,
                    &h->bus,&h->cpu,&cycles)!=THERON_NATIVE_MAIN_STEP || !cycles)
                return boundary(b,0);
            if (pc==0x59b6u) {
                if (h->cpu.pc!=b->startup_ba_dispatch_target) return boundary(b,0);
                b->startup_ba_dispatch=false;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The direct $4A93 outline can dispatch to the source RTS at
         * $4AAB. Its caller is the $4621 reverse trampoline. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc==0x4aabu && h->cpu.sp==0xe9u &&
            startup_jp_direct_frame(&h->bus,0xeeu) &&
            startup_jp_stack_word(&h->bus,0x2003,0x4aabu) &&
            startup_jp_stack_word(&h->bus,0x21ea,0x4621u) &&
            (startup_jp_stack_word(&h->bus,0x21ec,0x066au) || startup_jp_stack_word(&h->bus,0x21ec,0x296a)) &&
            startup_jp_eq(&h->bus,0x4aab,0x60) &&
            startup_jp_eq(&h->bus,0x4aa3,0x20)) {
            uint8_t prior=h->cpu.p;
            h->cpu.sp=(uint8_t)(h->cpu.sp+2u);
            h->cpu.pc=0x4622u;
            b->startup_saved_mpr6=0x6au;
            b->startup_phase=START_RESTORE;
            b->previous=prior;
            b->remaining=(uint64_t)7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Finish the startup outline and retain the indirect-dispatch
         * provenance while its saved pointer is restored. */
        if ((b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (theron_v1_startup_4e2c_pixel_frame(&h->bus) ||
             theron_v1_startup_4e2c_next_pixel_frame(&h->bus)) &&
            (((h->cpu.sp==0xe7u && theron_v1_startup_4e2c_pixel_frame(&h->bus)) ||
              (h->cpu.sp==0xe3u && theron_v1_startup_4e2c_next_pixel_frame(&h->bus))) &&
              (h->cpu.pc==0xbab4u || h->cpu.pc==0xbabbu || h->cpu.pc==0xbabcu) &&
              (startup_jp_stack_word(&h->bus,0x2001,0x4e59) ||
               startup_jp_stack_word(&h->bus,0x2001,0x4e6d) ||
               startup_jp_stack_word(&h->bus,0x2001,0x4ea6) ||
               (h->cpu.sp==0xe7u && h->bus.mpr[6]==0x6au &&
                startup_jp_direct_frame(&h->bus,0xeeu) &&
                startup_jp_stack_word(&h->bus,0x2001,0x4aa5) &&
                startup_jp_stack_word(&h->bus,0x21ea,0x4621) &&
                (startup_jp_stack_word(&h->bus,0x21ec,0x066a) || startup_jp_stack_word(&h->bus,0x21ec,0x296a)) &&
                startup_jp_eq(&h->bus,0x4aa3,0x20))) &&
              startup_jp_stack_word(&h->bus,0x2003,0xba56))) ||
             b->startup_ba_dispatch) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            uint16_t pc=h->cpu.pc;
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (b->startup_ba_dispatch) {
                unsigned off=pc-0x59a3u;
                unsigned shift=theron_v1_startup_4e2c_next_pixel_frame(&h->bus)?4u:0u;
                unsigned expected_sp=(off<=13u?0xe7u:off<=16u?0xe8u:0xe9u)-shift;
                if (pc<0x59a3u || pc>0x59b6u || h->cpu.sp!=expected_sp ||
                    (pc==0x59b6u && !startup_jp_stack_word(
                        &h->bus,0x2003,b->startup_ba_dispatch_target)))
                    return boundary(b,0);
            } else if (pc==0xbab4u) {
                if (!theron_v1_native_scene_outline_transfer_begin(source,&b->tia,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (theron_v1_native_scene_main_step(source,&h->bus,&h->cpu,&cycles)
                    !=THERON_NATIVE_MAIN_STEP || !cycles) return boundary(b,0);
            if (pc==0xbabcu) {
                if (h->cpu.pc!=0x59a3u) return boundary(b,0);
                b->startup_ba_dispatch=true;
                uint8_t lo,hi;
                if (!theron_v1_scene_cold_bus_read(&h->bus,0x2001,&lo) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x2002,&hi))
                    return boundary(b,0);
                uint16_t base=(uint16_t)(lo|((unsigned)hi<<8));
                b->startup_ba_dispatch_target=(uint16_t)(base+h->cpu.a);
            } else if (pc==0x59b6u) {
                if (h->cpu.pc!=b->startup_ba_dispatch_target) return boundary(b,0);
                b->startup_ba_dispatch=false;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            startup_ba_vertical_owns(&h->bus,&h->cpu)) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            uint16_t pc=h->cpu.pc;
            bool vertical=pc>=0xbb86u && pc<0xbb86u+55u;
            bool hdraw=pc>=0xbae5u && pc<0xbb5du;
            bool hblock=pc==0xbae8u || pc==0xbaf1u || pc==0xbb4bu || pc==0xbb54u;
            bool vblock=pc==0xbb89u || pc==0xbb92u || pc==0xbbabu || pc==0xbbb4u;
            bool sblock=pc==0xb8f8u || pc==0xb90cu;
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if (hblock || vblock || sblock) {
                bool ok=hblock ? theron_v1_native_scene_horizontal_transfer_begin(
                    source,&b->tia,&h->bus,&h->cpu,ratio) : vblock ? theron_v1_native_scene_vertical_transfer_begin(
                    source,&b->tia,&h->bus,&h->cpu,ratio) :
                    theron_v1_native_scene_surface_transfer_begin(
                    source,&b->tia,&h->bus,&h->cpu,ratio);
                if (!ok) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            TheronV1NativeSceneMainResult r=hdraw ?
                theron_v1_native_scene_horizontal_step(source,&h->bus,&h->cpu,&cycles) : vertical ?
                theron_v1_native_scene_vertical_step(source,&h->bus,&h->cpu,&cycles) :
                theron_v1_native_scene_main_step(source,&h->bus,&h->cpu,&cycles);
            if (r!=THERON_NATIVE_MAIN_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }

        /* Resume the horizontal caller after the startup draw. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e2c_pixel_frame(&h->bus) &&
            ((h->cpu.sp==0xe4u && h->cpu.pc>=0xbacfu && h->cpu.pc<=0xbae4u &&
              startup_jp_eq(&h->bus,0x21e5u,0x85u) &&
              startup_jp_eq(&h->bus,0x21e6u,0xbau)) ||
             (h->cpu.sp==0xe2u && h->cpu.pc>=0xb8b7u && h->cpu.pc<=0xb8c2u &&
              startup_jp_eq(&h->bus,0x21e3u,0xe1u) &&
              startup_jp_eq(&h->bus,0x21e4u,0xbau) &&
              startup_jp_eq(&h->bus,0x21e5u,0x85u) &&
              startup_jp_eq(&h->bus,0x21e6u,0xbau)))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (theron_v1_native_scene_main_step(&b->game.scene_main_source,
                    &h->bus,&h->cpu,&cycles)!=THERON_NATIVE_MAIN_STEP || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xbae5u && h->cpu.pc<0xbb5du &&
            ((h->cpu.sp==0xe2u && theron_v1_startup_4e2c_pixel_frame(&h->bus) &&
              startup_jp_eq(&h->bus,0x21e3u,0xceu) &&
              startup_jp_eq(&h->bus,0x21e4u,0xbau) &&
              startup_jp_eq(&h->bus,0x21e5u,0x85u) &&
              startup_jp_eq(&h->bus,0x21e6u,0xbau)) ||
             (h->cpu.sp==0xdeu && theron_v1_startup_4e2c_next_pixel_frame(&h->bus) &&
              startup_jp_eq(&h->bus,0x21dfu,0xceu) &&
              startup_jp_eq(&h->bus,0x21e0u,0xbau) &&
              startup_jp_eq(&h->bus,0x21e1u,0x85u) &&
              startup_jp_eq(&h->bus,0x21e2u,0xbau)))) {
            const TheronV1NativeSceneMainSource *source=&b->game.scene_main_source;
            unsigned off=h->cpu.pc-0xbae5u, cycles=0;
            uint8_t prior=h->cpu.p;
            if (off==3u || off==12u || off==102u || off==111u) {
                if (!theron_v1_native_scene_horizontal_transfer_begin(source,&b->tia,
                        &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (theron_v1_native_scene_horizontal_step(source,&h->bus,&h->cpu,&cycles)
                    !=THERON_NATIVE_MAIN_STEP || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_ba74_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_ba74_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_ba56_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_ba56_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            b->startup_sprite_clip_phase==22u && !b->startup_scene_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_us_sprite_epilogue_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            if (h->cpu.pc==0x4e83u) b->startup_sprite_clip_phase=0u;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-bank sprite restores MPR5 before returning through
         * the JP outline's JMP to the shared mapper return. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            b->startup_sprite_clip_phase==22u &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_jp_c100_return_step(&h->bus,&h->cpu,&cycles) ||
                !cycles) return boundary(b,0);
            if (h->cpu.pc==0x4f0eu) b->startup_sprite_clip_phase=0u;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Resume the bitmap after the row callback. The skip helper and
         * next-row entry retain the same $C1F3 frame. */
        if (b->phase==BOOT_LOADED && (b->startup_far_source.jp || b->startup_low_us_resume) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !b->startup_c100_sprite_active && !b->startup_c7_sprite_active &&
            !b->startup_sprite_far && !t->service_wait && !t->pending_master &&
            (b->startup_sprite_clip_phase==33u || b->startup_sprite_clip_phase==35u ||
             b->startup_sprite_clip_phase==36u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool us=!b->startup_far_source.jp;
            bool scene=us || gr_low_jp_scene_caller_root(&h->bus);
            if (!((us?theron_v1_startup_low_us_4b33_row_resume_frame:scene?gr_low_jp_scene_row_resume_frame:gr_low_jp_row_resume_frame)(&h->bus,&h->cpu,b->startup_sprite_clip_phase)))
                return boundary(b,0);
            if (b->startup_sprite_clip_phase==33u) {
                TheronV1NativeRowResumeResult r=theron_v1_native_scene_row_resume_step(
                    &b->game.scene_row_resume,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_ROW_RESUME_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_ROW_RESUME_SKIP) {
                    if (h->cpu.pc!=0xc597u || h->cpu.sp!=(scene?0xddu:0xe1u)) return boundary(b,0);
                    b->startup_sprite_clip_phase=35u;
                } else if (r==THERON_NATIVE_ROW_RESUME_ROW) {
                    if (h->cpu.pc!=0xc518u || h->cpu.sp!=(scene?0xdfu:0xe3u)) return boundary(b,0);
                    b->startup_sprite_clip_phase=36u;
                } else if (r==THERON_NATIVE_ROW_RESUME_RETURN) {
                    if (h->cpu.pc!=0xc1f4u || h->cpu.sp!=(scene?0xe1u:0xe5u)) return boundary(b,0);
                    b->startup_sprite_clip_phase=25u;
                }
            } else {
                TheronV1NativeBitmapSetupResult r=theron_v1_native_scene_bitmap_setup_step(
                    &b->game.scene_bitmap_setup,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_BITMAP_SETUP_INVALID) return boundary(b,0);
                if (b->startup_sprite_clip_phase==35u && h->cpu.pc==0xc540u)
                    b->startup_sprite_clip_phase=33u;
                else if (r==THERON_NATIVE_BITMAP_SETUP_TILE) {
                    if (b->startup_sprite_clip_phase!=36u ||
                        h->cpu.pc!=0xc522u || h->cpu.sp!=(scene?0xddu:0xe1u)) return boundary(b,0);
                    b->startup_sprite_clip_phase=27u;
                }
            }
            if (!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP row loop can draw another tile or enter the
         * source-owned callback trampoline before resuming the bitmap. */
        if (b->phase==BOOT_LOADED && (b->startup_far_source.jp || b->startup_low_us_resume) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !b->startup_c100_sprite_active && !b->startup_c7_sprite_active &&
            !b->startup_sprite_far && !t->service_wait && !t->pending_master &&
            b->startup_sprite_clip_phase==32u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool us=!b->startup_far_source.jp;
            bool scene=us || gr_low_jp_scene_caller_root(&h->bus);
            if (!((us?theron_v1_startup_low_us_4b33_row_frame:scene?gr_low_jp_scene_row_frame:gr_low_jp_row_frame)(&h->bus,&h->cpu)) ||
                (h->cpu.pc==0xc525u && h->cpu.sp!=(scene?0xddu:0xe1u))) return boundary(b,0);
            TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(
                &b->game.scene_row_call,&h->bus,&h->cpu,&cycles);
            if (r==THERON_NATIVE_ROW_CALL_INVALID || !cycles) return boundary(b,0);
            if (r==THERON_NATIVE_ROW_CALL_TILE) {
                if (h->cpu.pc!=0xc522u || h->cpu.sp!=(scene?0xddu:0xe1u)) return boundary(b,0);
                b->startup_sprite_clip_phase=27u;
            } else if (r==THERON_NATIVE_ROW_CALL_RETURN) {
                if (h->cpu.pc!=0xc52eu || h->cpu.sp!=(scene?0xddu:0xe1u)) return boundary(b,0);
                b->startup_sprite_clip_phase=33u; /* resume bitmap */
            } else if (r==THERON_NATIVE_ROW_CALL_FAR) {
                b->startup_sprite_clip_phase=34u; /* external callee boundary */
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Render the low-JP tile with its saved bitmap frame. The shared
         * workers check the authenticated instructions and clock VDC writes. */
        if (b->phase==BOOT_LOADED && (b->startup_far_source.jp || b->startup_low_us_resume) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !b->startup_c100_sprite_active && !b->startup_c7_sprite_active &&
            !b->startup_sprite_far && !t->service_wait && !t->pending_master &&
            b->startup_sprite_clip_phase>=28u && b->startup_sprite_clip_phase<=31u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool us=!b->startup_far_source.jp;
            bool scene=us || gr_low_jp_scene_caller_root(&h->bus);
            if (!((us?theron_v1_startup_low_us_4b33_render_frame:scene?gr_low_jp_scene_render_frame:gr_low_jp_render_frame)(&h->bus,&h->cpu))) return boundary(b,0);
            switch (b->startup_sprite_clip_phase) {
            case 28: {
                TheronV1NativeTilePlanesResult r=theron_v1_native_scene_tile_planes_step(
                    &b->game.scene_tile_planes,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_PLANES_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_TILE_PLANES_READY) {
                    if (h->cpu.pc!=0xc6b2u) return boundary(b,0);
                    b->startup_sprite_clip_phase=29u;
                }
                break;
            }
            case 29: {
                TheronV1NativeTileAddressResult r=theron_v1_native_scene_tile_address_step(
                    &b->game.scene_tile_address,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_ADDRESS_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_TILE_ADDRESS_TRANSFER) {
                    if (h->cpu.pc!=0xc70du) return boundary(b,0);
                    b->startup_sprite_clip_phase=30u;
                }
                break;
            }
            case 30: {
                TheronV1NativeVdcKernelResult r=theron_v1_native_scene_vdc_kernel_step(
                    &b->game.scene_vdc_kernel,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_VDC_KERNEL_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_VDC_KERNEL_DONE) {
                    if (h->cpu.pc!=0xc71au) return boundary(b,0);
                    b->startup_sprite_clip_phase=31u;
                }
                break;
            }
            case 31: {
                TheronV1NativeTileCursorResult r=theron_v1_native_scene_tile_cursor_step(
                    &b->game.scene_tile_cursor,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_CURSOR_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_TILE_CURSOR_RETURN) {
                    if (h->cpu.pc!=0xc525u || h->cpu.sp!=(scene?0xddu:0xe1u)) return boundary(b,0);
                    b->startup_sprite_clip_phase=32u; /* row-call handoff */
                }
                break;
            }
            }
            if (!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP tile entry retains the saved bitmap pointer and
         * $C1F3 frame across the nested mapper. */
        if (b->phase==BOOT_LOADED && (b->startup_far_source.jp || b->startup_low_us_resume) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !b->startup_c100_sprite_active && !b->startup_c7_sprite_active &&
            !b->startup_sprite_far && !t->service_wait && !t->pending_master &&
            b->startup_sprite_clip_phase==27u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool us=!b->startup_far_source.jp;
            bool scene=us || gr_low_jp_scene_caller_root(&h->bus);
            if (!((us?theron_v1_startup_low_us_4b33_tile_frame:scene?gr_low_jp_scene_tile_frame:gr_low_jp_tile_frame)(&h->bus,&h->cpu))) return boundary(b,0);
            TheronV1NativeTileEntryResult r=theron_v1_native_scene_tile_entry_step(
                &b->game.scene_tile_entry,&h->bus,&h->cpu,&cycles);
            if (r==THERON_NATIVE_TILE_ENTRY_INVALID || !cycles) return boundary(b,0);
            if (r==THERON_NATIVE_TILE_ENTRY_EMPTY || r==THERON_NATIVE_TILE_ENTRY_PLANES) {
                if (h->cpu.pc!=(r==THERON_NATIVE_TILE_ENTRY_EMPTY?0xc612u:0xc64du))
                    return boundary(b,0);
                b->startup_sprite_clip_phase=
                    r==THERON_NATIVE_TILE_ENTRY_EMPTY ? 31u : 28u;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP draw retains $C1F3 and the saved MPR5.
         * The setup calls $C597 and $C567 on two distinct stack depths. */
        if (b->phase==BOOT_LOADED && (b->startup_far_source.jp || b->startup_low_us_resume) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !b->startup_c100_sprite_active && !b->startup_c7_sprite_active &&
            !b->startup_sprite_far && !t->service_wait && !t->pending_master &&
            b->startup_sprite_clip_phase==26u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool us=!b->startup_far_source.jp;
            bool scene=us || gr_low_jp_scene_caller_root(&h->bus);
            if (!((us?theron_v1_startup_low_us_4b33_draw_frame:scene?gr_low_jp_scene_draw_frame:gr_low_jp_draw_frame)(&h->bus,&h->cpu))) return boundary(b,0);
            TheronV1NativeBitmapSetupResult r=theron_v1_native_scene_bitmap_setup_step(
                &b->game.scene_bitmap_setup,&h->bus,&h->cpu,&cycles);
            if (r==THERON_NATIVE_BITMAP_SETUP_INVALID || !cycles) return boundary(b,0);
            if (r==THERON_NATIVE_BITMAP_SETUP_TILE) {
                if (h->cpu.pc!=0xc522u || h->cpu.sp!=(scene?0xddu:0xe1u)) return boundary(b,0);
                b->startup_sprite_clip_phase=27u;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP bitmap uses the common clip bounds and continuation
         * with its own $C1E4 and $4621 frames. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !b->startup_c100_sprite_active && !b->startup_c7_sprite_active &&
            !b->startup_sprite_far && !t->service_wait && !t->pending_master &&
            (b->startup_sprite_clip_phase==23u || b->startup_sprite_clip_phase==24u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool scene=gr_low_jp_scene_clip_root(&h->bus);
            if (b->startup_sprite_clip_phase==23u) {
                if (!gr_low_jp_bounds_frame(&h->bus,&h->cpu)) return boundary(b,0);
                TheronV1NativeClipBoundsResult r=theron_v1_native_scene_clip_bounds_step(
                    &b->game.scene_clip_bounds,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_BOUNDS_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE) {
                    if (h->cpu.pc!=0xc3f8u || h->cpu.sp!=(scene?0xe0u:0xe4u)) return boundary(b,0);
                    b->startup_sprite_clip_phase=24u;
                } else if (r==THERON_NATIVE_CLIP_BOUNDS_RETURN) {
                    if (h->cpu.pc!=0xc1e5u || h->cpu.sp!=(scene?0xe2u:0xe6u)) return boundary(b,0);
                    b->startup_sprite_clip_phase=25u;
                }
            } else {
                if (!gr_low_jp_finish_frame(&h->bus,&h->cpu)) return boundary(b,0);
                TheronV1NativeSceneClipFinishResult r=theron_v1_native_scene_clip_finish_step(
                    &b->game.scene_clip_finish,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_FINISH_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_CLIP_FINISH_REJECT || r==THERON_NATIVE_CLIP_FINISH_DRAW) {
                    if (h->cpu.pc!=0xc1e5u || h->cpu.sp!=(scene?0xe2u:0xe6u)) return boundary(b,0);
                    b->startup_sprite_clip_phase=25u;
                }
            }
            if (!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Resume the bitmap inline caller after clipping. The clear
         * branch returns through the live far resume; the draw branch
         * stops at the $C515 rendering call. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !b->startup_c100_sprite_active && !b->startup_c7_sprite_active &&
            !b->startup_sprite_far && !t->service_wait && !t->pending_master &&
            b->startup_sprite_clip_phase==25u) {
            uint16_t pc=h->cpu.pc;
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            bool scene=gr_low_jp_scene_caller_frame(&h->bus,&h->cpu,
                    b->game.scene_far.clear_pc,b->game.scene_far.resume_pc);
            if (!scene && !gr_low_jp_caller_frame(&h->bus,&h->cpu,
                    b->game.scene_far.clear_pc,b->game.scene_far.resume_pc))
                return boundary(b,0);
            if (pc==0xc1e7u) {
                const uint8_t op[]={0x73,0x90,0x20,0x97,0x28,0x04,0x00};
                if (b->tia.active || !gr_code(&h->bus,pc,op,sizeof op))
                    return boundary(b,0);
                b->tia=(TheronV1NativeLoadedTia){.src=0x2090u,.dst=0x2897u,
                    .mode=3u,.len=4u,.ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u,
                    .cpu=h->cpu,.active=true};
                b->tia.left=17u*b->tia.ratio;
                memcpy(b->tia.mpr,h->bus.mpr,sizeof b->tia.mpr);
                return step_loaded_tia(b,budget);
            }
            TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(
                &b->game.scene_far,&h->bus,&h->cpu,&cycles);
            if (r==THERON_NATIVE_FAR_INVALID || !cycles) return boundary(b,0);
            if (r==THERON_NATIVE_FAR_DRAW) {
                if (h->cpu.pc!=0xc515u || h->cpu.sp!=(scene?0xdfu:0xe3u)) return boundary(b,0);
                b->startup_sprite_clip_phase=26u;
            } else if (r==THERON_NATIVE_FAR_RETURN) {
                if (h->cpu.sp!=(scene?0xe4u:0xe8u)) return boundary(b,0);
                b->startup_sprite_clip_phase=0u; /* inline caller continuation */
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP descriptor and its bank mappers retain the
         * $C1E4 and $4621 frames below the $C3A7 call. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            gr_low_jp_descriptor_frame(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            uint16_t pc=h->cpu.pc;
            if (pc>=0xc200u && pc<0xc240u) {
                TheronV1NativeClipEntryResult r=theron_v1_native_scene_clip_entry_step(
                    &b->game.scene_clip,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_ENTRY_INVALID) return boundary(b,0);
            } else if (pc>=0xc247u && pc<=0xc2beu) {
                TheronV1NativeClipDescriptorResult r=theron_v1_native_scene_clip_descriptor_step(
                    &b->game.scene_clip_descriptor,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_DESCRIPTOR_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_CLIP_DESCRIPTOR_RETURN) {
                    if (h->cpu.pc!=0xc3a8u ||
                        h->cpu.sp!=(gr_low_jp_scene_clip_root(&h->bus)?0xe0u:0xe4u))
                        return boundary(b,0);
                    b->startup_sprite_clip_phase=23u;
                }
            } else {
                if (theron_v1_native_scene_clip_mapper_step(&b->game.scene_clip_mapper,
                    &h->bus,&h->cpu,&cycles)==THERON_NATIVE_CLIP_MAPPER_INVALID)
                    return boundary(b,0);
            }
            if (!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP inline caller retains its own outer frame across
         * the clocked $C39E transfer and the following JSR $C200. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xc39eu || h->cpu.pc==0xc3a5u) &&
            (gr_low_jp_clip_frame(&h->bus,&h->cpu) ||
             gr_low_jp_scene_clip_frame(&h->bus,&h->cpu))) {
            if (h->cpu.pc==0xc39eu) {
                if (!gr_low_jp_clip_begin(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_clip_call(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The $4908 JSR retains saved X above the low-JP far frame.
         * Its inline helper is distinct from the $48A8 mapper. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0xc1dfu || h->cpu.pc==0xc1e2u ||
             (h->cpu.pc>=0x5981u && h->cpu.pc<=0x59a2u)) &&
            theron_v1_startup_low_jp_48_bitmap_frame(&h->bus) &&
            (gr_word(&h->bus,0x21e7u,0x490au) ||
             ((h->cpu.pc==0xc1e2u || (h->cpu.pc>=0x5995u && h->cpu.pc<=0x59a0u)) &&
              gr_word(&h->bus,0x2001u,0x490au)))) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!gr_low_jp_wait_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The low-JP direct bitmap keeps the additional $48FE frame.
         * The qualified call owner validates it before pushing $B95A. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master && h->cpu.pc==0xb959u) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (theron_v1_startup_b959_call(&h->bus,&h->cpu,&cycles) && cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4904u || h->cpu.pc==0x4905u ||
             h->cpu.pc==0x4906u || h->cpu.pc==0x4908u ||
             h->cpu.pc==0x4911u || h->cpu.pc==0x4912u) &&
            theron_v1_startup_low_jp_48_bitmap_frame(&h->bus)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; uint16_t pc=h->cpu.pc;
            if (!gr_low_jp_4904_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            if (pc==0x4912u) {
                b->startup_saved_mpr6=0x6a;
                b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Low-bank JP row pixel writer and its clipping continuation. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_c100_sprite_active &&
            !(b->startup_sprite_clip_phase>=19u && b->startup_sprite_clip_phase<=21u) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (theron_v1_startup_4e2c_pixel_frame(&h->bus) ||
             (theron_v1_startup_low_jp_48_bitmap_frame(&h->bus) && ((h->cpu.pc>=0xb95bu && h->cpu.pc<=0xba49u) || (h->cpu.pc>=0x59a3u && h->cpu.pc<=0x59b6u) || theron_v1_selected_bitmap_tail_owns(&b->startup_bitmap_source,&h->bus,&h->cpu))) ||
             (theron_v1_startup_jp_shape_frame(&h->bus) &&
              (h->cpu.pc==0xb959u || (h->cpu.pc>=0xb9a1u && h->cpu.pc<=0xba49u) ||
               theron_v1_selected_bitmap_tail_owns(&b->startup_bitmap_source,&h->bus,&h->cpu))))) {
            uint16_t pc=h->cpu.pc;
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (pc==0xb959u) {
                if (!theron_v1_startup_b959_call(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if ((pc>=0xb9a1u && pc<=0xb9ccu) || (pc>=0xba05u && pc<=0xba49u)) {
                if (pc==0xb9bcu || pc==0xb9c5u) {
                    if (!theron_v1_selected_pixel_transfer_begin(&b->tia,
                            &b->startup_pixel_source,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_selected_pixel_step(&b->startup_pixel_source,
                        &h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (pc>=0xb9cdu && pc<=0xba04u) {
                if (pc==0xb9f3u || pc==0xb9fcu) {
                    if (!theron_v1_selected_bitmap_transfer_begin(
                            &b->startup_bitmap_source,&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_selected_bitmap_mask_step(&b->startup_bitmap_source,
                        &h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_selected_bitmap_tail_owns(
                    &b->startup_bitmap_source,&h->bus,&h->cpu)) {
                if ((pc==0xb8f8u || pc==0xb90cu || pc==0xb952u) &&
                    theron_v1_startup_b920_row_owns(&h->bus,&h->cpu)) {
                    if (!theron_v1_startup_b920_row_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (pc==0xb985u) {
                    if (!theron_v1_startup_b985_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_selected_bitmap_tail_step(&b->startup_rect_source,
                        &b->startup_bitmap_source,&h->bus,&h->cpu,&cycles)) return boundary(b,0);
                if (h->cpu.pc==0x59a3u) {
                    uint16_t caller=theron_v1_startup_jp_c100_bitmap_caller(&h->bus);
                    if (caller) {
                        if (h->cpu.sp!=0xe4u || h->cpu.a!=6u) return boundary(b,0);
                        b->startup_ba_dispatch=true;
                        b->startup_ba_dispatch_target=(uint16_t)(caller+h->cpu.a);
                    }
                }
            }
            if (cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (theron_v1_startup_b8c3_rect_owns(&h->bus,&h->cpu)) {
                if (!theron_v1_startup_b8c3_rect_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_startup_b920_row_owns(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb8f8u || h->cpu.pc==0xb90cu || h->cpu.pc==0xb952u) {
                    if (!theron_v1_startup_b920_row_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_startup_b920_row_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_startup_b985_owns(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb985u) {
                    if (!theron_v1_startup_b985_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_startup_b985_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            }
            if (cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->cpu.pc>=0xb8c3u && h->cpu.pc<=0xb8deu &&
            gr_low_jp_scene_caller_root(&h->bus) &&
            gr_word(&h->bus,0x21e3u,0x4b58u) &&
            gr_word(&h->bus,0x21e1u,0xb945u) &&
            theron_v1_startup_b8c3_rect_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_b8c3_rect_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The threshold bitmap retains $4BF7/$4C4E above $4B6E. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; bool owned=false;
            if (gr_low_jp_scene_alt_draw_bitmap_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb920u) {
                    if (!gr_low_jp_scene_alt_draw_bitmap_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_alt_draw_bitmap_call(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_alt_draw_inline_frame(&h->bus,&h->cpu)) {
                owned=gr_low_jp_scene_alt_draw_inline_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_alt_draw_b92a_frame(&h->bus,&h->cpu)) {
                owned=gr_low_jp_scene_alt_draw_b92a_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_alt_draw_rect_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb985u) {
                    if (!gr_low_jp_scene_alt_draw_empty_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_alt_draw_rect_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_alt_draw_row_prefix_frame(&h->bus,&h->cpu)) {
                owned=gr_low_jp_scene_alt_draw_row_prefix_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_alt_draw_row_loop_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb8f8u || h->cpu.pc==0xb90cu) {
                    if (!gr_low_jp_scene_alt_draw_row_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_alt_draw_row_loop_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_alt_draw_row_return_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb952u) {
                    if (!gr_low_jp_scene_alt_draw_row_return_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_alt_draw_row_return_step(&h->bus,&h->cpu,&cycles);
            } else if (theron_v1_selected_pixel_low_jp_draw_shift(&h->bus)==1u &&
                ((h->cpu.pc>=0xb9a1u && h->cpu.pc<=0xb9ccu && h->cpu.sp==0xdeu) ||
                 (h->cpu.pc>=0xba05u && h->cpu.pc<=0xba49u && h->cpu.sp==0xdcu))) {
                if (h->cpu.pc==0xb9bcu || h->cpu.pc==0xb9c5u) {
                    if (!theron_v1_selected_pixel_transfer_begin(&b->tia,&b->startup_pixel_source,
                            &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=theron_v1_selected_pixel_step(&b->startup_pixel_source,
                    &h->bus,&h->cpu,&cycles);
            } else if (h->cpu.pc>=0xb9cdu && h->cpu.pc<=0xba04u &&
                h->cpu.sp==0xdeu && theron_v1_selected_pixel_low_jp_draw_shift(&h->bus)==1u) {
                if (h->cpu.pc==0xb9f3u || h->cpu.pc==0xb9fcu) {
                    if (!theron_v1_selected_bitmap_transfer_begin(&b->startup_bitmap_source,
                            &b->tia,&h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=theron_v1_selected_bitmap_mask_step(&b->startup_bitmap_source,
                    &h->bus,&h->cpu,&cycles);
            }
            if (owned && cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The scene's direct bitmap call retains $4B58 above $4621. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0; uint8_t prior=h->cpu.p; bool owned=false;
            if (gr_low_jp_scene_bitmap_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb920u) {
                    if (!gr_low_jp_scene_bitmap_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_bitmap_call(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_bitmap_inline_frame(&h->bus,&h->cpu)) {
                owned=gr_low_jp_scene_bitmap_inline_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_bitmap_b92a_frame(&h->bus,&h->cpu)) {
                owned=gr_low_jp_scene_bitmap_b92a_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_bitmap_rect_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb985u) {
                    if (!gr_low_jp_scene_bitmap_empty_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_bitmap_rect_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_bitmap_row_prefix_frame(&h->bus,&h->cpu)) {
                owned=gr_low_jp_scene_bitmap_row_prefix_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_bitmap_row_loop_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb8f8u || h->cpu.pc==0xb90cu) {
                    if (!gr_low_jp_scene_bitmap_row_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_bitmap_row_loop_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_bitmap_row_return_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb952u) {
                    if (!gr_low_jp_scene_bitmap_row_return_tii(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_bitmap_row_return_step(&h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_bitmap_pixel_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb9bcu || h->cpu.pc==0xb9c5u) {
                    if (!gr_low_jp_scene_bitmap_pixel_transfer(&b->tia,&b->startup_pixel_source,
                            &h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_bitmap_pixel_step(&b->startup_pixel_source,
                    &h->bus,&h->cpu,&cycles);
            } else if (gr_low_jp_scene_bitmap_mask_frame(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb9f3u || h->cpu.pc==0xb9fcu) {
                    if (!gr_low_jp_scene_bitmap_mask_transfer(&b->startup_bitmap_source,
                            &b->tia,&h->bus,&h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                owned=gr_low_jp_scene_bitmap_mask_step(&b->startup_bitmap_source,
                    &h->bus,&h->cpu,&cycles);
            }
            if (owned && cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* JP selected low-bank bitmap under the $DA22 far frame. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (theron_v1_startup_b920_owns(&h->bus,&h->cpu)) {
                if (h->cpu.pc==0xb920u) {
                    if (!theron_v1_startup_b920_begin(&b->tia,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_startup_b920_call(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_startup_b920_inline_owns(&h->bus,&h->cpu)) {
                if (!theron_v1_startup_b920_inline_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            } else if (theron_v1_startup_b92a_owns(&h->bus,&h->cpu)) {
                if (!theron_v1_startup_b92a_step(&h->bus,&h->cpu,&cycles)) return boundary(b,0);
            }
            if (cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The low-bank US bitmap call has its own gateway frame.
         * Its block transfer uses the shared device clock. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_bitmap_owns(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xb9a3u) {
                if (!theron_v1_startup_4e44_bitmap_begin(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4e44_bitmap_call(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* $4E44/$4E4E select a bitmap call under the low-bank
         * $DA35 gateway frame. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u &&
            (h->cpu.pc==0x4e44u || h->cpu.pc==0x4e4eu ||
             h->cpu.pc==0x4e50u || h->cpu.pc==0x4e52u ||
             (h->cpu.pc>=0x48aeu && h->cpu.pc<=0x48b3u) ||
             (h->cpu.pc>=0x4501u && h->cpu.pc<=0x450au))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (theron_v1_startup_4e44_step(&h->bus,&h->cpu,&cycles) && cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The low-bank target of $DA35 retains its $4627/$6A
         * gateway frame while executing through the mapper return. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u &&
            ((h->cpu.pc>=0x4e31u && h->cpu.pc<=0x4e42u) ||
             (h->cpu.pc>=0x450bu && h->cpu.pc<=0x4514u))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (theron_v1_startup_4e31_step(&h->bus,&h->cpu,&cycles) && cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.pc==0x4e75u || h->cpu.pc==0x4e77u ||
             h->cpu.pc==0x4e79u || h->cpu.pc==0x4e7bu ||
             h->cpu.pc==0x4e81u || h->cpu.pc==0x4e83u || h->cpu.pc==0x4e85u ||
             h->cpu.pc==0x4e9eu || h->cpu.pc==0x4ea0u || h->cpu.pc==0x4ea2u || h->cpu.pc==0x4ea4u ||
             h->cpu.pc==0x4eb4u || h->cpu.pc==0x4eb6u || h->cpu.pc==0x4eb9u ||
             h->cpu.pc==0x4ebcu || h->cpu.pc==0x4ebeu || h->cpu.pc==0x4ec1u ||
             ((h->cpu.pc==0x4ec3u || h->cpu.pc==0x4ec5u ||
               h->cpu.pc==0x4ec8u || h->cpu.pc==0x4ecau ||
               h->cpu.pc==0x4eccu || h->cpu.pc==0x4ecfu ||
               h->cpu.pc==0x4ed1u || h->cpu.pc==0x4ed4u ||
               h->cpu.pc==0x4ed7u || h->cpu.pc==0x4ed9u ||
               h->cpu.pc==0x4edbu || h->cpu.pc==0x4eddu ||
               h->cpu.pc==0x4ee0u || h->cpu.pc==0x4ee3u ||
               h->cpu.pc==0x4ee5u || h->cpu.pc==0x4ee7u ||
               h->cpu.pc==0x4ee9u || h->cpu.pc==0x4eecu ||
               h->cpu.pc==0x4eefu || h->cpu.pc==0x4ef1u ||
               h->cpu.pc==0x4ef3u || h->cpu.pc==0x4ef6u ||
               h->cpu.pc==0x4ef8u || h->cpu.pc==0x4efau ||
               h->cpu.pc==0x4efcu || h->cpu.pc==0x4efeu ||
               h->cpu.pc==0x4f00u || h->cpu.pc==0x4f03u ||
               h->cpu.pc==0x4f06u || h->cpu.pc==0x4f0eu ||
               h->cpu.pc==0x4f10u) &&
              theron_v1_startup_jp_shape_frame(&h->bus)) ||
             (theron_v1_startup_jp_shape_frame(&h->bus) &&
              ((h->cpu.pc>=0x4f11u && h->cpu.pc<=0x4f2bu) ||
               h->cpu.pc==0x4f33u || h->cpu.pc==0x4f3bu ||
               (h->cpu.pc>=0x59a3u && h->cpu.pc<=0x59b6u) ||
               h->cpu.pc==0x48a8u || h->cpu.pc==0x48aau || h->cpu.pc==0x48adu ||
               (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u))))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_jp_post_outline_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Resume the JP caller after the first outline dispatch. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            (h->cpu.sp==0xe9u || h->cpu.sp==0xe5u) &&
            (h->cpu.pc==0x4e5fu || h->cpu.pc==0x4e61u ||
             h->cpu.pc==0x4e63u || h->cpu.pc==0x4e64u ||
             h->cpu.pc==0x4e67u || h->cpu.pc==0x4e69u ||
             h->cpu.pc==0x4e6bu || h->cpu.pc==0x4e73u)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_jp_outline_next_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second outline's reverse trampoline restores the original
         * $DAE8 caller after $D9C3 consumes its synthetic return. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            h->bus.mpr[6]==0x6au && h->cpu.sp==0xecu &&
            h->cpu.pc>=0x4578u && h->cpu.pc<=0x459eu &&
            startup_jp_stack_word(&h->bus,0x21ed,0xdae8u) &&
            startup_jp_stack_word(&h->bus,0x21f9,0x4621u) &&
            startup_jp_eq(&h->bus,0x21fb,0x69u) &&
            startup_jp_stack_word(&h->bus,0x21fc,0x4204u)) {
            unsigned cycles=0; uint8_t prior=h->cpu.p;
            if (!theron_v1_native_game_command_reference_restore_step(
                    &h->bus,&h->cpu,true,&cycles) || !cycles) return boundary(b,0);
            if (h->cpu.pc==0xdae9u) b->startup_low_jp_resume=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second outline far call retains an additional $DAE8
         * return below the inline gateway's fixed $4577 frame. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au &&
            h->cpu.sp==0xeau &&
            (h->cpu.pc==0xd9bau || h->cpu.pc==0xd9bcu ||
             h->cpu.pc==0xd9c1u || h->cpu.pc==0xd9c3u)) {
            static const uint8_t frame[]={0x77,0x45,0xe8,0xda,0x77,0x45,0x5c,0xce,
                0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
            const uint8_t code[]={0xa9,4,0x20,0xdd,0x45,0x2c,0x0e,0xa6,0xbb,0x60};
            if (h->bus.mpr[0]!=0xff || h->bus.mpr[1]!=0xf8 ||
                h->bus.mpr[3]<0x68u || h->bus.mpr[3]>0x87u || h->bus.mpr[5]!=0x70 ||
                h->bus.mpr[7]!=0 || !startup_jp_eq(&h->bus,0x4036,0x4a))
                return boundary(b,0);
            for(unsigned i=0;i<sizeof frame;i++)
                if(!startup_jp_eq(&h->bus,(uint16_t)(0x21ebu+i),frame[i])) return boundary(b,0);
            for(unsigned i=0;i<sizeof code;i++)
                if(!startup_jp_eq(&h->bus,(uint16_t)(0xd9bau+i),code[i])) return boundary(b,0);
            if(h->cpu.pc==0xd9bcu) {
                b->startup_phase=START_FAR;
                if(!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            uint8_t prior=h->cpu.p; unsigned cycles;
            if(h->cpu.pc==0xd9bau) {
                h->cpu.a=4; h->cpu.p=(uint8_t)(h->cpu.p&~0x82u);
                h->cpu.pc+=2; cycles=2;
            } else if(h->cpu.pc==0xd9c1u) {
                h->cpu.x=startup_read(&((StartupBus){&h->bus,false}),0x20bb);
                h->cpu.p=(uint8_t)((h->cpu.p&~0x82u)|(h->cpu.x&0x80u)|(h->cpu.x?0:2));
                h->cpu.pc+=2; cycles=4;
            } else {
                h->cpu.pc=0x4578u; h->cpu.sp+=2; cycles=7;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* JP selected $CE5A uses the same inline gateway with a
         * region-specific low-bank descriptor. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u &&
            ((h->cpu.pc>=0x4e3bu && h->cpu.pc<=0x4e4du) ||
             h->cpu.pc==0x4e55u || h->cpu.pc==0x4e57u || h->cpu.pc==0x4e7eu ||
             (h->cpu.pc>=0x48a8u && h->cpu.pc<=0x48adu) ||
             (h->cpu.pc>=0x44fbu && h->cpu.pc<=0x4504u))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (theron_v1_startup_4e3b_step(&h->bus,&h->cpu,&cycles) && cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u &&
            ((h->cpu.pc>=0x4e2cu && h->cpu.pc<=0x4e3bu) ||
             (h->cpu.pc>=0x4505u && h->cpu.pc<=0x450eu))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (theron_v1_startup_4e2c_step(&h->bus,&h->cpu,&cycles) && cycles) {
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            (h->cpu.pc==0xda22u || h->cpu.pc==0xda2fu) &&
            startup_jp_direct_frame(&h->bus,h->cpu.sp)) {
            b->startup_phase=START_FAR;
            if (!step_startup_scene(b,&q)) return boundary(b,0);
            return q;
        }
        /* US selected $CE6D calls $DA0E directly. Its inline gateway
         * retains the $457D return above the selected scene frame. */
        if (b->phase==BOOT_LOADED && !b->startup_scene_active &&
            !b->borrowed_game_irq && !b->startup_far_source.jp &&
            ((h->cpu.pc>=0xda1eu && h->cpu.pc<=0xda35u &&
              theron_v1_startup_5d50_direct_frame(&h->bus,h->cpu.sp,0,false)) ||
             (h->cpu.pc>=0x5b99u && h->cpu.pc<=0x5ba4u &&
              theron_v1_startup_5d50_direct_frame(&h->bus,h->cpu.sp,2,false)))) {
            if (h->cpu.pc==0xda35u) {
                /* The next JSR enters the timed far gateway before its
                 * instruction executes. */
                b->startup_phase=START_FAR;
                if (!step_startup_scene(b,&q)) return boundary(b,0);
                return q;
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_5d50_target_step(&h->bus,&h->cpu,&cycles,false) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Selected scene bit setter, called after the inline gateway. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au &&
            h->cpu.sp==0xf0u &&
            (h->cpu.pc==(b->startup_far_source.jp?0x5ba3u:0x5ba5u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x5ba6u:0x5ba8u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x5ba9u:0x5babu))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_cf3a_step(&h->bus,&h->cpu,&cycles,
                    b->startup_far_source.jp) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Resume the selected scene after the inline-bank gateway. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au &&
            h->cpu.sp==0xf2u &&
            /* The far owner must execute this JSR and its inline descriptor.
             * Leave the pre-call state for step_startup_scene. */
            h->cpu.pc!=(b->startup_far_source.jp?0xd839u:0xd84cu) &&
            theron_v1_startup_reference_scene_entry_pc(
                h->cpu.pc,b->startup_far_source.jp)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_reference_scene_entry_step(
                    &h->bus,&h->cpu,&cycles,b->startup_far_source.jp) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The alternate selected tail invokes the shared type helper.
         * Its caller is in bank $6A, with the selected gateway frame below
         * the raw JSR return. The general scene helper owns the instructions. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au &&
            h->cpu.sp==0xf4u &&
            h->cpu.pc>=(b->startup_far_source.jp?0x510cu:0x5111u) &&
            h->cpu.pc<=(b->startup_far_source.jp?0x5112u:0x5117u)) {
            bool jp=b->startup_far_source.jp;
            uint16_t tail=jp?0xcbcbu:0xcbdeu;
            uint16_t expected[]={ (uint16_t)(tail+14u),jp?0x4577u:0x457du,
                jp?0x4621u:0x4627u,0x4204u,0x403fu };
            const unsigned offsets[]={1u,3u,5u,8u,10u};
            uint8_t lo,hi;
            for (unsigned i=0;i<sizeof expected/sizeof expected[0];i++) {
                if (!theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,offsets[i]),&lo) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,offsets[i]+1u),&hi) ||
                    (unsigned)(lo|((unsigned)hi<<8))!=
                      (i==3u?(jp?0x4204u:0x4207u):expected[i])) {
                    /* Only claim this owner for its own raw return. */
                    if (i==0u) goto other_type_owner;
                    return boundary(b,0);
                }
            }
            if (!theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,7u),&lo) ||
                lo!=0x69u || !b->game.scene_tile_helper.tag) return boundary(b,0);
            {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles ||
                    (r==THERON_NATIVE_TILE_HELPER_TYPE_RETURN &&
                     (h->cpu.pc!=tail+15u || h->cpu.sp!=0xf6u))) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        other_type_owner:
        /* Recheck the selected slot before entering the projection gateway. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au &&
            theron_v1_startup_reference_selected_pc(h->cpu.pc,b->startup_far_source.jp)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            bool jp=b->startup_far_source.jp;
            uint16_t pointer_call=jp?0xcbdeu:0xcbf1u;
            bool start_pointer=h->cpu.pc==pointer_call;
            if (start_pointer && !b->game.scene_tile_helper.tag) return boundary(b,0);
            if (!theron_v1_startup_reference_selected_step(
                    &h->bus,&h->cpu,&cycles,jp) || !cycles)
                return boundary(b,0);
            if (start_pointer) b->startup_reference_pointer_active=true;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected scene entry searches the source slot table. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, index=jp?0x5b8du:0x5b8fu;
            uint16_t occupancy=jp?0xcb8au:0xcb9du;
            bool dispatch=h->cpu.sp==0xf6u &&
                theron_v1_startup_reference_dispatch_pc(pc,jp);
            bool index_call=(h->cpu.sp==0xf2u || h->cpu.sp==0xf0u) &&
                pc>=index && pc<=index+9u;
            bool occupancy_call=h->cpu.sp==0xf4u && pc>=occupancy && pc<=occupancy+15u;
            if (dispatch || index_call || occupancy_call) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                bool ok=dispatch ?
                    theron_v1_startup_reference_dispatch_step(&h->bus,&h->cpu,&cycles,jp) :
                    index_call ? theron_v1_native_startup_index_step(&h->bus,&h->cpu,&cycles,jp) :
                    theron_v1_native_startup_reference_occupancy_step(&h->bus,&h->cpu,&cycles,jp);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The equal-type path projects its actor descriptor, then selects
         * a table entry and remaps bank $03 before the indirect jump. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, base=jp?0xcc32u:0xcc45u;
            bool child=theron_v1_startup_reference_project_frame(&h->bus,&h->cpu,jp);
            bool caller=h->cpu.sp==0xf6u && pc>=base+35u && pc<=base+77u;
            if (child || caller) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                bool ok;
                if (child) {
                    TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                        &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                    ok=r==THERON_NATIVE_TILE_HELPER_STEP;
                } else ok=theron_v1_startup_reference_project_step(&h->bus,&h->cpu,&cycles,jp);
                if (!ok || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The selected reference calls the shared pointer helper. Keep its
         * nested builder instructions under the tile owner until its RTS. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au) {
            bool jp=b->startup_far_source.jp;
            uint16_t at=jp?0xcc95u:0xcca8u;
            if (b->startup_reference_pointer_active) {
                if (h->cpu.pc==(jp?0x5179u:0x517eu)) {
                    /* Both selected pointer callers retain the same gateway
                     * frame. Verify the raw JSR return before entering the
                     * shared pointer helper. */
                    uint16_t tail=jp?0xcbcbu:0xcbdeu;
                    uint16_t words[]={ (uint16_t)(tail+21u),
                        jp?0x4577u:0x457du,jp?0x4621u:0x4627u,
                        jp?0x4204u:0x4207u,0x403fu };
                    unsigned offsets[]={1u,3u,5u,8u,10u};
                    uint8_t lo,hi;
                    if (h->cpu.sp!=0xf4u) return boundary(b,0);
                    for (unsigned i=0;i<5u;i++) {
                        if (!theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,offsets[i]),&lo) ||
                            !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,offsets[i]+1u),&hi))
                            return boundary(b,0);
                        uint16_t w=(uint16_t)(lo|((uint16_t)hi<<8));
                        if (w!=words[i] && !(i==0u && w==(uint16_t)(at+2u)))
                            return boundary(b,0);
                    }
                    if (!theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,7u),&lo) || lo!=0x69u)
                        return boundary(b,0);
                }
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles)
                    return boundary(b,0);
                if (r==THERON_NATIVE_TILE_HELPER_POINTER_RETURN) {
                    uint16_t tail_resume=jp?0xcbe1u:0xcbf4u;
                    if ((h->cpu.pc!=at+3u && h->cpu.pc!=tail_resume) ||
                        h->cpu.sp!=0xf6u) return boundary(b,0);
                    b->startup_reference_pointer_active=false;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.sp==0xf6u && (h->cpu.pc==at || h->cpu.pc==at+3u)) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                bool call=h->cpu.pc==at;
                if (!b->game.scene_tile_helper.tag ||
                    !theron_v1_startup_reference_pointer_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                if (call) b->startup_reference_pointer_active=true;
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The reference tail calls $53EF/$53F1 with the play-bank
         * frame still live. The source tile helper owns the nested item
         * instructions, while this bridge retains the caller context. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc;
            uint16_t entry=jp?0x53efu:0x53f1u;
            if (!b->startup_reference_item_active &&
                (pc==entry || pc==(jp?0x5434u:0x5436u)) && h->cpu.sp==0xecu) {
                if (!b->game.scene_scan_enabled || !b->game.scene_reference_enabled ||
                    !b->game.scene_tile_helper.tag || b->game.faulted ||
                    !theron_v1_startup_5be4_child_frame(&h->bus,&h->cpu,jp))
                    return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (!b->startup_reference_item_active && pc==entry && h->cpu.sp==0xf4u) {
                const uint8_t frame[]={jp?0x54u:0x67u,0xccu,
                    jp?0x77u:0x7du,0x45u,jp?0x21u:0x27u,0x46u,0x69u,
                    jp?0x04u:0x07u,0x42u,0x3fu,0x40u};
                bool ok=b->game.scene_scan_enabled && b->game.scene_reference_enabled &&
                    b->game.scene_tile_helper.tag && !b->game.faulted;
                uint8_t v;
                for (unsigned i=0;ok && i<sizeof frame;i++)
                    ok=theron_v1_scene_cold_bus_read(&h->bus,
                        startup_stack(h->cpu.sp,i+1u),&v) && v==frame[i];
                if (!ok) return boundary(b,0);
                b->startup_reference_item_active=true;
            }
            if (b->startup_reference_item_active) {
                uint8_t p=h->cpu.p;
                unsigned cycles=0;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles)
                    return boundary(b,0);
                if ((h->cpu.pc==(jp?0xcc55u:0xcc68u) && h->cpu.sp==0xf6u) ||
                    (h->cpu.sp==0xeeu &&
                     (h->cpu.pc==(jp?0x5bd5u:0x5bd7u) ||
                      h->cpu.pc==(jp?0x5bdcu:0x5bdeu))))
                    b->startup_reference_item_active=false;
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* Resume the startup reference caller after its timed scene
         * reference returns. The short type routine has a different
         * return frame from the general scene type owner. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_target_far && !b->startup_nested_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, base=jp?0xcc32u:0xcc45u;
            uint16_t type=jp?0x510cu:0x5111u;
            uint8_t lo,hi;
            uint16_t facing=jp?0x5104u:0x5109u;
            bool type_call=h->cpu.sp==0xf4u && pc>=type && pc<type+7u &&
                theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,1u),&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,2u),&hi) &&
                (unsigned)(lo|((unsigned)hi<<8))==base+18u;
            bool facing_call=h->cpu.sp==0xf4u && pc>=facing && pc<facing+8u &&
                theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,1u),&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,2u),&hi) &&
                (unsigned)(lo|((unsigned)hi<<8))==base+27u;
            uint16_t exit_pc=jp?0xcc9au:0xccadu;
            if ((h->cpu.sp==0xf6u && ((pc>=base && pc<=base+32u) ||
                 (pc>=exit_pc && pc<=exit_pc+16u))) || type_call || facing_call) {
                unsigned cycles=0;
                uint8_t p=h->cpu.p;
                if (!theron_v1_startup_reference_tail_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_deep_far &&
            !b->startup_nested_far && !b->startup_scene_active && !b->borrowed_game_irq &&
            h->cpu.pc==(b->startup_far_source.jp?0x4fc2u:0x4fc7u) &&
            h->bus.mpr[6]==0x6eu) {
            TheronV1NativeGameTimed *g=&b->game;
            bool jp=b->startup_far_source.jp;
            uint8_t lo,hi;
            bool ok=h->cpu.sp==0xe4u && g->bound && !g->faulted &&
                g->scene_chain_enabled && g->scene_reference_enabled &&
                !g->irq.entered && !g->scene_main_active && !g->scene_main_waiting &&
                !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                !g->scene_prelude_call && !g->scene_prelude_remaining &&
                !g->colors_active && !g->colors_remaining && !t->service_wait &&
                !t->pending_master &&
                theron_v1_native_game_command_slot_frame(&h->bus,jp) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21e5u,&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21e6u,&hi) &&
                lo==0xd9u && hi==0xcau;
            if (!ok) return boundary(b,0);
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_command_square_active=true;
            b->startup_scene_game.scene_phase=36;
            b->startup_scene_game.previous_p=b->previous;
            b->startup_scene_sp=0xe6u;
            b->startup_scene_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The full-slot type branch calls the shared builder or pointer.
         * Borrow their timed scene phases with the selected-slot frame. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_nested_far && !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au && h->cpu.sp==0xf0u &&
            (h->cpu.pc==(b->startup_far_source.jp?0x5142u:0x5147u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x5179u:0x517eu))) {
            TheronV1NativeGameTimed *g=&b->game;
            bool jp=b->startup_far_source.jp;
            bool builder=h->cpu.pc==(jp?0x5142u:0x5147u);
            uint16_t full=jp?0xcdc8u:0xcddbu;
            uint16_t call=(uint16_t)(full+(builder?26u:39u));
            uint8_t lo,hi,op;
            bool ok=g->bound && !g->faulted && g->scene_reference_enabled &&
                g->scene_chain_enabled && !g->irq.entered &&
                !g->scene_main_active && !g->scene_main_waiting &&
                !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                !g->scene_prelude_call && !g->scene_prelude_remaining &&
                !g->colors_active && !g->colors_remaining && !t->service_wait &&
                !t->pending_master &&
                theron_v1_native_game_command_reference_exit_frame(&h->bus,jp) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21f3u,&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21f4u,&hi) &&
                (unsigned)(lo|((unsigned)hi<<8))==(jp?0x4577u:0x457du) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21f1u,&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21f2u,&hi) &&
                (unsigned)(lo|((unsigned)hi<<8))==(unsigned)(call+2u) &&
                theron_v1_scene_cold_bus_read(&h->bus,call,&op) && op==0x20 &&
                theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(call+1u),&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(call+2u),&hi) &&
                (unsigned)(lo|((unsigned)hi<<8))==h->cpu.pc;
            if (!ok) return boundary(b,0);
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_prelude_call=false;
            b->startup_scene_game.scene_prelude_active=false;
            b->startup_scene_game.scene_phase=builder?55u:54u;
            b->startup_scene_game.previous_p=b->previous;
            b->startup_scene_sp=0xf2u;
            b->startup_scene_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* A full selected-slot scan calls the same projector with a
         * different JSR frame from the neighbor and square paths. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_nested_far && !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au && h->cpu.sp==0xf0u &&
            h->cpu.pc==(b->startup_far_source.jp?0x5034u:0x5039u)) {
            TheronV1NativeGameTimed *g=&b->game;
            bool jp=b->startup_far_source.jp;
            uint16_t call=jp?0xcdccu:0xcddfu, raw=jp?0xcdceu:0xcde1u;
            uint8_t lo,hi,op;
            bool ok=g->bound && !g->faulted && g->scene_reference_enabled &&
                g->scene_chain_enabled && !g->irq.entered &&
                !g->scene_main_active && !g->scene_main_waiting &&
                !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                !g->scene_prelude_call && !g->scene_prelude_remaining &&
                !g->colors_active && !g->colors_remaining && !t->service_wait &&
                !t->pending_master &&
                theron_v1_native_game_command_reference_exit_frame(&h->bus,jp) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21f3u,&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21f4u,&hi) &&
                (unsigned)(lo|((unsigned)hi<<8))==(jp?0x4577u:0x457du) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21f1u,&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21f2u,&hi) &&
                (unsigned)(lo|((unsigned)hi<<8))==raw &&
                theron_v1_scene_cold_bus_read(&h->bus,call,&op) && op==0x20 &&
                theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(call+1u),&lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(call+2u),&hi) &&
                (unsigned)(lo|((unsigned)hi<<8))==(jp?0x5034u:0x5039u);
            if (!ok) return boundary(b,0);
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_prelude_call=false;
            b->startup_scene_game.scene_prelude_active=false;
            b->startup_scene_game.scene_phase=36;
            b->startup_scene_game.previous_p=b->previous;
            b->startup_scene_sp=0xf2u;
            b->startup_scene_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_nested_far && !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x6au && h->cpu.sp==0xf4u) {
            TheronV1NativeGameTimed *g=&b->game;
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc;
            unsigned phase=pc==(jp?0x5034u:0x5039u)?36u:
                pc==(jp?0x510cu:0x5111u)?43u:pc==(jp?0x5179u:0x517eu)?54u:0u;
            if (phase) {
                /* The same reference service is called by the startup
                 * neighbor path after $50AF/$50B4 returns. */
                uint8_t vtmp;
                bool neighbor_call=
                    theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,1),&vtmp) &&
                    vtmp==(jp?0x31u:0x44u);
                uint16_t raw=phase==36u?(neighbor_call?(jp?0xcc31u:0xcc44u):(jp?0xcbcau:0xcbddu)):
                    phase==43u?(jp?0xcbd9u:0xcbecu):(jp?0xcbe0u:0xcbf3u);
                uint8_t v;
                const uint8_t frame[]={(uint8_t)raw,(uint8_t)(raw>>8),
                    jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
                    jp?0x04:0x07,0x42,0x3f,0x40};
                bool ok=g->bound && !g->faulted && g->scene_reference_enabled &&
                    !g->irq.entered && !g->scene_main_active && !g->scene_main_waiting &&
                    !g->scene_init_active && !g->scene_phase && !g->scene_prelude_active &&
                    !g->scene_prelude_call && !g->scene_prelude_remaining &&
                    !g->colors_active && !g->colors_remaining && !t->service_wait &&
                    !t->pending_master;
                for (unsigned i=0;ok && i<sizeof frame;i++)
                    ok=theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,i+1u),&v) &&
                        v==frame[i];
                if (!ok) return boundary(b,0);
                b->startup_scene_game=*g;
                b->startup_scene_game.service_pending=false;
                b->startup_scene_game.display_done=false;
                b->startup_scene_game.palette_done=false;
                b->startup_scene_game.scene_prelude_call=false;
                b->startup_scene_game.scene_prelude_active=false;
                b->startup_scene_game.scene_phase=phase;
                b->startup_scene_game.previous_p=b->previous;
                b->startup_scene_sp=(uint8_t)(h->cpu.sp+2u);
                b->startup_scene_active=true;
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && h->cpu.pc==0x4167u &&
            !b->borrowed_game_irq && !b->startup_scene_active) {
            /* $4167 uses the same far dispatcher as the scene renderer, but
             * has a startup caller and live MPR5. Do not disturb the
             * foreground game owner while borrowing its scene machinery. */
            TheronV1NativeGameTimed *g=&b->game;
            bool ok=g->bound && !g->faulted && g->scene_far_enabled &&
                g->scene_clip_chain_enabled && g->scene_bitmap_chain_enabled &&
                !g->irq.entered && !g->raster.active && !g->palette.active &&
                !g->display_call.active && !g->display_tail.active &&
                !g->sprite.active && !g->pad_active && !g->joy_active &&
                !g->map.active && !g->direction.active && !g->irq_return.active &&
                !g->scene_main_active && !g->scene_main_waiting && !g->scene_init_active &&
                !g->scene_phase && !g->scene_prelude_active && !g->scene_prelude_call &&
                !g->colors_active && !g->scene_prelude_remaining && !g->colors_remaining &&
                !t->pending_master && !t->service_wait &&
                h->bus.mpr[0]==0xffu && h->bus.mpr[1]==0xf8u &&
                h->bus.mpr[2]==0x68u && h->bus.mpr[6]==0x69u;
            uint8_t v;
            const uint8_t frame[]={b->startup_far_source.jp?0xe8u:0xebu,0x41,0x3f,0x40};
            for (unsigned i=0;ok && i<sizeof frame;i++)
                ok=theron_v1_scene_cold_bus_read(&h->bus,
                    (uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u+i)),&v) && v==frame[i];
            for (unsigned i=0;ok && i<sizeof g->scene_far.startup_caller;i++)
                ok=theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x4167u+i),&v) &&
                    v==g->scene_far.startup_caller[i];
            if (!ok) {
                if (b->trace_enabled)
                    fprintf(stderr,"WORLD startup scene admission pc=4167 bound=%u fault=%u "
                        "far=%u clip=%u bitmap=%u irq=%u scene=%u main=%u wait=%u init=%u "
                        "prelude=%u call=%u debt=%llu colors=%u service=%u pending=%llu\n",
                        g->bound,g->faulted,g->scene_far_enabled,g->scene_clip_chain_enabled,
                        g->scene_bitmap_chain_enabled,g->irq.entered,g->scene_phase,
                        g->scene_main_active,g->scene_main_waiting,g->scene_init_active,
                        g->scene_prelude_active,g->scene_prelude_call,
                        (unsigned long long)g->scene_prelude_remaining,g->colors_active,
                        g->service_pending,(unsigned long long)t->pending_master);
                return boundary(b,0);
            }
            /* The foreground game owner can be suspended at a serviced
             * handoff. Its service flag belongs to that owner alone. */
            b->startup_scene_game=*g;
            b->startup_scene_game.service_pending=false;
            b->startup_scene_game.display_done=false;
            b->startup_scene_game.palette_done=false;
            b->startup_scene_game.scene_prelude_call=false;
            b->startup_scene_game.scene_prelude_active=false;
            b->startup_scene_game.scene_phase=11;
            b->startup_scene_game.previous_p=b->previous;
            b->startup_scene_sp=h->cpu.sp;
            b->startup_scene_active=true;
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Selected bitmap edge masks and source VDC upload. The block
         * transfers remain in flight across frames and cannot take IRQs. */
        uint8_t mask_glyph_sp=0;
        bool mask_glyph=b->startup_far_source.jp &&
            theron_v1_selected_bitmap_glyph_frame(&h->bus,true,&mask_glyph_sp);
        if (b->phase==BOOT_LOADED && (b->startup_play_far || mask_glyph) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[5]==0x70u && (h->bus.mpr[6]==0x6bu || mask_glyph) &&
            h->cpu.pc>=(b->startup_far_source.jp?0xb9cdu:0xba50u) &&
            h->cpu.pc<=(b->startup_far_source.jp?0xba04u:0xba87u)) {
            uint16_t base=b->startup_far_source.jp?0xb9cdu:0xba50u;
            if (h->cpu.pc==(uint16_t)(base+38u) ||
                h->cpu.pc==(uint16_t)(base+47u)) {
                if (!theron_v1_selected_bitmap_transfer_begin(
                        &b->startup_bitmap_source,&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_mask_step(
                    &b->startup_bitmap_source,&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The US bank-$70 row has its own saved bank-$69 frame. */
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_pixel_frame(&h->bus) &&
            ((h->cpu.pc>=0xb9deu && h->cpu.pc<=0xba11u) ||
             (h->cpu.pc>=0xb92cu && h->cpu.pc<=0xb945u) ||
             (theron_v1_startup_4e44_outline_pixel_frame(&h->bus) &&
              h->cpu.pc>=0x59a5u && h->cpu.pc<=0x59b8u)) &&
            theron_v1_selected_bitmap_tail_owns(&b->startup_bitmap_source,&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xba08u) {
                if (!theron_v1_selected_bitmap_zero_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_tail_step(&b->startup_rect_source,
                    &b->startup_bitmap_source,&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_post_owns(&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xbacdu) {
                if (!theron_v1_startup_4e44_post_tii(&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4e44_post_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x4628u) {
                b->startup_low_us_restore=true; b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4eb9_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4eb9_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4f16_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4f16_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4f30_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4f30_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x4628u && h->cpu.sp==0xe7u) {
                /* The combined outline returns through the same low-US
                 * far wrapper as the initial bitmap call. */
                b->startup_low_us_restore=true;
                b->startup_phase=START_RESTORE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_jump_owns(&h->bus,&h->cpu)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_4e44_jump_step(&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Resume the clipping loop after the selected pixel writer, or
         * execute its zero-dimension inline return. */
        if (b->phase==BOOT_LOADED && (b->startup_play_far ||
            (b->startup_far_source.jp && gr_low_jp_scene_bitmap_tail_frame(
                &b->startup_bitmap_source,&h->bus,&h->cpu))) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !b->startup_ground_glyph_active &&
            b->startup_ground_cont_phase!=4u &&
            h->bus.mpr[5]==0x70u &&
            (h->bus.mpr[6]==0x6bu || (b->startup_far_source.jp &&
             (theron_v1_selected_pixel_low_jp_draw_shift(&h->bus)==1u ||
              (h->cpu.pc>=0x59a3u && h->cpu.pc<=0x59b6u && h->bus.mpr[6]==0x69u &&
               h->bus.mpr[3]==0x6du && gr_low_jp_scene_threshold_outer(&h->bus)) ||
              gr_low_jp_scene_bitmap_tail_frame(&b->startup_bitmap_source,&h->bus,&h->cpu)))) &&
            theron_v1_selected_bitmap_tail_owns(&b->startup_bitmap_source,&h->bus,&h->cpu)) {
            if (h->cpu.pc==(b->startup_far_source.jp?0xb985u:0xba08u)) {
                if (!theron_v1_selected_bitmap_zero_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_tail_step(&b->startup_rect_source,
                    &b->startup_bitmap_source,&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==(b->startup_far_source.jp?0xc877u:0xc885u) &&
                h->cpu.sp==0xe7u) b->startup_ground_cont_phase=11u;
            if ((h->cpu.pc==(b->startup_far_source.jp?0xc746u:0xc754u) ||
                 h->cpu.pc==(b->startup_far_source.jp?0xc750u:0xc75eu)) &&
                h->cpu.sp==0xe7u) {
                b->startup_c7_prefix_active=true;
                b->startup_phase=START_IDLE;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_draw_ce24_active) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, helper=jp?0x453au:0x4540u;
            uint16_t restore=jp?0x4578u:0x457eu;
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (pc==0xce51u) {
                if (!theron_v1_startup_draw_ce24_transfer_begin(&b->tia,&h->bus,&h->cpu,jp,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (b->startup_draw_ce24_builder_active) {
                bool done=false;
                if (!theron_v1_startup_draw_ce24_builder_step(&b->game.scene_tile_helper,
                        &h->bus,&h->cpu,jp,&cycles,&done)) return boundary(b,0);
                if (done) b->startup_draw_ce24_builder_active=false;
            } else if (pc==0xcc87u || pc==0xcc8bu || pc==0xcc8du ||
                       pc==0xcc8fu || pc==0xcc91u) {
                if (!theron_v1_startup_draw_cc87_step(&h->bus,&h->cpu,jp,&cycles))
                    return boundary(b,0);
            } else if (pc>=0xce68u && pc<=0xcebcu) {
                if (!theron_v1_startup_draw_ce68_step(&h->bus,&h->cpu,jp,&cycles))
                    return boundary(b,0);
            } else if (pc>=helper && pc<=helper+61u) {
                if (!theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,jp,&cycles))
                    return boundary(b,0);
            } else if (pc>=restore && pc<=restore+38u) {
                if (!theron_v1_native_game_command_reference_restore_step(
                        &h->bus,&h->cpu,jp,&cycles)) return boundary(b,0);
                if (h->cpu.pc==(jp?0x4622u:0x4628u)) {
                    b->startup_draw_ce24_active=false;
                    b->startup_phase=START_RESTORE;
                }
            } else {
                if (!theron_v1_startup_draw_ce24_step(&h->bus,&h->cpu,jp,&cycles))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0x5146u:0x514bu) && h->cpu.sp==0xd2u)
                    b->startup_draw_ce24_builder_active=true;
            }
            if (!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_ground_caller_active) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, helper=jp?0x453au:0x4540u;
            uint16_t restore=jp?0x4578u:0x457eu;
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            bool ok;
            if (pc>=helper && pc<=helper+61u)
                ok=theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,jp,&cycles);
            else if (pc>=restore && pc<=restore+38u)
                ok=theron_v1_native_game_command_reference_restore_step(&h->bus,&h->cpu,jp,&cycles);
            else if ((pc>=(jp?0xc822u:0xc830u) && pc<=(jp?0xc845u:0xc853u)) ||
                     (pc>=(jp?0x5de1u:0x5de3u) && pc<=(jp?0x5de5u:0x5de7u)))
                ok=theron_v1_startup_ground_continue_step(&h->bus,&h->cpu,&cycles,jp);
            else if (pc==(jp?0xc81eu:0xc82cu)) {
                const uint8_t call[]={0x20,jp?0x3a:0x40,0x45,0x02,0x85,0xbb};
                ok=gr_caller_frame(&h->bus,jp) && gr_code(&h->bus,pc,call,sizeof call) &&
                    h->cpu.sp==0xe9u && gr_jsr(&h->bus,&h->cpu,helper);
                cycles=ok?7u:0u;
            } else ok=theron_v1_startup_ground_caller_step(&h->bus,&h->cpu,&cycles,jp);
            if (!ok || !cycles) return boundary(b,0);
            if (h->cpu.pc==(jp?0x5e3au:0x5e60u) && h->cpu.sp==0xe3u) {
                b->startup_ground_caller_active=false;
                b->startup_ground_cont_phase=1u;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The second ground wrapper retains two saved X bytes. Its
         * glyph and return frames differ from the first wrapper. */
        if (b->phase==BOOT_LOADED && b->startup_ground_glyph_target_active) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            TheronV1GlyphTargetResult r=theron_v1_startup_glyph_target_step(
                &b->startup_glyph_target_source,&h->bus,&h->cpu,&cycles);
            if (r==THERON_GLYPH_TARGET_INVALID || !cycles) return boundary(b,0);
            if (r==THERON_GLYPH_TARGET_HANDOFF) {
                b->startup_ground_glyph_target_active=false;
                if (!b->startup_glyph_target_source.jp) {
                    b->startup_ground_glyph_post_active=true;
                    if (!theron_v1_startup_glyph_tia_begin(&b->tia,
                            &b->startup_glyph_target_source,&h->bus,&h->cpu,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    b->previous=prior;
                    b->remaining=(uint64_t)cycles*
                        (b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                    return THERON_BOOT_BRIDGE_STEP;
                }
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_ground_glyph_vdc_active) {
            if (h->cpu.pc==0xda89u) {
                if (!theron_v1_startup_glyph_tia_begin(&b->tia,
                        &b->startup_glyph_target_source,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                b->startup_ground_glyph_vdc_active=false;
                b->startup_ground_glyph_post_active=true;
                return step_loaded_tia(b,budget);
            }
            if ((h->cpu.pc>=0xda69u && h->cpu.pc<=0xda6cu) ||
                (h->cpu.pc>=0xda74u && h->cpu.pc<=0xda78u)) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                TheronV1GlyphTargetResult r=theron_v1_startup_glyph_row_step(
                    &b->startup_glyph_target_source,&h->bus,&h->cpu,&cycles);
                if (r==THERON_GLYPH_TARGET_INVALID || !cycles) return boundary(b,0);
                if (h->cpu.pc==0x4628u) {
                    b->startup_ground_glyph_vdc_active=false;
                    b->startup_phase=START_RESTORE;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if ((h->cpu.pc>=0xdabfu && h->cpu.pc<0xdb4bu) || h->cpu.pc==0xdb56u) {
                if (!theron_v1_startup_glyph_tile_transfer_begin(&b->tia,
                        &b->startup_glyph_target_source,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if ((h->cpu.pc>=0xdb4bu && h->cpu.pc<=0xdb5eu) || h->cpu.pc==0xdaa1u) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                TheronV1GlyphTargetResult r=theron_v1_startup_glyph_tile_step(
                    &b->startup_glyph_target_source,&h->bus,&h->cpu,&cycles);
                if (r==THERON_GLYPH_TARGET_INVALID || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xda6eu && h->cpu.pc<=0xda72u) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                TheronV1GlyphTargetResult r=theron_v1_startup_glyph_loop_step(
                    &b->startup_glyph_target_source,&h->bus,&h->cpu,&cycles);
                if (r==THERON_GLYPH_TARGET_INVALID || !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc>=0xdaa3u && h->cpu.pc<0xdaacu) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (theron_v1_startup_glyph_adjust_step(&b->startup_glyph_target_source,
                        &h->bus,&h->cpu,&cycles)==THERON_GLYPH_TARGET_INVALID || !cycles)
                    return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==0xdab7u) {
                if (!theron_v1_startup_glyph_vdc_tai_begin(&b->tia,
                        &b->startup_glyph_target_source,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            TheronV1GlyphTargetResult r=theron_v1_startup_glyph_vdc_step(
                &b->startup_glyph_target_source,&h->bus,&h->cpu,&cycles);
            if (r==THERON_GLYPH_TARGET_INVALID || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_ground_glyph_post_active) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            TheronV1GlyphTargetResult r=theron_v1_startup_glyph_post_step(
                &b->startup_glyph_target_source,&h->bus,&h->cpu,&cycles);
            if (r==THERON_GLYPH_TARGET_INVALID || !cycles) return boundary(b,0);
            if (r==THERON_GLYPH_TARGET_HANDOFF) {
                b->startup_ground_glyph_post_active=false;
                b->startup_ground_glyph_vdc_active=true;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        uint8_t glyph_pixel_sp=0;
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            theron_v1_selected_bitmap_glyph_frame(&h->bus,true,&glyph_pixel_sp) &&
            ((h->cpu.pc>=0xb9a1u && h->cpu.pc<=0xb9ccu) ||
             (h->cpu.pc>=0xba05u && h->cpu.pc<=0xba49u))) {
            if (h->cpu.pc==0xb9bcu || h->cpu.pc==0xb9c5u) {
                if (!theron_v1_selected_pixel_transfer_begin(&b->tia,
                        &b->startup_pixel_source,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_pixel_step(&b->startup_pixel_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        uint8_t glyph_bitmap_sp=0;
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            theron_v1_selected_bitmap_glyph_frame(&h->bus,true,&glyph_bitmap_sp) &&
            theron_v1_selected_bitmap_tail_owns(&b->startup_bitmap_source,&h->bus,&h->cpu)) {
            if (h->cpu.pc==0xb952u || h->cpu.pc==0xb8f8u || h->cpu.pc==0xb90cu) {
                if (!theron_v1_selected_bitmap_glyph_tii_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (h->cpu.pc==0xb985u) {
                if (!theron_v1_selected_bitmap_zero_begin(&b->startup_bitmap_source,
                        &b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_tail_step(&b->startup_rect_source,
                    &b->startup_bitmap_source,&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            if (h->cpu.pc==0x4622u && (b->startup_ground_selected_glyph_far || b->startup_live_jp_glyph_far))
                b->startup_phase=START_RESTORE;
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            theron_v1_selected_bitmap_glyph_owns(&h->bus,&h->cpu,true)) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_body_step(&b->startup_bitmap_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The indexed glyph jump may choose the second $B920 call in
         * bank $6D. It retains the same outer glyph frame. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            h->cpu.pc==0xda40u && h->bus.mpr[6]==0x6du) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_46f9_caller_step(&h->bus,&h->cpu,&cycles,true) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* A selected JP glyph still owns the enclosing ground frame.
         * Dispatch its bitmap callee before that enclosing frame resumes. */
        if (b->phase==BOOT_LOADED && b->startup_far_source.jp &&
            h->bus.mpr[6]==0x6du && !t->service_wait && !t->pending_master &&
            theron_v1_startup_row_bitmap_owns(&h->bus,&h->cpu,true)) {
            if (h->cpu.pc==0xb920u) {
                if (!theron_v1_startup_row_bitmap_begin(&b->tia,&h->bus,&h->cpu,true,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_46f9_caller_step(&h->bus,&h->cpu,&cycles,true) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Resume a selected ground return reached via the loaded owner.
         * The wrapper has already restored MPR5; preserve its live frame. */
        if (b->phase==BOOT_LOADED && !b->startup_ground_cont_phase &&
            gr_cont_return_resume(&h->bus,&h->cpu,b->startup_far_source.jp)) {
            b->startup_ground_cont_phase=4u;
        }
        if (b->phase==BOOT_LOADED && b->startup_ground_cont_phase) {
            bool jp=b->startup_far_source.jp;
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            unsigned ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if (b->startup_ground_cont_phase==1u) {
                if (!theron_v1_startup_ground_cont_renderer_step(
                        &h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                if (h->cpu.pc==(jp?0xa47du:0xa30au))
                    b->startup_ground_cont_phase=2u;
            } else if (b->startup_ground_cont_phase==2u) {
                if (h->cpu.pc==(jp?0xa47du:0xa30au)) {
                    if (!theron_v1_startup_ground_cont_glyph_begin(
                            &b->tia,&h->bus,&h->cpu,jp,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_startup_ground_cont_glyph_step(
                        &h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                if (h->cpu.pc==(jp?0xa421u:0xa2a4u)) {
                    if (!theron_v1_startup_ground_cont_glyph_loop_begin(
                            &h->bus,&h->cpu,jp)) return boundary(b,0);
                    b->startup_ground_cont_phase=3u;
                }
            } else if (b->startup_ground_cont_phase==3u) {
                if (!theron_v1_startup_ground_cont_glyph_loop_step(
                        &h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                if (h->cpu.pc==(jp?0x5e52u:0x5e78u) && h->cpu.sp==0xdfu) {
                    if (!gr_cont_return_begin(&h->bus,&h->cpu,jp)) return boundary(b,0);
                    b->startup_ground_cont_phase=4u;
                }
            } else if (b->startup_ground_cont_phase==4u) {
                if (h->cpu.pc==(jp?0x5e5eu:0x5e84u)) {
                    if (!gr_cont_return_tii(&b->tia,&h->bus,&h->cpu,jp,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (h->cpu.sp<=0xddu) {
                    if (jp && h->cpu.pc==0xa336u) {
                        if (!gr_jp_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xddu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (!jp && h->cpu.pc==0xa1b2u) {
                        if (!gr_us_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xddu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (jp && (h->cpu.pc==0xa37du || h->cpu.pc==0xa386u ||
                               h->cpu.pc==0xa3e9u || h->cpu.pc==0xa3f2u)) {
                        if (!gr_jp_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xddu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (!jp && (h->cpu.pc==0xa1f9u || h->cpu.pc==0xa202u ||
                                h->cpu.pc==0xa265u || h->cpu.pc==0xa26eu)) {
                        if (!gr_us_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xddu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (jp && (h->cpu.pc==0xe060u ||
                               (h->cpu.pc>=0xf124u && h->cpu.pc<=0xf27du))) {
                        if (theron_v1_native_loaded_entry_step(&h->bus,&h->cpu,&cycles)!=
                                THERON_LOADED_ENTRY_STEP || !cycles)
                            return boundary(b,0);
                        b->previous=prior;
                        b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                        return THERON_BOOT_BRIDGE_STEP;
                    }
                    if (jp && h->cpu.pc==0xa190u) {
                        if (!gr_jp_bios_tai_begin(&b->tia,&h->bus,&h->cpu,0xddu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (h->cpu.pc==(jp?0xa135u:0xa123u)) {
                        if (!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,jp,
                                0xddu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (h->cpu.pc==(jp?0x5de9u:0x5debu)) {
                        if (b->startup_far.active || b->startup_ground_glyph_far ||
                            !collision_glyph_mapper_frame(&h->bus,jp,(uint8_t)(0xddu-3u)))
                            return boundary(b,0);
                        b->startup_ground_glyph_far=true;
                        b->startup_phase=START_FAR;
                        return THERON_BOOT_BRIDGE_STEP;
                    }
                    if (!gr_cont_outer(&h->bus,jp) ||
                        !ground_nested_glyph_step(&h->bus,&h->cpu,&cycles,jp,0xddu))
                        return boundary(b,0);
                } else if (!gr_cont_return_step(&h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                /* The mapper adds the restored X=$05 to the inline
                 * descriptor. The resulting target starts the slot loop. */
                if (h->cpu.pc==(jp?0xc84cu:0xc85au) && h->cpu.sp==0xe5u)
                    b->startup_ground_cont_phase=5u;
            } else if (b->startup_ground_cont_phase==5u) {
                /* Stop before a draw callee until its slot frame is admitted. */
                uint16_t start=jp?0xc84cu:0xc85au;
                if (h->cpu.pc<start || h->cpu.pc>start+14u ||
                    !gr_real_slot_second_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0xc83du:0xc84bu) && h->cpu.sp==0xe6u) {
                    b->startup_ground_cont_phase=0u;
                    b->startup_ground_caller_active=true;
                } else if (h->cpu.pc==(jp?0x4578u:0x457eu) && h->cpu.sp==0xe9u) {
                    b->startup_ground_cont_phase=0u;
                    b->startup_ground_glyph_active=true;
                    b->startup_ground_return=true;
                }
            } else if (b->startup_ground_cont_phase==7u) {
                if (h->cpu.pc==(jp?0xb920u:0xb9a3u)) {
                    if (!theron_v1_startup_row_bitmap_begin(&b->tia,&h->bus,&h->cpu,jp,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                uint16_t start=jp?0xc772u:0xc780u;
                if (h->cpu.pc>=start && h->cpu.pc<=start+79u) {
                    if (!gr_real_slot_first_step(&h->bus,&h->cpu,&cycles,jp))
                        return boundary(b,0);
                } else if (!ground_real_draw_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0x4578u:0x457eu) && h->cpu.sp==0xe9u) {
                    b->startup_ground_cont_phase=0u;
                    b->startup_ground_glyph_active=true;
                    b->startup_ground_return=true;
                }
            } else if (b->startup_ground_cont_phase==12u) {
                if (!gr_second_renderer_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0xa47du:0xa30au))
                    b->startup_ground_cont_phase=13u;
            } else if (b->startup_ground_cont_phase==13u) {
                if (h->cpu.pc==(jp?0xa47du:0xa30au)) {
                    if (!theron_v1_startup_ground_second_glyph_begin(
                            &b->tia,&h->bus,&h->cpu,jp,ratio)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!theron_v1_startup_ground_second_glyph_step(
                        &h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                if (h->cpu.pc==(jp?0xa421u:0xa2a4u)) {
                    if (!theron_v1_startup_ground_second_glyph_loop_begin(
                            &h->bus,&h->cpu,jp)) return boundary(b,0);
                    b->startup_ground_cont_phase=14u;
                }
            } else if (b->startup_ground_cont_phase==14u) {
                if (!theron_v1_startup_ground_second_glyph_loop_step(
                        &h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                if (h->cpu.pc==(jp?0x5e52u:0x5e78u) && h->cpu.sp==0xe1u)
                    b->startup_ground_cont_phase=15u;
            } else if (b->startup_ground_cont_phase==15u) {
                if (!gr_second_glyph_return_call(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                b->startup_ground_cont_phase=16u;
            } else if (b->startup_ground_cont_phase==16u) {
                /* The extra glyph retains the selected second wrapper's
                 * return frame while it calculates its nested address. */
                if (!gr_second_renderer_outer(&h->bus,jp) ||
                    !gr_word(&h->bus,0x21e0u,jp?0x5e54u:0x5e7au) ||
                    !gr_word(&h->bus,0x2001u,jp?0xc893u:0xc8a1u) ||
                    !ground_nested_glyph_step(&h->bus,&h->cpu,&cycles,jp,0xdfu))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0xa120u:0xa110u) && h->cpu.sp==0xdcu)
                    b->startup_ground_cont_phase=17u;
                else if (!jp && h->cpu.pc==0xa291u && h->cpu.sp==0xdcu)
                    b->startup_ground_cont_phase=19u;
                else if (h->cpu.pc==(jp?0x5e55u:0x5e7bu))
                    b->startup_ground_cont_phase=jp?18u:22u;
            } else if (b->startup_ground_cont_phase==17u) {
                if (h->cpu.pc==(jp?0xa135u:0xa123u)) {
                    if (!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,jp,0xdfu,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!ground_nested_glyph_step(&h->bus,&h->cpu,&cycles,jp,0xdfu))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0xa415u:0xa291u) ||
                    h->cpu.pc==(jp?0xa144u:0xa132u) ||
                    h->cpu.pc==(jp?0xa4abu:0xa333u))
                    b->startup_ground_cont_phase=jp?18u:19u;
            } else if (b->startup_ground_cont_phase==18u) {
                /* The nested glyph's dispatch and address calculation
                 * retain the second selected wrapper's stack. */
                if (!gr_nested_glyph_frame(&h->bus,jp,0xdfu))
                    return boundary(b,0);
                uint16_t pc=h->cpu.pc;
                uint16_t mapper=jp?0x5de6u:0x5de8u;
                if (jp && pc>=0xa144u && pc<=0xa18eu) {
                    if (!gr_jp_nested_dispatch_step(&h->bus,&h->cpu,&cycles,0xdfu))
                        return boundary(b,0);
                } else if (!jp && pc>=0xa132u && pc<=0xa153u) {
                    if (!gr_us_nested_glyph_address_step(&h->bus,&h->cpu,&cycles,0xdfu))
                        return boundary(b,0);
                } else if ((pc>=(jp?0xa415u:0xa291u) &&
                            pc<(jp?0xa47du:0xa2feu)) ||
                           (pc>=(jp?0xa407u:0xa283u) &&
                            pc<(jp?0xa415u:0xa291u))) {
                    if (!theron_v1_collision_glyph_address_step(
                            &h->bus,&h->cpu,&cycles,jp,0xdcu))
                        return boundary(b,0);
                } else if (pc==mapper) {
                    if (!theron_v1_collision_glyph_mapper_step(
                            &h->bus,&h->cpu,&cycles,jp,0xdcu))
                        return boundary(b,0);
                } else return boundary(b,0);
                if (h->cpu.pc==(jp?0xa2b6u:0x44f7u) ||
                    h->cpu.pc==0xa190u || h->cpu.pc==mapper+3u)
                    b->startup_ground_cont_phase=19u;
            } else if (b->startup_ground_cont_phase==22u) {
                if (h->cpu.pc==0x5e84u) {
                    if (!gr_second_glyph_return_tii(&b->tia,&h->bus,&h->cpu,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!gr_second_glyph_return_step(&h->bus,&h->cpu,&cycles))
                    return boundary(b,0);
                if (h->cpu.pc==0xc8a6u && h->cpu.sp==0xe7u)
                    b->startup_ground_cont_phase=11u;
            } else if (b->startup_ground_cont_phase==19u && !jp) {
                /* The direct and optional US glyphs share the same source
                 * body, but retain different JSR frames. The mapper and
                 * block transfer must finish before the list resumes. */
                if (!gr_second_renderer_outer(&h->bus,false) ||
                    !gr_word(&h->bus,0x21e0u,0x5e7au) ||
                    !gr_word(&h->bus,0x2001u,0xc8a1u) ||
                    !gr_word(&h->bus,0x2003u,0x5e63u))
                    return boundary(b,0);
                if (h->cpu.pc==0x5debu) {
                    if (b->startup_far.active || b->startup_ground_glyph_far ||
                        !collision_glyph_mapper_frame(&h->bus,false,0xdcu))
                        return boundary(b,0);
                    b->startup_ground_glyph_far=true;
                    b->startup_phase=START_FAR;
                    return THERON_BOOT_BRIDGE_STEP;
                }
                if (h->cpu.pc==0x5df0u) {
                    if (!theron_v1_collision_glyph_mapper_transfer_begin(
                            &b->tia,&h->bus,&h->cpu,0xdcu,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (h->cpu.pc==0xa1b2u) {
                    if (!gr_us_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xdfu,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (h->cpu.pc==0xa1f9u || h->cpu.pc==0xa202u ||
                    h->cpu.pc==0xa265u || h->cpu.pc==0xa26eu) {
                    if (!gr_us_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xdfu,ratio))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (!ground_nested_glyph_step(&h->bus,&h->cpu,&cycles,false,0xdfu))
                    return boundary(b,0);
                if ((h->cpu.pc>=0xa319u && h->cpu.pc<=0xa341u) ||
                    h->cpu.pc==0xa332u || h->cpu.pc==0x5e7bu)
                    b->startup_ground_cont_phase=16u;
            } else if (b->startup_ground_cont_phase==20u) {
                if (!gr_second_inline_rts(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                /* The enclosing far gateway retains its own saved bank. */
                b->startup_ground_cont_phase=21u;
            } else if (b->startup_ground_cont_phase==21u) {
                if (!theron_v1_native_game_command_reference_restore_step(
                        &h->bus,&h->cpu,jp,&cycles)) return boundary(b,0);
                if (h->cpu.pc==(jp?0x4622u:0x4628u) && h->cpu.sp==0xefu) {
                    b->startup_ground_cont_phase=0u;
                    b->startup_ground_outer_restore=true;
                    b->startup_saved_mpr6=0x6au;
                    b->startup_phase=START_RESTORE;
                }
            } else if (b->startup_ground_cont_phase==11u) {
                if (!gr_second_return_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0x5e3au:0x5e60u))
                    b->startup_ground_cont_phase=12u;
                else if (h->cpu.pc==(jp?0x4578u:0x457eu) && h->cpu.sp==0xe9u) {
                    b->startup_ground_cont_phase=0u;
                    b->startup_ground_glyph_active=true;
                    b->startup_ground_return=true;
                }
            } else if (b->startup_ground_cont_phase==10u) {
                if (!gr_second_setup_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0xb920u:0xb9a3u) && h->cpu.sp==0xe5u)
                    b->startup_ground_cont_phase=0u;
            } else if (b->startup_ground_cont_phase==8u) {
                if (h->cpu.pc==(jp?0xc85du:0xc86bu)) {
                    const uint8_t call[]={0x20,jp?0x3a:0x40,0x45,0x02,0x86,0xbb};
                    if (h->cpu.sp!=0xe9u || !gr_caller_frame(&h->bus,jp) ||
                        !gr_code(&h->bus,h->cpu.pc,call,sizeof call) ||
                        !gr_jsr(&h->bus,&h->cpu,jp?0x453au:0x4540u))
                        return boundary(b,0);
                    cycles=7u;
                } else if (h->cpu.pc>=(jp?0x453au:0x4540u) &&
                           h->cpu.pc<=(jp?0x453au:0x4540u)+61u) {
                    if (!theron_v1_native_game_command_helper_step(
                            &h->bus,&h->cpu,jp,&cycles)) return boundary(b,0);
                    if (h->cpu.pc==(jp?0xc861u:0xc86fu) && h->cpu.sp==0xe7u)
                        b->startup_ground_cont_phase=10u;
                } else if (!gr_real_slot_caller_finish_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
            } else return boundary(b,0);
            if (!cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*ratio;
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_ground_renderer_active) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_ground_renderer_step(&h->bus,&h->cpu,&cycles,
                    b->startup_far_source.jp)) return boundary(b,0);
            if (h->cpu.pc==(b->startup_far_source.jp?0xa47du:0xa30au)) {
                b->startup_ground_renderer_active=false;
                b->startup_ground_glyph_active=true;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected glyph starts with an interrupt-atomic RAM TII.
         * Its device clock can span frames, then the short prefix resumes
         * at the next instruction. */
        if (b->phase==BOOT_LOADED && b->startup_ground_glyph_active) {
            bool jp=b->startup_far_source.jp;
            if (b->startup_ground_return) {
                uint16_t restore=jp?0x4578u:0x457eu;
                if (h->cpu.pc>=restore && h->cpu.pc<=restore+38u) {
                    unsigned cycles=0;
                    uint8_t prior=h->cpu.p;
                    if (!theron_v1_native_game_command_reference_restore_step(
                            &h->bus,&h->cpu,jp,&cycles) || !cycles) return boundary(b,0);
                    if (h->cpu.pc==(jp?0xc811u:0xc81fu) && h->cpu.sp==0xebu) {
                        b->startup_ground_return=false;
                        b->startup_ground_glyph_active=false;
                        b->startup_ground_caller_active=true;
                    } else if (h->cpu.pc==(jp?0xc81du:0xc82bu) && h->cpu.sp==0xebu) {
                        b->startup_ground_return=false;
                        b->startup_ground_glyph_active=false;
                        b->startup_ground_cont_phase=20u;
                    } else if (h->cpu.pc==(jp?0xc81au:0xc828u) && h->cpu.sp==0xebu) {
                        b->startup_ground_return=false;
                        b->startup_ground_glyph_active=false;
                        b->startup_ground_cont_phase=8u;
                    }
                    b->previous=prior;
                    b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                    return THERON_BOOT_BRIDGE_STEP;
                }
                if (h->cpu.pc==(jp?0x5e5eu:0x5e84u)) {
                    if (!gr_return_tii(&b->tia,&h->bus,&h->cpu,jp,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (h->cpu.sp<=0xdfu) {
                    if (jp && h->cpu.pc==0xa336u) {
                        if (!gr_jp_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xdfu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (!jp && h->cpu.pc==0xa1b2u) {
                        if (!gr_us_tile_caller_transfer(&b->tia,&h->bus,&h->cpu,0xdfu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (jp && (h->cpu.pc==0xa37du || h->cpu.pc==0xa386u ||
                               h->cpu.pc==0xa3e9u || h->cpu.pc==0xa3f2u)) {
                        if (!gr_jp_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xdfu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (!jp && (h->cpu.pc==0xa1f9u || h->cpu.pc==0xa202u ||
                                h->cpu.pc==0xa265u || h->cpu.pc==0xa26eu)) {
                        if (!gr_us_tile_vdc_transfer(&b->tia,&h->bus,&h->cpu,0xdfu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (jp && (h->cpu.pc==0xe060u ||
                               (h->cpu.pc>=0xf124u && h->cpu.pc<=0xf27du))) {
                        if (theron_v1_native_loaded_entry_step(&h->bus,&h->cpu,&cycles)!=
                                THERON_LOADED_ENTRY_STEP || !cycles)
                            return boundary(b,0);
                        b->previous=prior;
                        b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                        return THERON_BOOT_BRIDGE_STEP;
                    }
                    if (jp && h->cpu.pc==0xa190u) {
                        if (!gr_jp_bios_tai_begin(&b->tia,&h->bus,&h->cpu,0xdfu,
                                b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (h->cpu.pc==(jp?0xa135u:0xa123u)) {
                        if (!gr_nested_glyph_tii(&b->tia,&h->bus,&h->cpu,jp,
                                0xdfu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                            return boundary(b,0);
                        return step_loaded_tia(b,budget);
                    }
                    if (h->cpu.pc==(jp?0x5de9u:0x5debu)) {
                        if (b->startup_far.active || b->startup_ground_glyph_far ||
                            !collision_glyph_mapper_frame(&h->bus,jp,(uint8_t)(0xdfu-3u)))
                            return boundary(b,0);
                        b->startup_ground_glyph_far=true;
                        b->startup_phase=START_FAR;
                        return THERON_BOOT_BRIDGE_STEP;
                    }
                    if (!gr_outer(&h->bus,jp) ||
                        !ground_nested_glyph_step(&h->bus,&h->cpu,&cycles,jp,0xdfu))
                        return boundary(b,0);
                } else if (!gr_return_step(&h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                if (h->cpu.pc==(jp?0xc772u:0xc780u) && h->cpu.sp==0xe7u) {
                    b->startup_ground_return=false;
                    b->startup_ground_glyph_active=false;
                    b->startup_ground_cont_phase=7u;
                }
                /* The inline gateway, rather than the ordinary far
                 * return, restores the selected ground caller. */
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_ground_glyph_loop) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_ground_glyph_loop_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0x5e52u:0x5e78u) && h->cpu.sp==0xe1u) {
                    if (!gr_return_begin(&h->bus,&h->cpu,jp)) return boundary(b,0);
                    b->startup_ground_glyph_loop=false;
                    b->startup_ground_return=true;
                }
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (h->cpu.pc==(jp?0xa47du:0xa30au)) {
                if (!theron_v1_startup_ground_glyph_begin(&b->tia,&h->bus,&h->cpu,jp,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_ground_glyph_step(&h->bus,&h->cpu,&cycles,jp))
                return boundary(b,0);
            if (h->cpu.pc==(jp?0xa421u:0xa2a4u)) {
                if (!theron_v1_startup_ground_glyph_loop_begin(&h->bus,&h->cpu,jp))
                    return boundary(b,0);
                b->startup_ground_glyph_loop=true;
            }
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The row and C7 callers share the bitmap entry with distinct
         * frames. Give their qualified continuation first access. */
        if (b->phase==BOOT_LOADED && !t->service_wait && !t->pending_master &&
            theron_v1_startup_row_bitmap_owns(&h->bus,&h->cpu,b->startup_far_source.jp)) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc;
            if (pc==(jp?0xb920u:0xb9a3u)) {
                if (!theron_v1_startup_row_bitmap_begin(&b->tia,&h->bus,&h->cpu,jp,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (pc==(jp?0xb927u:0xb9aau) ||
                (pc>=(jp?0x5981u:0x5983u) && pc<=(jp?0x59a1u:0x59a3u))) {
                unsigned cycles=0;
                uint8_t prior=h->cpu.p;
                if (!theron_v1_startup_46f9_caller_step(&h->bus,&h->cpu,&cycles,jp) ||
                    !cycles) return boundary(b,0);
                b->previous=prior;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* Each selected bitmap instruction drains its own clocks before
         * the next IRQ arbitration. The C7 caller uses the same inline
         * helper with a different stack frame and retains its own owner. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_c7_prefix_active &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x6bu &&
            ((h->cpu.pc>=(b->startup_far_source.jp?0xb920u:0xb9a3u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xb927u:0xb9aau)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x5981u:0x5983u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x59a1u:0x59a3u)))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_step(&b->startup_bitmap_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Continue the selected bitmap rectangle and nested surface helper. */
        if (b->phase==BOOT_LOADED && (b->startup_play_far ||
            theron_v1_selected_bitmap_second_frame(&h->bus,b->startup_far_source.jp)) &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x6bu &&
            ((h->cpu.pc>=(b->startup_far_source.jp?0xb92au:0xb9adu) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xb945u:0xb9c8u)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0xb8c3u:0xb946u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xb8deu:0xb961u)))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_body_step(&b->startup_bitmap_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* VDC block transfers share the loaded bus-cycle clock. Keep
         * arbitration suspended until the transfer has completed. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x6bu &&
            (h->cpu.pc==(b->startup_far_source.jp?0xb9bcu:0xba3fu) ||
             h->cpu.pc==(b->startup_far_source.jp?0xb9c5u:0xba48u))) {
            if (!theron_v1_selected_pixel_transfer_begin(&b->tia,
                    &b->startup_pixel_source,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
            return step_loaded_tia(b,budget);
        }
        if (b->phase==BOOT_LOADED && !b->startup_far_source.jp &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            !t->service_wait && !t->pending_master &&
            theron_v1_startup_4e44_pixel_frame(&h->bus) &&
            h->cpu.pc>=0xba50u && h->cpu.pc<=0xba87u) {
            if (h->cpu.pc==0xba76u || h->cpu.pc==0xba7fu) {
                if (!theron_v1_selected_bitmap_transfer_begin(
                        &b->startup_bitmap_source,&b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_bitmap_mask_step(
                    &b->startup_bitmap_source,&h->bus,&h->cpu,&cycles) || !cycles)
                return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Selected pixel setup and mask writer. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x6bu &&
            theron_v1_selected_bitmap_frame(&h->bus,b->startup_far_source.jp) &&
            ((h->cpu.pc>=(b->startup_far_source.jp?0xb9a1u:0xba24u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xb9ccu:0xba4fu)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0xba05u:0xba88u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xba49u:0xbaccu)))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_pixel_step(&b->startup_pixel_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The selected rectangle helper owns its nested BSRs and block copies. */
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            !b->startup_scene_active && !b->borrowed_game_irq &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x6bu &&
            (b->startup_rect_active || h->cpu.pc==(b->startup_far_source.jp?0xb946u:0xb9c9u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xb959u:0xb9dcu) ||
             h->cpu.pc==(b->startup_far_source.jp?0xb948u:0xb9cbu))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_selected_rect_address_step(&b->startup_rect_source,
                    &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
            b->startup_rect_active=h->cpu.pc!=(b->startup_far_source.jp?0xb9a1u:0xba24u);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The startup game prologue can execute the VBlank wait's CLI.
         * Arbitrate IRQs before its next instruction, including while
         * System Card code is active. The normal loaded dispatcher below
         * cannot sample after step_startup_scene has consumed the step. */
        if (b->phase==BOOT_LOADED && b->startup_phase==START_GAME_TARGET) {
            TheronV1CpuIrqSample sample;
            bool handled=false;
            q=fragment_irq(b,&sample,&handled,budget);
            if (handled) return q;
        }
        if (b->phase==BOOT_LOADED &&
            step_startup_scene(b,&q)) return q;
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
            if (theron_v1_native_save_manager_cd_request(&h->bus,h->cpu.sp)) {
                if (t->service_wait) return fail(b);
                t->service_wait=true;
                if (!theron_v1_native_cd_begin(&b->cd,t)) {
                    t->service_wait=false; return fail(b);
                }
                b->phase=BOOT_CD; b->previous=p;
                return THERON_BOOT_BRIDGE_STEP;
            }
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
        if (b->phase==BOOT_LOADED && h->cpu.pc==0xe04bu) {
            if (t->service_wait || t->pending_master) return fail(b);
            t->service_wait=true;
            if (!theron_v1_native_loaded_bm_free_begin(&b->bm,t,b->speed)) {
                t->service_wait=false; return boundary(b,0);
            }
            b->loaded_startup_bm=true; b->previous=p; b->phase=BOOT_BM;
            return THERON_BOOT_BRIDGE_STEP;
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
        if (b->phase==BOOT_LOADED && b->save_boot_psg) {
            unsigned cycles=0;
            TheronV1PsgDispatchResult r=theron_v1_syscard_psg_dispatch_step(
                &h->bus,&h->cpu,&cycles);
            if (r==THERON_PSG_DISPATCH_INVALID || !cycles) return fail(b);
            if (r==THERON_PSG_DISPATCH_RETURN) b->save_boot_psg_finished=true;
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && (b->fade_active || h->cpu.pc==0xe02du)) {
            unsigned cycles=0;
            TheronV1CddaFadeResult r=theron_v1_syscard_cdda_fade_step(
                &h->bus,&h->cpu,&cycles);
            if (r==THERON_CDDA_FADE_INVALID) return fail(b);
            b->fade_active=r!=THERON_CDDA_FADE_RETURN;
            if (b->save_boot_fade && r==THERON_CDDA_FADE_RETURN)
                b->save_boot_fade_finished=true;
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
        if (b->phase==BOOT_LOADED && (b->startup_bounds_active ||
            (b->startup_play_far && h->cpu.pc==(b->startup_far_source.jp?0x4245u:0x4248u)))) {
            unsigned cycles=0;
            if (!theron_v1_native_startup_bounds_step(&b->startup_bounds_source,
                    &h->bus,&h->cpu,&cycles)) return boundary(b,0);
            b->startup_bounds_active=h->cpu.pc!=(b->startup_far_source.jp?0xcbfau:0xcc0du);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_play_far && !b->startup_target_far &&
            h->bus.mpr[6]==0x6au && h->bus.mpr[2]==0x68u &&
            (h->cpu.sp==0xf4u ||
             (h->cpu.sp==0xf0u &&
              theron_v1_native_game_command_reference_exit_frame(&h->bus,b->startup_far_source.jp))) &&
            h->cpu.pc>=(b->startup_far_source.jp?0x50afu:0x50b4u) &&
            h->cpu.pc<=(b->startup_far_source.jp?0x50c6u:0x50cbu)) {
            unsigned cycles=0;
            if (!theron_v1_startup_cde0_neighbor_step(
                    &h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_play_far && !b->startup_target_far &&
            h->bus.mpr[6]==0x6au &&
            (h->cpu.pc==(b->startup_far_source.jp?0xcc0eu:0xcc21u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcc15u:0xcc28u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xcc17u:0xcc2au) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0xcc1du:0xcc30u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xcc2fu:0xcc42u)))) {
            unsigned cycles=0;
            if (!theron_v1_startup_cde0_caller_step(
                    &h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && h->bus.mpr[6]==0x6bu) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc;
            if (b->startup_tile_active &&
                (pc==(jp?0x5b83u:0x5b85u) || pc==(jp?0x5b86u:0x5b88u) ||
                 pc==(jp?0x5bd5u:0x5bd7u) || pc==(jp?0x5bdcu:0x5bdeu)))
                b->startup_tile_active=false;
            if (!b->startup_tile_active && h->bus.mpr[3]==0x6bu &&
                (pc==(jp?0x53efu:0x53f1u) || pc==(jp?0x5434u:0x5436u))) {
                uint8_t lo,hi;
                if (!theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,1),&lo) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,2),&hi))
                    return boundary(b,0);
                uint16_t ret=(uint16_t)(lo|((uint16_t)hi<<8));
                if (ret==(jp?0x5b82u:0x5b84u) || ret==(jp?0x5b85u:0x5b87u) ||
                    ret==(jp?0x5bd4u:0x5bd6u) || ret==(jp?0x5bdbu:0x5bddu))
                    b->startup_tile_active=true;
            }
            if (b->startup_tile_active) {
                unsigned cycles=0;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles) return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && h->bus.mpr[6]==0x6bu &&
            h->bus.mpr[3]==0x6bu &&
            h->cpu.pc>=(b->startup_far_source.jp?0x5bc6u:0x5bc8u) &&
            h->cpu.pc<=(b->startup_far_source.jp?0x5c00u:0x5c02u)) {
            unsigned cycles=0;
            if (!theron_v1_startup_5be4_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && h->bus.mpr[6]==0x6bu &&
            h->bus.mpr[3]==0x6bu &&
            h->cpu.pc>=(b->startup_far_source.jp?0x5b60u:0x5b62u) &&
            h->cpu.pc<=(b->startup_far_source.jp?0x5b96u:0x5b98u)) {
            unsigned cycles=0;
            if (!theron_v1_startup_5b60_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && h->bus.mpr[6]==0x6bu &&
            h->bus.mpr[3]==0x6bu &&
            ((h->cpu.pc>=(b->startup_far_source.jp?0xcc9eu:0xccacu) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xcd0au:0xcd18u)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x4c3cu:0x4c42u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x4c4eu:0x4c54u)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x48a8u:0x48aeu) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x48adu:0x48b3u)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x44fbu:0x4501u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x4504u:0x450au)))) {
            unsigned cycles=0;
            if (!theron_v1_startup_46f9_caller_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && h->bus.mpr[6]==0x6bu &&
            theron_v1_startup_slot_frame(&h->bus,b->startup_far_source.jp) &&
            ((h->cpu.pc>=(b->startup_far_source.jp?0x46d4u:0x46dau) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x4700u:0x4706u)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x44e7u:0x44edu) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x44f0u:0x44f6u)))) {
            unsigned cycles=0;
            if (!theron_v1_startup_46f9_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && h->bus.mpr[6]==0x6bu &&
            theron_v1_startup_slot_frame(&h->bus,b->startup_far_source.jp) &&
            ((h->cpu.pc>=(b->startup_far_source.jp?0xcc77u:0xcc85u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xcc9bu:0xcca9u)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x453au:0x4540u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x4577u:0x457du)))) {
            unsigned cycles=0;
            if (!theron_v1_startup_slot_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && h->bus.mpr[6]==0x6bu &&
            ((h->cpu.pc>=(b->startup_far_source.jp?0xcde0u:0xcdeeu) &&
              h->cpu.pc<=(b->startup_far_source.jp?0xce16u:0xce24u)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x5ba3u:0x5ba5u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x5ba9u:0x5babu)))) {
            unsigned cycles=0;
            if (!theron_v1_startup_cde0_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The startup sprite call uses the same source-owned draw and
         * continuation helpers as the timed scene. Retain the live parent
         * frame until the next external callee or indirect handoff. */
        if (b->phase==BOOT_LOADED && (b->startup_sprite_far || b->startup_c7_sprite_active ||
            b->startup_c100_sprite_active) && b->startup_sprite_clip_phase) {
            unsigned cycles=0;
            bool jp=b->startup_far_source.jp;
            if (b->startup_sprite_clip_phase!=17u && b->startup_sprite_clip_phase!=18u &&
                (b->startup_c100_sprite_active ?
                 (b->startup_sprite_clip_phase==3u || b->startup_sprite_clip_phase==4u ?
                  !theron_v1_startup_c100_sprite_parent(&h->bus,&h->cpu,b->startup_far_source.jp) :
                  !theron_v1_startup_c100_sprite_tile_frame(&h->bus,&h->cpu,jp,
                    b->startup_sprite_saved_mpr5)) :
                 b->startup_sprite_clip_phase>=11u ?
                 !theron_v1_startup_sprite_row_frame(&h->bus,&h->cpu,jp,
                    b->startup_sprite_saved_mpr5) :
                 !theron_v1_startup_sprite_post_frame(&h->bus,&h->cpu,jp)))
                return boundary(b,0);
            if (b->startup_sprite_clip_phase==1u) {
                TheronV1NativeDrawPrefixResult r=theron_v1_native_scene_draw_prefix_step(
                    &b->game.scene_draw_prefix,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_DRAW_PREFIX_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_DRAW_PREFIX_CLIP_CALL) b->startup_sprite_clip_phase=2;
                if (r==THERON_NATIVE_DRAW_PREFIX_RETURN) {
                    if (h->cpu.pc!=0xc1e5u || h->cpu.sp!=0xe4u) return boundary(b,0);
                    b->startup_sprite_clip_phase=3;
                }
            } else if (b->startup_sprite_clip_phase==2u) {
                TheronV1NativeSceneClipFinishResult r=theron_v1_native_scene_clip_finish_step(
                    &b->game.scene_clip_finish,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_FINISH_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_CLIP_FINISH_REJECT || r==THERON_NATIVE_CLIP_FINISH_DRAW) {
                    if (h->cpu.pc!=0xc1e5u || h->cpu.sp!=0xe4u) return boundary(b,0);
                    b->startup_sprite_clip_phase=3;
                }
            } else if (b->startup_sprite_clip_phase==3u) {
                uint16_t pc=h->cpu.pc, clear=b->game.scene_far.clear_pc;
                bool caller=pc==0xc1e5u || pc==0xc1e7u || pc==0xc1eeu ||
                    pc==0xc1f0u || pc==0xc1f1u || pc==0xc1f4u ||
                    pc==0xc1f5u || pc==0xc1f7u || pc==0xc1fau || pc==0xc1fdu;
                bool in_clear=pc>=clear && pc<clear+15u;
                uint8_t sp=pc==0xc1f1u || pc==0xc1f4u ?
                    0xe3u : in_clear ? 0xe2u : 0xe4u;
                if ((!caller && !in_clear) || h->cpu.sp!=sp) return boundary(b,0);
                if ((pc==0xc1f4u || pc==0xc1f5u) &&
                    !(b->startup_c100_sprite_active ?
                      theron_v1_startup_c100_sprite_restore_frame(&h->bus,&h->cpu,jp,
                          b->startup_sprite_saved_mpr5) :
                      theron_v1_startup_sprite_restore_frame(&h->bus,&h->cpu,jp,
                          b->startup_sprite_saved_mpr5))) return boundary(b,0);
                TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(
                    &b->game.scene_far,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_FAR_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_FAR_DRAW) {
                    if (h->cpu.pc!=0xc515u || h->cpu.sp!=0xe1u) return boundary(b,0);
                    b->startup_sprite_saved_mpr5=h->bus.mpr[5];
                    b->startup_sprite_clip_phase=5;
                } else if (h->cpu.pc==b->game.scene_far.resume_pc) {
                    b->startup_sprite_resume_target=(uint16_t)(
                        (b->startup_c100_sprite_active?0xc13fu:
                          b->startup_c7_sprite_active?(jp?0x4952u:0x4958u):
                            (jp?0x49e3u:0x49e9u))+h->cpu.a);
                    b->startup_sprite_clip_phase=4;
                }
            } else if (b->startup_sprite_clip_phase==4u) {
                if (!(b->startup_c100_sprite_active ?
                    theron_v1_startup_c100_sprite_resume_frame(&h->bus,&h->cpu,jp,
                        b->startup_sprite_resume_target) :
                    theron_v1_startup_sprite_resume_frame(
                        &h->bus,&h->cpu,jp,b->startup_sprite_resume_target)))
                    return boundary(b,0);
                TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(
                    &b->game.scene_far,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_FAR_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_FAR_RETURN) {
                    if (h->cpu.pc!=b->startup_sprite_resume_target || h->cpu.sp!=0xe6u)
                        return boundary(b,0);
                    if (b->startup_c100_sprite_active) {
                        b->startup_c100_sprite_active=false;
                        b->startup_sprite_clip_phase=h->cpu.pc==0xc146u?22u:0u;
                    } else if (b->startup_c7_sprite_active) {
                        if (h->cpu.pc!=(jp?0x4957u:0x495du) ||
                            !b->startup_c7_far) return boundary(b,0);
                        b->startup_sprite_clip_phase=18u;
                    } else {
                        b->startup_sprite_clip_phase=
                            h->cpu.pc==(jp?0x49e8u:0x49eeu)?17u:0u;
                    }
                }
            } else if (b->startup_sprite_clip_phase==5u ||
                       b->startup_sprite_clip_phase==6u) {
                if (!(b->startup_c100_sprite_active ?
                    theron_v1_startup_c100_sprite_tile_frame(&h->bus,&h->cpu,jp,
                        b->startup_sprite_saved_mpr5) :
                    theron_v1_startup_sprite_tile_frame(&h->bus,&h->cpu,jp,
                        b->startup_sprite_saved_mpr5))) return boundary(b,0);
                if (b->startup_sprite_clip_phase==5u) {
                    TheronV1NativeBitmapSetupResult r=theron_v1_native_scene_bitmap_setup_step(
                        &b->game.scene_bitmap_setup,&h->bus,&h->cpu,&cycles);
                    if (r==THERON_NATIVE_BITMAP_SETUP_INVALID) return boundary(b,0);
                    if (r==THERON_NATIVE_BITMAP_SETUP_TILE) {
                        if (h->cpu.pc!=0xc522u) return boundary(b,0);
                        b->startup_sprite_clip_phase=6;
                    }
                } else {
                    TheronV1NativeTileEntryResult r=theron_v1_native_scene_tile_entry_step(
                        &b->game.scene_tile_entry,&h->bus,&h->cpu,&cycles);
                    if (r==THERON_NATIVE_TILE_ENTRY_INVALID) return boundary(b,0);
                    if (r==THERON_NATIVE_TILE_ENTRY_EMPTY || r==THERON_NATIVE_TILE_ENTRY_PLANES) {
                        if (h->cpu.pc!=(r==THERON_NATIVE_TILE_ENTRY_EMPTY?0xc612u:0xc64du))
                            return boundary(b,0);
                        b->startup_sprite_clip_phase=
                            r==THERON_NATIVE_TILE_ENTRY_EMPTY ? 10u : 7u;
                    }
                }
            } else if (b->startup_sprite_clip_phase>=7u &&
                       b->startup_sprite_clip_phase<=10u) {
                if (!(b->startup_c100_sprite_active ?
                    theron_v1_startup_c100_sprite_tile_frame(&h->bus,&h->cpu,jp,
                        b->startup_sprite_saved_mpr5) :
                    theron_v1_startup_sprite_tile_frame(&h->bus,&h->cpu,jp,
                        b->startup_sprite_saved_mpr5))) return boundary(b,0);
                switch (b->startup_sprite_clip_phase) {
                case 7: {
                    TheronV1NativeTilePlanesResult r=theron_v1_native_scene_tile_planes_step(
                        &b->game.scene_tile_planes,&h->bus,&h->cpu,&cycles);
                    if (r==THERON_NATIVE_TILE_PLANES_INVALID) return boundary(b,0);
                    if (r==THERON_NATIVE_TILE_PLANES_READY) {
                        if (h->cpu.pc!=0xc6b2u) return boundary(b,0);
                        b->startup_sprite_clip_phase=8;
                    }
                    break;
                }
                case 8: {
                    TheronV1NativeTileAddressResult r=theron_v1_native_scene_tile_address_step(
                        &b->game.scene_tile_address,&h->bus,&h->cpu,&cycles);
                    if (r==THERON_NATIVE_TILE_ADDRESS_INVALID) return boundary(b,0);
                    if (r==THERON_NATIVE_TILE_ADDRESS_TRANSFER) {
                        if (h->cpu.pc!=0xc70du) return boundary(b,0);
                        b->startup_sprite_clip_phase=9;
                    }
                    break;
                }
                case 9: {
                    TheronV1NativeVdcKernelResult r=theron_v1_native_scene_vdc_kernel_step(
                        &b->game.scene_vdc_kernel,&h->bus,&h->cpu,&cycles);
                    if (r==THERON_NATIVE_VDC_KERNEL_INVALID) return boundary(b,0);
                    if (r==THERON_NATIVE_VDC_KERNEL_DONE) {
                        if (h->cpu.pc!=0xc71au) return boundary(b,0);
                        b->startup_sprite_clip_phase=10;
                    }
                    break;
                }
                case 10: {
                    TheronV1NativeTileCursorResult r=theron_v1_native_scene_tile_cursor_step(
                        &b->game.scene_tile_cursor,&h->bus,&h->cpu,&cycles);
                    if (r==THERON_NATIVE_TILE_CURSOR_INVALID) return boundary(b,0);
                    if (r==THERON_NATIVE_TILE_CURSOR_RETURN) {
                        if (h->cpu.pc!=0xc525u || h->cpu.sp!=0xdfu) return boundary(b,0);
                        b->startup_sprite_clip_phase=11;
                    }
                    break;
                }
                }
            } else if (b->startup_sprite_clip_phase==11u) {
                TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(
                    &b->game.scene_row_call,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_ROW_CALL_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_ROW_CALL_TILE) {
                    if (h->cpu.pc!=0xc522u || h->cpu.sp!=0xdfu) return boundary(b,0);
                    b->startup_sprite_clip_phase=6;
                } else if (r==THERON_NATIVE_ROW_CALL_RETURN) {
                    if (h->cpu.pc!=0xc52eu || h->cpu.sp!=0xdfu) return boundary(b,0);
                    b->startup_sprite_clip_phase=12;
                } else if (r==THERON_NATIVE_ROW_CALL_FAR) {
                    b->startup_sprite_clip_phase=14; /* external callee */
                }
            } else if (b->startup_sprite_clip_phase==12u) {
                TheronV1NativeRowResumeResult r=theron_v1_native_scene_row_resume_step(
                    &b->game.scene_row_resume,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_ROW_RESUME_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_ROW_RESUME_SKIP) {
                    if (h->cpu.pc!=0xc597u) return boundary(b,0);
                    b->startup_sprite_clip_phase=13;
                } else if (r==THERON_NATIVE_ROW_RESUME_ROW) {
                    if (h->cpu.pc!=0xc518u) return boundary(b,0);
                    b->startup_sprite_clip_phase=5;
                } else if (r==THERON_NATIVE_ROW_RESUME_RETURN) {
                    if (h->cpu.pc!=0xc1f4u || h->cpu.sp!=0xe3u) return boundary(b,0);
                    b->startup_sprite_clip_phase=3;
                }
            } else if (b->startup_sprite_clip_phase==13u) {
                TheronV1NativeBitmapSetupResult r=theron_v1_native_scene_bitmap_setup_step(
                    &b->game.scene_bitmap_setup,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_BITMAP_SETUP_INVALID ||
                    r==THERON_NATIVE_BITMAP_SETUP_TILE) return boundary(b,0);
                if (h->cpu.pc==0xc540u) b->startup_sprite_clip_phase=12;
            } else if (b->startup_sprite_clip_phase==18u) {
                if (!theron_v1_startup_c7_sprite_return_step(
                        &h->bus,&h->cpu,&cycles,jp) ||
                    h->cpu.pc!=(jp?0x4622u:0x4628u) || h->cpu.sp!=0xe8u)
                    return boundary(b,0);
                b->startup_sprite_clip_phase=0u;
                b->startup_c7_sprite_active=false;
                b->startup_phase=START_RESTORE;
            } else if (b->startup_sprite_clip_phase==17u) {
                if (!theron_v1_startup_sprite_suffix_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0x49fbu:0x4a01u))
                    b->startup_sprite_clip_phase=0; /* next far caller */
            } else return boundary(b,0); /* unowned external row callee */
            if (!cycles) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* $C247 returns to $C3A8 with the sprite caller's frame live.
         * The bounds helper may temporarily call $C2BF. */
        if (b->phase==BOOT_LOADED && (b->startup_sprite_far || b->startup_c7_sprite_active) &&
            h->bus.mpr[6]==0x69u &&
            ((h->cpu.pc>=0xc3a8u && h->cpu.pc<=0xc3f6u) ||
             (h->cpu.pc>=0xc2bfu && h->cpu.pc<=0xc2d1u))) {
            unsigned cycles=0;
            if (!theron_v1_startup_sprite_bounds_frame(
                    &h->bus,&h->cpu,b->startup_far_source.jp))
                return boundary(b,0);
            TheronV1NativeClipBoundsResult r=
                theron_v1_native_scene_clip_bounds_step(
                    &b->game.scene_clip_bounds,&h->bus,&h->cpu,&cycles);
            if (r==THERON_NATIVE_CLIP_BOUNDS_INVALID ||
                (r==THERON_NATIVE_CLIP_BOUNDS_RETURN &&
                 (h->cpu.pc!=0xc1e5u || h->cpu.sp!=0xe4u)) ||
                (r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE && h->cpu.pc!=0xc3f8u))
                return boundary(b,0);
            if (r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE) b->startup_sprite_clip_phase=1;
            if (r==THERON_NATIVE_CLIP_BOUNDS_RETURN) b->startup_sprite_clip_phase=3;
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The C100 low-bank sprite calls the shared clip routine with
         * a different outer frame. Keep the TAI clocked and admit the
         * descriptor only while that exact frame remains live. */
        if (b->phase==BOOT_LOADED &&
            !b->startup_scene_active && !b->startup_c7_sprite_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x69u &&
            (b->startup_far_source.jp ? theron_v1_startup_jp_c100_bitmap_frame(&h->bus) :
             theron_v1_startup_us_c100_outer(&h->bus))) {
            uint16_t pc=h->cpu.pc;
            if (pc==0xc39eu) {
                if (!theron_v1_startup_c100_sprite_transfer_begin(&b->tia,&h->bus,
                        &h->cpu,b->startup_far_source.jp,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (pc==0xc3a5u || (pc>=0xc200u && pc<0xc247u) ||
                (pc>=(b->startup_far_source.jp?0x44e7u:0x44edu) &&
                 pc<=(b->startup_far_source.jp?0x44fau:0x4500u))) {
                unsigned cycles=0;
                if (!theron_v1_startup_sprite_target_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp) ||
                    !cycles) return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc>=0xc247u && pc<=0xc2beu) {
                unsigned cycles=0;
                if (!(b->startup_far_source.jp ?
                    theron_v1_startup_jp_sprite_clip_frame(&h->bus,&h->cpu,true) :
                    theron_v1_startup_us_sprite_clip_frame(&h->bus,&h->cpu,true)))
                    return boundary(b,0);
                TheronV1NativeClipDescriptorResult r=
                    theron_v1_native_scene_clip_descriptor_step(
                        &b->game.scene_clip_descriptor,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_DESCRIPTOR_INVALID ||
                    (r==THERON_NATIVE_CLIP_DESCRIPTOR_RETURN &&
                     (h->cpu.pc!=0xc3a8u || h->cpu.sp!=0xe2u)) || !cycles)
                    return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The low-bank C100 sprite's final call uses the same inline
         * helper, retaining the $C100 saved MPR5 and $4E82 return. */
        if (b->phase==BOOT_LOADED &&
            !b->startup_scene_active && !b->startup_c7_sprite_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            (b->startup_far_source.jp ? theron_v1_startup_jp_c100_bitmap_frame(&h->bus) :
             theron_v1_startup_us_c100_outer(&h->bus)) &&
            (h->cpu.pc==0xc1dfu || h->cpu.pc==0xc1e2u ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x5981u:0x5983u) &&
              h->cpu.pc<(b->startup_far_source.jp?0x59a3u:0x59a5u)))) {
            unsigned cycles=0;
            uint8_t prior=h->cpu.p;
            if (!theron_v1_startup_sprite_target_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp) ||
                !cycles) return boundary(b,0);
            b->previous=prior;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The shared bounds routine resumes with the C100 low-bank
         * sprite frame. Its flip helper temporarily adds a JSR frame. */
        if (b->phase==BOOT_LOADED &&
            !b->startup_scene_active && !b->startup_c7_sprite_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            h->bus.mpr[5]==0x70u && h->bus.mpr[6]==0x69u &&
            ((h->cpu.pc>=0xc3a8u && h->cpu.pc<=0xc3f6u) ||
             (h->cpu.pc>=0xc2bfu && h->cpu.pc<=0xc2d1u)) &&
            (b->startup_far_source.jp ? theron_v1_startup_jp_c100_bitmap_frame(&h->bus) :
             theron_v1_startup_us_c100_outer(&h->bus))) {
            unsigned cycles=0;
            if (!(b->startup_far_source.jp ?
                theron_v1_startup_jp_sprite_bounds_frame(&h->bus,&h->cpu) :
                theron_v1_startup_us_sprite_bounds_frame(&h->bus,&h->cpu)))
                return boundary(b,0);
            TheronV1NativeClipBoundsResult r=
                theron_v1_native_scene_clip_bounds_step(
                    &b->game.scene_clip_bounds,&h->bus,&h->cpu,&cycles);
            if (r==THERON_NATIVE_CLIP_BOUNDS_INVALID || !cycles ||
                (r==THERON_NATIVE_CLIP_BOUNDS_RETURN &&
                 (h->cpu.pc!=0xc1e5u || h->cpu.sp!=0xe4u)) ||
                (r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE &&
                 (h->cpu.pc!=0xc3f8u || h->cpu.sp!=0xe2u)))
                return boundary(b,0);
            if (r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE)
                b->startup_sprite_clip_phase=19u;
            else if (r==THERON_NATIVE_CLIP_BOUNDS_RETURN)
                b->startup_sprite_clip_phase=21u;
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* The C100 low-bank sprite shares the draw and far-call bodies,
         * while retaining its $C100 outer frame. */
        if (b->phase==BOOT_LOADED &&
            !b->startup_scene_active && !b->startup_c7_sprite_active &&
            !b->startup_c100_sprite_active &&
            !b->borrowed_game_irq && !t->service_wait && !t->pending_master &&
            b->startup_sprite_clip_phase>=19u && b->startup_sprite_clip_phase<=21u) {
            unsigned cycles=0;
            uint8_t phase=b->startup_sprite_clip_phase;
            if (!theron_v1_startup_c100_sprite_draw_frame(&h->bus,&h->cpu,
                    b->startup_far_source.jp,phase!=21u))
                return boundary(b,0);
            if (phase==19u) {
                TheronV1NativeDrawPrefixResult r=theron_v1_native_scene_draw_prefix_step(
                    &b->game.scene_draw_prefix,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_DRAW_PREFIX_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_DRAW_PREFIX_CLIP_CALL)
                    b->startup_sprite_clip_phase=20u;
                if (r==THERON_NATIVE_DRAW_PREFIX_RETURN) {
                    if (h->cpu.pc!=0xc1e5u || h->cpu.sp!=0xe4u) return boundary(b,0);
                    b->startup_sprite_clip_phase=21u;
                }
            } else if (phase==20u) {
                TheronV1NativeSceneClipFinishResult r=theron_v1_native_scene_clip_finish_step(
                    &b->game.scene_clip_finish,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_FINISH_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_CLIP_FINISH_REJECT || r==THERON_NATIVE_CLIP_FINISH_DRAW) {
                    if (h->cpu.pc!=0xc1e5u || h->cpu.sp!=0xe4u) return boundary(b,0);
                    b->startup_sprite_clip_phase=21u;
                }
            } else {
                uint16_t pc=h->cpu.pc, clear=b->game.scene_far.clear_pc;
                bool caller=pc==0xc1e5u || pc==0xc1e7u || pc==0xc1eeu ||
                    pc==0xc1f0u || pc==0xc1f1u || pc==0xc1f4u ||
                    pc==0xc1f5u || pc==0xc1f7u || pc==0xc1fau || pc==0xc1fdu;
                bool clearing=pc>=clear && pc<clear+15u;
                bool resume=pc>=b->game.scene_far.resume_pc &&
                    pc<b->game.scene_far.resume_pc+22u;
                uint8_t sp=pc==0xc1f1u || pc==0xc1f4u ? 0xe3u :
                    clearing ? 0xe2u : 0xe4u;
                if ((!caller && !clearing && !resume) ||
                    (!resume && h->cpu.sp!=sp)) return boundary(b,0);
                if (resume) {
                    unsigned off=(unsigned)(pc-b->game.scene_far.resume_pc);
                    uint8_t expected=off>=17u?0xe6u:off>=14u?0xe5u:0xe4u;
                    uint8_t lo,hi;
                    if (h->cpu.sp!=expected ||
                        (off<=14u &&
                         (!theron_v1_scene_cold_bus_read(&h->bus,0x2001,&lo) ||
                          !theron_v1_scene_cold_bus_read(&h->bus,0x2002,&hi) ||
                          lo!=0x3fu || hi!=0xc1u))) return boundary(b,0);
                }
                if (clearing) {
                    uint8_t lo,hi;
                    if (!theron_v1_scene_cold_bus_read(&h->bus,0x21e3,&lo) ||
                        !theron_v1_scene_cold_bus_read(&h->bus,0x21e4,&hi) ||
                        lo!=0xf9u || hi!=0xc1u) return boundary(b,0);
                }
                if (pc==0xc1e7u) {
                    const uint8_t op[]={0x73,0x90,0x20,0x97,0x28,0x04,0x00};
                    uint8_t v;
                    if (b->tia.active) return boundary(b,0);
                    for (unsigned j=0;j<sizeof op;j++)
                        if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(pc+j),&v) ||
                            v!=op[j]) return boundary(b,0);
                    b->tia=(TheronV1NativeLoadedTia){.src=0x2090u,.dst=0x2897u,
                        .mode=3u,.len=4u,.ratio=b->speed==THERON_CPU_CLOCK_HIGH?3u:12u,
                        .cpu=h->cpu,.active=true};
                    b->tia.left=17u*b->tia.ratio;
                    memcpy(b->tia.mpr,h->bus.mpr,sizeof b->tia.mpr);
                    return step_loaded_tia(b,budget);
                }
                if (pc==0xc1fdu)
                    b->startup_sprite_resume_target=(uint16_t)(0xc13fu+h->cpu.a);
                TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(
                    &b->game.scene_far,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_FAR_INVALID) return boundary(b,0);
                if (r==THERON_NATIVE_FAR_DRAW) {
                    if (h->cpu.pc!=0xc515u || h->cpu.sp!=0xe1u) return boundary(b,0);
                    b->startup_c100_sprite_active=true;
                    b->startup_sprite_saved_mpr5=h->bus.mpr[5];
                    b->startup_sprite_clip_phase=5u;
                } else if (r==THERON_NATIVE_FAR_RETURN) {
                    if (h->cpu.sp!=0xe6u) return boundary(b,0);
                    if (pc!=(b->startup_far_source.jp?0x59b6u:0x59b8u) ||
                        h->cpu.pc!=b->startup_sprite_resume_target)
                        return boundary(b,0);
                    b->startup_sprite_clip_phase=h->cpu.pc==0xc146u?22u:0u;
                }
            }
            if (!cycles) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        /* Selected C7's direct sprite call has its own outer frame.
         * The descriptor is owned here through $C247; later drawing
         * uses the selected-frame clip guards. */
        if (b->phase==BOOT_LOADED && b->startup_c7_sprite_active) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, helper=jp?0x5981u:0x5983u;
            bool owns=pc==0xc1dfu || pc==0xc1e2u || pc==0xc39eu || pc==0xc3a5u ||
                (pc>=helper && pc<helper+34u) ||
                (pc>=0xc200u && pc<0xc247u) ||
                (pc>=(jp?0x44e7u:0x44edu) && pc<=(jp?0x44fau:0x4500u));
            if (owns && pc==0xc39eu) {
                /* TAI alternates the live source bytes. It is one
                 * instruction even when the device clock crosses a frame. */
                if (!theron_v1_startup_c7_sprite_transfer_begin(&b->tia,&h->bus,
                        &h->cpu,jp,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            } else if (owns) {
                unsigned cycles=0;
                if (!theron_v1_startup_sprite_target_step(&h->bus,&h->cpu,&cycles,jp) ||
                    !cycles) return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && (b->startup_sprite_far || b->startup_c7_sprite_active)) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, mapper=jp?0x4505u:0x450bu;
            uint16_t clip_mapper=jp?0x44e7u:0x44edu;
            bool descriptor=(pc>=0xc200u && pc<0xc247u) ||
                (pc>=clip_mapper && pc<=clip_mapper+19u);
            if ((pc>=mapper && pc<=mapper+9u) || pc==0xc1dfu || pc==0xc1e2u ||
                (pc>=(jp?0x5981u:0x5983u) && pc<(jp?0x59a3u:0x59a5u)) ||
                pc==0xc39eu || pc==0xc3a5u ||
                (h->bus.mpr[6]==0x69u && descriptor)) {
                unsigned cycles=0;
                if (!theron_v1_startup_sprite_target_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (pc>=0xc247u && pc<=0xc2beu && h->bus.mpr[6]==0x69u) {
                unsigned cycles=0;
                if (!theron_v1_startup_sprite_clip_frame(&h->bus,&h->cpu,jp))
                    return boundary(b,0);
                TheronV1NativeClipDescriptorResult r=
                    theron_v1_native_scene_clip_descriptor_step(
                        &b->game.scene_clip_descriptor,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_CLIP_DESCRIPTOR_INVALID ||
                    (r==THERON_NATIVE_CLIP_DESCRIPTOR_RETURN &&
                     (h->cpu.pc!=0xc3a8u || h->cpu.sp!=0xe2u)))
                    return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_sprite_child_far &&
            h->bus.mpr[6]==0x6du && h->cpu.pc>=0xd70cu && h->cpu.pc<=0xd736u) {
            unsigned cycles=0;
            if (!theron_v1_startup_sprite_vdc_step(&h->bus,&h->cpu,&cycles,
                    b->startup_far_source.jp)) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_sprite_child_far &&
            h->bus.mpr[6]==0x6du &&
            h->cpu.pc>=(b->startup_far_source.jp?0xd909u:0xd944u) &&
            h->cpu.pc<=(b->startup_far_source.jp?0xd979u:0xd9b4u)) {
            unsigned cycles=0;
            if (!theron_v1_startup_sprite_child_step(&h->bus,&h->cpu,&cycles,
                    b->startup_far_source.jp)) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_sprite_far &&
            !b->startup_sprite_child_far && h->bus.mpr[6]==0x69u) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, first=jp?0x4a00u:0x4a06u,
                second=jp?0x4a06u:0x4a0cu;
            if (pc==first || pc==second || pc==second+1u || pc==second+3u) {
                unsigned cycles=0;
                if (!theron_v1_startup_sprite_tail_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_sprite_far &&
            (h->bus.mpr[6]==0x6bu ||
             (h->bus.mpr[6]==0x69u && h->cpu.pc==(b->startup_far_source.jp?0x49e1u:0x49e7u)))) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, base=jp?0x49b4u:0x49bau, mapper=jp?0x44e7u:0x44edu;
            if ((pc>=base && pc<=base+0x2du) || pc==base+0x55u ||
                (pc>=mapper && pc<=mapper+9u)) {
                unsigned cycles=0;
                if (!theron_v1_startup_49b4_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        /* The $D75E far call keeps its $6E return bank until the
         * $6A target and its children return through the far wrapper. */
        if (b->phase==BOOT_LOADED && b->startup_object_lookup_far &&
            h->bus.mpr[6]==0x6au &&
            h->cpu.pc>=(b->startup_far_source.jp?0xd2b7u:0xd2cau) &&
            h->cpu.pc<=(b->startup_far_source.jp?0xd304u:0xd317u)) {
            unsigned cycles=0;
            TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(
                &h->bus,&h->cpu,&cycles);
            if (r!=THERON_LOADED_ENTRY_STEP || !cycles) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_object_far && h->bus.mpr[6]==0x6au) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, helper=jp?0x453au:0x4540u, target=jp?0xd9fbu:0xda0eu;
            unsigned cycles=0;
            bool owned=false;
            if (pc>=helper && pc<=helper+61u) {
                if (!theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,jp,&cycles))
                    return boundary(b,0);
                owned=true;
            } else if (pc>=target && pc<=target+15u) {
                if (!theron_v1_startup_5d50_target_step(&h->bus,&h->cpu,&cycles,jp))
                    return boundary(b,0);
                owned=true;
            }
            if (owned) {
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && !b->startup_object_far &&
            h->bus.mpr[6]==0x6du && h->cpu.pc==(b->startup_far_source.jp?0x5d55u:0x5d57u)) {
            unsigned cycles=0;
            if (!theron_v1_startup_5d50_resume(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_target_far && !b->startup_object_far &&
            h->bus.mpr[6]==0x6du &&
            ((h->cpu.pc>=0xcf3au && h->cpu.pc<=0xcf6du) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x5ba3u:0x5ba5u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x5ba9u:0x5babu)))) {
            unsigned cycles=0;
            if (!theron_v1_startup_cf3a_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_play_far &&
            (b->startup_nested_far || b->startup_object_inner_far) && h->bus.mpr[6]==0x6cu) {
            bool jp=b->startup_far_source.jp;
            if (!b->startup_selected_reader_active && h->cpu.sp==0xe2u &&
                h->cpu.pc==(jp?0x51c5u:0x51cau))
                b->startup_selected_reader_active=true;
            if (!b->startup_selected_map4_active && h->cpu.sp==0xe4u &&
                h->cpu.pc==(jp?0x44f1u:0x44f7u))
                b->startup_selected_map4_active=true;
            if (b->startup_selected_reader_active || b->startup_selected_map4_active) {
                unsigned cycles=0;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles) return boundary(b,0);
                if (h->cpu.sp==0xe4u && h->cpu.pc==(jp?0x5267u:0x526cu))
                    b->startup_selected_reader_active=false;
                if (h->cpu.sp==0xe6u && h->cpu.pc==(jp?0x54cdu:0x54cfu))
                    b->startup_selected_map4_active=false;
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && (b->startup_object_far ||
            ((b->startup_nested_far || b->startup_object_inner_far) && b->startup_play_far)) &&
            h->bus.mpr[6]==0x6cu &&
            ((h->cpu.pc>=0xd3fdu && h->cpu.pc<=0xd40cu) || h->cpu.pc==0xd2edu || h->cpu.pc==0xd2f1u ||
             (h->cpu.pc>=0xd2f8u && h->cpu.pc<=0xd358u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x43bfu:0x43c2u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x43c2u:0x43c5u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x43c4u:0x43c7u) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x510cu:0x5111u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x5112u:0x5117u)) ||
             (h->cpu.pc>=0xd40du && h->cpu.pc<=0xd4b9u) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x54abu:0x54adu) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x54cdu:0x54cfu)) ||
             (h->cpu.pc>=(b->startup_far_source.jp?0x5262u:0x5267u) &&
              h->cpu.pc<=(b->startup_far_source.jp?0x5269u:0x526eu)))) {
            unsigned cycles=0;
            TheronV1StartupObjectResult r=theron_v1_startup_object_step(
                &h->bus,&h->cpu,&cycles,b->startup_far_source.jp);
            if (r==THERON_START_OBJECT_INVALID || !cycles) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_deep_far && !b->startup_nested_far &&
            h->bus.mpr[6]==0x6eu &&
            theron_v1_native_game_command_slot_frame(&h->bus,b->startup_far_source.jp)) {
            bool jp=b->startup_far_source.jp;
            uint16_t builder=jp?0x5142u:0x5147u;
            if (!b->startup_slot_builder_active && h->cpu.pc==builder &&
                (h->cpu.sp==0xe4u || h->cpu.sp==0xe2u || h->cpu.sp==0xe1u)) {
                uint8_t lo=0,hi=0;
                bool ok=b->game.scene_scan_enabled && b->game.scene_reference_enabled &&
                    b->game.scene_tile_helper.tag && !b->game.faulted &&
                    theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,1u),&lo) &&
                    theron_v1_scene_cold_bus_read(&h->bus,startup_stack(h->cpu.sp,2u),&hi);
                unsigned raw=(unsigned)(lo|((unsigned)hi<<8));
                if (ok && h->cpu.sp==0xe4u)
                    ok=raw==0xcac9u || raw==0xcc3bu || raw==0xcc66u;
                else if (ok && h->cpu.sp==0xe1u) {
                    uint8_t l2,h2;
                    ok=raw==(jp?0x5186u:0x518bu) &&
                        theron_v1_scene_cold_bus_read(&h->bus,0x21e4u,&l2) &&
                        theron_v1_scene_cold_bus_read(&h->bus,0x21e5u,&h2) &&
                        (unsigned)(l2|((unsigned)h2<<8))==0xcc4du;
                } else if (ok) {
                    uint8_t l2,h2;
                    ok=raw==(jp?0x5186u:0x518bu) &&
                        theron_v1_scene_cold_bus_read(&h->bus,0x21e5u,&l2) &&
                        theron_v1_scene_cold_bus_read(&h->bus,0x21e6u,&h2) &&
                        (unsigned)(l2|((unsigned)h2<<8))==0xcbfbu;
                }
                if (!ok) return boundary(b,0);
                b->startup_slot_builder_active=true;
            }
            if (b->startup_slot_builder_active) {
                unsigned cycles=0;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles) return boundary(b,0);
                if ((h->cpu.sp==0xe6u &&
                     (h->cpu.pc==0xcacau || h->cpu.pc==0xcc3cu)) ||
                    (h->cpu.sp==0xe6u && h->cpu.pc==0xcc67u) ||
                    ((h->cpu.sp==0xe4u || h->cpu.sp==0xe3u) && h->cpu.pc==(jp?0x5187u:0x518cu)))
                    b->startup_slot_builder_active=false;
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_deep_far && !b->startup_nested_far &&
            h->bus.mpr[6]==0x6eu &&
            theron_v1_native_game_command_slot_frame(&h->bus,b->startup_far_source.jp)) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, helper=jp?0x453au:0x4540u;
            uint16_t restore=jp?0x4578u:0x457eu;
            bool target=(pc>=0xca9au && pc<=0xcadeu) || pc==0xcae1u || pc==0xcae3u ||
                (pc>=0xcae6u && pc<0xcb46u) || (pc>=0xcbaau && pc<0xcbdfu) || (pc>=0xcbe1u && pc<0xcbebu) ||
                (pc>=0xcc80u && pc<=0xcc86u) ||
                pc==0xcbebu || pc==0xcbf2u || pc==0xcbf9u ||
                (pc>=0xcbfcu && pc<=0xcc39u) ||
                (pc>=0xcc3cu && pc<=0xcc7eu) ||
                (pc>=(jp?0x44e7u:0x44edu) && pc<=(jp?0x44f0u:0x44f6u) && h->cpu.sp>=0xe2u && h->cpu.sp<=0xe4u) ||
                (pc>=(jp?0x5179u:0x517eu) && pc<=(jp?0x5191u:0x5196u) &&
                 (h->cpu.sp==0xe4u || h->cpu.sp==0xe3u));
            bool transfer=pc>=helper && pc<restore;
            bool reverse=pc>=restore && pc<=restore+38u;
            if(target || transfer || reverse) {
                if (pc==0xcadeu || pc==0xcae3u || pc==0xcaf7u ||
                    pc==0xcb11u || pc==0xcbacu || pc==0xcb32u || pc==0xcbc4u || pc==0xcbd2u || pc==0xcc72u) {
                    TheronV1NativeGameTimed *g=&b->game;
                    if (!g->bound || g->faulted || !g->scene_chain_enabled ||
                        !g->scene_reference_enabled || g->irq.entered ||
                        g->scene_phase || g->scene_prelude_active ||
                        g->scene_prelude_remaining || g->colors_active ||
                        g->colors_remaining || t->service_wait || t->pending_master)
                        return boundary(b,0);
                }
                unsigned cycles=0;
                bool ok=target ? theron_v1_native_game_command_slot_step(&h->bus,&h->cpu,jp,&cycles) :
                    transfer ? theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,jp,&cycles) :
                    theron_v1_native_game_command_reference_restore_step(&h->bus,&h->cpu,jp,&cycles);
                if(!ok || !cycles) return boundary(b,0);
                if (pc==0xcadeu || pc==0xcae3u || pc==0xcaf7u ||
                    pc==0xcb11u || pc==0xcbacu || pc==0xcb32u || pc==0xcbc4u || pc==0xcbd2u || pc==0xcc72u) {
                    b->startup_scene_game=b->game;
                    b->startup_scene_game.service_pending=false;
                    b->startup_scene_game.display_done=false;
                    b->startup_scene_game.palette_done=false;
                    if (pc==0xcadeu) {
                        b->startup_scene_game.scene_command_ground_active=true;
                        b->startup_scene_game.scene_phase=36;
                    } else if (pc==0xcb11u) {
                        b->startup_scene_game.scene_command_lookup_active=true;
                        b->startup_scene_game.scene_phase=39;
                    } else {
                        b->startup_scene_game.scene_nested_return_pc=
                            pc==0xcae3u?0xcae6u:pc==0xcaf7u?0xcafau:
                            pc==0xcbacu?0xcbafu:pc==0xcb32u?0xcb35u:
                            pc==0xcbc4u?0xcbc7u:pc==0xcbd2u?0xcbd5u:0xcc75u;
                        b->startup_scene_game.scene_phase=38;
                    }
                    b->startup_scene_game.previous_p=p;
                    b->startup_scene_sp=0xe6u;
                    b->startup_scene_active=true;
                }
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_command_collision_far &&
            h->bus.mpr[6]==0x6bu) {
            /* The collision target calls a distinct inline helper. Its
             * block transfer retains the instruction boundary across frames. */
            if (h->cpu.pc==0x45cdu) return boundary(b,0);
            if (h->cpu.pc==0x45c3u) {
                if (!theron_v1_native_game_command_collision_transfer_begin(
                        &b->tia,&h->bus,&h->cpu,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            unsigned cycles=0;
            bool ok;
            if (h->cpu.pc==0xd12fu)
                ok=theron_v1_native_game_command_third_collision_step(&h->bus,&h->cpu,&cycles);
            else if (h->cpu.pc>=0xd132u && h->cpu.pc<=0xd198u)
                ok=theron_v1_native_game_command_collision_body_step(&h->bus,&h->cpu,&cycles);
            else
                ok=theron_v1_native_game_command_collision_inline_step(&h->bus,&h->cpu,&cycles);
            if (!ok || !cycles) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_command_far &&
            (h->bus.mpr[6]==0x6fu || b->startup_command_builder_active)) {
            bool jp=b->startup_far_source.jp;
            uint16_t pc=h->cpu.pc, helper=jp?0x453au:0x4540u, restore=jp?0x4578u:0x457eu;
            /* The second and third calls share the followup flag. Only the
             * US $C474 call carries the adjusted $C478 return. */
            uint8_t command_lo=0,command_hi=0;
            bool third=b->startup_command_followup_far && !jp &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21e5u,&command_lo) &&
                theron_v1_scene_cold_bus_read(&h->bus,0x21e6u,&command_hi) &&
                command_lo==0x78u && command_hi==0xc4u;
            if (third && (pc==0xd0b4u || pc==0xd0c6u)) {
                if (!theron_v1_native_game_command_third_transfer(&b->tia,&h->bus,&h->cpu,
                        jp,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            /* The two TII instructions retain the instruction boundary until
             * their clocked bus phases complete. IRQ arbitration occurs
             * before entry and after completion, never inside the transfer. */
            if (pc==0xdac9u || pc==0xdad0u) {
                if (!theron_v1_native_game_command_far_transfer_begin(
                        &b->tia,&h->bus,&h->cpu,jp,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                    return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (!b->startup_command_builder_active && pc==(jp?0x5142u:0x5147u)) {
                uint8_t lo,hi,caller_lo,caller_hi;
                if (h->cpu.sp!=0xddu ||
                    !theron_v1_native_game_command_far_target_frame(&h->bus,jp) ||
                    !b->game.scene_scan_enabled || !b->game.scene_reference_enabled ||
                    !b->game.scene_tile_helper.tag || b->game.faulted ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x21deu,&lo) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x21dfu,&hi) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x21e5u,&caller_lo) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x21e6u,&caller_hi) ||
                    (uint16_t)(lo|((uint16_t)hi<<8))!=
                        (third?0xd0c3u:((uint16_t)(caller_lo|((uint16_t)caller_hi<<8))==0xc45cu?0xdad9u:0xd08eu)))
                    return boundary(b,0);
                b->startup_command_builder_return=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
                b->startup_command_builder_active=true;
            }
            if (b->startup_command_builder_active) {
                unsigned cycles=0;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles) return boundary(b,0);
                if (r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN &&
                    h->cpu.sp==0xdfu && h->cpu.pc==b->startup_command_builder_return) {
                    b->startup_command_builder_active=false;
                    b->startup_command_post_active=!third;
                }
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_command_draw_builder_active) {
                unsigned cycles=0;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles) return boundary(b,0);
                if (r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN) {
                    if (h->cpu.pc!=0xd022u || h->cpu.sp!=0xdbu) return boundary(b,0);
                    b->startup_command_draw_builder_active=false;
                    b->startup_command_draw_active=true;
                }
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_command_draw_active) {
                if (h->cpu.pc==0xd049u) {
                    if (!theron_v1_command_draw_transfer(&b->tia,&h->bus,&h->cpu,jp,
                            b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                if (h->cpu.pc==0xd018u) {
                    if (!cdw_source(&h->bus,jp) || h->cpu.sp!=0xdbu ||
                        b->startup_far.active) return boundary(b,0);
                    b->startup_command_draw_active=false;
                    b->startup_command_draw_far=true; b->startup_phase=START_FAR;
                    return THERON_BOOT_BRIDGE_STEP;
                }
                unsigned cycles=0;
                if (!theron_v1_command_draw_step(&h->bus,&h->cpu,jp,&cycles) ||
                    !cycles) return boundary(b,0);
                if (h->cpu.pc==(jp?0x5142u:0x5147u) && h->cpu.sp==0xd9u) {
                    b->startup_command_draw_active=false;
                    b->startup_command_draw_builder_active=true;
                }
                if (h->cpu.pc==0xcfaeu) {
                    b->startup_command_draw_active=false;
                    b->startup_command_second_active=true;
                }
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_command_second_active) {
                unsigned cycles=0;
                if (!theron_v1_native_game_command_second_step(&h->bus,&h->cpu,jp,&cycles) ||
                    !cycles) return boundary(b,0);
                if (h->cpu.pc==restore && h->cpu.sp==0xe1u)
                    b->startup_command_second_active=false;
                /* The third command's nested $CF8F returns through the
                 * reverse gateway to $D108, not to the outer $457E frame.
                 * Resume its caller only after the actual RTS has popped
                 * $D107 and restored the original stack depth. */
                if (third && h->cpu.pc==0xd108u && h->cpu.sp==0xdfu)
                    b->startup_command_second_active=false;
                if (h->cpu.pc==0xcfb1u) {
                    b->startup_command_second_active=false;
                    b->startup_command_draw_active=true;
                }
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_command_post_active) {
                unsigned cycles=0;
                if (!theron_v1_native_game_command_builder_post_step(
                        &h->bus,&h->cpu,jp,&cycles)) return boundary(b,0);
                if (h->cpu.pc==(jp?0x44e7u:0x44edu) || h->cpu.pc==0xcf8fu) {
                    b->startup_command_post_active=false;
                    b->startup_command_post_mapper_active=h->cpu.pc!=0xcf8fu;
                    b->startup_command_second_active=h->cpu.pc==0xcf8fu;
                }
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_command_post_mapper_active) {
                unsigned cycles=0;
                uint8_t lo,hi;
                if (!theron_v1_native_game_command_far_target_frame(&h->bus,jp) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x21deu,&lo) ||
                    !theron_v1_scene_cold_bus_read(&h->bus,0x21dfu,&hi) ||
                    lo!=0xe4u || hi!=0xdau) return boundary(b,0);
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles) return boundary(b,0);
                if (h->cpu.pc==0xdae5u && h->cpu.sp==0xdfu) {
                    if (!theron_v1_native_command_scan_begin(&h->bus,&h->cpu,jp))
                        return boundary(b,0);
                    b->startup_command_post_mapper_active=false;
                    b->startup_command_scan_active=true;
                }
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (b->startup_command_scan_active) {
                if (pc==0xdb0au) {
                    if (!theron_v1_native_command_scan_transfer(&b->tia,&h->bus,&h->cpu,
                            jp,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u))
                        return boundary(b,0);
                    return step_loaded_tia(b,budget);
                }
                unsigned cycles=0;
                if (!theron_v1_native_command_scan_step(&h->bus,&h->cpu,jp,&cycles))
                    return boundary(b,0);
                if (h->cpu.pc==(jp?0x4578u:0x457eu) && h->cpu.sp==0xe1u)
                    b->startup_command_scan_active=false;
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            /* The third command's pointer reader has its own $D12B
             * return. Keep the builder under the source tile owner until
             * its actual RTS restores that reader frame. */
            if (third && pc==0x5d64u) {
                /* The far-entry owner executes the JSR and its inline
                 * descriptor, retaining the outer command frame. */
                if (!theron_v1_native_game_command_far_target_frame(&h->bus,false))
                    return boundary(b,0);
                b->startup_command_collision_far=true;
                b->startup_phase=START_FAR;
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (third && b->startup_command_third_pointer_builder_active) {
                uint8_t lo,hi;
                const uint16_t addresses[]={0x21dcu,0x21deu,0x21e0u};
                const uint16_t words[]={0x518bu,0xd12bu,0x457du};
                for (unsigned i=0;i<3u;i++)
                    if (!theron_v1_scene_cold_bus_read(&h->bus,addresses[i],&lo) ||
                        !theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(addresses[i]+1u),&hi) ||
                        (unsigned)(lo|((unsigned)hi<<8))!=words[i]) return boundary(b,0);
                unsigned cycles=0;
                TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                    &b->game.scene_tile_helper,&h->bus,&h->cpu,&cycles);
                if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles) return boundary(b,0);
                if (r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN &&
                    h->cpu.pc==0x518cu && h->cpu.sp==0xddu)
                    b->startup_command_third_pointer_builder_active=false;
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (third && pc>=0x517eu && pc<=0x5196u) {
                unsigned cycles=0;
                if (!theron_v1_native_game_command_third_pointer_step(
                        &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
                if (h->cpu.pc==0x5147u)
                    b->startup_command_third_pointer_builder_active=true;
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (third && (pc==0xd122u || pc==0xd12cu || pc==0xd133u ||
                pc==0xd14bu || pc==0xd155u)) {
                if (!theron_v1_native_game_command_third_draw_transfer(&b->tia,&h->bus,
                        &h->cpu,b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (third && (pc==0xd129u || pc==0xd13au || pc==0xd13du ||
                pc==0xd140u || pc==0xd143u || pc==0xd145u || pc==0xd147u ||
                pc==0xd149u || pc==0xd152u || pc==0xd176u)) {
                unsigned cycles=0;
                if (!theron_v1_native_game_command_third_draw_step(&h->bus,&h->cpu,&cycles) ||
                    !cycles) return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (third && ((pc>=0xd0e2u && pc<=0xd10au) ||
                (pc>=0x53c7u && pc<=0x53d2u) ||
                (pc>=0x582bu && pc<=0x583bu) ||
                (pc>=0x54d0u && pc<=0x54eeu) ||
                (pc>=0x5977u && pc<=0x5982u) ||
                (pc>=0x44f7u && pc<=0x4500u && h->cpu.sp<=0xd9u))) {
                unsigned cycles=0;
                if (!theron_v1_native_game_command_third_positive_step(
                        &h->bus,&h->cpu,&cycles) || !cycles) return boundary(b,0);
                if (h->cpu.pc==0xcf8fu) b->startup_command_second_active=true;
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (third && ((pc>=0x5476u && pc<=0x5489u) ||
                (pc>=0x44edu && pc<=0x4500u) || pc==0xd0d7u ||
                pc==0xd0dau || pc==0xd0dcu || pc==0xd0deu || pc==0xd0e0u ||
                (pc>=0xd10cu && pc<=0xd120u) || (pc>=0xd15cu && pc<=0xd179u))) {
                /* Leave the positive attribute and drawing branches to their
                 * separately guarded owners. */

                unsigned cycles=0;
                if (!theron_v1_native_game_command_third_address_step(
                        &h->bus,&h->cpu,jp,&cycles) || !cycles) return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            if (third && (pc==0xd0b0u || pc==0xd0bbu || pc==0xd0bdu || pc==0xd0bfu ||
                pc==0xd0c1u || pc==0xd0c4u || pc==0xd0cdu || pc==0xd0cfu ||
                pc==0xd0d1u || pc==0xd0d3u || pc==0xd0d5u)) {
                unsigned cycles=0;
                if (!theron_v1_native_game_command_third_step(&h->bus,&h->cpu,jp,&cycles) ||
                    !cycles) return boundary(b,0);
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
            bool target=pc==0xdac3u || pc==0xdac7u || pc==0xdad7u ||
                pc==0xd07fu || pc==0xd083u || pc==0xd085u ||
                pc==0xd087u || pc==0xd08au || pc==0xd08cu || pc==0xd0afu;
            bool transfer=pc>=helper && pc<restore;
            bool reverse=pc>=restore && pc<=restore+38u;
            if (target || transfer || reverse) {
                unsigned cycles=0;
                bool ok=target ? theron_v1_native_game_command_far_target_step(&h->bus,&h->cpu,jp,&cycles) :
                    transfer ? theron_v1_native_game_command_helper_step(&h->bus,&h->cpu,jp,&cycles) :
                    theron_v1_native_game_command_reference_restore_step(&h->bus,&h->cpu,jp,&cycles);
                if (!ok || !cycles) return boundary(b,0);
                if (h->cpu.pc==(jp?0x4622u:0x4628u) && h->cpu.sp==0xe3u)
                    b->startup_phase=START_RESTORE;
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && (b->startup_deep_far || b->startup_ground_far || b->startup_low_jp_deep) && h->bus.mpr[6]==0x6eu &&
            h->cpu.pc>=0xddb3u && h->cpu.pc<=0xddf0u) {
            unsigned cycles=0;
            TheronV1StartupDdb3Result r=theron_v1_startup_ddb3_step(
                &h->bus,&h->cpu,&cycles,b->startup_far_source.jp);
            if (r==THERON_DDB3_INVALID) return boundary(b,0);
            if (r==THERON_DDB3_RETURN && (b->startup_low_jp_deep ||
                (b->startup_ground_selected_glyph_far && b->startup_deep_far)))
                b->startup_phase=START_RESTORE;
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_play_far && !b->startup_deep_far &&
            h->bus.mpr[6]==0x6au && h->cpu.pc==(b->startup_far_source.jp?0x5d90u:0x5d92u)) {
            unsigned cycles=0;
            if (theron_v1_startup_5d97_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp)
                !=THERON_D55F_RETURN) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_ground_far &&
            (h->cpu.pc==(b->startup_far_source.jp?0xc764u:0xc772u) ||
             h->cpu.pc==(b->startup_far_source.jp?0xc76bu:0xc779u))) {
            bool jp=b->startup_far_source.jp;
            if (h->cpu.pc==(jp?0xc764u:0xc772u)) {
                if (!theron_v1_startup_ground_tail_transfer(&b->tia,&h->bus,&h->cpu,jp,
                        b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
                return step_loaded_tia(b,budget);
            }
            if (!theron_v1_startup_ground_tail_call(&h->bus,&h->cpu,jp)) return boundary(b,0);
            b->startup_ground_far=false;
            b->startup_ground_renderer_active=true;
            b->previous=p;
            b->remaining=7u*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_ground_far && h->bus.mpr[6]==0x6bu &&
            h->cpu.pc==(b->startup_far_source.jp?0x5d9cu:0x5d9eu)) {
            unsigned cycles=0;
            if (theron_v1_startup_5d97_step(&h->bus,&h->cpu,&cycles,b->startup_far_source.jp)
                !=THERON_D55F_RETURN) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_play_far && h->bus.mpr[6]==0x6cu &&
            (h->cpu.pc==(b->startup_far_source.jp?0x5d97u:0x5d99u) ||
             h->cpu.pc==(b->startup_far_source.jp?0x5d9cu:0x5d9eu))) {
            unsigned cycles=0;
            TheronV1StartupD55fResult r=theron_v1_startup_5d97_step(
                &h->bus,&h->cpu,&cycles,b->startup_far_source.jp);
            if (r==THERON_D55F_INVALID) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && b->startup_play_far && h->bus.mpr[6]==0x6cu &&
            theron_v1_startup_d55f_outer(&h->bus,b->startup_far_source.jp)) {
            bool jp=b->startup_far_source.jp;
            uint16_t helper=jp?0x453au:0x4540u, index=jp?0x5b8du:0x5b8fu;
            unsigned cycles=0;
            bool owned=false;
            if (h->cpu.pc>=helper && h->cpu.pc<=helper+61u) {
                if (!theron_v1_native_game_command_helper_step(
                        &h->bus,&h->cpu,jp,&cycles)) return boundary(b,0);
                owned=true;
            } else if (h->cpu.pc>=0xd4bau && h->cpu.pc<=0xd4e3u &&
                       (h->cpu.sp==0xefu || h->cpu.sp==0xeeu || h->cpu.sp==0xedu || h->cpu.sp==0xecu)) {
                if (!theron_v1_native_startup_digits_step(
                        &h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                owned=true;
            } else if (h->cpu.pc>=index && h->cpu.pc<=index+9u) {
                if (!theron_v1_native_startup_index_step(
                        &h->bus,&h->cpu,&cycles,jp)) return boundary(b,0);
                owned=true;
            }
            if (owned) {
                b->previous=p;
                b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
                return THERON_BOOT_BRIDGE_STEP;
            }
        }
        if (b->phase==BOOT_LOADED && b->startup_play_far && h->bus.mpr[6]==0x6cu &&
            h->cpu.pc>=0xd55fu && h->cpu.pc<0xd6aau) {
            unsigned cycles=0;
            TheronV1StartupD55fResult r=theron_v1_startup_d55f_step(
                &h->bus,&h->cpu,&cycles,b->startup_far_source.jp);
            if (r==THERON_D55F_INVALID) return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
            return THERON_BOOT_BRIDGE_STEP;
        }
        if (b->phase==BOOT_LOADED && h->cpu.pc==0x343fu) {
            if (!theron_v1_native_stage_343f_begin(&b->tia,&h->bus,&h->cpu,
                    b->speed==THERON_CPU_CLOCK_HIGH?3u:12u)) return boundary(b,0);
            return step_loaded_tia(b,budget);
        }
        if (b->phase==BOOT_LOADED && (h->cpu.pc==0x3446u ||
                (h->cpu.pc>=0x3404u && h->cpu.pc<=0x343eu))) {
            unsigned cycles=0;
            if (!theron_v1_native_stage_343f_step(&h->bus,&h->cpu,&cycles))
                return boundary(b,0);
            b->previous=p;
            b->remaining=(uint64_t)cycles*(b->speed==THERON_CPU_CLOCK_HIGH?3u:12u);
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
        /* The low-JP $D75E child returns directly to the far restore
         * with its saved $6E bank above the $D762 caller. */
        if (b->startup_object_lookup_far && b->startup_far_source.jp &&
            h->bus.mpr[6]==0x6au && h->cpu.pc==0x4622u && h->cpu.sp==0xd8u)
            b->startup_phase=START_RESTORE;
        if (b->startup_object_deep_far && b->startup_far_source.jp &&
            h->bus.mpr[6]==0x6eu && h->cpu.pc==0x4622u && h->cpu.sp==0xe0u)
            b->startup_phase=START_RESTORE;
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
        /* The loaded owner's RTS can land on the selected ground
         * return helper. Admit it only after the RTS clocks drain. */
        if (gr_cont_return_resume(&h->bus,&h->cpu,b->startup_far_source.jp)) {
            b->startup_ground_cont_phase=4u;
            b->phase=BOOT_LOADED;
            return THERON_BOOT_BRIDGE_STEP;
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
