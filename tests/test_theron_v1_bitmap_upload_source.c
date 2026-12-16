#include "theron_v1_bitmap_upload_source.h"

#include <assert.h>
#include <stddef.h>

int main(void) {
    uint8_t source[32], table[256];
    uint16_t words[16];
    for (unsigned int i = 0; i < 256; ++i)
        table[i] = (uint8_t)(i * 73u + 19u);
    for (unsigned int sample = 0; sample < 256; ++sample) {
        for (unsigned int i = 0; i < 32; ++i)
            source[i] = (uint8_t)(sample + i * 7u);
        assert(theron_v1_bitmap_upload_direct(source, words));
        for (unsigned int i = 0; i < 16; ++i)
            assert(words[i] == (uint16_t)(source[2*i] |
                                 ((unsigned int)source[2*i+1] << 8)));
        assert(theron_v1_bitmap_upload_lookup(source, table, words));
        for (unsigned int half = 0; half < 2; ++half)
            for (unsigned int row = 0; row < 8; ++row)
                assert(words[half*8+row] ==
                       (uint16_t)(table[source[half*16+row]] |
                       ((unsigned int)table[source[half*16+8+row]] << 8)));
    }
    for (unsigned int i = 0; i < 16; ++i) words[i] = 0x1234;
    assert(!theron_v1_bitmap_upload_direct(NULL, words));
    assert(!theron_v1_bitmap_upload_direct(source, NULL));
    assert(!theron_v1_bitmap_upload_lookup(source, NULL, words));
    assert(!theron_v1_bitmap_upload_lookup(NULL, table, words));
    assert(!theron_v1_bitmap_upload_lookup(source, table, NULL));
    for (unsigned int i = 0; i < 16; ++i) assert(words[i] == 0x1234);
    return 0;
}
