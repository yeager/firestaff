#include "theron_v1_scene_clip_prefix.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define CLIP_TAG UINT32_C(0x434c5031)
static const uint8_t clip_code[] = {
    0xf3,0x1d,0x41,0x62,0x20,0x20,0x00,0x20,0x00,0xc2,0xb1,0xa0,
    0x85,0x9d,0xc8,0x84,0x20,0x18,0x62,0x0f,0x9d,0x02,0x69,0x02,
    0x1f,0x9d,0x02,0x69,0x02,0x2f,0x9d,0x02,0x69,0x02,0x3f,0x9d,
    0x02,0x69,0x02,0x4f,0x9d,0x02,0x69,0x02,0x3a,0x3a,0x85,0x9c,
    0x20,0xbf,0xc2,0x18,0xa5,0x90,0xae,0x23,0x27,0x10,0x10,0x6d,
    0x22,0x27,0xb0,0x18,0x49,0xff,0x1a,0x4a,0x4a,0x4a,0x85,0x23,
    0x62,0x80,0x0d,0x6d,0x22,0x27,0xb0,0x05,0xcd,0x1e,0x27,0x90,
    0x03,0xa9,0x00,0x60,0x85,0x90,
};
static const uint8_t flip_code[] = {
    0x0f,0x27,0x0f,0xa9,0xdf,0x38,0xe5,0x90,0xaa,0xa9,0xdf,0x38,
    0xe5,0x91,0x85,0x90,0x86,0x91,0x60,
};

bool theron_v1_scene_clip_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneClipSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=(jp ? 0x81800u : 0x82000u)+8192u;
    uint8_t check[sizeof clip_code];
    if (!scene_media_copy_user(track,size,md5,base+0x39eu,check,sizeof clip_code) ||
        memcmp(check,clip_code,sizeof clip_code) ||
        !scene_media_copy_user(track,size,md5,base+0x2bfu,check,sizeof flip_code) ||
        memcmp(check,flip_code,sizeof flip_code)) return false;
    TheronV1SceneClipSource r={.tag=CLIP_TAG};
    memcpy(r.track02_md5,md5,33); *out=r;
    return true;
}

static bool valid(const TheronV1SceneClipSource *source,
                  const TheronV1BitmapBlockBus *bus, bool decimal)
{
    return source && source->tag==CLIP_TAG && bus && bus->read &&
           bus->write && !decimal;
}

static uint8_t read_zp(const TheronV1BitmapBlockBus *bus, unsigned a)
{
    return bus->read(bus->context,(uint16_t)(0x2000u+a));
}

static void write_zp(const TheronV1BitmapBlockBus *bus, unsigned a, uint8_t v)
{
    bus->write(bus->context,(uint16_t)(0x2000u+a),v);
}

bool theron_v1_scene_clip_prepare(const TheronV1SceneClipSource *source,
    const TheronV1BitmapBlockBus *bus, bool decimal)
{
    if (!valid(source,bus,decimal)) return false;
    /* The TAI operands are writable in the source program. */
    if (bus->read(bus->context,0xc39e)!=0xf3 ||
        bus->read(bus->context,0xc3a1)!=0x62 ||
        bus->read(bus->context,0xc3a2)!=0x20 ||
        bus->read(bus->context,0xc3a3)!=0x20 ||
        bus->read(bus->context,0xc3a4)!=0x00) return false;
    uint16_t src=bus->read(bus->context,0xc39f);
    src|=(uint16_t)bus->read(bus->context,0xc3a0)<<8;
    for (unsigned i=0;i<32u;++i) {
        uint8_t value=bus->read(bus->context,(uint16_t)(src+(i&1u)));
        bus->write(bus->context,(uint16_t)(0x2062u+i),value);
    }
    return true;
}

bool theron_v1_scene_clip_prefix(const TheronV1SceneClipSource *source,
    const TheronV1BitmapBlockBus *bus, uint8_t y, bool decimal,
    TheronV1SceneClipPrefixResult *out)
{
    if (!valid(source,bus,decimal) || !out) return false;
    /* $C3A8 LDA ($A0),Y; STA $9D; INY; STY $20.
     * BBR0..4 conditionally add two, then DEA twice. */
    uint16_t ptr=read_zp(bus,0xa0);
    ptr|=(uint16_t)read_zp(bus,0xa1)<<8;
    uint8_t descriptor=bus->read(bus->context,(uint16_t)(ptr+y));
    write_zp(bus,0x9d,descriptor);
    y=(uint8_t)(y+1u);
    write_zp(bus,0x20,y);
    unsigned count=0;
    for (unsigned bit=0;bit<5u;++bit) count+=(descriptor>>bit)&1u;
    write_zp(bus,0x9c,(uint8_t)(2u*count-2u));

    /* $C2BF reverses the endpoints when bit zero of $27 is set. */
    if (read_zp(bus,0x27)&1u) {
        uint8_t left=read_zp(bus,0x90), right=read_zp(bus,0x91);
        write_zp(bus,0x90,(uint8_t)(0xdfu-right));
        write_zp(bus,0x91,(uint8_t)(0xdfu-left));
    }
    uint8_t x=bus->read(bus->context,0x2723);
    unsigned sum=read_zp(bus,0x90)+bus->read(bus->context,0x2722);
    TheronV1SceneClipPrefixResult r={.x=x,.y=y};
    if (x&0x80u) {
        if (sum>255u) r.a=(uint8_t)sum;
        else {
            write_zp(bus,0x23,(uint8_t)((uint8_t)(0u-sum)>>3u));
            r.a=0;
        }
    } else {
        if (sum>255u || sum>=bus->read(bus->context,0x271e)) {
            r.action=THERON_CLIP_REJECT_RETURN;
            r.a=0; *out=r; return true;
        }
        r.a=(uint8_t)sum;
    }
    write_zp(bus,0x90,r.a);
    r.action=THERON_CLIP_CONTINUE_C2D2;
    *out=r;
    return true;
}
