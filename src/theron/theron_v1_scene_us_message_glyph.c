#include "theron_v1_scene_us_message_glyph.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_rect_draw.h"
#include "theron_v1_us_glyph_vdc.h"
#include <stdlib.h>
#include <string.h>

static bool code_is(const uint8_t *track,size_t size,const char *md5,
                    unsigned bank,unsigned address,const uint8_t *code,size_t n)
{
    uint8_t actual[32];
    size_t offset=0x82000u+(bank-0x68u)*8192u+(address&0x1fffu);
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,offset,actual,n) &&
        !memcmp(actual,code,n);
}

bool theron_v1_scene_us_message_glyph_source_read(const uint8_t *track,
    size_t size,const char *md5,TheronV1SceneUsMessageGlyphSource *out)
{
    static const uint8_t wrapper[]={0x20,0x83,0x59,0x43,0x20,0x48,0xa9,0x09,
        0x20,0x01,0x45,0x43,0x10,0x48,0xad,0x73,0x28,0x48,0xa5,0x9f,0x48,
        0x20,0x0a,0xa3,0x20,0x19,0xa3};
    static const uint8_t cursor[]={0x73,0x8e,0x20,0x09,0x2f,0x18,0x00,
        0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,0x8b};
    static const uint8_t loop[]={0x44,0xe3,0xc2,0xb1,0x99,0xf0,0x18,0xc9,
        0x0a,0xf0,0x18,0xc9,0x0d,0xd0,0x06,0x5a,0x20,0x91,0xa2,0x80,
        0x06,0x5a,0x20,0x10,0xa1,0x44,0x0e};
    static const uint8_t address[]={0x0a,0x0a,0x0a,0xaa,0xbd,0x4a,0x48,
        0x85,0x93,0xbd,0x4b,0x48,0x85,0x94,0xa5,0x9d,0x29,0xf8,0x64,0x97,
        0x0a,0x26,0x97,0x18,0x65,0x93,0x85,0x93,0xa5,0x97,0x65,0x94};
    static const uint8_t advance[]={0xa9,0x06,0x85,0xa0,0x64,0xa3};
    static const uint8_t glyph[]={0x48,0xa5,0x07,0xc9,0x0b,0xd0,0x07,0xa5,
        0x9f,0xd0,0x03,0x20,0x91,0xa2,0x68,0xa4,0xa0,0x84,0xa4};
    static const uint8_t step[]={0xc6,0x9f,0xad,0x73,0x28,0x18,0x65,0xa4,
        0x8d,0x73,0x28,0xa5,0x9d,0x18,0x65,0xa4,0xc9,0x08};
    if (!track || !md5 || !out ||
        (strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !code_is(track,size,md5,0x68,0x5e60,wrapper,sizeof wrapper) ||
        !code_is(track,size,md5,0x71,0xa30a,cursor,sizeof cursor) ||
        !code_is(track,size,md5,0x71,0xa319,loop,sizeof loop) ||
        !code_is(track,size,md5,0x71,0xa2a4,address,sizeof address) ||
        !code_is(track,size,md5,0x71,0xa2f7,advance,sizeof advance) ||
        !code_is(track,size,md5,0x71,0xa110,glyph,sizeof glyph) ||
        !code_is(track,size,md5,0x71,0xa342,step,sizeof step)) return false;
    *out=(TheronV1SceneUsMessageGlyphSource){true,6};
    return true;
}

static bool draw(Theron_V1_VdcDevice *device,const TheronV1SceneUsMessageGlyphSource *source,
    const TheronV1SceneMessagePlan *plan,const TheronV1CompactFont *font,
    const TheronV1RectSurface *surface,uint8_t color,bool preserve)
{
    unsigned expected_offset=0;
    for (unsigned l=0;l<plan->line_count;++l) {
        const TheronV1SceneMessageLine *line=&plan->lines[l];
        if (line->text_pointer != 0x27f3u+expected_offset ||
            expected_offset>=sizeof plan->scratch || line->glyphs>14u) return false;
        size_t base=(size_t)surface->base_word+(line->x&0xf8u)*2u+
            (line->y/8u)*surface->row_stride_words;
        if (base>=THERON_V1_VDC_VRAM_WORDS) return false;
        TheronV1UsGlyphCursor cursor={(uint16_t)base,(uint8_t)(line->x&7u),
                                      line->x,line->glyphs};
        for (unsigned i=0;i<line->glyphs;++i) {
            if (expected_offset>=sizeof plan->scratch) return false;
            uint8_t c=plan->scratch[expected_offset++];
            /* Only the printable source alphabet is admitted. */
            if (c<0x20u || c>0x5fu) return false;
            unsigned x=(unsigned)line->x+i*source->advance;
            if (x+8u>surface->row_stride_words/2u) return false;
            size_t word=(size_t)surface->base_word+(x/8u)*16u+
                (line->y/8u)*surface->row_stride_words;
            size_t last=word+((x&7u)>=3u?16u:0u)+
                ((line->y&7u)>=3u?surface->row_stride_words:0u)+15u;
            if (last>=THERON_V1_VDC_VRAM_WORDS || cursor.tile_word!=word) return false;
            TheronV1UsGlyphPrepared glyph;
            if (!theron_v1_us_glyph_prepare(font,c,cursor.x_offset,&glyph) ||
                !theron_v1_us_glyph_to_vdc(device,&glyph,cursor.x_offset,line->y&7u,
                    cursor.tile_word,surface->row_stride_words,color,preserve) ||
                !theron_v1_us_glyph_advance(&cursor,source->advance)) return false;
        }
        if (expected_offset>=sizeof plan->scratch || plan->scratch[expected_offset])
            return false;
        ++expected_offset;
    }
    return true;
}

bool theron_v1_scene_us_message_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneUsMessageGlyphSource *source,
    const TheronV1SceneMessageLayout *layout,const TheronV1SceneMessagePlan *plan,
    const TheronV1CompactFont *font,const TheronV1SceneSurfaces *surfaces,
    unsigned surface_index,uint8_t color,bool preserve_mask)
{
    TheronV1RectSurface surface;
    if (!device || !source || !source->ready || source->advance!=6u ||
        !layout || !layout->ready || layout->jp || !plan ||
        !plan->line_count || plan->line_count>7u || !font || !font->ready ||
        !surfaces || surface_index>=THERON_V1_SCENE_SURFACE_ENTRIES ||
        !theron_v1_rect_surface_decode(surfaces->entries[surface_index],&surface) ||
        (device->ports.registers[5]&0x1800u)) return false;
    Theron_V1_VdcDevice *trial=malloc(sizeof *trial);
    if (!trial) return false;
    *trial=*device;
    trial->vwr_observer=NULL;
    trial->vwr_observer_context=NULL;
    bool valid=draw(trial,source,plan,font,&surface,color,preserve_mask);
    free(trial);
    if (!valid) return false;
    return draw(device,source,plan,font,&surface,color,preserve_mask);
}
