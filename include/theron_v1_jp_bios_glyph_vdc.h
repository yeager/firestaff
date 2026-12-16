#ifndef THERON_V1_JP_BIOS_GLYPH_VDC_H
#define THERON_V1_JP_BIOS_GLYPH_VDC_H

#include "theron_v1_vdc_device.h"

typedef struct {
    uint8_t left_mask[8], right_mask[8];
    uint32_t tag;
} TheronV1JpBiosGlyphVdcSource;

/* Authenticate the JP $A209–A3FA compositor and its mask tables. */
bool theron_v1_jp_bios_glyph_vdc_read(const uint8_t *,size_t,const char *,
    TheronV1JpBiosGlyphVdcSource *);

/* Execute $A209–A3FA for 16 normalized big-endian glyph rows. The caller
 * owns $93/$94, $97/$98, the pixel offsets, $09 and $2875. Reads and writes
 * tiles in source order, including aliases. Only one-word VDC increments
 * and nonwrapping physical tiles are supported. Invalid input is atomic. */
bool theron_v1_jp_bios_glyph_to_vdc(const TheronV1JpBiosGlyphVdcSource *,
    Theron_V1_VdcDevice *,const uint8_t rows[32],uint8_t x,uint8_t y,
    uint16_t base_word,uint16_t row_stride,uint8_t color,bool preserve);
#endif
