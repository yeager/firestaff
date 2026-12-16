#ifndef THERON_V1_BITMAP_INITIAL_BANKS_H
#define THERON_V1_BITMAP_INITIAL_BANKS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_V1_BITMAP_FIRST_BANK 0x72u
#define THERON_V1_BITMAP_BANK_COUNT 7u
#define THERON_V1_BITMAP_BANK_BYTES 8192u

/* Allocate this object in caller-owned storage. It holds initial CD data,
 * never live mutable CD RAM. Use the accessor to read a retained bank. */
typedef struct {
    uint32_t tag;
    char track02_md5[33];
    uint8_t bytes[THERON_V1_BITMAP_BANK_COUNT][THERON_V1_BITMAP_BANK_BYTES];
} TheronV1BitmapInitialBanks;

/* Authenticate the complete original JP Track 02 BIN or ISO before
 * retaining banks $72–$78. Input and output must not overlap. On failure
 * the output is unchanged. The caller owns the allocation and lifetime. */
bool theron_v1_bitmap_initial_banks_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1BitmapInitialBanks *out);

/* Returns an immutable 8192-byte source bank, or NULL for an invalid
 * object or bank. Copy it explicitly to initialize a separate live bank. */
const uint8_t *theron_v1_bitmap_initial_bank(const TheronV1BitmapInitialBanks *source,
                                              uint8_t bank);

#endif
