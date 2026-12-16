#include "theron_v1_scene_initial.h"
#include "theron_v1_outline_list_vdc.h"
#include "theron_v1_rect_vdc.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

static bool read_window(const uint8_t *track, size_t size, const char *md5,
    size_t base, unsigned bank, unsigned address, uint8_t *out, size_t length)
{
    size_t user = base + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    return scene_media_copy_user(track, size, md5, user, out, length);
}

bool theron_v1_scene_initial_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneInitialSource *source)
{
    static const uint8_t jp_entry[] = {0x20,0xdd,0x45,0xf5,0x67,0xa9,0x08,
        0x20,0xfb,0x44,0xa9,0x08,0x20,0x4a,0xba};
    static const uint8_t us_entry[] = {0x20,0xe3,0x45,0x03,0x68,0xa9,0x08,
        0x20,0x01,0x45,0xa9,0x08,0x20,0xcd,0xba};
    static const uint8_t jp_clear[] = {0xa0,0x08,0x84,0x07,0xa9,0x08,
        0x20,0xfb,0x44,0x20,0x20,0xb9};
    static const uint8_t us_clear[] = {0xa0,0x08,0x84,0x07,0xa9,0x08,
        0x20,0x01,0x45,0x20,0xa3,0xb9};
    static const uint8_t jp_branch[] = {0xad,0x39,0x2e,0xc9,0xff,0xd0,0x05,
        0x20,0xdd,0x45,0x27,0x09};
    static const uint8_t us_branch[] = {0xad,0x3a,0x2e,0xc9,0xff,0xd0,0x05,
        0x20,0xe3,0x45,0x2d,0x09};
    uint8_t entry[36], clear[17], branch[12];
    size_t base;
    unsigned entry_pc, clear_pc, branch_pc;
    TheronV1SceneInitialSprite sprite;
    const uint8_t *entry_prefix, *clear_prefix, *branch_prefix;
    if (!track || !md5 || !source) return false;
    if (!scene_media_authenticate_iso(track,size,md5)) return false;
    switch (theron_v1_track02_variant_for_md5(md5)) {
    case THERON_TRACK02_VARIANT_JP_REV1_ISO:
        if (!scene_media_jp_iso(md5)) return false;
        /* The exact CUE ISO shares the JP BIN source addresses. */
        /* fall through */
    case THERON_TRACK02_VARIANT_JP_BIN:
        base = 0x81800u; entry_pc = 0x4927; clear_pc = 0xc7f5; branch_pc = 0xc7de;
        entry_prefix = jp_entry; clear_prefix = jp_clear; branch_prefix = jp_branch; break;
    case THERON_TRACK02_VARIANT_US_ISO:
        if (!scene_media_us_iso(md5)) return false;
        /* The authenticated ISO shares the US BIN user-data coordinates. */
        /* fall through */
    case THERON_TRACK02_VARIANT_US_BIN:
        base = 0x82000u; entry_pc = 0x492d; clear_pc = 0xc803; branch_pc = 0xc7ec;
        entry_prefix = us_entry; clear_prefix = us_clear; branch_prefix = us_branch; break;
    default: return false;
    }
    if (!read_window(track, size, md5, base, 0x68, entry_pc, entry, sizeof entry) ||
        !read_window(track, size, md5, base, 0x6b, clear_pc, clear, sizeof clear) ||
        !read_window(track, size, md5, base, 0x6b, branch_pc, branch, sizeof branch) ||
        memcmp(branch, branch_prefix, sizeof branch) || memcmp(entry, entry_prefix, sizeof jp_entry) ||
        memcmp(clear, clear_prefix, sizeof jp_clear) || entry[35] != 0xff ||
        !theron_v1_scene_initial_sprite_read(track,size,md5,&sprite))
        return false;
    memcpy(source->clear, clear + sizeof jp_clear, sizeof source->clear);
    memcpy(source->outline, entry + sizeof jp_entry, sizeof source->outline);
    source->sprite = sprite;
    return true;
}

bool theron_v1_scene_initial_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t previous_stage, uint8_t stage, uint16_t bounds,
    const uint8_t (*surfaces)[8], size_t surface_count,
    const TheronV1SceneInitialSource *source)
{
    TheronV1RectSurface surface;
    if (!device || !surfaces || !source || previous_stage != 0xff ||
        stage >= 4u || !bounds || surface_count <= 8u ||
        (device->ports.registers[5] & 0x1800u) ||
        !theron_v1_rect_surface_decode(surfaces[8], &surface))
        return false;
    /* Restrict this bridge to the source clear command and its five ordered
     * outlines. The entire destination is checked before any VWR write. */
    static const uint8_t clear_command[5] = {0,0,0,0x60,0x28};
    if (!source->sprite.ready || surface.base_word != 0x5200u ||
        surface.row_stride_words != 0xc0u ||
        memcmp(source->clear, clear_command, sizeof clear_command) ||
        source->outline[20] != 0xff || !surface.row_stride_words ||
        (surface.row_stride_words & 15u) || surface.row_stride_words < 0xc0u)
        return false;
    size_t last = (size_t)surface.base_word + 4u * surface.row_stride_words + 11u * 16u + 15u;
    if (last >= THERON_V1_VDC_VRAM_WORDS) return false;
    for (unsigned i = 0; i < 20u; i += 4u) {
        const uint8_t *r = source->outline + i;
        if (r[0] == 0xff || r[1] < r[0] || r[1] >= 0x60 ||
            r[3] <= r[2] || r[3] >= 0x28)
            return false;
    }
    if (!theron_v1_rect_draw_to_vdc(device, &surface, source->clear)) return false;
    return theron_v1_outline_list_to_vdc(device, &surface, 8,
        source->outline, sizeof source->outline, NULL) &&
        theron_v1_scene_initial_sprite_to_vdc(device, &surface, &source->sprite);
}
