#include "theron_v1_scene_draw_us.h"
#include "theron_v1_dungeon_handoff.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void reference(uint8_t *vram,const TheronV1SceneDrawUsSource *source,
    const uint8_t *text,size_t n,TheronV1SceneDrawUsLive live)
{
    for (size_t i=0;i<n;++i) for (unsigned row=0;row<6u;++row)
        for (unsigned col=0;col<6u;++col) {
            unsigned x=live.x+(unsigned)i*6u+col, y=live.y+row;
            bool foreground=(source->font.rows[text[i]][row]&(0x80u>>col))!=0;
            if (live.mask_2875 && !foreground) continue;
            unsigned word=0x6800u+(y/8u)*448u+(x/8u)*16u+(y&7u);
            uint8_t bit=(uint8_t)(0x80u>>(x&7u));
            for (unsigned plane=0;plane<4u;++plane) {
                unsigned byte=2u*(word+(plane>=2u?8u:0u))+(plane&1u);
                vram[byte]&=(uint8_t)~bit;
                if (plane==3u && foreground) vram[byte]|=bit;
            }
        }
}

static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(media,(size_t)length,md5));
    TheronV1SceneDrawUsSource source;
    if (jp) {
        assert(!theron_v1_scene_draw_us_read(media,(size_t)length,md5,&source));
        free(media); return;
    }
    TheronV1SceneDrawRecordSource records;
    assert(theron_v1_scene_draw_us_read(media,(size_t)length,md5,&source));
    assert(theron_v1_scene_draw_record_read(media,(size_t)length,md5,&records));
    uint8_t *page=malloc(8192u),*expected=malloc(THERON_V1_VDC_VRAM_BYTES);
    Theron_V1_VdcDevice *device=malloc(sizeof *device);
    assert(page && expected && device);
    for (unsigned i=0;i<8192u;++i) {
        size_t off=0x82000u+11u*8192u+i;
        size_t pos=raw ? off/2048u*2352u+16u+off%2048u : off-225u*2048u;
        assert(pos<(size_t)length); page[i]=media[pos];
    }
    unsigned drawn=0;
    for (unsigned selector=0;selector<THERON_SCENE_DRAW_DISPATCH_ENTRIES;++selector) {
        if (selector==0x40u) continue;
        uint8_t scratch[256];
        TheronV1SceneDrawRecordResult prepared;
        assert(theron_v1_scene_draw_record_prepare(&records,(uint8_t)selector,page,8192,
            0x68,false,scratch,sizeof scratch,&prepared)==THERON_DRAW_RECORD_RENDER);
        for (unsigned trial=0;trial<6u;++trial) {
            TheronV1SceneDrawUsLive live={
                (uint8_t)(trial<2u?0u:trial<4u?7u:128u),
                (uint8_t)(trial&1u?5u:0u),(uint8_t)(trial&1u)};
            theron_v1_vdc_device_init(device);
            for (unsigned i=0;i<THERON_V1_VDC_VRAM_BYTES;++i)
                device->vram[i]=(uint8_t)(i*37u+0xa5u);
            memcpy(expected,device->vram,THERON_V1_VDC_VRAM_BYTES);
            reference(expected,&source,scratch,prepared.written-1u,live);
            assert(theron_v1_scene_draw_us_to_vdc(&source,&prepared,scratch,
                sizeof scratch,source.surface_0c,8,&live,device));
            assert(!memcmp(expected,device->vram,THERON_V1_VDC_VRAM_BYTES));
            ++drawn;
        }
        if (prepared.written>1u) {
            TheronV1SceneDrawUsLive live={0,0,0};
            memcpy(expected,device->vram,THERON_V1_VDC_VRAM_BYTES);
            uint8_t saved=scratch[0]; scratch[0]=0x0a;
            assert(!theron_v1_scene_draw_us_to_vdc(&source,&prepared,scratch,
                sizeof scratch,source.surface_0c,8,&live,device));
            scratch[0]=saved;
            live.x=223;
            assert(!theron_v1_scene_draw_us_to_vdc(&source,&prepared,scratch,
                sizeof scratch,source.surface_0c,8,&live,device));
            assert(!memcmp(expected,device->vram,THERON_V1_VDC_VRAM_BYTES));
        }
    }
    assert(drawn==6u*(THERON_SCENE_DRAW_DISPATCH_ENTRIES-1u));
    free(device); free(expected); free(page); free(media);
}

int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true,true); check(argv[3],argv[4],true,false);
    check(argv[5],argv[6],false,true); check(argv[7],argv[8],false,false);
    puts("PASS: authentic US ordinary text VDC pixels, JP excluded");
    return 0;
}
