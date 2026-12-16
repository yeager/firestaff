#ifndef THERON_V1_SCENE_RECORD_BOUNDS_H
#define THERON_V1_SCENE_RECORD_BOUNDS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* JP $6D:DA6D, mode $82, followed by the first three $6C:D55F
 * bounds stores. packed is the little-endian word at source ($3A)+2.
 * stage_offset is the independent X input to $D55F. The caller owns
 * selection of both inputs and the destination image at $2977.
 * Only single-byte ASCII source records in the mapped $75 bank are
 * admitted. No text drawing or later record fields are executed.
 * The complete Track 02 must match the supplied JP MD5.
 * Failure leaves the destination unchanged. */
bool theron_v1_scene_record_bounds_jp(const uint8_t *track, size_t size,
    const char *md5, uint16_t packed, uint8_t stage_offset,
    uint8_t *table, size_t table_size);

#endif
