#include "theron_v1_scene_main_present.h"
#include "theron_v1_outline_list_vdc.h"
#include "theron_v1_scene_media_internal.h"

#define PRESENT_TAG UINT32_C(0x50525354)

bool theron_v1_scene_main_present_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneMainPresentSource *out)
{
    uint8_t code[56];
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5)) return false;
    bool jp = scene_media_jp(md5);
    bool us = !strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
              !strcmp(md5, THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    size_t base = jp ? 0x81800u : 0x82000u;
    unsigned pc = jp ? 0x4dbdu : 0x4dbcu;
    if (!scene_media_copy_user(track, size, md5, base + (pc & 8191u),
                               code, sizeof code) ||
        code[0] != 0xadu || code[1] != (jp ? 8u : 9u) ||
        code[2] != 0x2eu || code[19] != 0x20u ||
        code[20] != (jp ? 0x4au : 0xcdu) || code[21] != 0xbau ||
        code[26] != 0xffu || code[40] != 0x20u ||
        code[41] != 0xdfu || code[42] != 0xc1u) return false;
    TheronV1SceneMainPresentSource next = {0};
    next.tag = PRESENT_TAG; next.region = jp ? 1u : 2u;
    memcpy(next.outline, code + 22, sizeof next.outline);
    memcpy(next.interaction_prefix, code + 43, sizeof next.interaction_prefix);
    *out = next;
    return true;
}

TheronV1SceneMainPresentRoute theron_v1_scene_main_present_begin(
    TheronV1SceneMainPresent *s, const TheronV1SceneMainPresentSource *source,
    uint8_t *flag, uint8_t base, uint8_t *mpr5, uint8_t *mpr6, uint8_t *zp07,
    bool decimal, Theron_V1_VdcDevice *vdc, const TheronV1SceneSurfaces *surfaces)
{
    if (!s || s->route != THERON_PRESENT_DONE || !source || source->tag != PRESENT_TAG ||
        (source->region != 1u && source->region != 2u) || !flag || !mpr5 || !mpr6 ||
        !zp07 || decimal) return THERON_PRESENT_INVALID;
    if (!*flag) {
        *mpr6 = (uint8_t)(base + 1u);
        return s->route = THERON_PRESENT_CALL_4B7F;
    }
    TheronV1RectSurface surface;
    if (!vdc || !surfaces || vdc->dma.running ||
        !theron_v1_rect_surface_decode(surfaces->entries[10], &surface))
        return THERON_PRESENT_UNSUPPORTED;
    *flag = 0;
    *mpr5 = (uint8_t)(base + 8u);
    *zp07 = 10u;
    if (!theron_v1_outline_list_to_vdc(vdc, &surface, 8u,
                                       source->outline, sizeof source->outline, NULL)) {
        s->route = THERON_PRESENT_UNSUPPORTED;
        return s->route;
    }
    return THERON_PRESENT_DONE;
}

TheronV1SceneMainPresentRoute theron_v1_scene_main_present_after_4b7f(
    TheronV1SceneMainPresent *s)
{
    if (!s || s->route != THERON_PRESENT_CALL_4B7F) return THERON_PRESENT_INVALID;
    return s->route = THERON_PRESENT_CALL_C1DF;
}
