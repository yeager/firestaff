#include "theron_v1_jp_bios_glyph_vdc.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define JP_VDC_TAG UINT32_C(0x4a564431)

static bool code_is(const uint8_t *track,size_t size,const char *md5,
                    unsigned address,const uint8_t *code,size_t n)
{
    uint8_t actual[32];
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,
        0x81800u+9u*8192u+(address&0x1fffu),actual,n) &&
        !memcmp(actual,code,n);
}

bool theron_v1_jp_bios_glyph_vdc_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1JpBiosGlyphVdcSource *out)
{
    static const uint8_t shift[]={0xc2,0x82,0xb1,0x9b,0xc8,0x9d,0xfc,0x2e,
        0xb1,0x9b,0xc8,0x9d,0x0c,0x2f,0x62,0x9d,0x1c,0x2f};
    static const uint8_t top[]={0xa6,0x9d,0xbd,0x10,0xa1,0xc2,0x20,0x57,
        0xa3,0x20,0xfb,0xa3,0x62,0xa0,0x10,0x20,0x57,0xa3};
    static const uint8_t middle[]={0xa6,0x9d,0xbd,0x10,0xa1,0xa0,0x08,0x20,
        0x3e,0xa3,0x20,0xfb,0xa3,0x62,0xa0,0x18,0x20,0x3e,0xa3};
    static const uint8_t io[]={0x78,0x03,0x01,0x73,0x93,0x20,0x02,0x00,
        0x02,0x00,0x03,0x02,0xf3,0x02,0x00,0x62,0x20,0x20,0x00};
    TheronV1JpBiosGlyphVdcSource result={0};
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !code_is(track,size,md5,0xa209,shift,sizeof shift) ||
        !code_is(track,size,md5,0xa230,top,sizeof top) ||
        !code_is(track,size,md5,0xa258,middle,sizeof middle) ||
        !code_is(track,size,md5,0xa37a,io,sizeof io) ||
        !code_is(track,size,md5,0xa37a,io,sizeof io) ||
        !scene_media_copy_user(track,size,md5,0x81800u+9u*8192u+0x110u,
                               result.left_mask,8u) ||
        !scene_media_copy_user(track,size,md5,0x81800u+9u*8192u+0x118u,
                               result.right_mask,8u))
        return false;
    result.tag=JP_VDC_TAG;
    *out=result;
    return true;
}

static void address(Theron_V1_VdcDevice *d,uint8_t reg,uint16_t word)
{
    theron_v1_vdc_device_write(d,0,reg,NULL);
    theron_v1_vdc_device_write(d,2,(uint8_t)word,NULL);
    theron_v1_vdc_device_write(d,3,(uint8_t)(word>>8),NULL);
}

bool theron_v1_jp_bios_glyph_to_vdc(const TheronV1JpBiosGlyphVdcSource *source,
    Theron_V1_VdcDevice *d,const uint8_t rows[32],uint8_t x,uint8_t y,
    uint16_t base,uint16_t stride,uint8_t color,bool preserve)
{
    if (!source || source->tag!=JP_VDC_TAG || !d || !rows || x>7u || y>7u ||
        (d->ports.registers[5]&0x1800u)) return false;
    unsigned columns=x?3u:2u, bands=y?3u:2u;
    uint16_t words[3][3];
    for (unsigned b=0;b<bands;++b) for (unsigned c=0;c<columns;++c) {
        size_t word=(size_t)base+(size_t)b*stride+c*16u;
        if (word>THERON_V1_VDC_VRAM_WORDS-16u) return false;
        words[b][c]=(uint16_t)word;
    }
    for (unsigned b=0;b<bands;++b) for (unsigned c=0;c<columns;++c) {
        uint8_t tile[32];
        uint8_t mask=preserve?0xffu:c==0?source->left_mask[x]:
            c==1?0u:source->right_mask[x];
        uint8_t bg_mask=preserve?0xffu:(uint8_t)~mask;
        unsigned start=b==0?y:0u;
        unsigned first=b==0?0u:b==1?8u-y:16u-y;
        unsigned count=b==0?8u-y:b==1?8u:y;
        address(d,1,words[b][c]);
        theron_v1_vdc_device_write(d,0,2,NULL);
        for (unsigned j=0;j<32u;++j)
            if (!theron_v1_vdc_device_read_vrr(d,(uint8_t)(2u+(j&1u)),&tile[j]))
                return false;
        for (unsigned i=0;i<count;++i) {
            unsigned row=first+i;
            uint32_t shifted=((uint32_t)rows[2u*row]<<16) |
                             ((uint32_t)rows[2u*row+1u]<<8);
            shifted >>= x;
            uint8_t bits=(uint8_t)(shifted>>(16u-8u*c));
            for (unsigned plane=0;plane<4u;++plane) {
                unsigned off=(plane/2u)*16u+(start+i)*2u+plane%2u;
                uint8_t value=tile[off]&mask;
                if (color&(1u<<plane)) value|=bg_mask;
                value&=(uint8_t)~bits;
                if (color&(1u<<(plane+4u))) value|=bits;
                tile[off]=value;
            }
        }
        address(d,0,words[b][c]);
        theron_v1_vdc_device_write(d,0,2,NULL);
        for (unsigned j=0;j<32u;++j)
            theron_v1_vdc_device_write(d,(uint8_t)(2u+(j&1u)),tile[j],NULL);
    }
    return true;
}
