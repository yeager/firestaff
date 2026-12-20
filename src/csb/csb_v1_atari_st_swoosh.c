#include "csb_v1_atari_st_swoosh.h"

#include <string.h>

enum { STREAM_START = 0x258, STREAM_END = 0xb5a, EVENT_START = 0xb92 };

/* ST 2.1 SWOOSH.IMG implements ReDMCSB SWSH.C T0901006–T0901009
 * and T0901001–T0901004. Offsets refer to this authenticated executable. */

static int authentic(const uint8_t *source, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;
    if (!source || size != CSB_ST_SWOOSH_BYTES) return 0;
    for (i = 0; i < size; ++i) hash = (hash ^ source[i]) * 16777619u;
    return hash == 0xe0f8e465u;
}

int csb_st_swoosh_decode(const uint8_t *source, size_t size,
                         uint8_t *pixels, size_t capacity)
{
    size_t pos = STREAM_START, out = 0;
    if (!pixels || capacity < CSB_ST_SWOOSH_PIXELS ||
        !authentic(source, size)) return 0;
    while (out < CSB_ST_SWOOSH_PIXELS && pos < STREAM_END) {
        unsigned command = source[pos++], color = command & 15u;
        size_t count;
        if (command < 128u) {
            count = (command >> 4) + 1u;
        } else {
            if (command & 64u) {
                if (pos + 2u > STREAM_END) return 0;
                count = ((size_t)source[pos] << 8) | source[pos + 1u];
                pos += 2u;
            } else {
                if (pos >= STREAM_END) return 0;
                count = source[pos++];
            }
            ++count;
            if (command & 16u) {
                size_t i;
                if (out < 320u || count >= CSB_ST_SWOOSH_PIXELS - out)
                    return 0;
                for (i = 0; i < count; ++i) {
                    pixels[out] = pixels[out - 320u];
                    ++out;
                }
                pixels[out++] = (uint8_t)color;
                continue;
            }
        }
        if (count > CSB_ST_SWOOSH_PIXELS - out) return 0;
        memset(pixels + out, (int)color, count);
        out += count;
    }
    return out == CSB_ST_SWOOSH_PIXELS && pos == STREAM_END;
}

int csb_st_swoosh_event(const uint8_t *source, size_t size, size_t *cursor,
                        int *color_index, uint16_t *value)
{
    size_t pos;
    uint16_t word;
    if (!cursor || !color_index || !value || !authentic(source, size)) return 0;
    pos = EVENT_START + *cursor * 2u;
    if (*cursor > (CSB_ST_SWOOSH_BYTES - EVENT_START - 2u) / 2u ||
        pos + 2u > size) return 0;
    word = (uint16_t)(((unsigned)source[pos] << 8) | source[pos + 1u]);
    if (!word) return 0;
    if (word < 8u) {
        *color_index = -1;
        *value = (uint16_t)(word + 1u);
    } else {
        *color_index = word >> 12;
        *value = word & 0x777u;
    }
    ++*cursor;
    return 1;
}
