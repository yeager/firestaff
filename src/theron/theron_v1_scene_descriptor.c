#include "theron_v1_scene_descriptor.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define DESCRIPTOR_TAG UINT32_C(0x44455331)
static const uint8_t descriptor_code[] = {
    0x64,0x27,0x86,0xa0,0x84,0xa1,0xa0,0x03,0xb1,0x01,0xaa,0xc8,
    0xb1,0x01,0x85,0x98,0x10,0x11,0x29,0x01,0x9f,0x98,0x07,0xa5,
    0x28,0x8f,0x98,0x02,0x49,0x01,0x85,0x27,0x8a,0x80,0x1b,0xc5,
    0x28,0xd0,0x06,0xc8,0xc8,0xc8,0x8a,0x80,0x11,0xa9,0x01,0x85,
    0x27,0xc8,0xb1,0x01,0x85,0xa0,0xc8,0xb1,0x01,0x85,0xa1,0xc8,
    0xb1,0x01,0x85,0x9f,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0x3f,
    0x98,0x0a,0xc8,0xb1,0x01,0x85,0xa2,0xc8,0xb1,0x01,0x85,0xa3,
    0x9c,0x22,0x27,0x9c,0x23,0x27,0x9c,0x24,0x27,0x5f,0x98,0x19,
    0xc8,0xb1,0x01,0x8d,0x22,0x27,0x10,0x03,0xce,0x23,0x27,0xc8,
    0xb1,0x01,0xaf,0x98,0x05,0x8d,0x24,0x27,0x80,0x03,0x8d,0x2a,
    0x27,0xc8,0x8c,0x2b,0x27,0x4f,0x98,0x12,0x0e,0x22,0x27,0x2e,
    0x23,0x27,0x0e,0x22,0x27,0x2e,0x23,0x27,0x0e,0x22,0x27,0x2e,
    0x23,0x27,0xa5,0x07,0x0a,0x0a,0x0a,0x8d,0x9f,0x27,0xaa,0xbd,
    0x42,0x48,0x85,0x26,0x64,0x23,0x64,0x24,0xc2,0xb1,0xa0,0x85,
    0x25,0xc8,0xb1,0xa0,0x85,0x90,0xc8,0xb1,0xa0,0x85,0x91,0xc8,
    0xb1,0xa0,0x85,0x92,0xc8,0xb1,0xa0,0x85,0x93,0xc8,0x60,
};
static const uint8_t mapper_code[] = {
    0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60,
    0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60
};

bool theron_v1_scene_descriptor_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneDescriptorSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    uint8_t expected[sizeof descriptor_code], actual[sizeof descriptor_code];
    memcpy(expected,descriptor_code,sizeof expected);
    if (us) {
        expected[0x41]=0xed; /* JSR $44ED instead of $44E7 */
        expected[0x45]=0xf7; /* JSR $44F7 instead of $44F1 */
        expected[0x9c]=0x48; /* LDA $4848,X instead of $4842,X */
    }
    if (!scene_media_copy_user(track,size,md5,base+8192u+0x200u,actual,sizeof actual) ||
        memcmp(expected,actual,sizeof actual) ||
        !scene_media_copy_user(track,size,md5,base+(jp ? 0x4e7u : 0x4edu),
                               actual,sizeof mapper_code) ||
        memcmp(actual,mapper_code,sizeof mapper_code)) return false;
    TheronV1SceneDescriptorSource r={.jp=jp,.tag=DESCRIPTOR_TAG};
    memcpy(r.track02_md5,md5,33); *out=r;
    return true;
}

static uint8_t rd(const TheronV1BitmapBlockBus *b,unsigned a)
{
    return b->read(b->context,(uint16_t)a);
}

static void wr(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v)
{
    b->write(b->context,(uint16_t)a,v);
}

static uint8_t zp(const TheronV1BitmapBlockBus *b,unsigned a)
{
    return rd(b,0x2000u+a);
}

static void put(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v)
{
    wr(b,0x2000u+a,v);
}

static uint8_t indexed(const TheronV1BitmapBlockBus *b,unsigned pointer,uint8_t y)
{
    uint16_t p=zp(b,pointer);
    p|=(uint16_t)zp(b,(uint8_t)(pointer+1u))<<8;
    return rd(b,(uint16_t)(p+y));
}

bool theron_v1_scene_descriptor_decode(const TheronV1SceneDescriptorSource *s,
    const TheronV1BitmapBlockBus *b, TheronV1SceneMapMpr map_mpr,
    uint8_t x, uint8_t y, bool decimal, TheronV1SceneDescriptorResult *out)
{
    if (!s || s->tag!=DESCRIPTOR_TAG || !b || !b->read || !b->write ||
        !map_mpr || decimal || !out) return false;

    /* $C200 saves the descriptor pointer, then reads the caller's
     * inline flags through $01/$02. */
    put(b,0x27,0); put(b,0xa0,x); put(b,0xa1,y);
    uint8_t iy=3, first=indexed(b,1,iy++);
    uint8_t flags=indexed(b,1,iy);
    put(b,0x98,flags);
    uint8_t bank;
    if (flags&0x80u) {
        uint8_t bit=flags&1u;
        if (!(flags&2u)) {
            bit=zp(b,0x28);
            if (!(flags&1u)) bit^=1u;
        }
        put(b,0x27,bit);
        bank=first;
    } else if (flags==zp(b,0x28)) {
        iy=(uint8_t)(iy+3u);
        bank=first;
    } else {
        put(b,0x27,1);
        put(b,0xa0,indexed(b,1,++iy));
        put(b,0xa1,indexed(b,1,++iy));
        bank=indexed(b,1,++iy);
    }
    put(b,0x9f,bank);
    uint8_t base=zp(b,0);
    uint8_t m3=(uint8_t)(bank+base);
    uint8_t m4=(uint8_t)((uint8_t)(bank+1u)+base);
    map_mpr(b->context,3,m3);
    map_mpr(b->context,4,m4);

    if (flags&8u) {
        put(b,0xa2,indexed(b,1,++iy));
        put(b,0xa3,indexed(b,1,++iy));
    }
    wr(b,0x2722,0); wr(b,0x2723,0); wr(b,0x2724,0);
    if (flags&0x20u) {
        uint8_t value=indexed(b,1,++iy);
        wr(b,0x2722,value);
        if (value&0x80u) wr(b,0x2723,0xff);
        value=indexed(b,1,++iy);
        wr(b,(flags&4u) ? 0x272a : 0x2724,value);
    }
    wr(b,0x272b,++iy);
    if (flags&0x10u) {
        uint16_t value=rd(b,0x2722)|((unsigned)rd(b,0x2723)<<8);
        value=(uint16_t)(value<<3u);
        wr(b,0x2722,(uint8_t)value);
        wr(b,0x2723,(uint8_t)(value>>8));
    }
    x=(uint8_t)(zp(b,7)<<3u);
    wr(b,0x279f,x);
    put(b,0x26,rd(b,(uint16_t)((s->jp ? 0x4842u : 0x4848u)+x)));
    put(b,0x23,0); put(b,0x24,0);
    uint16_t ptr=zp(b,0xa0)|((unsigned)zp(b,0xa1)<<8);
    uint8_t a=rd(b,ptr); put(b,0x25,a);
    a=rd(b,(uint16_t)(ptr+1u)); put(b,0x90,a);
    a=rd(b,(uint16_t)(ptr+2u)); put(b,0x91,a);
    a=rd(b,(uint16_t)(ptr+3u)); put(b,0x92,a);
    a=rd(b,(uint16_t)(ptr+4u)); put(b,0x93,a);
    TheronV1SceneDescriptorResult r={a,x,5,m3,m4};
    *out=r;
    return true;
}
