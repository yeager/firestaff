#ifndef THERON_V1_BITMAP_BANK_SOURCE_H
#define THERON_V1_BITMAP_BANK_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

/* Decode the $C957/$C96D upload using the two source-verified $A000
 * tables observed with MPR5=$69 and $71. Other banks are unsupported.
 * The caller owns the live MPR5 value and the 32-byte $2062 buffer.
 * Invalid inputs leave the output unchanged. */
bool theron_v1_bitmap_upload_banked(uint8_t mpr5, const uint8_t source[32],
                                       uint16_t words[16]);

#endif
