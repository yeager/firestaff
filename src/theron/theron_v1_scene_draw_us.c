#include "theron_v1_scene_draw_us.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_us_glyph_vdc.h"
#include "theron_v1_rect_draw.h"

#include <string.h>

#define DRAW_US_TAG UINT32_C(0x44555331)

bool theron_v1_scene_draw_us_read(const uint8_t *track,size_t size,const char *md5,
    TheronV1SceneDrawUsSource *out)
{
    TheronV1SceneDrawUsSource result={0};
    static const uint8_t setup[]={0x85,0x07,0x86,0x09,0x60};
    uint8_t actual[sizeof setup];
    if (!out || !theron_v1_scene_us_message_glyph_source_read(track,size,md5,
                                                               &result.glyph) ||
        !theron_v1_compact_font_read(track,size,md5,&result.font) ||
        !scene_media_copy_user(track,size,md5,0x82000u+0x1de3u,actual,sizeof actual) ||
        memcmp(actual,setup,sizeof setup) ||
        !scene_media_copy_user(track,size,md5,0x82000u+0x848u+12u*8u,
                                result.surface_0c,sizeof result.surface_0c))
        return false;
    result.tag=DRAW_US_TAG;
    *out=result;
    return true;
}

bool theron_v1_scene_draw_us_to_vdc(const TheronV1SceneDrawUsSource *source,
    const TheronV1SceneDrawRecordResult *prepared,const uint8_t *scratch,
    size_t scratch_size,const uint8_t *live_surface,size_t surface_size,
    const TheronV1SceneDrawUsLive *live,Theron_V1_VdcDevice *device)
{
    TheronV1RectSurface surface;
    if (!source || source->tag!=DRAW_US_TAG || !source->glyph.ready ||
        source->glyph.advance!=6u || !source->font.ready || !prepared ||
        prepared->text_operand_5cb7!=0x27f3u || prepared->surface_07!=0x0cu ||
        prepared->color_09!=0x80u || prepared->renderer!=0x5e60u ||
        !scratch || !prepared->written || prepared->written>scratch_size ||
        prepared->written>256u || !live_surface || surface_size<8u ||
        memcmp(live_surface,source->surface_0c,8u) || !live || !device ||
        (device->ports.registers[5]&0x1800u) ||
        !theron_v1_rect_surface_decode(live_surface,&surface) ||
        scratch[prepared->written-1u]!=0)
        return false;
    size_t n=prepared->written-1u;
    if ((size_t)live->x+6u*n>surface.row_stride_words/2u) return false;
    /* Validate the whole string and all touched physical tiles before VWR. */
    for (size_t i=0;i<n;++i) {
        uint8_t c=scratch[i];
        unsigned x=(unsigned)live->x+(unsigned)i*6u;
        size_t word=(size_t)surface.base_word+(x&0xf8u)*2u+
            (live->y/8u)*(size_t)surface.row_stride_words;
        size_t last=word+((x&7u)>=3u?16u:0u)+
            ((live->y&7u)>=3u?surface.row_stride_words:0u)+15u;
        if (c<0x20u || c>=THERON_V1_COMPACT_FONT_COUNT ||
            last>=THERON_V1_VDC_VRAM_WORDS) return false;
    }
    TheronV1UsGlyphCursor cursor={
        (uint16_t)(surface.base_word+(live->x&0xf8u)*2u+
                   (live->y/8u)*surface.row_stride_words),
        (uint8_t)(live->x&7u),live->x,0x35u
    };
    for (size_t i=0;i<n;++i) {
        TheronV1UsGlyphPrepared glyph;
        if (!theron_v1_us_glyph_prepare(&source->font,scratch[i],cursor.x_offset,&glyph) ||
            !theron_v1_us_glyph_to_vdc(device,&glyph,cursor.x_offset,
                (uint8_t)(live->y&7u),cursor.tile_word,surface.row_stride_words,
                0x80u,live->mask_2875!=0) ||
            !theron_v1_us_glyph_advance(&cursor,6u)) return false;
    }
    return true;
}
