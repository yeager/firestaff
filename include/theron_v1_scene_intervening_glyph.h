#ifndef THERON_V1_SCENE_INTERVENING_GLYPH_H
#define THERON_V1_SCENE_INTERVENING_GLYPH_H

#include "theron_v1_compact_font.h"
#include "theron_v1_scene_intervening.h"
#include "theron_v1_vdc_device.h"

/* Execute one bounded $C81E $5E3A call through the source compact font.
 * The $09=$80, surface 8 path paints a 6x6 glyph with color 8 over 0.
 * VWR writes retain source tile order. The caller owns the source font,
 * surface table, CPU scratch and VDC read/register timing. */
bool theron_v1_scene_intervening_glyph_to_vdc(Theron_V1_VdcDevice *device,
    TheronV1SceneCommandRegion region,
    const TheronV1SceneInterveningCommand *command,
    const TheronV1CompactFont *font, const uint8_t (*surfaces)[8],
    size_t surface_count);

#endif
