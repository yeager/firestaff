#ifndef THERON_V1_OUTLINE_DRAW_H
#define THERON_V1_OUTLINE_DRAW_H

#include "theron_v1_rect_draw.h"

/* One $BA4A record is x1, x2, y1, y2. The caller handles the $FF terminator
 * and supplies the color in the low four bits. This bounded implementation
 * accepts ordered, nonzero-height records only. */
bool theron_v1_outline_draw(uint16_t *vram, size_t word_count,
                            const TheronV1RectSurface *surface, uint8_t color,
                            const uint8_t record[4]);

#endif
