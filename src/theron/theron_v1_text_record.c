#include "theron_v1_text_record.h"

bool theron_v1_text_record_source(const uint8_t record[4],
                                   TheronV1TextRecordSource *source)
{
    if (!record || !source) return false;
    const uint16_t packed = (uint16_t)(record[2] | ((uint16_t)record[3] << 8u));
    const TheronV1TextRecordSource result = {
        (uint16_t)(0x71d8u + (packed >> 3u)),
        (packed & 1u) != 0
    };
    *source = result;
    return true;
}
