#ifndef THERON_V1_SCENE_INTERVENING_BLIT_H
#define THERON_V1_SCENE_INTERVENING_BLIT_H

#include "theron_v1_scene_intervening.h"
#include "theron_v1_vdc_device.h"

/* Execute the $C85D $B920 rectangle on source surface 8. This handles
 * only the fixed inline command emitted by the intervening planner.
 * Invalid input leaves the device unchanged. VDC read timing and CPU
 * scratch state are outside this bounded pixel-effect bridge. */
bool theron_v1_scene_intervening_blit_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneInterveningCommand *command,
    const uint8_t (*surfaces)[8], size_t surface_count);

#endif
