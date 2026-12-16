#include "theron_v1_scene_surfaces_source.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

/* Track 02 stage-2 mapped bank $68, and bank $70 helper $B8C3 (JP)
 * or $B946 (US). The helper loads the table using $4842 or $4848.
 * See docs/THERON_V1_SCENE_SURFACES_SOURCE.md. */
bool theron_v1_scene_read_surfaces(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1SceneSurfaces *out) {
    static const uint8_t prefix[] = {0xa5,0x07,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd};
    uint8_t helper[11];
    TheronV1SceneSurfaces result;
    Theron_Track02Variant variant;
    size_t bank_base, helper_address, table_address;
    if (!track || !md5_hex || !out) return false;
    if (!scene_media_authenticate_iso(track,size,md5_hex)) return false;
    variant = theron_v1_track02_variant_for_md5(md5_hex);
    if (variant == THERON_TRACK02_VARIANT_JP_BIN || scene_media_jp_iso(md5_hex)) {
        bank_base = 0x81800u; helper_address = 0xb8c3u; table_address = 0x4842u;
    } else if (variant == THERON_TRACK02_VARIANT_US_BIN || scene_media_us_iso(md5_hex)) {
        bank_base = 0x82000u; helper_address = 0xb946u; table_address = 0x4848u;
    } else return false;
    size_t helper_offset = (0x70u - 0x68u) * 0x2000u + (helper_address & 0x1fffu);
    if (!scene_media_copy_user(track, size, md5_hex,
            bank_base + helper_offset, helper, sizeof(helper)) ||
        memcmp(helper, prefix, sizeof(prefix)) ||
        helper[9] != (uint8_t)table_address || helper[10] != (uint8_t)(table_address >> 8u))
        return false;
    if (!scene_media_copy_user(track, size, md5_hex,
            bank_base + table_address - 0x4000u,
            &result.entries[0][0], sizeof(result.entries)))
        return false;
    *out = result;
    return true;
}
