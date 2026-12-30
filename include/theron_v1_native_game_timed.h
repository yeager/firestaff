#ifndef THERON_V1_NATIVE_GAME_TIMED_H
#define THERON_V1_NATIVE_GAME_TIMED_H
#include "theron_v1_cold_stage2_timed.h"
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_reset_irq.h"
#include "theron_v1_native_game_raster.h"
#include "theron_v1_native_game_palette.h"
#include "theron_v1_native_game_display_call.h"
#include "theron_v1_native_game_sprite.h"
#include "theron_v1_native_game_display_tail.h"
#include "theron_v1_native_game_irq_return.h"
#include "theron_v1_host_pad_irq.h"
#include "theron_v1_host_irq_tail.h"
#include "theron_v1_native_pad_irq.h"
#include "theron_v1_native_game_map.h"
#include "theron_v1_native_game_direction.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_scene_prelude.h"
#include "theron_v1_native_scene_main_gate.h"
#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_native_scene_a000.h"
#include "theron_v1_native_scene_a000_return.h"
#include "theron_v1_native_scene_camera.h"
#include "theron_v1_native_scene_tile_gate.h"
#include "theron_v1_native_scene_tile_lookup.h"
#include "theron_v1_native_scene_flag_map.h"
#include "theron_v1_native_scene_far_call.h"
#include "theron_v1_native_scene_clip_entry.h"
#include "theron_v1_native_scene_clip_mapper.h"
#include "theron_v1_native_scene_clip_descriptor.h"
#include "theron_v1_native_scene_clip_bounds.h"
#include "theron_v1_native_scene_draw_prefix.h"
#include "theron_v1_native_scene_clip_finish.h"
#include "theron_v1_native_scene_bitmap_setup.h"
#include "theron_v1_native_scene_tile_entry.h"
#include "theron_v1_native_scene_tile_planes.h"
#include "theron_v1_native_scene_tile_address.h"
#include "theron_v1_native_scene_vdc_kernel.h"
#include "theron_v1_native_scene_tile_cursor.h"
#include "theron_v1_native_scene_row_call.h"
#include "theron_v1_native_scene_subentry.h"
#include "theron_v1_native_scene_subwrap.h"
#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_native_scene_reference.h"
#include "theron_v1_native_scene_row_resume.h"

/* The sampler observes live interrupt sources and the supplied preceding P.
 * It must not advance clocks or mutate the CPU. */
typedef bool (*TheronV1NativeGameIrqSample)(void *,uint8_t,TheronV1CpuIrqSample *);

typedef struct {
    TheronV1ColdStage2Timed *timed;
    TheronV1NativeGameIrqSample sample;
    void *context;
    TheronV1NativeResetIrqEntry irq;
    TheronV1NativeGameRasterSource raster_source;
    TheronV1NativeGameRaster raster;
    TheronV1NativeGamePaletteSource palette_source;
    TheronV1NativeGamePalette palette;
    TheronV1NativeGameDisplaySource display_source;
    TheronV1NativeGameDisplayCall display_call;
    TheronV1NativeGameSpriteSource sprite_source;
    TheronV1NativeGameSprite sprite;
    TheronV1NativeGameDisplayTailSource display_tail_source;
    TheronV1NativeGameDisplayTail display_tail;
    TheronV1NativeGameIrqReturnSource irq_return_source;
    TheronV1NativeGameIrqReturn irq_return;
    TheronV1NativeJoypadSource joy_source;
    TheronV1NativeGameMap map;
    TheronV1NativeGameDirection direction;
    TheronV1NativeGameDirectionSource direction_source;
    TheronV1NativePoseFar pose_far, pose_nested_far;
    TheronV1StartupFarSource loaded_far_source;
    TheronV1StartupFarEntry loaded_far;
    unsigned loaded_callee; /* 1: $CF02, 2: $CDE0, 3: return, 4: caller */
    bool scene_index_builder_active;
    uint8_t scene_index_builder_sp;
    bool direction_enabled,command_helper_active,scene_command_square_active,
        scene_command_ground_active,scene_command_lookup_active,scene_command_reference_active;
    TheronV1NativeSceneMainSource scene_main_source;
    TheronV1NativeMainInitSource scene_init_source;
    TheronV1NativeMainInit scene_init;
    uint16_t scene_init_outer_pc;
    uint8_t scene_init_outer_sp,scene_init_nested_sp,scene_init_subphase;
    uint16_t scene_init_nested_pc;
    bool scene_init_enabled,scene_init_active;
    uint16_t scene_main_resume_pc;
    uint8_t scene_main_resume_sp;
    bool scene_main_enabled,scene_main_active,scene_main_waiting;
    /* RAM-to-RAM outline TII; remains active across host frames. */
    TheronV1NativeLoadedTia scene_tii;
    TheronV1NativeScenePreludeSource scene_prelude_source;
    uint64_t scene_prelude_remaining;
    bool scene_prelude_enabled,scene_prelude_active,scene_prelude_call;
    TheronV1NativeSceneA000Source scene_a000;
    TheronV1NativeSceneA000ReturnSource scene_return;
    TheronV1NativeSceneFlagMapSource scene_flag_map;
    TheronV1NativeSceneFarCallSource scene_far;
    TheronV1NativeSceneClipEntrySource scene_clip;
    TheronV1NativeSceneClipMapperSource scene_clip_mapper;
    TheronV1NativeSceneClipDescriptorSource scene_clip_descriptor;
    TheronV1NativeSceneClipBoundsSource scene_clip_bounds;
    TheronV1NativeSceneDrawPrefixSource scene_draw_prefix;
    TheronV1NativeSceneClipFinishSource scene_clip_finish;
    TheronV1NativeSceneBitmapSetupSource scene_bitmap_setup;
    TheronV1NativeSceneTileEntrySource scene_tile_entry;
    TheronV1NativeSceneTilePlanesSource scene_tile_planes;
    TheronV1NativeSceneTileAddressSource scene_tile_address;
    TheronV1NativeSceneVdcKernelSource scene_vdc_kernel;
    TheronV1NativeSceneTileCursorSource scene_tile_cursor;
    bool scene_clip_chain_enabled,scene_bitmap_chain_enabled,scene_tile_planes_enabled;
    bool scene_tile_render_enabled,scene_row_call_enabled,scene_row_resume_enabled,scene_far_sequence_enabled;
    TheronV1NativeSceneRowCallSource scene_row_call;
    TheronV1NativeSceneSubentrySource scene_subentry;
    bool scene_subentry_enabled,scene_subwrap_enabled;
    TheronV1NativeSceneSubbodySource scene_subbody;
    TheronV1NativeSceneSubwrapSource scene_subwrap;
    TheronV1NativeSceneTileHelperSource scene_tile_helper;
    bool scene_subcalls_enabled,scene_reference_enabled,scene_scan_enabled;
    TheronV1NativeSceneReferenceSource scene_reference;
    uint16_t scene_nested_return_pc;
    TheronV1NativeSceneRowResumeSource scene_row_resume;
    uint8_t scene_far_return_sp;
    TheronV1NativeSceneCameraSource scene_camera;
    TheronV1NativeSceneTileGateSource scene_gate;
    TheronV1NativeSceneTileLookupSource scene_lookup;
    unsigned scene_phase;
    bool scene_chain_enabled,scene_tail_enabled,scene_setup_enabled,scene_far_enabled;
    uint64_t joy_remaining;
    bool joy_enabled,joy_active,joy_boundary;
    uint64_t pad_remaining;
    uint16_t pad_pc;
    TheronV1CpuClockSpeed pad_speed;
    bool pad_enabled,pad_active,pad_boundary;
    TheronV1ColdCpu colors_entry;
    uint64_t colors_remaining;
    bool colors_enabled,colors_active;
    uint64_t game_irq_remaining;
    uint16_t game_irq_base;
    unsigned game_irq_end;
    uint8_t previous_p;
    bool bound,service_pending,faulted,raster_enabled,palette_enabled,palette_done,display_enabled,display_done,display_tail_enabled,irq_return_enabled;
    /* Post-save CD entry, fade and PSG handoff phases. */
    unsigned save_boot_phase;
} TheronV1NativeGameTimed;

typedef enum {
    THERON_NATIVE_GAME_TIMED_FAILED=-1,
    THERON_NATIVE_GAME_TIMED_UNSUPPORTED=-2,
    THERON_NATIVE_GAME_TIMED_STEP=0,
    THERON_NATIVE_GAME_TIMED_FRAME,
    THERON_NATIVE_GAME_TIMED_SERVICE,
    THERON_NATIVE_GAME_TIMED_IRQ_OTHER,
    THERON_NATIVE_GAME_TIMED_IRQ_HANDLER,
    THERON_NATIVE_GAME_TIMED_SCENE_CALL,
    THERON_NATIVE_GAME_TIMED_MAIN_CALL
} TheronV1NativeGameTimedResult;

/* Borrow the live stage-two owner. The caller supplies the last instruction's
 * preceding P, including at a fresh ABI entry. The caller owns service
 * execution and unsupported IRQ handlers. No concurrent CPU/clock execution. */
/* Opt in at the game-owned $4050 (MPR2=$68). Requires the scene prelude
 * owner. MAIN_CALL leaves the actual JSR frame and target PC live for the
 * caller to execute. The $A097 call passes directly to the scene owner. */
bool theron_v1_native_game_timed_enable_scene_main(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneMainSource *);
/* Execute the $411F main initializer and its supported callees in the live
 * timed owner. Unimplemented far callees remain explicit MAIN_CALL boundaries. */
bool theron_v1_native_game_timed_enable_scene_init(TheronV1NativeGameTimed *,
    const TheronV1NativeMainInitSource *);
/* After executing the external subroutine and its RTS with real clocks,
 * verify the restored PC/SP. Supply P from before the last instruction for
 * the next IRQ sample. No service is executed by this function. */
bool theron_v1_native_game_timed_scene_main_resume(TheronV1NativeGameTimed *,
    uint8_t previous_p);
/* Transfer a drained, externally executed live game to $4050. The caller
 * supplies P from before the last instruction for IRQ sampling. */
bool theron_v1_native_game_timed_scene_main_handoff(TheronV1NativeGameTimed *,
    uint8_t previous_p);

bool theron_v1_native_game_timed_bind(TheronV1NativeGameTimed *,
    TheronV1ColdStage2Timed *,TheronV1NativeGameIrqSample,void *,uint8_t previous_p);
/* Opt in to $A097 and its MPR helper. The timed owner samples IRQs
 * between instructions and stops before the first $A000 callee. */
bool theron_v1_native_game_timed_enable_scene_prelude(TheronV1NativeGameTimed *,
    const TheronV1NativeScenePreludeSource *);
/* Continue the prelude through the first A000 camera and tile lookup.
 * SCENE_CALL then leaves the $A013 continuation unexecuted. */
bool theron_v1_native_game_timed_enable_scene_chain(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneA000Source *,const TheronV1NativeSceneCameraSource *,
    const TheronV1NativeSceneTileGateSource *,const TheronV1NativeSceneTileLookupSource *);
/* Continue all thirteen A000 calls through their inline return helper and
 * the scene setup tail. SCENE_CALL leaves the $A1BE mapper JSR pending. */
bool theron_v1_native_game_timed_enable_scene_tail(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneA000ReturnSource *);
/* Continue the scene setup through its flag and MPR6 helpers. SCENE_CALL
 * then leaves the $A1D1 far-call instruction pending. */
bool theron_v1_native_game_timed_enable_scene_setup(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneFlagMapSource *);
/* Continue $A1D1 through $C1DF and the $C39E/$C200 prefix.
 * Without the clip chain, SCENE_CALL leaves $C240 unexecuted.
 * With it, the next external boundary is the $C515 draw, if requested.
 * Resume after the actual external RTS using scene_far_resume. */
bool theron_v1_native_game_timed_enable_scene_far(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneFarCallSource *,const TheronV1NativeSceneClipEntrySource *);
/* Continue the live $C240 mapper, descriptor and clip routines through
 * their actual RTS to $C1E5. The remaining $C515 rendering call is external. */
bool theron_v1_native_game_timed_enable_scene_clip_chain(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneClipMapperSource *,
    const TheronV1NativeSceneClipDescriptorSource *,
    const TheronV1NativeSceneClipBoundsSource *,
    const TheronV1NativeSceneDrawPrefixSource *,
    const TheronV1NativeSceneClipFinishSource *);
/* Continue $C515 through $C522 and the tile entry. SCENE_CALL then
 * exposes the live $C612 empty or $C64D planes boundary. The external
 * owner must complete the original routine through its RTS before resume. */
bool theron_v1_native_game_timed_enable_scene_bitmap_chain(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneBitmapSetupSource *,const TheronV1NativeSceneTileEntrySource *);
/* Continue the nonempty tile branch through $C6B2. Empty tiles still
 * hand off at $C612. The remaining plane transfer/return is external. */
bool theron_v1_native_game_timed_enable_scene_tile_planes(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneTilePlanesSource *);
/* Continue the empty or nonempty tile through VDC writes and the cursor
 * RTS. SCENE_CALL leaves $C525 unexecuted for the remaining row loop. */
bool theron_v1_native_game_timed_enable_scene_tile_render(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneTileAddressSource *,const TheronV1NativeSceneVdcKernelSource *,
    const TheronV1NativeSceneTileCursorSource *);
/* Continue the tile cursor through the row callback and next tile.
 * The row return remains a caller boundary. */
bool theron_v1_native_game_timed_enable_scene_row_call(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneRowCallSource *);
/* Continue the live row callback return through the next row or draw RTS. */
bool theron_v1_native_game_timed_enable_scene_row_resume(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneRowResumeSource *);
/* Continue successive authenticated far calls in the regional caller. */
bool theron_v1_native_game_timed_enable_scene_far_sequence(TheronV1NativeGameTimed *);
/* Continue the regional caller into the banked scene subroutine. */
bool theron_v1_native_game_timed_enable_scene_subentry(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneSubentrySource *);
/* Execute $A01B and its regional wrapper until the next live call. */
bool theron_v1_native_game_timed_enable_scene_subwrap(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneSubbodySource *,const TheronV1NativeSceneSubwrapSource *);
/* Continue the wrapper through its live camera and tile helper calls. */
bool theron_v1_native_game_timed_enable_scene_subcalls(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneTileHelperSource *);
/* Continue the tile helper through its live reference, trampoline, bank
 * query and nested lookup, then the bounds gate. The family branch remains
 * an external boundary. */
bool theron_v1_native_game_timed_enable_scene_reference(TheronV1NativeGameTimed *,
    const TheronV1NativeSceneReferenceSource *);
/* Continue the live tile family through its shared scan prefix.
 * The next nested JSR, tile RTS or $5705/$5707 boundary remains external. */
bool theron_v1_native_game_timed_enable_scene_scan_prefix(TheronV1NativeGameTimed *);
/* After completing the external descriptor/clip or draw with its live
 * bus effects and clocks, accept the real RTS to $C1E5 or $C1F4.
 * The saved SP is checked. Supply the P preceding the next IRQ sample. */
bool theron_v1_native_game_timed_scene_far_resume(TheronV1NativeGameTimed *,
    uint8_t previous_p);
/* Opt in to the authenticated regional raster prefix. The timed owner
 * executes it after the game status branch and stops at its JMP/BSR target.
 * The caller owns all work after that boundary and the eventual RTI. */
bool theron_v1_native_game_timed_enable_raster(TheronV1NativeGameTimed *,
    const TheronV1NativeGameRasterSource *);
/* Enable the nonraster JSR, physical pad scan and IRQ tail using
 * source readers for the same original region. The caller owns the next
 * handler or reset boundary after this fragment. */
bool theron_v1_native_game_timed_enable_pad(TheronV1NativeGameTimed *,
    const TheronV1HostPadSource *,const TheronV1HostIrqTailSource *);
/* Continue the zero-gate branch through the source-verified joypad
 * prefix and MPR helper. The caller owns the $D26B/$D279 callee and
 * the subsequent IRQ continuation. */
bool theron_v1_native_game_timed_enable_joypad(TheronV1NativeGameTimed *,
    const TheronV1NativeJoypadSource *);
/* Continue the live direction routine after the joypad JSR. The original
 * caller remains the next explicit boundary after RTS. */
bool theron_v1_native_game_timed_enable_direction(TheronV1NativeGameTimed *,
    const TheronV1NativeGameDirectionSource *);
/* Opt in to the authenticated palette BSR target. The timed owner
 * executes the palette subroutine through RTS and leaves the caller
 * continuation at $42E9 JP/$42EC US. */
bool theron_v1_native_game_timed_enable_palette(TheronV1NativeGameTimed *,
    const TheronV1NativeGamePaletteSource *);
/* Continue the palette return through the live MPR helper and $D6ED
 * game-bank sprite service. The next boundary is the caller's $05 test. */
bool theron_v1_native_game_timed_enable_display(TheronV1NativeGameTimed *,
    const TheronV1NativeGameDisplaySource *,const TheronV1NativeGameSpriteSource *);
/* Continue the sprite return through the $05 display gate and live VDC
 * writes. The pad owner takes over at the following JSR when enabled. */
bool theron_v1_native_game_timed_enable_display_tail(TheronV1NativeGameTimed *,
    const TheronV1NativeGameDisplayTailSource *);
/* Resume the raster IRQ epilogue after the pad/gate return, restoring
 * the live MPRs and hardware IRQ frame through RTI. */
bool theron_v1_native_game_timed_enable_irq_return(TheronV1NativeGameTimed *,
    const TheronV1NativeGameIrqReturnSource *);
/* Run the source-owned $E07B color wait with live IRQ sampling.
 * Other services retain the external ownership contract. */
bool theron_v1_native_game_timed_enable_colors_wait(TheronV1NativeGameTimed *);
/* FRAME requires timed_next_frame before retrying. SERVICE transfers exclusive
 * ownership to the caller until service_resume. IRQ_HANDLER and IRQ_OTHER
 * leave the CPU at the respective boundary. The authenticated game IRQ1
 * prologue executes internally before IRQ_HANDLER, when recognized. A completed IRQ is resumed
 * internally. budget is the maximum scanlines advanced by this call. */
TheronV1NativeGameTimedResult theron_v1_native_game_timed_step(
    TheronV1NativeGameTimed *,TheronV1CpuClockSpeed,uint64_t budget,uint16_t *vector);
/* After the existing timed service owner completes and its clock is drained,
 * supply the preceding P from that service's last instruction. */
bool theron_v1_native_game_timed_service_resume(TheronV1NativeGameTimed *,uint8_t previous_p);
#endif
