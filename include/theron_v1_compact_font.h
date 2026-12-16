#ifndef THERON_V1_COMPACT_FONT_H
#define THERON_V1_COMPACT_FONT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { THERON_V1_COMPACT_FONT_COUNT = 120, THERON_V1_COMPACT_FONT_ROWS = 6 };

typedef struct {
    bool ready;
    uint8_t rows[THERON_V1_COMPACT_FONT_COUNT][THERON_V1_COMPACT_FONT_ROWS];
} TheronV1CompactFont;

/* Retain the proven compact font from a complete authenticated JP/US raw
 * Track 02 or exact JP CUE ISO. Altered images leave the output unchanged. */
bool theron_v1_compact_font_read(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1CompactFont *out);

#endif
