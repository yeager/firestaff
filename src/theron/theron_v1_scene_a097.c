#include "theron_v1_scene_a097.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define A097_TAG UINT32_C(0x41303937)
enum { RAM_SIZE = 0xbdu };

bool theron_v1_scene_a097_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA097Source *out)
{
    uint8_t prelude[0x32], fill[2];
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5)) return false;
    bool jp = scene_media_jp(md5);
    bool us = !strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
              !strcmp(md5, THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    size_t base = jp ? 0x81800u : 0x82000u;
    if (!scene_media_copy_user(track, size, md5, base + 0x11du, fill, sizeof fill) ||
        !scene_media_copy_user(track, size, md5, base + 8u*8192u + 0x97u,
                               prelude, sizeof prelude) ||
        prelude[0] != 0xa5u || prelude[1] != 0x40u ||
        prelude[12] != 0xf3u || prelude[13] != 0x1du ||
        prelude[14] != 0x41u || prelude[15] != 0x0fu ||
        prelude[16] != 0x27u || prelude[17] != 6u ||
        prelude[0x2f] != 0x20u || prelude[0x30] != 0u ||
        prelude[0x31] != 0xa0u) return false;
    TheronV1SceneA097Source result = {0};
    result.tag = A097_TAG;
    memcpy(result.fill_pair, fill, sizeof fill);
    /* $A0C9 and $A0D1 are inline arguments to $A000. */
    if (!scene_media_copy_user(track, size, md5, base + 8u*8192u + 0xc9u,
                               result.first_args, sizeof result.first_args) ||
        !scene_media_copy_user(track, size, md5, base + 8u*8192u + 0xd1u,
                               result.second_args, sizeof result.second_args))
        return false;
    *out = result;
    return true;
}

TheronV1SceneA097Route theron_v1_scene_a097_begin(TheronV1SceneA097 *s,
    const TheronV1SceneA097Source *source, TheronV1SceneA097Ram *r,
    uint8_t base, bool decimal)
{
    if (!s || s->route != THERON_A097_IDLE || !source || source->tag != A097_TAG ||
        !r || !r->ram_2702 || r->ram_size < RAM_SIZE || decimal)
        return THERON_A097_INVALID;
    r->zp28 = (uint8_t)((r->zp40 + r->zp41 + r->zp3f) & 1u);
    for (unsigned i = 0; i < 6u; ++i) {
        r->ram_2702[0x0du + i] = source->fill_pair[i & 1u];
    }
    for (unsigned i = 0; i < 6u; ++i) r->ram_2702[0x13u + i] = 0xdfu;
    r->ram_2702[0xbcu] = 0;
    r->mpr5 = (uint8_t)(base + 8u);
    return s->route = THERON_A097_CALL_FIRST_A000;
}

TheronV1SceneA097Route theron_v1_scene_a097_after_first(
    TheronV1SceneA097 *s, TheronV1SceneA097Ram *r, uint8_t x)
{
    if (!s || s->route != THERON_A097_CALL_FIRST_A000 || !r ||
        !r->ram_2702 || r->ram_size < RAM_SIZE) return THERON_A097_INVALID;
    r->ram_2702[0] = x;
    return s->route = THERON_A097_CALL_SECOND_A000;
}
