#include "theron_v1_scene_us_message_glyph.h"
#include "theron_v1_rect_draw.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint8_t expected[THERON_V1_VDC_VRAM_BYTES];
static unsigned writes;
static void observe(void *context,uint16_t address,uint16_t word)
{
    (void)context; (void)address; (void)word; ++writes;
}

/* Independent pixel reference for the source's six-row planar operation.
 * The initial VRAM is a test fixture, and all glyphs and coordinates come
 * from the authenticated US media. */
static void reference(const TheronV1SceneMessagePlan *plan,
    const TheronV1CompactFont *font,const TheronV1RectSurface *surface,
    uint8_t color,bool preserve)
{
    unsigned offset=0;
    for (unsigned l=0;l<plan->line_count;++l) {
        const TheronV1SceneMessageLine *line=&plan->lines[l];
        for (unsigned g=0;g<line->glyphs;++g) {
            uint8_t c=plan->scratch[offset++];
            unsigned x=line->x+6u*g, y=line->y;
            for (unsigned row=0;row<6u;++row) {
                unsigned py=y+row;
                for (unsigned px=(x/8u)*8u;px<=((x+5u)/8u)*8u+7u;++px) {
                    bool inside=px>=x && px<x+6u;
                    bool ink=px>=x && px<x+8u &&
                        (font->rows[c][row] & (0x80u>>(px-x)));
                    unsigned word=surface->base_word+(py/8u)*surface->row_stride_words+
                        (px/8u)*16u+(py&7u);
                    unsigned bit=7u-(px&7u);
                    for (unsigned plane=0;plane<4u;++plane) {
                        unsigned byte=2u*(word+(plane/2u)*8u)+plane%2u;
                        assert(byte<sizeof expected);
                        uint8_t mask=(uint8_t)(1u<<bit);
                        if (preserve) {
                            if (color&(1u<<plane)) expected[byte]|=mask;
                        } else if (inside) {
                            if (color&(1u<<plane)) expected[byte]|=mask;
                            else expected[byte]&=(uint8_t)~mask;
                        }
                        if (ink) {
                            if (color&(0x10u<<plane)) expected[byte]|=mask;
                            else expected[byte]&=(uint8_t)~mask;
                        }
                    }
                }
            }
        }
        assert(!plan->scratch[offset]); ++offset;
    }
}

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneRecordStreams streams;
    TheronV1SceneMessageLayout layout;
    TheronV1SceneUsMessageGlyphSource source;
    TheronV1SceneSurfaces surfaces;
    TheronV1CompactFont font;
    assert(theron_v1_scene_record_streams_read_us(raw,(size_t)len,md5,&streams));
    assert(theron_v1_scene_message_layout_read(raw,(size_t)len,md5,&layout));
    assert(theron_v1_scene_us_message_glyph_source_read(raw,(size_t)len,md5,&source));
    assert(theron_v1_scene_read_surfaces(raw,(size_t)len,md5,&surfaces));
    assert(theron_v1_compact_font_read(raw,(size_t)len,md5,&font));
    TheronV1SceneUsMessageGlyphSource old=source;
    assert(!theron_v1_scene_us_message_glyph_source_read(raw,(size_t)len,"invalid",&source));
    assert(source.ready==old.ready && source.advance==old.advance);
    free(raw);
    assert(source.advance==6);
    unsigned tested=0;
    for (unsigned index=0;index<17u;++index) {
        TheronV1SceneMessagePlan plan;
        if (!theron_v1_scene_message_plan(&layout,&streams,index,&plan)) continue;
        for (unsigned surface_index=0;surface_index<=2u;surface_index+=2u)
            for (unsigned preserve=0;preserve<2u;++preserve) {
                TheronV1RectSurface surface;
                assert(theron_v1_rect_surface_decode(surfaces.entries[surface_index],&surface));
                theron_v1_vdc_device_init(&device);
                for (size_t j=0;j<sizeof device.vram;++j)
                    device.vram[j]=(uint8_t)(j*31u+17u);
                memcpy(expected,device.vram,sizeof expected);
                theron_v1_vdc_device_set_vwr_observer(&device,observe,NULL);
                before=device; writes=0;
                TheronV1SceneMessagePlan bad=plan;
                bad.lines[0].text_pointer++;
                assert(!theron_v1_scene_us_message_to_vdc(&device,&source,&layout,&bad,
                    &font,&surfaces,surface_index,0x12,preserve));
                assert(!writes && !memcmp(&before,&device,sizeof device));
                assert(!theron_v1_scene_us_message_to_vdc(&device,&source,&layout,&plan,
                    &font,&surfaces,11u,0x12,preserve));
                assert(!writes && !memcmp(&before,&device,sizeof device));
                uint8_t color=preserve?0xa5u:0x12u;
                reference(&plan,&font,&surface,color,preserve);
                assert(theron_v1_scene_us_message_to_vdc(&device,&source,&layout,&plan,
                    &font,&surfaces,surface_index,color,preserve));
                assert(writes && !memcmp(expected,device.vram,sizeof expected));
                ++tested;
            }
    }
    assert(tested==24u);
    printf("PASS: US source message glyphs, %u bounded surface/mask cases\n",tested);
}
int main(int argc,char **argv)
{
    if (argc!=5) return 77;
    check(argv[1],argv[2]); check(argv[3],argv[4]);
    return 0;
}
