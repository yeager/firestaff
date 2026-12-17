#ifndef THERON_V1_ADPCM_SECTOR_INTERNAL_H
#define THERON_V1_ADPCM_SECTOR_INTERNAL_H

#include "theron_v1_adpcm_device.h"
#include "theron_v1_track02.h"
#include <string.h>

typedef struct {
    const char *md5;
    size_t size;
    bool jp, iso;
} TheronV1AdpcmMediaFormat;

static inline bool adpcm_media_format(const char *md5,
    TheronV1AdpcmMediaFormat *f)
{
    if (!md5 || !f) return false;
    if (!strcmp(md5,THERON_TRACK02_MD5_JP_BIN))
        *f=(TheronV1AdpcmMediaFormat){THERON_TRACK02_MD5_JP_BIN,8102640u,true,false};
    else if (!strcmp(md5,THERON_TRACK02_MD5_US_BIN))
        *f=(TheronV1AdpcmMediaFormat){THERON_TRACK02_MD5_US_BIN,8104992u,false,false};
    else if (!strcmp(md5,THERON_TRACK02_MD5_JP_ISO))
        *f=(TheronV1AdpcmMediaFormat){THERON_TRACK02_MD5_JP_ISO,6596608u,true,true};
    else if (!strcmp(md5,THERON_TRACK02_MD5_US_ISO))
        *f=(TheronV1AdpcmMediaFormat){THERON_TRACK02_MD5_US_ISO,6596608u,false,true};
    else return false;
    return true;
}

/* The caller must own or otherwise protect an authenticated image. */
static inline bool adpcm_copy_verified_sector(Theron_V1_AdpcmDevice *device,
    const uint8_t *track, size_t size, const TheronV1AdpcmMediaFormat *f,
    uint32_t lba, size_t offset, uint32_t destination, size_t count)
{
    if (!device || !track || !f || size!=f->size || !count ||
        offset>=2048u || count>2048u-offset ||
        destination>=THERON_V1_ADPCM_RAM_SIZE ||
        count>THERON_V1_ADPCM_RAM_SIZE-destination) return false;
    uint32_t first=f->jp ? 3590u : 3234u;
    size_t gap=f->jp ? 224u : 225u;
    if (lba<first) return false;
    size_t sector=(size_t)(lba-first);
    if (!f->iso) {
        if (sector>SIZE_MAX-gap) return false;
        sector+=gap;
    }
    size_t width=f->iso ? 2048u : 2352u;
    if (sector>=size/width) return false;
    size_t raw=sector*width+(f->iso ? 0u : 16u)+offset;
    return theron_v1_adpcm_write(device,destination,track+raw,count);
}

#endif
