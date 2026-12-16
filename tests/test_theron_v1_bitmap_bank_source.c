#include "theron_v1_bitmap_bank_source.h"

#include <assert.h>
#include <stddef.h>

static uint8_t reverse_byte(uint8_t x) {
    uint8_t result = 0;
    for (unsigned int bit = 0; bit < 8; ++bit) {
        result = (uint8_t)((result << 1) | (x & 1u));
        x >>= 1;
    }
    return result;
}

int main(void) {
    uint8_t source[32];
    uint16_t words[16];
    for (unsigned int sample = 0; sample < 256; ++sample) {
        for (unsigned int i = 0; i < 32; ++i)
            source[i] = (uint8_t)(sample + 13u * i);
        for (unsigned int bank = 0; bank < 2; ++bank) {
            assert(theron_v1_bitmap_upload_banked(bank ? 0x71 : 0x69,
                                                  source, words));
            for (unsigned int i = 0; i < 16; ++i) {
                unsigned int base = (i / 8) * 16 + i % 8;
                uint8_t low = source[base], high = source[base + 8];
                if (bank) { low = reverse_byte(low); high = reverse_byte(high); }
                assert(words[i] == (uint16_t)(low | ((unsigned int)high << 8)));
            }
        }
    }
    for (unsigned int i = 0; i < 16; ++i) words[i] = 0x1234;
    for (unsigned int bank = 0; bank < 256; ++bank) {
        if (bank != 0x69 && bank != 0x71)
            assert(!theron_v1_bitmap_upload_banked((uint8_t)bank, source, words));
    }
    assert(!theron_v1_bitmap_upload_banked(0x69, NULL, words));
    assert(!theron_v1_bitmap_upload_banked(0x71, source, NULL));
    for (unsigned int i = 0; i < 16; ++i) assert(words[i] == 0x1234);
    return 0;
}
