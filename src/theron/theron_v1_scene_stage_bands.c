#include "theron_v1_scene_stage_bands.h"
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

bool theron_v1_scene_stage_bands_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageBandsSource *source)
{
    uint8_t table[16], code[64], calls[16];
    static const uint8_t start[] = {0xaa,0xe0,0x05,0x90,0x13,0xda,0x38,0xe9,0x05,0xaa};
    static const uint8_t jp_commands[] = {0xa9,0x00,0xe0,0x00,0xf0,0x02,0xa9,0x08,0x8d,0x98,0x49,0xa0,0x08,0xe0,0x05,0x90,0x01,0x88,0x8c,0x9c,0x49,0xbd,0x9e,0x49,0x8d,0x99,0x49,0xbd,0xa9,0x49,0x8d,0x9b,0x49,0xa0,0x08,0x84,0x07,0x20,0xa8,0x48};
    static const uint8_t us_commands[] = {0xa9,0x00,0xe0,0x00,0xf0,0x02,0xa9,0x08,0x8d,0x9e,0x49,0xa0,0x08,0xe0,0x05,0x90,0x01,0x88,0x8c,0xa2,0x49,0xbd,0xa4,0x49,0x8d,0x9f,0x49,0xbd,0xaf,0x49,0x8d,0xa1,0x49,0xa0,0x08,0x84,0x07,0x20,0xae,0x48};
    static const uint8_t jp_calls[] = {0x20,0x58,0x49,0xa5,0xbb,0xc9,0x04,0xb0,0x62,0x1a,0x20,0x58,0x49};
    static const uint8_t us_calls[] = {0x20,0x5e,0x49,0xa5,0xbb,0xc9,0x04,0xb0,0x62,0x1a,0x20,0x5e,0x49};
    size_t base;
    unsigned entry, table_pc, calls_pc;
    const uint8_t *expected_calls, *expected_commands;
    if (!track || !md5 || !source) return false;
    if (!scene_media_authenticate_iso(track,size,md5)) return false;
    switch (theron_v1_track02_variant_for_md5(md5)) {
    case THERON_TRACK02_VARIANT_JP_REV1_ISO:
        if (!scene_media_jp_iso(md5)) return false;
        /* The exact CUE ISO shares the JP BIN source addresses. */
        /* fall through */
    case THERON_TRACK02_VARIANT_JP_BIN:
        base = 0x81800u; entry = 0x4958; table_pc = 0x499e; calls_pc = 0xc743;
        expected_calls = jp_calls; expected_commands = jp_commands; break;
    case THERON_TRACK02_VARIANT_US_ISO:
        if (!scene_media_us_iso(md5)) return false;
        /* The authenticated ISO shares the US BIN user-data coordinates. */
        /* fall through */
    case THERON_TRACK02_VARIANT_US_BIN:
        base = 0x82000u; entry = 0x495e; table_pc = 0x49a4; calls_pc = 0xc751;
        expected_calls = us_calls; expected_commands = us_commands; break;
    default: return false;
    }
    if (!read_window(track, size, md5, base, 0x68, entry, code, sizeof code) ||
        !read_window(track, size, md5, base, 0x68, table_pc, table, sizeof table) ||
        !read_window(track, size, md5, base, 0x6b, calls_pc, calls, sizeof calls) ||
        memcmp(code, start, sizeof start) ||
        memcmp(code + 24, expected_commands, sizeof jp_commands) ||
        memcmp(calls, expected_calls, sizeof jp_calls))
        return false;
    TheronV1SceneStageBandsSource result;
    memcpy(result.x, table, sizeof result.x);
    memcpy(result.width, table + 11, sizeof result.width);
    *source = result;
    return true;
}

bool theron_v1_scene_stage_bands_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t stage, const uint8_t (*surfaces)[8], size_t surface_count,
    const TheronV1SceneStageBandsSource *source)
{
    TheronV1RectSurface surface;
    uint8_t commands[2][5];
    if (!device || !surfaces || !source || stage >= 4u || surface_count <= 8u ||
        (device->ports.registers[5] & 0x1800u) ||
        !theron_v1_rect_surface_decode(surfaces[8], &surface) ||
        !surface.row_stride_words || (surface.row_stride_words & 15u))
        return false;
    /* $C743 calls A=0, then $C74D calls A=stage+1.
     * $4958 selects surface 8 and writes color, x, 0, width, 8. */
    for (unsigned i = 0; i < 2; ++i) {
        unsigned index = i ? stage + 1u : 0u;
        unsigned x = source->x[index], width = source->width[index];
        unsigned end = x + width;
        size_t last;
        if (!width || end > (unsigned)surface.row_stride_words / 2u || end > 256u)
            return false;
        last = (size_t)surface.base_word + ((end - 1u) / 8u) * 16u + 15u;
        if (last >= THERON_V1_VDC_VRAM_WORDS) return false;
        commands[i][0] = i ? 8u : 0u;
        commands[i][1] = x; commands[i][2] = 0;
        commands[i][3] = width; commands[i][4] = 8;
    }
    return theron_v1_rect_draw_to_vdc(device, &surface, commands[0]) &&
           theron_v1_rect_draw_to_vdc(device, &surface, commands[1]);
}
