#include "theron_v1_text_record.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    uint8_t record[4] = {0xfe, 0xff, 0, 0};
    TheronV1TextRecordSource result = {0, false};
    for (unsigned packed = 0; packed <= 65535; ++packed) {
        record[2] = (uint8_t)packed;
        record[3] = (uint8_t)(packed / 256u);
        assert(theron_v1_text_record_source(record, &result));
        assert(result.source_address == 0x71d8u + packed / 8u);
        assert(result.bit0 == ((packed % 2u) != 0));
    }
    result.source_address = 0xa55a;
    assert(!theron_v1_text_record_source(NULL, &result));
    assert(result.source_address == 0xa55a);
    assert(!theron_v1_text_record_source(record, NULL));
    puts("PASS: packed text record source");
    return 0;
}
