#include "theron_v1_scene_a000.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define A000_TAG UINT32_C(0x41303030)

bool theron_v1_scene_a000_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA000Source *out)
{
    TheronV1SceneA000Source result = {0};
    uint8_t routine[0x1b];
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5) ||
        !theron_v1_scene_camera_read(track, size, md5, &result.camera))
        return false;
    bool jp = scene_media_jp(md5);
    bool us = !strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
              !strcmp(md5, THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    size_t base = jp ? 0x81800u : 0x82000u;
    size_t bank = base + 8u*8192u;
    if (!scene_media_copy_user(track, size, md5, bank, routine, sizeof routine) ||
        routine[0] != 0x20u || routine[1] != (jp ? 0x81u : 0x83u) ||
        routine[2] != 0x59u || routine[0x13] != 0x29u ||
        routine[0x14] != 0xe0u || routine[0x15] != 0xaau ||
        routine[0x16] != 0xa9u || routine[0x17] != 3u ||
        routine[0x18] != 0x4cu || routine[0x19] != (jp ? 0xa3u : 0xa5u) ||
        routine[0x1a] != 0x59u) return false;
    static const unsigned offsets[] = {0xc6u,0xceu,0xd6u,0xdeu,0xe6u,0xfbu,0x116u,0x137u};
    for (unsigned i = 0; i < 8; ++i) {
        if (!scene_media_copy_user(track, size, md5, bank + offsets[i],
                                   result.calls[i], sizeof result.calls[i]) ||
            result.calls[i][0] != 0x20u || result.calls[i][1] != 0u ||
            result.calls[i][2] != 0xa0u) return false;
    }
    result.tag = A000_TAG;
    *out = result;
    return true;
}

bool theron_v1_scene_a000_project(const TheronV1SceneA000Source *source,
    unsigned index, uint8_t x, uint8_t y, uint8_t facing,
    uint8_t width, uint8_t height, TheronV1SceneTileRead read_tile,
    void *context, TheronV1SceneA000Result *out)
{
    TheronV1SceneA000Result result = {0};
    if (!source || source->tag != A000_TAG || index >= 8u || !out ||
        !theron_v1_scene_camera_target(&source->camera, x, y, facing,
                                       source->calls[index], 5u, &result.target))
        return false;
    uint8_t tx = result.target.x, ty = result.target.y;
    /* $4FB2/$4FBB reject negative byte coordinates before comparing
     * against $2D/$2E. $50F1 returns zero on either rejection. */
    if (!(tx & 0x80u) && !(ty & 0x80u) && tx < width && ty < height) {
        if (!read_tile || !read_tile(context, tx, ty, &result.tile)) return false;
    }
    result.returned_x = result.tile & 0xe0u;
    *out = result;
    return true;
}
