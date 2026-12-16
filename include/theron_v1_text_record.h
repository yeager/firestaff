#ifndef THERON_V1_TEXT_RECORD_H
#define THERON_V1_TEXT_RECORD_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t source_address;
    bool bit0;
} TheronV1TextRecordSource;

/* $5353/$535A and $DAA5 resolve a type-2 record's packed field.
 * The caller resolves the record and maps source bank $0D.
 * Only bytes 2 and 3 of the record are read. */
bool theron_v1_text_record_source(const uint8_t record[4],
                                   TheronV1TextRecordSource *source);

#endif
