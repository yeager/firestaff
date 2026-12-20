#ifndef THERON_V1_STARTUP_C7_PREFIX_H
#define THERON_V1_STARTUP_C7_PREFIX_H
#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_native_loaded_entry.h"
typedef struct {
    uint8_t caller[10], child[12], mapper[10], direct[12], helper[34], post[8], post_mapper[10], post_sprite[0x27], ground[0x1b], ground_body[0x27], ground_map[10], ground_tail[0x1b], ground_band[0x40], ground_rect[8], ground_rect_map[10], ground_after_band[30];
    uint32_t tag;
    bool jp;
} TheronV1StartupC7PrefixSource;
bool theron_v1_startup_c7_prefix_read(const uint8_t *,size_t,const char *,
    TheronV1StartupC7PrefixSource *);
typedef enum {
    THERON_START_C7_INVALID=-1, THERON_START_C7_STEP,
    THERON_START_C7_BITMAP, THERON_START_C7_DIRECT, THERON_START_C7_INLINE, THERON_START_C7_SPRITE,
    THERON_START_C7_POST_BITMAP, THERON_START_C7_POST_GROUND,
    THERON_START_C7_GROUND_CALL, THERON_START_C7_GROUND_BAND_CALL, THERON_START_C7_GROUND_RECT_CALL, THERON_START_C7_GROUND_BITMAP_CALL, THERON_START_C7_GROUND_5D97_CALL, THERON_START_C7_GROUND_RETURN
} TheronV1StartupC7PrefixResult;
/* Begin the source-qualified RAM-to-RAM TII at $BA4A/$BACD. The
 * shared transfer engine owns device clocks and defers IRQs across frames. */
bool theron_v1_startup_c7_transfer_begin(TheronV1NativeLoadedTia *,
    const TheronV1StartupC7PrefixSource *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned master_per_cycle);
/* Execute one instruction. BITMAP and DIRECT retain their JSR frames.
 * INLINE enters the outline and SPRITE enters the selected sprite caller. */
TheronV1StartupC7PrefixResult theron_v1_startup_c7_prefix_step(
    const TheronV1StartupC7PrefixSource *,const TheronV1HostCpuIrqBus *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],unsigned *);
#endif
