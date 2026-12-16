#include "theron_v1_compact_font.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

bool theron_v1_compact_font_read(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1CompactFont *out)
{
    TheronV1CompactFont result = {0};
    size_t user_offset;
    if (!track || !md5_hex || !out || size > 128u * 1024u * 1024u ||
        !size || (scene_media_iso(md5_hex) ? size % 2048u : size % 2352u) ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5_hex))
        return false;
    if (scene_media_jp_iso(md5_hex)) {
        user_offset = 0x99800u;
    } else if (scene_media_us_iso(md5_hex)) {
        user_offset = 0x9a000u;
    } else switch (theron_v1_track02_variant_for_md5(md5_hex)) {
    case THERON_TRACK02_VARIANT_JP_BIN: user_offset = 0x99800u; break;
    case THERON_TRACK02_VARIANT_US_BIN: user_offset = 0x9a000u; break;
    default: return false;
    }
    if (!scene_media_copy_user(track, size, md5_hex, user_offset,
                               (uint8_t *)result.rows, sizeof result.rows))
        return false;
    result.ready = true;
    *out = result;
    return true;
}
