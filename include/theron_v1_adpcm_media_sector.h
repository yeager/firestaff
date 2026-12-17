#ifndef THERON_V1_ADPCM_MEDIA_SECTOR_H
#define THERON_V1_ADPCM_MEDIA_SECTOR_H

#include "theron_v1_adpcm_device.h"

/* Copy a bounded user-data window from a fully authenticated Track 02
 * image to ADPCM RAM. LBA is the disc LBA, offset is within its 2048-byte
 * user payload. This is an immediate transfer, with timing and command
 * ownership supplied by the caller. Failure leaves the device unchanged. */
bool theron_v1_adpcm_load_sector(Theron_V1_AdpcmDevice *device,
    const uint8_t *track, size_t size, const char *md5, uint32_t lba,
    size_t user_offset, uint32_t destination, size_t count);

#endif
