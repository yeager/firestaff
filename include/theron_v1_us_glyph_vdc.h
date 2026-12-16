#ifndef THERON_V1_US_GLYPH_VDC_H
#define THERON_V1_US_GLYPH_VDC_H

#include "theron_v1_us_glyph_composite.h"
#include "theron_v1_vdc_device.h"

/* Execute the US glyph tile read/modify/write sequence on the device.
 * The caller owns prepared glyphs, cursor state and VDC timing. $93/$94
 * and $97/$98 supply base_word and row_stride. The VDC must use its
 * one-word increment and every tile must be physically mapped.
 * Invalid input leaves the device unchanged. Aliased tiles are read
 * again after preceding writes. Cursor advance is a separate operation. */
bool theron_v1_us_glyph_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1UsGlyphPrepared *glyph, uint8_t x_offset, uint8_t y_offset,
    uint16_t base_word, uint16_t row_stride, uint8_t color, bool preserve_mask);

#endif
