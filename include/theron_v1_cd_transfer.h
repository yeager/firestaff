#ifndef THERON_V1_CD_TRANSFER_H
#define THERON_V1_CD_TRANSFER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Owns an immutable authenticated copy of Track 02. */
typedef struct TheronV1CdMedia TheronV1CdMedia;
TheronV1CdMedia *theron_v1_cd_media_open(const uint8_t *track, size_t size,
    const char *md5);
/* Optional second data track. Only the authenticated Track 19 transports
 * recognized by the project are accepted. */
TheronV1CdMedia *theron_v1_cd_media_open_track19(const uint8_t *track,
    size_t size,const char *md5);
unsigned theron_v1_cd_media_track(const TheronV1CdMedia *media);
unsigned theron_v1_cd_media_region(const TheronV1CdMedia *media);
size_t theron_v1_cd_media_pregap_sectors(const TheronV1CdMedia *media);
void theron_v1_cd_media_close(TheronV1CdMedia *media);
/* Track-relative MODE1 user sectors. The opened image remains immutable. */
size_t theron_v1_cd_media_sector_count(const TheronV1CdMedia *media);
bool theron_v1_cd_media_read_sector(const TheronV1CdMedia *media,
    size_t sector,uint8_t out[2048]);

typedef struct {
    const TheronV1CdMedia *media;
    size_t user_offset, remaining;
    uint16_t destination;
    bool failed;
} TheronV1CdTransfer;

/* Local-memory data phase only. Supply the resolved physical CD LBA and
 * actual Track 02 INDEX 01 LBA from the live TOC. The caller owns MPR mapping,
 * CD readiness and byte timing. Media must outlive the transfer. */
bool theron_v1_cd_transfer_begin(TheronV1CdTransfer *transfer,
    const TheronV1CdMedia *media, uint32_t physical_lba, uint32_t track_start,
    uint8_t mode, uint8_t sector_count, uint16_t destination);

typedef bool (*TheronV1CdWrite)(void *context, uint16_t logical, uint8_t value);
/* Emit one byte to the live mapped bus at the caller's authorized data event.
 * No time, CD status, IRQ or service result is generated. A failed write
 * poisons the transfer because the device may already have changed. */
bool theron_v1_cd_transfer_byte(TheronV1CdTransfer *transfer,
    TheronV1CdWrite write, void *context);
#endif
