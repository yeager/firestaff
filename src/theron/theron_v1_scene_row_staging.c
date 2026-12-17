#include "theron_v1_scene_row_staging.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_bitmap_lookup_flow.h"
#include "theron_v1_bitmap_masked_flow.h"
#include <string.h>
#define TAG UINT32_C(0x52535431)
static const uint8_t stage[] = {
    0xa5,0xc1,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0xa4,0xc0,0xb1,
    0xbe,0x85,0x9e,0xc8,0xc9,0x00,0xd0,0x05,0x84,0xc0,0x4c,0x21,
    0xc7,0x62,0x5f,0x9e,0x20,0xb1,0xbe,0xaa,0xc8,0xb1,0xbe,0xc8,
    0x5a,0xa4,0xbe,0x5a,0xa4,0xbf,0x5a,0x18,0x69,0x00,0x85,0xbe,
    0x8a,0x69,0x63,0x85,0xbf,0xa9,0x0c,0x20,0xe7,0x44,0xc2,0xa9,
    0x01,0x48,0x4f,0xc2,0x2e,0xef,0x9e,0x2b,0x20,0x5f,0xcc,0x0f,
    0x9b,0x14,0x8e,0x5f,0xcd,0x8d,0x60,0xcd,0xa2,0x07,0xb5,0x82,
    0x1d,0x00,0xa0,0x95,0x82,0xca,0x10,0xf6,0x80,0x0d,0x8e,0x6f,
    0xcd,0x8d,0x70,0xcd,0x73,0x00,0xa0,0x82,0x20,0x08,0x00,0xa9,
    0x01,0x85,0x9b,0x0f,0xc2,0x10,0x20,0x5f,0xcc,0x8e,0x86,0xcd,
    0x8d,0x87,0xcd,0x73,0x00,0xa0,0x62,0x20,0x08,0x00,0x1f,0xc2,
    0x10,0x20,0x5f,0xcc,0x8e,0x99,0xcd,0x8d,0x9a,0xcd,0x73,0x00,
    0xa0,0x6a,0x20,0x08,0x00,0x2f,0xc2,0x10,0x20,0x5f,0xcc,0x8e,
    0xac,0xcd,0x8d,0xad,0xcd,0x73,0x00,0xa0,0x72,0x20,0x08,0x00,
    0x3f,0xc2,0x10,0x20,0x5f,0xcc,0x8e,0xbf,0xcd,0x8d,0xc0,0xcd,
    0x73,0x00,0xa0,0x7a,0x20,0x08,0x00,0x68,0xf0,0x07,0x68,0x85,
    0xbf,0x68,0x85,0xbe,0x7a,0x84,0xc0,0x0f,0x9b,0x1d,0xa2,0x07,
    0xb5,0x82,0x49,0xff,0xa8,0x35,0x62,0x95,0x62,0x98,0x35,0x6a,
    0x95,0x6a,0x98,0x35,0x72,0x95,0x72,0x98,0x35,0x7a,0x95,0x7a,
    0xca,0x10,0xe5,0x4c,0xc3,0xc6,0x20,
};
static const uint8_t resolve[] = {
    0x46,0x9e,0xb0,0x1a,0xb1,0xbe,0x85,0x14,0xc8,0xb1,0xbe,0xc8,
    0xaa,0x29,0x03,0x18,0x69,0x0a,0x20,0xfb,0x44,0x8a,0x29,0xfc,
    0xaa,0xa5,0x14,0x69,0xa0,0x60,0x98,0x18,0x65,0xbe,0xaa,0xa5,
    0xbf,0x69,0x00,0x85,0x15,0x98,0x18,0x69,0x08,0xa8,0xa5,0x15,
    0x60,
};
static bool jp_id(const char *md5) { return scene_media_jp(md5); }
static const uint8_t transfer_entry[] = {
    0xa9,0x01,0x0f,0x27,0x02,0xa9,0x09,0x20,0xfb,0x44,0xa6,0x24,
    0xf0,0x1b,0x8f,0x9b,0x09,0x87,0x9b,0xf3,0x1d,0x41,0x82,0x20,
    0x08,0x00,0xa9,0xff,0x74,0x61,0x74,0x69,0x74,0x71,0x74,0x79,
    0x95,0x81,0xca,0xd0,0xf3,
};
static uint8_t expected(bool jp,unsigned a,uint8_t value)
{
    if (!jp) {
        if (a==0xcd0du || a==0xcd42u) return 0xedu;
        if (a==0xcd11u) return 0xf7u;
        if (a==0xcc72u) return 0x01u;
        if (a==0xcc73u) return 0x45u;
        if (a==0xc6cbu) return 0x01u;
        if (a==0xc6ccu) return 0x45u;
    }
    return value;
}
bool theron_v1_scene_row_staging_read(const uint8_t *data,size_t size,
    const char *md5,TheronV1SceneRowStagingSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(data,size,md5)) return false;
    bool jp=jp_id(md5);
    if (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5))
        return false;
    size_t base=jp?0x81800u:0x82000u;
    uint8_t buf[sizeof stage];
    if (!scene_media_copy_user(data,size,md5,base+8192u+0xd0au,buf,sizeof stage-1u))
        return false;
    for (unsigned i=0;i<sizeof stage-1u;++i)
        if (buf[i]!=expected(jp,0xcd0au+i,stage[i])) return false;
    if (!scene_media_copy_user(data,size,md5,base+8192u+0xc5fu,buf,sizeof resolve))
        return false;
    for (unsigned i=0;i<sizeof resolve;++i)
        if (buf[i]!=expected(jp,0xcc5fu+i,resolve[i])) return false;
    if (!scene_media_copy_user(data,size,md5,base+8192u+0x6c3u,buf,sizeof transfer_entry))
        return false;
    for (unsigned i=0;i<sizeof transfer_entry;++i)
        if (buf[i]!=expected(jp,0xc6c3u+i,transfer_entry[i])) return false;
    *out=(TheronV1SceneRowStagingSource){TAG,jp};
    return true;
}
static uint8_t rd(const TheronV1BitmapBlockBus *b,unsigned a)
{ return b->read(b->context,(uint16_t)a); }
static void wr(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v)
{ b->write(b->context,(uint16_t)a,v); }
static uint8_t z(const TheronV1BitmapBlockBus *b,unsigned a) { return rd(b,0x2000u+a); }
static void put(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v)
{ wr(b,0x2000u+a,v); }
static uint16_t pointer(const TheronV1BitmapBlockBus *b,unsigned a)
{ return (uint16_t)(z(b,a)|((unsigned)z(b,a+1u)<<8)); }
static void setptr(const TheronV1BitmapBlockBus *b,unsigned a,uint16_t p)
{ put(b,a,(uint8_t)p); put(b,a+1u,(uint8_t)(p>>8)); }
/* Writable operands of the AND and TII instructions. */
static bool mutable_operand(unsigned a)
{
    static const unsigned operands[]={0xcd5f,0xcd6f,0xcd86,0xcd99,0xcdac,0xcdbf};
    for (unsigned i=0;i<sizeof operands/sizeof operands[0];++i)
        if (a==operands[i] || a==operands[i]+1u) return true;
    return false;
}
/* $CC5F shifts $9E. Only the inline form advances Y. */
static uint16_t resolve_block(const TheronV1BitmapBlockBus *b,uint8_t *y)
{
    uint8_t flags=z(b,0x9e);
    put(b,0x9e,(uint8_t)(flags>>1));
    uint16_t p=pointer(b,0xbe);
    if (flags&1u) {
        uint16_t src=(uint16_t)(p+*y);
        put(b,0x15,(uint8_t)(src>>8));
        *y=(uint8_t)(*y+8u);
        return src;
    }
    uint8_t lo=rd(b,(uint16_t)(p+*y));
    put(b,0x14,lo);
    uint8_t hi=rd(b,(uint16_t)(p+(uint8_t)(*y+1u)));
    b->map_mpr5(b->context,(uint8_t)(z(b,0)+0x0au+(hi&3u)));
    return (uint16_t)(((unsigned)(uint8_t)(lo+0xa0u)<<8)|(hi&0xfcu));
}
static void patch(const TheronV1BitmapBlockBus *b,unsigned operand,uint16_t src)
{ wr(b,operand,(uint8_t)src); wr(b,operand+1u,(uint8_t)(src>>8)); }
static void transfer(const TheronV1BitmapBlockBus *b,uint16_t src,unsigned dst)
{
    for (unsigned i=0;i<8u;++i) wr(b,dst+i,rd(b,(uint16_t)(src+i)));
}
TheronV1SceneRowStagingAction theron_v1_scene_row_staging_begin(
    const TheronV1SceneRowStagingSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t mpr6,bool decimal)
{
    if (!s || s->tag!=TAG || !b || !b->read || !b->write || !b->map_mpr5 ||
        !map || mpr6!=0x69u || decimal) return THERON_ROW_STAGING_INVALID;
    for (unsigned i=0;i<sizeof stage-1u;++i) {
        unsigned a=0xcd0au+i;
        if (!mutable_operand(a) && rd(b,a)!=expected(s->jp,a,stage[i]))
            return THERON_ROW_STAGING_INVALID;
    }
    for (unsigned i=0;i<sizeof resolve;++i)
        if (rd(b,0xcc5fu+i)!=expected(s->jp,0xcc5fu+i,resolve[i]))
            return THERON_ROW_STAGING_INVALID;
    uint8_t base=z(b,0),bank=z(b,0xc1);
    map(b->context,3,(uint8_t)(base+bank));
    map(b->context,4,(uint8_t)(base+(uint8_t)(bank+1u)));
    uint8_t y=z(b,0xc0);
    uint16_t original=pointer(b,0xbe);
    uint8_t flag=rd(b,(uint16_t)(original+y));
    put(b,0x9e,flag); ++y;
    if (!flag) {
        put(b,0xc0,y);
        return THERON_ROW_STAGING_ADVANCE;
    }
    bool shared=(flag&0x20u)!=0;
    uint8_t saved_y=y;
    if (shared) {
        uint8_t low=rd(b,(uint16_t)(original+y));
        saved_y=(uint8_t)(y+1u);
        setptr(b,0xbe,(uint16_t)(low|((unsigned)(0x63u+(flag&31u))<<8)));
        map(b->context,3,(uint8_t)(base+0x0cu));
        y=0;
    }
    if ((z(b,0xc2)&0x10u) && !(flag&0x40u)) {
        uint16_t src=resolve_block(b,&y);
        if (z(b,0x9b)&1u) {
            patch(b,0xcd5fu,src);
            for (unsigned x=8;x--;) {
                uint8_t v=(uint8_t)(z(b,0x82u+x)&rd(b,(uint16_t)(src+x)));
                put(b,0x82u+x,v);
            }
        } else {
            patch(b,0xcd6fu,src);
            transfer(b,src,0x2082u);
            put(b,0x9b,1);
        }
    }
    static const unsigned dest[]={0x2062,0x206a,0x2072,0x207a};
    static const unsigned operand[]={0xcd86,0xcd99,0xcdac,0xcdbf};
    for (unsigned i=0;i<4u;++i) {
        if (!(z(b,0xc2)&(1u<<i))) continue;
        uint16_t src=resolve_block(b,&y);
        patch(b,operand[i],src);
        transfer(b,src,dest[i]);
    }
    if (shared) {
        setptr(b,0xbe,original);
        y=saved_y;
    }
    put(b,0xc0,y);
    if (z(b,0x9b)&1u) {
        for (unsigned x=8;x--;) {
            uint8_t mask=(uint8_t)~z(b,0x82u+x);
            static const unsigned plane[]={0x62,0x6a,0x72,0x7a};
            for (unsigned i=0;i<4u;++i)
                put(b,plane[i]+x,(uint8_t)(z(b,plane[i]+x)&mask));
        }
    }
    return THERON_ROW_STAGING_VDC;
}

bool theron_v1_scene_row_staging_transfer(const TheronV1SceneRowStagingSource *s,
    const TheronV1BitmapBlockBus *b,Theron_V1_VdcDevice *device,uint8_t mpr6,
    bool decimal)
{
    if (!s || s->tag!=TAG || !b || !b->read || !b->write || !b->map_mpr5 ||
        !device || mpr6!=0x69u || decimal) return false;
    for (unsigned i=0;i<sizeof transfer_entry;++i)
        if (rd(b,0xc6c3u+i)!=expected(s->jp,0xc6c3u+i,transfer_entry[i]))
            return false;
    uint8_t rows=z(b,0x24),clip=z(b,0x92),control=z(b,0x9b);
    if (rows>7u || clip>7u) return false;
    uint16_t dest=pointer(b,0x21);
    uint16_t first=(uint16_t)(((unsigned)(dest>>8)<<8)|((dest+clip)&255u));
    if ((control&1u) && (first>=0x8000u ||
        (clip && (uint16_t)(dest+pointer(b,0x94))>=0x8000u))) return false;
    /* $C6C3 maps the normal or mirrored bitmap bank. $C6D1..C6DC
     * initializes the mask with TAI only for clipped rows without a mask. */
    b->map_mpr5(b->context,(uint8_t)(z(b,0)+((z(b,0x27)&1u)?9u:1u)));
    if (rows) {
        if (!(control&1u)) {
            put(b,0x9b,(uint8_t)(control|1u));
            uint16_t src=rd(b,0xc6d7u); src|=(uint16_t)rd(b,0xc6d8u)<<8;
            for (unsigned i=0;i<8u;++i) wr(b,0x2082u+i,rd(b,(uint16_t)(src+(i&1u))));
        }
        for (unsigned x=rows;x;--x) {
            put(b,0x61u+x,0); put(b,0x69u+x,0);
            put(b,0x71u+x,0); put(b,0x79u+x,0); put(b,0x81u+x,0xff);
        }
    }
    if (z(b,0x9b)&1u) return theron_v1_bitmap_masked_flow(device,b,false);
    return theron_v1_bitmap_lookup_flow(device,b,false);
}
