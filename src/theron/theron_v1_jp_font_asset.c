#include "theron_v1_jp_font_asset.h"
#include "asset_status_m12.h"

#include <string.h>

#define JP_FONT_TAG UINT32_C(0x4a464131)

bool theron_v1_jp_font_asset_bind(TheronV1JpFontAsset *out, const uint8_t *bytes,
    size_t size)
{
    char digest[33];
    if (!out || !bytes || size != THERON_V1_JP_FONT_BYTES ||
        !m12_bytes_md5_hex(bytes,size,digest) ||
        strcmp(digest,"5345539febbd75c9142f81303f2fab68")) return false;
    *out=(TheronV1JpFontAsset){.bytes=bytes,.size=size,.tag=JP_FONT_TAG};
    return true;
}

bool theron_v1_jp_font_asset_bind_small(TheronV1JpFontAsset *font,
    const uint8_t *bytes,size_t size)
{
    char digest[33];
    if (!font || font->tag!=JP_FONT_TAG || !font->bytes || !bytes ||
        size!=THERON_V1_JP_SMALL_FONT_BYTES ||
        !m12_bytes_md5_hex(bytes,size,digest) ||
        strcmp(digest,"543c8d6ccf4c6e9d09597bc488c59ee7")) return false;
    font->small_bytes=bytes; font->small_size=size;
    return true;
}

bool theron_v1_jp_font_asset_small_byte(const TheronV1JpFontAsset *font,
    uint16_t ordinal,unsigned index,uint8_t *out)
{
    if (!font || font->tag!=JP_FONT_TAG || !font->small_bytes ||
        font->small_size!=THERON_V1_JP_SMALL_FONT_BYTES || !out ||
        ordinal>=THERON_V1_JP_FONT_GLYPHS || index>=THERON_V1_JP_SMALL_FONT_READ_BYTES) return false;
    *out=font->small_bytes[(size_t)ordinal*THERON_V1_JP_SMALL_FONT_STRIDE+index];
    return true;
}

bool theron_v1_jp_font_ordinal(uint8_t high,uint8_t low,uint16_t *ordinal)
{
    /* The source's $F1E3 conversion skips unused JIS rows. The first seven
     * compact row widths are measured from the authenticated $F27E offsets.
     * Subsequent rows contain 94 glyphs each. See glyph_offset in
     * theron_v1_scene_jp_bios_glyph.c for the source conversion. */
    static const unsigned widths[]={94,14,62,83,86,48,66};
    if (!ordinal || !((high>=0x81u && high<=0x9fu) ||
                      (high>=0xe0u && high<=0xefu))) return false;
    unsigned h=(uint8_t)(high-0x81u);
    if (h>=0x6fu || (h>=0x1fu && h<0x3fu)) return false;
    if (h>=0x3fu) h-=0x40u;
    unsigned row=0x21u+2u*h, col=(uint8_t)(low-0x40u);
    if (col>=0xbdu || col==0x3fu) return false;
    if (col<0x3fu) ++col;
    if (col>=0x5fu) { ++row; col-=0x3eu; }
    else col+=0x20u;
    if (row==0x23u) {
        if (col>=0x61u) col-=6u;
        if (col>=0x41u) col-=7u;
        col=(uint8_t)(col-0x0fu);
    } else if (row==0x26u) {
        if (col>=0x41u) col-=8u;
    } else if (row==0x27u) {
        if (col>=0x51u) col-=0x0fu;
    } else if (row>=0x28u) {
        if (row<0x30u || row>=0x50u) return false;
        row-=8u;
    }
    unsigned index=row-0x21u, base=0;
    for (unsigned i=0;i<index;i++)
        base+=i<sizeof widths/sizeof widths[0] ? widths[i] : 94u;
    unsigned result=base+(uint8_t)(col-0x21u);
    if (result>=THERON_V1_JP_FONT_GLYPHS) return false;
    *ordinal=(uint16_t)result;
    return true;
}

bool theron_v1_jp_font_asset_glyph(const TheronV1JpFontAsset *font,uint16_t ordinal,
    uint8_t rows[THERON_V1_JP_FONT_GLYPH_BYTES])
{
    if (!font || font->tag!=JP_FONT_TAG || !font->bytes ||
        font->size!=THERON_V1_JP_FONT_BYTES || !rows ||
        ordinal>=THERON_V1_JP_FONT_GLYPHS) return false;
    memcpy(rows,font->bytes+(size_t)ordinal*THERON_V1_JP_FONT_GLYPH_BYTES,
           THERON_V1_JP_FONT_GLYPH_BYTES);
    return true;
}
