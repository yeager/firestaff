#include "theron_v1_startup_cf3a.h"
#include "theron_v1_native_scene_us_render_fields.h"
#include "theron_v1_native_scene_us_render_resume.h"
#include "theron_v1_native_scene_us_render_finish.h"
#include "theron_v1_native_scene_us_render_bounds.h"
#include "theron_v1_native_scene_us_render_check.h"
#include "theron_v1_native_scene_us_render_service.h"
#include "theron_v1_native_scene_us_render.h"
#include "theron_v1_native_scene_us_b0a8.h"
#include "theron_v1_native_scene_us_b4b4.h"
#include "theron_v1_native_scene_us_b584.h"
#include "theron_v1_native_scene_us_b00b.h"
#include "theron_v1_native_scene_us_b0b0.h"
#include "theron_v1_native_scene_us_b5cf.h"
#include "theron_v1_native_scene_us_b651.h"
#include "theron_v1_native_scene_us_b71e.h"
#include "theron_v1_native_scene_us_b7f8.h"
#include "theron_v1_native_scene_us_b851.h"
#include "theron_v1_native_scene_us_b8aa.h"
#include "theron_v1_native_scene_us_b82c.h"
#include "theron_v1_native_scene_us_ac32.h"
#include "theron_v1_native_scene_actor_builder_frame.h"
#include "theron_v1_native_scene_jp_b025.h"
#include "theron_v1_native_scene_jp_b368.h"
#include "theron_v1_native_scene_jp_b69b.h"
#include "theron_v1_native_scene_jp_b775.h"
#include "theron_v1_native_scene_jp_db42.h"
#include "theron_v1_native_scene_jp_bscan.h"
#include "theron_v1_native_scene_jp_blookup.h"
#include "theron_v1_native_scene_jp_row_timed.h"
#include "theron_v1_native_scene_jp_row_return.h"
#include "theron_v1_native_scene_jp_row_second_timed.h"
#include "theron_v1_native_scene_jp_row_planes_timed.h"
#include "theron_v1_native_scene_jp_row_mask_timed.h"
#include "theron_v1_native_scene_jp_b29f.h"
#include "theron_v1_native_scene_jp_b29f_work.h"
#include "theron_v1_native_scene_jp_render.h"
#include "theron_v1_native_scene_jp_render_clip.h"
#include "theron_v1_native_scene_jp_render_fields.h"
#include "theron_v1_native_scene_jp_render_finish.h"
#include "theron_v1_native_scene_jp_render_bounds.h"
#include "theron_v1_native_scene_jp_render_check.h"
#include "theron_v1_native_scene_jp_render_transfer.h"
#include "theron_v1_native_scene_jp_render_service.h"
#include "theron_v1_native_scene_jp_render_restore.h"
#include "theron_v1_native_scene_jp_render_resume.h"
#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_native_main_glyph.h"
#include "theron_v1_startup_jp_live_glyph.h"
#include "theron_v1_startup_jp_selected_return.h"
#include "theron_v1_native_save_boot.h"
#include "theron_v1_native_startup_ddb3.h"
#include "theron_v1_startup_slot.h"
#include "theron_v1_startup_46f9.h"
#include "theron_v1_native_save_manager.h"
#include "theron_v1_native_startup_bounds.h"
#include "theron_v1_startup_cde0.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_5be4.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_lift_index_child.h"
#include "theron_v1_lift_visibility.h"
#include <string.h>
#include "theron_v1_syscard_vblank_wait.h"
#include "theron_v1_cold_startup_colors.h"

typedef struct { TheronV1SceneColdMappedBus *bus; bool failed; } LoadedFarBus;
static uint8_t loaded_far_read(void *ctx,uint16_t address)
{
    LoadedFarBus *io=ctx; uint8_t value=0;
    if(!theron_v1_scene_cold_bus_read(io->bus,address,&value)) io->failed=true;
    return value;
}
static void loaded_far_write(void *ctx,uint16_t address,uint8_t value)
{
    LoadedFarBus *io=ctx;
    if(!theron_v1_scene_cold_bus_write(io->bus,address,value)) io->failed=true;
}

/* The command's JSR and its short wrapper leave different raw return
 * words from the scene helper's ordinary reference caller. */
/* The selected slot's $5179 BSR enters $5142 with both the
 * pointer and far-call frames still stacked. The builder also uses
 * these words after its nested mapper calls return. */
static bool selected_slot_builder_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    const uint8_t frame[]={0x86,0x51,0xe4,0xca,0x21,0x46,0x6e,0x60,0x5d,
                           0xb4,0xc5};
    uint8_t v;
    if (!b || b->mpr[2]!=0x68u || b->mpr[6]!=0x6fu || sp!=0xe7u)
        return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(sp+i+1u)),&v) || v!=frame[i])
            return false;
    return true;
}
static bool command_reference_stack(TheronV1SceneColdMappedBus *b,uint8_t sp,
    uint16_t top,bool nested)
{
    uint8_t lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=top) return false;
    return !nested ||
        (theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+3u)),&lo) &&
         theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+4u)),&hi) &&
         lo==0x5au && hi==0xc2u);
}

bool theron_v1_native_game_timed_bind(TheronV1NativeGameTimed *g,
    TheronV1ColdStage2Timed *t,TheronV1NativeGameIrqSample sample,void *context,uint8_t p)
{
    if (!g || !t || !t->bound || !t->host || !t->audio || !sample ||
        t->busy || t->faulted || t->pending_master || t->service_wait) return false;
    memset(g,0,sizeof *g);
    g->timed=t; g->sample=sample; g->context=context;
    g->previous_p=p; g->bound=true;
    return true;
}

bool theron_v1_native_game_timed_enable_raster(TheronV1NativeGameTimed *g,
    const TheronV1NativeGameRasterSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !source || !source->ready)
        return false;
    if (g->pad_enabled && (source->jp ? 0x4346u : 0x4349u)!=g->pad_pc) return false;
    g->raster_source=*source;
    g->raster_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_palette(TheronV1NativeGameTimed *g,
    const TheronV1NativeGamePaletteSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->raster_enabled ||
        !source || !source->ready || source->jp!=g->raster_source.jp) return false;
    g->palette_source=*source;
    g->palette_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_display(TheronV1NativeGameTimed *g,
    const TheronV1NativeGameDisplaySource *display,const TheronV1NativeGameSpriteSource *sprite)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->palette_enabled ||
        !display || !display->ready || !display->map.ready || !sprite || !sprite->ready ||
        display->jp!=g->palette_source.jp || sprite->jp!=display->jp) return false;
    g->display_source=*display; g->sprite_source=*sprite; g->display_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_display_tail(TheronV1NativeGameTimed *g,
    const TheronV1NativeGameDisplayTailSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->display_enabled ||
        !source || !source->ready || source->jp!=g->display_source.jp) return false;
    g->display_tail_source=*source; g->display_tail_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_irq_return(TheronV1NativeGameTimed *g,
    const TheronV1NativeGameIrqReturnSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered ||
        !source || !source->ready ||
        (g->raster_enabled && source->jp!=g->raster_source.jp) ||
        (g->pad_enabled && (source->jp ? 0x434fu : 0x4352u)!=(uint16_t)(g->pad_pc+9u)))
        return false;
    g->irq_return_source=*source; g->irq_return_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_prelude(TheronV1NativeGameTimed *g,
    const TheronV1NativeScenePreludeSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered ||
        !source || source->tag!=UINT32_C(0x50524539) || g->scene_prelude_active)
        return false;
    g->scene_prelude_source=*source;
    g->scene_prelude_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_main(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneMainSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered ||
        !g->scene_prelude_enabled || g->scene_main_active || g->scene_main_waiting ||
        !source || source->tag!=UINT32_C(0x4d474131)) return false;
    g->scene_main_source=*source;
    g->scene_main_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_init(TheronV1NativeGameTimed *g,
    const TheronV1NativeMainInitSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_main_enabled ||
        g->scene_main_active || g->scene_main_waiting || g->scene_init_active ||
        !source || source->tag!=UINT32_C(0x4d494e31)) return false;
    g->scene_init_source=*source;
    g->scene_init_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_scene_main_resume(TheronV1NativeGameTimed *g,
    uint8_t previous_p)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_main_waiting ||
        g->scene_prelude_remaining || !g->timed || g->timed->pending_master ||
        !g->timed->host) return false;
    TheronV1SceneColdHost *host=g->timed->host;
    if (host->cpu.pc!=g->scene_main_resume_pc ||
        host->cpu.sp!=g->scene_main_resume_sp) return false;
    g->scene_main_waiting=false;
    g->scene_main_active=!g->scene_init_active && theron_v1_native_scene_main_owns(
        &g->scene_main_source,&host->bus,host->cpu.pc);
    g->previous_p=previous_p;
    return true;
}

bool theron_v1_native_game_timed_scene_main_handoff(TheronV1NativeGameTimed *g,
    uint8_t previous_p)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_main_enabled ||
        g->scene_main_active || g->scene_main_waiting || g->scene_prelude_remaining ||
        !g->timed || g->timed->busy || g->timed->faulted ||
        g->timed->pending_master || g->timed->service_wait || !g->timed->host ||
        g->timed->audio->line->between_frames) return false;
    TheronV1SceneColdHost *host=g->timed->host;
    if (host->cpu.pc!=0x4050u ||
        !theron_v1_native_scene_main_owns(&g->scene_main_source,&host->bus,host->cpu.pc))
        return false;
    g->service_pending=false;
    g->previous_p=previous_p;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_chain(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneA000Source *a,const TheronV1NativeSceneCameraSource *c,
    const TheronV1NativeSceneTileGateSource *gate,const TheronV1NativeSceneTileLookupSource *lookup)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_prelude_enabled ||
        g->scene_prelude_active || !a || !c || !gate || !lookup ||
        a->tag!=UINT32_C(0x4130304e) || c->tag!=UINT32_C(0x43414d4e) ||
        gate->tag!=UINT32_C(0x54494c47) || lookup->tag!=UINT32_C(0x544c4f4b) ||
        a->camera_pc!=c->transform_pc || gate->gate_pc!=a->camera_pc+0x87u ||
        lookup->lookup_pc!=gate->gate_pc-0x2au) return false;
    g->scene_a000=*a; g->scene_camera=*c; g->scene_gate=*gate; g->scene_lookup=*lookup;
    g->scene_chain_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_tail(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneA000ReturnSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_chain_enabled ||
        g->scene_prelude_active || g->scene_phase || !source ||
        source->tag!=UINT32_C(0x41305254) || source->tile_pc!=g->scene_gate.gate_pc)
        return false;
    g->scene_return=*source; g->scene_tail_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_setup(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneFlagMapSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_tail_enabled ||
        g->scene_prelude_active || g->scene_phase || !source ||
        source->tag!=UINT32_C(0x464d4150)) return false;
    g->scene_flag_map=*source; g->scene_setup_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_far(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneFarCallSource *far,const TheronV1NativeSceneClipEntrySource *clip)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_setup_enabled ||
        g->scene_prelude_active || g->scene_phase || !far || !clip ||
        far->tag!=UINT32_C(0x46415231) || clip->tag!=UINT32_C(0x43454e31) ||
        far->enter_pc!=(g->scene_flag_map.pc==0x43abu ? 0x5981u : 0x5983u))
        return false;
    g->scene_far=*far; g->scene_clip=*clip; g->scene_far_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_clip_chain(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneClipMapperSource *map,
    const TheronV1NativeSceneClipDescriptorSource *descriptor,
    const TheronV1NativeSceneClipBoundsSource *bounds,
    const TheronV1NativeSceneDrawPrefixSource *draw,
    const TheronV1NativeSceneClipFinishSource *finish)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_far_enabled ||
        g->scene_prelude_active || g->scene_phase || !map || !descriptor || !bounds ||
        !draw || !finish || map->tag!=UINT32_C(0x434d4150) ||
        descriptor->tag!=UINT32_C(0x43444531) || bounds->tag!=UINT32_C(0x43424e44) ||
        draw->tag!=UINT32_C(0x44525031) || finish->tag!=UINT32_C(0x43465431) ||
        map->mapper_pc!=(g->scene_far.enter_pc==0x5981u ? 0x44e7u : 0x44edu))
        return false;
    g->scene_clip_mapper=*map; g->scene_clip_descriptor=*descriptor;
    g->scene_clip_bounds=*bounds; g->scene_draw_prefix=*draw;
    g->scene_clip_finish=*finish; g->scene_clip_chain_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_bitmap_chain(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneBitmapSetupSource *bitmap,const TheronV1NativeSceneTileEntrySource *tile)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_clip_chain_enabled ||
        g->scene_prelude_active || g->scene_phase || !bitmap || !tile ||
        bitmap->tag!=UINT32_C(0x42535431) || tile->tag!=UINT32_C(0x54454e31) ||
        tile->mapper_pc!=g->scene_clip_mapper.mapper_pc)
        return false;
    g->scene_bitmap_setup=*bitmap; g->scene_tile_entry=*tile;
    g->scene_bitmap_chain_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_tile_planes(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneTilePlanesSource *planes)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_bitmap_chain_enabled ||
        g->scene_prelude_active || g->scene_phase || !planes ||
        planes->tag!=UINT32_C(0x54504c31) ||
        planes->map3_pc!=g->scene_tile_entry.mapper_pc ||
        planes->map5_pc!=(uint16_t)(planes->map3_pc+0x14u))
        return false;
    g->scene_tile_planes=*planes; g->scene_tile_planes_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_tile_render(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneTileAddressSource *address,
    const TheronV1NativeSceneVdcKernelSource *kernel,const TheronV1NativeSceneTileCursorSource *cursor)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_tile_planes_enabled ||
        g->scene_prelude_active || g->scene_phase || !address || !kernel || !cursor ||
        address->tag!=UINT32_C(0x54414431) || kernel->tag!=UINT32_C(0x564b5231) ||
        cursor->tag!=UINT32_C(0x54435531) ||
        address->map3_pc!=g->scene_tile_planes.map3_pc ||
        address->map5_pc!=g->scene_tile_planes.map5_pc)
        return false;
    g->scene_tile_address=*address; g->scene_vdc_kernel=*kernel;
    g->scene_tile_cursor=*cursor; g->scene_tile_render_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_row_call(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneRowCallSource *row)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_tile_render_enabled ||
        g->scene_prelude_active || g->scene_phase || !row || row->tag!=UINT32_C(0x524f5731))
        return false;
    g->scene_row_call=*row; g->scene_row_call_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_row_resume(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneRowResumeSource *row)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_row_call_enabled ||
        g->scene_prelude_active || g->scene_phase || !row || row->tag!=UINT32_C(0x52534d31))
        return false;
    g->scene_row_resume=*row; g->scene_row_resume_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_far_sequence(TheronV1NativeGameTimed *g)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_far_enabled ||
        g->scene_prelude_active || g->scene_phase) return false;
    g->scene_far_sequence_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_subentry(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneSubentrySource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_far_sequence_enabled ||
        g->scene_prelude_active || g->scene_phase || !source || source->tag!=UINT32_C(0x53554231))
        return false;
    g->scene_subentry=*source; g->scene_subentry_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_subwrap(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneSubbodySource *body,const TheronV1NativeSceneSubwrapSource *wrap)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_subentry_enabled ||
        g->scene_prelude_active || g->scene_phase || !body || !wrap ||
        body->tag!=UINT32_C(0x53424431) || wrap->tag!=UINT32_C(0x53575231) ||
        body->wrapper_pc!=g->scene_subentry.wrapper_pc || wrap->pc!=body->wrapper_pc) return false;
    g->scene_subbody=*body; g->scene_subwrap=*wrap; g->scene_subwrap_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_subcalls(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneTileHelperSource *helper)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_subwrap_enabled ||
        g->scene_prelude_active || g->scene_phase || !helper || helper->tag!=UINT32_C(0x54485031))
        return false;
    g->scene_tile_helper=*helper; g->scene_subcalls_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_reference(TheronV1NativeGameTimed *g,
    const TheronV1NativeSceneReferenceSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_subcalls_enabled ||
        g->scene_prelude_active || g->scene_phase || !source ||
        source->tag!=UINT32_C(0x52454631) ||
        source->entry_pc!=g->scene_tile_helper.next_pc ||
        source->trampoline_pc!=g->scene_tile_helper.trampoline_pc ||
        source->lookup_pc!=g->scene_lookup.lookup_pc ||
        source->lookup_pc!=g->scene_gate.gate_pc-0x2au) return false;
    g->scene_reference=*source; g->scene_reference_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_enable_scene_scan_prefix(TheronV1NativeGameTimed *g)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->scene_reference_enabled ||
        g->scene_prelude_active || g->scene_phase) return false;
    g->scene_scan_enabled=true;
    return true;
}

bool theron_v1_native_game_timed_scene_far_resume(TheronV1NativeGameTimed *g,uint8_t p)
{
    if (!g || !g->bound || g->faulted || !g->scene_far_enabled ||
        !g->scene_prelude_call || g->irq.entered || g->scene_prelude_remaining ||
        (g->scene_phase!=13 && g->scene_phase!=14 && g->scene_phase!=20 && g->scene_phase!=22 && g->scene_phase!=26) ||
        (g->scene_phase==14 && g->scene_bitmap_chain_enabled) ||
        (g->scene_phase==13 && g->scene_clip_chain_enabled)) return false;
    TheronV1ColdCpu *c=&g->timed->host->cpu;
    TheronV1SceneColdMappedBus *b=&g->timed->host->bus;
    if (c->pc!=(g->scene_phase==13 ? 0xc1e5u : 0xc1f4u) ||
        c->sp!=g->scene_far_return_sp || b->mpr[2]!=0x68u || b->mpr[6]!=0x69u)
        return false;
    g->previous_p=p; g->scene_phase=11; g->scene_prelude_call=false;
    return true;
}

bool theron_v1_native_game_timed_enable_colors_wait(TheronV1NativeGameTimed *g)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || g->service_pending)
        return false;
    g->colors_enabled=true;
    return true;
}

/* Return 0 after a complete instruction, 1 at a frame, -1 on failure. */
static int colors_wait_step(TheronV1NativeGameTimed *g,
    TheronV1CpuClockSpeed speed,uint64_t budget)
{
    TheronV1ColdStage2Timed *t=g->timed;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    if (!theron_v1_host_line_clock_can_advance(t->audio->line,8u*ratio,budget))
        return -1;
    TheronV1AdpcmSchedule probe=*t->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,8u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        return -1;
    TheronV1ColdCpu after=t->host->cpu;
    unsigned cycles=0;
    if (!theron_v1_syscard_vblank_wait_step(&t->host->bus,&after,&cycles) || cycles>8)
        return -1;
    g->previous_p=t->host->cpu.p;
    t->host->cpu=after;
    uint8_t low;
    if (!theron_v1_scene_cold_bus_read(&t->host->bus,0x40f8,&low)) return -1;
    uint16_t resumed=low==0xb2 ? 0x4bb8u : low==0x4d ? 0x4b53u : 0u;
    if (!resumed) return -1;
    if (after.pc==resumed) {
        /* Validate the original live JSR frame against the actual RTS. */
        t->host->cpu=g->colors_entry;
        if (!theron_v1_cold_stage2_timed_colors_resume(t,&after)) return -1;
        g->colors_active=false;
    }
    g->colors_remaining=(uint64_t)cycles*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        t->audio,g->colors_remaining,budget,&used);
    g->colors_remaining-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return 1;
    return r==THERON_V1_CLOCK_BRIDGE_ADVANCED ? 0 : -1;
}

bool theron_v1_native_game_timed_service_resume(TheronV1NativeGameTimed *g,uint8_t p)
{
    if (!g || !g->bound || g->faulted || !g->service_pending ||
        g->timed->busy || g->timed->service_wait || g->timed->pending_master ||
        g->timed->audio->line->between_frames) return false;
    g->previous_p=p; g->service_pending=false;
    return true;
}

/* Regional Track 02 game IRQ1 entry, authenticated by
 * theron_v1_system_irq1_source_read. Execute the live prologue and the
 * VDC status test. The status read acknowledges the live VDC once.
 * A clear bit transfers ownership to the next game handler. */
static bool game_irq_code(TheronV1SceneColdMappedBus *bus,uint16_t base)
{
    static const uint8_t code[]={0x48,0x5a,0xda,0xad,0,0,0x29,4,
        0xf0,4,0xfa,0x7a,0x68,0x40};
    uint8_t v;
    if ((base!=0x42bcu && base!=0x42bfu) || bus->mpr[0]!=0xffu ||
        bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(base+i),&v) ||
            v!=code[i]) return false;
    return true;
}

/* Return 0 after a step, 1 at the unimplemented branch target, 2 after
 * RTI, and -1 on failure. Clock remainders survive frame boundaries. */
static int game_irq_step(TheronV1NativeGameTimed *g,
    TheronV1CpuClockSpeed speed,uint64_t budget)
{
    TheronV1ColdStage2Timed *t=g->timed;
    TheronV1SceneColdMappedBus *bus=&t->host->bus;
    TheronV1ColdCpu *cpu=&t->host->cpu;
    if (g->game_irq_remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            t->audio,g->game_irq_remaining,budget,&used);
        g->game_irq_remaining-=used;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME)
            return -1;
        if (g->game_irq_remaining) return 0;
    }
    if (g->game_irq_end) return (int)g->game_irq_end;
    if (!g->game_irq_base) {
        if (!game_irq_code(bus,cpu->pc)) return 1;
        g->game_irq_base=cpu->pc;
    }
    unsigned offset=(unsigned)(uint16_t)(cpu->pc-g->game_irq_base);
    unsigned cycles;
    switch (offset) {
    case 0: case 1: case 2: cycles=3; break;
    case 3: cycles=6; break;
    case 6: cycles=2; break;
    case 8: cycles=(cpu->p&2u) ? 4 : 2; break;
    case 10: case 11: case 12: cycles=4; break;
    case 13: cycles=7; break;
    default: return -1;
    }
    uint64_t ticks=cycles*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
    if (!theron_v1_host_line_clock_can_advance(t->audio->line,ticks,budget))
        return -1;
    TheronV1AdpcmSchedule probe=*t->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
        return -1;
    TheronV1ColdCpu c=*cpu;
    uint8_t v;
    if (offset<=2) {
        v=offset==0 ? c.a : offset==1 ? c.y : c.x;
        if (!theron_v1_scene_cold_bus_write(bus,(uint16_t)(0x2100u|c.sp),v))
            return -1;
        c.sp--; c.pc++;
    } else if (offset==3) {
        if (!theron_v1_scene_cold_bus_read(bus,0,&c.a)) return -1;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc+=3;
    } else if (offset==6) {
        c.a&=4u;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a ? 0u : 2u));
        c.pc+=2;
    } else if (offset==8) {
        if (c.p&2u) {
            c.pc=(uint16_t)(g->game_irq_base+14u);
            g->game_irq_end=1;
        } else c.pc+=2;
    } else if (offset<=12) {
        c.sp++;
        if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|c.sp),&v))
            return -1;
        if (offset==10) c.x=v; else if (offset==11) c.y=v; else c.a=v;
        c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
        c.pc++;
    } else {
        uint8_t p,lo,hi;
        if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|++c.sp),&p) ||
            !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|++c.sp),&lo) ||
            !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|++c.sp),&hi))
            return -1;
        c.p=p; c.pc=(uint16_t)(lo|((uint16_t)hi<<8));
        g->game_irq_end=2;
    }
    /* RTI updates the HuC6280 interrupt sample immediately. */
    g->previous_p=g->game_irq_end==2 ? c.p : cpu->p;
    *cpu=c;
    g->game_irq_remaining=ticks;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        t->audio,ticks,budget,&used);
    g->game_irq_remaining-=used;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME)
        return -1;
    return g->game_irq_remaining ? 0 : (int)g->game_irq_end;
}

bool theron_v1_native_game_timed_enable_pad(TheronV1NativeGameTimed *g,
    const TheronV1HostPadSource *pad,const TheronV1HostIrqTailSource *tail)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !pad || !tail ||
        !pad->ready || !tail->ready || pad->jp!=tail->jp ||
        (g->raster_enabled && g->raster_source.jp!=pad->jp)) return false;
    g->pad_enabled=true;
    /* Region and entry are retained independently of the borrowed sources. */
    g->pad_pc=pad->jp ? 0x4346u : 0x4349u;
    return true;
}

static const uint8_t pad_code[]={
  0xa9,1,0x8d,0,0x10,0xa9,3,0x8d,0,0x10,0xa9,1,0x8d,0,0x10,
  0x48,0x68,0xad,0,0x10,0x0a,0x0a,0x0a,0x0a,0x8d,0xb8,0x28,
  0xa9,0,0x8d,0,0x10,0x48,0x68,0xad,0,0x10,0x29,0x0f,
  0x0d,0xb8,0x28,0x49,0xff,0x8d,0xb8,0x28,0xc9,0x0f,
  0xd0,3,0x4c,0,0xe0,0x60};
static bool pad_matches(TheronV1SceneColdMappedBus *b,uint16_t pc,
    const uint8_t *code,size_t n)
{
    uint8_t v;
    for (size_t i=0;i<n;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(pc+i),&v) || v!=code[i])
            return false;
    return true;
}
static void pad_nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u));
}
static bool pad_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    c->sp--; return true;
}
static bool pad_pull(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    c->sp++;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),v);
}
static uint16_t pad_sub(uint16_t entry) { return entry==0x4346u ? 0x44b0u : 0x44b6u; }
static uint16_t pad_gate(uint16_t entry) { return entry==0x4346u ? 0x4701u : 0x4707u; }

static bool pad_begin(TheronV1NativeGameTimed *g,TheronV1CpuClockSpeed speed)
{
    TheronV1SceneColdHost *h=g->timed->host;
    TheronV1SceneColdMappedBus *b=&h->bus;
    uint16_t entry=g->pad_pc,sub=pad_sub(entry),gate=pad_gate(entry);
    uint8_t call[]={0x20,(uint8_t)sub,(uint8_t)(sub>>8),
        0xee,0xb7,0x28,0x20,(uint8_t)gate,(uint8_t)(gate>>8)};
    static const uint8_t gate_code[]={0xad,0x22,0x29,0xf0,4,0xee,0x27,0x29,0x60};
    if (h->cpu.pc!=entry || (h->cpu.p&0x24u)!=4u || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || !pad_matches(b,entry,call,sizeof call) ||
        !pad_matches(b,sub,pad_code,sizeof pad_code) ||
        !pad_matches(b,gate,gate_code,sizeof gate_code)) return false;
    g->pad_speed=speed; g->pad_active=true; g->pad_boundary=false;
    return true;
}

/* Return 1 at the reset, joypad continuation or IRQ epilogue boundary.
 * One instruction is committed per step, with clock remainder retained. */
static int pad_step(TheronV1NativeGameTimed *g,uint64_t budget)
{
    TheronV1ColdStage2Timed *t=g->timed;
    TheronV1SceneColdMappedBus *b=&t->host->bus;
    TheronV1ColdCpu c=t->host->cpu;
    if (g->pad_remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            t->audio,g->pad_remaining,budget,&used);
        g->pad_remaining-=used;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME)
            return -1;
        if (g->pad_remaining) return 0;
    }
    if (g->pad_boundary) return 1;
    uint16_t entry=g->pad_pc,sub=pad_sub(entry),gate=pad_gate(entry);
    unsigned cycles=0;
    uint8_t v=0;
    if (c.pc==entry || c.pc==(uint16_t)(entry+6u)) cycles=7;
    else if (c.pc==(uint16_t)(entry+3u)) cycles=7;
    else if (c.pc==gate) cycles=5;
    else if (c.pc==(uint16_t)(gate+3u)) cycles=(c.p&2u)?4:2;
    else if (c.pc==(uint16_t)(gate+5u)) cycles=7;
    else if (c.pc==(uint16_t)(gate+8u)) cycles=7;
    else if (c.pc>=sub && c.pc<sub+sizeof pad_code) {
        switch (c.pc-sub) {
        case 0: case 5: case 10: case 27: case 37: case 42: case 47: cycles=2; break;
        case 2: case 7: case 12: case 17: case 24: case 29:
        case 34: case 39: case 44: cycles=5; break;
        case 15: case 32: cycles=3; break;
        case 16: case 33: cycles=4; break;
        case 20: case 21: case 22: case 23: cycles=2; break;
        case 49: cycles=(c.p&2u)?2:4; break;
        case 51: cycles=4; break;
        case 54: cycles=7; break;
        default: return -1;
        }
    } else return -1;
    uint64_t ticks=cycles*(g->pad_speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
    if (!theron_v1_host_line_clock_can_advance(t->audio->line,ticks,budget)) return -1;
    TheronV1AdpcmSchedule probe=*t->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
        return -1;
    uint8_t old_p=c.p;
    if (c.pc==entry || c.pc==(uint16_t)(entry+6u)) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!pad_push(b,&c,(uint8_t)(ret>>8)) || !pad_push(b,&c,(uint8_t)ret)) return -1;
        c.pc=c.pc==entry ? sub : gate;
    } else if (c.pc==(uint16_t)(entry+3u) || c.pc==(uint16_t)(gate+5u)) {
        uint16_t a=c.pc==(uint16_t)(entry+3u) ? 0x28b7u : 0x2927u;
        if (!theron_v1_scene_cold_bus_read(b,a,&v)) return -1;
        v++;
        if (!theron_v1_scene_cold_bus_write(b,a,v)) return -1;
        pad_nz(&c,v); c.pc+=3;
    } else if (c.pc==gate) {
        if (!theron_v1_scene_cold_bus_read(b,0x2922,&c.a)) return -1;
        pad_nz(&c,c.a); c.pc+=3;
    } else if (c.pc==(uint16_t)(gate+3u)) {
        c.pc+=(c.p&2u)?6:2;
        if (c.p&2u) g->pad_boundary=true;
    } else if (c.pc==(uint16_t)(gate+8u) || c.pc==(uint16_t)(sub+54u)) {
        uint8_t lo,hi;
        if (!pad_pull(b,&c,&lo) || !pad_pull(b,&c,&hi)) return -1;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        if (c.pc!=(uint16_t)(entry+(t->host->cpu.pc==gate+8u ? 9u : 3u))) return -1;
        if (t->host->cpu.pc==gate+8u) g->pad_boundary=true;
    } else {
        unsigned off=(uint16_t)(c.pc-sub);
        switch (off) {
        case 0: case 5: case 10: case 27:
            c.a=off==0 || off==10 ? 1u : off==5 ? 3u : 0u;
            pad_nz(&c,c.a); c.pc+=2; break;
        case 2: case 7: case 12: case 29:
            if (!theron_v1_scene_cold_bus_write(b,0x1000,c.a)) return -1;
            c.pc+=3; break;
        case 15: case 32:
            if (!pad_push(b,&c,c.a)) return -1;
            c.pc++; break;
        case 16: case 33:
            if (!pad_pull(b,&c,&c.a)) return -1;
            pad_nz(&c,c.a); c.pc++; break;
        case 17: case 34:
            if (!theron_v1_scene_cold_bus_read(b,0x1000,&c.a)) return -1;
            pad_nz(&c,c.a); c.pc+=3; break;
        case 20: case 21: case 22: case 23:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            pad_nz(&c,c.a); c.pc++; break;
        case 24: case 44:
            if (!theron_v1_scene_cold_bus_write(b,0x28b8,c.a)) return -1;
            c.pc+=3; break;
        case 37: c.a&=15u; pad_nz(&c,c.a); c.pc+=2; break;
        case 39:
            if (!theron_v1_scene_cold_bus_read(b,0x28b8,&v)) return -1;
            c.a|=v; pad_nz(&c,c.a); c.pc+=3; break;
        case 42: c.a^=255u; pad_nz(&c,c.a); c.pc+=2; break;
        case 47:
            v=(uint8_t)(c.a-15u);
            c.p=(uint8_t)((c.p&~1u)|(c.a>=15u?1u:0u));
            pad_nz(&c,v); c.pc+=2; break;
        case 49:
            c.pc+=(c.p&2u)?2:5; break;
        case 51: c.pc=0xe000u; g->pad_boundary=true; break;
        default: return -1;
        }
    }
    g->previous_p=old_p; t->host->cpu=c; g->pad_remaining=ticks;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        t->audio,ticks,budget,&used);
    g->pad_remaining-=used;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME)
        return -1;
    return g->pad_remaining ? 0 : (int)g->pad_boundary;
}

bool theron_v1_native_game_timed_enable_joypad(TheronV1NativeGameTimed *g,
    const TheronV1NativeJoypadSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !source || !source->ready ||
        !g->pad_enabled || g->pad_pc!=(source->jp ? 0x4346u : 0x4349u)) return false;
    g->joy_source=*source; g->joy_enabled=true; return true;
}

bool theron_v1_native_game_timed_enable_direction(TheronV1NativeGameTimed *g,
    const TheronV1NativeGameDirectionSource *source)
{
    if (!g || !g->bound || g->faulted || g->irq.entered || !g->joy_enabled ||
        !source || !source->ready || source->jp!=g->joy_source.jp) return false;
    g->direction_source=*source; g->direction_enabled=true; return true;
}

static uint16_t joy_base(bool jp) { return jp ? 0x470au : 0x4710u; }
static uint16_t joy_map(bool jp) { return jp ? 0x4505u : 0x450bu; }
static bool joy_begin(TheronV1NativeGameTimed *g)
{
    TheronV1SceneColdHost *h=g->timed->host;
    bool jp=g->joy_source.jp;
    uint8_t code[]={0xad,0x0d,0x29,0xc9,0,0xd0,7,0xad,0xb8,0x28,0x29,0x0f,0xd0,0x0a,
        0xa9,3,0x20,0x05,0x45,0x20,0x6b,0xd2,0x80,6,0x9c,0x20,0x29,0x9c,0x21,0x29};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x40,0x68,0x28,0x60};
    if (!jp) { code[17]=0x0b; code[20]=0x79; }
    if (!g->joy_source.ready || h->cpu.pc!=joy_base(jp) ||
        (h->cpu.p&0x2cu)!=4u || h->bus.mpr[0]!=0xff || h->bus.mpr[1]!=0xf8 ||
        !pad_matches(&h->bus,joy_base(jp),code,sizeof code) ||
        !pad_matches(&h->bus,joy_map(jp),mapper,sizeof mapper)) return false;
    g->joy_active=true; g->joy_boundary=false; return true;
}
/* 2 requests the source MPR helper, 1 transfers the callee/post boundary. */
static int joy_step(TheronV1NativeGameTimed *g,TheronV1CpuClockSpeed speed,uint64_t budget)
{
    TheronV1ColdStage2Timed *t=g->timed;
    TheronV1SceneColdMappedBus *b=&t->host->bus;
    TheronV1ColdCpu c=t->host->cpu;
    if (g->joy_remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            t->audio,g->joy_remaining,budget,&used);
        g->joy_remaining-=used;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME)
            return -1;
        if (g->joy_remaining) return 0;
    }
    if (g->joy_boundary) return 1;
    if (g->map.active) return 0;
    if (c.pc==joy_map(g->joy_source.jp)) return 2;
    uint16_t base=joy_base(g->joy_source.jp);
    unsigned off=(uint16_t)(c.pc-base),cycles;
    switch (off) {
    case 0: case 7: cycles=5; break;
    case 3: case 10: case 14: cycles=2; break;
    case 5: case 12: cycles=(c.p&2u)?2:4; break;
    case 16: case 19: cycles=7; break;
    case 24: case 27: cycles=5; break;
    default: return -1;
    }
    uint64_t ticks=cycles*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
    if (!theron_v1_host_line_clock_can_advance(t->audio->line,ticks,budget)) return -1;
    TheronV1AdpcmSchedule probe=*t->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
        return -1;
    uint8_t old_p=c.p,v;
    switch (off) {
    case 0: case 7:
        if (!theron_v1_scene_cold_bus_read(b,off ? 0x28b8u : 0x290du,&c.a)) return -1;
        pad_nz(&c,c.a); c.pc+=3; break;
    case 3:
        c.p=(uint8_t)((c.p&~1u)|1u); pad_nz(&c,c.a); c.pc+=2; break;
    case 5: case 12: c.pc+=(c.p&2u)?2u:(off==5 ? 9u : 12u); break;
    case 10: c.a&=15u; pad_nz(&c,c.a); c.pc+=2; break;
    case 14: c.a=3; pad_nz(&c,c.a); c.pc+=2; break;
    case 16: case 19: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!pad_push(b,&c,(uint8_t)(ret>>8)) || !pad_push(b,&c,(uint8_t)ret)) return -1;
        c.pc=off==16 ? joy_map(g->joy_source.jp) : (g->joy_source.jp?0xd26bu:0xd279u);
        if (off==19) g->joy_boundary=true;
        break;
    }
    case 24: case 27:
        v=0;
        if (!theron_v1_scene_cold_bus_write(b,off==24?0x2920u:0x2921u,v)) return -1;
        c.pc+=3; if (off==27) g->joy_boundary=true; break;
    default: return -1;
    }
    g->previous_p=old_p; t->host->cpu=c; g->joy_remaining=ticks;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        t->audio,ticks,budget,&used);
    g->joy_remaining-=used;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED && r!=THERON_V1_CLOCK_BRIDGE_FRAME)
        return -1;
    return g->joy_remaining ? 0 : (int)g->joy_boundary;
}

/* Two-byte command copies use the same resumable RAM transfer clock
 * as the outline. The CPU remains at the TII until the transfer completes. */
/* The position commit copies the staged coordinates to the live actor.
 * The CPU remains at $C1FC until all memory-transfer clocks have elapsed. */
static bool scene_pose_commit_tii_begin(TheronV1NativeGameTimed *g,
    TheronV1CpuClockSpeed speed)
{
    TheronV1ColdStage2Timed *t=g->timed;
    TheronV1SceneColdMappedBus *b=&t->host->bus;
    const TheronV1ColdCpu *cpu=&t->host->cpu;
    static const uint8_t code[]={0x73,0xb4,0x20,0x40,0x20,0x02,0x00};
    uint8_t v;
    if ((!g->direction_enabled && !(g->scene_init_active &&
        g->scene_init.target==0xc141u)) || g->scene_tii.active || g->irq.entered ||
        cpu->pc!=0xc1fcu || (cpu->p&0x28u) || b->mpr[1]!=0xf8u ||
        b->mpr[6]!=0x6eu) return false;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+j),&v) ||
            v!=code[j]) return false;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20b4u,.dst=0x2040u,.mode=3,
        .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
    return true;
}

#include "theron_v1_scene_init_play_attribute.h"
#include "theron_v1_scene_init_us_play_attribute.h"

static bool scene_command_tii_begin(TheronV1NativeGameTimed *g,
    TheronV1CpuClockSpeed speed)
{
    TheronV1ColdStage2Timed *t=g->timed;
    TheronV1SceneColdMappedBus *b=&t->host->bus;
    const TheronV1ColdCpu *cpu=&t->host->cpu;
    uint16_t pc=cpu->pc, dst=pc==0xc44fu ? 0x27cdu : 0x2036u;
    const uint8_t code[]={0x73,0xba,0x20,(uint8_t)dst,(uint8_t)(dst>>8),2,0};
    uint8_t v,lo,hi;
    bool postwait_copy=!g->pose_far.phase &&
        g->pose_far.caller==0xc554u && pc==0xc14fu;
    if (postwait_copy) {
        uint8_t sp=cpu->sp;
        if (g->scene_tii.active || g->irq.entered || (cpu->p&0x28u) ||
            b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            (sp!=0xe6u && sp!=0xefu) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+3u)),&hi) ||
            lo!=(sp==0xefu?0x95u:0x61u) || hi!=(sp==0xefu?0xc5u:0xc1u)) return false;
        if (sp==0xefu) {
            const uint8_t outer[]={0x4d,0xc1,g->direction_source.jp?0x77:0x7d,0x45,
                g->direction_source.jp?0x21:0x27,0x46,0x69,
                g->direction_source.jp?0x89:0x8b,0x5d,
                g->direction_source.jp?0x09:0x0c,0x42,0x3f,0x40};
            static const uint8_t call[]={0x20,0x4e,0xc1};
            for (unsigned j=0;j<sizeof outer;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f3u+j),&v) ||
                    v!=outer[j]) return false;
            for (unsigned j=0;j<sizeof call;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xc593u+j),&v) ||
                    v!=call[j]) return false;
        }
        for (unsigned j=0;j<sizeof code;j++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(pc+j),&v) || v!=code[j])
                return false;
        unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20ba,.dst=0x2036,.mode=3,
            .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
        memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
        return true;
    }
    bool init_copy=g->scene_init_active && !g->scene_init.inner &&
        g->scene_init.target==0xc141u && pc==0xc14fu &&
        g->scene_phase!=72u;
    bool slot_copy=g->scene_phase==81u && g->pose_far.caller==(g->direction_source.jp?0x5d5cu:0x5d5eu) &&
        !g->pose_far.phase && pc==0xc14fu;
    if (g->scene_tii.active || (!init_copy && !slot_copy && !g->scene_command_reference_active) ||
        (!init_copy && !slot_copy && g->scene_phase!=72u &&
         !((g->scene_phase==75u || g->scene_phase==77u || g->scene_phase==79u) && pc==0xc14fu)) ||
        (pc!=0xc44fu && pc!=0xc14fu) ||
        (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu)
        return false;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(pc+j),&v) || v!=code[j]) return false;
    if (pc==0xc14fu) {
        uint8_t sp=cpu->sp;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+3u)),&hi) ||
            (slot_copy ? !((lo==0xcdu && hi==0xc5u) || (lo==0x61u && hi==0xc1u)) :
            hi!=(g->scene_phase==79u?0xc5u:0xc4u) || (
                init_copy ? lo!=0x8du : (g->scene_phase==75u || g->scene_phase==77u || g->scene_phase==79u ?
                lo!=(g->scene_phase==79u?0x95u:g->scene_phase==77u?0x6du:g->direction_source.jp?0x61u:0x6du) :
                (lo!=0x61u && lo!=0x8du))))) return false;
        if (slot_copy && lo==0x61u) {
            uint8_t nested_lo,nested_hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+4u)),&nested_lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+5u)),&nested_hi) ||
                nested_lo!=0xe2u || nested_hi!=0xc5u) return false;
        }
    }
    for (unsigned j=0;j<2;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x20bau+j),&v)) return false;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20bau,.dst=dst,.mode=3,
        .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
    return true;
}

/* The US extent helper copies four bytes to direct page RAM. */
static bool scene_extent_tii_begin(TheronV1NativeGameTimed *g,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
    if(g->scene_tii.active || g->irq.entered || !g->scene_init_active ||
       g->scene_init_subphase!=9u || g->scene_init_source.wrapper_pc!=0x45e3u ||
       (ratio!=3u && ratio!=12u) ||
       !theron_v1_native_main_init_us_extent_tii_owns(&g->scene_init,b,c)) return false;
    uint8_t v;
    for(unsigned j=0;j<4;j++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x201au+j),&v) ||
           !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x200du+j),&v)) return false;
    g->scene_tii=(TheronV1NativeLoadedTia){.src=0x201a,.dst=0x200d,.mode=3,
        .len=4,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
    return true;
}

/* The outline's final TII copies the live pixel buffer back to $20A7.
 * Its destination is ordinary main RAM, so there is no VDC steal. */
static bool scene_outline_tii_begin(TheronV1NativeGameTimed *g,
    TheronV1CpuClockSpeed speed)
{
    TheronV1ColdStage2Timed *t=g->timed;
    TheronV1SceneColdMappedBus *b=&t->host->bus;
    const TheronV1ColdCpu *cpu=&t->host->cpu;
    const TheronV1NativeSceneMainSource *s=&g->scene_main_source;
    uint16_t pc=s->display_pc==0x4222u ? 0xbab4u : 0xbb37u;
    uint16_t src=s->display_pc==0x4222u ? 0x2f2cu : 0x2f09u;
    if (g->scene_tii.active || !g->scene_main_active || cpu->pc!=pc ||
        (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[5]!=0x70u ||
        !theron_v1_native_scene_main_owns(s,b,pc) ||
        s->outline_end[0]!=0x73u || s->outline_end[1]!=(uint8_t)src ||
        s->outline_end[2]!=0x2fu || s->outline_end[3]!=0xa7u ||
        s->outline_end[4]!=0x20u || s->outline_end[5]!=0x15u ||
        s->outline_end[6]!=0) return false;
    uint8_t v;
    for (unsigned j=0;j<sizeof s->outline_end;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(pc+j),&v) ||
            v!=s->outline_end[j]) return false;
    for (unsigned j=0;j<21;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(src+j),&v)) return false;
    g->scene_tii=(TheronV1NativeLoadedTia){.src=src,.dst=0x20a7u,.mode=3,
        .len=21,.ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u,
        .left=17u*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u),
        .cpu=*cpu,.active=true};
    memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
    return true;
}

/* $DB81/$DB89 enter the same bitmap copier with distinct inline
 * descriptor frames. Its TIA is indivisible to IRQ arbitration. */
static bool us_upload_bitmap_begin(TheronV1NativeGameTimed *g,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
    static const uint8_t op[]={0x73,0xa7,0x20,0x09,0x2f,0x15,0x00,0x20,0x83,0x59};
    static const uint8_t outer[]={0x69,0x27,0x46,0x69,0xdb,0x40};
    uint8_t v,lo,hi,x,offset;
    if(g->scene_tii.active || !g->scene_init_active || g->scene_init_subphase!=9u ||
       g->scene_init.inner || g->scene_init.target!=0xdb5fu ||
       g->scene_init.saved_mpr!=0x69u || g->scene_init_source.wrapper_pc!=0x45e3u ||
       c->pc!=0xb9a3u || (c->p&0x28u) || b->mpr[1]!=0xf8u ||
       b->mpr[2]!=0x68u || b->mpr[5]!=0x70u || b->mpr[6]!=0x6du ||
       (ratio!=3u && ratio!=12u)) return false;
    for(unsigned i=0;i<sizeof op;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xb9a3u+i),&v) || v!=op[i]) return false;
    if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
       !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi) ||
       hi!=0xdbu || (lo!=0x83u && lo!=0x8bu) ||
       !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+3u)),&x) ||
       x>=4u || (lo==0x83u && c->x!=x)) return false;
    for(unsigned i=0;i<sizeof outer;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+4u+i)),&v) ||
           v!=outer[i]) return false;
    offset=(uint8_t)(x*6u);
    if(!theron_v1_scene_cold_bus_read(b,0xdb86u,&v) || v!=offset ||
       !theron_v1_scene_cold_bus_read(b,0xdb8eu,&v) || v!=offset) return false;
    for(unsigned i=0;i<21;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x20a7u+i),&v)) return false;
    g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20a7u,.dst=0x2f09u,.mode=3,
        .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
    return true;
}

static bool us_upload_row_tii_begin(TheronV1NativeGameTimed *g,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
    if(g->scene_tii.active || !g->scene_init_active || g->scene_init_subphase!=9u ||
       g->scene_init.inner || g->scene_init.target!=0xdb5fu ||
       g->scene_init.saved_mpr!=0x69u || g->scene_init_source.wrapper_pc!=0x45e3u ||
       (ratio!=3u && ratio!=12u) ||
       !theron_v1_native_main_init_us_upload_row_owns(b,c)) return false;
    uint16_t src,dst;
    if(c->pc==0xb97bu || c->pc==0xb9d5u) { src=0x20aau; dst=0x20b4u; }
    else if(c->pc==0xb98fu) { src=0x20b4u; dst=0x20aau; }
    else return false;
    const uint8_t op[]={0x73,(uint8_t)src,(uint8_t)(src>>8),
        (uint8_t)dst,(uint8_t)(dst>>8),2,0};
    uint8_t v;
    for(unsigned i=0;i<sizeof op;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(c->pc+i),&v) || v!=op[i]) return false;
    for(unsigned i=0;i<2;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(src+i),&v)) return false;
    g->scene_tii=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,
        .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
    return true;
}

static bool us_upload_pixel_transfer_begin(TheronV1NativeGameTimed *g,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
    if(g->scene_tii.active || !g->scene_init_active || g->scene_init_subphase!=9u ||
       !((!g->scene_init.inner && g->scene_init.target==0xdb5fu) ||
         (g->scene_init.inner && g->scene_init.target==0x4e31u &&
          g->scene_init.next_pc==0xdc68u && g->scene_init.external_resume_pc==0xd9d2u &&
          g->scene_init.inner_saved_mpr==0x6eu)) ||
       g->scene_init.saved_mpr!=0x69u || g->scene_init_source.wrapper_pc!=0x45e3u ||
       (ratio!=3u && ratio!=12u) ||
       !theron_v1_native_main_init_us_upload_pixel_owns(b,c)) return false;
    bool write=c->pc==0xba3fu || c->pc==0xba76u;
    bool read=c->pc==0xba48u, restore=c->pc==0xba7fu;
    if(!write && !read && !restore) return false;
    const uint8_t w[]={0x73,0xb4,0x20,0x02,0x00,0x02,0x00};
    const uint8_t r[]={0xf3,0x02,0x00,0x62,0x20,0x20,0x00};
    const uint8_t z[]={0xe3,0x62,0x20,0x02,0x00,0x20,0x00};
    const uint8_t *op=write?w:read?r:z; uint8_t v;
    for(unsigned i=0;i<7;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(c->pc+i),&v) || v!=op[i]) return false;
    g->scene_tii=(TheronV1NativeLoadedTia){.src=write?0x20b4u:read?0x0002u:0x2062u,
        .dst=read?0x2062u:0x0002u,.mode=write?2u:read?1u:0u,
        .len=write?2u:32u,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
    return true;
}

static bool us_upload_copy_back_begin(TheronV1NativeGameTimed *g,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
    static const uint8_t op[]={0x73,0x09,0x2f,0xa7,0x20,0x15,0x00};
    uint8_t v;
    if(g->scene_tii.active || !g->scene_init_active || g->scene_init_subphase!=9u ||
       g->scene_init.inner || g->scene_init.target!=0xdb5fu ||
       g->scene_init.saved_mpr!=0x69u || g->scene_init_source.wrapper_pc!=0x45e3u ||
       c->pc!=0xba08u || (ratio!=3u && ratio!=12u) ||
       !theron_v1_native_main_init_us_upload_row_owns(b,c)) return false;
    for(unsigned i=0;i<sizeof op;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(c->pc+i),&v) || v!=op[i]) return false;
    for(unsigned i=0;i<21;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2f09u+i),&v)) return false;
    g->scene_tii=(TheronV1NativeLoadedTia){.src=0x2f09u,.dst=0x20a7u,.mode=3,
        .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
    return true;
}

TheronV1NativeGameTimedResult theron_v1_native_game_timed_step(
    TheronV1NativeGameTimed *g,TheronV1CpuClockSpeed speed,uint64_t budget,uint16_t *vector)
{
    if (!g || !g->bound || g->faulted || !vector ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW))
        return THERON_NATIVE_GAME_TIMED_FAILED;
    *vector=0;
    TheronV1ColdStage2Timed *t=g->timed;
    TheronV1ColdCpu *cpu=&t->host->cpu;
    if (t->audio->line->between_frames) return THERON_NATIVE_GAME_TIMED_FRAME;
    /* The loaded bitmap transfer is indivisible after its initial
     * instruction-boundary IRQ sample, even across a host frame. */
    if(g->loaded_callee==8u && g->scene_tii.active) {
        bool jp=g->loaded_far_source.jp;
        bool alternate=g->loaded_far_source.wrapper_pc==0x45e0u;
        uint16_t entry=jp?0xb920u:0xb9a3u, restore=jp?0xb985u:0xba08u;
        unsigned rate=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        bool first=g->scene_tii.cpu.pc==entry;
        bool reverse=g->scene_tii.cpu.pc==restore;
        bool row_copy=g->scene_tii.cpu.pc==(jp?0xb8f8u:0xb97bu);
        if(g->irq.entered || g->scene_tii.mode!=3u ||
            g->scene_tii.len!=(row_copy?2u:21u) ||
            g->scene_tii.ratio!=rate ||
            (!(first && g->scene_tii.src==0x20a7u &&
              g->scene_tii.dst==(jp?0x2f2cu:0x2f09u) &&
              theron_v1_startup_loaded_b920_owns(&t->host->bus,&g->scene_tii.cpu,jp,alternate)) &&
            !(reverse && g->scene_tii.src==(jp?0x2f2cu:0x2f09u) &&
              g->scene_tii.dst==0x20a7u &&
              theron_v1_startup_loaded_bitmap_owns(&t->host->bus,&g->scene_tii.cpu,jp,alternate)) &&
             !(row_copy && g->scene_tii.src==0x20aau && g->scene_tii.dst==0x20b4u &&
               g->scene_tii.len==2u &&
               theron_v1_startup_loaded_row_tii_owns(&t->host->bus,&g->scene_tii.cpu,jp,alternate))))
            goto fault;
        TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(
            &g->scene_tii,&t->host->bus,cpu,t->audio,budget);
        if(r==THERON_NATIVE_TIA_ERROR) goto fault;
        if(r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if(r==THERON_NATIVE_TIA_DONE) g->previous_p=cpu->p;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_tii.active && g->scene_tii.mode==6u) {
        if(g->loaded_callee!=10u || !g->loaded_far_source.jp ||
           g->loaded_far_source.wrapper_pc!=0x45e0u || g->irq.entered ||
           g->scene_tii.ratio!=(speed==THERON_CPU_CLOCK_HIGH?3u:12u)) goto fault;
        TheronV1NativeTiaResult r=theron_v1_startup_loaded_5d50_tdd_step(
            &g->scene_tii,&t->host->bus,cpu,t->audio,budget,true);
        if(r==THERON_NATIVE_TIA_ERROR) goto fault;
        if(r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if(r==THERON_NATIVE_TIA_DONE) g->previous_p=cpu->p;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    /* A block transfer is indivisible to IRQ arbitration, even when its
     * device clocks cross a host frame. */
    if (g->scene_tii.active && g->scene_tii.mode==5u) {
        if(g->loaded_callee!=6u || g->irq.entered ||
           g->scene_tii.ratio!=(speed==THERON_CPU_CLOCK_HIGH?3u:12u)) goto fault;
        TheronV1NativeTiaResult r=theron_v1_startup_loaded_5d50_tdd_step(
            &g->scene_tii,&t->host->bus,cpu,t->audio,budget,g->loaded_far_source.jp);
        if(r==THERON_NATIVE_TIA_ERROR) goto fault;
        if(r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if(r==THERON_NATIVE_TIA_DONE) g->previous_p=cpu->p;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_tii.active) {
        if ((!g->scene_main_active &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu &&
               g->scene_tii.cpu.pc==0xba08u && g->scene_tii.mode==3u &&
               g->scene_tii.src==0x2f09u && g->scene_tii.dst==0x20a7u &&
               g->scene_tii.len==21u &&
               theron_v1_startup_extent_empty_owns(&t->host->bus,&g->scene_tii.cpu)) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu &&
               g->scene_tii.cpu.pc==0xb9a3u && g->scene_tii.mode==3u &&
               g->scene_tii.src==0x20a7u && g->scene_tii.dst==0x2f09u &&
               g->scene_tii.len==21u &&
               theron_v1_startup_4e44_bitmap_owns(&t->host->bus,&g->scene_tii.cpu)) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu &&
               g->scene_tii.cpu.pc==0xbb37u && g->scene_tii.mode==3u &&
               g->scene_tii.src==0x2f09u && g->scene_tii.dst==0x20a7u &&
               g->scene_tii.len==21u &&
               theron_v1_startup_bb37_owns(&t->host->bus,&g->scene_tii.cpu)) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20a7u &&
               g->scene_tii.dst==0x2f09u && g->scene_tii.len==21u &&
               theron_v1_startup_4e44_post_owns(&t->host->bus,&g->scene_tii.cpu)) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_main_source.display_pc==0x4225u &&
               theron_v1_startup_bc09_owns(&t->host->bus,&g->scene_tii.cpu) &&
               ((g->scene_tii.cpu.pc==0xbc0cu && g->scene_tii.mode==0u &&
                 g->scene_tii.src==0x20aau && g->scene_tii.dst==2u && g->scene_tii.len==2u) ||
                (g->scene_tii.cpu.pc==0xbc15u && g->scene_tii.mode==1u &&
                 g->scene_tii.src==2u && g->scene_tii.dst==0x2062u && g->scene_tii.len==32u) ||
                (g->scene_tii.cpu.pc==0xbc2eu && g->scene_tii.mode==0u &&
                 g->scene_tii.src==0x20aau && g->scene_tii.dst==2u && g->scene_tii.len==2u) ||
                (g->scene_tii.cpu.pc==0xbc37u && g->scene_tii.mode==0u &&
                 g->scene_tii.src==0x2062u && g->scene_tii.dst==2u && g->scene_tii.len==32u))) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_main_source.display_pc==0x4225u &&
               theron_v1_startup_bb68_owns(&t->host->bus,&g->scene_tii.cpu) &&
               g->scene_tii.len==((g->scene_tii.cpu.pc==0xbb6bu ||
                                  g->scene_tii.cpu.pc==0xbbceu) ? 2u : 32u) &&
               ((g->scene_tii.cpu.pc==0xbb6bu && g->scene_tii.mode==0u &&
                 g->scene_tii.src==0x20b4u && g->scene_tii.dst==2u) ||
                (g->scene_tii.cpu.pc==0xbb74u && g->scene_tii.mode==1u &&
                 g->scene_tii.src==2u && g->scene_tii.dst==0x2062u) ||
                (g->scene_tii.cpu.pc==0xbbceu && g->scene_tii.mode==0u &&
                 g->scene_tii.src==0x20b4u && g->scene_tii.dst==2u) ||
                (g->scene_tii.cpu.pc==0xbbd7u && g->scene_tii.mode==0u &&
                 g->scene_tii.src==0x2062u && g->scene_tii.dst==2u))) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_tii.mode==3u && g->scene_tii.len==2u &&
               (((g->scene_tii.cpu.pc==0xb97bu || g->scene_tii.cpu.pc==0xb9d5u) && g->scene_tii.src==0x20aau &&
                 g->scene_tii.dst==0x20b4u) ||
                ((g->scene_tii.cpu.pc==0xb98fu) && g->scene_tii.src==0x20b4u &&
                 g->scene_tii.dst==0x20aau)) &&
               theron_v1_startup_4e44_row_owns(&t->host->bus,&g->scene_tii.cpu)) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x201au &&
               g->scene_tii.dst==0x200du && g->scene_tii.len==4u &&
               theron_v1_native_main_init_us_extent_tii_owns(&g->scene_init,&t->host->bus,&g->scene_tii.cpu)) &&
             !(g->scene_init_active && !g->scene_init.inner &&
               g->scene_init.target==0xd8efu && g->scene_init.saved_mpr==0x69u &&
               t->host->bus.mpr[6]==0x6eu && cpu->pc==0xd92au &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x292bu &&
               g->scene_tii.dst==0x20b7u && g->scene_tii.len==2u) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               !g->scene_init.inner && g->scene_init.target==0xdb5fu &&
               g->scene_init.saved_mpr==0x69u && cpu->pc==0xba08u &&
               t->host->bus.mpr[5]==0x70u && t->host->bus.mpr[6]==0x6du &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x2f09u &&
               g->scene_tii.dst==0x20a7u && g->scene_tii.len==21u) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               ((!g->scene_init.inner && g->scene_init.target==0xdb5fu) ||
                (g->scene_init.inner && g->scene_init.target==0x4e31u &&
                 g->scene_init.next_pc==0xdc68u && g->scene_init.external_resume_pc==0xd9d2u &&
                 g->scene_init.inner_saved_mpr==0x6eu &&
                 theron_v1_native_main_init_us_upload_pixel_owns(&t->host->bus,&g->scene_tii.cpu))) &&
               g->scene_init.saved_mpr==0x69u && t->host->bus.mpr[0]==0xffu &&
               t->host->bus.mpr[5]==0x70u &&
               ((!g->scene_init.inner && t->host->bus.mpr[6]==0x6du) ||
                (g->scene_init.inner && t->host->bus.mpr[6]==0x69u)) &&
               (((cpu->pc==0xba3fu || cpu->pc==0xba76u) && g->scene_tii.mode==2u &&
                 g->scene_tii.src==0x20b4u && g->scene_tii.dst==2u && g->scene_tii.len==2u) ||
                (cpu->pc==0xba48u && g->scene_tii.mode==1u &&
                 g->scene_tii.src==2u && g->scene_tii.dst==0x2062u && g->scene_tii.len==32u) ||
                (cpu->pc==0xba7fu && g->scene_tii.mode==0u &&
                 g->scene_tii.src==0x2062u && g->scene_tii.dst==2u && g->scene_tii.len==32u))) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               !g->scene_init.inner && g->scene_init.target==0xdb5fu &&
               g->scene_init.saved_mpr==0x69u && t->host->bus.mpr[5]==0x70u &&
               t->host->bus.mpr[6]==0x6du && g->scene_tii.mode==3u &&
               g->scene_tii.len==2u &&
               (((cpu->pc==0xb97bu || cpu->pc==0xb9d5u) &&
                  g->scene_tii.src==0x20aau && g->scene_tii.dst==0x20b4u) ||
                (cpu->pc==0xb98fu && g->scene_tii.src==0x20b4u &&
                  g->scene_tii.dst==0x20aau))) &&
             !(g->scene_init_active && g->scene_init_subphase==9u &&
               !g->scene_init.inner && g->scene_init.target==0xdb5fu &&
               g->scene_init.saved_mpr==0x69u && cpu->pc==0xb9a3u &&
               t->host->bus.mpr[5]==0x70u && t->host->bus.mpr[6]==0x6du &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20a7u &&
               g->scene_tii.dst==0x2f09u && g->scene_tii.len==21u) &&
             !(g->scene_init_active && g->scene_init_subphase==11u &&
               (cpu->pc==0xa47du || cpu->pc==0xa30au) && g->scene_tii.mode==3u &&
               g->scene_tii.src==0x208eu && g->scene_tii.len==24u) &&
             !(g->scene_init_active && g->scene_init.inner && g->scene_init.target==0xd0eau &&
               cpu->pc==0xa47du && g->scene_tii.src==0x208eu &&
               g->scene_tii.dst==0x2f2cu && g->scene_tii.len==24u && g->scene_tii.mode==3u) &&
             !(g->scene_init_active && !g->scene_init.inner &&
               g->scene_init.target==0xc141u && cpu->pc==0xc14fu &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20bau &&
               g->scene_tii.dst==0x2036u && g->scene_tii.len==2u &&
               t->host->bus.mpr[6]==0x6eu) &&
             !(g->scene_phase==81u && g->pose_far.caller==(g->direction_source.jp?0x5d5cu:0x5d5eu) &&
               !g->pose_far.phase && cpu->pc==0xc14fu &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20bau &&
               g->scene_tii.dst==0x2036u && g->scene_tii.len==2u &&
               t->host->bus.mpr[6]==0x6eu) &&
             !(!g->pose_far.phase &&
               g->pose_far.caller==0xc554u && cpu->pc==0xc14fu &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20bau &&
               g->scene_tii.dst==0x2036u && g->scene_tii.len==2u &&
               t->host->bus.mpr[6]==0x6eu) &&
             !(g->scene_phase==127u && cpu->pc==0xaf88u &&
               t->host->bus.mpr[6]==0x69u && g->scene_tii.mode==2u &&
               g->scene_tii.src==0x2042u && g->scene_tii.dst==0x2032u &&
               g->scene_tii.len==2u) &&
             !(g->scene_phase==236u && cpu->pc==0xccedu &&
               g->scene_tii.cpu.sp==0xedu && t->host->bus.mpr[3]==0x78u &&
               t->host->bus.mpr[4]==0x79u && t->host->bus.mpr[6]==0x69u &&
               g->scene_tii.mode==1u && g->scene_tii.dst==0x2082u &&
               g->scene_tii.len==8u && g->scene_tii.src>=0x2000u &&
               g->scene_tii.src<=0xdff8u &&
               g->scene_tii.src==((unsigned)cpu->a<<8|cpu->x)) &&
             !(g->scene_phase==151u && g->scene_tii.cpu.sp==0xedu &&
               t->host->bus.mpr[5]==0x72u && t->host->bus.mpr[6]==0x69u &&
               g->scene_tii.mode==3u && g->scene_tii.len==8u &&
               g->scene_tii.src==((unsigned)g->scene_tii.cpu.a<<8|g->scene_tii.cpu.x) &&
               ((cpu->pc==0xcd85u && g->scene_tii.dst==0x2062u) ||
                (cpu->pc==0xcd98u && g->scene_tii.dst==0x206au) ||
                (cpu->pc==0xcdabu && g->scene_tii.dst==0x2072u) ||
                (cpu->pc==0xcdbeu && g->scene_tii.dst==0x207au))) &&
             !(g->scene_phase==150u && cpu->pc==0xcd6eu &&
               jr150_tii_resume(&t->host->bus,&g->scene_tii.cpu,g->scene_tii.src,
                 g->scene_tii.dst,g->scene_tii.len,g->scene_tii.mode)) &&
             !(g->scene_phase==143u && cpu->pc==0xcb8cu &&
               g->scene_tii.cpu.sp==0xf2u && t->host->bus.mpr[5]==0x70u &&
               t->host->bus.mpr[6]==0x69u && g->scene_tii.mode==3u &&
               g->scene_tii.src==0x20beu && g->scene_tii.dst==0x27a8u &&
               g->scene_tii.len==3u) &&
             !(g->scene_phase==143u && cpu->pc==0xcb5au &&
               g->scene_tii.cpu.sp==0xf2u && t->host->bus.mpr[5]==0x70u &&
               t->host->bus.mpr[6]==0x69u && g->scene_tii.mode==3u &&
               g->scene_tii.src==0x20beu && g->scene_tii.dst==0x27a5u &&
               g->scene_tii.len==3u) &&
             !(g->scene_phase==138u && cpu->pc==0xc39eu &&
               g->scene_tii.cpu.sp==0xf3u && (cpu->sp==0xf3u || cpu->sp==0xf0u) &&
               t->host->bus.mpr[5]==0x70u && t->host->bus.mpr[6]==0x69u &&
               g->scene_tii.mode==1u && g->scene_tii.src==0x411du &&
               g->scene_tii.dst==0x2062u && g->scene_tii.len==32u) &&
             !(g->scene_phase==106u && t->host->bus.mpr[6]==0x69u &&
               g->scene_tii.mode==1u &&
               ((cpu->pc==0xd074u && g->scene_tii.src==0xd119u &&
                 g->scene_tii.dst==0x2082u && g->scene_tii.len==8u) ||
                (cpu->pc==0xd07bu && g->scene_tii.src==0x411du &&
                 g->scene_tii.dst==0x2062u && g->scene_tii.len==32u))) &&
             !(g->scene_phase==104u && cpu->pc==0xd06bu && t->host->bus.mpr[6]==0x69u &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20a0u &&
               g->scene_tii.dst==0x20beu && g->scene_tii.len==2u) &&
             !(g->scene_phase==103u && cpu->pc==0xd01au && t->host->bus.mpr[6]==0x69u &&
               g->scene_tii.mode==3u && g->scene_tii.src>=0xd000u &&
               (unsigned)g->scene_tii.src+0x71u<=0xe000u &&
               g->scene_tii.dst==0x272cu && g->scene_tii.len==0x71u) &&
             !(g->scene_phase==218u && t->host->bus.mpr[6]==0x69u && g->scene_tii.mode==3u &&
               ((cpu->pc==0xd01au && g->scene_tii.src>=0xd000u &&
                 (unsigned)g->scene_tii.src+0x71u<=0xe000u &&
                 g->scene_tii.dst==0x272cu && g->scene_tii.len==0x71u) ||
                (cpu->pc==0xd06bu && g->scene_tii.src==0x20a0u &&
                 g->scene_tii.dst==0x20beu && g->scene_tii.len==2u))) &&
             !(g->scene_phase==215u && cpu->pc==0xcdfbu && t->host->bus.mpr[6]==0x69u &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x2090u &&
               g->scene_tii.dst==0x2897u && g->scene_tii.len==4u) &&
             !(g->scene_phase==101u && cpu->pc==0xcdfbu && t->host->bus.mpr[6]==0x69u &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x2090u &&
               g->scene_tii.dst==0x2897u && g->scene_tii.len==4u) &&
             !(g->scene_command_reference_active && (g->scene_phase==72u || g->scene_phase==75u || g->scene_phase==77u || g->scene_phase==79u)) &&
             !(g->scene_init_active && g->scene_init_subphase==15u &&
               g->scene_phase==82u && cpu->pc==0xc2afu &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20b4u &&
               g->scene_tii.dst==0x2040u && g->scene_tii.len==2u &&
               t->host->bus.mpr[6]==0x6eu) &&
             !(!g->pose_far.phase && g->pose_far.caller==(g->direction_source.jp?0x5d4au:0x5d4cu) &&
               cpu->pc==0xc14fu && t->host->bus.mpr[6]==0x6eu &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20bau &&
               g->scene_tii.dst==0x2036u && g->scene_tii.len==2u) &&
             !(g->pose_far.phase==2u && g->pose_far.caller==(g->direction_source.jp?0x5d4au:0x5d4cu) &&
               cpu->pc==0xc4c5u && t->host->bus.mpr[6]==0x6du &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20a8u &&
               g->scene_tii.dst==0x2036u && g->scene_tii.len==2u) &&
             !(g->pose_far.phase==2u && g->pose_far.caller==(g->direction_source.jp?0x5d4au:0x5d4cu) &&
               cpu->pc==0xc246u && t->host->bus.mpr[6]==0x6du &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x2036u &&
               g->scene_tii.dst==0x20a8u && g->scene_tii.len==2u) &&
             !(g->pose_far.phase==2u && g->pose_far.caller==(g->direction_source.jp?0x5d4au:0x5d4cu) &&
               cpu->pc==0xc313u && t->host->bus.mpr[6]==0x6du &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20a8u &&
               g->scene_tii.dst==0x2036u && g->scene_tii.len==2u) &&
             !(g->scene_phase==237u && t->host->bus.mpr[5]==0x69u &&
               t->host->bus.mpr[6]==0x69u && g->scene_tii.mode==3u &&
               g->scene_tii.len==3u &&
               ((cpu->pc==0xcb8cu && g->scene_tii.src==0x20beu && g->scene_tii.dst==0x27a8u) ||
                (cpu->pc==0xcba7u && g->scene_tii.src==0x27a8u && g->scene_tii.dst==0x20beu) ||
                (cpu->pc==0xcbc2u && g->scene_tii.src==0x27a5u && g->scene_tii.dst==0x20beu) ||
                (cpu->pc==0xcbcbu && g->scene_tii.src==0x27a8u && g->scene_tii.dst==0x20beu))) &&
             !(g->save_boot_phase==2u && cpu->pc==0x4002u) &&
             g->save_boot_phase!=8u && !(g->pose_far.phase==2u && (g->pose_far.caller==0xc51au || g->pose_far.caller==0xc554u) &&
               cpu->pc==0xd15eu && t->host->bus.mpr[6]==0x6eu &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x208au &&
               g->scene_tii.dst==0x20b6u && g->scene_tii.len==2u) &&
             !(g->pose_far.phase==0u && g->pose_far.caller==0xc51au &&
               cpu->pc==0xc51fu && t->host->bus.mpr[6]==0x6eu &&
               g->scene_tii.mode==2u && g->scene_tii.src==0x292bu &&
               g->scene_tii.dst==0x292eu && g->scene_tii.len==3u) &&
             !(g->pose_far.phase==2u && g->pose_far.caller==0xc2d5u) &&
             !((g->direction_enabled || (g->scene_init_active &&
               g->scene_init.target==0xc141u)) && cpu->pc==0xc1fcu &&
               g->scene_tii.mode==3u && g->scene_tii.src==0x20b4u &&
               g->scene_tii.dst==0x2040u && g->scene_tii.len==2u &&
               t->host->bus.mpr[6]==0x6eu)) ||
            g->irq.entered || g->scene_tii.ratio!=(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u)) goto fault;
        TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(
            &g->scene_tii,&t->host->bus,cpu,t->audio,budget);
        if (r==THERON_NATIVE_TIA_ERROR) goto fault;
        if (r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==THERON_NATIVE_TIA_DONE) {
            g->previous_p=cpu->p;
            if (g->scene_phase==103u && cpu->pc==0xd021u) g->scene_phase=104u;
            else if (g->scene_phase==104u && cpu->pc==0xd072u) g->scene_phase=106u;
            else if (g->scene_phase==218u && cpu->pc==0xd072u) {
                g->scene_phase=0; g->scene_prelude_call=true;
            }
            else if (g->scene_phase==150u && cpu->pc==0xcd75u) g->scene_phase=151u;
            else if (g->scene_phase==151u && cpu->pc==0xcdc5u) g->scene_phase=152u;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_prelude_remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            t->audio,g->scene_prelude_remaining,budget,&used);
        g->scene_prelude_remaining-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->colors_remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            t->audio,g->colors_remaining,budget,&used);
        g->colors_remaining-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->service_pending) {
        if (!g->colors_enabled || !t->colors_wait_active)
            return THERON_NATIVE_GAME_TIMED_SERVICE;
        unsigned cycles;
        if (theron_v1_cold_startup_colors_step(&t->host->bus,cpu,&cycles)!=
            THERON_STAGE2_ENTRY_BOUNDARY || cpu->pc!=0xe07b) goto fault;
        g->colors_entry=*cpu;
        g->colors_active=true;
        g->service_pending=false;
    }
    if (g->irq_return.active) {
        bool instruction=!g->irq_return.remaining_master && !g->irq_return.returned;
        uint8_t p=cpu->p;
        if (speed!=g->irq_return.speed) goto fault;
        TheronV1NativeGameIrqReturnResult r=theron_v1_native_game_irq_return_step(
            &g->irq_return,budget);
        if (instruction) g->previous_p=p;
        if (r==THERON_GAME_IRQ_RETURN_ERROR) goto fault;
        if (r==THERON_GAME_IRQ_RETURN_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==THERON_GAME_IRQ_RETURN_DONE) {
            /* HuC6280 RTI updates the interrupt mask sample immediately.
             * PCE Fast huc6280_ops.inc case $40 sets HU_PI=HU_P. */
            g->previous_p=cpu->p;
            g->irq_return.active=false;
            memset(&g->irq,0,sizeof g->irq);
            g->game_irq_base=0; g->game_irq_end=0;
            g->display_done=false; g->palette_done=false;
            g->pad_active=false; g->pad_boundary=false;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->map.active) {
        bool instruction=!g->map.remaining_master && !g->map.returned;
        uint8_t p=cpu->p;
        if (speed!=g->map.speed) goto fault;
        TheronV1NativeGameMapResult r=theron_v1_native_game_map_step(&g->map,budget);
        if (instruction) g->previous_p=p;
        if (r==THERON_GAME_MAP_ERROR) goto fault;
        if (r==THERON_GAME_MAP_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==THERON_GAME_MAP_RETURN) g->map.active=false;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->direction.active) {
        bool instruction=!g->direction.remaining_master;
        uint8_t p=cpu->p;
        if (speed!=g->direction.speed) goto fault;
        TheronV1NativeGameDirectionResult r=theron_v1_native_game_direction_step(
            &g->direction,budget);
        if (instruction && (r==THERON_GAME_DIRECTION_STEP ||
            r==THERON_GAME_DIRECTION_FRAME)) g->previous_p=p;
        if (r==THERON_GAME_DIRECTION_ERROR) goto fault;
        if (r==THERON_GAME_DIRECTION_IRQ_RETURN) {
            if (!g->irq_return_enabled ||
                !theron_v1_native_game_irq_return_begin(&g->irq_return,
                    &g->irq_return_source,t->host,t->audio,speed)) goto fault;
            g->direction.active=false;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==THERON_GAME_DIRECTION_CALLER_RETURN) {
            if (!theron_v1_native_game_direction_continue_irq_return(&g->direction)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==THERON_GAME_DIRECTION_RETURN) {
            if (!theron_v1_native_game_direction_continue_caller(&g->direction)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==THERON_GAME_DIRECTION_CALLER_CALL) {
            if (!theron_v1_native_game_direction_continue_pending(&g->direction)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==THERON_GAME_DIRECTION_PENDING_QUEUE) {
            if (!theron_v1_native_game_direction_continue_queue(&g->direction)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==THERON_GAME_DIRECTION_QUEUE_DIRECTION || r==THERON_GAME_DIRECTION_QUEUE_STILL) {
            if (!theron_v1_native_game_direction_continue_render(&g->direction)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==THERON_GAME_DIRECTION_RENDER_DIVIDE) {
            if (!theron_v1_native_game_direction_continue_divide(&g->direction)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==THERON_GAME_DIRECTION_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r!=THERON_GAME_DIRECTION_STEP) {
            g->direction.active=false;
            return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->joy_active) {
        if (speed!=g->pad_speed) goto fault;
        int r=joy_step(g,speed,budget);
        if (r<0) goto fault;
        if (t->audio->line->between_frames) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==2) {
            TheronV1NativeGameMapSource source={true,g->joy_source.jp};
            if (!theron_v1_native_game_map_begin(&g->map,&source,t->host,t->audio,speed))
                goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==1 && g->direction_enabled && cpu->pc==(g->joy_source.jp?0x4728u:0x472eu)) {
            if (!theron_v1_native_game_direction_begin_post(&g->direction,
                &g->direction_source,t->host,t->audio,speed)) goto fault;
            g->joy_active=false;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==1 && g->direction_enabled && cpu->pc==(g->joy_source.jp?0xd26bu:0xd279u)) {
            if (!theron_v1_native_game_direction_begin(&g->direction,&g->direction_source,
                t->host,t->audio,speed)) goto fault;
            g->joy_active=false;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        return r==1 ? THERON_NATIVE_GAME_TIMED_IRQ_HANDLER : THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->pad_active) {
        if (speed!=g->pad_speed) goto fault;
        int r=pad_step(g,budget);
        if (r<0) goto fault;
        if (t->audio->line->between_frames) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==1 && g->irq_return_enabled &&
            cpu->pc==(g->irq_return_source.jp ? 0x434fu : 0x4352u)) {
            if (!theron_v1_native_game_irq_return_begin(&g->irq_return,
                &g->irq_return_source,t->host,t->audio,speed)) goto fault;
            g->pad_active=false;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (r==1 && g->joy_enabled && cpu->pc==joy_base(g->joy_source.jp)) {
            if (!joy_begin(g)) goto fault;
            g->pad_active=false;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        return r==1 ? THERON_NATIVE_GAME_TIMED_IRQ_HANDLER : THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->display_tail.active) {
        bool instruction=!g->display_tail.remaining_master;
        uint8_t p=cpu->p;
        if (speed!=g->display_tail.speed) goto fault;
        TheronV1NativeGameDisplayTailResult r=theron_v1_native_game_display_tail_step(
            &g->display_tail,budget);
        if (instruction) g->previous_p=p;
        if (r==THERON_GAME_DISPLAY_TAIL_ERROR) goto fault;
        if (r==THERON_GAME_DISPLAY_TAIL_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==THERON_GAME_DISPLAY_TAIL_BOUNDARY) {
            g->display_tail.active=false;
            if (g->pad_enabled && cpu->pc==g->pad_pc) {
                if (!pad_begin(g,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            g->display_done=true;
            return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->display_done) return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
    if (g->sprite.active) {
        bool instruction=!g->sprite.remaining_master && !g->sprite.returned;
        uint8_t p=cpu->p;
        if (speed!=g->sprite.speed) goto fault;
        TheronV1NativeGameSpriteResult r=theron_v1_native_game_sprite_step(&g->sprite,budget);
        if (instruction) g->previous_p=p;
        if (r==THERON_GAME_SPRITE_ERROR) goto fault;
        if (r==THERON_GAME_SPRITE_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==THERON_GAME_SPRITE_RETURN) {
            g->sprite.active=false;
            if (g->display_tail_enabled) {
                if (!theron_v1_native_game_display_tail_begin(&g->display_tail,
                    &g->display_tail_source,t->host,t->audio,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            g->display_done=true;
            return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->display_call.active) {
        bool instruction=!g->display_call.remaining_master &&
            (g->display_call.phase!=2 || !g->display_call.map.remaining_master);
        uint8_t p=cpu->p;
        if (speed!=g->display_call.speed) goto fault;
        TheronV1NativeGameDisplayResult r=theron_v1_native_game_display_step(
            &g->display_call,budget);
        if (instruction) g->previous_p=p;
        if (r==THERON_GAME_DISPLAY_ERROR) goto fault;
        if (r==THERON_GAME_DISPLAY_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==THERON_GAME_DISPLAY_BOUNDARY) {
            if (!theron_v1_native_game_sprite_begin(&g->sprite,&g->sprite_source,
                t->host,t->audio,speed)) goto fault;
            g->display_call.active=false;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->palette_done) return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
    if (g->palette.active) {
        bool instruction=!g->palette.remaining_master && !g->palette.returned;
        uint8_t p=cpu->p;
        if (speed!=g->palette.speed) goto fault;
        TheronV1NativeGamePaletteResult r=theron_v1_native_game_palette_step(&g->palette,budget);
        if (instruction) g->previous_p=p;
        if (r==THERON_GAME_PALETTE_ERROR) goto fault;
        if (r==THERON_GAME_PALETTE_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==THERON_GAME_PALETTE_RETURN) {
            g->palette.active=false;
            if (g->display_enabled) {
                if (!theron_v1_native_game_display_begin(&g->display_call,&g->display_source,
                    t->host,t->audio,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            g->palette_done=true;
            return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->raster.active) {
        bool instruction=!g->raster.remaining_master && !g->raster.boundary;
        uint8_t p=cpu->p;
        if (speed!=g->raster.speed) goto fault;
        TheronV1NativeGameRasterResult r=theron_v1_native_game_raster_step(&g->raster,budget);
        if (instruction) g->previous_p=p;
        if (r==THERON_GAME_RASTER_ERROR) goto fault;
        if (r==THERON_GAME_RASTER_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==THERON_GAME_RASTER_BOUNDARY) {
            if (g->palette_enabled && cpu->pc==(g->palette_source.jp ? 0x4359u : 0x435cu)) {
                if (!theron_v1_native_game_palette_begin(&g->palette,&g->palette_source,
                    t->host,t->audio,speed)) goto fault;
                g->raster.active=false;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (g->pad_enabled && cpu->pc==g->pad_pc) {
                if (!pad_begin(g,speed)) goto fault;
                g->raster.active=false;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->irq.entered && g->irq.dispatched && !g->irq.remaining_master) {
        int r=game_irq_step(g,speed,budget);
        if (r<0) goto fault;
        if (t->audio->line->between_frames) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==1) {
            if (g->raster_enabled && cpu->pc==(g->raster_source.jp ? 0x42cau : 0x42cdu)) {
                if (!theron_v1_native_game_raster_begin(&g->raster,&g->raster_source,
                    t->host,t->audio,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
        }
        if (r==2) {
            memset(&g->irq,0,sizeof g->irq);
            g->game_irq_base=0; g->game_irq_end=0;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->irq.entered) {
        bool instruction=!g->irq.remaining_master && !g->irq.completed && !g->irq.dispatched;
        uint8_t p=cpu->p;
        int r=theron_v1_native_irq1_step_live(&t->host->bus,cpu,t->audio,speed,&g->irq,budget);
        if (r<0) goto fault;
        if (instruction) g->previous_p=p;
        /* The native System Card RTI has the same immediate PI update. */
        if (g->irq.completed) g->previous_p=cpu->p;
        if (t->audio->line->between_frames) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==1) {
            if (g->irq.dispatched) return THERON_NATIVE_GAME_TIMED_STEP;
            if (!g->irq.completed) return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
            memset(&g->irq,0,sizeof g->irq);
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (t->pending_master) {
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        if (t->service_wait) {
            g->service_pending=true;
            return THERON_NATIVE_GAME_TIMED_SERVICE;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (t->service_wait && !g->colors_active) {
        g->service_pending=true;
        return THERON_NATIVE_GAME_TIMED_SERVICE;
    }
    TheronV1CpuIrqSample sample;
    if (!g->sample(g->context,g->previous_p,&sample)) goto fault;
    *vector=theron_v1_cpu_irq_vector(sample);
    if (*vector) {
        if (*vector!=0xfff8u) return THERON_NATIVE_GAME_TIMED_IRQ_OTHER;
        if (!theron_v1_native_irq1_enter_live(&t->host->bus,cpu,t->audio,speed,
            sample,&g->irq,budget)) goto fault;
        return t->audio->line->between_frames ? THERON_NATIVE_GAME_TIMED_FRAME :
            THERON_NATIVE_GAME_TIMED_STEP;
    }
    /* An interrupted initializer may already own the $D342 actor loop.
     * Its nested far-call state must remain the sole owner of the trampoline. */
    if (!g->direction_source.jp && g->direction_enabled && g->irq_return.returned &&
        !g->irq_return.active && cpu->pc==0xd342u &&
        theron_v1_native_main_init_owns_irq_actor(g->scene_init_active,
            &g->scene_init_source,&g->scene_init,cpu->pc,t->host->bus.mpr[6])) {
        g->irq_return.returned=false;
    } else if (!g->direction_source.jp && g->direction_enabled && g->irq_return.returned &&
        !g->irq_return.active && cpu->pc==0xd342u) {
        unsigned cycles=0;
        uint8_t previous=cpu->p;
        if (!theron_v1_native_scene_resume_far_begin(&t->host->bus,cpu,&g->pose_far,&cycles))
            goto fault;
        g->irq_return.returned=false;
        g->previous_p=previous;
        t->pending_master=cycles*(speed==THERON_CPU_CLOCK_HIGH?3u:12u);
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    /* Only the successful game-origin save CD return arms this entry.
     * The newly loaded $4000 is a different program from the cold IPL. */
    if (g->save_boot_phase==1u && cpu->pc==0x4000u)
        g->save_boot_phase=2u;
    if (g->save_boot_phase==3u || g->save_boot_phase==5u || g->save_boot_phase==13u)
        return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
    if (g->save_boot_phase==11u) {
        uint8_t previous=cpu->p;
        unsigned cycles=0,next=0;
        if(!theron_v1_native_save_boot_cd_return(&t->host->bus,cpu,&cycles,&next))
            return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
        if(next) g->save_boot_phase=next==1u ? 10u : 12u;
        g->previous_p=previous;
        t->pending_master=cycles*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if(d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if(d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->save_boot_phase==9u || g->save_boot_phase==10u || g->save_boot_phase==12u) {
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        bool service=false;
        if(!theron_v1_native_save_boot_cd(&t->host->bus,cpu,&cycles,&service))
            return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
        if(service) { g->save_boot_phase=g->save_boot_phase==12u ? 13u : 11u; t->service_wait=true; }
        else if(g->save_boot_phase==9u) g->save_boot_phase=10u;
        g->previous_p=previous;
        t->pending_master=cycles*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if(d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if(d!=THERON_STAGE2_TIMED_READY) goto fault;
        if(service) { g->service_pending=true; return THERON_NATIVE_GAME_TIMED_SERVICE; }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->save_boot_phase==8u) {
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        bool done=false;
        if(!theron_v1_native_save_boot_map(&t->host->bus,cpu,&cycles,&done))
            return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
        if(done) g->save_boot_phase=9u;
        g->previous_p=previous;
        t->pending_master=cycles*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if(d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if(d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->save_boot_phase==7u) {
        unsigned length=0;
        if (theron_v1_native_save_boot_tii(&t->host->bus,cpu,&length)) {
            unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
            g->save_boot_phase=8u;
            g->scene_tii=(TheronV1NativeLoadedTia){.src=0x4000u,.dst=0x6000u,
                .mode=2,.len=length,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
            memcpy(g->scene_tii.mpr,t->host->bus.mpr,sizeof g->scene_tii.mpr);
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    if (g->save_boot_phase==6u || g->save_boot_phase==7u) {
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        if (!theron_v1_native_save_boot_post_step(&t->host->bus,cpu,&cycles))
            return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
        g->previous_p=previous;
        if (cpu->pc==0xe04eu || cpu->pc==0xe054u) {
            g->save_boot_phase=7u;
            t->service_wait=true;
        }
        t->pending_master=cycles*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        if (t->service_wait) {
            g->service_pending=true;
            return THERON_NATIVE_GAME_TIMED_SERVICE;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->save_boot_phase==2u || g->save_boot_phase==4u) {
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        TheronV1SaveBootResult r=theron_v1_native_save_boot_step(&t->host->bus,cpu,&cycles);
        if (r==THERON_SAVE_BOOT_INVALID) return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
        if (r==THERON_SAVE_BOOT_TII) {
            unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
            g->scene_tii=(TheronV1NativeLoadedTia){.src=0x2000u,.dst=0x2001u,
                .mode=3,.len=15,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
            memcpy(g->scene_tii.mpr,t->host->bus.mpr,sizeof g->scene_tii.mpr);
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (!cycles) goto fault;
        if (r==THERON_SAVE_BOOT_FADE || r==THERON_SAVE_BOOT_PSG) {
            g->save_boot_phase=r==THERON_SAVE_BOOT_FADE ? 3u : 5u;
            t->service_wait=true;
        }
        g->previous_p=previous;
        t->pending_master=cycles*(speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        if (t->service_wait) {
            g->service_pending=true;
            return THERON_NATIVE_GAME_TIMED_SERVICE;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    /* A game-origin save uses the same resident program as the loaded
     * owner. Execute it on the live bus, retaining the game executor across
     * its BIOS calls. The normal pending-master drain handles frame splits. */
    if (theron_v1_native_save_manager_owns(&t->host->bus,cpu->pc)) {
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,8u*ratio,budget))
            goto fault;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (theron_v1_adpcm_schedule_advance(&probe,8u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        TheronV1SaveManagerResult r=theron_v1_native_save_manager_step(
            &t->host->bus,cpu,&cycles);
        if ((r!=THERON_SAVE_MANAGER_STEP && r!=THERON_SAVE_MANAGER_CALL) ||
            !cycles || cycles>8u) goto fault;
        if (r==THERON_SAVE_MANAGER_CALL) {
            if (cpu->pc==0xe009u) {
                if (!theron_v1_native_save_manager_cd_request(&t->host->bus,cpu->sp))
                    goto fault;
            } else if (cpu->pc!=0xe04eu && cpu->pc!=0xe051u) goto fault;
            t->service_wait=true;
        }
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        if (t->service_wait) {
            g->service_pending=true;
            return THERON_NATIVE_GAME_TIMED_SERVICE;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    /* The loaded target's far trampoline is a sequence of source-qualified
     * instructions. IRQ arbitration above remains between every instruction.
     * Retain its state while an interrupt runs and resume at the saved PC. */
    {
        bool resume=g->loaded_callee!=5u && g->loaded_callee!=9u && g->loaded_far.active && cpu->pc==g->loaded_far.next_pc;
        bool start=!g->loaded_far.active &&
            ((!g->loaded_callee && (cpu->pc==0xcc09u || cpu->pc==0xcc10u ||
                                    cpu->pc==0xcc1cu || cpu->pc==0xcc23u)) ||
             (g->loaded_callee==4u && (cpu->pc==0xcc18u || cpu->pc==0xcc2bu)));
        TheronV1StartupFarSource source;
        bool jp=cpu->pc==0xcc09u || cpu->pc==0xcc10u || cpu->pc==0xcc18u;
        if(resume || (start && theron_v1_startup_far_loaded_bind(
                &t->host->bus,cpu,jp,&source))) {
            if(resume) source=g->loaded_far_source;
            unsigned n=7u;
            if(resume) {
                uint16_t canonical=(uint16_t)(cpu->pc-source.wrapper_pc+
                    (source.jp?0x45ddu:0x45e3u));
                n=theron_v1_startup_far_entry_cycles_p(canonical,source.jp,cpu->p);
            }
            uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(!n || n>7u ||
               !theron_v1_host_line_clock_can_advance(t->audio->line,n*ratio,budget))
                goto fault;
            TheronV1AdpcmSchedule probe=*t->audio->audio;
            if(theron_v1_adpcm_schedule_advance(&probe,n*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
                goto fault;
            TheronV1SystemIrq1Cpu c={.core={cpu->pc,cpu->p,cpu->sp},
                                     .a=cpu->a,.x=cpu->x,.y=cpu->y};
            LoadedFarBus access={.bus=&t->host->bus};
            TheronV1HostCpuIrqBus io={.context=&access,
                .read=loaded_far_read,.peek=loaded_far_read,.write=loaded_far_write};
            TheronV1StartupFarEntry entry=resume?g->loaded_far:(TheronV1StartupFarEntry){0};
            TheronV1StartupFarResult r=theron_v1_startup_far_entry_step(
                &source,&entry,&c,t->host->bus.mpr,&io);
            if(access.failed || r==THERON_START_FAR_INVALID) goto fault;
            uint8_t previous=cpu->p;
            cpu->pc=c.core.pc; cpu->p=c.core.p; cpu->sp=c.core.sp;
            cpu->a=c.a; cpu->x=c.x; cpu->y=c.y;
            g->loaded_far_source=source; g->loaded_far=entry;
            if(r==THERON_START_FAR_CALLEE)
                g->loaded_callee=c.core.pc==0xcf02u?1u:
                    c.core.pc==(source.jp?0xcc77u:0xcc85u)?10u:2u;
            g->previous_p=previous;
            t->pending_master=n*ratio;
            TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
            if(d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if(d!=THERON_STAGE2_TIMED_READY) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    /* The loaded far target owns only the authenticated prefix. External
     * waits, block transfers and further calls remain explicit boundaries. */
    if(g->loaded_callee) {
        bool jp=g->loaded_far_source.jp;
        uint16_t wrapper=g->loaded_far_source.wrapper_pc;
        uint16_t pc=cpu->pc, base=jp?0xcde0u:0xcdeeu;
        unsigned n=0;
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        if(g->loaded_callee==10u && wrapper==0x45e0u && pc==0x456fu) {
            unsigned rate=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(g->scene_tii.active || !theron_v1_startup_loaded_slot_tdd_begin(
                &g->scene_tii,&t->host->bus,cpu,rate)) goto fault;
            TheronV1NativeTiaResult r=theron_v1_startup_loaded_5d50_tdd_step(
                &g->scene_tii,&t->host->bus,cpu,t->audio,budget,jp);
            if(r==THERON_NATIVE_TIA_ERROR) goto fault;
            if(r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if(r==THERON_NATIVE_TIA_DONE) g->previous_p=cpu->p;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if(g->loaded_callee==10u) {
            bool alternate=wrapper==0x45e0u;
            uint16_t slot=jp?0xcc77u:0xcc85u;
            uint16_t helper=alternate?0x453du:jp?0x453au:0x4540u;
            /* The shifted helper and block transfer need separate owners. */
            if((pc==helper+50u && !alternate) ||
               !((pc>=slot && pc<=slot+26u) || (pc>=helper && pc<=helper+61u)))
                return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
            if(!theron_v1_startup_loaded_slot_frame(&t->host->bus,jp,alternate))
                goto fault;
            if(!theron_v1_host_line_clock_can_advance(t->audio->line,7u*ratio,budget))
                goto fault;
            TheronV1AdpcmSchedule probe=*t->audio->audio;
            if(theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
                goto fault;
            TheronV1ColdCpu next=*cpu;
            if(!theron_v1_startup_slot_step(&t->host->bus,&next,&n,jp) || !n || n>7u)
                goto fault;
            g->previous_p=cpu->p; *cpu=next; t->pending_master=n*ratio;
            TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
            if(d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if(d!=THERON_STAGE2_TIMED_READY) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if(g->loaded_callee==8u && pc==(jp?0xb920u:0xb9a3u)) {
            unsigned rate=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(g->scene_tii.active || !theron_v1_startup_loaded_b920_begin(
                &g->scene_tii,&t->host->bus,cpu,rate,jp,wrapper==0x45e0u)) goto fault;
            TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(
                &g->scene_tii,&t->host->bus,cpu,t->audio,budget);
            if(r==THERON_NATIVE_TIA_ERROR) goto fault;
            if(r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if(r==THERON_NATIVE_TIA_DONE) g->previous_p=cpu->p;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if(g->loaded_callee==8u && pc==(jp?0xb8f8u:0xb97bu)) {
            unsigned rate=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(g->scene_tii.active || !theron_v1_startup_loaded_row_tii_begin(
                &g->scene_tii,&t->host->bus,cpu,rate,jp,wrapper==0x45e0u)) goto fault;
            TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(
                &g->scene_tii,&t->host->bus,cpu,t->audio,budget);
            if(r==THERON_NATIVE_TIA_ERROR) goto fault;
            if(r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if(r==THERON_NATIVE_TIA_DONE) g->previous_p=cpu->p;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if(g->loaded_callee==8u && pc==(jp?0xb985u:0xba08u)) {
            unsigned rate=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(g->scene_tii.active || !theron_v1_startup_loaded_restore_begin(
                &g->scene_tii,&t->host->bus,cpu,rate,jp,wrapper==0x45e0u)) goto fault;
            TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(
                &g->scene_tii,&t->host->bus,cpu,t->audio,budget);
            if(r==THERON_NATIVE_TIA_ERROR) goto fault;
            if(r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if(r==THERON_NATIVE_TIA_DONE) g->previous_p=cpu->p;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        uint16_t loaded_4e=jp?(wrapper==0x45e0u?0x4e2fu:0x4e2cu):0x4e31u;
        uint16_t loaded_map=jp?(wrapper==0x45e0u?0x4508u:0x4505u):0x450bu;
        uint16_t loaded_setup=jp?(wrapper==0x45e0u?0x48abu:0x48a8u):0x48aeu;
        uint16_t loaded_lowmap=jp?(wrapper==0x45e0u?0x44feu:0x44fbu):0x4501u;
        uint16_t loaded_5981=jp?(wrapper==0x45e0u?0x5984u:0x5981u):0x5983u;
        bool loaded_inline=pc>=loaded_5981 && pc<=loaded_5981+31u;
        uint16_t loaded_body=jp?0xb92au:0xb9adu, loaded_restore=jp?0xb985u:0xba08u;
        uint16_t loaded_row=jp?0xb8dfu:0xb962u;
        bool row_return=pc>=loaded_row+52u && pc<=loaded_row+64u && cpu->sp==0xdfu;
        bool row_suffix=pc>=loaded_row+32u && pc<=loaded_row+40u && cpu->sp==0xdfu;
        bool row_prefix=pc==loaded_row+0u || (pc>=loaded_row+2u && pc<=loaded_row+20u &&
            cpu->sp==0xdfu) || pc==(jp?0xb946u:0xb9c9u);
        uint16_t loaded_rect=jp?0xb8c3u:0xb946u;
        bool rect_step=pc>=loaded_rect && pc<=loaded_rect+27u;
        bool loaded_bitmap=(pc>=loaded_body && pc<=loaded_body+25u) ||
            pc==loaded_restore+7u || pc==loaded_restore+9u;
        unsigned loaded_off=(uint16_t)(pc-loaded_4e);
        bool loaded_dispatch=loaded_off==15u || loaded_off==17u || loaded_off==19u ||
            loaded_off==29u || loaded_off==31u || loaded_off==33u ||
            loaded_off==73u || loaded_off==75u || loaded_off==85u || loaded_off==87u ||
            row_return || row_suffix || row_prefix || rect_step || loaded_inline || loaded_bitmap || pc==(jp?0xb927u:0xb9aau) ||
            (pc>=loaded_setup && pc<=loaded_setup+5u) ||
            (cpu->sp<=0xdfu && pc>=loaded_lowmap && pc<=loaded_lowmap+9u);
        if(g->loaded_callee==8u && !loaded_dispatch &&
           !(pc>=loaded_4e && pc<loaded_4e+15u) &&
           !(pc>=loaded_map && pc<=loaded_map+9u))
            return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
        uint16_t loaded_helper=wrapper==0x45e0u?0x453du:jp?0x453au:0x4540u;
        if(g->loaded_callee==6u && pc==loaded_helper+50u) {
            unsigned rate=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if(g->scene_tii.active || !theron_v1_startup_loaded_5d50_tdd_begin(
                &g->scene_tii,&t->host->bus,cpu,rate,jp)) goto fault;
            TheronV1NativeTiaResult r=theron_v1_startup_loaded_5d50_tdd_step(
                &g->scene_tii,&t->host->bus,cpu,t->audio,budget,jp);
            if(r==THERON_NATIVE_TIA_ERROR) goto fault;
            if(r==THERON_NATIVE_TIA_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if(r==THERON_NATIVE_TIA_DONE) g->previous_p=cpu->p;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        uint8_t op=0;
        bool transfer=g->loaded_callee==1u &&
            (!theron_v1_scene_cold_bus_read(&t->host->bus,pc,&op) ||
             op==0xc3u || op==0x73u || op==0xe3u || op==0xf3u || op==0xd3u);
        if(transfer) return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
        if(!theron_v1_host_line_clock_can_advance(t->audio->line,(row_prefix || row_suffix?8u:7u)*ratio,budget))
            goto fault;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if(theron_v1_adpcm_schedule_advance(&probe,(row_prefix || row_suffix?8u:7u)*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        TheronV1ColdCpu next=*cpu;
        unsigned phase=g->loaded_callee;
        if(phase==2u && pc==(wrapper==0x45e0u?0x5d53u:jp?0x5d50u:0x5d52u)) {
            if(!theron_v1_startup_cde0_next_frame(&t->host->bus,&next,jp)) goto fault;
            g->loaded_far_source.object_5d50_call[0]=0x20;
            g->loaded_far_source.object_5d50_call[1]=(uint8_t)wrapper;
            g->loaded_far_source.object_5d50_call[2]=0x45;
            g->loaded_far_source.object_5d50_call[3]=jp?0xfb:0x0e;
            g->loaded_far_source.object_5d50_call[4]=jp?0x59:0x5a;
            phase=5u;
        }
        if(phase==6u && pc==(jp?0xd9fbU:0xda0eU)+39u) {
            unsigned ignored;
            if(!theron_v1_startup_loaded_5d50_tail_step(&t->host->bus,&next,&ignored,jp) ||
                ignored) goto fault;
            const uint8_t call[]={0x20,(uint8_t)wrapper,0x45,
                wrapper==0x45e0u?0x2f:jp?0x2c:0x31,0x0e};
            const uint8_t target[]={0x85,0x8a,0x86,0x8b,0x8a,0x18,0x69,0x03};
            memcpy(g->loaded_far_source.selected_direct_call,call,sizeof call);
            memcpy(g->loaded_far_source.selected_direct_target,target,sizeof target);
            phase=9u;
        }
        if(phase==5u || phase==9u) {
            TheronV1SystemIrq1Cpu c={.core={next.pc,next.p,next.sp},
                                     .a=next.a,.x=next.x,.y=next.y};
            LoadedFarBus access={.bus=&t->host->bus};
            TheronV1HostCpuIrqBus io={.context=&access,
                .read=loaded_far_read,.peek=loaded_far_read,.write=loaded_far_write};
            TheronV1StartupFarEntry entry=g->loaded_far;
            if(entry.active) {
                uint16_t canonical=(uint16_t)(next.pc-wrapper+(jp?0x45ddu:0x45e3u));
                n=theron_v1_startup_far_entry_cycles_p(canonical,jp,next.p);
                if(!n || n>7u) goto fault;
            } else n=7u;
            TheronV1StartupFarResult r=theron_v1_startup_far_entry_step(
                &g->loaded_far_source,&entry,&c,t->host->bus.mpr,&io);
            if(access.failed || r==THERON_START_FAR_INVALID) goto fault;
            g->loaded_far=entry;
            next.pc=c.core.pc; next.p=c.core.p; next.sp=c.core.sp;
            next.a=c.a; next.x=c.x; next.y=c.y;
            if(r==THERON_START_FAR_CALLEE) phase=phase==9u?8u:6u;
        } else if(phase==6u) {
            uint16_t target=jp?0xd9fbu:0xda0eu;
            uint16_t helper=wrapper==0x45e0u?0x453du:jp?0x453au:0x4540u;
            uint16_t child=wrapper==0x45e0u?0x5b9au:jp?0x5b97u:0x5b99u;
            if(pc==target+39u || pc==target+73u || pc==target+96u || pc==wrapper+0x1bu)
                return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
            bool tail=(pc>=target+4u && pc<target+39u) ||
                      (pc>=child && pc<=child+11u);
            if(tail) {
                if(!theron_v1_startup_loaded_5d50_tail_step(&t->host->bus,&next,&n,jp))
                    goto fault;
            } else {
                if((pc!=target && (pc<helper || pc>helper+61u)) ||
                   !theron_v1_startup_loaded_5d50_prefix_step(&t->host->bus,&next,&n,jp))
                    goto fault;
            }
        } else if(phase==8u) {
            if(row_return) {
                if(!theron_v1_startup_loaded_row_return(&t->host->bus,&next,&n,jp,
                    wrapper==0x45e0u)) goto fault;
            } else if(row_suffix) {
                if(!theron_v1_startup_loaded_row_suffix(&t->host->bus,&next,&n,jp,
                    wrapper==0x45e0u)) goto fault;
            } else if(row_prefix) {
                if(!theron_v1_startup_loaded_row_prefix(&t->host->bus,&next,&n,jp,
                    wrapper==0x45e0u)) goto fault;
            } else if(rect_step) {
                if(!theron_v1_startup_loaded_rect_step(&t->host->bus,&next,&n,jp,
                    wrapper==0x45e0u)) goto fault;
            } else if(loaded_bitmap) {
                if(!theron_v1_startup_loaded_bitmap_step(&t->host->bus,&next,&n,jp,
                    wrapper==0x45e0u)) goto fault;
            } else if(loaded_inline) {
                if(!theron_v1_startup_loaded_5981_step(&t->host->bus,&next,&n,jp,
                    wrapper==0x45e0u)) goto fault;
            } else if(pc==(jp?0xb927u:0xb9aau)) {
                if(!theron_v1_startup_loaded_b920_call(&t->host->bus,&next,&n,jp,
                    wrapper==0x45e0u)) goto fault;
            } else if(!loaded_dispatch && !((pc>=loaded_4e && pc<loaded_4e+15u) ||
                 (pc>=loaded_map && pc<=loaded_map+9u)))
                return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
            else if(!theron_v1_startup_loaded_4e2c_step(&t->host->bus,&next,&n,jp,
                wrapper==0x45e0u)) goto fault;
        } else if(phase==1u) {
            bool alternate=wrapper==0x45e0u;
            uint16_t helper=alternate?0x453du:jp?0x453au:0x4540u,
                child=alternate?0x5ba6u:jp?0x5ba3u:0x5ba5u;
            if(alternate && pc!=0xcf02u) return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
            if(!((pc>=0xcf02u && pc<=0xcf2cu) ||
                 (pc>=helper && pc<=helper+61u) || (pc>=child && pc<=child+6u)))
                return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
            if(theron_v1_native_loaded_startup_cf02_step(&t->host->bus,&next,&n,jp)
                !=THERON_LOADED_ENTRY_STEP) goto fault;
        } else if(phase==2u) {
            uint16_t child=wrapper==0x45e0u?0x5ba6u:jp?0x5ba3u:0x5ba5u;
            uint16_t wait=wrapper==0x45e0u?0x4529u:jp?0x4526u:0x452cu;
            if(pc>=wait && pc<=wait+11u) {
                if(!theron_v1_startup_cde0_wait_step(&t->host->bus,&next,&n,jp))
                    goto fault;
            } else {
                if(!((pc>=base && pc<=base+54u) || (pc>=child && pc<=child+6u)))
                    return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
                if(!theron_v1_startup_cde0_step(&t->host->bus,&next,&n,jp)) goto fault;
            }
        } else if(phase==3u) {
            unsigned off=(uint16_t)(pc-(wrapper+0x45u));
            if(off!=0u && off!=2u && off!=3u && off!=5u && off!=7u) goto fault;
            TheronV1SystemIrq1Cpu c={.core={next.pc,next.p,next.sp},
                                     .a=next.a,.x=next.x,.y=next.y};
            LoadedFarBus access={.bus=&t->host->bus};
            TheronV1HostCpuIrqBus io={.context=&access,
                .read=loaded_far_read,.peek=loaded_far_read,.write=loaded_far_write};
            TheronV1StartupFarReturn r=theron_v1_startup_far_return_step(
                &g->loaded_far_source,0x6au,&c,t->host->bus.mpr,&io);
            if(access.failed || r==THERON_START_FRET_INVALID) goto fault;
            static const unsigned clocks[]={4,4,5,4,7};
            n=clocks[off==0u?0:off==2u?1:off==3u?2:off==5u?3:4];
            next.pc=c.core.pc; next.p=c.core.p; next.sp=c.core.sp;
            next.a=c.a; next.x=c.x; next.y=c.y;
            if(r==THERON_START_FRET_CALLER) phase=4u;
        } else if(phase==4u) {
            uint16_t caller=jp?0xcc09u:0xcc1cu;
            if(pc==caller || pc==caller+7u || pc==caller+15u || pc>=caller+35u)
                return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
            if(!theron_v1_startup_cde0_caller_step(&t->host->bus,&next,&n,jp))
                goto fault;
        } else goto fault;
        if((phase==1u || phase==2u) && next.pc==wrapper+0x45u) phase=3u;
        if(!n || n>(row_prefix || row_suffix?8u:7u)) goto fault;
        uint8_t previous=cpu->p;
        *cpu=next; g->loaded_callee=phase;
        g->previous_p=previous; t->pending_master=n*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if(d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if(d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    /* A source-qualified loaded target may re-enter the bounds routine
     * during game execution. Drain each instruction on the live clock. */
    for (unsigned region=0;region<2;region++) {
        bool jp=region!=0;
        if (theron_v1_native_startup_bounds_live_owns(&t->host->bus,cpu,jp)) {
            uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
            if (!theron_v1_host_line_clock_can_advance(t->audio->line,7u*ratio,budget))
                goto fault;
            TheronV1AdpcmSchedule probe=*t->audio->audio;
            if (theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
                goto fault;
            uint8_t previous=cpu->p;
            unsigned cycles=0;
            if (!theron_v1_native_startup_bounds_live_step(&t->host->bus,cpu,jp,&cycles) ||
                !cycles || cycles>7u) goto fault;
            g->previous_p=previous;
            t->pending_master=cycles*ratio;
            TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
            if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if (d!=THERON_STAGE2_TIMED_READY) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    /* An authenticated IRQ return can run its own far call while the
     * interrupted main owner still awaits its original PC/SP. */
    bool irq_scene_far=!g->direction_source.jp && g->pose_far.phase &&
        g->pose_far.caller==0xd342u;
    if (g->scene_main_waiting && !irq_scene_far) {
        bool jp=g->direction_source.jp;
        uint16_t call=jp?0x47d3u:0x47d9u;
        if (cpu->pc==call && g->scene_main_resume_pc==0x4067u &&
            cpu->sp==(uint8_t)(g->scene_main_resume_sp-2u) &&
            !g->pose_far.phase && g->scene_main_enabled) {
            uint8_t previous=cpu->p;
            unsigned cycles=0;
            uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if (!theron_v1_host_line_clock_can_advance(t->audio->line,7u*ratio,budget))
                goto fault;
            TheronV1AdpcmSchedule probe=*t->audio->audio;
            if (theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK ||
                !theron_v1_native_main_far_begin(&t->host->bus,cpu,jp,&g->pose_far,&cycles))
                goto fault;
            g->scene_main_waiting=false;
            g->scene_main_active=false;
            g->previous_p=previous;
            t->pending_master=cycles*ratio;
            TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
            if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if (d!=THERON_STAGE2_TIMED_READY) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        return THERON_NATIVE_GAME_TIMED_MAIN_CALL;
    }
    if (g->scene_main_enabled && !g->scene_main_active && cpu->pc==0x4050u &&
        theron_v1_native_scene_main_owns(&g->scene_main_source,&t->host->bus,cpu->pc))
        g->scene_main_active=true;
    if (g->scene_init_active && g->scene_init.target==0xc141u &&
        cpu->pc==0xc1fcu) {
        if(!scene_pose_commit_tii_begin(g,speed)) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_init_active && !g->scene_init.inner &&
        g->scene_init.target==0xc141u && cpu->pc==0xc14fu) {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(&t->host->bus,
                (uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&lo) ||
            !theron_v1_scene_cold_bus_read(&t->host->bus,
                (uint16_t)(0x2100u|(uint8_t)(cpu->sp+3u)),&hi)) goto fault;
        if (lo==0x8du && hi==0xc4u) {
            if (!scene_command_tii_begin(g,speed)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    if (g->scene_init_active && !g->scene_init.inner &&
        g->scene_init_source.wrapper_pc==0x45e3u &&
        g->scene_init.target==0xd8efu && g->scene_init.saved_mpr==0x69u &&
        cpu->pc==0xd92au) {
        TheronV1SceneColdMappedBus *b=&t->host->bus;
        static const uint8_t code[]={0x73,0x2b,0x29,0xb7,0x20,0x02,0x00};
        static const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
        uint8_t v;
        if (g->scene_tii.active || g->irq.entered || cpu->sp!=0xfau ||
            (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6eu) goto fault;
        for(unsigned j=0;j<sizeof code;j++)
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xd92au+j),&v) ||
               v!=code[j]) goto fault;
        for(unsigned j=0;j<sizeof frame;j++)
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21fbu+j),&v) ||
               v!=frame[j]) goto fault;
        unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        g->scene_tii=(TheronV1NativeLoadedTia){.src=0x292bu,.dst=0x20b7u,
            .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
        memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_init_active && g->scene_init_subphase!=15u) {
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        bool actor_block=t->host->bus.mpr[6]==0x6du &&
            cpu->pc==(g->scene_tile_helper.trampoline_pc==0x453au?0xda15u:0xda50u);
        /* Both regional $C141 play callers use the inline TDD. The tile
         * helper checks the complete live frame before executing it. */
        bool play_copy=g->scene_init_subphase==6u && cpu->sp==0xf2u &&
            ((g->scene_init_source.wrapper_pc==0x45ddu &&
              g->scene_tile_helper.trampoline_pc==0x453au) ||
             (g->scene_init_source.wrapper_pc==0x45e3u &&
              g->scene_tile_helper.trampoline_pc==0x4540u));
        bool present_copy=(g->scene_init_subphase==5u || g->scene_init_subphase==8u ||
            play_copy) &&
            t->host->bus.mpr[6]==0x6eu &&
            cpu->pc==g->scene_tile_helper.trampoline_pc+0x32u;
        bool rectangle_copy=g->scene_init_source.wrapper_pc==0x45e3u &&
            g->scene_init.inner && g->scene_init.target==0xdcdbu &&
            g->scene_init.next_pc==0xcd9cu && cpu->sp==0xefu &&
            t->host->bus.mpr[2]==0x68u && t->host->bus.mpr[6]==0x6eu &&
            cpu->pc==0xdcedu;
        unsigned limit=rectangle_copy ? 41u : (actor_block || present_copy) ? 209u :
            (cpu->pc==g->scene_tile_helper.trampoline_pc+0x32u ||
            cpu->pc==g->scene_tile_helper.trampoline_pc+0x59u) ? 83u :
            ((cpu->pc>=0xc761u && cpu->pc<0xc8ecu) ||
            (cpu->pc>=0x5136u && cpu->pc<=0x5146u)) ? 53u :
            g->scene_init_subphase==8u ? 209u :
            (g->scene_init_subphase==2u || g->scene_init_subphase==6u ||
             g->scene_init_subphase==7u) ? 53u : 29u;
        /* The coordinate setup's $4DAD call shares the US raster body.
         * Charge its source TII/TIA instructions at their full lengths. */
        bool us_actor_raster=g->scene_init_source.wrapper_pc==0x45e3u &&
            !g->scene_init.inner && g->scene_init.target==0xd342u &&
            g->scene_init.next_pc==0xcdaeu && t->host->bus.mpr[2]==0x68u &&
            t->host->bus.mpr[5]==0x70u && t->host->bus.mpr[6]==0x6du;
        if(us_actor_raster) {
            uint16_t pc=cpu->pc;
            if(pc==0xbacdu || pc==0xbb37u) limit=143u;
            else if(pc==0xbb6bu || pc==0xbb74u || pc==0xbbceu || pc==0xbbd7u ||
                    pc==0xbc0cu || pc==0xbc15u || pc==0xbc2eu || pc==0xbc37u)
                limit=209u;
        }
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,limit*ratio,budget)) goto fault;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (theron_v1_adpcm_schedule_advance(&probe,limit*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t p=cpu->p,sp=cpu->sp;
        uint16_t initial_pc=cpu->pc;
        unsigned cycles=0;
        TheronV1SceneColdMappedBus *bus=&t->host->bus;
        if (g->scene_init.inner && g->scene_init.target==0xd0eau &&
            g->scene_init_source.wrapper_pc==0x45ddu && cpu->pc==0xa47du) {
            if(!gr_jp_selected_tile_tii(&g->scene_tii,bus,cpu,(unsigned)ratio)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (g->scene_init_subphase==11u &&
            g->scene_init_source.wrapper_pc==0x45ddu &&
            gr_nested_glyph_outer(bus,true,0xdbu)) {
            if(cpu->pc==0xa47du) {
                if(!gr_jp_selected_tile_tii(&g->scene_tii,bus,cpu,(unsigned)ratio))
                    goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            GrJpLiveResult r=gr_jp_live_glyph_step(bus,cpu,&cycles);
            if(r==GR_JP_LIVE_TRANSFER) {
                if(!gr_jp_live_glyph_transfer(&g->scene_tii,bus,cpu,(unsigned)ratio))
                    goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(r==GR_JP_LIVE_INVALID) goto fault;
            if(r==GR_JP_LIVE_FAR) {
                /* The real far JSR has pushed its return. The external
                 * gateway must restore the mapper before this continuation. */
                g->scene_main_waiting=true;
                g->scene_main_resume_pc=0x5deeu;
                g->scene_main_resume_sp=(uint8_t)(cpu->sp+2u);
            } else if(r==GR_JP_LIVE_RETURN || cpu->pc==0x5e55u) {
                g->scene_main_waiting=true;
                g->scene_main_resume_pc=cpu->pc;
                g->scene_main_resume_sp=cpu->sp;
            }
        } else if (g->scene_init_subphase==11u) {
            bool jp=g->scene_init_source.wrapper_pc==0x45ddu;
            if(cpu->pc==(jp?0xa47du:0xa30au)) {
                if(!main_glyph_tii_begin(&g->scene_tii,bus,cpu,jp,(unsigned)ratio))
                    goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            uint16_t pc=cpu->pc;
            bool text=(pc>=(jp?0xa48cu:0xa319u) && pc<=(jp?0xa4bau:0xa33fu)) ||
                (!jp && pc>=0xa2feu && pc<=0xa309u);
            if(text) {
                if(!main_glyph_extra_step(bus,cpu,&cycles,jp,0xf0u)) goto fault;
                if(cpu->pc==0xa120u || cpu->pc==0xa110u ||
                   cpu->pc==0xa415u || cpu->pc==0xa291u) {
                    g->scene_main_waiting=true;
                    g->scene_main_resume_pc=(uint16_t)(pc+3u);
                    g->scene_main_resume_sp=(uint8_t)(cpu->sp+2u);
                } else if(cpu->pc==(jp?0x5e55u:0x5e7bu)) {
                    g->scene_main_waiting=true;
                    g->scene_main_resume_pc=cpu->pc;
                    g->scene_main_resume_sp=cpu->sp;
                }
            } else {
                if(!main_glyph_step(bus,cpu,jp,&cycles)) goto fault;
                /* The wrapper's JSR enters the text parser, owned above. */
            }
        } else if (g->scene_init_subphase==1u) {
            TheronV1NativeSceneReferenceResult r=theron_v1_native_scene_reference_step(
                &g->scene_reference,bus,cpu,&cycles);
            if (r==THERON_NATIVE_REFERENCE_INVALID) goto fault;
            /* The square routine returns through the synthetic trampoline
             * frame at $4578/$457E before returning to its JSR caller. */
            if (r==THERON_NATIVE_REFERENCE_TRAMPOLINE ||
                (cpu->pc>=g->scene_tile_helper.trampoline_pc &&
                 cpu->pc<g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline))
                g->scene_init_subphase=2;
            if (r==THERON_NATIVE_REFERENCE_LOOKUP) g->scene_init_subphase=3;
            if (r==THERON_NATIVE_REFERENCE_MAPPER) {
                uint8_t lo,hi;
                if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi))
                    goto fault;
                g->scene_init_nested_pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
                g->scene_init_subphase=4;
            }
            if (r==THERON_NATIVE_REFERENCE_RETURN) {
                if (cpu->pc!=g->scene_init.external_resume_pc || cpu->sp!=g->scene_init_nested_sp)
                    goto fault;
                g->scene_init_subphase=0;
            }
        } else if (g->scene_init_subphase==2u) {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            if (cpu->pc<g->scene_tile_helper.trampoline_pc ||
                cpu->pc>=g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline)
                g->scene_init_subphase=1;
        } else if (g->scene_init_subphase==6u || g->scene_init_subphase==7u) {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID) goto fault;
            if (g->scene_init_subphase==6u &&
                (g->scene_init_source.wrapper_pc==0x45ddu ||
                 g->scene_init_source.wrapper_pc==0x45e3u) &&
                g->scene_init.active && !g->scene_init.inner &&
                g->scene_init.target==0xc141u &&
                g->scene_init.external_resume_pc==0xc145u &&
                cpu->pc==0xc145u && cpu->sp==0xf4u && bus->mpr[6]==0x6eu) {
                /* The inline $C141 copier returns to the initializer
                 * body with the regional play far frame still live. */
                bool jp=g->scene_init_source.wrapper_pc==0x45ddu;
                const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,
                    0x69,jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40};
                for (unsigned i=0;i<sizeof frame;i++) {
                    uint8_t v;
                    if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21f5u+i),&v) ||
                        v!=frame[i]) goto fault;
                }
                g->scene_init_subphase=0;
            } else if (g->scene_init_subphase==6u &&
                cpu->pc==g->scene_init_source.sprite_pc+4u)
                g->scene_init_subphase=0;
            else if (g->scene_init_subphase==7u &&
                (cpu->pc<g->scene_tile_helper.trampoline_pc ||
                 cpu->pc>=g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline)) {
                bool direct_us=g->scene_init_source.wrapper_pc==0x45e3u &&
                    g->scene_init.active && !g->scene_init.inner &&
                    g->scene_init.target==0xd5c7u && g->scene_init.saved_mpr==0x69u &&
                    cpu->pc==0x4628u && cpu->sp==0xfcu &&
                    g->scene_init_nested_sp==0xfau && bus->mpr[2]==0x68u &&
                    bus->mpr[6]==0x6eu;
                if (direct_us) {
                    static const uint8_t call[]={0x20,0xe3,0x45,0xc7,0xd5};
                    static const uint8_t frame[]={0x69,0x7e,0x40};
                    uint8_t v;
                    for(unsigned i=0;i<sizeof call;i++)
                        if(!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x407au+i),&v) ||
                            v!=call[i]) goto fault;
                    for(unsigned i=0;i<sizeof frame;i++)
                        if(!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21fdu+i),&v) ||
                            v!=frame[i]) goto fault;
                    /* The inline $06 copier returned to the direct $407A
                     * caller's outer far wrapper. */
                    g->scene_init_subphase=0;
                } else if (g->scene_init.inner && g->scene_init.target==0xc14au &&
                    cpu->pc==g->scene_init_source.wrapper_pc+0x45u &&
                    cpu->sp==(uint8_t)(g->scene_init_nested_sp+2u) && bus->mpr[6]==0x69u) {
                    /* Restore the nested far wrapper after the inline body. */
                    g->scene_init_subphase=0;
                } else {
                    if (cpu->pc!=g->scene_init.sprite_resume_pc || cpu->sp!=g->scene_init.sprite_resume_sp)
                        goto fault;
                    g->scene_init_subphase=0;
                }
            }
        } else if (g->scene_init_subphase==9u) {
            if((cpu->pc==0xb97bu || cpu->pc==0xb98fu || cpu->pc==0xb9d5u) &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u) {
                if(!theron_v1_startup_4e44_row_tii(&g->scene_tii,bus,cpu,(unsigned)ratio))
                    goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(cpu->pc==0xbacdu && g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u) {
                if(!theron_v1_startup_4e44_post_tii(&g->scene_tii,bus,cpu,(unsigned)ratio))
                    goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(cpu->pc==0xba08u && g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu) {
                if(!theron_v1_startup_extent_empty_tii(&g->scene_tii,bus,cpu,(unsigned)ratio))
                    goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(cpu->pc==0xb9a3u && g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu) {
                if(!theron_v1_startup_4e44_bitmap_begin(&g->scene_tii,bus,cpu,(unsigned)ratio))
                    goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(cpu->pc==0xbb37u && g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu) {
                if(!theron_v1_startup_bb37_tii(&g->scene_tii,bus,cpu,(unsigned)ratio))
                    goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(cpu->pc==0xd9efu && g->scene_init.inner && g->scene_init.target==0xdbe8u) {
                if(!scene_extent_tii_begin(g,bus,cpu,(unsigned)ratio)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(g->scene_init.target==0xdb5fu && cpu->pc==0xba08u) {
                if(!us_upload_copy_back_begin(g,bus,cpu,(unsigned)ratio)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if((g->scene_init.target==0xdb5fu ||
                (g->scene_init.inner && g->scene_init.target==0x4e31u)) &&
               (cpu->pc==0xba3fu || cpu->pc==0xba48u ||
                cpu->pc==0xba76u || cpu->pc==0xba7fu)) {
                if(!us_upload_pixel_transfer_begin(g,bus,cpu,(unsigned)ratio)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(g->scene_init.target==0xdb5fu &&
               (cpu->pc==0xb97bu || cpu->pc==0xb98fu || cpu->pc==0xb9d5u)) {
                if(!us_upload_row_tii_begin(g,bus,cpu,(unsigned)ratio)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if(g->scene_init.target==0xdb5fu && cpu->pc==0xb9a3u) {
                if(!us_upload_bitmap_begin(g,bus,cpu,(unsigned)ratio)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            uint16_t pc=cpu->pc;
            TheronV1NativeMainInitResult r;
            if(g->scene_init_source.wrapper_pc==0x45e3u &&
               g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu &&
               theron_v1_startup_bb37_dispatch_owns(bus,cpu)) {
                if(theron_v1_native_scene_main_step(&g->scene_main_source,bus,cpu,
                    &cycles)!=THERON_NATIVE_MAIN_STEP) goto fault;
                r=THERON_MAIN_INIT_STEP;
            } else if(g->scene_init.inner && g->scene_init.target==0x4e31u &&
               g->scene_init.external_resume_pc==0xd9d2u &&
               g->scene_main_source.display_pc==0x4225u &&
               theron_v1_startup_bb68_owns(bus,cpu)) {
                unsigned off=cpu->pc-0xbb68u;
                if(off==3u || off==12u || off==102u || off==111u) {
                    if(!theron_v1_native_scene_horizontal_transfer_begin(
                        &g->scene_main_source,&g->scene_tii,bus,cpu,(unsigned)ratio)) goto fault;
                    return THERON_NATIVE_GAME_TIMED_STEP;
                }
                if(theron_v1_native_scene_horizontal_step(&g->scene_main_source,bus,cpu,
                    &cycles)!=THERON_NATIVE_MAIN_STEP) goto fault;
                r=THERON_MAIN_INIT_STEP;
            } else if(g->scene_init.inner && g->scene_init.target==0x4e31u &&
                      g->scene_init.external_resume_pc==0xd9d2u &&
                      g->scene_main_source.display_pc==0x4225u &&
                      theron_v1_startup_bc09_owns(bus,cpu)) {
                if(cpu->pc==0xbc0cu || cpu->pc==0xbc15u ||
                   cpu->pc==0xbc2eu || cpu->pc==0xbc37u) {
                    if(!theron_v1_native_scene_vertical_transfer_begin(
                        &g->scene_main_source,&g->scene_tii,bus,cpu,(unsigned)ratio)) goto fault;
                    return THERON_NATIVE_GAME_TIMED_STEP;
                }
                if(theron_v1_native_scene_main_step(&g->scene_main_source,bus,cpu,
                    &cycles)!=THERON_NATIVE_MAIN_STEP) goto fault;
                r=THERON_MAIN_INIT_STEP;
            } else r=theron_v1_native_main_init_step(
                &g->scene_init_source,&g->scene_init,bus,cpu,&cycles);
            if (r==THERON_MAIN_INIT_INVALID) goto fault;
            if (r==THERON_MAIN_INIT_RETURN && cpu->pc==0x40c7u &&
                cpu->pc==g->scene_init_outer_pc && cpu->sp==g->scene_init_outer_sp &&
                g->scene_init_source.wrapper_pc==0x45e3u &&
                g->scene_init.target==0xd8efu && g->scene_init.saved_mpr==0x69u &&
                !g->scene_init.active && !g->scene_init.inner &&
                bus->mpr[2]==0x68u && bus->mpr[6]==0x69u) {
                /* The nested extent owner can finish the visibility call
                 * while subphase 9 is active. Resume its original caller. */
                const uint8_t call[]={0x20,0xe3,0x45,0xef,0xd8};
                uint8_t v;
                for(unsigned i=0;i<sizeof call;i++)
                    if(!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x40c2u+i),&v) ||
                       v!=call[i]) goto fault;
                if(!theron_v1_native_scene_main_owns(&g->scene_main_source,bus,cpu->pc))
                    goto fault;
                g->scene_init_active=false; g->scene_init_subphase=0;
                g->scene_main_active=true;
            } else if (cpu->pc==g->scene_init_outer_pc && cpu->sp==g->scene_init_outer_sp) {
                uint16_t base=g->scene_init_source.palette_pc;
                if (pc!=base+0x38u && pc!=base+0x43u) goto fault;
                g->scene_init_active=false;
                g->scene_init_subphase=0;
                if (!theron_v1_native_scene_main_owns(&g->scene_main_source,bus,cpu->pc))
                    goto fault;
                g->scene_main_active=true;
            }
        } else if (g->scene_init_subphase==12u || g->scene_init_subphase==13u) {
            /* The tile gate and its lookup use the JSR frame from $C23F.
             * Keep the initializer's enclosing far frame live. */
            if (!g->scene_chain_enabled || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu)
                goto fault;
            uint8_t lo,hi,anchor=g->scene_init_nested_sp;
            if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(anchor+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(anchor+2u)),&hi) ||
                lo!=0x41u || hi!=0xc2u) goto fault;
            if (g->scene_init_subphase==12u) {
                TheronV1NativeSceneTileGateResult r=theron_v1_native_scene_tile_gate_step(
                    &g->scene_gate,bus,cpu,&cycles);
                if (r==THERON_NATIVE_TILE_GATE_INVALID) goto fault;
                if (r==THERON_NATIVE_TILE_GATE_LOOKUP) g->scene_init_subphase=13u;
                if (r==THERON_NATIVE_TILE_GATE_RETURN) {
                    if (cpu->pc!=0xc242u || cpu->sp!=(uint8_t)(anchor+2u)) goto fault;
                    g->scene_init_subphase=0;
                }
            } else {
                TheronV1NativeSceneTileLookupResult r=theron_v1_native_scene_tile_lookup_step(
                    &g->scene_lookup,bus,cpu,&cycles);
                if (r==THERON_NATIVE_TILE_LOOKUP_INVALID) goto fault;
                if (r==THERON_NATIVE_TILE_LOOKUP_RETURN) {
                    if (cpu->pc!=(uint16_t)(g->scene_gate.gate_pc+12u)) goto fault;
                    g->scene_init_subphase=12u;
                }
            }
        } else if (g->scene_init_subphase==14u) {
            if (!theron_v1_native_main_visibility_step(&g->scene_init_source,bus,cpu,&cycles))
                goto fault;
            if (cpu->pc==(g->scene_init_source.wrapper_pc==0x45ddu?0x4622u:0x4628u))
                g->scene_init_subphase=0;
        } else if (g->scene_init_subphase==8u) {
            if (!theron_v1_native_game_command_helper_step(bus,cpu,
                    g->scene_init_source.wrapper_pc==0x45ddu,&cycles)) goto fault;
            if (cpu->pc==0xc145u || cpu->pc==0xc765u) g->scene_init_subphase=0;
        } else if (g->scene_init_subphase==5u) {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID) goto fault;
            bool jp_actor=g->scene_tile_helper.trampoline_pc==0x453a;
            uint16_t actor_pc=cpu->pc;
            bool actor_handoff=actor_pc==0xc1ebu ||
                actor_pc==(jp_actor?0x5be7u:0x5be9u) ||
                actor_pc==(jp_actor?0x5b86u:0x5b88u) ||
                actor_pc==(jp_actor?0x5c70u:0x5c72u) ||
                actor_pc==(jp_actor?0x5c03u:0x5c05u) ||
                actor_pc==(jp_actor?0x5c0bu:0x5c0du) ||
                actor_pc==(jp_actor?0x5c26u:0x5c28u) ||
                actor_pc==(jp_actor?0x5c40u:0x5c42u) ||
                actor_pc==(jp_actor?0x5c6cu:0x5c6eu) ||
                actor_pc==(jp_actor?0x5259u:0x525eu) ||
                actor_pc==(jp_actor?0x5262u:0x5267u) ||
                actor_pc==(jp_actor?0x526au:0x526fu);
            if (r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL && actor_handoff && bus->mpr[6]==0x6a) {
                /* The banked actor callee is an explicit external handoff. */
                g->scene_main_waiting=true;
                g->scene_main_resume_pc=cpu->pc;
                g->scene_main_resume_sp=cpu->sp;
            }
            if (cpu->pc==g->scene_init.external_resume_pc &&
                (cpu->sp==g->scene_init_nested_sp ||
                 ((cpu->pc==0xd5cbu ||
                   (cpu->pc==0xc14eu && g->scene_init.inner && g->scene_init.target==0xc14au)) &&
                  cpu->sp==(uint8_t)(g->scene_init_nested_sp-2u))))
                g->scene_init_subphase=0;
        } else if (g->scene_init_subphase==3u || g->scene_init_subphase==4u) {
            TheronV1NativeSceneTileLookupResult r=theron_v1_native_scene_tile_lookup_step(
                &g->scene_lookup,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_LOOKUP_INVALID) goto fault;
            if ((g->scene_init_subphase==3u && r==THERON_NATIVE_TILE_LOOKUP_RETURN) ||
                (g->scene_init_subphase==4u && cpu->pc==g->scene_init_nested_pc))
                g->scene_init_subphase=1;
        } else {
            TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(
                &g->scene_init_source,&g->scene_init,bus,cpu,&cycles);
            if (r==THERON_MAIN_INIT_INVALID) goto fault;
            if (r==THERON_MAIN_INIT_FAR_CHILD && !g->scene_init.inner &&
                g->scene_init.target==0xc141u && g->scene_subcalls_enabled &&
                bus->mpr[2]==0x68u && bus->mpr[6]==0x6eu &&
                cpu->pc==g->scene_tile_helper.builder_pc &&
                g->scene_init.external_resume_pc==
                    (g->scene_init_source.wrapper_pc==0x45ddu?0x51cau:0x51cfu)) {
                /* The index reader calls the same source tile builder
                 * with its saved A/X and index frames still on the stack. */
                g->scene_init_subphase=5u;
                g->scene_init_nested_sp=sp;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && !g->scene_init.inner &&
                g->scene_init.target==0xc141u && bus->mpr[2]==0x68u &&
                bus->mpr[6]==0x6eu &&
                cpu->pc==(g->scene_init_source.wrapper_pc==0x45ddu?0x51c5u:0x51cau) &&
                g->scene_init.external_resume_pc==
                    (g->scene_init_source.wrapper_pc==0x45ddu?0x5331u:0x5336u)) {
                /* The index routine's nested reader saves A and X
                 * around the tile builder. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && !g->scene_init.inner &&
                g->scene_init.target==0xc141u && g->scene_chain_enabled &&
                bus->mpr[2]==0x68u && bus->mpr[6]==0x6eu &&
                (cpu->pc==g->scene_gate.gate_pc)) {
                g->scene_init_subphase=12u;
                g->scene_init_nested_sp=cpu->sp;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && !g->scene_init.inner &&
                g->scene_init.target==0xc141u &&
                cpu->pc==(g->scene_init_source.wrapper_pc==0x45ddu?0x5332u:0x5337u) &&
                bus->mpr[2]==0x68u && bus->mpr[6]==0x6eu) {
                /* The BSR at $5332/$5337 enters the existing index routine. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xc1dfu &&
                g->scene_init.inner && g->scene_init.target==0xc14au &&
                g->scene_chain_enabled && g->scene_far_enabled && g->scene_clip_chain_enabled &&
                bus->mpr[2]==0x68u && bus->mpr[6]==0x69u) {
                /* The inline record belongs to the live $C1DF dispatcher.
                 * Resume this initializer only after its real far return. */
                g->scene_init_nested_sp=(uint8_t)(cpu->sp+2u);
                g->scene_init_subphase=10;
                g->scene_init_active=false;
                g->scene_phase=11;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0x59bbu &&
                g->scene_init_source.wrapper_pc==0x45e3u &&
                g->scene_init.active && g->scene_init.inner &&
                g->scene_init.target==0xdbe8u && g->scene_init.next_pc==0xdc68u &&
                g->scene_init.external_resume_pc==0xd9efu &&
                g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu &&
                cpu->sp==0xe7u && bus->mpr[2]==0x68u && bus->mpr[6]==0x6au) {
                /*  calls the product under the live initializer frame.
                 * The extent continuation owns both the product and its TII. */
                static const uint8_t frame[]={0xee,0xd9,0,0x8b,0xd9,0x7d,0x45,
                    0xfb,0xda,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,
                    0x27,0x46,0x69,0xc6,0x40};
                uint8_t v;
                for(unsigned i=0;i<sizeof frame;i++)
                    if(i!=2u && i!=13u &&
                       (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21e8u+i),&v) ||
                        v!=frame[i])) goto fault;
                g->scene_init_subphase=9u;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && g->scene_reference_enabled &&
                cpu->pc==g->scene_reference.entry_pc) {
                g->scene_init_subphase=1;
                g->scene_init_nested_sp=sp;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD &&
                cpu->pc==(g->scene_init_source.wrapper_pc==0x45ddu?0x5e3au:0x5e60u) &&
                !g->scene_init.inner && g->scene_init.target==0xd5c7u &&
                main_glyph_outer(bus,g->scene_init_source.wrapper_pc==0x45ddu)) {
                g->scene_init_subphase=11u;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xd5c7u &&
                bus->mpr[6]==0x6eu && g->scene_init.target==0xd5c7u) {
                /* The 07A far target belongs to the source-qualified
                 * presentation continuation. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && g->scene_reference_enabled &&
                cpu->pc==g->scene_tile_helper.trampoline_pc &&
                (g->scene_init.external_resume_pc==0xd5cbu ||
                 (g->scene_init.external_resume_pc==0xc14eu && g->scene_init.inner &&
                  g->scene_init.target==0xc14au))) {
                /* $D5C7 uses the inline $06 copier and reverse trampoline. */
                g->scene_init_subphase=5;
                g->scene_init_nested_sp=sp;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && g->scene_reference_enabled &&
                cpu->pc==g->scene_init_source.sprite_pc) {
                g->scene_init.sprite_resume_pc=g->scene_init.external_resume_pc;
                g->scene_init.sprite_resume_sp=sp;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && g->scene_reference_enabled &&
                cpu->pc==g->scene_tile_helper.trampoline_pc) {
                g->scene_init_subphase=6;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && g->scene_reference_enabled &&
                (cpu->pc==g->scene_tile_helper.reader_inner_pc ||
                 cpu->pc==g->scene_tile_helper.builder_pc ||
                 cpu->pc==g->scene_tile_helper.pointer_pc ||
                 cpu->pc==0xc1cdu ||
                 cpu->pc==g->scene_tile_helper.type_pc ||
                 cpu->pc==g->scene_tile_helper.facing_pc ||
                 cpu->pc==g->scene_tile_helper.direction_pc ||
                 cpu->pc==g->scene_tile_helper.direction_pc+8u)) {
                /* Draw calls bank-$68 scene helpers with the live JSR frame.
                 * The helper owns nested calls until the caller resumes. */
                g->scene_init_subphase=5;
                g->scene_init_nested_sp=sp;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==g->scene_init_source.wrapper_pc &&
                g->scene_init.inner) {
                /* Nested source wrapper remains under main init. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD &&
                (cpu->pc==(g->scene_init_source.wrapper_pc==0x45ddu ? 0x532cu : 0x5331u) ||
                 cpu->pc==(g->scene_init_source.wrapper_pc==0x45ddu ? 0x5d91u : 0x5d93u))) {
                /* The visibility index and bridge execute under main init. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xc9c5u &&
                g->scene_init.inner && g->scene_init.target==0xc9c5u &&
                bus->mpr[2]==0x68u && bus->mpr[6]==0x6du) {
                /* The visibility bridge enters the bank-$6D pointer body. */
                g->scene_init_subphase=14u;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xc29au &&
                g->scene_init_source.wrapper_pc==0x45e3u &&
                !g->scene_init.inner && g->scene_init.target==0xc29au &&
                g->scene_init.saved_mpr==0x69u && bus->mpr[6]==0x6au) {
                /* $40A2 enters the bank-$6A inline-copy caller. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xdb5fu &&
                g->scene_init_source.wrapper_pc==0x45e3u &&
                !g->scene_init.inner && g->scene_init.target==0xdb5fu &&
                g->scene_init.saved_mpr==0x69u && bus->mpr[6]==0x6du) {
                /* $40D7 selects the bank-$6D upload gate. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xd2cau &&
                g->scene_init_source.wrapper_pc==0x45e3u &&
                g->scene_init.active && g->scene_init.inner &&
                g->scene_init.target==0xd2cau && g->scene_init.next_pc==0xd763u &&
                g->scene_init.saved_mpr==0x69u && g->scene_init.inner_saved_mpr==0x6eu &&
                bus->mpr[2]==0x68u && bus->mpr[6]==0x6au && cpu->sp==0xe2u) {
                /* The $D75E far call enters the source-owned distance routine. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xd8efu &&
                g->scene_init_source.wrapper_pc==0x45e3u &&
                !g->scene_init.inner && g->scene_init.target==0xd8efu &&
                g->scene_init.saved_mpr==0x69u && bus->mpr[6]==0x6eu) {
                /* The $40C2 descriptor selects the bank-$6E actor gate. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xcf0fu &&
                g->scene_init_source.wrapper_pc==0x45e3u &&
                !g->scene_init.inner && g->scene_init.target==0xce8bu &&
                bus->mpr[6]==0x6bu) {
                /* The $CE90 JSR retains the actor's return frame. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xce8bu &&
                g->scene_init_source.wrapper_pc==0x45e3u &&
                !g->scene_init.inner && g->scene_init.target==0xce8bu &&
                g->scene_init.saved_mpr==0x69u && bus->mpr[6]==0x6bu) {
                /* The $40AF inline descriptor selects the $6B actor routine. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==0xc761u) {
                /* The live $C761 callee is owned by main init. */
            } else if (r==THERON_MAIN_INIT_FAR_CHILD && cpu->pc==
                (uint16_t)(g->scene_init_source.wrapper_pc-0xa3u) &&
                (g->scene_init.external_resume_pc==0xc145u || g->scene_init.external_resume_pc==0xc765u)) {
                g->scene_init_subphase=8;
            } else if (r==THERON_MAIN_INIT_FAR_CHILD) {
                g->scene_main_waiting=true;
                g->scene_main_resume_pc=g->scene_init.external_resume_pc;
                g->scene_main_resume_sp=cpu->pc==0xd647u ? cpu->sp :
                    (g->scene_init.target==0xce8bu && g->scene_main_resume_pc==0x4628u &&
                     (cpu->pc==0xcdeeu || cpu->pc==0xcefeu || cpu->pc==0xcef6u))
                    ? (uint8_t)(sp+2u) : sp;
            } else if (r==THERON_MAIN_INIT_STEP && initial_pc==0xc25bu &&
                cpu->pc==0xc25du && g->scene_init_subphase==0u &&
                (g->scene_init_source.wrapper_pc==0x45ddu ||
                 g->scene_init_source.wrapper_pc==0x45e3u) &&
                g->scene_init.active && !g->scene_init.inner &&
                g->scene_init.target==0xc141u && cpu->sp==0xf2u &&
                bus->mpr[2]==0x68u && bus->mpr[6]==0x6eu) {
                bool jp=g->scene_init_source.wrapper_pc==0x45ddu;
                const uint8_t frame[]={0x4d,0xc1,jp?0x77:0x7d,0x45,
                    jp?0x21:0x27,0x46,0x69,jp?0x89:0x8b,0x5d,
                    jp?0x09:0x0c,0x42,0x3f,0x40};
                uint8_t v;
                if (!g->scene_chain_enabled || !g->scene_reference_enabled ||
                    g->direction_source.jp!=jp) goto fault;
                for (unsigned i=0;i<sizeof frame;i++)
                    if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21f3u+i),&v) ||
                        v!=frame[i]) goto fault;
                g->scene_init_subphase=15u;
                g->scene_command_reference_active=true;
                g->scene_phase=68u;
            } else if (r==THERON_MAIN_INIT_STEP && initial_pc>=0xc242u && initial_pc<=0xc256u &&
                cpu->pc==0xc258u) {
                bool jp=g->scene_init_source.wrapper_pc==0x45ddu;
                if (!g->scene_chain_enabled || !g->scene_reference_enabled ||
                    (!jp && g->scene_init_source.wrapper_pc!=0x45e3u) ||
                    !g->scene_init.active || g->scene_init.inner ||
                    g->scene_init.target!=0xc141u || cpu->sp!=0xf2u ||
                    bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                    g->direction_source.jp!=jp) goto fault;
                const uint8_t frame[]={
                    0x4d,0xc1,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
                    jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40
                };
                for (unsigned i=0;i<sizeof frame;i++) {
                    uint8_t v;
                    if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21f3u+i),&v) ||
                        v!=frame[i]) goto fault;
                }
                /* The command reference owns the JSR and its builder.
                 * Keep the initializer frame live until the body resumes. */
                g->scene_init_subphase=15u;
                g->scene_command_reference_active=true;
                g->scene_phase=67u;
            } else if (r==THERON_MAIN_INIT_STEP &&
                ((initial_pc>=0xc332u && initial_pc<=0xc346u) ||
                 initial_pc==0xc3e3u || initial_pc==0xc3e5u || initial_pc==0xc3f9u) &&
                (cpu->pc==0xc347u || cpu->pc==0xc3e7u)) {
                /* Leave the next source branch to its existing external owner. */
                g->scene_main_waiting=true;
                g->scene_main_resume_pc=cpu->pc;
                g->scene_main_resume_sp=cpu->sp;
            } else if (r==THERON_MAIN_INIT_STEP && initial_pc==0xc44au &&
                cpu->pc==0xc44cu && g->scene_init_source.wrapper_pc==0x45ddu &&
                g->scene_init.target==0xc141u && !g->scene_init.inner) {
                static const uint8_t frame[]={
                    0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40
                };
                uint8_t v;
                if (!g->scene_chain_enabled || cpu->sp!=0xf2u ||
                    bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu) goto fault;
                for (unsigned i=0;i<sizeof frame;i++)
                    if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21f3u+i),&v) ||
                        v!=frame[i]) goto fault;
                /* The initializer's alternate exit uses the command's
                 * bit test and timed copy with this outer frame live. */
                g->scene_init_subphase=15u;
                g->scene_command_reference_active=true;
                g->scene_phase=71u;
            } else if (r==THERON_MAIN_INIT_STEP && initial_pc==0xc44au &&
                cpu->pc==0xc44cu) {
                g->scene_main_waiting=true;
                g->scene_main_resume_pc=cpu->pc;
                g->scene_main_resume_sp=cpu->sp;
            } else if (r==THERON_MAIN_INIT_STEP && initial_pc==0xc157u &&
                cpu->pc==0xc48eu && g->scene_init.target==0xc141u) {
                /* Resume the caller's coordinate stores and facing helper. */
                g->scene_init_active=false;
                g->scene_command_reference_active=true;
                g->scene_phase=78u;
            } else if (r==THERON_MAIN_INIT_STEP &&
                !(g->scene_init.inner && g->scene_init.target==0xd73bu &&
                  g->scene_init.next_pc==0xdcfbu) &&
                cpu->pc>=g->scene_tile_helper.trampoline_pc+0x3eu &&
                cpu->pc<g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline) {
                /* The inline body returned to the trampoline's restore half. */
                g->scene_init_subphase=7;
            } else if (r==THERON_MAIN_INIT_RETURN) {
                if (cpu->pc!=g->scene_init_outer_pc || cpu->sp!=g->scene_init_outer_sp)
                    goto fault;
                g->scene_init_active=false;
                if (cpu->pc==0x418au || cpu->pc==0x418fu) {
                    /* Startup called the initializer directly. Its caller
                     * owns the next inline far-call record. */
                    g->scene_prelude_call=true;
                } else {
                    g->scene_main_active=theron_v1_native_scene_main_owns(
                        &g->scene_main_source,&t->host->bus,cpu->pc);
                    if (!g->scene_main_active && cpu->pc==0x4089u) {
                        g->scene_main_waiting=true;
                        g->scene_main_resume_pc=cpu->pc;
                        g->scene_main_resume_sp=cpu->sp;
                    } else if (!g->scene_main_active) goto fault;
                }
            }
        }
        if (!cycles || cycles>limit) goto fault;
        g->previous_p=p;
        g->scene_prelude_remaining=cycles*ratio;
        uint64_t used=0;
        TheronV1HostAudioClockResult clock=theron_v1_host_audio_clock_advance(
            t->audio,g->scene_prelude_remaining,budget,&used);
        g->scene_prelude_remaining-=used;
        if (clock==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (clock!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_main_active) {
        if (cpu->pc==(g->scene_main_source.display_pc==0x4222u ? 0xbab4u : 0xbb37u)) {
            if (!scene_outline_tii_begin(g,speed)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        unsigned limit=(cpu->pc==0xba4au || cpu->pc==0xbacdu ||
            cpu->pc==0xbab4u || cpu->pc==0xbb37u) ? 143u :
            (cpu->pc==0x4210u || cpu->pc==0x4213u ||
             cpu->pc==0xb8f8u || cpu->pc==0xb90cu ||
             cpu->pc==0xb97bu || cpu->pc==0xb98fu) ? 29u : 8u;
        unsigned hd=g->scene_main_source.display_pc==0x4222u ? 0xbae5u : 0xbb68u;
        unsigned vd=g->scene_main_source.display_pc==0x4222u ? 0xbb86u : 0xbc09u;
        bool horizontal_block=cpu->pc==hd+3u || cpu->pc==hd+12u ||
            cpu->pc==hd+102u || cpu->pc==hd+111u;
        bool vertical_block=cpu->pc==vd+3u || cpu->pc==vd+12u ||
            cpu->pc==vd+37u || cpu->pc==vd+46u;
        if (horizontal_block || vertical_block) limit=209u;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,limit*ratio,budget))
            goto fault;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (theron_v1_adpcm_schedule_advance(&probe,limit*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t p=cpu->p,sp=cpu->sp;
        uint16_t pc=cpu->pc;
        unsigned cycles=0;
        TheronV1NativeSceneMainResult r=theron_v1_native_scene_main_step(
            &g->scene_main_source,&t->host->bus,cpu,&cycles);
        if (r==THERON_NATIVE_MAIN_INVALID || !cycles || cycles>limit) goto fault;
        if (r==THERON_NATIVE_MAIN_CALL && cpu->pc==0x411fu && g->scene_init_enabled) {
            g->scene_main_active=false;
            g->scene_init_active=true;
            g->scene_init_subphase=0;
            g->scene_init=(TheronV1NativeMainInit){0};
            g->scene_init_outer_pc=(uint16_t)(pc+3u);
            g->scene_init_outer_sp=sp;
        } else if (r==THERON_NATIVE_MAIN_CALL &&
            (pc==0x5d85u || pc==0x5d87u || pc==0x407au || pc==0x4084u ||
             pc==0x40a2u || pc==0x40afu || pc==0x40c2u || pc==0x40d7u ||
             pc==0x40feu) &&
            cpu->pc==g->scene_init_source.wrapper_pc &&
            g->scene_init_enabled) {
            g->scene_main_active=false;
            g->scene_init_active=true;
            g->scene_init_subphase=0;
            g->scene_init=(TheronV1NativeMainInit){.active=true,.saved_mpr=t->host->bus.mpr[6]};
            g->scene_init_outer_pc=(uint16_t)(pc+5u);
            g->scene_init_outer_sp=sp;
        } else if (r==THERON_NATIVE_MAIN_CALL && g->scene_init_enabled &&
            pc==(g->scene_main_source.display_pc==0x4222u ? 0x4837u : 0x483du) &&
            cpu->pc==g->scene_init_source.palette_pc) {
            /* The main loop calls the same palette selector as initialization.
             * Keep the live JSR frame while the selector owns the CPU. */
            g->scene_main_active=false;
            g->scene_init_active=true;
            g->scene_init_subphase=9;
            g->scene_init=(TheronV1NativeMainInit){0};
            g->scene_init_outer_pc=(uint16_t)(pc+3u);
            g->scene_init_outer_sp=sp;
        } else if (r==THERON_NATIVE_MAIN_CALL) {
            g->scene_main_waiting=true;
            unsigned skip=(pc==0x40a2u || pc==0x40afu || pc==0x40c2u ||
                pc==0x40d7u || pc==0x40e9u || pc==0x40f9u || pc==0x40feu ||
                pc==0x5d85u || pc==0x5d87u ||
                pc==0x47ddu || pc==0x47e3u) ? 5u :
                (pc==0xba84u || pc==0xba92u || pc==0xbb07u || pc==0xbb15u ||
                 pc==0xbacdu || pc==0xbb50u || pc==0xbb66u || pc==0xbbe9u) ? 2u : 3u;
            g->scene_main_resume_pc=(uint16_t)(pc+skip);
            g->scene_main_resume_sp=sp;
        } else if (r==THERON_NATIVE_MAIN_STEP && (pc==0x59b6u || pc==0x59b8u) &&
                   !theron_v1_native_scene_main_owns(&g->scene_main_source,&t->host->bus,cpu->pc)) {
            /* The restored indirect target may belong to another owner. */
            g->scene_main_waiting=true;
            g->scene_main_resume_pc=cpu->pc;
            g->scene_main_resume_sp=cpu->sp;
        } else if (r==THERON_NATIVE_MAIN_CALL_A097) g->scene_main_active=false;
        g->previous_p=p;
        g->scene_prelude_remaining=cycles*ratio;
        uint64_t used=0;
        TheronV1HostAudioClockResult clock=theron_v1_host_audio_clock_advance(
            t->audio,g->scene_prelude_remaining,budget,&used);
        g->scene_prelude_remaining-=used;
        if (clock==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (clock!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    /* The tile kernel may return directly to the US descriptor without
     * reporting a kernel return. Transfer phase 48 only for its authenticated
     * descriptor and frame, before the tile helper sees the next PC. */
    if (g->scene_chain_enabled && (!g->scene_phase || g->scene_phase==48u) &&
        !g->direction_source.jp && ub8aa_owns(&t->host->bus,cpu)) {
        g->scene_prelude_active=false; g->scene_prelude_call=false; g->scene_phase=234u;
    }
    if (g->scene_chain_enabled && (!g->scene_phase || g->scene_phase==48u) &&
        !g->direction_source.jp && ub851_owns(&t->host->bus,cpu)) {
        g->scene_prelude_active=false; g->scene_prelude_call=false; g->scene_phase=233u;
    }
    if (g->scene_chain_enabled && (!g->scene_phase || g->scene_phase==48u) &&
        !g->direction_source.jp && ub7f8_owns(&t->host->bus,cpu)) {
        g->scene_prelude_active=false; g->scene_prelude_call=false; g->scene_phase=231u;
    }
    if (g->scene_chain_enabled && (!g->scene_phase || g->scene_phase==48u) &&
        !g->direction_source.jp && ub71_owns(&t->host->bus,cpu)) {
        g->scene_prelude_active=false; g->scene_prelude_call=false; g->scene_phase=230u;
    }
    if (g->scene_chain_enabled && (!g->scene_phase || g->scene_phase==48u) &&
        !g->direction_source.jp && ub651_owns(&t->host->bus,cpu)) {
        g->scene_prelude_active=false; g->scene_prelude_call=false; g->scene_phase=229u;
    }
    if (g->scene_chain_enabled && (!g->scene_phase || g->scene_phase==48u) &&
        !g->direction_source.jp && ub584_owns(&t->host->bus,cpu)) {
        g->scene_prelude_active=false;
        g->scene_prelude_call=false;
        g->scene_phase=224u;
    }
    if (g->scene_chain_enabled && (!g->scene_phase || g->scene_phase==48u) &&
        !g->direction_source.jp &&
        theron_v1_native_scene_us_b0a8_owns(&t->host->bus,cpu)) {
        g->scene_prelude_active=false;
        g->scene_prelude_call=false;
        g->scene_phase=148u;
    }
    if (g->scene_chain_enabled && g->direction_source.jp && g->scene_prelude_call &&
        (g->scene_phase==35u || !g->scene_phase) && jb368_entry(&t->host->bus,cpu)) {
        g->scene_prelude_active=false;
        g->scene_prelude_call=false;
        g->scene_phase=160u;
    }
    if (g->scene_prelude_call) return THERON_NATIVE_GAME_TIMED_SCENE_CALL;
    /* The selected pose trampoline owns its CPU instructions until the
     * banked target JSR. The target must return to the real restore PC. */
    if (!g->pose_nested_far.phase && g->pose_far.phase==2 &&
        (g->pose_far.caller==0xc2d5u ||
         (g->pose_far.caller==(g->direction_source.jp?0x5d4au:0x5d4cu))) &&
        cpu->pc==(g->direction_source.jp?0x45ddu:0x45e3u)) {
        if (!theron_v1_native_pose_nested_far_begin(&t->host->bus,cpu,
                g->direction_source.jp,&g->pose_far,&g->pose_nested_far)) goto fault;
    }
    if (g->pose_nested_far.phase) {
        bool jp=g->direction_source.jp;
        TheronV1NativePoseFar *f=&g->pose_nested_far;
        bool child=f->phase==2 && cpu->pc>=0xddb3u && cpu->pc<=0xddf0u;
        bool slot_child=f->phase==2 && (jp ?
            ((f->caller==0xdc46u || f->caller==0xdc82u) &&
             ((cpu->pc>=0xcc77u && cpu->pc<=0xcca0u) ||
              (cpu->pc>=0x453au && cpu->pc<=0x459eu))) :
            ((f->caller==0xdc59u || f->caller==0xdc95u) &&
             ((cpu->pc>=0xcc85u && cpu->pc<=0xccaeu) ||
              (cpu->pc>=0x4540u && cpu->pc<=0x459eu))));
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        bool sprite_child=jp && f->phase==2 && (f->caller==0xdc46u || f->caller==0xdc82u) &&
            ((cpu->pc>=0x46d4u && cpu->pc<=0x4700u) ||
             (cpu->pc>=0x44e7u && cpu->pc<=0x44f0u));
        bool slot_io=f->phase==2u && f->caller==0xc4c0u;
        bool io_copy=slot_io && (cpu->pc==(jp?0x456cu:0x4572u) ||
            (cpu->pc>=(jp?0x4578u:0x457eu) && cpu->pc<=(jp?0x459eu:0x45a4u)));
        bool bounds_copy=jp && f->phase==2u && f->caller==0x5d70u &&
            (cpu->pc==0x45bdu || cpu->pc==0x45d3u);
        uint64_t max_cycles=io_copy ? 209u : bounds_copy ? 77u : sprite_child ? 8u : slot_child && (cpu->pc==0x456cu ||
            (cpu->pc>=0x4578u && cpu->pc<=0x459eu)) ? 209u : 7u;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,max_cycles*ratio,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,max_cycles*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        bool ok;
        if (sprite_child) {
            ok=theron_v1_startup_46f9_step(&t->host->bus,cpu,&cycles,jp);
        } else if (slot_child && cpu->pc>=0x4578u && cpu->pc<=0x459eu) {
            ok=theron_v1_native_game_command_reference_restore_step(&t->host->bus,cpu,jp,&cycles);
        } else if (slot_child) {
            ok=theron_v1_startup_slot_step(&t->host->bus,cpu,&cycles,jp);
        } else if (child) {
            TheronV1StartupDdb3Result r=theron_v1_startup_ddb3_step(&t->host->bus,cpu,&cycles,jp);
            ok=r==THERON_DDB3_STEP || r==THERON_DDB3_RETURN;
        } else {
            ok=theron_v1_native_pose_far_step(&t->host->bus,cpu,jp,f,&cycles);
        }
        if (!ok || !cycles || cycles>max_cycles) goto fault;
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (!g->pose_far.phase && g->pose_far.caller==(g->direction_source.jp?0x5d85u:0x5d87u) &&
        cpu->pc==(g->direction_source.jp?0x5d8au:0x5d8cu)) {
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,7u*ratio,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p; unsigned cycles=0;
        if(!theron_v1_native_game_command_postwait_return_step(&t->host->bus,cpu,&cycles) ||
           cycles!=7u) goto fault;
        /* Return ownership to the startup bridge at its finish call. */
        if(cpu->pc!=(g->direction_source.jp?0x420au:0x420du) || cpu->sp!=0xfdu) goto fault;
        g->scene_main_active=true;
        g->previous_p=previous; t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if(d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if(d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (!g->pose_far.phase && g->pose_far.caller==(g->direction_source.jp?0x5d4au:0x5d4cu) &&
        (cpu->pc==(g->direction_source.jp?0x5d4fu:0x5d51u) || cpu->pc==0xc5e3u || cpu->pc==0xc5ecu ||
         cpu->pc==0xc6fcu || cpu->pc==0xc6feu || cpu->pc==0xc14eu ||
         cpu->pc==0xc14fu || cpu->pc==0xc156u || cpu->pc==0xc157u ||
         (cpu->pc>=(g->direction_source.jp?0x4578u:0x457eu) && cpu->pc<=(g->direction_source.jp?0x459eu:0x45a4u) && cpu->sp==0xf6u))) {
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,209u*ratio,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,209u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        if (cpu->pc==0xc14fu) {
            TheronV1SceneColdMappedBus *b=&t->host->bus;
            static const uint8_t code[]={0x73,0xba,0x20,0x36,0x20,0x02,0x00,0x28,0x60};
            bool jp=g->direction_source.jp;
            const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40};
            uint8_t v;
            if (g->scene_tii.active || g->irq.entered || cpu->sp!=0xf3u ||
                (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
                b->mpr[6]!=0x6eu) goto fault;
            for(unsigned j=0;j<sizeof code;j++)
                if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xc14fu+j),&v) || v!=code[j]) goto fault;
            for(unsigned j=0;j<sizeof frame;j++)
                if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f5u+j),&v) || v!=frame[j]) goto fault;
            unsigned r=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20bau,.dst=0x2036u,
                .mode=3,.len=2,.ratio=r,.left=17u*r,.cpu=*cpu,.active=true};
            memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        bool restore=cpu->pc>=(g->direction_source.jp?0x4578u:0x457eu) && cpu->pc<=(g->direction_source.jp?0x459eu:0x45a4u);
        bool ok=restore?theron_v1_native_game_command_reference_restore_step(&t->host->bus,cpu,g->direction_source.jp,&cycles):
            theron_v1_native_game_command_postwait_return_step(&t->host->bus,cpu,&cycles);
        if (!ok || !cycles || cycles>(restore?209u:7u)) goto fault;
        if (restore && cpu->pc==(g->direction_source.jp?0x4622u:0x4628u)) {
            /* The selected slot's inner far state has completed. Resume
             * the enclosing $5D85 gateway using its original saved bank. */
            g->pose_far=(TheronV1NativePoseFar){.caller=g->direction_source.jp?0x5d85u:0x5d87u,.next_pc=g->direction_source.jp?0x4622u:0x4628u,
                .entry_sp=0xf9u,.saved_mpr6=0x69u,.phase=2u};
        }
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (!g->pose_far.phase && g->pose_far.caller==0xc554u &&
        (cpu->pc==0xc14eu || cpu->pc==0xc14fu || cpu->pc==0xc156u ||
         cpu->pc==0xc157u || cpu->pc==0xc162u || cpu->pc==0x5d4au)) {
        TheronV1SceneColdMappedBus *b=&t->host->bus;
        if (cpu->pc==0xc14fu) {
            if (!scene_command_tii_begin(g,speed)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,7u*ratio,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        bool ok=(cpu->pc==0xc162u || cpu->pc==0x5d4au) ?
            theron_v1_native_game_command_postwait_return_step(b,cpu,&cycles) :
            theron_v1_native_game_command_step(b,cpu,g->direction_source.jp,&cycles);
        if (!ok || !cycles || cycles>7u) goto fault;
        if (cpu->pc==(g->direction_source.jp?0x45ddu:0x45e3u) &&
            !theron_v1_native_pose_far_begin(b,cpu,g->direction_source.jp,&g->pose_far)) goto fault;
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if ((g->direction_source.jp || g->pose_far.caller==0xc51au || g->pose_far.caller==0xc554u) && !g->pose_far.phase &&
        ((g->pose_far.caller==0xc51au && cpu->pc>=0xc51fu && cpu->pc<=0xc554u) ||
         (g->pose_far.caller==0xc554u &&
          ((cpu->pc>=0xc559u && cpu->pc<=0xc576u) ||
           cpu->pc==0xc593u || cpu->pc==0xc596u || cpu->pc==0xc599u ||
           cpu->pc==0xc59cu || cpu->pc==0xc59eu || cpu->pc==0xc5a0u ||
           cpu->pc==0xc5a2u || cpu->pc==0xc5a4u || cpu->pc==0xc5a6u ||
           cpu->pc==0xc5abu || cpu->pc==0xc5aeu || cpu->pc==0xc5b0u ||
           cpu->pc==0xc5b2u || cpu->pc==(g->direction_source.jp?0x5d5cu:0x5d5eu) ||
           cpu->pc==0xc5a8u || cpu->pc==0xc5efu || cpu->pc==0xc5f1u ||
           cpu->pc==0xc5f3u || cpu->pc==0xc5f5u || cpu->pc==0xc5f8u ||
           cpu->pc==0xc6d9u || cpu->pc==0xc72fu || cpu->pc==0xc731u ||
           (cpu->pc>=0x4f6eu && cpu->pc<=(g->direction_source.jp?0x4fb1u:0x4fb6u)) ||
           (cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) || cpu->pc==0xc158u || cpu->pc==0xc15au || cpu->pc==0xc15cu ||
           cpu->pc==0xc15eu || cpu->pc==0xc160u)))) {
        TheronV1SceneColdMappedBus *b=&t->host->bus;
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        if (cpu->pc==0xc51fu) {
            static const uint8_t code[]={0x73,0x2b,0x29,0x2e,0x29,0x03,0x00};
            uint8_t v,lo,hi;
            const uint8_t outer[]={0x00,0x4d,0xc1,g->direction_source.jp?0x77:0x7d,0x45,g->direction_source.jp?0x21:0x27,0x46,
                0x69,g->direction_source.jp?0x89:0x8b,0x5d,g->direction_source.jp?0x09:0x0c,0x42,0x3f,0x40};
            if (g->scene_tii.active || g->irq.entered ||
                (cpu->sp!=0xeau && cpu->sp!=0xf1u) ||
                (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
                b->mpr[6]!=0x6eu) goto fault;
            if(cpu->sp==0xeau) {
                if(!theron_v1_scene_cold_bus_read(b,0x21f0u,&lo) || lo!=0x21u ||
                   !theron_v1_scene_cold_bus_read(b,0x21f1u,&hi) || hi!=0x46u) goto fault;
            } else {
                for(unsigned j=0;j<sizeof outer;j++)
                    if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f2u+j),&v) ||
                       v!=outer[j]) goto fault;
                if(g->pose_far.caller!=0xc51au) goto fault;
            }
            for (unsigned j=0;j<sizeof code;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xc51fu+j),&v) ||
                    v!=code[j]) goto fault;
            g->scene_tii=(TheronV1NativeLoadedTia){.src=0x292b,.dst=0x292e,
                .mode=2,.len=3,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
            memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,8u*ratio,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,8u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        if ((cpu->pc>=0xc5abu && cpu->pc<=0xc5b2u) ||
            (cpu->pc>=0xc593u && cpu->pc<=0xc5a8u) ||
            (cpu->pc>=0xc5efu && cpu->pc<=0xc5f8u) || cpu->pc==0xc6d9u) {
            uint8_t lo,hi,v;
            const uint8_t outer[]={0x4d,0xc1,g->direction_source.jp?0x77:0x7d,0x45,
                g->direction_source.jp?0x21:0x27,0x46,0x69,
                g->direction_source.jp?0x89:0x8b,0x5d,
                g->direction_source.jp?0x09:0x0c,0x42,0x3f,0x40};
            if (g->scene_tii.active || g->irq.entered || (cpu->p&0x28u) ||
                b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu)
                goto fault;
            if (cpu->sp==0xebu) {
                if (!theron_v1_scene_cold_bus_read(b,0x21f0u,&lo) || lo!=0x21u ||
                    !theron_v1_scene_cold_bus_read(b,0x21f1u,&hi) || hi!=0x46u) goto fault;
            } else if (cpu->sp==0xf2u) {
                for (unsigned j=0;j<sizeof outer;j++)
                    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f3u+j),&v) ||
                        v!=outer[j]) goto fault;
                if (g->pose_far.caller!=0xc554u) goto fault;
            } else goto fault;
        }
        if (cpu->pc==(g->direction_source.jp?0x5d5cu:0x5d5eu)) {
            uint8_t lo,hi;
            if ((cpu->sp!=0xf0u && cpu->sp!=0xe9u) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
                lo!=0xb4u || hi!=0xc5u) goto fault;
        }
        bool command=(cpu->pc>=0xc5abu && cpu->pc<=0xc5b2u) ||
            cpu->pc==(g->direction_source.jp?0x5d5cu:0x5d5eu) ||
            (cpu->pc>=0xc593u && cpu->pc<=0xc6d9u) ||
            cpu->pc==0xc72fu || cpu->pc==0xc731u ||
            (cpu->pc>=0x4f6eu && cpu->pc<=(g->direction_source.jp?0x4fb1u:0x4fb6u)) ||
            (cpu->pc>=0x44e7u && cpu->pc<=0x44f0u);
        bool ok=command ?
            theron_v1_native_game_command_step(b,cpu,g->direction_source.jp,&cycles) :
            theron_v1_native_game_command_postwait_return_step(b,cpu,&cycles);
        if (!ok || !cycles || cycles>8u) goto fault;
        if (cpu->pc==(g->direction_source.jp?0x45ddu:0x45e3u) &&
            !theron_v1_native_pose_far_begin(b,cpu,g->direction_source.jp,&g->pose_far)) goto fault;
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->pose_far.phase==2u &&
        g->pose_far.caller==(g->direction_source.jp?0x5d91u:0x5d93u) &&
        cpu->pc!=(g->direction_source.jp?0x4622u:0x4628u)) {
        /* The movement visibility target shares the source-owned pointer
         * body with main initialization. Its live far frame is checked by
         * the visibility owner on every instruction. */
        bool jp=g->direction_source.jp;
        if (!g->scene_init_enabled ||
            g->scene_init_source.wrapper_pc!=(jp?0x45ddu:0x45e3u)) goto fault;
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,7u*ratio,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        bool stepped;
        if (jp && cpu->pc>=0xc9c5u && cpu->pc<=0xc9eeu) {
            /* The generated owner checks the live JP bytes and far frame.
             * The mapper and the US body retain the native source owner. */
            if (g->scene_init_source.tag!=UINT32_C(0x4d494e31)) goto fault;
            stepped=theron_v1_lift_visibility_step(&t->host->bus,cpu,&cycles);
        } else {
            stepped=theron_v1_native_main_visibility_step(&g->scene_init_source,
                &t->host->bus,cpu,&cycles);
        }
        if (!stepped || !cycles || cycles>7u) goto fault;
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->pose_far.phase && !(g->pose_far.caller==
            (g->direction_source.jp?0x5d5cu:0x5d5eu) && g->scene_phase)) {
        bool jp=g->direction_source.jp;
        uint16_t restore=jp?0x4622u:0x4628u;
        uint16_t target=jp?0xd8ecu:0xd8ffu;
        uint16_t draw=jp?0xdbfau:0xdc0du;
        uint16_t off=(uint16_t)(cpu->pc-draw);
        uint16_t tail=(uint16_t)(cpu->pc-(jp?0x4578u:0x457eu));
        bool pose_root=g->pose_far.phase==2 && g->pose_far.caller==0xc2d5u;
        bool slot_next=g->pose_far.phase==2u && g->pose_far.caller==(jp?0x5d4au:0x5d4cu);
        bool main_calc=g->pose_far.phase==2 &&
            g->pose_far.caller==(jp?0x47d3u:0x47d9u) &&
            ((cpu->pc>=0xc9bdu && cpu->pc<=0xc9eeu) ||
             (cpu->pc>=(jp?0x44e7u:0x44edu) && cpu->pc<=(jp?0x44f0u:0x44f6u)));
        bool main_body=g->pose_far.phase==2 &&
            g->pose_far.caller==(jp?0x47d3u:0x47d9u) &&
            cpu->pc>=0xcc1bu && cpu->pc<=0xcc39u;

        if (pose_root && ((jp ? (cpu->pc==0xa37du || cpu->pc==0xa386u || cpu->pc==0xa3e9u || cpu->pc==0xa3f2u) :
                (cpu->pc==0xa1f9u || cpu->pc==0xa202u || cpu->pc==0xa265u || cpu->pc==0xa26eu)) || (jp && cpu->pc==0xa190u) || cpu->pc==(jp?0xa135u:0xa123u) || cpu->pc==(jp?0xa47du:0xa30au) || off==26u || cpu->pc==(jp?0x5c83u:0x5c85u) || cpu->pc==(jp?0xb920u:0xb9a3u) ||
                cpu->pc==(jp?0xb985u:0xba08u))) {
            unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            if (!theron_v1_native_pose_draw_tii_begin(&g->scene_tii,&t->host->bus,
                    cpu,jp,&g->pose_far,ratio)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        bool slot_target=g->pose_far.phase==2u && g->pose_far.caller==(jp?0x5d5cu:0x5d5eu) && (cpu->pc==0xcaccu || cpu->pc==0xcacfu || cpu->pc==0xcad1u ||
                cpu->pc==0xcad3u || cpu->pc==0xcad5u || cpu->pc==0xcad7u ||
                cpu->pc==0xcad9u || cpu->pc==0xcadbu || cpu->pc==0xcadeu ||
                cpu->pc==0xcae0u || cpu->pc==0xcae2u || cpu->pc==0xcae5u ||
                cpu->pc==0xcae7u || cpu->pc==0xcae9u || cpu->pc==0xcaeau ||
                cpu->pc==0xcaecu || (cpu->pc>=(jp?0x510cu:0x5111u) &&
                 cpu->pc<=(jp?0x5112u:0x5117u)));
        if (slot_next && (cpu->pc==0x5d70u || cpu->pc==0x5d75u)) {
            unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            TheronV1AdpcmSchedule probe=*t->audio->audio;
            if (!theron_v1_host_line_clock_can_advance(t->audio->line,7u*ratio,budget) ||
                theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
                goto fault;
            unsigned cycles=0;
            uint8_t previous=cpu->p;
            if (!theron_v1_native_pose_target_step(&t->host->bus,cpu,jp,&g->pose_far,&cycles) ||
                !cycles || cycles>7u) goto fault;
            g->previous_p=previous;
            t->pending_master=cycles*ratio;
            TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
            if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
            if (d!=THERON_STAGE2_TIMED_READY) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (slot_next && cpu->pc==0xc4c5u) {
            TheronV1SceneColdMappedBus *b=&t->host->bus;
            static const uint8_t code[]={0x73,0xa8,0x20,0x36,0x20,0x02,0x00,0x60};
            const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6e,jp?0x4e:0x50,0x5d,0xe2,0xc5};
            uint8_t v;
            if (g->scene_tii.active || g->irq.entered || cpu->sp!=0xe9u ||
                g->pose_far.entry_sp!=0xeeu || (cpu->p&0x28u) ||
                b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) goto fault;
            for (unsigned j=0;j<sizeof code;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xc4c5u+j),&v) || v!=code[j]) goto fault;
            for (unsigned j=0;j<sizeof frame;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21eau+j),&v) || v!=frame[j]) goto fault;
            unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20a8u,.dst=0x2036u,
                .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
            memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (slot_next && cpu->pc==0xc246u) {
            TheronV1SceneColdMappedBus *b=&t->host->bus;
            static const uint8_t code[]={0x73,0x36,0x20,0xa8,0x20,0x02,0x00};
            uint8_t v;
            if (g->scene_tii.active || g->irq.entered ||
                cpu->sp!=(g->pose_far.entry_sp==0xe7u?0xe2u:0xe9u) ||
                (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
                b->mpr[6]!=0x6du) goto fault;
            for (unsigned j=0;j<sizeof code;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+j),&v) ||
                    v!=code[j]) goto fault;
            unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            g->scene_tii=(TheronV1NativeLoadedTia){.src=0x2036u,.dst=0x20a8u,
                .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
            memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        if (slot_next && cpu->pc==0xc313u) {
            TheronV1SceneColdMappedBus *b=&t->host->bus;
            static const uint8_t code[]={0x73,0xa8,0x20,0x36,0x20,0x02,0x00};
            unsigned shift=g->pose_far.entry_sp==0xeeu?7u:0u;
            const uint8_t frame[]={jp?0x77u:0x7du,0x45,jp?0x21u:0x27u,0x46,
                                   0x6e,jp?0x4eu:0x50u,0x5d,shift?0xe2u:0x78u,0xc5};
            uint8_t v;
            if (g->scene_tii.active || g->irq.entered ||
                (g->pose_far.entry_sp!=0xe7u && g->pose_far.entry_sp!=0xeeu) ||
                cpu->sp!=(uint8_t)(0xe2u+shift) || (cpu->p&0x28u) ||
                b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du)
                goto fault;
            for (unsigned j=0;j<sizeof code;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+j),&v) ||
                    v!=code[j]) goto fault;
            for (unsigned j=0;j<sizeof frame;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e3u+shift+j),&v) ||
                    v!=frame[j]) goto fault;
            unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20a8u,.dst=0x2036u,
                .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
            memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        bool postwait=g->pose_far.phase==2u && (g->pose_far.caller==0xc51au || g->pose_far.caller==0xc554u);
        if (postwait && cpu->pc==0xd15eu) {
            TheronV1SceneColdMappedBus *b=&t->host->bus;
            static const uint8_t code[]={0x73,0x8a,0x20,0xb6,0x20,0x02,0x00};
            uint8_t v,lo,hi;
            unsigned shift=cpu->sp==0xeau?7u:0u;
            if (g->scene_tii.active || g->irq.entered || cpu->sp!=(uint8_t)(0xe3u+shift) ||
                (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
                b->mpr[6]!=0x6eu ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e4u+shift),&lo) || lo!=(jp?0x77u:0x7du) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e5u+shift),&hi) || hi!=0x45u ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e6u+shift),&lo) || lo!=(jp?0x21u:0x27u) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e7u+shift),&hi) || hi!=0x46u ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e8u+shift),&v) || v!=0x6eu ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e9u+shift),&lo) ||
                lo!=(g->pose_far.caller==0xc554u?0x58u:0x1eu) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21eau+shift),&hi) || hi!=0xc5u)
                goto fault;
            /* The live far return identifies one of the two source calls. */
            const uint8_t call[]={0x20,jp?0xdd:0xe3,0x45,0x56,0xd1};
            for (unsigned j=0;j<sizeof call;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(g->pose_far.caller+j),&v) ||
                    v!=call[j]) goto fault;
            for (unsigned j=0;j<sizeof code;j++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+j),&v) ||
                    v!=code[j]) goto fault;
            unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
            g->scene_tii=(TheronV1NativeLoadedTia){.src=0x208a,.dst=0x20b6,
                .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
            memcpy(g->scene_tii.mpr,b->mpr,sizeof g->scene_tii.mpr);
            return THERON_NATIVE_GAME_TIMED_STEP;
        }

        bool scene_resume_target=!jp && g->pose_far.phase==2u &&
            g->pose_far.caller==0xd342u && t->host->bus.mpr[6]==0x6bu &&
            (cpu->pc==0xd1ccu || cpu->pc==0xd1cfu || cpu->pc==0xd1d1u ||
             cpu->pc==0xd1d4u || cpu->pc==0xd1d6u || cpu->pc==0xd1d8u ||
             cpu->pc==0xd1dbu || cpu->pc==0xd1ddu || cpu->pc==0xd1dfu ||
             cpu->pc==0xd1e2u || cpu->pc==0xd1e4u || cpu->pc==0xd1ebu ||
             cpu->pc==0xd1eeu || cpu->pc==0xd22eu ||
             cpu->pc==0xd1f0u || cpu->pc==0xd1f3u || cpu->pc==0xd1f4u ||
             cpu->pc==0xd1f7u || cpu->pc==0xd1fau || cpu->pc==0xd1fcu ||
             cpu->pc==0xd1feu || (cpu->pc>=0x44edu && cpu->pc<=0x44f6u) ||
             cpu->pc==0xd201u || cpu->pc==0xd204u || cpu->pc==0xd207u ||
             cpu->pc==0xd209u || cpu->pc==0xd20bu || cpu->pc==0xd20du ||
             cpu->pc==0xd20fu || cpu->pc==0xd212u || cpu->pc==0xd214u);
        bool pose_target=scene_resume_target || (slot_next && t->host->bus.mpr[6]==0x6du &&
            ((cpu->pc>=0xc2a9u && cpu->pc<=0xc311u) ||
             (cpu->pc>=0xc31au && cpu->pc<=0xc33eu) ||
             (cpu->pc>=0xc341u && cpu->pc<=0xc34du) ||
             (cpu->pc>=0xc350u && cpu->pc<=0xc37bu) ||
             (cpu->pc>=0xc3acu && cpu->pc<=0xc3d3u) || cpu->pc==0xc421u ||
             (cpu->pc>=0xc477u && cpu->pc<=0xc4adu) ||
             (cpu->pc>=(jp?0x51b2u:0x51b7u) && cpu->pc<=(jp?0x51e3u:0x51e8u)) ||
             (cpu->pc>=0x524cu && cpu->pc<=0x5258u) ||
             (cpu->pc>=0xc4b4u && cpu->pc<=0xc4c0u) || cpu->pc==0xc4ccu ||
             (cpu->pc>=0x5247u && cpu->pc<=0x524bu) ||
             (cpu->pc>=0x5230u && cpu->pc<=0x5238u) ||
             (cpu->pc>=0x51c5u && cpu->pc<=0x51ceu) ||
             (cpu->pc>=0x5160u && cpu->pc<=(jp?0x5191u:0x5196u)) ||
             (cpu->pc>=0x5104u && cpu->pc<=0x5112u))) || (postwait && (cpu->pc==0xd156u || cpu->pc==0xd15au || cpu->pc==0xd15cu || (cpu->pc>=0xd165u && cpu->pc<=0xd1b7u))) || (slot_next && (cpu->pc==0xc23eu ||
            (cpu->pc>=0xc242u && cpu->pc<=0xc27du) ||
             (!jp && ((cpu->pc>=0xc2bau && cpu->pc<=0xc311u) ||
              (cpu->pc>=0x5111u && cpu->pc<=0x5117u) ||
              (cpu->pc>=0xc31au && cpu->pc<=0xc34du) ||
              (cpu->pc>=0x524cu && cpu->pc<=0x525du) ||
              (cpu->pc>=0x5235u && cpu->pc<=0x523du) ||
              (cpu->pc>=0x51cau && cpu->pc<=0x51d3u) ||
              (cpu->pc>=0xc4b4u && cpu->pc<=0xc4bdu) ||
              (cpu->pc>=0x503bu && cpu->pc<=0x506eu) ||
              (cpu->pc>=0x4fd3u && cpu->pc<=0x502au) ||
              (cpu->pc>=0x50ccu && cpu->pc<=0x50f5u) ||
              (cpu->pc>=0x4facu && cpu->pc<=0x4fb6u) ||
              (cpu->pc>=0x44edu && cpu->pc<=0x44f6u) ||
              (cpu->pc>=0x4515u && cpu->pc<=0x452bu) ||
              cpu->pc==0x5040u || (cpu->pc>=0x4fb7u && cpu->pc<=0x4fc7u) ||
              cpu->pc==0x4fcbu || cpu->pc==0x4fcdu || cpu->pc==0x4fcfu || cpu->pc==0x4fd1u ||
              (cpu->pc>=0x50ccu && cpu->pc<=0x50f5u) ||
              (cpu->pc>=0x4facu && cpu->pc<=0x4fb6u) ||
              (cpu->pc>=0x44edu && cpu->pc<=0x44f6u) ||
              (cpu->pc>=0x5100u && cpu->pc<=0x5105u) ||
              (cpu->pc>=0xc267u && cpu->pc<=0xc2b9u) ||
              (cpu->pc>=0x5039u && cpu->pc<=0x503fu) ||
              (cpu->pc>=0x5111u && cpu->pc<=0x5117u) ||
              (cpu->pc>=0x5bc8u && cpu->pc<=0x5bd4u) ||
              (cpu->pc>=0x50f6u && cpu->pc<=0x50feu) ||
              (cpu->pc>=0x4fb7u && cpu->pc<=0x4fc6u) ||
              (cpu->pc>=0x5106u && cpu->pc<=0x5110u) ||
              cpu->pc==0x5be3u || cpu->pc==0x5be5u)) ||
            (jp && g->pose_far.entry_sp==0xeeu &&
             ((cpu->pc>=0xc282u && cpu->pc<=0xc2a6u) ||
              cpu->pc==0x50f1u || cpu->pc==0x50f4u || cpu->pc==0x50f6u ||
              cpu->pc==0x50f9u || cpu->pc==0x50fbu ||
              cpu->pc==0x5101u || cpu->pc==0x5103u ||
              (cpu->pc>=0x5104u && cpu->pc<=0x510bu) ||
              (cpu->pc>=0x50fdu && cpu->pc<=0x5100u) ||
              (cpu->pc>=0x4fb2u && cpu->pc<=0x4fc1u) ||
              (cpu->pc>=0x50c7u && cpu->pc<=0x50f0u) ||
              (cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) ||
              (cpu->pc>=0x4fa7u && cpu->pc<=0x4fb1u))) ||
            ((g->pose_far.entry_sp==0xe7u || g->pose_far.entry_sp==0xeeu) &&
             ((cpu->pc>=0x5034u && cpu->pc<=0x5069u) || cpu->pc==0x4fc2u ||
              (cpu->pc>=0x4fd0u && cpu->pc<=0x5025u) ||
              (cpu->pc>=0x4fc6u && cpu->pc<=0x4fcfu) ||
              (cpu->pc>=0x4fb2u && cpu->pc<=0x4fc1u) ||
              (cpu->pc>=0x50c7u && cpu->pc<=0x50f0u) ||
              (cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) ||
              (cpu->pc>=0x4fa7u && cpu->pc<=0x4fb1u))) ||
            (g->pose_far.entry_sp==0xe7u && ((cpu->pc>=0xc282u && cpu->pc<=0xc2a6u) ||
             cpu->pc==0x50f1u || cpu->pc==0x50f4u || cpu->pc==0x50f6u || cpu->pc==0x50f9u || cpu->pc==0x50fbu || (cpu->pc>=0x50fdu && cpu->pc<=0x5100u) ||
             cpu->pc==0x5034u || cpu->pc==0x503bu || cpu->pc==0x4fc2u ||
             (cpu->pc>=0x50c7u && cpu->pc<=0x50f0u) ||
             (cpu->pc>=0x4fa7u && cpu->pc<=0x4fb1u) ||
             (cpu->pc>=0x4fb2u && cpu->pc<=0x5025u))) ||
            (cpu->pc>=0x510cu && cpu->pc<=0x5112u) ||
            (cpu->pc>=0x5bc6u && cpu->pc<=0x5be0u) ||
            (cpu->pc>=0x5259u && cpu->pc<=0x5271u) ||
            (cpu->pc>=0x51c5u && cpu->pc<=0x51c7u) ||
            (cpu->pc>=0x5142u && cpu->pc<=0x515du) ||
            (cpu->pc>=0x59b9u && cpu->pc<=0x5a44u) ||
            (cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) ||
            (cpu->pc>=0x53efu && cpu->pc<=0x5433u) ||
            cpu->pc==0x5be1u || cpu->pc==0x5be3u)) || slot_target ||
            (pose_root && cpu->pc>=target && cpu->pc<=target+0x32u);
        uint16_t sub=jp?0x5c73u:0x5c75u, inner=jp?0x5cbau:0x5cbcu,
            mapper=jp?0x44fbu:0x4501u;
        uint16_t si=(uint16_t)(cpu->pc-inner), mi=(uint16_t)(cpu->pc-mapper);
        uint16_t helper=jp?0x5981u:0x5983u;
        uint16_t bitmap=jp?0xb92au:0xb9adu, rect=jp?0xb8c3u:0xb946u;
        bool pose_sub=pose_root && ((jp && cpu->pc==0xa197u) ||
            (jp && cpu->pc>=0xa357u && cpu->pc<=0xa3fau) ||
            (!jp && cpu->pc>=0xa1f7u && cpu->pc<=0xa276u) ||
            (jp && cpu->pc>=0xa19au && cpu->pc<=0xa236u) ||
            (!jp && cpu->pc==0xa1f7u) ||
            (!jp && cpu->pc>=0xa1d3u && cpu->pc<0xa1f7u) ||
            (!jp && cpu->pc>=0xa156u && cpu->pc<=0xa178u) ||
            (!jp && cpu->pc>=0x44f7u && cpu->pc<=0x4500u) || (jp && cpu->pc>=0xa144u && cpu->pc<=0xa18eu) ||
            (!jp && cpu->pc>=0xa132u && cpu->pc<=0xa153u) || (cpu->pc>=(jp?0xa120u:0xa110u) && cpu->pc<=(jp?0xa143u:0xa131u)) || (cpu->pc>=(jp?0xa48cu:0xa319u) && cpu->pc<=(jp?0xa4bau:0xa341u)) ||
            (!jp && cpu->pc>=0xa2feu && cpu->pc<=0xa309u) || (cpu->pc>=(jp?0x5eabu:0x5e78u) && cpu->pc<=(jp?0x5eb5u:0x5e78u)) || (cpu->pc>=(jp?0xa47du:0xa30au) && cpu->pc<=(jp?0xa48au:0xa317u)) ||
            (cpu->pc>=(jp?0xa421u:0xa2a4u) && cpu->pc<=(jp?0xa47cu:0xa2fdu)) ||
            (cpu->pc>=(jp?0xa407u:0xa283u) && cpu->pc<(jp?0xa415u:0xa291u)) || (cpu->pc>=bitmap && cpu->pc<bitmap+28u) ||
            (cpu->pc>=rect && cpu->pc<rect+28u) ||
            cpu->pc==bitmap+28u || cpu->pc==bitmap+98u || cpu->pc==bitmap+100u ||
            (cpu->pc>=helper && cpu->pc<helper+34u) ||
            (cpu->pc>=(jp?0x59a3u:0x59a5u) && cpu->pc<=(jp?0x59b8u:0x59bau)) ||
            cpu->pc==(jp?0x5ccbu:0x5ccdu) ||
            cpu->pc==sub+3u || cpu->pc==(jp?0x5be4u:0x5be6u) ||
            cpu->pc==sub+6u || cpu->pc==sub+8u || cpu->pc==sub+10u ||
            cpu->pc==sub+13u || cpu->pc==(jp?0x5d97u:0x5d99u) ||
            cpu->pc==(jp?0x5d9cu:0x5d9eu) ||
            cpu->pc==(jp?0x5c8au:0x5c8cu) ||
            cpu->pc==(jp?0x5cabu:0x5cadu) || cpu->pc==(jp?0x5cadu:0x5cafu) ||
            cpu->pc==(jp?0x5cafu:0x5cb1u) || cpu->pc==(jp?0x5cb2u:0x5cb4u) ||
            (cpu->pc>=(jp?0x5e93u:0x5e60u) && cpu->pc<=(jp?0x5ea8u:0x5e75u)) ||
            (cpu->pc>=(jp?0x5de1u:0x5de3u) && cpu->pc<=(jp?0x5de5u:0x5de7u)) ||
            cpu->pc==(jp?0x52fcu:0x5301u) || cpu->pc==(jp?0x52feu:0x5303u) ||
            cpu->pc==(jp?0x51c5u:0x51cau) || cpu->pc==(jp?0x51c6u:0x51cbu) ||
            cpu->pc==(jp?0x51c7u:0x51ccu) ||
            (cpu->pc>=0x59b9u && cpu->pc<=0x5a44u) ||
            (cpu->pc>=(jp?0x5142u:0x5147u) && cpu->pc<=(jp?0x5178u:0x517du)) ||
            (cpu->pc>=(jp?0x51cau:0x51cfu) && cpu->pc<=(jp?0x51ceu:0x51d3u)) ||
            (cpu->pc>=(jp?0x5301u:0x5306u) && cpu->pc<=(jp?0x5306u:0x530bu)) ||
            (cpu->pc>=(jp?0x510cu:0x5111u) && cpu->pc<=(jp?0x5112u:0x5117u)) ||
            (cpu->pc>=(jp?0x44e7u:0x44edu) && cpu->pc<=(jp?0x44f0u:0x44f6u)) ||
            cpu->pc==(jp?0xb927u:0xb9aau) || cpu->pc==sub || si==0 || si==2 || si==4 ||
            si==6 || si==9 || mi==0 || mi==1 || mi==2 || mi==3 || mi==5 ||
            mi==7 || mi==8 || mi==9);
        bool pose_draw=pose_sub || (pose_root && !jp &&
            ((cpu->pc>=0xdbf6u && cpu->pc<=0xdc0cu) ||
             (cpu->pc>=0xdc3eu && cpu->pc<=0xdcdeu) ||
             cpu->pc==0x5ba5u || cpu->pc==0x5ba8u || cpu->pc==0x5babu ||
             (cpu->pc>=0x5b62u && cpu->pc<=0x5b98u))) || (pose_root && jp &&
            cpu->pc>=0xdbe3u && cpu->pc<=0xdbf9u) || (pose_root && jp &&
            ((cpu->pc>=0xdc2bu && cpu->pc<=0xdc5bu) ||
             (cpu->pc>=0xdc5du && cpu->pc<=0xdc8eu) ||
             (cpu->pc>=0xdc90u && cpu->pc<=0xdccbu) ||
             cpu->pc==0x5ba3u || cpu->pc==0x5ba6u || cpu->pc==0x5ba9u ||
             (cpu->pc>=0x5b60u && cpu->pc<=0x5b96u))) ||
            (pose_root && ((off==0 || off==4 || off==6 || off==8 ||
            off==10 || off==13 || off==15 || off==16 || off==19 || off==21 || off==24 || off==33 ||
            off==36 || off==38 || off==40 || off==43 || off==46) ||
            tail==0 || tail==2 || tail==4 || tail==6 || tail==9 || tail==12 ||
            tail==13 || tail==14 || tail==16 || tail==19 || tail==21 || tail==22 ||
            tail==25 || tail==27 || tail==34 || tail==36 || tail==38));
        /* A selected US type reader has a different stack from the
         * draw caller of the same address builder. */
        bool us_type_builder=slot_next && !jp &&
            ((cpu->pc>=0x5147u && cpu->pc<=0x517du) ||
             (cpu->pc>=0x5111u && cpu->pc<=0x5117u) ||
             (cpu->pc>=0x44edu && cpu->pc<=0x44f6u));
        if (us_type_builder) {
            uint8_t lo,hi;
            unsigned d1=(uint8_t)(g->pose_far.entry_sp-15u);
            unsigned d2=(uint8_t)(g->pose_far.entry_sp-9u);
            uint16_t a=(uint16_t)(0x2100u|(uint8_t)(d1+1u));
            bool first=cpu->sp<=d1 && cpu->sp>=d1-4u &&
                theron_v1_scene_cold_bus_read(&t->host->bus,a,&lo) &&
                theron_v1_scene_cold_bus_read(&t->host->bus,(uint16_t)(a+1u),&hi) &&
                (lo|((unsigned)hi<<8))==0x51ceu;
            a=(uint16_t)(0x2100u|(uint8_t)(d2+1u));
            bool second=cpu->sp<=d2 && cpu->sp>=d2-4u &&
                theron_v1_scene_cold_bus_read(&t->host->bus,a,&lo) &&
                theron_v1_scene_cold_bus_read(&t->host->bus,(uint16_t)(a+1u),&hi) &&
                (lo|((unsigned)hi<<8))==0x518bu;
            a=(uint16_t)(0x21e2u);
            bool bounds=g->pose_far.entry_sp==0xeeu && cpu->sp<=0xe1u && cpu->sp>=0xddu &&
                theron_v1_scene_cold_bus_read(&t->host->bus,a,&lo) &&
                theron_v1_scene_cold_bus_read(&t->host->bus,(uint16_t)(a+1u),&hi) &&
                (lo|((unsigned)hi<<8))==0x51ceu;
            us_type_builder=first || second || bounds;
            if (us_type_builder) { pose_draw=false; pose_target=true; }
        }
        uint16_t service=jp?0x58ffu:0x5901u, result=jp?0x58d1u:0x58d3u;
        uint16_t range=jp?0x58c6u:0x58c8u;
        uint16_t so=(uint16_t)(cpu->pc-service), ro=(uint16_t)(cpu->pc-result),
            co=(uint16_t)(cpu->pc-range);
        bool pose_service=pose_root && (so==0 || so==2 || so==4 || so==6 || so==8 || so==10 || so==12 || so==14 ||
            co==0 || co==1 || co==3 || co==5 || co==7 || co==9 || ro==0 || ro==2 || ro==3 || ro==5);
        unsigned pose_bios_depth=0;
        if (cpu->pc>=0xf1e3u && cpu->pc<=0xf27du) pose_bios_depth=2u;
        else if (cpu->pc>=0xf2ccu && cpu->pc<=0xf308u) {
            uint8_t lo,hi;
            if (cpu->pc>=0xf300u) {
                if (theron_v1_scene_cold_bus_read(&t->host->bus,
                        (uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) &&
                    theron_v1_scene_cold_bus_read(&t->host->bus,
                        (uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi))
                    pose_bios_depth=((lo|((unsigned)hi<<8))==0xf2d9u?3u:2u)+2u;
            } else pose_bios_depth=(cpu->pc>=0xf2d6u && cpu->pc<=0xf2e0u?1u:0u)+2u;
        }
        bool pose_bios=pose_root && jp && (cpu->pc==0xe060u ||
            (cpu->pc>=0xf124u && cpu->pc<=0xf308u)) &&
            theron_v1_native_pose_jp_bios_frame(&t->host->bus,cpu->sp,pose_bios_depth);
        bool pose_child=pose_root && theron_v1_startup_5be4_pose_child_owns(&t->host->bus,cpu,jp);
        bool pose_lookup=pose_root && theron_v1_startup_5be4_pose_owns(&t->host->bus,cpu,jp);
        bool postwait_restore=(postwait || slot_next) && cpu->pc>=(jp?0x4578u:0x457eu) && cpu->pc<=(jp?0x459eu:0x45a4u);
        bool pose_helper=(pose_root || slot_next || postwait) && theron_v1_native_game_command_helper_owns(
            &t->host->bus,cpu->pc,jp);
        bool us_type_reader=slot_next && !jp &&
            ((cpu->pc>=0x51cau && cpu->pc<=0x51d3u) ||
             (cpu->pc>=0x5235u && cpu->pc<=0x523du) ||
             (cpu->pc>=0x524cu && cpu->pc<=0x525du));
        if (us_type_reader) {
            uint8_t lo,hi;
            uint16_t a=g->pose_far.entry_sp==0xeeu?0x21e8u:0x21e1u;
            us_type_reader=theron_v1_scene_cold_bus_read(&t->host->bus,a,&lo) &&
                theron_v1_scene_cold_bus_read(&t->host->bus,(uint16_t)(a+1u),&hi) &&
                (hi==0xc3u && (lo==0x4fu || lo==0x54u));
            if (us_type_reader) { pose_draw=false; pose_target=true; }
        }
        bool us_type_product=false;
        if (slot_next && !jp && cpu->pc>=0x59bbu && cpu->pc<=0x5a44u &&
            (cpu->sp==0xdcu || cpu->sp==0xd5u || cpu->sp==0xe2u || cpu->sp==0xdbu ||
             cpu->sp==0xdfu || cpu->sp==0xd8u || cpu->sp==0xdeu || cpu->sp==0xddu)) {
            uint8_t lo,hi;
            uint16_t a=(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u));
            us_type_product=theron_v1_scene_cold_bus_read(&t->host->bus,a,&lo) &&
                theron_v1_scene_cold_bus_read(&t->host->bus,(uint16_t)(a+1u),&hi) &&
                (lo|((unsigned)hi<<8))==0x5164u;
        }
        if (us_type_builder || us_type_product || us_type_reader) { pose_helper=false; pose_lookup=false; pose_child=false; }
        if (us_type_product) { pose_draw=false; pose_target=true; }
        if (g->pose_far.phase==2 && cpu->pc!=restore && !pose_target &&
            !main_calc && !main_body && !pose_draw && !pose_service && !pose_bios && !pose_lookup && !pose_child && !pose_helper && !postwait_restore)
            return THERON_NATIVE_GAME_TIMED_SCENE_CALL;
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        bool extra_bsr=(!jp && (cpu->pc==0xa319u || cpu->pc==0xa178u) && pose_root) ||
            (slot_next && ((!jp && (cpu->pc==0x5039u || cpu->pc==0x5100u ||
                cpu->pc==0x4fcbu || cpu->pc==0x4fcfu ||
                cpu->pc==0x524cu || cpu->pc==0x5251u || cpu->pc==0x5237u)) || (jp ? (cpu->pc==0x51b4u || cpu->pc==0x51d1u || cpu->pc==0x51dcu) :
                     (cpu->pc==0x51b9u || cpu->pc==0x51d6u || cpu->pc==0x51e1u)) ||
                cpu->pc==0x5247u || cpu->pc==0x524cu || cpu->pc==0x5232u ||
                cpu->pc==0x50fbu || cpu->pc==0x5034u ||
                cpu->pc==0x4fc6u || cpu->pc==0x4fcau || cpu->pc==0x5185u || cpu->pc==0x518au));
        bool jp_bitbranch=jp && cpu->pc==0xa148u && pose_root;
        bool pose_tile_vdc=pose_root && (jp ? (cpu->pc>=0xa37bu && cpu->pc<=0xa3fau) :
                                            (cpu->pc>=0xa1f7u && cpu->pc<=0xa276u));
        uint64_t maximum=(pose_bios?8u:pose_helper || postwait_restore || (pose_draw && tail==27u)?209u:(extra_bsr || jp_bitbranch || pose_tile_vdc)?8u:7u)*ratio;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,maximum,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,maximum)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        bool stepped=main_calc ?
            theron_v1_native_main_calc_step(&t->host->bus,cpu,jp,&g->pose_far,&cycles) :
            main_body ?
            theron_v1_native_main_body_step(&t->host->bus,cpu,jp,&g->pose_far,&cycles) :
            pose_bios ?
            theron_v1_native_loaded_entry_step(&t->host->bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP :
            pose_child ? theron_v1_startup_5be4_pose_child_step(&t->host->bus,cpu,&cycles,jp) :
            pose_lookup ? theron_v1_startup_5be4_step(&t->host->bus,cpu,&cycles,jp) :
            postwait_restore ?
            theron_v1_native_game_command_reference_restore_step(&t->host->bus,cpu,jp,&cycles) :
            pose_helper ?
            theron_v1_native_game_command_helper_step(&t->host->bus,cpu,jp,&cycles) :
            (pose_draw || pose_service) ? theron_v1_native_pose_draw_step(&t->host->bus,cpu,jp,&g->pose_far,&cycles) :
            pose_target ? theron_v1_native_pose_target_step(&t->host->bus,cpu,jp,&g->pose_far,&cycles) :
            theron_v1_native_pose_far_step(&t->host->bus,cpu,jp,&g->pose_far,&cycles);
        if (!stepped || !cycles || cycles>(pose_bios?8u:pose_helper || postwait_restore || (pose_draw && tail==27u)?209u:(extra_bsr || jp_bitbranch || pose_tile_vdc)?8u:7u)) goto fault;
        if (slot_target && cpu->pc==(jp?0x5034u:0x5039u)) {
            if (cpu->sp!=0xe9u || !g->scene_chain_enabled ||
                !g->scene_reference_enabled || g->scene_reference.entry_pc!=(jp?0x5034u:0x5039u))
                goto fault;
            g->scene_phase=36u;
        }
        if (slot_target && cpu->pc==(jp?0x5179u:0x517eu)) {
            if (cpu->sp!=0xe9u) goto fault;
            g->scene_phase=54u;
        }
        /* The initializer's $C2D5 pose call returns to the same command
         * branch, but retains its own outer frame. Resume phase 82 only
         * after the far trampoline has restored bank $6E. */
        if (jp && !g->pose_far.phase && g->pose_far.caller==0xc2d5u &&
            g->scene_init_active && g->scene_init_subphase==15u &&
            g->scene_command_reference_active && cpu->pc==0xc2dau) {
            static const uint8_t frame[]={
                0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40
            };
            uint8_t v;
            if (cpu->sp!=0xf2u || t->host->bus.mpr[6]!=0x6eu) goto fault;
            for (unsigned i=0;i<sizeof frame;i++)
                if (!theron_v1_scene_cold_bus_read(&t->host->bus,
                        (uint16_t)(0x21f3u+i),&v) || v!=frame[i]) goto fault;
            g->scene_phase=82u;
        }
        if (!g->pose_far.phase && g->pose_far.caller==(jp?0x5d5cu:0x5d5eu)) {
            if (cpu->pc!=(jp?0x5d61u:0x5d63u) || cpu->sp!=0xf0u) goto fault;
            g->scene_phase=80u;
        }
        if (!g->pose_far.phase && g->pose_far.caller==(jp?0x47d3u:0x47d9u)) {
            if (cpu->pc!=(jp?0x47d8u:0x47deu) ||
                !theron_v1_native_scene_main_owns(&g->scene_main_source,&t->host->bus,cpu->pc))
                goto fault;
            g->scene_main_active=true;
        }
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_index_builder_active) {
        TheronV1SceneColdMappedBus *bus=&t->host->bus;
        const TheronV1NativeSceneTileHelperSource *h=&g->scene_tile_helper;
        bool jp=g->direction_source.jp;
        uint8_t sp=g->scene_index_builder_sp, lo,hi;
        const uint16_t frame[]={jp?0x51c9u:0x51ceu,jp?0x5330u:0x5335u,
            jp?0x5333u:0x5338u,0xc230u};
        const unsigned pos[]={1,5,7,9};
        if (!g->scene_subcalls_enabled || bus->mpr[1]!=0xf8u ||
            bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
            h->trampoline_pc!=(jp?0x453au:0x4540u)) goto fault;
        for (unsigned i=0;i<4;i++) {
            if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|
                    (uint8_t)(sp+pos[i])),&lo) ||
                !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|
                    (uint8_t)(sp+pos[i]+1u)),&hi) ||
                (uint16_t)(lo|((unsigned)hi<<8))!=frame[i]) goto fault;
        }
        bool owned=(uint16_t)(cpu->pc-h->builder_pc)<sizeof h->builder ||
            (uint16_t)(cpu->pc-h->type_pc)<sizeof h->type ||
            (uint16_t)(cpu->pc-h->map3_pc)<sizeof h->map3 ||
            (uint16_t)(cpu->pc-h->product_pc)<sizeof h->product ||
            (uint16_t)(cpu->pc-h->divide_pc)<sizeof h->divide;
        if (!owned) goto fault;
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,29u*ratio,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,29u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
            h,bus,cpu,&cycles);
        if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles || cycles>29u) goto fault;
        if (r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN) {
            if (cpu->pc!=(jp?0x51cau:0x51cfu) ||
                cpu->sp!=(uint8_t)(sp+2u)) goto fault;
            g->scene_index_builder_active=false;
        }
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_chain_enabled && g->scene_phase) {
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        bool tile_phase=g->scene_phase==34u || g->scene_phase==42u;
        bool actor_block=tile_phase && g->timed->host->bus.mpr[6]==0x6du &&
            cpu->pc==(g->scene_tile_helper.trampoline_pc==0x453au?0xda15u:0xda50u);
        bool trampoline_block=(tile_phase || g->scene_phase==37u || g->scene_phase==49u) &&
            (cpu->pc==g->scene_tile_helper.trampoline_pc+0x32u ||
             cpu->pc==g->scene_tile_helper.trampoline_pc+0x59u);
        unsigned max_cycles=g->scene_phase==226u ? 39u : actor_block ? 209u : trampoline_block ? 83u :
            (g->scene_phase==225u && (cpu->pc==0xac3au || cpu->pc==0xac59u ||
                cpu->pc==0xac80u)) ? 39u :
            (g->scene_phase==202u && (cpu->pc==0xaec0u || cpu->pc==0xaeddu ||
                cpu->pc==0xaf3du)) ? 39u :
            ((g->scene_phase==118u && cpu->pc==0xaec8u) ||
             (g->scene_phase==208u && cpu->pc==0xaf4bu)) ? 39u :
            g->scene_phase==12 ? 209u : g->scene_phase==8 ? 137u :
            g->scene_phase==89u ? 44u : g->scene_phase==11 ? 41u : (g->scene_phase==34 || g->scene_phase==37 || g->scene_phase==42 ||
                g->scene_phase==48 || g->scene_phase==49 || g->scene_phase==50) ? 53u :
            (g->scene_phase==21 || g->scene_phase==23) ? 65u : 8u;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,max_cycles*ratio,budget)) goto fault;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (theron_v1_adpcm_schedule_advance(&probe,max_cycles*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t p=cpu->p;
        unsigned cycles=0;
        TheronV1SceneColdMappedBus *bus=&t->host->bus;
        switch (g->scene_phase) {
        case 1: case 3: {
            TheronV1NativeSceneA000Result r=theron_v1_native_scene_a000_step(
                &g->scene_a000,bus,cpu,&cycles);
            if (r==THERON_NATIVE_SCENE_A000_INVALID) goto fault;
            if (r==THERON_NATIVE_SCENE_A000_CALL) g->scene_phase=2;
            if (r==THERON_NATIVE_SCENE_A000_TILE_CALL) g->scene_phase=4;
            break;
        }
        case 2: {
            TheronV1NativeSceneCameraResult r=theron_v1_native_scene_camera_step(
                &g->scene_camera,bus,cpu,&cycles);
            if (r==THERON_NATIVE_SCENE_CAMERA_INVALID) goto fault;
            if (r==THERON_NATIVE_SCENE_CAMERA_RETURN) g->scene_phase=g->scene_tail_enabled ? 7 : 3;
            break;
        }
        case 4: case 6: {
            TheronV1NativeSceneTileGateResult r=theron_v1_native_scene_tile_gate_step(
                &g->scene_gate,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_GATE_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_GATE_LOOKUP) g->scene_phase=5;
            if (r==THERON_NATIVE_TILE_GATE_RETURN) {
                if (cpu->pc!=0xa013u) goto fault;
                g->scene_phase=g->scene_tail_enabled ? 7 : 0;
                g->scene_prelude_call=!g->scene_tail_enabled;
            }
            break;
        }
        case 8: {
            TheronV1NativeScenePreludeResult r=theron_v1_native_scene_prelude_tail_step(
                &g->scene_prelude_source,bus,cpu,&cycles);
            if (r==THERON_NATIVE_SCENE_PRELUDE_INVALID) goto fault;
            if (r==THERON_NATIVE_SCENE_PRELUDE_CALL) g->scene_phase=1;
            if (r==THERON_NATIVE_SCENE_PRELUDE_BOUNDARY) {
                if (g->scene_setup_enabled) {
                    g->scene_phase=9; return THERON_NATIVE_GAME_TIMED_STEP;
                }
                g->scene_phase=0; g->scene_prelude_call=true;
                return THERON_NATIVE_GAME_TIMED_SCENE_CALL;
            }
            break;
        }
        case 9: {
            TheronV1NativeSceneSetupResult r=theron_v1_native_scene_setup_step(
                &g->scene_flag_map,bus,cpu,&cycles);
            if (r==THERON_NATIVE_SCENE_SETUP_INVALID) goto fault;
            if (r==THERON_NATIVE_SCENE_SETUP_FLAG_CALL) g->scene_phase=10;
            if (r==THERON_NATIVE_SCENE_SETUP_BOUNDARY) {
                if (g->scene_far_enabled) {
                    g->scene_phase=11; return THERON_NATIVE_GAME_TIMED_STEP;
                }
                g->scene_phase=0; g->scene_prelude_call=true;
                return THERON_NATIVE_GAME_TIMED_SCENE_CALL;
            }
            break;
        }
        case 10: {
            TheronV1NativeSceneFlagMapResult r=theron_v1_native_scene_flag_map_step(
                &g->scene_flag_map,bus,cpu,&cycles);
            if (r==THERON_NATIVE_FLAG_MAP_INVALID) goto fault;
            if (r==THERON_NATIVE_FLAG_MAP_RETURN) g->scene_phase=9;
            break;
        }
        case 7: {
            TheronV1NativeA000ReturnResult r=theron_v1_native_scene_a000_return_step(
                &g->scene_return,bus,cpu,&cycles);
            if (r==THERON_NATIVE_A000_RETURN_INVALID) goto fault;
            if (r==THERON_NATIVE_A000_RETURN_TILE) g->scene_phase=4;
            if (r==THERON_NATIVE_A000_RETURN_DONE) g->scene_phase=8;
            break;
        }
        case 11: {
            TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(
                &g->scene_far,bus,cpu,&cycles);
            if (r==THERON_NATIVE_FAR_INVALID) goto fault;
            if (r==THERON_NATIVE_FAR_DESCRIPTOR || r==THERON_NATIVE_FAR_DRAW) {
                g->scene_far_return_sp=(uint8_t)(cpu->sp+2u);
                g->scene_phase=r==THERON_NATIVE_FAR_DESCRIPTOR ? 12 : 14;
                if (r==THERON_NATIVE_FAR_DRAW && !g->scene_bitmap_chain_enabled) g->scene_prelude_call=true;
            }
            if (r==THERON_NATIVE_FAR_RETURN && cpu->pc==0xb80cu &&
                cpu->sp==0xf2u && jbscan2_return_frame(bus)) {
                g->scene_phase=132u;
                break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && cpu->pc==0xb7bbu &&
                cpu->sp==0xf2u && jbscan775_second_return_frame(bus)) {
                g->scene_phase=132u;
                break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && cpu->pc==0xb7b3u &&
                cpu->sp==0xf2u && jbscan_return_frame(bus)) {
                g->scene_phase=132u;
                break;
            }
            if (r==THERON_NATIVE_FAR_STEP && cpu->pc==0xb7b0u &&
                cpu->sp==0xf2u && jbscan_return_frame(bus)) {
                g->scene_phase=132u;
            }
            if (r==THERON_NATIVE_FAR_STEP && cpu->pc==0xc197u &&
                cpu->sp==0xf5u && jblookup_alt_frame(bus)) {
                g->scene_phase=138u;
            }
            if (r==THERON_NATIVE_FAR_STEP && cpu->pc==0xa620u &&
                cpu->sp==0xf5u && (jblookup_frame(bus) || jblookup_alt_frame(bus))) {
                g->scene_phase=134u;
            }
            if (r==THERON_NATIVE_FAR_STEP && cpu->pc==0xb030u &&
                cpu->sp==0xf5u && jbscan_frame(bus)) {
                g->scene_phase=131u;
            }
            if (r==THERON_NATIVE_FAR_RETURN && cpu->pc==0xb08fu &&
                cpu->sp==0xf5u && jbpred_frame(bus)) {
                g->scene_phase=135u;
                break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && cpu->pc==0xac8au &&
                cpu->sp==0xf5u && !g->direction_source.jp && ubac32_frame(bus)) {
                g->scene_phase=225u; break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && (cpu->pc==0xb8b6u || cpu->pc==0xb8bdu || cpu->pc==0xb8a9u) &&
                cpu->sp==0xf7u && !g->direction_source.jp && ub8aa_frame(bus,true)) {
                g->scene_phase=234u; break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && cpu->pc==0xb8e7u &&
                cpu->sp==0xf2u && !g->direction_source.jp) {
                g->scene_phase=235u; break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && (cpu->pc==0xb836u || cpu->pc==0xb88fu) &&
                cpu->sp==0xf2u && !g->direction_source.jp && ub82_frame(bus)) {
                g->scene_phase=232u; break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && cpu->pc==0xb804u &&
                cpu->sp==0xf7u && !g->direction_source.jp && ub7f8_frame(bus,true)) {
                g->scene_phase=231u; break;
            }
            if (r==THERON_NATIVE_FAR_RETURN &&
                (cpu->pc==0xb730u || cpu->pc==0xb751u || cpu->pc==0xb758u) &&
                cpu->sp==0xf7u && !g->direction_source.jp && ub71_frame(bus,true)) {
                g->scene_phase=230u; break;
            }
            if (r==THERON_NATIVE_FAR_RETURN &&
                (cpu->pc==0xb66du || cpu->pc==0xb686u) && cpu->sp==0xf7u &&
                !g->direction_source.jp && ub651_frame(bus,true)) {
                g->scene_phase=229u; break;
            }
            if (r==THERON_NATIVE_FAR_RETURN &&
                (cpu->pc==0xb5a0u || cpu->pc==0xb5b9u) &&
                cpu->sp==0xf7u && !g->direction_source.jp && ub584_frame(bus,cpu->sp,true)) {
                g->scene_phase=224u; break;
            }
            if (r==THERON_NATIVE_FAR_RETURN &&
                (cpu->pc==0xb4c1u || cpu->pc==0xb4e2u || cpu->pc==0xb4e9u) &&
                cpu->sp==0xf7u && !g->direction_source.jp &&
                theron_v1_native_scene_us_b0a8_frame(bus,cpu->sp,true)) {
                g->scene_phase=222u;
                break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && (cpu->pc==0xb33eu || cpu->pc==0xb366u ||
                 cpu->pc==0xb407u || cpu->pc==0xb42fu) &&
                cpu->sp==0xf7u && !g->direction_source.jp &&
                theron_v1_native_scene_us_b0a8_frame(bus,cpu->sp,true)) {
                g->scene_phase=148u;
                break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && jb501_resume(bus,cpu)) {
                g->scene_phase=183u;
                break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && cpu->pc==0xb43eu &&
                cpu->sp==0xf7u && jb431_root(bus)) {
                g->scene_phase=180u;
                break;
            }
            if (r==THERON_NATIVE_FAR_RETURN && jb368_resume(bus,cpu)) {
                g->scene_phase=161u;
                break;
            }
            if (r==THERON_NATIVE_FAR_RETURN) {
                /* $B29F's inline clip returns through $59A3 to the
                 * source-selected $B2BB continuation with $B027 live. */
                if (cpu->pc==0xb6adu && cpu->sp==0xf7u && jb69_frame(bus)) {
                    g->scene_phase=126u;
                } else if (cpu->pc==0xaec6u && cpu->sp==0xf3u &&
                    bus->mpr[5]==0x70u && jb29_render_clip_frame(bus)) {
                    g->scene_phase=118u;
                } else if (cpu->pc==0xb2bbu && cpu->sp==0xf7u &&
                    jb29_post_root(bus)) {
                    g->scene_phase=86u;
                } else if (g->scene_init_subphase==10u) {
                    if ((cpu->pc!=0xc174u && cpu->pc!=0xc17fu) ||
                        cpu->sp!=g->scene_init_nested_sp || bus->mpr[6]!=0x69u ||
                        !g->scene_init.inner || g->scene_init.target!=0xc14au) goto fault;
                    /* The inline $02 frame is still present under this
                     * dispatcher. Restore its saved pre-copy SP. */
                    g->scene_init_nested_sp=(uint8_t)(g->scene_init_nested_sp+2u);
                    g->scene_init_subphase=0;
                    g->scene_init_active=true;
                    g->scene_phase=0;
                } else if (g->scene_subentry_enabled &&
                    (theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc) ||
                     theron_v1_native_scene_subentry_is_cleanup(&g->scene_subentry,cpu->pc)))
                    g->scene_phase=30;
                else if (g->scene_far_sequence_enabled &&
                    theron_v1_native_scene_far_call_is_caller(&g->scene_far,cpu->pc))
                    g->scene_phase=11;
                else { g->scene_phase=0; g->scene_prelude_call=true; }
            }
            break;
        }
        case 12: {
            if (cpu->pc==0xc39eu &&
                ((cpu->sp==0xeeu && jb29_code(bus,0x21f1,(const uint8_t[]){0x83,0xb7},2) &&
                  jb29_code(bus,0x21f5,(const uint8_t[]){7},1)) ||
                 jb29_code(bus,0x2001,(const uint8_t[]){0xb6,0xb7},2)) &&
                !jbscan775_second_far_entry(bus,cpu)) goto fault;
            TheronV1NativeClipEntryResult r=theron_v1_native_scene_clip_entry_step(
                &g->scene_clip,bus,cpu,&cycles);
            if (r==THERON_NATIVE_CLIP_ENTRY_INVALID) goto fault;
            if (r==THERON_NATIVE_CLIP_ENTRY_MAPPER) {
                g->scene_phase=13;
                if (!g->scene_clip_chain_enabled) g->scene_prelude_call=true;
            }
            break;
        }
        case 13: {
            TheronV1NativeClipMapperResult r=theron_v1_native_scene_clip_mapper_step(
                &g->scene_clip_mapper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_CLIP_MAPPER_INVALID) goto fault;
            if (r==THERON_NATIVE_CLIP_MAPPER_DONE) {
                if (((cpu->sp==0xecu && jb29_code(bus,0x21f1,(const uint8_t[]){0x83,0xb7},2) &&
                  jb29_code(bus,0x21f5,(const uint8_t[]){7},1)) ||
                     jb29_code(bus,0x2001,(const uint8_t[]){0xb6,0xb7},2)) &&
                    !jbscan775_second_far_mapped(bus,cpu)) goto fault;
                g->scene_phase=15;
            }
            break;
        }
        case 15: {
            TheronV1NativeClipDescriptorResult r=theron_v1_native_scene_clip_descriptor_step(
                &g->scene_clip_descriptor,bus,cpu,&cycles);
            if (r==THERON_NATIVE_CLIP_DESCRIPTOR_INVALID) goto fault;
            if (r==THERON_NATIVE_CLIP_DESCRIPTOR_RETURN) {
                if (cpu->pc!=0xc3a8u) goto fault;
                g->scene_phase=16;
            }
            break;
        }
        case 16: {
            TheronV1NativeClipBoundsResult r=theron_v1_native_scene_clip_bounds_step(
                &g->scene_clip_bounds,bus,cpu,&cycles);
            if (r==THERON_NATIVE_CLIP_BOUNDS_INVALID) goto fault;
            if (r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE) g->scene_phase=17;
            if (r==THERON_NATIVE_CLIP_BOUNDS_RETURN) {
                if (cpu->pc!=0xc1e5u || cpu->sp!=g->scene_far_return_sp) goto fault;
                g->scene_phase=11;
            }
            break;
        }
        case 17: {
            TheronV1NativeDrawPrefixResult r=theron_v1_native_scene_draw_prefix_step(
                &g->scene_draw_prefix,bus,cpu,&cycles);
            if (r==THERON_NATIVE_DRAW_PREFIX_INVALID) goto fault;
            if (r==THERON_NATIVE_DRAW_PREFIX_CLIP_CALL) g->scene_phase=18;
            if (r==THERON_NATIVE_DRAW_PREFIX_RETURN) {
                if (cpu->pc!=0xc1e5u || cpu->sp!=g->scene_far_return_sp) goto fault;
                g->scene_phase=11;
            }
            break;
        }
        case 18: {
            TheronV1NativeSceneClipFinishResult r=theron_v1_native_scene_clip_finish_step(
                &g->scene_clip_finish,bus,cpu,&cycles);
            if (r==THERON_NATIVE_CLIP_FINISH_INVALID) goto fault;
            if (cpu->pc==0xc19au && cpu->sp==0xf5u &&
                jb29_code(bus,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0},4) &&
                jb29_code(bus,0x2001,(const uint8_t[]){0xfc,0xb7,0x97,0xc1},4)) {
                g->scene_phase=143u; break;
            }
            if (r==THERON_NATIVE_CLIP_FINISH_REJECT || r==THERON_NATIVE_CLIP_FINISH_DRAW) {
                if (cpu->pc!=0xc1e5u || cpu->sp!=g->scene_far_return_sp) goto fault;
                g->scene_phase=11;
            }
            break;
        }
        case 14: {
            TheronV1NativeBitmapSetupResult r=theron_v1_native_scene_bitmap_setup_step(
                &g->scene_bitmap_setup,bus,cpu,&cycles);
            if (r==THERON_NATIVE_BITMAP_SETUP_INVALID) goto fault;
            if (cpu->pc==0xcb6du && cpu->sp==0xf2u &&
                jb29_code(bus,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0},7) &&
                jb29_code(bus,0xcb6a,(const uint8_t[]){0x20,0xab,0xc4},3)) {
                g->scene_phase=143u; break;
            }
            if (r==THERON_NATIVE_BITMAP_SETUP_TILE) g->scene_phase=19;
            break;
        }
        case 19: {
            TheronV1NativeTileEntryResult r=theron_v1_native_scene_tile_entry_step(
                &g->scene_tile_entry,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_ENTRY_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_ENTRY_EMPTY || r==THERON_NATIVE_TILE_ENTRY_PLANES) {
                if (cpu->pc!=(r==THERON_NATIVE_TILE_ENTRY_EMPTY ? 0xc612u : 0xc64du)) goto fault;
                if (r==THERON_NATIVE_TILE_ENTRY_PLANES && g->scene_tile_planes_enabled)
                    g->scene_phase=21;
                else if (r==THERON_NATIVE_TILE_ENTRY_EMPTY && g->scene_tile_render_enabled)
                    g->scene_phase=25;
                else { g->scene_phase=20; g->scene_prelude_call=true; }
            }
            break;
        }
        case 21: {
            TheronV1NativeTilePlanesResult r=theron_v1_native_scene_tile_planes_step(
                &g->scene_tile_planes,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_PLANES_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_PLANES_READY) {
                if (cpu->pc!=0xc6b2u) goto fault;
                if (g->scene_tile_render_enabled) g->scene_phase=23;
                else { g->scene_phase=22; g->scene_prelude_call=true; }
            }
            break;
        }
        case 23: {
            TheronV1NativeTileAddressResult r=theron_v1_native_scene_tile_address_step(
                &g->scene_tile_address,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_ADDRESS_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_ADDRESS_TRANSFER) {
                if (cpu->pc!=0xc70du) goto fault;
                g->scene_phase=24;
            }
            break;
        }
        case 24: {
            TheronV1NativeVdcKernelResult r=theron_v1_native_scene_vdc_kernel_step(
                &g->scene_vdc_kernel,bus,cpu,&cycles);
            if (r==THERON_NATIVE_VDC_KERNEL_INVALID) goto fault;
            if (r==THERON_NATIVE_VDC_KERNEL_DONE) {
                if (cpu->pc!=0xc71au) goto fault;
                g->scene_phase=25;
            }
            break;
        }
        case 25: {
            TheronV1NativeTileCursorResult r=theron_v1_native_scene_tile_cursor_step(
                &g->scene_tile_cursor,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_CURSOR_INVALID) goto fault;
            if (cpu->pc==0xcb9cu && jr237_frame(bus,cpu)) {
                g->scene_phase=237u; break;
            }
            if (r==THERON_NATIVE_TILE_CURSOR_RETURN) {
                if (cpu->pc!=0xc525u || cpu->sp!=(uint8_t)(g->scene_far_return_sp-4u)) goto fault;
                g->scene_phase=26; g->scene_prelude_call=!g->scene_row_call_enabled;
            }
            break;
        }
        case 26: {
            TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(
                &g->scene_row_call,bus,cpu,&cycles);
            if (r==THERON_NATIVE_ROW_CALL_INVALID) goto fault;
            if (r==THERON_NATIVE_ROW_CALL_TILE) {
                if (cpu->pc!=0xc522u) goto fault;
                g->scene_phase=19;
            }
            if (r==THERON_NATIVE_ROW_CALL_RETURN) {
                if (cpu->pc!=0xc52eu) goto fault;
                if (g->scene_row_resume_enabled) g->scene_phase=28;
                else { g->scene_phase=27; g->scene_prelude_call=true; }
            }
            break;
        }
        case 28: {
            TheronV1NativeRowResumeResult r=theron_v1_native_scene_row_resume_step(
                &g->scene_row_resume,bus,cpu,&cycles);
            if (r==THERON_NATIVE_ROW_RESUME_INVALID) goto fault;
            if (r==THERON_NATIVE_ROW_RESUME_SKIP) {
                if (cpu->pc!=0xc597u) goto fault;
                g->scene_phase=29;
            }
            if (r==THERON_NATIVE_ROW_RESUME_ROW) {
                if (cpu->pc!=0xc518u) goto fault;
                g->scene_phase=14;
            }
            if (r==THERON_NATIVE_ROW_RESUME_RETURN) {
                if (cpu->pc!=0xc1f4u || cpu->sp!=g->scene_far_return_sp) goto fault;
                g->scene_phase=11;
            }
            break;
        }
        case 29: {
            TheronV1NativeBitmapSetupResult r=theron_v1_native_scene_bitmap_setup_step(
                &g->scene_bitmap_setup,bus,cpu,&cycles);
            if (r==THERON_NATIVE_BITMAP_SETUP_INVALID || r==THERON_NATIVE_BITMAP_SETUP_TILE) goto fault;
            if (cpu->pc==0xc540u) g->scene_phase=28;
            break;
        }
        case 30: {
            TheronV1NativeSceneSubentryResult r=theron_v1_native_scene_subentry_step(
                &g->scene_subentry,&g->scene_far,bus,cpu,&cycles);
            if (r==THERON_NATIVE_SUBENTRY_INVALID) goto fault;
            if (r==THERON_NATIVE_SUBENTRY_RETURN) {
                if (cpu->pc!=(g->scene_subentry.wrapper_pc==0xafe8u ? 0x422au : 0x422du))
                    goto fault;
                /* The next JSR enters the short IRQ-masked counter update. */
            }
            if (r==THERON_NATIVE_SUBENTRY_IRQ_RETURN) {
                if (cpu->pc!=(g->scene_subentry.wrapper_pc==0xafe8u ? 0x422du : 0x4230u))
                    goto fault;
                /* Continue the caller's merge with the same clocked owner. */
            }
            if (r==THERON_NATIVE_SUBENTRY_DISPLAY_RETURN) {
                if (cpu->pc!=0x4077u) goto fault;
                g->scene_phase=0;
                if (g->scene_main_enabled &&
                    theron_v1_native_scene_main_owns(&g->scene_main_source,bus,cpu->pc))
                    g->scene_main_active=true;
                else g->scene_prelude_call=true;
            }
            if (r==THERON_NATIVE_SUBENTRY_CALL) {
                if (!theron_v1_native_scene_subentry_is_target(&g->scene_subentry,cpu->pc))
                    goto fault;
                g->scene_phase=31; g->scene_prelude_call=!g->scene_subwrap_enabled;
            }
            break;
        }
        case 31: {
            TheronV1NativeSceneSubbodyResult r=theron_v1_native_scene_subbody_step(
                &g->scene_subbody,bus,cpu,&cycles);
            if (r==THERON_NATIVE_SUBBODY_INVALID) goto fault;
            if (r==THERON_NATIVE_SUBBODY_RETURN) {
                if (cpu->pc!=g->scene_subwrap.pc+12u) goto fault;
                g->scene_phase=32;
            }
            break;
        }
        case 32: {
            TheronV1NativeSceneSubwrapResult r=theron_v1_native_scene_subwrap_step(
                &g->scene_subwrap,bus,cpu,&cycles);
            if (r==THERON_NATIVE_SUBWRAP_INVALID) goto fault;
            if (r==THERON_NATIVE_SUBWRAP_RESUME) g->scene_phase=11;
            else if (r==THERON_NATIVE_SUBWRAP_CAMERA && g->scene_subcalls_enabled)
                g->scene_phase=33;
            else if (r==THERON_NATIVE_SUBWRAP_TILE && g->scene_subcalls_enabled)
                g->scene_phase=34;
            else if (r==THERON_NATIVE_SUBWRAP_CAMERA || r==THERON_NATIVE_SUBWRAP_TILE ||
                r==THERON_NATIVE_SUBWRAP_DYNAMIC) {
                g->scene_phase=35; g->scene_prelude_call=true;
            }
            break;
        }
        case 33: {
            uint16_t ret=(uint16_t)(g->scene_subwrap.pc+0x36u);
            TheronV1NativeSceneCameraResult r=theron_v1_native_scene_camera_step_at(
                &g->scene_camera,bus,cpu,&cycles,ret);
            if (r==THERON_NATIVE_SCENE_CAMERA_INVALID) goto fault;
            if (r==THERON_NATIVE_SCENE_CAMERA_RETURN) {
                if (cpu->pc!=ret) goto fault;
                g->scene_phase=32;
            }
            break;
        }
        case 34: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID) goto fault;
            if (cpu->pc==0xb025u && theron_v1_native_scene_jp_b025_owns(bus,cpu)) {
                g->scene_phase=83;
                break;
            }
            if (g->scene_reference_enabled && r==THERON_NATIVE_TILE_HELPER_ROUTE &&
                cpu->pc==(g->direction_source.jp?0x5705u:0x5707u)) {
                if (g->direction_source.jp) {
                    uint8_t lo,hi;
                    if (bus->mpr[6]!=0x69u ||
                        !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
                        !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
                        lo!=0x77u || hi!=0x45u) goto fault;
                } else if (!theron_v1_native_scene_us_actor_project_frame(bus,cpu->sp)) goto fault;
                g->scene_phase=50;
                break;
            }
            /* The actor calls the builder directly at $55DA. Keep the
             * actor's saved registers and enclosing trampoline frame. */
            if (theron_v1_native_scene_actor_builder_route(g->direction_source.jp,
                    g->scene_reference_enabled,r,cpu->pc)) {
                if (bus->mpr[6]!=0x69u ||
                    !(g->direction_source.jp ?
                      theron_v1_native_scene_actor_builder_frame(bus,cpu->sp,true) :
                      theron_v1_native_scene_us_actor_builder_frame(bus,cpu->sp,true)))
                    goto fault;
                g->scene_phase=42;
                break;
            }
            if (r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL && g->scene_reference_enabled &&
                cpu->pc==g->scene_reference.entry_pc+7u) g->scene_phase=36;
            else if (r==THERON_NATIVE_TILE_HELPER_CALL) {
                if (cpu->pc!=g->scene_tile_helper.next_pc) goto fault;
                if (g->scene_reference_enabled) g->scene_phase=36;
                else { g->scene_phase=35; g->scene_prelude_call=true; }
            } else if (r==THERON_NATIVE_TILE_HELPER_GATE && g->scene_reference_enabled) {
                if (cpu->pc!=g->scene_gate.gate_pc) goto fault;
                g->scene_phase=40;
            } else if (r==THERON_NATIVE_TILE_HELPER_DISPATCH && g->scene_reference_enabled) {
                if (cpu->pc!=g->scene_tile_helper.family_pc) goto fault;
            } else if ((r==THERON_NATIVE_TILE_HELPER_OPEN || r==THERON_NATIVE_TILE_HELPER_ROUTE ||
                r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL) && g->scene_reference_enabled) {
                if (g->scene_scan_enabled && r!=THERON_NATIVE_TILE_HELPER_FAMILY_CALL &&
                    cpu->pc!=g->scene_tile_helper.entry_pc+0x1deu) g->scene_phase=42;
                else { g->scene_phase=35; g->scene_prelude_call=true; }
            } else if ((r==THERON_NATIVE_TILE_HELPER_GATE || r==THERON_NATIVE_TILE_HELPER_FAMILY ||
                r==THERON_NATIVE_TILE_HELPER_OPEN || r==THERON_NATIVE_TILE_HELPER_DISPATCH ||
                r==THERON_NATIVE_TILE_HELPER_ROUTE || r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL) &&
                !g->scene_reference_enabled) goto fault;
            break;
        }
        case 42: {
            bool command_builder=g->scene_command_reference_active;
            if (command_builder &&
                (bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                 ((cpu->pc==g->scene_tile_helper.builder_pc ||
                   cpu->pc==g->scene_tile_helper.builder_pc+54u) &&
                  !command_reference_stack(bus,cpu->sp,0xc25au,false)))) goto fault;
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (cpu->pc==0xb025u && theron_v1_native_scene_jp_b025_owns(bus,cpu)) {
                g->scene_phase=83;
                break;
            }
            /* The actor may already be running under the scan owner.
             * Its direct builder call retains that same owner on return. */
            if (g->scene_reference_enabled &&
                r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL &&
                cpu->pc==(g->direction_source.jp?0x5142u:0x5147u)) {
                if (bus->mpr[6]!=0x69u ||
                    !(g->direction_source.jp ?
                      theron_v1_native_scene_actor_builder_frame(bus,cpu->sp,true) :
                      theron_v1_native_scene_us_actor_builder_frame(bus,cpu->sp,true)))
                    goto fault;
                break;
            }
            if (r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN &&
                    cpu->pc==(g->direction_source.jp?0x55ddu:0x55dfu)) {
                if (bus->mpr[6]!=0x69u ||
                    !(g->direction_source.jp ?
                      theron_v1_native_scene_actor_builder_frame(bus,cpu->sp,false) :
                      theron_v1_native_scene_us_actor_builder_frame(bus,cpu->sp,false)))
                    goto fault;
                g->scene_phase=42;
                break;
            }
            if (command_builder && r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN) {
                if (cpu->pc!=0xc25bu) goto fault;
                if (g->scene_init_active && g->scene_init_subphase==15u &&
                    (g->scene_init_source.wrapper_pc==0x45ddu ||
                     g->scene_init_source.wrapper_pc==0x45e3u) &&
                    g->scene_init.target==0xc141u && !g->scene_init.inner) {
                    g->scene_phase=0;
                    g->scene_command_reference_active=false;
                    g->scene_init_subphase=0;
                } else g->scene_phase=68;
                break;
            }
            if (r==THERON_NATIVE_TILE_HELPER_INVALID || r==THERON_NATIVE_TILE_HELPER_CALL ||
                r==THERON_NATIVE_TILE_HELPER_GATE) goto fault;
            /* The actor's $5626 jumps to the projection tail. It
             * retains the enclosing trampoline return on the stack. */
            if (g->scene_reference_enabled && r==THERON_NATIVE_TILE_HELPER_ROUTE &&
                cpu->pc==(g->direction_source.jp?0x5705u:0x5707u)) {
                if (g->direction_source.jp) {
                    uint8_t lo,hi;
                    if (bus->mpr[6]!=0x69u ||
                        !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
                        !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
                        lo!=0x77u || hi!=0x45u) goto fault;
                } else if (!theron_v1_native_scene_us_actor_project_frame(bus,cpu->sp)) goto fault;
                g->scene_phase=50;
                break;
            }
            if (r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL &&
                cpu->pc==g->scene_reference.entry_pc+7u) g->scene_phase=36;
            if (r==THERON_NATIVE_TILE_HELPER_TYPE_CALL) g->scene_phase=43;
            if (r==THERON_NATIVE_TILE_HELPER_FACING_CALL) g->scene_phase=52;
            if (r==THERON_NATIVE_TILE_HELPER_DIRECTION_CALL) g->scene_phase=53;
            if (r==THERON_NATIVE_TILE_HELPER_POINTER_CALL) g->scene_phase=54;
            if (r==THERON_NATIVE_TILE_HELPER_READER_CALL) g->scene_phase=56;
            if (r==THERON_NATIVE_TILE_HELPER_BIT_CALL) g->scene_phase=58;
            if (r==THERON_NATIVE_TILE_HELPER_SPLIT_CALL) g->scene_phase=59;
            if (r==THERON_NATIVE_TILE_HELPER_POSITION_CALL) g->scene_phase=60;
            if (r==THERON_NATIVE_TILE_HELPER_SPRITE_CALL) g->scene_phase=61;
            if (r==THERON_NATIVE_TILE_HELPER_OPEN_CALL) g->scene_phase=45;
            if (r==THERON_NATIVE_TILE_HELPER_SCAN_RETURN &&
                cpu->pc>=g->scene_tile_helper.trampoline_pc &&
                cpu->pc<g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline)
                g->scene_phase=49;
            else if ((r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL &&
                cpu->pc!=g->scene_reference.entry_pc+7u) || r==THERON_NATIVE_TILE_HELPER_SCAN_RETURN ||
                (r==THERON_NATIVE_TILE_HELPER_ROUTE && cpu->pc==g->scene_tile_helper.entry_pc+0x1deu)) {
                g->scene_phase=35; g->scene_prelude_call=true;
            }
            break;
        }
        case 43: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_HELPER_TYPE_RETURN)
                g->scene_phase=cpu->pc==(g->scene_reference.entry_pc==0x5034u?0xcbdau:0xcbedu)?0:42;
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 44: {
            TheronV1NativeSceneTileLookupResult r=theron_v1_native_scene_tile_lookup_step(
                &g->scene_lookup,bus,cpu,&cycles);
            if (r!=THERON_NATIVE_TILE_LOOKUP_STEP) goto fault;
            if (cpu->pc==g->scene_nested_return_pc) g->scene_phase=45;
            break;
        }
        case 45: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_HELPER_OPEN_MAPPER) {
                uint8_t lo,hi;
                if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi))
                    goto fault;
                g->scene_nested_return_pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
                g->scene_phase=44;
            } else if (r==THERON_NATIVE_TILE_HELPER_OPEN_RETURN) g->scene_phase=42;
            else if (r==THERON_NATIVE_TILE_HELPER_OPEN_NESTED) g->scene_phase=47; else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 46: {
            TheronV1NativeSceneClipFinishResult r=theron_v1_native_scene_clip_finish_step(
                &g->scene_clip_finish,bus,cpu,&cycles);
            if (r!=THERON_NATIVE_CLIP_FINISH_STEP) goto fault;
            if (cpu->pc==g->scene_nested_return_pc) g->scene_phase=47;
            break;
        }
        case 47: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_OPEN_MULTIPLY) {
                uint8_t lo,hi;
                if (!g->scene_clip_chain_enabled ||
                    !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi))
                    goto fault;
                g->scene_nested_return_pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
                g->scene_phase=46;
            } else if (r==THERON_NATIVE_TILE_HELPER_OPEN_TAIL) g->scene_phase=48; else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 48: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_KERNEL_CALL) g->scene_phase=50;
            else if (r==THERON_NATIVE_TILE_HELPER_KERNEL_RETURN) {
                if (cpu->pc>=g->scene_tile_helper.trampoline_pc &&
                    cpu->pc<g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline)
                    g->scene_phase=49;
                else if (cpu->pc>=g->scene_tile_helper.open_scan_pc &&
                    cpu->pc<g->scene_tile_helper.open_scan_pc+sizeof g->scene_tile_helper.open_scan)
                    g->scene_phase=45;
                else { g->scene_phase=35; g->scene_prelude_call=true; }
            } else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            else if (cpu->pc==g->scene_tile_helper.trampoline_pc) g->scene_phase=49;
            break;
        }
        case 49: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            if (cpu->pc==0xb025u && theron_v1_native_scene_jp_b025_owns(bus,cpu)) {
                g->scene_phase=83;
                break;
            }
            if (cpu->pc<g->scene_tile_helper.trampoline_pc ||
                cpu->pc>=g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline) {
                if (cpu->pc>=g->scene_tile_helper.open_scan_pc &&
                    cpu->pc<g->scene_tile_helper.open_scan_pc+sizeof g->scene_tile_helper.open_scan)
                    g->scene_phase=45;
                else if (cpu->pc>=g->scene_tile_helper.kernel_pc &&
                    cpu->pc<g->scene_tile_helper.kernel_pc+sizeof g->scene_tile_helper.kernel)
                    g->scene_phase=48;
                else if (cpu->pc>=g->scene_tile_helper.entry_pc &&
                    cpu->pc<g->scene_tile_helper.entry_pc+sizeof g->scene_tile_helper.entry)
                    g->scene_phase=42;
                else { g->scene_phase=35; g->scene_prelude_call=true; }
            }
            break;
        }
        case 148: {
            TheronUsB0Result r=theron_v1_native_scene_us_b0a8_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_STEP && cpu->pc==0xb4b4u) g->scene_phase=222u;
            else if(r==UB0_CLIP) g->scene_phase=11u;
            else if(r==UB0_DRAW) g->scene_phase=201u;
            else if(r==UB0_EXIT && g->scene_subentry_enabled &&
                (theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc) ||
                 theron_v1_native_scene_subentry_is_cleanup(&g->scene_subentry,cpu->pc)))
                g->scene_phase=30u;
            else if(r==UB0_CALL || r==UB0_EXIT) {
                g->scene_phase=0; g->scene_prelude_call=true;
            }
            break;
        }
        case 234: {
            uint16_t at=cpu->pc;
            TheronUsB0Result r=ub8aa_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_CLIP) g->scene_phase=11u;
            else if(r==UB0_CALL && cpu->pc==0xb00bu) g->scene_phase=226u;
            else if(r==UB0_CALL && cpu->pc==0xb0b0u) g->scene_phase=227u;
            else if(r==UB0_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            else if(at==0xb0adu && cpu->pc==0x59a5u) g->scene_phase=148u;
            break;
        }
        case 235:
            if(!ub8aa_callback_step(bus,cpu,&cycles)) goto fault;
            if(cpu->pc==0xc1dfu) g->scene_phase=11u;
            else if(cpu->pc==0xb0f0u) g->scene_phase=227u;
            break;
        case 233: {
            uint16_t at=cpu->pc;
            TheronUsB0Result r=ub851_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_CLIP) g->scene_phase=11u;
            else if(r==UB0_CALL && cpu->pc==0xb00bu) g->scene_phase=226u;
            else if(r==UB0_CALL && cpu->pc==0xb0b0u) g->scene_phase=227u;
            else if(r==UB0_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            else if(at==0xb0adu && cpu->pc==0x59a5u) g->scene_phase=148u;
            break;
        }
        case 232:
            if(!ub82_step(bus,cpu,&cycles)) goto fault;
            if(cpu->pc==0xc1dfu) g->scene_phase=11u;
            else if(cpu->pc==0xb0f0u) g->scene_phase=227u;
            break;
        case 231: {
            uint16_t at=cpu->pc;
            TheronUsB0Result r=ub7f8_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_CLIP) g->scene_phase=11u;
            else if(r==UB0_CALL && cpu->pc==0xb00bu) g->scene_phase=226u;
            else if(r==UB0_CALL && cpu->pc==0xb0b0u) g->scene_phase=227u;
            else if(r==UB0_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            else if(at==0xb0adu && cpu->pc==0x59a5u) g->scene_phase=148u;
            break;
        }
        case 230: {
            uint16_t at=cpu->pc;
            TheronUsB0Result r=ub71_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_CLIP) g->scene_phase=11u;
            else if(r==UB0_DRAW) g->scene_phase=201u;
            else if(r==UB0_CALL && cpu->pc==0xac32u) g->scene_phase=225u;
            else if(r==UB0_CALL && cpu->pc==0xb00bu) g->scene_phase=226u;
            else if(r==UB0_CALL && cpu->pc==0xb0b0u) g->scene_phase=227u;
            else if(r==UB0_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            else if(at==0xb0adu && cpu->pc==0x59a5u) g->scene_phase=148u;
            break;
        }
        case 229: {
            uint16_t at=cpu->pc;
            TheronUsB0Result r=ub651_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_CLIP) g->scene_phase=11u;
            else if(r==UB0_DRAW) g->scene_phase=201u;
            else if(r==UB0_CALL && cpu->pc==0xac32u) g->scene_phase=225u;
            else if(r==UB0_CALL && cpu->pc==0xb00bu) g->scene_phase=226u;
            else if(r==UB0_CALL && cpu->pc==0xb0b0u) g->scene_phase=227u;
            else if(r==UB0_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            else if(at==0xb0adu && cpu->pc==0x59a5u) g->scene_phase=148u;
            break;
        }
        case 228: {
            UbPostResult r=ubpost_step(bus,cpu,&cycles);
            if(r==UBPOST_INVALID) goto fault;
            if(r==UBPOST_DONE) g->scene_phase=224u;
            else if(r==UBPOST_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            break;
        }
        case 227: {
            Ub0ParserResult r=ub0p_step(bus,cpu,&cycles);
            if(r==UB0P_INVALID) goto fault;
            if(r==UB0P_DONE) g->scene_phase=(cpu->pc==0xb8c0u || cpu->pc==0xb8a2u || cpu->pc==0xb8cdu || cpu->pc==0xb8d3u)?234u:cpu->pc==0xb86du?233u:cpu->pc==0xb814u?231u:cpu->pc==0xb768u?230u:cpu->pc==0xb69cu?229u:228u;
            else if(r==UB0P_CALL && cpu->pc==0xb8e0u) g->scene_phase=235u;
            else if(r==UB0P_CALL && (cpu->pc==0xb82cu || cpu->pc==0xb885u)) g->scene_phase=232u;
            else if(r==UB0P_CALL) {
                g->scene_phase=0; g->scene_prelude_call=true;
            }
            break;
        }
        case 226: {
            bool done;
            if(!ub00_step(bus,cpu,&cycles,&done)) goto fault;
            if(done) g->scene_phase=cpu->pc==0xb8adu?234u:cpu->pc==0xb854u?233u:cpu->pc==0xb7fbu?231u:cpu->pc==0xb748u?230u:cpu->pc==0xb67du?229u:224u;
            break;
        }
        case 225: {
            bool clip,done;
            if(!ubac32_step(bus,cpu,&cycles,&clip,&done)) goto fault;
            if(clip) g->scene_phase=11u;
            else if(done) g->scene_phase=cpu->pc==0xb745u?230u:cpu->pc==0xb67au?229u:224u;
            break;
        }
        case 224: {
            TheronUsB0Result r=ub584_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_CLIP) g->scene_phase=11u;
            else if(r==UB0_DRAW) g->scene_phase=201u;
            else if(r==UB0_CALL && cpu->pc==0xac32u) g->scene_phase=225u;
            else if(r==UB0_CALL && cpu->pc==0xb00bu) g->scene_phase=226u;
            else if(r==UB0_CALL && cpu->pc==0xb0b0u) g->scene_phase=227u;
            else if(r==UB0_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            else if(cpu->pc==0x59a5u) g->scene_phase=148u;
            break;
        }
        case 222: {
            TheronUsB0Result r=ub4b4_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_CLIP) g->scene_phase=11u;
            else if(r==UB0_DRAW) g->scene_phase=201u;
            else if(r==UB0_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            else if(cpu->pc==0xb0abu) g->scene_phase=148u;
            break;
        }
        case 201: {
            TheronUsB0Result r=theron_v1_native_scene_us_b0_draw_step(bus,cpu,&cycles);
            if(r==UB0_INVALID) goto fault;
            if(r==UB0_DRAW_RETURN) {
                if(cpu->sp!=0xf7u || (cpu->pc!=0xb345u && cpu->pc!=0xb34cu &&
                    cpu->pc!=0xb40eu && cpu->pc!=0xb415u && cpu->pc!=0xb4c8u &&
                    cpu->pc!=0xb5a7u && cpu->pc!=0xb674u && cpu->pc!=0xb737u) ||
                   !(cpu->pc==0xb737u ? ub71_frame(bus,true) : cpu->pc==0xb674u ? ub651_frame(bus,true) : cpu->pc==0xb5a7u ? ub584_frame(bus,cpu->sp,true) :
                     theron_v1_native_scene_us_b0a8_frame(bus,cpu->sp,true))) goto fault;
                g->scene_phase=cpu->pc==0xb737u?230u:cpu->pc==0xb674u?229u:cpu->pc==0xb5a7u?224u:cpu->pc==0xb4c8u?222u:148u;
            } else if(r==UB0_CALL && cpu->pc==0xaebbu) g->scene_phase=202u;
            else if(r==UB0_CALL) { g->scene_phase=0; g->scene_prelude_call=true; }
            break;
        }
        case 202: {
            TheronV1JpRenderResult r=theron_v1_native_scene_us_render_step(bus,cpu,&cycles);
            if(r==THERON_JP_RENDER_INVALID) goto fault;
            if(r==THERON_JP_RENDER_CALL) {
                if(cpu->pc!=0xcdf4u || !ub0_render_clip_frame(bus) ||
                   !ub0_render_saved_or_outer(bus)) goto fault;
                g->scene_phase=203u;
            }
            break;
        }
        case 203:
            if (!ub0_render_clip_enter(bus,cpu,&cycles)) goto fault;
            g->scene_phase=204u;
            break;
        case 204:
            if (!ub0_render_clip_outline(&g->scene_far,bus,cpu,&cycles)) goto fault;
            if(cpu->pc==0xcdf7u) g->scene_phase=205u;
            break;
        case 205:
            if (!ub0_render_clip_call(bus,cpu,&cycles)) goto fault;
            if(cpu->pc==0xc200u) g->scene_phase=206u;
            break;
        case 206:
            if (!theron_v1_startup_sprite_target_step(bus,cpu,&cycles,false)) goto fault;
            if(cpu->pc==0xc247u) g->scene_phase=207u;
            break;
        case 207:
            if (!ub0_render_fields_step(bus,cpu,&cycles)) goto fault;
            if(cpu->pc==0xce17u) g->scene_phase=209u;
            break;
        case 209:
            if (!ub0_render_finish_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x5b0fu) g->scene_phase=210u;
            else if (cpu->pc==0x5a76u) {
                if (!g->scene_subcalls_enabled || g->scene_tile_helper.divide_pc!=0x5a76u ||
                    cpu->sp!=0xedu) goto fault;
                g->scene_phase=211u;
            } else if (cpu->pc==0xce89u) g->scene_phase=212u;
            break;
        case 212:
            if (!ub0_render_bounds_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc321u) g->scene_phase=213u;
            else if (cpu->pc==0xcdf9u) g->scene_phase=215u;
            break;
        case 213:
            if (!ub0_render_check_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xceceu || cpu->pc==0xc364u) g->scene_phase=214u;
            else if (cpu->pc==0xcdf9u) g->scene_phase=215u;
            break;
        case 214:
            if (!ub0_render_project_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x5b0fu) g->scene_phase=210u;
            else if (cpu->pc==0xc364u) g->scene_phase=215u;
            break;
        case 215:
            if (cpu->pc==0xcdfbu) {
                if (cpu->sp!=0xf1u || bus->mpr[6]!=0x69u ||
                    !jb29_code(bus,0xcdfb,(const uint8_t[]){0x73,0x90,0x20,0x97,0x28,0x04,0x00},7) ||
                    !ub0_render_saved_code(bus,0x21f2,(const uint8_t[]){0x1c,0xa2},2)) goto fault;
                unsigned copy_ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x2090,.dst=0x2897,
                  .mode=3,.len=4,.ratio=copy_ratio,.left=17u*copy_ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!ub0_render_output_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcfc0u) g->scene_phase=216u;
            else if (cpu->pc==0xce0bu) g->scene_phase=220u;
            break;
        case 220: {
            bool dispatch=cpu->pc==0x59b8u;
            if (!ub0_render_service_step(bus,cpu,&cycles)) goto fault;
            if (dispatch) {
                if (cpu->pc==0xaf49u) g->scene_phase=208u;
                else if (g->scene_subentry_enabled &&
                    theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc))
                    g->scene_phase=30u;
                else { g->scene_phase=0; g->scene_prelude_call=true; }
            }
            break;
        }
        case 216:
            if (!ub0_render_expand_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcff7u) g->scene_phase=217u;
            break;
        case 217:
            if (!ub0_render_select_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd02bu || cpu->pc==0xd025u) {
                g->scene_phase=0; g->scene_prelude_call=true;
            } else if (cpu->pc==0xd01au) g->scene_phase=218u;
            break;
        case 218:
            if (cpu->pc==0xd01au || cpu->pc==0xd06bu) {
                uint16_t src=0x20a0, dst=0x20be; unsigned len=2;
                if (bus->mpr[6]!=0x69u ||
                    !ub0_render_saved_code(bus,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x1c,0xa2},5))
                    goto fault;
                if (cpu->pc==0xd01au) {
                    uint8_t lo,hi;
                    if (cpu->sp!=0xeeu || !jb29_code(bus,0xd01a,(const uint8_t[]){0x73},1) ||
                        !jb29_code(bus,0xd01d,(const uint8_t[]){0x2c,0x27,0x71,0},4) ||
                        !jb29_read(bus,0xd01b,&lo) || !jb29_read(bus,0xd01c,&hi)) goto fault;
                    src=(uint16_t)(lo|((unsigned)hi<<8)); dst=0x272c; len=0x71;
                    if (src<0xd000u || (unsigned)src+len>0xe000u) goto fault;
                } else if (cpu->sp!=0xecu ||
                    !jb29_code(bus,0xd06b,(const uint8_t[]){0x73,0xa0,0x20,0xbe,0x20,0x02,0},7))
                    goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,.len=len,
                  .ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!ub0_render_replay_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x5b0fu) g->scene_phase=219u;
            break;
        case 219:
            if (!ub0_render_replay_multiply_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd039u) g->scene_phase=218u;
            break;
        case 210:
            if (!ub0_multiply_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xce40u || cpu->pc==0xce6au) g->scene_phase=209u;
            else if (cpu->pc==0xcf2cu) g->scene_phase=214u;
            break;
        case 211: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN) {
                if (cpu->sp!=0xefu || (cpu->pc!=0xce45u && cpu->pc!=0xce6fu)) goto fault;
                g->scene_phase=209u;
            } else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 208:
            if (!ub0_render_resume_step(bus,cpu,&cycles)) goto fault;
            if(cpu->pc==0xb345u || cpu->pc==0xb34cu ||
               cpu->pc==0xb40eu || cpu->pc==0xb415u) g->scene_phase=148u;
            else if(cpu->pc==0xb4c8u) g->scene_phase=222u;
            else if(cpu->pc==0xb5a7u) g->scene_phase=224u;
            else if(cpu->pc==0xb674u) g->scene_phase=229u;
            else if(cpu->pc==0xb737u) g->scene_phase=230u;
            else if(cpu->pc==0xaf53u) { g->scene_phase=0; g->scene_prelude_call=true; }
            break;
        case 160: case 161: {
            int r=jb368_step(bus,cpu,&cycles);
            if (r<0) goto fault;
            if (r==1) g->scene_phase=11u;
            else if (r==2) g->scene_phase=162u;
            else if (r==3) { g->scene_phase=35u; g->scene_prelude_call=true; }
            else if (r==4) g->scene_phase=88u;
            break;
        }
        case 162: {
            int r=jb368_draw_step(bus,cpu,&cycles);
            if (r<0) goto fault;
            if (r==1) {
                if (cpu->sp!=0xf7u || (cpu->pc!=0xb38bu && cpu->pc!=0xb392u)) goto fault;
                g->scene_phase=161u;
            } else if (r==2) g->scene_phase=89u;
            break;
        }
        case 180: {
            int r=jb431_step(bus,cpu,&cycles);
            if(r<0) goto fault;
            if(r==1) g->scene_phase=11u;
            else if(r==2) g->scene_phase=182u;
            else if(r==3) { g->scene_phase=35u; g->scene_prelude_call=true; }
            else if(r==4) g->scene_phase=88u;
            break;
        }
        case 182: {
            int r=jb431_draw_step(bus,cpu,&cycles);
            if(r<0) goto fault;
            if(r==1) g->scene_phase=180u;
            else if(r==2) g->scene_phase=89u;
            break;
        }
        case 83:
            if (!theron_v1_native_scene_jp_b025_step(bus,cpu,&cycles)) goto fault;
            g->scene_phase=cpu->pc==0xb5ceu?184u:cpu->pc==0xb501u?183u:cpu->pc==0xb431u?180u:cpu->pc==0xb69bu?126u:(cpu->pc==0xb775u || cpu->pc==0xb7ceu)?127u:84u;
            break;
        case 184:
            if (!jb5ce_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xaf88u) g->scene_phase=127u;
            else if (cpu->pc==0xb02du) g->scene_phase=131u;
            else if (cpu->pc==0xa61du) g->scene_phase=134u;
            else if (cpu->pc==0xb075u) g->scene_phase=135u;
            else if (cpu->pc==0xb028u && cpu->sp==0xf9u) g->scene_phase=88u;
            break;
        case 183: {
            int r=jb501_step(bus,cpu,&cycles);
            if(r<0) goto fault;
            if(r==1) g->scene_phase=11u;
            else if(r==2) g->scene_phase=88u;
            else if(r==3) g->scene_phase=127u;
            else if(r==4) g->scene_phase=131u;
            else if(r==5) g->scene_phase=134u;
            else if(r==6) g->scene_phase=135u;
            break;
        }
        case 84: {
            TheronV1JpB29fResult r=theron_v1_native_scene_jp_b29f_step(bus,cpu,&cycles);
            if (r==THERON_JP_B29F_INVALID) goto fault;
            if (r==THERON_JP_B29F_CLIP_CALL) g->scene_phase=11u;
            if (r==THERON_JP_B29F_WORK) g->scene_phase=85u;
            break;
        }
        case 85: {
            TheronV1JpB29fResult r=theron_v1_native_scene_jp_b29f_work_step(bus,cpu,&cycles);
            if (r==THERON_JP_B29F_INVALID) goto fault;
            if (r==THERON_JP_B29F_WORK_CALL) {
                g->scene_phase=35u; g->scene_prelude_call=true;
            }
            break;
        }
        case 86: {
            TheronV1JpB29fResult r=theron_v1_native_scene_jp_b29f_post_step(bus,cpu,&cycles);
            if (r==THERON_JP_B29F_INVALID) goto fault;
            if (r==THERON_JP_B29F_WORK_CALL) {
                if (cpu->pc==0xadb1u) g->scene_phase=87u;
                else { g->scene_phase=35u; g->scene_prelude_call=true; }
            } else if (cpu->pc==0xb028u && cpu->sp==0xf9u) g->scene_phase=88u;
            break;
        }
        case 87: {
            TheronV1JpB29fDrawResult r=theron_v1_native_scene_jp_b29f_draw_step(bus,cpu,&cycles);
            if (r==THERON_JP_B29F_DRAW_INVALID) goto fault;
            if (r==THERON_JP_B29F_DRAW_RETURN) {
                if (cpu->sp!=0xf7u || (cpu->pc!=0xb2c2u && cpu->pc!=0xb2c9u))
                    goto fault;
                g->scene_phase=86u;
            }
            if (r==THERON_JP_B29F_DRAW_BODY) g->scene_phase=89u;
            break;
        }
        case 89: {
            TheronV1JpRenderResult r=theron_v1_native_scene_jp_render_step(bus,cpu,&cycles);
            if (r==THERON_JP_RENDER_INVALID) goto fault;
            if (r==THERON_JP_RENDER_CALL) {
                if (cpu->pc!=0xcdf4u) goto fault;
                /* The prefix already executed JSR $CDF4. */
                if (!jb29_render_clip_frame(bus) ||
                    !jb29_code(bus,0x21f2,(const uint8_t[]){0xbf,0xae},2) ||
                    !(jb29_code(bus,0x2001,(const uint8_t[]){0x0e,0xa2,0xbb,0xb2},4) ||
                      (jb368_render_clip_origin(bus) &&
                       (jb29_code(bus,0x2001,(const uint8_t[]){0x17,0xa2,0x84,0xb3},4) ||
                        jb29_code(bus,0x2001,(const uint8_t[]){0x17,0xa2,0xc6,0xae},4)))))
                    goto fault;
                g->scene_phase=93u;
            }
            break;
        }
        case 95:
            if (!jb29_render_finish_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xce89u) {
                g->scene_phase=97u;
            } else if (cpu->pc==0x5a74u) {
                if (!g->scene_subcalls_enabled || g->scene_tile_helper.divide_pc!=0x5a74u ||
                    cpu->sp!=0xedu) goto fault;
                g->scene_phase=96u;
            }
            break;
        case 97:
            if (!jb29_render_bounds_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcdf9u) { g->scene_phase=101u; }
            else if (cpu->pc==0xc321u) g->scene_phase=98u;
            break;
        case 98:
            if (!jb29_render_check_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xceceu) g->scene_phase=99u;
            else if (cpu->pc==0xcdf9u) { g->scene_phase=101u; }
            break;
        case 99:
            if (!jb29_render_project_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x5b0du) g->scene_phase=100u;
            else if (cpu->pc==0xc364u) g->scene_phase=101u;
            break;
        case 101:
            if (cpu->pc==0xce0bu) {
                if (!jb29_render_service_step(bus,cpu,&cycles)) goto fault;
                g->scene_phase=107u;
                break;
            }
            if (cpu->pc==0xcdfbu) {
                if (cpu->sp!=0xf1u || bus->mpr[6]!=0x69u ||
                    !jb29_code(bus,0xcdfb,(const uint8_t[]){0x73,0x90,0x20,0x97,0x28,0x04,0x00},7) ||
                    !jb29_code(bus,0x21f2,(const uint8_t[]){0x0e,0xa2},2)) goto fault;
                unsigned copy_ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x2090,.dst=0x2897,
                  .mode=3,.len=4,.ratio=copy_ratio,.left=17u*copy_ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jb29_render_output_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcfc0u) g->scene_phase=102u;

            break;
        case 102:
            if (!jb29_render_expand_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcff7u) g->scene_phase=103u;
            break;
        case 103:
            if (cpu->pc==0xd01au) {
                uint8_t lo,hi;
                if (cpu->sp!=0xeeu || bus->mpr[6]!=0x69u ||
                    !jb29_code(bus,0xd01a,(const uint8_t[]){0x73},1) ||
                    !jb29_code(bus,0xd01d,(const uint8_t[]){0x2c,0x27,0x71,0x00},4) ||
                    !jb29_code(bus,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) ||
                    !jb29_read(bus,0xd01b,&lo) || !jb29_read(bus,0xd01c,&hi)) goto fault;
                unsigned src=lo|((unsigned)hi<<8);
                if (src<0xd000u || src+0x71u>0xe000u) goto fault;
                unsigned copy_ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=src,.dst=0x272c,
                  .mode=3,.len=0x71,.ratio=copy_ratio,.left=17u*copy_ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jb29_render_select_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd02bu || cpu->pc==0xd025u) { g->scene_phase=35u; g->scene_prelude_call=true; }
            break;
        case 104:
            if (cpu->pc==0xd06bu) {
                if (cpu->sp!=0xecu || bus->mpr[6]!=0x69u ||
                    !jb29_code(bus,0xd06b,(const uint8_t[]){0x73,0xa0,0x20,0xbe,0x20,0x02,0x00},7) ||
                    !jb29_code(bus,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5)) goto fault;
                unsigned copy_ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20a0,.dst=0x20be,
                  .mode=3,.len=2,.ratio=copy_ratio,.left=17u*copy_ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jb29_render_replay_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x5b0du) g->scene_phase=105u;
            break;
        case 107: {
            bool dispatch=cpu->pc==0x59b6u;
            if (!jb29_render_service_step(bus,cpu,&cycles)) goto fault;
            if (dispatch) {
                if (cpu->pc==0xaec6u) g->scene_phase=118u;
                else { g->scene_phase=35u; g->scene_prelude_call=true; }
            }
            break;
        }
        case 108:
            if (!jb29_render_dispatch_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd619u) g->scene_phase=110u;
            else if (cpu->pc==0xd544u || cpu->pc==0xd584u ||
                cpu->pc==0xd5cau) { g->scene_phase=35u; g->scene_prelude_call=true; }
            break;
        case 110:
            if (!jb29_render_overlay_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd61cu) g->scene_phase=111u;
            break;
        case 111:
            if (!jb29_render_overlay_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd61fu) g->scene_phase=113u;
            break;
        case 113:
            if (!jb29_render_overlay_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd622u) g->scene_phase=114u;
            break;
        case 114:
            if (!jb29_render_coordinate_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd60eu) g->scene_phase=108u;
            else if (cpu->pc==0xd62du) g->scene_phase=115u;
            break;
        case 115:
            if (cpu->pc==0xd62du) {
                if (cpu->sp!=0xecu || !jb29_render_clip_frame(bus) ||
                    !jb29_code(bus,0xd62d,(const uint8_t[]){0x4c,0xae,0xd0},3)) goto fault;
                cpu->pc=0xd0ae; cycles=4;
            } else {
                if (!jb29_render_display_step(bus,cpu,&cycles)) goto fault;
                if (cpu->pc==0xc5a5u) g->scene_phase=116u;
            }
            break;
        case 116:
            if (!jb29_render_palette_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc758u) g->scene_phase=117u;
            break;
        case 117:
            if (!jb29_render_vdc_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd0d4u) g->scene_phase=120u;
            break;
        case 118:
            if (!jb29_render_resume_step(bus,cpu,&cycles)) goto fault;
            if ((cpu->pc==0xb2c9u || cpu->pc==0xb2c2u) && cpu->sp==0xf7u)
                g->scene_phase=86u;
            else if ((cpu->pc==0xb38bu || cpu->pc==0xb392u) && cpu->sp==0xf7u)
                g->scene_phase=161u;
            break;
        case 120:
            if (!jb29_render_position_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x45ddu) {
                if (!g->scene_row_call_enabled || cpu->sp!=0xeau ||
                    bus->mpr[5]!=0x69u || bus->mpr[6]!=0x69u ||
                    !jb29_code(bus,0x21ebu,(const uint8_t[]){0xf6,0xd0},2) ||
                    !jb29_code(bus,0xd0f4u,(const uint8_t[]){0x20,0xdd,0x45,0x57,0xb6},5))
                    goto fault;
                g->scene_phase=121u;
            } else if (cpu->pc==0xd082u) {
                g->scene_phase=35u; g->scene_prelude_call=true;
            }
            break;
        case 121: {
            TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(
                &g->scene_row_call,bus,cpu,&cycles);
            if (r==THERON_NATIVE_ROW_CALL_FAR && cpu->pc==0xdb42u &&
                cpu->sp==0xf0u && jbdb_frame(bus)) {
                g->scene_phase=130u; break;
            }
            if (r!=THERON_NATIVE_ROW_CALL_STEP) goto fault;
            if (cpu->pc==0xcbb7u && cpu->sp==0xf0u && jr237_frame(bus,cpu)) {
                g->scene_phase=237u; break;
            }
            if (cpu->pc==0xaf98u && cpu->sp==0xf5u && jb775_frame(bus))
                g->scene_phase=127u;
            else if (cpu->pc==0xd0f9u) {
                if (cpu->sp!=0xecu || bus->mpr[6]!=0x69u) goto fault;
                g->scene_phase=122u;
            }
            break;
        }
        case 122:
            if (!jb29_render_restore_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd050u) g->scene_phase=104u;
            else if (cpu->pc==0xce08u) g->scene_phase=125u;
            break;
        case 105:
            if (!jb29_replay_multiply_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd039u) g->scene_phase=104u;
            break;
        case 106:
            if (cpu->pc==0xd074u || cpu->pc==0xd07bu) {
                bool second=cpu->pc==0xd07bu;
                const uint8_t first_code[]={0xf3,0x19,0xd1,0x82,0x20,0x08,0x00};
                const uint8_t second_code[]={0xf3,0x1d,0x41,0x62,0x20,0x20,0x00};
                if (cpu->sp!=0xecu || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x69u ||
                    !jb29_code(bus,cpu->pc,second?second_code:first_code,7) ||
                    !jb29_code(bus,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5))
                    goto fault;
                unsigned copy_ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=second?0x411d:0xd119,
                  .dst=second?0x2062:0x2082,.mode=1,.len=second?32:8,
                  .ratio=copy_ratio,.left=17u*copy_ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jb29_render_transfer_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xd53cu) g->scene_phase=108u;
            break;
        case 152:
            if (!jr152_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc6c3u) {
                if (!g->scene_tile_render_enabled || !jr152_tile_entry(bus,cpu)) goto fault;
                g->scene_phase=23u;
            }
            break;
        case 151:
            if (cpu->pc==0xcd85u || cpu->pc==0xcd98u ||
                cpu->pc==0xcdabu || cpu->pc==0xcdbeu) {
                uint16_t src,dst;
                if (!jr151_tii_source(bus,cpu,&src,&dst) || g->scene_tii.active)
                    goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=src,.dst=dst,
                  .mode=3,.len=8,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jr151_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcdc5u) g->scene_phase=152u;
            break;
        case 150:
            if (cpu->pc==0xcd6eu) {
                if (!jr150_tii_source(bus,cpu) || g->scene_tii.active) goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=(uint16_t)(((unsigned)cpu->a<<8)|cpu->x),.dst=0x2082,
                  .mode=3,.len=8,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jr150_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcd79u || cpu->pc==0xcd75u) g->scene_phase=151u;
            break;
        case 149:
            if (!jr149_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcbf9u &&
                ((cpu->sp==0xeeu && jblookup_row_frame(bus)) ||
                 (cpu->sp==0xecu && jblookup_callback_row_frame(bus))))
                g->scene_phase=147u;
            else if (cpu->pc==0xc721u) {
                if (!g->scene_tile_render_enabled) goto fault;
                g->scene_phase=25u;
            }
            else if (cpu->pc==0xcd0au) g->scene_phase=150u;
            else if (cpu->pc==0xcce4u) g->scene_phase=236u;
            break;
        case 238:
            if (cpu->pc>=0x5917u && cpu->pc<=0x5925u) {
                if (!jr238_cleanup_frame(bus) || cpu->sp!=0xf3u ||
                    !jb29_code(bus,0x21f4,(const uint8_t[]){0xd8,0xc1},2)) goto fault;
                TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(
                    &g->scene_far,bus,cpu,&cycles);
                if (r!=THERON_NATIVE_FAR_STEP) goto fault;
            } else if (cpu->pc>=0x59a3u && cpu->pc<=0x59b6u) {
                if (!jr238_cleanup_frame(bus) || !jblookup_tail_step(bus,cpu,&cycles)) goto fault;
            } else if (!jr238_cleanup_step(bus,cpu,&cycles)) goto fault;
            break;
        case 237:
            if (cpu->pc==0xcb8cu) {
                if (!jr237_frame(bus,cpu) || cpu->sp!=0xf2u || g->scene_tii.active ||
                    !((bus->mpr[3]==0x77u && bus->mpr[4]==0x78u) ||
                      (bus->mpr[3]==0x78u && bus->mpr[4]==0x79u)) || bus->mpr[5]!=0x69u ||
                    !jb29_code(bus,0xcb8cu,(const uint8_t[]){0x73,0xbe,0x20,0xa8,0x27,3,0},7))
                    goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20be,.dst=0x27a8,
                  .mode=3,.len=3,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (cpu->pc==0xcbc2u || cpu->pc==0xcbcbu) {
                bool second=cpu->pc==0xcbcbu;
                uint16_t src=second?0x27a8u:0x27a5u;
                if (!jr237_frame(bus,cpu) || g->scene_tii.active ||
                    !jb29_code(bus,cpu->pc,(const uint8_t[]){0x73,(uint8_t)src,0x27,0xbe,0x20,3,0},7))
                    goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=src,.dst=0x20be,
                  .mode=3,.len=3,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (cpu->pc==0xcba7u) {
                if (!jr237_frame(bus,cpu) || g->scene_tii.active ||
                    !jb29_code(bus,0xcba7u,(const uint8_t[]){0x73,0xa8,0x27,0xbe,0x20,3,0},7))
                    goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x27a8,.dst=0x20be,
                  .mode=3,.len=3,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jr237_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc1d3u && cpu->sp==0xf4u && jr238_cleanup_frame(bus))
                g->scene_phase=238u;
            else if (cpu->pc==0xcc9bu) g->scene_phase=149u;
            else if (cpu->pc==0xcbf9u) {
                if (cpu->sp!=0xeeu || !jb29_code(bus,0x21ef,(const uint8_t[]){0xd6,0xcb},2))
                    goto fault;
                g->scene_phase=147u;
            }
            else if (cpu->pc==0x45ddu) {
                if (!g->scene_row_call_enabled || cpu->sp!=0xeeu) goto fault;
                g->scene_phase=121u;
            }
            break;
        case 236:
            if (cpu->pc==0xccedu) {
                if (cpu->sp!=0xedu || bus->mpr[3]!=0x78u || bus->mpr[4]!=0x79u ||
                    bus->mpr[6]!=0x69u || !jr149_frame(bus) ||
                    !jb29_code(bus,0xcced,(const uint8_t[]){0x73,cpu->x,cpu->a,0x82,0x20,8,0},7) ||
                    g->scene_tii.active) goto fault;
                uint16_t src=(uint16_t)((unsigned)cpu->a<<8|cpu->x);
                if (src<0x2000u || src>0xdff8u) goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=src,.dst=0x2082,
                  .mode=1,.len=8,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jr236_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xccf6u) g->scene_phase=149u;
            break;
        case 147:
            if (!jblookup_plane_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcb81u) g->scene_phase=143u;
            else if (cpu->pc==0xcc98u && cpu->sp==0xeeu &&
                (jr149_nested_frame(bus) ||
                 jb29_code(bus,0x21ef,(const uint8_t[]){0x9b,0xcb,0x00,0x31},4)))
                g->scene_phase=149u;
            else if (cpu->pc==0xcbd7u && jr237_frame(bus,cpu)) g->scene_phase=237u;
            break;
        case 143:
            if (cpu->pc==0xcb8cu) {
                if (cpu->sp!=0xf2u || bus->mpr[5]!=0x70u || bus->mpr[6]!=0x69u ||
                    !jb29_code(bus,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0},7) ||
                    !jb29_code(bus,0xcb8c,(const uint8_t[]){0x73,0xbe,0x20,0xa8,0x27,0x03,0x00},7) ||
                    g->scene_tii.active) goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20be,.dst=0x27a8,
                 .mode=3,.len=3,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (cpu->pc==0xcb5au) {
                if (cpu->sp!=0xf2u || bus->mpr[5]!=0x70u || bus->mpr[6]!=0x69u ||
                    !jb29_code(bus,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0},7) ||
                    !jb29_code(bus,0xcb5a,(const uint8_t[]){0x73,0xbe,0x20,0xa5,0x27,0x03,0x00},7) ||
                    g->scene_tii.active) goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20be,.dst=0x27a5,
                 .mode=3,.len=3,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jblookup_direct_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcc9bu) { g->scene_phase=149u; }
            else if (cpu->pc==0xcbf9u) { g->scene_phase=147u; }
            else if (cpu->pc==0xc4abu) {
                if (!g->scene_bitmap_chain_enabled || cpu->sp!=0xf0u ||
                    !jb29_code(bus,0x21f1,(const uint8_t[]){0x6c,0xcb,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0},9) ||
                    !jb29_code(bus,0xcb6a,(const uint8_t[]){0x20,0xab,0xc4},3)) goto fault;
                g->scene_phase=14u;
            }
            break;
        case 142:
            if (!jb29_render_fields_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc3a8u) {
                if (!g->scene_clip_chain_enabled || cpu->sp!=0xf3u ||
                    !jb29_code(bus,0x21f4,(const uint8_t[]){0x99,0xc1,0x4d,0xa2,0x27,0xb0},6)) goto fault;
                g->scene_phase=16u;
            }
            break;
        case 141:
            if (!theron_v1_startup_sprite_target_step(bus,cpu,&cycles,true)) goto fault;
            if (cpu->pc==0xc247u) {
                if (cpu->sp!=0xf1u || !jb29_code(bus,0x21f2,
                    (const uint8_t[]){0xa7,0xc3,0x99,0xc1,0x4d,0xa2,0x27,0xb0},8)) goto fault;
                g->scene_phase=142u;
            }
            break;
        case 138:
            if (cpu->pc==0xc39eu) {
                if (!jblookup_clip_frame(bus,cpu) || g->scene_tii.active) goto fault;
                unsigned copy_ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x411d,.dst=0x2062,
                  .mode=1,.len=32,.ratio=copy_ratio,.left=17u*copy_ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (cpu->pc==0xc3a5u) {
                if (!jblookup_clip_jsr(bus,cpu,&cycles)) goto fault;
                g->scene_phase=141u;
                break;
            }
            if (!jblookup_post_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xb028u) g->scene_phase=88u;
            else if (cpu->pc==0x5981u) g->scene_phase=11u;
            else if (cpu->pc==0xc39eu) { /* Continue the source-qualified TAI. */ }
            break;
        case 135:
            if (!jbpred_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc1dfu) g->scene_phase=11u;
            else if (cpu->pc==0xb028u && cpu->sp==0xf9u) g->scene_phase=88u;
            else if (cpu->pc==0xb6f3u && cpu->sp==0xf7u && jbpred69alt_frame(bus))
                g->scene_phase=126u;
            else if (cpu->pc==0xb627u && cpu->sp==0xf7u && jbpred5ce_frame(bus))
                g->scene_phase=184u;
            else if (cpu->pc==0xb55au && cpu->sp==0xf7u && jbpred501_frame(bus))
                g->scene_phase=183u;
            else if (cpu->pc==0xb7f8u) g->scene_phase=138u;
            else if (cpu->pc==0xb7a1u) { g->scene_phase=0; g->scene_prelude_call=true; }
            break;
        case 134: {
            uint16_t pc=cpu->pc;
            if (pc>=0x59a3u && pc<=0x59b6u) {
                if (!jblookup_tail_step(bus,cpu,&cycles)) goto fault;
                if (pc==0x59b6u) {
                    if (cpu->pc==0xb7f5u && cpu->sp==0xf7u && jblookup_alt_frame(bus)) {
                        g->scene_phase=135u;
                    } else if (cpu->pc==0xb79cu && cpu->sp==0xf7u && jbpred_frame(bus))
                        g->scene_phase=135u;
                    else if (cpu->pc==0xb6f0u && cpu->sp==0xf7u && jbpred69alt_frame(bus))
                        g->scene_phase=126u;
                    else if (cpu->pc==0xb624u && cpu->sp==0xf7u && jbpred5ce_frame(bus))
                        g->scene_phase=184u;
                    else if (cpu->pc==0xb557u && cpu->sp==0xf7u && jbpred501_frame(bus))
                        g->scene_phase=183u;
                    else { g->scene_phase=0; g->scene_prelude_call=true; }
                }
            } else {
                if (!jblookup_step(bus,cpu,&cycles)) goto fault;
                if (cpu->pc==0x5981u) g->scene_phase=11u;
            }
            break;
        }
        case 133: {
            uint16_t pc=cpu->pc;
            if (!jbscan_tail_step(bus,cpu,&cycles)) goto fault;
            if (pc==0x59b6u) {
                if (cpu->sp==0xf7u && ((cpu->pc==0xb791u && jblookup_frame(bus)) ||
                    (cpu->pc==0xb7eau && jblookup_alt_frame(bus))))
                    g->scene_phase=134u;
                else if (cpu->pc==0xb54cu && cpu->sp==0xf7u && jblookup501_frame(bus))
                    g->scene_phase=183u;
                else if (cpu->pc==0xb619u && cpu->sp==0xf7u && jbscan5ce_source(bus) &&
                    jb29_code(bus,0x2001,(const uint8_t[]){0x32,0xa2},2))
                    g->scene_phase=184u;
                else if (cpu->pc==0xb6e5u && cpu->sp==0xf7u && jbscan69alt_source(bus) &&
                    jb29_code(bus,0x2001,(const uint8_t[]){0x3b,0xa2},2))
                    g->scene_phase=126u;
                else { g->scene_phase=0; g->scene_prelude_call=true; }
            }
            break;
        }
        case 132:
            if (!jbscan_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc1dfu) g->scene_phase=11u;
            else if (cpu->pc==0xb06du) g->scene_phase=131u;
            break;
        case 131:
            if (!jbscan_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x5981u) g->scene_phase=11u;
            else if (cpu->pc==0xb7a9u || cpu->pc==0xb7b4u || cpu->pc==0xb802u) g->scene_phase=132u;
            else if (cpu->pc==0x59a3u) g->scene_phase=133u;
            break;
        case 130:
            if (!jbdb_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x4622u && cpu->sp==0xf2u) g->scene_phase=121u;
            break;
        case 127:
            if (cpu->pc==0xaf88u) {
                if (cpu->sp!=0xf5u || !jb775_copy_frame(bus) ||
                    g->scene_tii.active) goto fault;
                unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x2042,.dst=0x2032,
                  .mode=2,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!jb775_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0x45ddu) g->scene_phase=121u;
            else if (cpu->pc==0xb52du && cpu->sp==0xf7u && jb775_frame(bus))
                g->scene_phase=183u;
            else if (cpu->pc==0xb5fau && cpu->sp==0xf7u && jb775_frame(bus))
                g->scene_phase=184u;
            else if (cpu->pc==0xb6c5u && cpu->sp==0xf7u && jb69_alt_row(bus))
                g->scene_phase=126u;
            else if (cpu->pc==0xb02du) g->scene_phase=131u;
            break;
        case 126:
            if (!jb69_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc1dfu) g->scene_phase=11u;
            else if (cpu->pc==0xaf88u && cpu->sp==0xf5u && jb775_copy_frame(bus))
                g->scene_phase=127u;
            else if (cpu->pc==0xa61du) g->scene_phase=134u;
            else if (cpu->pc==0xb075u) g->scene_phase=135u;
            else if (cpu->pc==0xb02du) g->scene_phase=131u;
            else if (cpu->pc==0xb028u) g->scene_phase=88u;
            break;
        case 125:
            if (cpu->pc>=0x5917u && cpu->pc<=0x5925u) {
                TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(
                    &g->scene_far,bus,cpu,&cycles);
                if (r!=THERON_NATIVE_FAR_STEP) goto fault;
            } else {
                if (!jb29_render_unwind_step(bus,cpu,&cycles)) goto fault;
                if (cpu->pc==0x59a3u) g->scene_phase=11u;
            }
            break;
        case 100:
            if (!jb29_multiply_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcf2cu) g->scene_phase=99u;
            break;
        case 96: {
            if (!g->scene_subcalls_enabled || g->scene_tile_helper.divide_pc!=0x5a74u ||
                (cpu->sp!=0xedu && cpu->sp!=0xecu) ||
                !(jb29_code(bus,0x21f0,(const uint8_t[]){0xf8,0xcd,0x0e,0xa2},4) ||
                  (jb368_render_clip_origin(bus) &&
                   jb29_code(bus,0x21f0,(const uint8_t[]){0xf8,0xcd,0x17,0xa2},4))))
                goto fault;
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN) {
                if (cpu->sp!=0xefu || (cpu->pc!=0xce45u && cpu->pc!=0xce6fu)) goto fault;
                g->scene_phase=95u;
            } else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 94:
            if (!jb29_render_fields_step(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xce17u) g->scene_phase=95u;
            break;
        case 93:
            if (!jb29_render_clip_enter(bus,cpu,&cycles)) goto fault;
            g->scene_phase=90u;
            break;
        case 90:
            if (!jb29_render_clip_outline(&g->scene_far,bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xcdf7u) g->scene_phase=91u;
            break;
        case 91:
            if (!jb29_render_clip_call(bus,cpu,&cycles)) goto fault;
            if (cpu->pc==0xc200u) g->scene_phase=92u;
            break;
        case 92:
            if (!theron_v1_startup_sprite_target_step(bus,cpu,&cycles,true)) goto fault;
            if (cpu->pc==0xc247u) g->scene_phase=94u;
            break;
        case 88: {
            uint16_t pc=cpu->pc;
            if (!theron_v1_native_scene_jp_b028_step(bus,cpu,&cycles)) goto fault;
            if (pc==0x59b6u) {
                if (cpu->pc==0xb025u && theron_v1_native_scene_jp_b025_owns(bus,cpu))
                    g->scene_phase=83u;
                else if (g->scene_subentry_enabled && jb431_subentry_resume(bus,cpu) &&
                    theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc))
                    g->scene_phase=30u;
                else if (g->scene_subentry_enabled && jb69_subentry_resume(bus,cpu) &&
                    theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc))
                    g->scene_phase=30u;
                else if (g->scene_subentry_enabled && jb368_next_entry(bus,cpu) &&
                    theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc))
                    g->scene_phase=30u;
                else if (g->scene_subentry_enabled && cpu->pc==0xa215u &&
                    cpu->sp==0xfbu && bus->mpr[2]==0x68u &&
                    bus->mpr[5]==0x70u && bus->mpr[6]==0x69u &&
                    theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc))
                    g->scene_phase=30u;
                else if (g->scene_subentry_enabled && cpu->pc==0xa230u &&
                    cpu->sp==0xfbu && bus->mpr[2]==0x68u && bus->mpr[3]==0x74u &&
                    bus->mpr[4]==0x7bu && bus->mpr[5]==0x70u && bus->mpr[6]==0x69u &&
                    theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc) &&
                    jb29_code(bus,0xa230,(const uint8_t[]){0x20,0xe8,0xaf,0x82,0xa0,1,1,0xce,0xb5},9) &&
                    jb29_code(bus,0x21fc,(const uint8_t[]){0x29,0x42,0x76,0x40},4))
                    g->scene_phase=30u;
                else if (g->scene_subentry_enabled && cpu->pc==0xa239u &&
                    cpu->sp==0xfbu && bus->mpr[2]==0x68u && bus->mpr[3]==0x74u &&
                    bus->mpr[4]==0x7bu && bus->mpr[5]==0x70u && bus->mpr[6]==0x69u &&
                    theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc) &&
                    jb29_code(bus,0xa239,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,1,0,0x9b,0xb6},9) &&
                    jb29_code(bus,0x21fc,(const uint8_t[]){0x29,0x42,0x76,0x40},4))
                    g->scene_phase=30u;
                else if (g->scene_subentry_enabled && cpu->pc==0xa242u &&
                    cpu->sp==0xfbu && bus->mpr[2]==0x68u && bus->mpr[3]==0x74u &&
                    bus->mpr[4]==0x7bu && bus->mpr[5]==0x70u && bus->mpr[6]==0x69u &&
                    theron_v1_native_scene_subentry_is_caller(&g->scene_subentry,cpu->pc) &&
                    jb29_code(bus,0xa242,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,0,0xff,0x75,0xb7},9) &&
                    jb29_code(bus,0x21fc,(const uint8_t[]){0x29,0x42,0x76,0x40},4))
                    g->scene_phase=30u;
                else { g->scene_phase=35u; g->scene_prelude_call=true; }
            }
            break;
        }
        case 50: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_PROJECT_DIVIDE) g->scene_phase=51;
            else if (r==THERON_NATIVE_TILE_HELPER_PROJECT_RETURN) {
                if (g->direction_source.jp && cpu->pc==0x4578u)
                    g->scene_phase=49;
                else g->scene_phase=48;
            }
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 51: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN) g->scene_phase=50;
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 63: {
            TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(
                &g->scene_row_call,bus,cpu,&cycles);
            if (r==THERON_NATIVE_ROW_CALL_FAR) {
                g->scene_phase=35; g->scene_prelude_call=true;
            } else if (r!=THERON_NATIVE_ROW_CALL_STEP) goto fault;
            break;
        }
        case 62: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_SPRITE_FAR_ENTER) g->scene_phase=63;
            else goto fault;
            break;
        }
        case 61: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_SPRITE_RETURN) g->scene_phase=42;
            else if (r==THERON_NATIVE_TILE_HELPER_SPRITE_NESTED) {
                if (g->scene_row_call_enabled) g->scene_phase=62;
                else { g->scene_phase=35; g->scene_prelude_call=true; }
            } else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 60: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_POSITION_RETURN) g->scene_phase=42;
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 59: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_READER_CALL) g->scene_phase=56;
            else if (r==THERON_NATIVE_TILE_HELPER_SPLIT_RETURN) g->scene_phase=42;
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 58: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_BIT_RETURN) g->scene_phase=42;
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 56: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_READER_BUILDER) g->scene_phase=55;
            else if (r==THERON_NATIVE_TILE_HELPER_READER_RETURN) {
                if (cpu->pc<g->scene_tile_helper.reader_pc ||
                    cpu->pc>=g->scene_tile_helper.reader_pc+sizeof g->scene_tile_helper.reader)
                    g->scene_phase=(cpu->pc>=g->scene_tile_helper.split_pc &&
                        cpu->pc<g->scene_tile_helper.split_pc+sizeof g->scene_tile_helper.split) ? 59 : 42;
            } else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 55: {
            if (g->pose_far.phase==2u && g->pose_far.caller==0x5d5cu &&
                (cpu->pc==g->scene_tile_helper.builder_pc ||
                 cpu->pc==g->scene_tile_helper.builder_pc+54u) &&
                !selected_slot_builder_frame(bus,cpu->sp)) goto fault;
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN) {
                bool jp=g->scene_reference.entry_pc==0x5034u;
                if (cpu->pc==(jp?0xcde5u:0xcdf8u)) {
                    if (cpu->sp!=0xf2u ||
                        !theron_v1_native_game_command_reference_exit_frame(bus,jp)) goto fault;
                    g->scene_phase=0;
                } else if (cpu->pc==g->scene_tile_helper.reader_inner_pc+5u) g->scene_phase=56;
                else if (cpu->pc==g->scene_tile_helper.pointer_pc+14u) g->scene_phase=54;
                else goto fault;
            }
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP && r!=THERON_NATIVE_TILE_HELPER_TYPE_RETURN)
                goto fault;
            break;
        }
        case 54: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_POINTER_RETURN) {
                if (g->pose_far.phase==2u && g->pose_far.caller==(g->direction_source.jp?0x5d5cu:0x5d5eu) &&
                    cpu->pc==0xcae5u && cpu->sp==0xebu) {
                    g->scene_phase=0; break;
                }
                bool jp=g->scene_reference.entry_pc==0x5034u;
                if (cpu->pc==(jp?0xcdf2u:0xce05u)) {
                    if (cpu->sp!=0xf2u ||
                        !theron_v1_native_game_command_reference_exit_frame(bus,jp)) goto fault;
                    g->scene_phase=0;
                } else g->scene_phase=cpu->pc==(jp?0xcbe1u:0xcbf4u)?0:42;
            }
            else if (r==THERON_NATIVE_TILE_HELPER_POINTER_MAP) {
                g->scene_phase=55;
            } else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 53: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_DIRECTION_RETURN) g->scene_phase=42;
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 52: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_FACING_RETURN) g->scene_phase=42;
            else if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            break;
        }
        case 36: {
            /* The selected slot calls the square routine directly. Its
             * return belongs to $CAD7, not the reference entry's caller. */
            if (g->scene_command_reference_active) {
                uint16_t entry=g->scene_reference.entry_pc;
                uint16_t wrapper=g->direction_source.jp ? 0x502fu : 0x5034u;
                if (bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                    ((cpu->pc==entry || cpu->pc==entry+6u) &&
                     !command_reference_stack(bus,cpu->sp,(uint16_t)(wrapper+1u),true)))
                    goto fault;
            }
            bool square_return=g->scene_command_square_active &&
                cpu->pc==g->scene_reference.square_pc+99u;
            bool jp=g->scene_reference.entry_pc==0x5034u;
            if (square_return) {
                uint8_t lo,hi;
                if (cpu->sp!=0xe2u ||
                    !theron_v1_native_game_command_slot_frame(bus,jp) ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e3u,&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e4u,&hi) ||
                    lo!=(jp?0x77u:0x7du) || hi!=0x45u ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e5u,&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e6u,&hi) ||
                    lo!=0xd9u || hi!=0xcau) goto fault;
            }
            bool ground_return=g->scene_command_ground_active &&
                cpu->pc==g->scene_reference.entry_pc+53u;
            if (ground_return) {
                uint8_t lo,hi;
                if (cpu->sp!=0xe4u ||
                    !theron_v1_native_game_command_slot_frame(bus,jp) ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e5u,&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e6u,&hi) ||
                    lo!=0xe0u || hi!=0xcau) goto fault;
            }
            TheronV1NativeSceneReferenceResult r=theron_v1_native_scene_reference_step(
                &g->scene_reference,bus,cpu,&cycles);
            if (ground_return) {
                if(r!=THERON_NATIVE_REFERENCE_STEP || cpu->pc!=0xcae1u || cpu->sp!=0xe6u)
                    goto fault;
                g->scene_command_ground_active=false;
                g->scene_phase=0;
                break;
            }
            if (square_return &&
                (r!=THERON_NATIVE_REFERENCE_STEP ||
                 cpu->pc!=(jp?0x4578u:0x457eu) || cpu->sp!=0xe4u)) goto fault;
            if (r==THERON_NATIVE_REFERENCE_INVALID) goto fault;
            if (r==THERON_NATIVE_REFERENCE_STEP && cpu->pc>=g->scene_tile_helper.entry_pc &&
                cpu->pc<g->scene_tile_helper.entry_pc+sizeof g->scene_tile_helper.entry) {
                g->scene_phase=42; break;
            }
            if (r==THERON_NATIVE_REFERENCE_TRAMPOLINE) g->scene_phase=37;
            if (r==THERON_NATIVE_REFERENCE_LOOKUP) g->scene_phase=39;
            if (r==THERON_NATIVE_REFERENCE_MAPPER) {
                uint8_t lo,hi;
                if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi))
                    goto fault;
                g->scene_nested_return_pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
                g->scene_phase=38;
            }
            bool trampoline=cpu->pc>=g->scene_tile_helper.trampoline_pc &&
                cpu->pc<g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline;
            if (trampoline && (r==THERON_NATIVE_REFERENCE_STEP || r==THERON_NATIVE_REFERENCE_RETURN))
                g->scene_phase=37;
            else if (r==THERON_NATIVE_REFERENCE_RETURN) {
                bool jp=g->scene_reference.entry_pc==0x5034u;
                if (g->pose_far.phase==2u && g->pose_far.caller==(jp?0x5d5cu:0x5d5eu) &&
                    cpu->pc==0xcacfu) {
                    if (cpu->sp!=0xebu) goto fault;
                    g->scene_phase=0;
                    break;
                }
                if (g->scene_command_reference_active) {
                    if (cpu->pc!=(jp?0x5031u:0x5036u) ||
                        !command_reference_stack(bus,cpu->sp,0xc25au,false)) goto fault;
                    g->scene_phase=67;
                    break;
                }
                if (cpu->pc==(jp?0xcdcfu:0xcde2u)) {
                    if (cpu->sp!=0xf2u ||
                        !theron_v1_native_game_command_reference_exit_frame(bus,jp)) goto fault;
                    g->scene_phase=0;
                } else if (cpu->pc==(jp?0xcbcbu:0xcbdeu) ||
                    cpu->pc==(jp?0xcc32u:0xcc45u)) g->scene_phase=0;
                else {
                    if (cpu->pc!=g->scene_tile_helper.entry_pc+15u) goto fault;
                    g->scene_phase=34;
                }
            }
            break;
        }
        case 37: {
            TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
                &g->scene_tile_helper,bus,cpu,&cycles);
            if (r!=THERON_NATIVE_TILE_HELPER_STEP) goto fault;
            if (cpu->pc==0xb025u && theron_v1_native_scene_jp_b025_owns(bus,cpu)) {
                g->scene_phase=83;
                break;
            }
            if (cpu->pc<g->scene_tile_helper.trampoline_pc ||
                cpu->pc>=g->scene_tile_helper.trampoline_pc+sizeof g->scene_tile_helper.trampoline) {
                if (g->scene_command_square_active && cpu->pc==0xcadau) {
                    if (cpu->sp!=0xe6u ||
                        !theron_v1_native_game_command_slot_frame(bus,
                            g->scene_reference.entry_pc==0x5034u)) goto fault;
                    g->scene_command_square_active=false;
                    g->scene_phase=0;
                } else g->scene_phase=36;
            }
            break;
        }
        case 38: {
            if (g->scene_nested_return_pc==0xcae6u || g->scene_nested_return_pc==0xcafau ||
                g->scene_nested_return_pc==0xcbafu || g->scene_nested_return_pc==0xcb35u ||
                g->scene_nested_return_pc==0xcbc7u || g->scene_nested_return_pc==0xcbd5u ||
                g->scene_nested_return_pc==0xcc75u) {
                uint8_t lo,hi;
                if (cpu->sp<0xe2u || cpu->sp>0xe4u ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e5u,&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e6u,&hi) ||
                    lo!=(uint8_t)(g->scene_nested_return_pc-1u) ||
                    hi!=(uint8_t)((g->scene_nested_return_pc-1u)>>8)) goto fault;
            }
            TheronV1NativeSceneTileLookupResult r=theron_v1_native_scene_tile_lookup_step(
                &g->scene_lookup,bus,cpu,&cycles);
            if (r!=THERON_NATIVE_TILE_LOOKUP_STEP) goto fault;
            if (cpu->pc==g->scene_nested_return_pc) {
                if (cpu->pc==0xcae6u || cpu->pc==0xcafau ||
                    cpu->pc==0xcbafu || cpu->pc==0xcb35u ||
                    cpu->pc==0xcbc7u || cpu->pc==0xcbd5u || cpu->pc==0xcc75u) {
                    if (cpu->sp!=0xe6u ||
                        !theron_v1_native_game_command_slot_frame(bus,
                            g->scene_reference.entry_pc==0x5034u)) goto fault;
                    g->scene_phase=0;
                } else g->scene_phase=36;
            }
            break;
        }
        case 39: {
            if (g->scene_command_lookup_active) {
                uint8_t lo,hi;
                if (!theron_v1_scene_cold_bus_read(bus,0x21e5u,&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,0x21e6u,&hi) ||
                    lo!=0x13u || hi!=0xcbu) goto fault;
            }
            TheronV1NativeSceneTileLookupResult r=theron_v1_native_scene_tile_lookup_step(
                &g->scene_lookup,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_LOOKUP_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_LOOKUP_RETURN) {
                if (g->scene_command_lookup_active) {
                    if (cpu->pc!=0xcb14u || cpu->sp!=0xe6u ||
                        !theron_v1_native_game_command_slot_frame(bus,
                            g->scene_reference.entry_pc==0x5034u)) goto fault;
                    g->scene_command_lookup_active=false;
                    g->scene_phase=0;
                } else g->scene_phase=36;
            }
            break;
        }
        /* $C23F calls the same tile gate as the scene helper, but has
         * its own return frame. Keep this continuation separate from
         * phases 40/41, whose caller resumes the sprite helper. */
        case 64: {
            if (bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu)
                goto fault;
            uint8_t lo,hi;
            uint16_t gate=g->scene_gate.gate_pc;
            if (cpu->pc==gate || cpu->pc==gate+12u || cpu->pc==gate+15u ||
                cpu->pc==gate+18u) {
                if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
                    !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
                    lo!=0x41u || hi!=0xc2u) goto fault;
            }
            TheronV1NativeSceneTileGateResult r=theron_v1_native_scene_tile_gate_step(
                &g->scene_gate,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_GATE_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_GATE_LOOKUP) g->scene_phase=65;
            if (r==THERON_NATIVE_TILE_GATE_RETURN) {
                if (cpu->pc!=0xc242u) goto fault;
                g->scene_phase=66;
            }
            break;
        }
        case 65: {
            if (bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu)
                goto fault;
            TheronV1NativeSceneTileLookupResult r=theron_v1_native_scene_tile_lookup_step(
                &g->scene_lookup,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_LOOKUP_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_LOOKUP_RETURN) {
                if (cpu->pc!=(uint16_t)(g->scene_gate.gate_pc+12u)) goto fault;
                g->scene_phase=64;
            }
            break;
        }
        /* The caller classifies the returned tile before dispatching.
         * Stop before the next JSR or either external jump target. */
        case 66:
            if (bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                !theron_v1_native_game_command_step(bus,cpu,g->direction_source.jp,&cycles))
                goto fault;
            if (cpu->pc==0xc258u) {
                if (!g->scene_reference_enabled) goto fault;
                g->scene_command_reference_active=true;
                g->scene_phase=67;
            } else if (cpu->pc==0xc332u) g->scene_phase=0;
            else if (cpu->pc==0xc446u) {
                g->scene_command_reference_active=true;
                g->scene_phase=70;
            }
            break;
        /* After the builder, $C25B saves its bank and calls the
         * descriptor-type reader. Its JSR frame is distinct from the
         * scene helper's type callers. */
        case 68: {
            bool jp=g->direction_source.jp;
            uint16_t type_pc=jp ? 0x5391u : 0x5393u;
            if (!g->scene_command_reference_active || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu) goto fault;
            bool in_type=cpu->pc>=type_pc && cpu->pc<type_pc+12u;
            if (in_type && !command_reference_stack(bus,cpu->sp,0xc25fu,false))
                goto fault;
            if (!theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
            if (in_type && cpu->pc==0xc260u) g->scene_phase=69; else if (!(cpu->pc==0xc25du ||
                (cpu->pc>=type_pc && cpu->pc<type_pc+12u))) goto fault;
            break;
        }
        /* The attribute reader is called only on the accepted tile path;
         * the alternate exit tests the current mode first. */
        case 70: {
            bool jp=g->direction_source.jp;
            uint16_t attr=jp ? 0x53a4u : 0x53a6u;
            if (!g->scene_command_reference_active || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu) goto fault;
            bool in_attr=cpu->pc>=attr && cpu->pc<=attr+4u;
            if (in_attr && !command_reference_stack(bus,cpu->sp,0xc27cu,false)) goto fault;
            if (!theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
            if ((in_attr && cpu->pc==0xc27du) || cpu->pc==0xc44cu || cpu->pc==0xc48bu) {
                g->scene_phase=71;
            } else if (!(cpu->pc==0xc448u || cpu->pc==0xc44au ||
                (cpu->pc>=attr && cpu->pc<=attr+4u))) goto fault;
            break;
        }
        /* Coordinate decode and alternate command exits. Stop before the
         * next unowned call/block, leaving its real stack intact. */
        case 71: {
            bool jp=g->direction_source.jp;
            if (!g->scene_command_reference_active || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                !theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
            if (cpu->pc==0xc29bu || cpu->pc==0xc44fu || cpu->pc==0xc45fu ||
                cpu->pc==0xc14eu) g->scene_phase=72;
            break;
        }
        case 72: {
            bool jp=g->direction_source.jp;
            if (!g->scene_command_reference_active || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu) goto fault;
            if (cpu->pc==0xc44fu || cpu->pc==0xc14fu) {
                if (!scene_command_tii_begin(g,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
            if (cpu->pc==(jp?0x4f6eu:0x4f73u) || cpu->pc==0xc458u ||
                cpu->pc==0xc466u || cpu->pc==0xc49du) g->scene_phase=73;
            break;
        }
        /* Resume after the selected command far return. The second
         * far descriptor remains inline and is handed off before JSR. */
        case 75: {
            bool jp=g->direction_source.jp;
            if (!g->scene_command_reference_active || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu) goto fault;
            if (cpu->pc==0xc14fu) {
                if (!scene_command_tii_begin(g,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!theron_v1_native_game_command_resume_step(bus,cpu,jp,&cycles)) goto fault;
            if (cpu->pc==0xc48bu) g->scene_phase=72;
            else if (cpu->pc==(jp?0xc466u:0xc474u)) g->scene_phase=76;
            break;
        }
        case 77: {
            bool jp=g->direction_source.jp;
            if (!jp || !g->scene_command_reference_active ||
                bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu) goto fault;
            if (cpu->pc==0xc14fu) {
                if (!scene_command_tii_begin(g,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!theron_v1_native_game_command_resume_step(bus,cpu,jp,&cycles)) goto fault;
            if (cpu->pc==0xc474u) g->scene_phase=76;
            break;
        }
        /* The facing/visibility checks can branch to the scene slot path.
         * Its $C593 copy has its own live JSR return word. */
        /* The slot's far call returns to the $5D5C stub and its
         * caller. The zero result skips the two additional far calls. */
        case 80: case 81: {
            bool jp=g->direction_source.jp;
            if (g->pose_far.phase ||
                g->pose_far.caller!=(jp?0x5d5cu:0x5d5eu) || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu) goto fault;
            if (g->scene_phase==81u && cpu->pc==0xc14fu) {
                if (!scene_command_tii_begin(g,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
            if (cpu->pc==0xc14eu) g->scene_phase=81u;
            else if (cpu->pc==0xc5ceu) g->scene_phase=80u;
            else if (cpu->pc==0xc162u) g->scene_phase=80u;
            else if (cpu->pc==(jp?0x45ddu:0x45e3u)) {
                if (!theron_v1_native_pose_far_begin(bus,cpu,jp,&g->pose_far)) goto fault;
                g->scene_phase=0u;
            } else if (cpu->pc==0xc5bdu || cpu->pc==(jp?0x4f6eu:0x4f73u))
                g->scene_phase=0u;
            break;
        }
        case 79: {
            bool jp=g->direction_source.jp;
            if (!g->scene_command_reference_active ||
                bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu) goto fault;
            if (cpu->pc==0xc14fu) {
                if (!scene_command_tii_begin(g,speed)) goto fault;
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
            if (cpu->pc==(jp?0x45ddu:0x45e3u)) {
                if (!theron_v1_native_pose_far_begin(bus,cpu,jp,&g->pose_far)) goto fault;
                g->scene_command_reference_active=false;
                g->scene_phase=0;
            } else if (cpu->pc==(jp?0x4f72u:0x4f77u) || cpu->pc==0xc562u || cpu->pc==0xc568u ||
                cpu->pc==0xc599u || cpu->pc==0xc5a8u) {
                g->scene_main_waiting=true;
                g->scene_main_resume_pc=cpu->pc;
                g->scene_main_resume_sp=cpu->sp;
                g->scene_command_reference_active=false;
                g->scene_phase=0;
            }
            break;
        }
        /* $C48E follows the empty-tile copy. The facing JSR and its
         * return retain the scene's live frame. */
        case 78:
            if (!g->direction_source.jp || !g->scene_command_reference_active ||
                bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                !theron_v1_native_game_command_step(bus,cpu,true,&cycles)) goto fault;
            if (cpu->pc==0xc4a3u) g->scene_phase=74u;
            else if (!((cpu->pc>=0xc48eu && cpu->pc<=0xc4a0u) ||
                       (cpu->pc>=0x5104u && cpu->pc<=0x510bu))) goto fault;
            break;
        case 76:
            /* The previous instruction's device debt has drained. */
            return THERON_NATIVE_GAME_TIMED_SCENE_CALL;
        case 73: {
            bool jp=g->direction_source.jp;
            uint16_t at=cpu->pc;
            if (!g->scene_command_reference_active || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                !theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
            if (cpu->pc==(jp?0x44e7u:0x44edu) || cpu->pc==(jp?0x4fa6u:0x4fabu) ||
                cpu->pc==0xc4a3u) g->scene_phase=74;
            else if (cpu->pc==(jp?0x45ddu:0x45e3u)) {
                /* Other inline far callers retain their separate handoff. */
                if ((at==0xc2d5u || at==(jp?0x5d62u:0x5d64u)) &&
                    !theron_v1_native_pose_far_begin(bus,cpu,jp,&g->pose_far)) goto fault;
                g->scene_command_reference_active=false;
                g->scene_phase=0;
            }
            break;
        }
        case 74: {
            bool jp=g->direction_source.jp;
            if (!g->scene_command_reference_active || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                !theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
            if (cpu->pc==0xc4dcu) g->scene_phase=79u;
            else if (cpu->pc==0xc29eu && g->scene_init_active &&
                g->scene_init_subphase==15u &&
                g->scene_init_source.wrapper_pc==(jp?0x45ddu:0x45e3u) &&
                g->scene_init.target==0xc141u && !g->scene_init.inner && cpu->sp==0xf2u) {
                g->scene_phase=82u;
            } else if (cpu->pc==0xc29eu || cpu->pc==(jp?0x4f77u:0x4f7cu) ||
                cpu->pc==0xc4dcu || cpu->pc==0xc6fcu) {
                g->scene_command_reference_active=false;
                g->scene_phase=0;
            }
            break;
        }
        case 82: {
            if (!g->scene_init_active || g->scene_init_subphase!=15u ||
                !g->scene_command_reference_active) goto fault;
            bool jp=g->direction_source.jp;
            /* The $C2AF copy resumes in the shared pose-status sequence.
             * Its mapper and extractor helpers authenticate their JSR words.
             * Retain the initializer's complete outer frame throughout. */
            if ((cpu->pc>=0xc2b6u && cpu->pc<=0xc2d5u) || cpu->pc==0xc2dau ||
                (cpu->pc>=(jp?0x44e7u:0x44edu) && cpu->pc<=(jp?0x44f0u:0x44f6u)) ||
                (cpu->pc>=(jp?0x53a9u:0x53abu) && cpu->pc<=(jp?0x53b8u:0x53bau)) ||
                cpu->pc==0xc70cu || cpu->pc==0xc70eu || cpu->pc==0xc710u ||
                cpu->pc==0xc712u || cpu->pc==0xc715u ||
                cpu->pc==(jp?0x5d62u:0x5d64u) || cpu->pc==(jp?0x5d67u:0x5d69u)) {
                const uint8_t frame[]={0x4d,0xc1,jp?0x77:0x7d,0x45,jp?0x21:0x27,
                    0x46,0x69,jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40};
                uint8_t v;
                if (bus->mpr[6]!=0x6eu) goto fault;
                for (unsigned i=0;i<sizeof frame;i++)
                    if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21f3u+i),&v) ||
                        v!=frame[i]) goto fault;
                uint16_t at=cpu->pc;
                if (!theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
                if (cpu->pc==(jp?0x45ddu:0x45e3u)) {
                    if (at!=0xc2d5u && at!=(jp?0x5d62u:0x5d64u)) goto fault;
                    if (!g->pose_far.phase &&
                        !theron_v1_native_pose_far_begin(bus,cpu,jp,&g->pose_far)) goto fault;
                    g->scene_phase=0;
                }
                break;
            }
            if ((cpu->pc>=0xc328u && cpu->pc<=0xc331u) ||
                (cpu->pc>=0xc435u && cpu->pc<=0xc443u) ||
                cpu->pc==0xc446u || cpu->pc==0xc23bu) {
                const uint8_t frame[]={0x4d,0xc1,jp?0x77:0x7d,0x45,jp?0x21:0x27,
                    0x46,0x69,jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40};
                uint8_t v;
                if (cpu->sp!=0xf2u || bus->mpr[6]!=0x6eu) goto fault;
                for (unsigned i=0;i<sizeof frame;i++)
                    if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21f3u+i),&v) ||
                        v!=frame[i]) goto fault;
                if (cpu->pc==0xc446u || cpu->pc==0xc23bu) {
                    if (theron_v1_native_main_init_step(&g->scene_init_source,
                            &g->scene_init,bus,cpu,&cycles)!=THERON_MAIN_INIT_STEP)
                        goto fault;
                    g->scene_init_subphase=0;
                    g->scene_command_reference_active=false;
                    g->scene_phase=0;
                    break;
                }
                if (!theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
                break;
            }
            if (cpu->pc==0xc2afu) {
                uint8_t v;
                const uint8_t code[]={0x73,0xb4,0x20,0x40,0x20,0x02,0x00};
                if (cpu->sp!=0xf2u || bus->mpr[6]!=0x6eu) goto fault;
                for (unsigned i=0;i<sizeof code;i++)
                    if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0xc2afu+i),&v) ||
                        v!=code[i]) goto fault;
                unsigned copy_ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
                g->scene_tii=(TheronV1NativeLoadedTia){.src=0x20b4,.dst=0x2040,
                    .mode=3,.len=2,.ratio=copy_ratio,.left=17u*copy_ratio,
                    .cpu=*cpu,.active=true};
                memcpy(g->scene_tii.mpr,bus->mpr,sizeof g->scene_tii.mpr);
                return THERON_NATIVE_GAME_TIMED_STEP;
            }
            if (!(jp ? scene_init_play_attribute_step(bus,cpu,&cycles) :
                       scene_init_us_play_attribute_step(bus,cpu,&cycles))) goto fault;
            break;
        }
        case 69:
            if (!g->scene_command_reference_active || bus->mpr[1]!=0xf8u ||
                bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu ||
                !theron_v1_native_game_command_step(bus,cpu,g->direction_source.jp,&cycles))
                goto fault;
            if (cpu->pc==0xc27au || cpu->pc==0xc446u) g->scene_phase=70;
            break;
        case 67: {
            bool jp=g->direction_source.jp;
            uint16_t wrapper=jp ? 0x502fu : 0x5034u;
            if (!g->scene_command_reference_active ||
                bus->mpr[1]!=0xf8u || bus->mpr[2]!=0x68u || bus->mpr[6]!=0x6eu)
                goto fault;
            if (cpu->pc==0xc258u) {
                if (!theron_v1_native_game_command_step(bus,cpu,jp,&cycles) ||
                    cpu->pc!=wrapper) goto fault;
            } else {
                if (!command_reference_stack(bus,cpu->sp,0xc25au,false) ||
                    !theron_v1_native_game_command_step(bus,cpu,jp,&cycles)) goto fault;
                if (cpu->pc==g->scene_reference.entry_pc) g->scene_phase=36;
                else if (cpu->pc==g->scene_tile_helper.builder_pc)
                    g->scene_phase=42; else goto fault;
            }
            break;
        }
        case 40: {
            TheronV1NativeSceneTileGateResult r=theron_v1_native_scene_tile_gate_step(
                &g->scene_gate,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_GATE_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_GATE_LOOKUP) g->scene_phase=41;
            if (r==THERON_NATIVE_TILE_GATE_RETURN) {
                if (cpu->pc!=g->scene_tile_helper.entry_pc+22u) goto fault;
                g->scene_phase=34;
            }
            break;
        }
        case 41: {
            TheronV1NativeSceneTileLookupResult r=theron_v1_native_scene_tile_lookup_step(
                &g->scene_lookup,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_LOOKUP_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_LOOKUP_RETURN) g->scene_phase=40;
            break;
        }
        case 5: {
            TheronV1NativeSceneTileLookupResult r=theron_v1_native_scene_tile_lookup_step(
                &g->scene_lookup,bus,cpu,&cycles);
            if (r==THERON_NATIVE_TILE_LOOKUP_INVALID) goto fault;
            if (r==THERON_NATIVE_TILE_LOOKUP_RETURN) g->scene_phase=6;
            break;
        }
        default: goto fault;
        }
        if (g->scene_init_active && g->scene_init_subphase==15u &&
            g->scene_command_reference_active &&
            (cpu->pc==0xc14eu || cpu->pc==0xc446u) &&
            cpu->sp==0xf4u && bus->mpr[6]==0x6eu) {
            static const uint8_t frame[]={
                0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40
            };
            for (unsigned i=0;i<sizeof frame;i++) {
                uint8_t v;
                if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21f5u+i),&v) ||
                    v!=frame[i]) goto fault;
            }
            /* The command branch has returned to the initializer's body. */
            g->scene_phase=0;
            g->scene_command_reference_active=false;
            g->scene_init_subphase=0;
        }
        if (!cycles || cycles>max_cycles) goto fault;
        g->previous_p=p;
        g->scene_prelude_remaining=cycles*ratio;
        uint64_t used=0;
        TheronV1HostAudioClockResult clock=theron_v1_host_audio_clock_advance(
            t->audio,g->scene_prelude_remaining,budget,&used);
        g->scene_prelude_remaining-=used;
        if (clock==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (clock!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->scene_prelude_enabled && (g->scene_prelude_active || cpu->pc==0xa097u)) {
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        /* TAI is the longest instruction in the authenticated fragment. */
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,53u*ratio,budget))
            goto fault;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (theron_v1_adpcm_schedule_advance(&probe,53u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t p=cpu->p;
        unsigned cycles=0;
        TheronV1NativeScenePreludeResult r=theron_v1_native_scene_prelude_step(
            &g->scene_prelude_source,&t->host->bus,cpu,&cycles);
        if (r==THERON_NATIVE_SCENE_PRELUDE_INVALID || !cycles || cycles>53u) goto fault;
        g->scene_prelude_active=true;
        g->scene_prelude_call=r==THERON_NATIVE_SCENE_PRELUDE_CALL;
        if (g->scene_prelude_call && g->scene_chain_enabled) {
            g->scene_prelude_call=false; g->scene_prelude_active=false; g->scene_phase=1;
        }
        g->previous_p=p;
        g->scene_prelude_remaining=cycles*ratio;
        uint64_t used=0;
        TheronV1HostAudioClockResult clock=theron_v1_host_audio_clock_advance(
            t->audio,g->scene_prelude_remaining,budget,&used);
        g->scene_prelude_remaining-=used;
        if (clock==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (clock!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->colors_active) {
        int result=colors_wait_step(g,speed,budget);
        if (result<0) goto fault;
        return result ? THERON_NATIVE_GAME_TIMED_FRAME : THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (g->command_helper_active &&
        theron_v1_native_game_command_helper_owns(&t->host->bus,cpu->pc,
            g->direction_source.jp)) {
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        uint64_t maximum=209u*ratio;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,maximum,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,maximum)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        if (!theron_v1_native_game_command_helper_step(&t->host->bus,cpu,
                g->direction_source.jp,&cycles) || !cycles || cycles>209u) goto fault;
        if (cpu->pc==0xcd8bu) g->command_helper_active=false;
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    /* These source-qualified main-loop instructions are independent of
     * the IRQ direction owner. Never infer a call or movement from input.
     * An actual predecessor must have left the live PC and MPRs here. */
    if (g->direction_enabled &&
        theron_v1_native_game_command_owns(&t->host->bus,cpu->pc)) {
        uint64_t ratio=speed==THERON_CPU_CLOCK_HIGH?3u:12u;
        /* Bank $6E's post-draw branch gate takes at most four cycles.
         * The same logical PCs in bank $69 belong to the far-call owner. */
        bool pose_gate=t->host->bus.mpr[6]==0x6eu &&
            (cpu->pc==0xc1f4u || cpu->pc==0xc1f6u ||
             cpu->pc==0xc1f8u || cpu->pc==0xc1fau);
        uint64_t maximum=(pose_gate?4u:29u)*ratio;
        TheronV1AdpcmSchedule probe=*t->audio->audio;
        if (!theron_v1_host_line_clock_can_advance(t->audio->line,maximum,budget) ||
            theron_v1_adpcm_schedule_advance(&probe,maximum)!=THERON_V1_ADPCM_ADVANCE_OK)
            goto fault;
        uint8_t previous=cpu->p;
        unsigned cycles=0;
        uint16_t at=cpu->pc;
        if (at==0xc1fcu) {
            if (!scene_pose_commit_tii_begin(g,speed)) goto fault;
            return THERON_NATIVE_GAME_TIMED_STEP;
        }
        /* This block is entered only after the qualified tile return. */
        if (at>=0xc242u && at<=0xc258u) goto fault;
        if (at==0xc23fu && (!g->scene_chain_enabled ||
            t->host->bus.mpr[1]!=0xf8u || t->host->bus.mpr[2]!=0x68u ||
            t->host->bus.mpr[6]!=0x6eu ||
            g->scene_gate.gate_pc!=(g->direction_source.jp?0x50f1u:0x50f6u)))
            goto fault;
        if (at==0xcd87u && t->host->bus.mpr[2]!=0x68u) goto fault;
        if ((at==0xcadau || at==0xcadcu || at==0xcadeu ||
             (at>=0xcae1u && at<0xcb46u) || (at>=0xcbaau && at<0xcbdfu) ||
             (at>=0xcbe1u && at<0xcbebu)) &&
            (!g->scene_chain_enabled || !g->scene_reference_enabled ||
             cpu->sp!=0xe6u || !theron_v1_native_game_command_slot_frame(
                &t->host->bus,g->direction_source.jp))) goto fault;
        if (at==0xcad7u && (!g->scene_chain_enabled || !g->scene_reference_enabled ||
            cpu->sp!=0xe6u || !theron_v1_native_game_command_slot_frame(
                &t->host->bus,g->direction_source.jp))) goto fault;
        if (at==(g->direction_source.jp?0x5d91u:0x5d93u) &&
            (!g->scene_init_enabled || g->pose_far.phase ||
             g->scene_init_source.wrapper_pc!=(g->direction_source.jp?0x45ddu:0x45e3u)))
            goto fault;
        if (at==(g->direction_source.jp?0x51c7u:0x51ccu) &&
            (!g->scene_subcalls_enabled || g->scene_index_builder_active ||
             g->scene_tile_helper.builder_pc!=(g->direction_source.jp?0x5142u:0x5147u)))
            goto fault;
        bool stepped;
        if (g->direction_source.jp && at>=0x51c5u && at<=0x51ceu)
            stepped=theron_v1_lift_index_child_step(&t->host->bus,cpu,&cycles);
        else
            stepped=theron_v1_native_game_command_step(&t->host->bus,cpu,
                g->direction_source.jp,&cycles);
        if (!stepped || !cycles || cycles>29u) goto fault;
        if (at==0xcae3u || at==0xcaf7u || at==0xcbacu || at==0xcb32u || at==0xcbc4u || at==0xcbd2u) {
            g->scene_nested_return_pc=at==0xcae3u?0xcae6u:
                at==0xcaf7u?0xcafau:at==0xcbacu?0xcbafu:
                at==0xcb32u?0xcb35u:at==0xcbc4u?0xcbc7u:0xcbd5u;
            g->scene_phase=38;
        }
        if (at==0xcb11u) {
            g->scene_command_lookup_active=true;
            g->scene_phase=39;
        }
        if (at==0xcadeu) {
            g->scene_command_ground_active=true;
            g->scene_phase=36;
        }
        if (at==(g->direction_source.jp?0x51c7u:0x51ccu)) {
            if (cpu->pc!=g->scene_tile_helper.builder_pc) goto fault;
            g->scene_index_builder_active=true;
            g->scene_index_builder_sp=cpu->sp;
        }
        if (at==(g->direction_source.jp?0x5d91u:0x5d93u)) {
            if (cpu->pc!=(g->direction_source.jp?0x45ddu:0x45e3u)) goto fault;
            if (!theron_v1_native_pose_far_begin(&t->host->bus,cpu,
                    g->direction_source.jp,&g->pose_far)) goto fault;
        }
        if (at==0xc2d5u || at==(g->direction_source.jp?0x5d62u:0x5d64u)) {
            if (!theron_v1_native_pose_far_begin(&t->host->bus,cpu,
                    g->direction_source.jp,&g->pose_far)) goto fault;
        }
        if (at==0xc23fu) {
            if (cpu->pc!=g->scene_gate.gate_pc) goto fault;
            g->scene_phase=64;
        }
        if (at==0xcd87u) g->command_helper_active=true;
        if (at==0xcad7u) {
            g->scene_command_square_active=true;
            g->scene_phase=36;
        }
        g->previous_p=previous;
        t->pending_master=cycles*ratio;
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    uint8_t p=cpu->p;
    TheronV1ColdStage2TimedResult r=theron_v1_cold_stage2_timed_step(t,speed,budget);
    if (r==THERON_STAGE2_TIMED_STEP || r==THERON_STAGE2_TIMED_SERVICE ||
        r==THERON_STAGE2_TIMED_FRAME) g->previous_p=p;
    if (r==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
    if (r==THERON_STAGE2_TIMED_SERVICE) {
        g->service_pending=true; return THERON_NATIVE_GAME_TIMED_SERVICE;
    }
    if (r==THERON_STAGE2_TIMED_STEP) return THERON_NATIVE_GAME_TIMED_STEP;
    if (r==THERON_STAGE2_TIMED_UNSUPPORTED || r==THERON_STAGE2_TIMED_HANDOFF ||
        r==THERON_STAGE2_TIMED_CD_HARDWARE) return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
fault:
    g->faulted=true;
    return THERON_NATIVE_GAME_TIMED_FAILED;
}
