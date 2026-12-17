#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_bitmap_advance.h"
#include "theron_v1_bitmap_lookup_flow.h"
#include "theron_v1_bitmap_masked_flow.h"

#include <string.h>

#define SCENE_BITMAP_TAG UINT32_C(0x53424d31)
static const uint8_t setup_code[] = {
    0xe6,0x08,0xa5,0x24,0x4a,0x4a,0x4a,0xf0,0x0a,0x48,0xa5,0x25,
    0x20,0x97,0xc5,0x68,0x3a,0xd0,0xf6,0xa5,0x24,0x29,0x07,0x85,
    0x24,0xa5,0x23,0x0f,0x27,0x07,0xa5,0x25,0x38,0xe5,0x8f,0xe5,
    0x23,0x20,0x97,0xc5,0xa5,0x25,0x38,0xe5,0x8f,0x85,0x97,0xa5,
    0x92,0x38,0xe5,0x24,0x29,0x07,0x85,0x92,0xaa,0xbd,0x48,0xc7,
    0x8d,0x15,0xc7,0xbd,0x50,0xc7,0x8d,0x16,0xc7,0xbd,0x76,0xc8,
    0x8d,0x74,0xc8,0xbd,0x7e,0xc8,0x8d,0x75,0xc8,0xbd,0x46,0xc9,
    0x8d,0x18,0xc7,0xbd,0x4e,0xc9,0x8d,0x19,0xc7,0xbd,0x0e,0xca,
    0x8d,0x0c,0xca,0xbd,0x16,0xca,0x8d,0x0d,0xca,0x60,
};
static const uint8_t loop_code[] = {
    0x20,0xab,0xc4,0xa5,0x8f,0x85,0xc4,0xa5,0x22,0x48,0xa5,0x21,
    0x48,0x20,0x18,0xc6,0xc6,0xc4,0xd0,0xf9,0x20,0xdd,0x45,0x57,
    0xb6,0x64,0x24,0x68,0x18,0x65,0x94,0x85,0x21,0x68,0x65,0x95,
    0x85,0x22,0xa5,0x97,0x20,0x97,0xc5,0xc6,0x8e,0xd0,0xd4,0xc6,
    0x08,0x60,
};
static const uint8_t skip_code[] = {
    0x00,0x06,0x06,0x0c,0x06,0x0c,0x0c,0x12,0x06,0x0c,0x0c,0x12,
    0x0c,0x12,0x12,0x18,0x06,0x0c,0x0c,0x12,0x0c,0x12,0x12,0x18,
    0x0c,0x12,0x12,0x18,0x12,0x18,0x18,0x1e,0xb1,0xa0,0xc8,0x85,
    0x9e,0x29,0xff,0xf0,0x17,0x5f,0x9e,0x03,0xc8,0x80,0x11,0xa5,
    0x9e,0x29,0x1f,0x42,0x18,0x79,0x47,0xc5,0xef,0x9e,0x02,0x1a,
    0x1a,0x65,0x9c,0xa8,0xc0,0xc8,0x90,0x0b,0x18,0x98,0xc2,0x65,
    0xa0,0x85,0xa0,0x90,0x02,0xe6,0xa1,0x60,0xaa,0xf0,0x0a,0xa4,
    0x20,0x20,0x67,0xc5,0xca,0xd0,0xfa,0x84,0x20,0x60,
};
static const uint8_t tile_code[] = {
    0x64,0x9b,0xa4,0x20,0xb1,0xa0,0xf0,0xf2,0x85,0x9e,0xc8,0x62,
    0x5f,0x9e,0x26,0xa5,0x9e,0x29,0x1f,0xaa,0xb1,0xa0,0xc8,0x5a,
    0xa4,0xa0,0x5a,0xa4,0xa1,0x5a,0x18,0x69,0x00,0x85,0xa0,0x8a,
    0x69,0x63,0x85,0xa1,0xa9,0x0c,0x20,0xe7,0x44,0xc2,0xb1,0xa0,
    0x85,0x9e,0xc8,0xa9,0x01,0x48,0x4f,0x9d,0x15,0xef,0x9e,0x12,
    0x20,0xe1,0xc5,0x8e,0x5e,0xc6,0x8d,0x5f,0xc6,0x73,0x00,0xa0,
    0x82,0x20,0x08,0x00,0x87,0x9b,0x0f,0x9d,0x10,0x20,0xe1,0xc5,
    0x8e,0x73,0xc6,0x8d,0x74,0xc6,0x73,0x00,0xa0,0x62,0x20,0x08,
    0x00,0x1f,0x9d,0x10,0x20,0xe1,0xc5,0x8e,0x86,0xc6,0x8d,0x87,
    0xc6,0x73,0x00,0xa0,0x6a,0x20,0x08,0x00,0x2f,0x9d,0x10,0x20,
    0xe1,0xc5,0x8e,0x99,0xc6,0x8d,0x9a,0xc6,0x73,0x00,0xa0,0x72,
    0x20,0x08,0x00,0x3f,0x9d,0x10,0x20,0xe1,0xc5,0x8e,0xac,0xc6,
    0x8d,0xad,0xc6,0x73,0x00,0xa0,0x7a,0x20,0x08,0x00,0x68,0xf0,
    0x0c,0xa5,0x9f,0x20,0xe7,0x44,0x68,0x85,0xa1,0x68,0x85,0xa0,
    0x7a,0x84,0x20,0xa9,0x01,0x0f,0x27,0x02,0xa9,0x09,0x20,0xfb,
    0x44,0xa6,0x24,0xf0,0x1b,0x8f,0x9b,0x09,0x87,0x9b,0xf3,0x1d,
    0x41,0x82,0x20,0x08,0x00,0xa9,0xff,0x74,0x61,0x74,0x69,0x74,
    0x71,0x74,0x79,0x95,0x81,0xca,0xd0,0xf3,
};

bool theron_v1_scene_bitmap_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneBitmapSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=(jp ? 0x81800u : 0x82000u)+8192u;
    uint8_t expected[sizeof tile_code], actual[sizeof tile_code];
    if (!scene_media_copy_user(track,size,md5,base+0x4abu,actual,sizeof setup_code) ||
        memcmp(actual,setup_code,sizeof setup_code)) return false;
    memcpy(expected,loop_code,sizeof loop_code);
    if (us) expected[0x52au-0x515u]=0xe3;
    if (!scene_media_copy_user(track,size,md5,base+0x515u,actual,sizeof loop_code) ||
        memcmp(actual,expected,sizeof loop_code)) return false;
    memcpy(expected,skip_code,sizeof skip_code);
    if (us) { expected[0x5f4u-0x547u]=1; expected[0x5f5u-0x547u]=0x45; }
    if (!scene_media_copy_user(track,size,md5,base+0x547u,actual,sizeof skip_code) ||
        memcmp(actual,expected,sizeof skip_code)) return false;
    memcpy(expected,tile_code,sizeof tile_code);
    if (us) {
        expected[0x643u-0x618u]=0xed;
        expected[0x6b8u-0x618u]=0xed;
        expected[0x6cbu-0x618u]=1;
        expected[0x6ccu-0x618u]=0x45;
    }
    if (!scene_media_copy_user(track,size,md5,base+0x618u,actual,sizeof tile_code) ||
        memcmp(actual,expected,sizeof tile_code)) return false;
    TheronV1SceneBitmapSource r={.jp=jp,.tag=SCENE_BITMAP_TAG};
    memcpy(r.track02_md5,md5,33); *out=r; return true;
}

static uint8_t rd(const TheronV1BitmapBlockBus *b,unsigned a)
{
    return b->read(b->context,(uint16_t)a);
}
static void wr(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v)
{
    b->write(b->context,(uint16_t)a,v);
}
static uint8_t z(const TheronV1BitmapBlockBus *b,unsigned a) { return rd(b,0x2000u+(a&255u)); }
static void sz(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v) { wr(b,0x2000u+(a&255u),v); }
static uint16_t ptr(const TheronV1BitmapBlockBus *b,unsigned a)
{
    return (uint16_t)(z(b,a)|((unsigned)z(b,a+1u)<<8));
}
static void sptr(const TheronV1BitmapBlockBus *b,unsigned a,uint16_t v)
{
    sz(b,a,(uint8_t)v); sz(b,a+1u,(uint8_t)(v>>8));
}
static bool valid(const TheronV1SceneBitmapSource *s,const TheronV1BitmapBlockBus *b,
                  bool decimal)
{
    return s && s->tag==SCENE_BITMAP_TAG && b && b->read && b->write && !decimal;
}

/* $C567 advances over one encoded record, normalizing the cursor at $C8. */
static uint8_t skip_one(const TheronV1BitmapBlockBus *b,uint8_t y)
{
    uint8_t flag=rd(b,(uint16_t)(ptr(b,0xa0)+y));
    ++y; sz(b,0x9e,flag);
    if (flag) {
        if (flag&0x20u) ++y;
        else {
            unsigned sum=y+rd(b,0xc547u+(flag&31u));
            unsigned carry=sum>>8u;
            if (!(flag&0x40u)) sum+=2u;
            y=(uint8_t)(sum+z(b,0x9c)+carry);
        }
    }
    if (y>=0xc8u) {
        uint16_t p=ptr(b,0xa0);
        sptr(b,0xa0,(uint16_t)(p+y)); y=0;
    }
    return y;
}

/* $C597 skips A records and publishes the final cursor. */
static void skip(const TheronV1BitmapBlockBus *b,uint8_t count)
{
    if (!count) return;
    uint8_t y=z(b,0x20);
    do { y=skip_one(b,y); } while (--count);
    sz(b,0x20,y);
}

/* $C4AB initializes row clipping and patches the eight VDC loop operands. */
static void prepare(const TheronV1BitmapBlockBus *b)
{
    sz(b,8,(uint8_t)(z(b,8)+1u));
    unsigned count=z(b,0x24)>>3u;
    while (count--) skip(b,z(b,0x25));
    sz(b,0x24,z(b,0x24)&7u);
    uint8_t n=z(b,0x23);
    if (z(b,0x27)&1u) {
        int d=(int)z(b,0x25)-z(b,0x8f);
        n=(uint8_t)(d-n-(d<0 ? 1 : 0));
    }
    skip(b,n);
    sz(b,0x97,(uint8_t)(z(b,0x25)-z(b,0x8f)));
    uint8_t index=(uint8_t)(z(b,0x92)-z(b,0x24))&7u;
    sz(b,0x92,index);
    static const unsigned from[]={0xc748,0xc750,0xc876,0xc87e,0xc946,0xc94e,0xca0e,0xca16};
    static const unsigned to[]={0xc715,0xc716,0xc874,0xc875,0xc718,0xc719,0xca0c,0xca0d};
    for (unsigned i=0;i<8u;++i) wr(b,to[i],rd(b,from[i]+index));
}

static void row_start(const TheronV1BitmapBlockBus *b,TheronV1SceneBitmapState *s)
{
    sz(b,0xc4,z(b,0x8f));
    s->row_destination=ptr(b,0x21);
}

bool theron_v1_scene_bitmap_prepare(const TheronV1SceneBitmapSource *s,
    const TheronV1BitmapBlockBus *b,bool decimal)
{
    if (!valid(s,b,decimal)) return false;
    prepare(b); return true;
}

bool theron_v1_scene_bitmap_begin(const TheronV1SceneBitmapSource *source,
    const TheronV1BitmapBlockBus *b,bool decimal,TheronV1SceneBitmapState *state)
{
    if (!valid(source,b,decimal) || !state) return false;
    prepare(b);
    TheronV1SceneBitmapState s={.active=true};
    row_start(b,&s); *state=s; return true;
}

/* $C721, without the $C71A partial transfer. */
static void advance_empty(const TheronV1BitmapBlockBus *b)
{
    TheronV1BitmapAdvance s={.source_base=ptr(b,0xa0),.destination=ptr(b,0x21),
        .cursor=z(b,0x20),.step=z(b,0x96),.call_flag=0};
    TheronV1BitmapAdvanceAction action;
    uint16_t old_base=s.source_base,old_dest=s.destination;
    uint8_t cursor=s.cursor;
    (void)theron_v1_bitmap_advance_begin(&s,false,&action);
    if (cursor>=0xc8u) {
        sz(b,0x20,s.cursor); sz(b,0xa0,(uint8_t)s.source_base);
        if ((old_base>>8u)!=(s.source_base>>8u)) sz(b,0xa1,(uint8_t)(s.source_base>>8u));
    }
    if ((old_dest>>8u)!=(s.destination>>8u)) sz(b,0x22,(uint8_t)(s.destination>>8u));
    sz(b,0x21,(uint8_t)s.destination);
}

/* $C618 parses the stream, resolves its blocks, and transfers the tile. */
static bool tile(const TheronV1SceneBitmapSource *source,Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *b,TheronV1SceneBitmapMapMpr map_mpr)
{
    uint16_t original=ptr(b,0xa0);
    uint8_t y=z(b,0x20), flag=rd(b,(uint16_t)(original+y));
    sz(b,0x9b,0);
    ++y;
    if (!flag) {
        sz(b,0x20,y); advance_empty(b); return true;
    }
    sz(b,0x9e,flag);
    bool shared=(flag&0x20u)!=0;
    uint8_t saved_y=y;
    if (shared) {
        uint8_t low=rd(b,(uint16_t)(original+y));
        saved_y=(uint8_t)(y+1u);
        uint16_t p=(uint16_t)(low|((unsigned)(0x63u+(flag&31u))<<8u));
        sptr(b,0xa0,p);
        map_mpr(b->context,3,(uint8_t)(z(b,0)+0x0cu));
        flag=rd(b,p); sz(b,0x9e,flag); y=1;
    }
    uint8_t control=z(b,0x9d);
    bool mask=(control&0x10u) && !(flag&0x40u);
    if (!mask) control&=(uint8_t)~0x10u;
    static const uint8_t masks[]={0x10,0x01,0x02,0x04,0x08};
    static const unsigned dst[]={0x2082,0x2062,0x206a,0x2072,0x207a};
    static const unsigned operand[]={0xc65e,0xc673,0xc686,0xc699,0xc6ac};
    for (unsigned i=0;i<5u;++i) {
        if (!(control&masks[i])) continue;
        uint16_t base=ptr(b,0xa0), address;
        uint8_t literal=flag&1u;
        flag>>=1; sz(b,0x9e,flag);
        if (literal) {
            address=(uint16_t)(base+y);
            sz(b,0x15,(uint8_t)(address>>8u));
            y=(uint8_t)(y+8u);
        } else {
            uint8_t lo=rd(b,(uint16_t)(base+y++)); sz(b,0x14,lo);
            uint8_t hi=rd(b,(uint16_t)(base+y++));
            b->map_mpr5(b->context,(uint8_t)(z(b,0)+0x0au+(hi&3u)));
            address=(uint16_t)(((uint16_t)(uint8_t)(lo+0xa0u)<<8u)|(hi&0xfcu));
        }
        wr(b,operand[i],(uint8_t)address);
        wr(b,operand[i]+1u,(uint8_t)(address>>8u));
        for (unsigned j=0;j<8u;++j) wr(b,dst[i]+j,rd(b,(uint16_t)(address+j)));
    }
    if (mask) sz(b,0x9b,1);
    if (shared) {
        map_mpr(b->context,3,(uint8_t)(z(b,0)+z(b,0x9f)));
        sptr(b,0xa0,original); y=saved_y;
    }
    sz(b,0x20,y);
    b->map_mpr5(b->context,(uint8_t)(z(b,0)+((z(b,0x27)&1u) ? 9u : 1u)));

    uint8_t rows=z(b,0x24);
    if (rows) {
        if (!(z(b,0x9b)&1u)) {
            sz(b,0x9b,1);
            uint16_t src=rd(b,0xc6d7); src|=(uint16_t)rd(b,0xc6d8)<<8u;
            for (unsigned i=0;i<8u;++i) wr(b,0x2082u+i,rd(b,(uint16_t)(src+(i&1u))));
        }
        for (unsigned x=rows;x;--x) {
            sz(b,0x61u+x,0); sz(b,0x69u+x,0);
            sz(b,0x71u+x,0); sz(b,0x79u+x,0); sz(b,0x81u+x,0xff);
        }
    }
    (void)source;
    if (z(b,0x9b)&1u) return theron_v1_bitmap_masked_flow(device,b,false);
    return theron_v1_bitmap_lookup_flow(device,b,false);
}

bool theron_v1_scene_bitmap_tile(const TheronV1SceneBitmapSource *source,
    Theron_V1_VdcDevice *device,const TheronV1BitmapBlockBus *b,
    TheronV1SceneBitmapMapMpr map_mpr,bool decimal,TheronV1SceneBitmapState *s,
    TheronV1SceneBitmapAction *action)
{
    if (!valid(source,b,decimal) || !device || !map_mpr || !b->map_mpr5 ||
        !s || !s->active || s->row_pending || !action) return false;
    uint16_t dest=ptr(b,0x21), offset=ptr(b,0x94);
    if (z(b,0x92)>7u || z(b,0x24)>7u ||
        (uint16_t)(dest+z(b,0x92))>0x7ff7u ||
        (uint16_t)(dest+offset)>0x7ff7u) return false;
    if (!tile(source,device,b,map_mpr)) return false;
    uint8_t columns=(uint8_t)(z(b,0xc4)-1u);
    sz(b,0xc4,columns);
    if (!columns) {
        s->row_pending=true; *action=THERON_SCENE_BITMAP_ROW_CALL_C45DD;
    } else *action=THERON_SCENE_BITMAP_NEXT_TILE;
    return true;
}

bool theron_v1_scene_bitmap_row_resume(const TheronV1SceneBitmapSource *source,
    const TheronV1BitmapBlockBus *b,bool decimal,TheronV1SceneBitmapState *s,
    TheronV1SceneBitmapAction *action)
{
    if (!valid(source,b,decimal) || !s || !s->active || !s->row_pending || !action)
        return false;
    sz(b,0x24,0);
    sptr(b,0x21,(uint16_t)(s->row_destination+ptr(b,0x94)));
    skip(b,z(b,0x97));
    uint8_t rows=(uint8_t)(z(b,0x8e)-1u); sz(b,0x8e,rows);
    s->row_pending=false;
    if (!rows) {
        sz(b,8,(uint8_t)(z(b,8)-1u)); s->active=false;
        *action=THERON_SCENE_BITMAP_DONE;
    } else {
        row_start(b,s); *action=THERON_SCENE_BITMAP_NEXT_TILE;
    }
    return true;
}
