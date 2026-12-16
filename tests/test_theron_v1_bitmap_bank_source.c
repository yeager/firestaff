#include "theron_test_bitmap_media.h"
#include <assert.h>

static uint8_t reverse_byte(uint8_t x)
{
    uint8_t result = 0;
    for (unsigned bit = 0; bit < 8; ++bit) {
        result = (uint8_t)((result << 1) | (x & 1u));
        x >>= 1;
    }
    return result;
}

int main(int argc, char **argv)
{
    TheronV1BitmapBankSource banks;
    uint8_t source[32];
    uint16_t words[16];
    load_bitmap_banks(argc,argv,&banks);
    for (unsigned sample = 0; sample < 256; ++sample) {
        assert(banks.tables[0][sample] == sample);
        assert(banks.tables[1][sample] == reverse_byte((uint8_t)sample));
        for (unsigned i = 0; i < 32; ++i)
            source[i] = (uint8_t)(sample + 13u * i);
        for (unsigned bank = 0; bank < 2; ++bank) {
            assert(theron_v1_bitmap_upload_banked(&banks,bank ? 0x71 : 0x69,
                                                   source,words));
            for (unsigned i = 0; i < 16; ++i) {
                unsigned base = (i / 8) * 16 + i % 8;
                uint8_t low = source[base], high = source[base + 8];
                if (bank) { low = reverse_byte(low); high = reverse_byte(high); }
                assert(words[i] == (uint16_t)(low | ((unsigned)high << 8)));
            }
        }
    }
    for (unsigned i = 0; i < 16; ++i) words[i] = 0x1234;
    for (unsigned bank = 0; bank < 256; ++bank)
        if (bank != 0x69 && bank != 0x71)
            assert(!theron_v1_bitmap_upload_banked(&banks,(uint8_t)bank,source,words));
    assert(!theron_v1_bitmap_upload_banked(&banks,0x69,NULL,words));
    assert(!theron_v1_bitmap_upload_banked(&banks,0x71,source,NULL));
    assert(!theron_v1_bitmap_upload_banked(NULL,0x69,source,words));
    for (unsigned i = 0; i < 16; ++i) assert(words[i] == 0x1234);
    return 0;
}
