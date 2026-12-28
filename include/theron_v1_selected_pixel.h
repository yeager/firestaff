#ifndef THERON_V1_SELECTED_PIXEL_H
#define THERON_V1_SELECTED_PIXEL_H
#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_native_loaded_entry.h"
typedef struct {
    uint8_t prefix[44],mask[69];
    uint32_t tag;
    bool jp;
} TheronV1SelectedPixelSource;
uint16_t theron_v1_selected_pixel_low_jp_threshold_caller(TheronV1SceneColdMappedBus *b);
unsigned theron_v1_selected_pixel_low_jp_draw_shift(TheronV1SceneColdMappedBus *);
bool theron_v1_selected_pixel_read(const uint8_t *,size_t,const char *,
    TheronV1SelectedPixelSource *);
/* One HuC6280 instruction at $B9A1..$B9CC or $BA05..$BA49
 * (regional addresses differ by $83). Block moves use the transfer owner
 * below. The caller owns timing and IRQ arbitration. $B9CD/$B9F0 are explicit handoffs. */
bool theron_v1_selected_pixel_step(const TheronV1SelectedPixelSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Begin the live VDC TII/TAI. The bridge owns clocking and defers IRQs
 * until the transfer has completed, including across host frames. */
bool theron_v1_selected_pixel_transfer_begin(TheronV1NativeLoadedTia *,
    const TheronV1SelectedPixelSource *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned master_per_cycle);
bool theron_v1_selected_pixel_low_jp_scene_outer(TheronV1SceneColdMappedBus *);
uint16_t theron_v1_selected_pixel_low_jp_direct_caller(TheronV1SceneColdMappedBus *);
#endif
