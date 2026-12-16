#include "theron_v1_jp_bios_glyph_vdc.h"
#include "theron_v1_scene_jp_bios_glyph.h"
#include "theron_v1_jp_glyph_prepare.h"
#include "theron_v1_scene_draw_record.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p);
    assert(fread(p,1,(size_t)n,f)==(size_t)n); fclose(f);
    *size=(size_t)n; return p;
}

static void reference(uint8_t *vram,const uint8_t rows[32],unsigned x,unsigned y,
    unsigned base,unsigned stride,uint8_t color,bool preserve)
{
    for (unsigned r=0;r<16u;++r) for (unsigned c=0;c<(x?24u:16u);++c) {
        bool in=c>=x && c<x+16u;
        bool ink=in && (rows[2u*r+(c-x)/8u]&(0x80u>>((c-x)&7u)))!=0;
        unsigned py=y+r;
        unsigned word=base+(py/8u)*stride+(c/8u)*16u+(py&7u);
        uint8_t bit=(uint8_t)(0x80u>>(c&7u));
        for (unsigned plane=0;plane<4u;++plane) {
            unsigned off=2u*(word+(plane>=2u?8u:0u))+(plane&1u);
            bool bg=(color&(1u<<plane))!=0;
            if (ink) {
                vram[off]&=(uint8_t)~bit;
                if (color&(1u<<(plane+4u))) vram[off]|=bit;
            } else if (preserve) {
                if (bg) vram[off]|=bit;
            } else if (in) {
                vram[off]&=(uint8_t)~bit;
                if (bg) vram[off]|=bit;
            }
        }
    }
}

static void check(const char *path,const char *md5,bool raw,const uint8_t *card,size_t card_size)
{
    size_t size; uint8_t *track=read_file(path,&size), rows[32];
    TheronV1SceneJpBiosGlyphSource font;
    TheronV1JpBiosGlyphVdcSource compositor;
    TheronV1SceneDrawRecordSource records;
    assert(theron_v1_scene_jp_bios_glyph_read(track,size,md5,card,card_size,&font));
    assert(theron_v1_jp_bios_glyph_vdc_read(track,size,md5,&compositor));
    assert(theron_v1_scene_draw_record_read(track,size,md5,&records));
    uint8_t page[8192];
    for (unsigned i=0;i<8192u;++i) {
        size_t off=0x81800u+11u*8192u+i;
        size_t pos=raw ? off/2048u*2352u+16u+off%2048u : off-224u*2048u;
        assert(pos<size); page[i]=track[pos];
    }
    Theron_V1_VdcDevice *d=malloc(sizeof *d);
    uint8_t *expected=malloc(THERON_V1_VDC_VRAM_BYTES);
    assert(d && expected);
    unsigned tested=0;
    for (unsigned selector=0;selector<THERON_SCENE_DRAW_DISPATCH_ENTRIES;++selector) {
        if (selector==0x40u) continue;
        uint8_t scratch[256]; TheronV1SceneDrawRecordResult prepared;
        assert(theron_v1_scene_draw_record_prepare(&records,(uint8_t)selector,page,
            sizeof page,0x68,false,scratch,sizeof scratch,&prepared)==THERON_DRAW_RECORD_RENDER);
        for (size_t i=0;i+1u<prepared.written;) {
            uint8_t first=scratch[i++], second=0;
            if (first&128u) { assert(i+1u<prepared.written); second=scratch[i++]; }
            assert(theron_v1_scene_jp_bios_glyph(&font,first,second,1,rows));
            theron_v1_jp_glyph_prepare(rows,false);
            unsigned trials=selector==0u && i==2u?128u:1u;
            for (unsigned t=0;t<trials;++t) {
                unsigned x=trials>1u?t&7u:(selector+i)&7u;
                unsigned y=trials>1u?(t>>3u)&7u:(selector+2u*i)&7u;
                bool preserve=trials>1u?(t&64u)!=0:(selector&1u)!=0;
                uint8_t color=trials>1u?0x80u:0x5au;
                theron_v1_vdc_device_init(d);
                for (unsigned j=0;j<THERON_V1_VDC_VRAM_BYTES;++j)
                    d->vram[j]=(uint8_t)(j*37u+0xa5u);
                memcpy(expected,d->vram,THERON_V1_VDC_VRAM_BYTES);
                reference(expected,rows,x,y,0x100u,448u,color,preserve);
                assert(theron_v1_jp_bios_glyph_to_vdc(&compositor,d,rows,(uint8_t)x,
                    (uint8_t)y,0x100u,448u,color,preserve));
                assert(!memcmp(expected,d->vram,THERON_V1_VDC_VRAM_BYTES));
                ++tested;
            }
        }
    }
    assert(tested>100u);
    memcpy(expected,d->vram,THERON_V1_VDC_VRAM_BYTES);
    assert(!theron_v1_jp_bios_glyph_to_vdc(&compositor,d,rows,8,0,0,448,0x80,false));
    assert(!theron_v1_jp_bios_glyph_to_vdc(&compositor,d,rows,1,1,0x7ff8,448,0x80,false));
    assert(!memcmp(expected,d->vram,THERON_V1_VDC_VRAM_BYTES));
    free(expected); free(d); free(track);
}

int main(int argc,char **argv)
{
    if (argc!=4) return 77;
    size_t card_size; uint8_t *card=read_file(argv[3],&card_size);
    check(argv[1],THERON_TRACK02_MD5_JP_BIN,true,card,card_size);
    check(argv[2],THERON_TRACK02_MD5_JP_ISO,false,card,card_size);
    free(card);
    puts("PASS: authentic JP BIOS glyphs composited to VDC for BIN and ISO");
    return 0;
}
