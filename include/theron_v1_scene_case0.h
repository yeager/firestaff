#ifndef THERON_V1_SCENE_CASE0_H
#define THERON_V1_SCENE_CASE0_H

#include "theron_v1_vdc_device.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Execute only the $4E2C A=0 branch. The caller owns dispatch and the
 * source $4842 surface table. X selects the stage, and $07 receives X+3.
 * Invalid input leaves the device unchanged. This does not select case 0. */
bool theron_v1_scene_case0_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t stage, uint8_t stage_capacity,
    const uint8_t (*surfaces)[8], size_t surface_count);

#endif
