#ifndef THERON_V1_STARTUP_CF3A_H
#define THERON_V1_STARTUP_CF3A_H
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_native_loaded_entry.h"
/* Bank $6D, following the first object far return. Executes one source
 * instruction up to $CF57 (next far JSR) or the $4622/$4628 return. */
bool theron_v1_startup_cf3a_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Nested $5D50/$5D52 target frame, after the far wrapper. */
bool theron_v1_startup_5d50_frame(TheronV1SceneColdMappedBus *,uint8_t sp,
    unsigned offset,bool jp);
/* US selected direct JSR $DA0E retains a separate inline gateway frame. */
bool theron_v1_startup_5d50_direct_frame(TheronV1SceneColdMappedBus *,uint8_t sp,
    unsigned offset,bool jp);
/* JP selected bitmap dispatch through the MPR5 mapper. */
bool theron_v1_startup_4e3b_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_low_jp_48_bitmap_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_jp_shape_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_jp_shape_direct_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_jp_c100_bitmap_frame(TheronV1SceneColdMappedBus *);
uint16_t theron_v1_startup_jp_c100_bitmap_caller(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_b920_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_b920_begin(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_b920_call(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_b920_inline_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_b920_inline_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_b92a_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_b92a_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da7b_return(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da7b_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da5b_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da34_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da27_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_4f0e_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_4f0e_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_ba4a_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_ba4a_tii(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_ba4a_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_4e2c_pixel_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_4e2c_next_pixel_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_b959_call(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_b8c3_rect_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_b8c3_rect_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_b920_row_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_b920_row_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_b920_row_tii(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_b985_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_b985_tii(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_b985_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* JP $4E2C direct-bank callee through its mapper return. */
bool theron_v1_startup_loaded_row_return(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *,bool,bool);
bool theron_v1_startup_loaded_row_suffix(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *,bool,bool);
bool theron_v1_startup_loaded_row_tii_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool,bool);
bool theron_v1_startup_loaded_row_tii_begin(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned,bool,bool);
bool theron_v1_startup_loaded_row_prefix(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *,bool,bool);
bool theron_v1_startup_loaded_rect_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *,bool,bool);
bool theron_v1_startup_loaded_bitmap_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool,bool);
bool theron_v1_startup_loaded_bitmap_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *,bool,bool);
bool theron_v1_startup_loaded_restore_begin(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned,bool,bool);
bool theron_v1_startup_loaded_5981_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *,bool,bool);
bool theron_v1_startup_loaded_b920_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool,bool);
bool theron_v1_startup_loaded_b920_begin(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned,bool,bool);
bool theron_v1_startup_loaded_b920_call(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *,bool,bool);
bool theron_v1_startup_loaded_4e2c_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *,bool jp,bool alternate);
bool theron_v1_startup_4e2c_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* US $4E31 direct-bank callee, through its mapper return and branch. */
/* US selected bitmap call prefix, through the MPR5 mapper. */
unsigned theron_v1_startup_4e44_outline_shift(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_4e44_outline_pixel_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_4e44_pixel_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_4e44_pixel_call(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_4e44_row_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4e44_row_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_4e44_row_tii(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned ratio);
bool theron_v1_startup_extent_bitmap_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4e44_rect_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4e44_rect_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_bb42_owns(TheronV1SceneColdMappedBus *, const TheronV1ColdCpu *);
bool theron_v1_startup_bb42_step(TheronV1SceneColdMappedBus *, TheronV1ColdCpu *, unsigned *);
bool theron_v1_startup_baf7_owns(TheronV1SceneColdMappedBus *, const TheronV1ColdCpu *);
bool theron_v1_startup_baf7_step(TheronV1SceneColdMappedBus *, TheronV1ColdCpu *, unsigned *);
bool theron_v1_startup_bad9_owns(TheronV1SceneColdMappedBus *, const TheronV1ColdCpu *);
bool theron_v1_startup_bad9_step(TheronV1SceneColdMappedBus *, TheronV1ColdCpu *, unsigned *);
bool theron_v1_startup_4e44_body_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4e44_body_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_4e44_inline_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4e44_inline_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_4e44_bitmap_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4e44_bitmap_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned ratio);
bool theron_v1_startup_4e44_bitmap_call(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_4e44_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_4e31_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_extent_4e31_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_5d50_target_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
bool theron_v1_startup_5d50_resume(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* US bank-$68 jump helper reached from the bank-$70 bitmap tail. */
bool theron_v1_startup_4f30_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4f30_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_4f16_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4f16_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_4eb9_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4eb9_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_4e44_jump_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4e44_jump_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_4e44_post_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_4e44_post_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_4e44_post_tii(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_ba56_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_ba56_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);

bool theron_v1_startup_ba74_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_ba74_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_jp_outline_next_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_jp_post_outline_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_bb4b_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_bb4b_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_bb52_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_bb52_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_bb68_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_bb09_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_bb09_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_bbe0_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_bbe0_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_bc09_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_extent_empty_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_extent_empty_tii(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_bb37_dispatch_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_bb37_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_bb37_tii(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_bb37_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* US selected bitmap caller after $4628 restores bank $6A. */
bool theron_v1_startup_da3a_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* Selected US bitmap dispatch, stopping at its next external handoff. */
bool theron_v1_startup_da90_return(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da9e_tii(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_daac_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da95_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da91_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da6e_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_jp_c100_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_jp_c100_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_us_c100_owns(TheronV1SceneColdMappedBus *, const TheronV1ColdCpu *);
bool theron_v1_startup_us_c100_step(TheronV1SceneColdMappedBus *, TheronV1ColdCpu *,unsigned *);
uint16_t theron_v1_startup_us_c100_bitmap_caller(TheronV1SceneColdMappedBus *);
bool theron_v1_startup_us_c100_outer(TheronV1SceneColdMappedBus *);
/* Restore the low-bank sprite's saved MPR5 and return to the JP
 * outline dispatcher after the inline descriptor. */
bool theron_v1_startup_jp_c100_return_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da7e_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da85_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_da8b_tii(TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_da99_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_bacf_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_startup_bacf_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* Loaded $D9FB/$DA0E inline caller and its initial helper prefix. */
bool theron_v1_startup_loaded_5d50_prefix_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Loaded helper's descending memory transfer. The caller clocks the
 * indivisible instruction and arbitrates IRQ only after DONE. */
bool theron_v1_startup_loaded_slot_tdd_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
bool theron_v1_startup_loaded_5d50_tdd_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned,bool jp);
TheronV1NativeTiaResult theron_v1_startup_loaded_5d50_tdd_step(
    TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,
    TheronV1HostAudioClockBridge *,uint64_t,bool jp);
/* Resume the loaded $D9FB/$DA0E caller after the inline helper. */
bool theron_v1_startup_loaded_5d50_tail_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *,bool jp);
#endif
