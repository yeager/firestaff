#ifndef THERON_V1_STARTUP_GLYPH_TARGET_H
#define THERON_V1_STARTUP_GLYPH_TARGET_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_native_loaded_entry.h"
typedef struct { uint32_t tag; bool jp; uint8_t target[15], mapper[10]; } TheronV1GlyphTargetSource;
typedef enum { THERON_GLYPH_TARGET_INVALID=-1, THERON_GLYPH_TARGET_STEP,
               THERON_GLYPH_TARGET_HANDOFF } TheronV1GlyphTargetResult;
bool theron_v1_startup_glyph_target_read(const uint8_t *,size_t,const char *,
                                        TheronV1GlyphTargetSource *);
/* Enter after the authenticated far gateway at $6D:DA2C/DA67. Each call
 * executes one instruction. HANDOFF leaves the real JSR/BSR frame intact.
 * The caller owns device clocks and IRQ sampling between instructions. */
TheronV1GlyphTargetResult theron_v1_startup_glyph_target_step(
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* Begin the US target's $DA89 TIA after its real BSR. The next
 * instruction is the $DA90 TAX handoff. */
bool theron_v1_startup_glyph_tia_begin(TheronV1NativeLoadedTia *,
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,
 const TheronV1ColdCpu *,unsigned master_per_cycle);
/* Execute the US post-TIA caller through the first VDC helper BSR.
 * HANDOFF leaves its real stack frame at $DAAC. */
TheronV1GlyphTargetResult theron_v1_startup_glyph_post_step(
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* Execute the US $DAAC VDC setup and the $DABE CLI. HANDOFF
 * at $DAB7 requires the clocked TAI; $DABF is the next TII boundary. */
TheronV1GlyphTargetResult theron_v1_startup_glyph_vdc_step(
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_glyph_vdc_tai_begin(TheronV1NativeLoadedTia *,
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
/* $DABF starts twenty RAM TII instructions. Begin each transfer with
 * glyph_tile_transfer_begin and advance it with the shared clocked owner.
 * At $DB4B use glyph_tile_step for the VDC write setup, $DB56 TIA,
 * CLI/RTS and $DAA1 BSR. The final handoff is $DAA3. */
bool theron_v1_startup_glyph_tile_transfer_begin(TheronV1NativeLoadedTia *,
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
TheronV1GlyphTargetResult theron_v1_startup_glyph_tile_step(
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* $DAA3 adjusts the coordinates after the second BSR. The HANDOFF
 * at $DAAC retains the second helper frame. */
TheronV1GlyphTargetResult theron_v1_startup_glyph_adjust_step(
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* After the third fall-through body, RTS returns to $DA6E. This
 * owner executes the column counter and branch through the next row or exit. */
TheronV1GlyphTargetResult theron_v1_startup_glyph_loop_step(
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* $DA69/$DA6B/$DA74 own the row/column prologue and final RTS.
 * HANDOFF at $DA89 starts the clocked TIA; $4628 returns to the far gateway. */
TheronV1GlyphTargetResult theron_v1_startup_glyph_row_step(
 const TheronV1GlyphTargetSource *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
