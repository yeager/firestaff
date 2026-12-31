#include "theron_v1_scene_jp_bios_glyph.h"
#include "theron_v1_scene_media_internal.h"
#include "asset_status_m12.h"

#include <string.h>
#include <limits.h>

#define JP_BIOS_TAG UINT32_C(0x4a424731)
#define CARD_HEADER 512u

bool theron_v1_scene_jp_bios_glyph_read(const uint8_t *track, size_t size,
    const char *md5, const uint8_t *card, size_t card_size,
    TheronV1SceneJpBiosGlyphSource *out)
{
    static const uint8_t entry[] = {
        0xe0,0x00,0xd0,0x2f,0x0f,0xa3,0x27,0xc9,0x20,0xd0,0x04,0xa9,0x40,0x80,0x22,
        0xc9,0x2e,0xd0,0x04,0xa9,0x44,0x80,0x1a,0xc9,0x28,0xd0,0x04,0xa9,0x69,
        0x80,0x12,0xc9,0x29,0xd0,0x04,0xa9,0x6a,0x80,0x0a,0xa2,0x82,0x18,0x69,
        0x1f,0x80,0x05,0x4c,0xb6,0xa2,0xa2,0x81,0xa0,0x09,0x84,0xa1,0xa0,
        0x08,0x84,0xa2,0xe6,0x08,0x78,0x85,0xf8,0x86,0xf9,0xa9,0x54,0x85,
        0xfa,0xa9,0x2f,0x85,0xfb,0x64,0xff,0xf3,0x1d,0x41,0x54,0x2f,0x20,0x00,
        0x20,0x60,0xe0
    };
    static const uint8_t vector[] = {0x4c,0x24,0xf1};
    static const uint8_t bios_start[] = {0x20,0xe3,0xf1,0x90,0x03,0xa9,0x01,0x60};
    uint8_t actual[sizeof entry];
    char digest[33];
    if (!out || !card || card_size != THERON_V1_JP_SYSTEM_CARD_SIZE ||
        !scene_media_jp(md5) || !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !m12_bytes_md5_hex(card,card_size,digest) ||
        strcmp(digest,"ff1a674273fe3540ccef576376407d1d") ||
        !scene_media_copy_user(track,size,md5,0x81800u+9u*8192u+0x144u,
                               actual,sizeof actual) ||
        memcmp(actual,entry,sizeof entry) ||
        memcmp(card+CARD_HEADER+0x60u,vector,sizeof vector) ||
        memcmp(card+CARD_HEADER+0x1124u,bios_start,sizeof bios_start))
        return false;
    *out = (TheronV1SceneJpBiosGlyphSource){card,card_size,JP_BIOS_TAG};
    return true;
}

/* $F1E3 converts the Shift-JIS code to a compact font ordinal.
 * The row offsets are read from the authenticated BIOS, never synthesized. */
static bool glyph_offset(const uint8_t *rom, uint8_t high, uint8_t low,
                         size_t *offset)
{
    /* Restrict to actual Shift-JIS lead bytes. The BIOS also accepts
     * non-leads $C0–DF, which index outside its intended row table. */
    if (!((high>=0x81u && high<=0x9fu) || (high>=0xe0u && high<=0xefu)))
        return false;
    unsigned h = (uint8_t)(high-0x81u);
    if (h >= 0x6fu || (h >= 0x1fu && h < 0x3fu)) return false;
    if (h >= 0x3fu) h -= 0x40u;
    unsigned row = 0x21u + 2u*h;
    unsigned col = (uint8_t)(low-0x40u);
    if (col >= 0xbdu || col == 0x3fu) return false;
    if (col < 0x3fu) ++col;
    if (col >= 0x5fu) { ++row; col -= 0x3eu; }
    else col += 0x20u;
    if (row == 0x23u) {
        if (col >= 0x61u) col -= 6u;
        if (col >= 0x41u) col -= 7u;
        col = (uint8_t)(col-0x0fu);
    } else if (row == 0x26u) {
        if (col >= 0x41u) col -= 8u;
    } else if (row == 0x27u) {
        if (col >= 0x51u) col -= 0x0fu;
    } else if (row >= 0x28u) {
        if (row < 0x30u || row >= 0x50u) return false;
        row -= 8u;
    }
    unsigned index = 2u*(row-0x21u);
    unsigned ordinal = (unsigned)rom[0x127eu+index] |
                       ((unsigned)rom[0x127fu+index]<<8u);
    ordinal = (ordinal + (uint8_t)(col-0x21u)) & 0xffffu;
    size_t pos = 0x10000u + (size_t)ordinal*32u;
    if (pos > THERON_V1_JP_SYSTEM_CARD_SIZE-CARD_HEADER-32u) return false;
    *offset = CARD_HEADER+pos;
    return true;
}

bool theron_v1_scene_jp_bios_glyph(const TheronV1SceneJpBiosGlyphSource *source,
    uint8_t first, uint8_t second, uint8_t a3, uint8_t rows[32])
{
    uint8_t high,low;
    size_t offset;
    if (!source || source->tag!=JP_BIOS_TAG || !source->system_card ||
        source->size!=THERON_V1_JP_SYSTEM_CARD_SIZE || !rows ||
        (first<0x80u && !(a3&1u)) ||
        first==0 || first==0x0au) return false;
    if (first&0x80u) { high=first; low=second; }
    else {
        /* $A14B–A176 */
        if (first==0x20u || first==0x2eu || first==0x28u || first==0x29u) {
            high=0x81u;
            low=first==0x20u?0x40u:first==0x2eu?0x44u:first==0x28u?0x69u:0x6au;
        } else { high=0x82u; low=(uint8_t)(first+0x1fu); }
    }
    if (!glyph_offset(source->system_card+CARD_HEADER,high,low,&offset)) return false;
    memcpy(rows,source->system_card+offset,32u);
    return true;
}

bool theron_v1_scene_jp_bios_name_raster(
    const TheronV1SceneJpBiosGlyphSource *source, const uint8_t *name,
    size_t name_size, uint8_t *pixels, int width, int height,
    int x, int y, int clip_width, uint8_t foreground)
{
    size_t end = 0u;
    uint8_t rows[32];
    if (!name || !pixels || width <= 0 || height <= 0 || clip_width <= 0)
        return false;
    /* Validate before writing any pixels. */
    while (end < name_size && name[end]) {
        uint8_t first = name[end++], second = 0u;
        if (first & 0x80u) {
            if (end >= name_size || !name[end]) return false;
            second = name[end++];
        }
        if (!theron_v1_scene_jp_bios_glyph(source, first, second, 1u, rows))
            return false;
    }
    if (end == name_size) return false;
    for (size_t i = 0u, cell = 0u; i < end; ++cell) {
        uint8_t first = name[i++], second = 0u;
        if (first & 0x80u) second = name[i++];
        if (!theron_v1_scene_jp_bios_glyph(source, first, second, 1u, rows))
            return false;
        if (cell >= ((size_t)clip_width + 15u) / 16u) continue;
        for (int dy = 0; dy < 16; ++dy) {
            long py = (long)y + dy;
            if (py < 0 || py >= height) continue;
            for (int dx = 0; dx < 16; ++dx) {
                size_t local_x = cell * 16u + (size_t)dx;
                long px = (long)x + (long)local_x;
                if (local_x >= (size_t)clip_width || px < 0 || px >= width)
                    continue;
                if (rows[dy * 2 + dx / 8] & (0x80u >> (dx & 7)))
                    pixels[(size_t)py * (size_t)width + (size_t)px] = foreground;
            }
        }
    }
    return true;
}

bool theron_v1_scene_jp_bios_line_raster(
    const TheronV1SceneJpBiosGlyphSource *source, const uint8_t *text,
    size_t length, int *cells, uint8_t *pixels, int width, int height,
    int x, int y, int cell_size, uint8_t color)
{
    uint8_t rows[32];
    int count = 0;
    if (!text || !cells || cell_size < 1 || cell_size > 16 ||
        (pixels && (width <= 0 || height <= 0))) return false;
    for (size_t p = 0u; p < length;) {
        uint8_t first = text[p++], second = 0;
        if (first == '\n' || first == 0 || count == INT_MAX) return false;
        if (first & 0x80u) {
            if (p >= length) return false;
            second = text[p++];
        }
        if (!theron_v1_scene_jp_bios_glyph(source, first, second, 1, rows))
            return false;
        ++count;
    }
    *cells = count;
    if (!pixels) return true;
    count = 0;
    for (size_t p = 0u; p < length; ++count) {
        uint8_t first = text[p++], second = 0;
        if (first & 0x80u) second = text[p++];
        if (!theron_v1_scene_jp_bios_glyph(source, first, second, 1, rows))
            return false;
        for (int dy = 0; dy < cell_size; ++dy) {
            int sy = dy * 16 / cell_size;
            int64_t py = (int64_t)y + dy;
            if (py < 0 || py >= height) continue;
            for (int dx = 0; dx < cell_size; ++dx) {
                int sx = dx * 16 / cell_size;
                int64_t px = (int64_t)x + (int64_t)count * cell_size + dx;
                if (px < 0 || px >= width) continue;
                if (rows[sy * 2 + sx / 8] & (0x80u >> (sx & 7)))
                    pixels[(size_t)py * (size_t)width + (size_t)px] = color;
            }
        }
    }
    return true;
}
