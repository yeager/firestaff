#include "theron_v1_bitmap_initial_banks.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"

#include <string.h>

#define INITIAL_TAG UINT32_C(0x42494e31)
#define FIRST_USER 0x95800u
#define ISO_PREFIX (224u * 2048u)

bool theron_v1_bitmap_initial_banks_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1BitmapInitialBanks *out)
{
    bool iso;
    const char *identity;
    const size_t bytes = THERON_V1_BITMAP_BANK_COUNT * THERON_V1_BITMAP_BANK_BYTES;
    const size_t last_user = FIRST_USER + bytes - 1u;
    uintptr_t input, output;
    if (!track || !md5 || !out || !size || size > 128u * 1024u * 1024u)
        return false;
    if (!strcmp(md5, THERON_TRACK02_MD5_JP_BIN)) {
        iso = false;
        identity = THERON_TRACK02_MD5_JP_BIN;
    } else if (!strcmp(md5, THERON_TRACK02_MD5_JP_ISO)) {
        iso = true;
        identity = THERON_TRACK02_MD5_JP_ISO;
    } else return false;
    if (iso) {
        if (size % 2048u || last_user - ISO_PREFIX >= size) return false;
    } else {
        if (size % 2352u || (last_user / 2048u) * 2352u + 16u +
            last_user % 2048u >= size) return false;
    }
    input = (uintptr_t)track;
    output = (uintptr_t)out;
    if ((input <= output && output - input < size) ||
        (output < input && input - output < sizeof *out)) return false;
    if (!theron_v1_track02_raw_bytes_match_md5(track,size,identity)) return false;
    /* All bounds and identity are checked before the first output write.
     * Each bank is four whole user-data sectors. */
    for (size_t bank = 0; bank < THERON_V1_BITMAP_BANK_COUNT; ++bank) {
        for (size_t sector = 0; sector < THERON_V1_BITMAP_BANK_BYTES / 2048u; ++sector) {
            size_t user = FIRST_USER + bank * THERON_V1_BITMAP_BANK_BYTES + sector * 2048u;
            size_t offset = iso ? user - ISO_PREFIX : (user / 2048u) * 2352u + 16u;
            memcpy(out->bytes[bank] + sector * 2048u,track + offset,2048u);
        }
    }
    memcpy(out->track02_md5,identity,33u);
    out->tag = INITIAL_TAG;
    return true;
}

const uint8_t *theron_v1_bitmap_initial_bank(const TheronV1BitmapInitialBanks *source,
                                              uint8_t bank)
{
    if (!source || source->tag != INITIAL_TAG || bank < THERON_V1_BITMAP_FIRST_BANK ||
        bank >= THERON_V1_BITMAP_FIRST_BANK + THERON_V1_BITMAP_BANK_COUNT)
        return NULL;
    if (memcmp(source->track02_md5,THERON_TRACK02_MD5_JP_BIN,33u) &&
        memcmp(source->track02_md5,THERON_TRACK02_MD5_JP_ISO,33u))
        return NULL;
    return source->bytes[bank - THERON_V1_BITMAP_FIRST_BANK];
}
