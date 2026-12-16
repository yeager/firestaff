#ifndef THERON_V1_SCENE_US_MESSAGE_GLYPH_H
#define THERON_V1_SCENE_US_MESSAGE_GLYPH_H
#include "theron_v1_scene_message_layout.h"
#include "theron_v1_scene_surfaces_source.h"
#include "theron_v1_compact_font.h"
#include "theron_v1_vdc_device.h"

typedef struct {
    bool ready;
    uint8_t advance;
} TheronV1SceneUsMessageGlyphSource;

/* Authenticate the US $5E60 -> $A30A/$A319/$A110/$A342 path.
 * JP $5E93 uses BIOS glyphs and is deliberately excluded. */
bool theron_v1_scene_us_message_glyph_source_read(const uint8_t *track,
    size_t size, const char *md5, TheronV1SceneUsMessageGlyphSource *out);

/* Draw an already selected and laid out US message. The caller owns the
 * source selection, $07 surface, $09 color and $2875 mask state. This does
 * not establish that $C2DC or a particular surface is live. Failures leave
 * the device unchanged. The VDC must have one-word increment. */
bool theron_v1_scene_us_message_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneUsMessageGlyphSource *source,
    const TheronV1SceneMessageLayout *layout,
    const TheronV1SceneMessagePlan *plan, const TheronV1CompactFont *font,
    const TheronV1SceneSurfaces *surfaces, unsigned surface_index,
    uint8_t color, bool preserve_mask);
#endif
