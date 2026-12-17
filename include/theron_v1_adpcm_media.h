#ifndef THERON_V1_ADPCM_MEDIA_H
#define THERON_V1_ADPCM_MEDIA_H

#include "theron_v1_adpcm_device.h"

/* Opaque immutable owned Track 02 image. Opening copies and authenticates
 * the complete image. The input must remain stable during open only.
 * Close exactly once after all reads have completed. */
typedef struct Theron_V1_AdpcmMedia Theron_V1_AdpcmMedia;
Theron_V1_AdpcmMedia *theron_v1_adpcm_media_open(const uint8_t *track,
    size_t size, const char *md5);
void theron_v1_adpcm_media_close(Theron_V1_AdpcmMedia *media);

/* No allocation or hashing occurs during reads. The caller owns transfer
 * timing and destination. Concurrent reads require separate devices or
 * caller synchronization. Failure leaves the device unchanged. */
bool theron_v1_adpcm_media_load(const Theron_V1_AdpcmMedia *media,
    Theron_V1_AdpcmDevice *device, uint32_t lba, size_t user_offset,
    uint32_t destination, size_t count);

#endif
