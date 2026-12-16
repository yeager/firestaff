#include "theron_v1_bitmap_bank_source.h"
#include "theron_v1_bitmap_upload_source.h"

bool theron_v1_bitmap_upload_banked(uint8_t mpr5, const uint8_t source[32],
                                       uint16_t words[16]) {
    uint8_t table[256];
    if (!source || !words || (mpr5 != 0x69 && mpr5 != 0x71)) return false;
    for (unsigned int i = 0; i < 256; ++i) {
        uint8_t value = (uint8_t)i;
        if (mpr5 == 0x71) {
            value = (uint8_t)(((value & 0x55u) << 1) | ((value >> 1) & 0x55u));
            value = (uint8_t)(((value & 0x33u) << 2) | ((value >> 2) & 0x33u));
            value = (uint8_t)((value << 4) | (value >> 4));
        }
        table[i] = value;
    }
    return theron_v1_bitmap_upload_lookup(source, table, words);
}
