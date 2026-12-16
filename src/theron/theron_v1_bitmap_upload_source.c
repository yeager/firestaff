#include "theron_v1_bitmap_upload_source.h"

#include <string.h>

bool theron_v1_bitmap_upload_direct(const uint8_t source[32],
                                     uint16_t words[16]) {
    uint16_t decoded[16];
    if (!source || !words) return false;
    for (unsigned int i = 0; i < 16; ++i) {
        decoded[i] = (uint16_t)(source[2 * i] |
                                ((uint16_t)source[2 * i + 1] << 8));
    }
    memcpy(words, decoded, sizeof(decoded));
    return true;
}

bool theron_v1_bitmap_upload_lookup(const uint8_t source[32],
                                     const uint8_t table[256],
                                     uint16_t words[16]) {
    uint16_t decoded[16];
    if (!source || !table || !words) return false;
    for (unsigned int i = 0; i < 16; ++i) {
        unsigned int base = (i / 8) * 16 + i % 8;
        decoded[i] = (uint16_t)(table[source[base]] |
                                ((uint16_t)table[source[base + 8]] << 8));
    }
    memcpy(words, decoded, sizeof(decoded));
    return true;
}
