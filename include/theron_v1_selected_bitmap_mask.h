#ifndef THERON_V1_SELECTED_BITMAP_MASK_H
#define THERON_V1_SELECTED_BITMAP_MASK_H
#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_native_loaded_entry.h"
/* The selected bitmap's edge masks, VDC setup and IRQ-mask instructions.
 * BSR enters the separately owned BA05/BA88 pixel writer. TII and TIA
 * are admitted through the resumable device-clocked transfer owner. */
bool theron_v1_selected_bitmap_mask_step(const TheronV1SelectedBitmapSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_selected_bitmap_transfer_begin(const TheronV1SelectedBitmapSource *,
    TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,
    unsigned master_per_cycle);
#endif
