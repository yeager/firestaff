#include "theron_v1_bitmap_block_source.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    uint16_t address[2];
    uint8_t bytes[2];
    unsigned count;
    unsigned fail_at;
} PointerReads;

static bool read_pointer(void *context, uint16_t address, uint8_t *value) {
    PointerReads *r = context;
    unsigned i = r->count++;
    assert(i < 2 && address == r->address[i]);
    if (r->fail_at == i + 1u) return false;
    *value = r->bytes[i];
    return true;
}

int main(void) {
    TheronV1BitmapBlockSource result, unchanged;
    /* JP cold capture, $7DEC + $20, bytes from bank $69. */
    PointerReads jp = {{0x7e0c,0x7e0d},{0x00,0x58},0,0};
    assert(theron_v1_bitmap_block_source(0x7dec,0x20,0x02,0x68,
                                        read_pointer,&jp,&result));
    assert(jp.count == 2 && result.source_address == 0xa058 &&
           result.next_y == 0x22 && result.shifted_flags == 1 &&
           result.switch_mpr5 && result.mpr5_bank == 0x72);
    /* The inline branch consumes eight bytes without pointer reads. */
    assert(theron_v1_bitmap_block_source(0x7dec,0x14,0x01,0x68,
                                        NULL,NULL,&result));
    assert(result.source_address == 0x7e00 && result.next_y == 0x1c &&
           result.shifted_flags == 0 && !result.switch_mpr5);
    /* INY wraps independently before the second indexed read. */
    PointerReads wrap = {{0x00fe,0xffff},{0xff,0xff},0,0};
    assert(theron_v1_bitmap_block_source(0xffff,0xff,0xfe,0xf8,
                                        read_pointer,&wrap,&result));
    assert(result.source_address == 0x9ffc && result.next_y == 1 &&
           result.shifted_flags == 0x7f && result.switch_mpr5 &&
           result.mpr5_bank == 5);
    assert(theron_v1_bitmap_block_source(0xfffc,7,0xff,0x68,
                                        NULL,NULL,&result));
    assert(result.source_address == 3 && result.next_y == 15 &&
           result.shifted_flags == 0x7f && !result.switch_mpr5);
    memset(&result,0x55,sizeof(result));
    memcpy(&unchanged,&result,sizeof(result));
    for (unsigned fail = 1; fail <= 2; ++fail) {
        jp.count = 0;
        jp.fail_at = fail;
        assert(!theron_v1_bitmap_block_source(0x7dec,0x20,0,0x68,
                                              read_pointer,&jp,&result));
        assert(jp.count == fail && !memcmp(&result,&unchanged,sizeof(result)));
    }
    assert(!theron_v1_bitmap_block_source(0,0,0,0,NULL,NULL,&result));
    assert(!theron_v1_bitmap_block_source(0,0,1,0,NULL,NULL,NULL));
    assert(!memcmp(&result,&unchanged,sizeof(result)));
    return 0;
}
