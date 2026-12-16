#ifndef THERON_V1_BITMAP_BANK_SOURCE_H
#define THERON_V1_BITMAP_BANK_SOURCE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t tables[2][256]; /* original $A000 tables for MPR5=$69 and $71 */
    uint32_t tag;
} TheronV1BitmapBankSource;

/* Retain the two observed lookup banks from authenticated JP/US media.
 * Other banks are not inferred. Failure leaves the output unchanged. */
bool theron_v1_bitmap_bank_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1BitmapBankSource *out);

/* Decode the $C957/$C96D upload using the retained original table.
 * Invalid inputs and unsupported banks leave the output unchanged. */
bool theron_v1_bitmap_upload_banked(const TheronV1BitmapBankSource *banks,
    uint8_t mpr5, const uint8_t source[32], uint16_t words[16]);

#endif
