#ifndef THERON_V1_BITMAP_UPLOAD_SOURCE_H
#define THERON_V1_BITMAP_UPLOAD_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

/* Decode the 16 words sent by the $B9FC TIA to VDC ports 2 and 3.
 * The caller owns VDC register selection, destination and timing. */
bool theron_v1_bitmap_upload_direct(const uint8_t source[32],
                                     uint16_t words[16]);

/* Decode the $C957/$C96D loops. The caller supplies the 256-byte table
 * visible at $A000 and the 32 bytes at $62. The active MPR mapping is
 * outside this helper's contract. Invalid pointers leave output unchanged. */
bool theron_v1_bitmap_upload_lookup(const uint8_t source[32],
                                     const uint8_t table[256],
                                     uint16_t words[16]);

#endif
