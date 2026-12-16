#ifndef THERON_V1_SCENE_INTERVENING_DRAW_H
#define THERON_V1_SCENE_INTERVENING_DRAW_H

#include "theron_v1_scene_assets.h"
#include "theron_v1_compact_font.h"

/* Execute the bounded $C81E/$C85D calls after $C710. The caller owns
 * live $2E39 (stage), $2957,X (direction), $2CFB and the VDC state.
 * Assets and font must be from the same authenticated Track 02 image.
 * Only the path where $2CFB,X is zero is supported. No frame publication,
 * palette setup, other stage draws or CPU scratch updates are performed.
 * Failure leaves the device unchanged and emits no VWR notifications. */
bool theron_v1_scene_intervening_draw_to_vdc(
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font, uint8_t stage, uint8_t direction_2957,
    const uint8_t rows_2cfb[16]);

#endif
