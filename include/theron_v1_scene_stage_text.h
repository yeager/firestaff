#ifndef THERON_V1_SCENE_STAGE_TEXT_H
#define THERON_V1_SCENE_STAGE_TEXT_H

#include "theron_v1_compact_font.h"
#include "theron_v1_vdc_device.h"

/* Execute the compact ASCII text path after $A47D has resolved the
 * $C76B pointer and initialized the cursor. The caller supplies the
 * zero-terminated source text, $93/$94 tile address, $97/$98 stride,
 * $9D/$9E pixel offsets and $09 color. The bounded path uses $A0=6
 * and $2875=0. Text controls and other advances remain caller-owned.
 * The font must come from the same authenticated Track 02 image.
 * Invalid input leaves the device unchanged without VWR notifications. */
bool theron_v1_scene_stage_text_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1CompactFont *font, const uint8_t *text, size_t capacity,
    uint16_t tile_word, uint16_t row_stride, uint8_t x_offset,
    uint8_t y_offset, uint8_t color);

#endif
