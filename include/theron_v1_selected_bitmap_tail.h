#ifndef THERON_V1_SELECTED_BITMAP_TAIL_H
#define THERON_V1_SELECTED_BITMAP_TAIL_H
#include "theron_v1_selected_rect_address.h"
#include "theron_v1_native_loaded_entry.h"
bool theron_v1_selected_bitmap_tail_owns(const TheronV1SelectedBitmapSource *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
bool theron_v1_selected_bitmap_tail_step(const TheronV1SelectedRectAddressSource *,
    const TheronV1SelectedBitmapSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_selected_bitmap_glyph_tii_begin(
    const TheronV1SelectedBitmapSource *,TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned master_per_cycle);
bool theron_v1_selected_bitmap_zero_begin(const TheronV1SelectedBitmapSource *,
    TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned master_per_cycle);
#endif
