#ifndef THERON_V1_SCENE_CASE1_VDC_H
#define THERON_V1_SCENE_CASE1_VDC_H

#include "theron_v1_scene_case1.h"
#include "theron_v1_vdc_device.h"
#include <stddef.h>

/* Execute the bounded first A=1 dispatch using the caller's $4842 table.
 * Entries are eight source bytes each. Invalid input leaves the device
 * unchanged. The caller owns stage selection and VDC timing. */
bool theron_v1_scene_case1_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t flags, uint16_t bounds, uint8_t stage, uint8_t stage_capacity,
                                uint8_t selected_champion,
    const uint8_t (*surfaces)[8], size_t surface_count);

#endif
