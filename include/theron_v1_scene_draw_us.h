#ifndef THERON_V1_SCENE_DRAW_US_H
#define THERON_V1_SCENE_DRAW_US_H

#include "theron_v1_scene_draw_record.h"
#include "theron_v1_scene_us_message_glyph.h"

typedef struct {
    TheronV1SceneUsMessageGlyphSource glyph;
    TheronV1CompactFont font;
    uint8_t surface_0c[8];
    uint32_t tag;
} TheronV1SceneDrawUsSource;

/* Authenticate the US $5E60 -> $71:A30A/$A319 renderer and compact font.
 * JP requires the separate BIOS font path and is not accepted. */
bool theron_v1_scene_draw_us_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDrawUsSource *);

typedef struct {
    /* Live X/Y at $71:A30A, after the wrapper's setup. */
    uint8_t x,y,mask_2875;
} TheronV1SceneDrawUsLive;

/* Render a prepared ordinary $5E60 record on surface $0C with $09=$80.
 * The caller establishes the live $A30A entry and supplies the actual
 * $27F3 scratch, live surface entry and mask. Only printable single-line
 * US glyphs and nonwrapping physical tiles are supported. The source
 * surface entry must still match the authenticated initial data.
 * This applies VDC word effects through the existing glyph renderer.
 * CPU scratch, wrapper saves/restores, timing and calls remain caller-owned.
 * Invalid input leaves the device unchanged. */
bool theron_v1_scene_draw_us_to_vdc(
    const TheronV1SceneDrawUsSource *,const TheronV1SceneDrawRecordResult *,
    const uint8_t *scratch,size_t scratch_size,const uint8_t *live_surface_0c,
    size_t surface_size,const TheronV1SceneDrawUsLive *,Theron_V1_VdcDevice *);

#endif
