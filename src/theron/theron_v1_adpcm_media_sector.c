#include "theron_v1_adpcm_media_sector.h"
#include "theron_v1_adpcm_sector_internal.h"
#include "theron_v1_dungeon_handoff.h"

bool theron_v1_adpcm_load_sector(Theron_V1_AdpcmDevice *device,
    const uint8_t *track, size_t size, const char *md5, uint32_t lba,
    size_t offset, uint32_t destination, size_t count)
{
    TheronV1AdpcmMediaFormat format;
    if (!device || !track || !adpcm_media_format(md5,&format) ||
        size!=format.size ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,format.md5))
        return false;
    return adpcm_copy_verified_sector(device,track,size,&format,lba,offset,
        destination,count);
}
