#include "theron_v1_compact_font.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"

#include <string.h>

bool theron_v1_compact_font_read(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1CompactFont *out)
{
    TheronV1CompactFont result = {0};
    size_t user_offset, raw_offset, copied_offset;
    if (!track || !md5_hex || !out || size > 128u * 1024u * 1024u ||
        !size || size % 2352u ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5_hex))
        return false;
    switch (theron_v1_track02_variant_for_md5(md5_hex)) {
    case THERON_TRACK02_VARIANT_JP_BIN: user_offset = 0x99800u; break;
    case THERON_TRACK02_VARIANT_US_BIN: user_offset = 0x9a000u; break;
    default: return false;
    }
    /* Both source tables begin on a user-data sector boundary and fit in
     * one sector. The copy helper checks the raw sector layout. */
    raw_offset = (user_offset / 2048u) * 2352u + 16u;
    if (theron_v1_track02_copy_raw_user_data_range(track, size, md5_hex,
            raw_offset, sizeof result.rows, (uint8_t *)result.rows,
            sizeof result.rows, &copied_offset) != THERON_TRACK02_SIGNAL_OK ||
        copied_offset != user_offset)
        return false;
    result.ready = true;
    *out = result;
    return true;
}
