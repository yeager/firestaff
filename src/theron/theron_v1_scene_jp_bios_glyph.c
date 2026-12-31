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
