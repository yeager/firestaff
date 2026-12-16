#include "theron_v1_text_copy.h"

#include <string.h>

static bool overlaps(const void *a, size_t na, const void *b, size_t nb)
{
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    return x <= y ? y - x < na : x - y < nb;
}

bool theron_v1_text_copy(const uint8_t *source, size_t source_size,
    uint8_t *destination, size_t destination_size, uint8_t initial_x,
    uint8_t newline_byte, uint8_t bb, uint8_t newline_count,
    TheronV1TextCopyResult *result)
{
    uint8_t scratch[THERON_V1_TEXT_COPY_DEST_BYTES], visited[256] = {0};
    uint8_t x = initial_x, y = 0;
    if (!source || !destination || !result || !source_size || source_size > 256u ||
        destination_size < sizeof scratch ||
        overlaps(source, source_size, destination, destination_size) ||
        overlaps(source, source_size, result, sizeof *result) ||
        overlaps(destination, destination_size, result, sizeof *result))
        return false;
    memcpy(scratch, destination, sizeof scratch);
    for (;;) {
        if (y >= source_size || visited[y]) return false;
        visited[y] = 1;
        uint8_t byte = source[y];
        if (!byte) {
            /* $2876 lies inside the addressable destination window.
             * The counter is supplied separately, so reject aliasing it. */
            if (x == 0x82u || x == 0x83u || x == 0x84u) return false;
            uint8_t terminator = bb ? 0u : 0x81u;
            if (scratch[x] != newline_byte) ++newline_count;
            scratch[1u + x] = terminator;
            scratch[2u + x] = terminator;
            memcpy(destination, scratch, sizeof scratch);
            *result = (TheronV1TextCopyResult){x, newline_count, scratch[x], terminator};
            return true;
        }
        ++y;
        if (byte & 0x80u) {
            if (x == 0x83u) return false;
            scratch[1u + x] = byte;
            ++x;
            if (y >= source_size) return false;
            byte = source[y];
            ++y;
        } else if (byte == 0x0au) {
            ++newline_count;
            byte = newline_byte;
        }
        if (x == 0x83u) return false;
        scratch[1u + x] = byte;
        ++x;
    }
}
