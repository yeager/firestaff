#include "theron_v1_scene_draw_jp.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_jp_glyph_prepare.h"
#include "theron_v1_us_glyph_vdc.h"
#include "theron_v1_rect_draw.h"

#include <string.h>

#define JP_DRAW_TAG UINT32_C(0x4a445731)

static bool code_is(const uint8_t *track,size_t size,const char *md5,
                    unsigned address,const uint8_t *code,size_t n)
{
    uint8_t actual[32];
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,
        0x81800u+9u*8192u+(address&0x1fffu),actual,n) &&
        !memcmp(actual,code,n);
}

bool theron_v1_scene_draw_jp_read(const uint8_t *track,size_t size,const char *md5,
    const uint8_t *card,size_t card_size,TheronV1SceneDrawJpSource *out)
{
    static const uint8_t setup[]={0xa9,0x06,0x85,0xa0,0x64,0xa3};
    static const uint8_t font[]={0x0a,0x85,0x9b,0x64,0x9c,0x0a,0x26,0x9c,
        0x18,0x65,0x9b,0x85,0x9b,0x62,0x65,0x9c,0x85,0x9c,0xa5,0x9b,
        0x18,0x69,0x00,0x85,0x9b,0xa5,0x9c,0x69,0x80,0x85,0x9c,0xa9};
    static const uint8_t rows[]={0xc2,0x62,0x99,0x02,0x2f,0xb1,0x9b,0xa6,
        0x9d,0xf0,0x09,0x02,0x4a,0x7e,0x02,0x2f,0x88,0xd0,0xf9,0x02,
        0x99,0xfc,0x2e,0xc8,0xc0,0x06};
    static const uint8_t loop[]={0xb1,0x99,0xf0,0x16,0xc9,0x0a,0xf0,0x16,
        0x29,0xff,0x10,0x04,0xaa,0xc8,0xb1,0x99,0x5a,0x20,0x20,0xa1};
    static const uint8_t advance[]={0xc6,0x9f,0xad,0x73,0x28,0x18,0x65,0xa4,
        0x8d,0x73,0x28,0xa5,0x9d,0x18,0x65,0xa4,0xc9,0x08};
    TheronV1SceneDrawJpSource result={0};
    if (!out || !theron_v1_scene_jp_bios_glyph_read(track,size,md5,card,card_size,
            &result.bios) ||
        !theron_v1_jp_bios_glyph_vdc_read(track,size,md5,&result.compositor) ||
        !theron_v1_compact_font_read(track,size,md5,&result.compact) ||
        !code_is(track,size,md5,0xa474,setup,sizeof setup) ||
        !code_is(track,size,md5,0xa497,loop,sizeof loop) ||
        !code_is(track,size,md5,0xa2b6,font,sizeof font) ||
        !code_is(track,size,md5,0xa2da,rows,sizeof rows) ||
        !code_is(track,size,md5,0xa4bb,advance,sizeof advance) ||
        !scene_media_copy_user(track,size,md5,0x81800u+0x842u+12u*8u,
                               result.surface_0c,8u))
        return false;
    result.tag=JP_DRAW_TAG;
    memcpy(result.track02_md5,md5,33u);
    *out=result;
    return true;
}

/* Return one normalized glyph and its source-owned advance. */
static bool glyph(const TheronV1SceneDrawJpSource *s,const uint8_t *text,
    size_t n,size_t *index,const TheronV1SceneDrawJpLive *live,
    const TheronV1SceneJpGlyphCache *cache,bool *bios,uint8_t rows[32],uint8_t *advance)
{
    uint8_t first=text[(*index)++],second=0;
    if (first<0x20u) return false;
    if (first&0x80u) {
        if (*index>=n || !text[*index]) return false;
        second=text[(*index)++];
    }
    *bios=(first&0x80u)!=0 || (live->flags_a3&1u)!=0;
    if (!*bios) {
        if (first>=THERON_V1_COMPACT_FONT_COUNT) return false;
        *advance=6u;
        memcpy(rows,s->compact.rows[first],6u);
    } else {
        bool found=cache ? theron_v1_scene_jp_glyph_cache_get(cache,first,second,rows) :
            theron_v1_scene_jp_bios_glyph(&s->bios,first,second,live->flags_a3,rows);
        if (!found) return false;
        *advance=theron_v1_jp_glyph_prepare(rows,live->fixed_5e6f!=0);
        if (!*advance) return false;
    }
    return true;
}

static bool draw_to_vdc(const TheronV1SceneDrawJpSource *s,
    const TheronV1SceneJpGlyphCache *cache,
    const TheronV1SceneDrawRecordResult *prepared,const uint8_t *text,size_t size,
    const uint8_t *live_surface,size_t surface_size,const TheronV1SceneDrawJpLive *live,
    Theron_V1_VdcDevice *d)
{
    TheronV1RectSurface surface;
    if (!s || s->tag!=JP_DRAW_TAG || !s->compact.ready || !prepared ||
        prepared->text_operand_5cb7!=0x27f3u || prepared->surface_07!=0x0cu ||
        prepared->color_09!=0x80u || prepared->renderer!=0x5e93u ||
        !text || !prepared->written || prepared->written>size || prepared->written>256u ||
        !live_surface || surface_size<8u || memcmp(live_surface,s->surface_0c,8u) ||
        !live || !d || (d->ports.registers[5]&0x1800u) ||
        !theron_v1_rect_surface_decode(live_surface,&surface) || text[prepared->written-1u])
        return false;
    size_t n=prepared->written-1u;
    /* Preflight every glyph and tile before the first VDC operation. */
    for (unsigned pass=0;pass<2u;++pass) {
        size_t index=0, x=live->x;
        while (index<n) {
            uint8_t rows[32],advance; bool bios;
            if (!glyph(s,text,n,&index,live,cache,&bios,rows,&advance)) return false;
            unsigned width=bios?16u:6u, height=bios?16u:6u;
            if (x+width>surface.row_stride_words/2u || x+advance>255u) return false;
            size_t word=(size_t)surface.base_word+(x/8u)*16u+
                (live->y/8u)*(size_t)surface.row_stride_words;
            size_t last=word+((x%8u+width-1u)/8u)*16u+
                ((live->y%8u+height-1u)/8u)*surface.row_stride_words+15u;
            if (last>=THERON_V1_VDC_VRAM_WORDS) return false;
            if (pass) {
                if (bios) {
                    if (!theron_v1_jp_bios_glyph_to_vdc(&s->compositor,d,rows,
                        (uint8_t)(x&7u),(uint8_t)(live->y&7u),(uint16_t)word,
                        surface.row_stride_words,0x80u,live->mask_2875!=0)) return false;
                } else {
                    TheronV1UsGlyphPrepared compact;
                    /* Reuse the same source rows and shifted six-row path. */
                    unsigned c=text[index-1u];
                    if (!theron_v1_us_glyph_prepare(&s->compact,(uint8_t)c,
                        (uint8_t)(x&7u),&compact) ||
                        !theron_v1_us_glyph_to_vdc(d,&compact,(uint8_t)(x&7u),
                        (uint8_t)(live->y&7u),(uint16_t)word,surface.row_stride_words,
                        0x80u,live->mask_2875!=0)) return false;
                }
            }
            x+=advance;
        }
    }
    return true;
}

bool theron_v1_scene_draw_jp_to_vdc(const TheronV1SceneDrawJpSource *s,
    const TheronV1SceneDrawRecordResult *prepared,const uint8_t *text,size_t size,
    const uint8_t *surface,size_t surface_size,const TheronV1SceneDrawJpLive *live,
    Theron_V1_VdcDevice *d)
{
    return draw_to_vdc(s,NULL,prepared,text,size,surface,surface_size,live,d);
}

bool theron_v1_scene_draw_jp_cached_to_vdc(const TheronV1SceneDrawJpSource *s,
    const TheronV1SceneJpGlyphCache *cache,
    const TheronV1SceneDrawRecordResult *prepared,const uint8_t *text,size_t size,
    const uint8_t *surface,size_t surface_size,const TheronV1SceneDrawJpLive *live,
    Theron_V1_VdcDevice *d)
{
    if (!s || !cache || cache->tag!=THERON_V1_JP_SCENE_GLYPH_CACHE_TAG ||
        !memchr(s->track02_md5,0,sizeof s->track02_md5) ||
        !memchr(cache->track02_md5,0,sizeof cache->track02_md5) ||
        strcmp(s->track02_md5,cache->track02_md5)) return false;
    return draw_to_vdc(s,cache,prepared,text,size,surface,surface_size,live,d);
}
