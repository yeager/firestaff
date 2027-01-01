#include "fmtowns_free_font.h"
#include "fmtowns_tbios_shim.h"
#include "theron_jp_font.h"
#include <string.h>

int fmtowns_free_font_build(uint8_t *image, size_t size)
{
    unsigned lead, trail;
    if (!image || size != FMTOWNS_FREE_FONT_BYTES) return 0;
    memset(image, 0, size);
    for (lead = 0x81u; lead <= 0x9fu; ++lead) {
        for (trail = 0x40u; trail <= 0xfcu; ++trail) {
            uint8_t rows[32];
            size_t slot;
            if (!theron_jp_font_glyph((uint8_t)lead, (uint8_t)trail, rows) ||
                !fmtowns_tbios_shim_glyph_offset_pc34((uint8_t)lead,
                    (uint8_t)trail, &slot)) continue;
            memcpy(image + slot, rows, sizeof(rows));
        }
    }
    memcpy(image + FMTOWNS_FNT_ANK_OFFSET, fmtowns_free_font_ank,
           sizeof(fmtowns_free_font_ank));
    return 1;
}
