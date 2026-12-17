#include "theron_v1_adpcm_media.h"
#include "theron_v1_adpcm_sector_internal.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdlib.h>

struct Theron_V1_AdpcmMedia {
    TheronV1AdpcmMediaFormat format;
    uint8_t bytes[];
};

Theron_V1_AdpcmMedia *theron_v1_adpcm_media_open(const uint8_t *track,
    size_t size, const char *md5)
{
    TheronV1AdpcmMediaFormat f;
    if (!track || !adpcm_media_format(md5,&f) || size!=f.size ||
        size>SIZE_MAX-sizeof(Theron_V1_AdpcmMedia)) return NULL;
    Theron_V1_AdpcmMedia *m=malloc(sizeof *m+size);
    if (!m) return NULL;
    m->format=f;
    memcpy(m->bytes,track,size);
    if (!theron_v1_track02_raw_bytes_match_md5(m->bytes,size,f.md5)) {
        free(m);
        return NULL;
    }
    return m;
}

void theron_v1_adpcm_media_close(Theron_V1_AdpcmMedia *media)
{
    free(media);
}

bool theron_v1_adpcm_media_load(const Theron_V1_AdpcmMedia *media,
    Theron_V1_AdpcmDevice *device, uint32_t lba, size_t offset,
    uint32_t destination, size_t count)
{
    if (!media) return false;
    return adpcm_copy_verified_sector(device,media->bytes,media->format.size,
        &media->format,lba,offset,destination,count);
}
