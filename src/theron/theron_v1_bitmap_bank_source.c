#include "theron_v1_bitmap_bank_source.h"
#include "theron_v1_bitmap_upload_source.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define BITMAP_BANK_TAG UINT32_C(0x424e4b31)

bool theron_v1_bitmap_bank_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1BitmapBankSource *out)
{
    TheronV1BitmapBankSource next = {0};
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp = scene_media_jp(md5);
    Theron_Track02Variant variant = theron_v1_track02_variant_for_md5(md5);
    if (!jp && variant != THERON_TRACK02_VARIANT_US_BIN &&
               variant != THERON_TRACK02_VARIANT_US_ISO) return false;
    size_t base = jp ? 0x81800u : 0x82000u;
    if (!scene_media_copy_user(track,size,md5,base+0x2000u,
                               next.tables[0],sizeof next.tables[0]) ||
        !scene_media_copy_user(track,size,md5,base+9u*0x2000u,
                               next.tables[1],sizeof next.tables[1])) return false;
    next.tag = BITMAP_BANK_TAG;
    *out = next;
    return true;
}

bool theron_v1_bitmap_upload_banked(const TheronV1BitmapBankSource *banks,
    uint8_t mpr5, const uint8_t source[32], uint16_t words[16])
{
    if (!banks || banks->tag != BITMAP_BANK_TAG || (mpr5 != 0x69 && mpr5 != 0x71))
        return false;
    return theron_v1_bitmap_upload_lookup(source, banks->tables[mpr5 == 0x71], words);
}
