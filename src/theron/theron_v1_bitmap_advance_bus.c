#include "theron_v1_bitmap_advance_bus.h"
#include "theron_v1_bitmap_advance.h"
#include "theron_v1_bitmap_partial_vdc.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x41444231)
static const uint8_t advance_code[] = {
    0xa5,0x92,0xf0,0x03,0x20,0x98,0xca,0xa5,0x20,0xc9,0xc8,0x90,
    0x0b,0x64,0x20,0x18,0x65,0xa0,0x85,0xa0,0x90,0x02,0xe6,0xa1,
    0x18,0xa5,0x96,0x30,0x08,0x65,0x21,0x90,0x0a,0xe6,0x22,0x80,
    0x06,0x65,0x21,0xb0,0x02,0xc6,0x22,0x85,0x21,0x60,
};
static const uint8_t partial_code[] = {
    0x03,0x01,0xa5,0x21,0x18,0x65,0x94,0xaa,0xa5,0x22,0x65,0x95,
    0x8e,0x02,0x00,0x8d,0x03,0x00,0x03,0x00,0x8e,0x02,0x00,0x8d,
    0x03,0x00,0x03,0x02,0x85,0x9a,0x8a,0x18,0x69,0x08,0x85,0x99,
    0xa9,0x08,0x38,0xe5,0x92,0x48,0xaa,0x0f,0x9b,0x56,0xad,0x02,
    0x00,0x35,0x82,0xb4,0x62,0x19,0x00,0xa0,0x8d,0x02,0x00,0xad,
    0x03,0x00,0x35,0x82,0xb4,0x6a,0x19,0x00,0xa0,0x8d,0x03,0x00,
    0xe8,0xe0,0x08,0xd0,0xe1,0xa5,0x99,0xa6,0x9a,0x03,0x01,0x8d,
    0x02,0x00,0x8e,0x03,0x00,0x03,0x00,0x8d,0x02,0x00,0x8e,0x03,
    0x00,0x03,0x02,0xfa,0xad,0x02,0x00,0x35,0x82,0xb4,0x72,0x19,
    0x00,0xa0,0x8d,0x02,0x00,0xad,0x03,0x00,0x35,0x82,0xb4,0x7a,
    0x19,0x00,0xa0,0x8d,0x03,0x00,0xe8,0xe0,0x08,0xd0,0xe1,0x60,
    0xb4,0x62,0xb9,0x00,0xa0,0x8d,0x02,0x00,0xb4,0x6a,0xb9,0x00,
    0xa0,0x8d,0x03,0x00,0xe8,0xe0,0x08,0xd0,0xeb,0xa5,0x99,0xa6,
    0x9a,0x03,0x00,0x8d,0x02,0x00,0x8e,0x03,0x00,0x03,0x02,0xfa,
    0xb4,0x72,0xb9,0x00,0xa0,0x8d,0x02,0x00,0xb4,0x7a,0xb9,0x00,
    0xa0,0x8d,0x03,0x00,0xe8,0xe0,0x08,0xd0,0xeb,0x60,
};
static uint8_t zp(const TheronV1BitmapBlockBus *b,unsigned a)
{ return b->read(b->context,(uint16_t)(0x2000u+a)); }
static void put(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v)
{ b->write(b->context,(uint16_t)(0x2000u+a),v); }
static uint16_t word(const TheronV1BitmapBlockBus *b,unsigned a)
{ return (uint16_t)(zp(b,a)|((unsigned)zp(b,a+1u)<<8)); }
static bool media_span(const uint8_t *data,size_t size,const char *md5,size_t base,
    unsigned pc,const uint8_t *expected,size_t n)
{
    uint8_t buf[sizeof partial_code];
    return n<=sizeof buf && scene_media_copy_user(data,size,md5,
        base+8192u+(pc&8191u),buf,n) && !memcmp(buf,expected,n);
}
bool theron_v1_bitmap_advance_bus_read(const uint8_t *data,size_t size,
    const char *md5,TheronV1BitmapAdvanceBusSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(data,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    if (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5))
        return false;
    size_t base=jp?0x81800u:0x82000u;
    if (!media_span(data,size,md5,base,0xc71a,advance_code,sizeof advance_code) ||
        !media_span(data,size,md5,base,0xca98,partial_code,sizeof partial_code)) return false;
    *out=(TheronV1BitmapAdvanceBusSource){TAG}; return true;
}
static bool live(const TheronV1BitmapAdvanceBusSource *s,
    const TheronV1BitmapBlockBus *b,uint8_t mpr6,bool decimal,bool partial)
{
    if (!s || s->tag!=TAG || !b || !b->read || !b->write || mpr6!=0x69u || decimal)
        return false;
    for (unsigned i=0;i<sizeof advance_code;++i)
        if (b->read(b->context,(uint16_t)(0xc71au+i))!=advance_code[i]) return false;
    if (partial)
        for (unsigned i=0;i<sizeof partial_code;++i)
            if (b->read(b->context,(uint16_t)(0xca98u+i))!=partial_code[i]) return false;
    return true;
}
/* Publish the writes in $C721 order, including the conditional high-byte
 * increment and the signed $96 step. The arithmetic owner is shared. */
static bool advance(const TheronV1BitmapBlockBus *b)
{
    TheronV1BitmapAdvance state={.source_base=word(b,0xa0),.destination=word(b,0x21),
        .cursor=zp(b,0x20),.step=zp(b,0x96),.call_flag=0};
    uint16_t old_base=state.source_base,old_dest=state.destination;
    uint8_t cursor=state.cursor;
    TheronV1BitmapAdvanceAction action;
    if (!theron_v1_bitmap_advance_begin(&state,false,&action) ||
        action!=THERON_BITMAP_ADVANCE_DONE) return false;
    if (cursor>=0xc8u) {
        put(b,0x20,state.cursor);
        put(b,0xa0,(uint8_t)state.source_base);
        if ((old_base>>8)!=(state.source_base>>8)) put(b,0xa1,(uint8_t)(state.source_base>>8));
    }
    if ((old_dest>>8)!=(state.destination>>8)) put(b,0x22,(uint8_t)(state.destination>>8));
    put(b,0x21,(uint8_t)state.destination);
    return true;
}
bool theron_v1_bitmap_advance_bus_c721(const TheronV1BitmapAdvanceBusSource *s,
    const TheronV1BitmapBlockBus *b,uint8_t mpr6,bool decimal)
{
    return live(s,b,mpr6,decimal,false) && advance(b);
}
bool theron_v1_bitmap_advance_bus_c71a(const TheronV1BitmapAdvanceBusSource *s,
    const TheronV1BitmapBlockBus *b,Theron_V1_VdcDevice *device,uint8_t mpr6,bool decimal)
{
    if (!device || !live(s,b,mpr6,decimal,false)) return false;
    uint8_t rows=zp(b,0x92);
    if (rows>8u) return false;
    if (rows) {
        if (!live(s,b,mpr6,decimal,true)) return false;
        uint16_t destination=(uint16_t)(word(b,0x21)+word(b,0x94));
        if ((zp(b,0x9b)&1u) && destination>=0x8000u) return false;
        if (!theron_v1_bitmap_partial_to_vdc(device,b)) return false;
    }
    return advance(b);
}
