#include "theron_v1_scene_draw_jp.h"
#include "theron_v1_jp_glyph_prepare.h"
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

static void pixel(uint8_t *vram,unsigned x,unsigned y,bool ink,bool preserve)
{
    if (!ink && preserve) return;
    unsigned word=0x6580u+(y/8u)*448u+(x/8u)*16u+(y&7u);
    uint8_t bit=(uint8_t)(0x80u>>(x&7u));
    for (unsigned plane=0;plane<4u;++plane) {
        unsigned off=2u*(word+(plane>=2u?8u:0u))+(plane&1u);
        vram[off]&=(uint8_t)~bit;
        if (plane==3u && ink) vram[off]|=bit;
    }
}

static void check(const char *path,const char *md5,bool raw,const uint8_t *card,size_t card_size)
{
    size_t size; uint8_t *track=read_file(path,&size);
    TheronV1SceneDrawJpSource source;
    TheronV1SceneDrawRecordSource records;
    assert(theron_v1_scene_draw_jp_read(track,size,md5,card,card_size,&source));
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
    unsigned rendered=0, rejected=0;
    for (unsigned selector=0;selector<THERON_SCENE_DRAW_DISPATCH_ENTRIES;++selector) {
        if (selector==0x40u) continue;
        uint8_t scratch[256]; TheronV1SceneDrawRecordResult prepared;
        assert(theron_v1_scene_draw_record_prepare(&records,(uint8_t)selector,page,
            sizeof page,0x68,false,scratch,sizeof scratch,&prepared)==THERON_DRAW_RECORD_RENDER);
        for (unsigned trial=0;trial<4u;++trial) {
            TheronV1SceneDrawJpLive live={(uint8_t)(trial?7u:0u),
                (uint8_t)(trial&1u?5u:0u),(uint8_t)(trial&1u),0,(uint8_t)(trial>=2u)};
            theron_v1_vdc_device_init(d);
            for (unsigned j=0;j<THERON_V1_VDC_VRAM_BYTES;++j) d->vram[j]=(uint8_t)(j*37u+0xa5u);
            memcpy(expected,d->vram,THERON_V1_VDC_VRAM_BYTES);
            size_t i=0; unsigned x=live.x; bool fits=true;
            while (i+1u<prepared.written) {
                uint8_t first=scratch[i++], second=0, rows[32], advance;
                bool bios=(first&128u)!=0;
                if (bios) { assert(i+1u<prepared.written); second=scratch[i++]; }
                if (bios) {
                    assert(theron_v1_scene_jp_bios_glyph(&source.bios,first,second,0,rows));
                    advance=theron_v1_jp_glyph_prepare(rows,live.fixed_5e6f!=0);
                } else {
                    assert(first>=0x20 && first<THERON_V1_COMPACT_FONT_COUNT);
                    memcpy(rows,source.compact.rows[first],6); advance=6;
                }
                unsigned width=bios?16u:6u, height=bios?16u:6u;
                if (x+width>224u || x+advance>255u) { fits=false; break; }
                for (unsigned r=0;r<height;++r) for (unsigned c=0;c<width;++c) {
                    bool ink=bios ? (rows[2u*r+c/8u]&(0x80u>>(c&7u)))!=0 :
                                    (rows[r]&(0x80u>>c))!=0;
                    pixel(expected,x+c,live.y+r,ink,live.mask_2875!=0);
                }
                x+=advance;
            }
            bool ok=theron_v1_scene_draw_jp_to_vdc(&source,&prepared,scratch,
                sizeof scratch,source.surface_0c,8,&live,d);
            assert(ok==fits);
            if (fits) {
                assert(!memcmp(expected,d->vram,THERON_V1_VDC_VRAM_BYTES)); ++rendered;
            } else {
                ++rejected;
                for (unsigned j=0;j<THERON_V1_VDC_VRAM_BYTES;++j)
                    assert(d->vram[j]==(uint8_t)(j*37u+0xa5u));
            }
        }
        if (prepared.written>2u) {
            TheronV1SceneDrawJpLive live={0,0,0,0,0};
            uint8_t first=scratch[0], second=scratch[1]; scratch[0]=0x80u; scratch[1]=0x40u;
            memcpy(expected,d->vram,THERON_V1_VDC_VRAM_BYTES);
            assert(!theron_v1_scene_draw_jp_to_vdc(&source,&prepared,scratch,
                sizeof scratch,source.surface_0c,8,&live,d));
            assert(!memcmp(expected,d->vram,THERON_V1_VDC_VRAM_BYTES));
            scratch[0]=first; scratch[1]=second;
        }
    }
    assert(rendered>0);
    printf("PASS: %u JP record trials rendered, %u bounded rejections\n",rendered,rejected);
    free(expected); free(d); free(track);
}

int main(int argc,char **argv)
{
    if (argc!=4) return 77;
    size_t card_size; uint8_t *card=read_file(argv[3],&card_size);
    check(argv[1],THERON_TRACK02_MD5_JP_BIN,true,card,card_size);
    check(argv[2],THERON_TRACK02_MD5_JP_ISO,false,card,card_size);
    free(card); return 0;
}
