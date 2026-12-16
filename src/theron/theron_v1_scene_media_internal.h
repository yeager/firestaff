#ifndef THERON_V1_SCENE_MEDIA_INTERNAL_H
#define THERON_V1_SCENE_MEDIA_INTERNAL_H

#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdbool.h>
#include <string.h>

/* Internal coordinate adapter. Callers must authenticate the complete image
 * before publishing any retained data. All coordinates use the raw BIN's
 * 2048-byte user-data address space. The JP and US ISOs start 224 and
 * 225 sectors later respectively. No raw sectors are synthesized. */
static inline bool scene_media_jp(const char *md5)
{
    return md5 && (!strcmp(md5, THERON_TRACK02_MD5_JP_BIN) ||
                   !strcmp(md5, THERON_TRACK02_MD5_JP_ISO));
}

static inline bool scene_media_jp_iso(const char *md5)
{
    return md5 && !strcmp(md5, THERON_TRACK02_MD5_JP_ISO);
}

static inline bool scene_media_us_iso(const char *md5)
{
    return md5 && !strcmp(md5, THERON_TRACK02_MD5_US_ISO);
}

static inline bool scene_media_iso(const char *md5)
{
    return scene_media_jp_iso(md5) || scene_media_us_iso(md5);
}

static inline bool scene_media_authenticate_iso(const uint8_t *track, size_t size,
    const char *md5)
{
    return !scene_media_iso(md5) ||
        (size && size <= 128u * 1024u * 1024u && size % 2048u == 0u &&
         theron_v1_track02_raw_bytes_match_md5(track, size, md5));
}

static inline bool scene_media_copy_user(const uint8_t *track, size_t size,
    const char *md5, size_t user, uint8_t *out, size_t length)
{
    if (!track || !md5 || !out || !length) return false;
    if (scene_media_iso(md5)) {
        const size_t pregap = (scene_media_jp_iso(md5) ? 224u : 225u) * 2048u;
        if (size % 2048u || user < pregap) return false;
        user -= pregap;
        if (user > size || length > size - user) return false;
        memcpy(out, track + user, length);
        return true;
    }
    if (theron_v1_track02_variant_for_md5(md5) != THERON_TRACK02_VARIANT_JP_BIN &&
        theron_v1_track02_variant_for_md5(md5) != THERON_TRACK02_VARIANT_US_BIN)
        return false;
    size_t sector = user / 2048u;
    if (sector > (SIZE_MAX - 2351u) / 2352u) return false;
    size_t raw = sector * 2352u + 16u + user % 2048u, ignored;
    return theron_v1_track02_copy_raw_user_data_range(track, size, md5,
        raw, length, out, length, &ignored) == THERON_TRACK02_SIGNAL_OK;
}
#endif
