#ifndef THERON_V1_SELECTED_RECT_ADDRESS_H
#define THERON_V1_SELECTED_RECT_ADDRESS_H
#include "theron_v1_selected_bitmap_prefix.h"
typedef struct {
    uint8_t arithmetic[26], helper[65], caller[21], draw[8], table[257];
    uint32_t tag;
    bool jp;
} TheronV1SelectedRectAddressSource;
bool theron_v1_selected_rect_address_read(const uint8_t *,size_t,const char *,
    TheronV1SelectedRectAddressSource *);
/* One instruction, including the complete TII. Starts at $B946/$B9C9;
 * ends after the BSR to the pixel writer. The caller owns clock and IRQ. */
bool theron_v1_selected_rect_address_step(const TheronV1SelectedRectAddressSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
