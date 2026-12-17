#include "theron_v1_scene_bitmap_loop.h"
#define TAG UINT32_C(0x424c5031)
static uint8_t rd(const TheronV1BitmapBlockBus *b,unsigned a)
{ return b->read(b->context,(uint16_t)a); }
static uint8_t zp(const TheronV1BitmapBlockBus *b,unsigned a)
{ return rd(b,0x2000u+a); }
/* $C515..$C546. The inline trampoline address differs by region. */
static const uint8_t code[]={
    0x20,0xab,0xc4,0xa5,0x8f,0x85,0xc4,0xa5,0x22,0x48,0xa5,
    0x21,0x48,0x20,0x18,0xc6,0xc6,0xc4,0xd0,0xf9,0x20,0xdd,
    0x45,0x57,0xb6,0x64,0x24,0x68,0x18,0x65,0x94,0x85,0x21,
    0x68,0x65,0x95,0x85,0x22,0xa5,0x97,0x20,0x97,0xc5,0xc6,
    0x8e,0xd0,0xd4,0xc6,0x08,0x60
};
static bool valid(const TheronV1SceneBitmapLoopSource *s,
    const TheronV1BitmapBlockBus *b,uint8_t mpr6,bool decimal)
{
    if (!s || s->tag!=TAG || !b || !b->read || !b->write || !b->map_mpr5 ||
        mpr6!=0x69u || decimal) return false;
    for(unsigned i=0;i<sizeof code;++i) {
        uint8_t v=(!s->bitmap.jp && i==0xc52au-0xc515u)?0xe3u:code[i];
        if (rd(b,0xc515u+i)!=v) return false;
    }
    return true;
}
bool theron_v1_scene_bitmap_loop_read(const uint8_t *data,size_t size,const char *md5,
    TheronV1SceneBitmapLoopSource *out)
{
    TheronV1SceneBitmapLoopSource s={0};
    if (!out || !theron_v1_scene_bitmap_source_read(data,size,md5,&s.bitmap) ||
        !theron_v1_scene_row_callback_source_read(data,size,md5,&s.row)) return false;
    s.tag=TAG; *out=s; return true;
}
bool theron_v1_scene_bitmap_loop_begin(const TheronV1SceneBitmapLoopSource *s,
    const TheronV1BitmapBlockBus *b,uint8_t mpr6,bool decimal,TheronV1SceneBitmapLoop *st)
{
    if (!st || !valid(s,b,mpr6,decimal)) return false;
    TheronV1SceneBitmapLoop next={0};
    if (!theron_v1_scene_bitmap_begin(&s->bitmap,b,false,&next.bitmap)) return false;
    *st=next; return true;
}
TheronV1SceneBitmapLoopAction theron_v1_scene_bitmap_loop_step(
    const TheronV1SceneBitmapLoopSource *s,const TheronV1BitmapBlockBus *b,
    Theron_V1_VdcDevice *d,TheronV1SceneBitmapMapMpr map,uint8_t mpr6,bool decimal,
    TheronV1SceneBitmapLoop *st,TheronV1SceneBitmapLoopResult *result)
{
    if (!valid(s,b,mpr6,decimal) || !d || !map || !st || !result ||
        !st->bitmap.active || st->bitmap.row_pending) return THERON_BITMAP_LOOP_INVALID;
    uint16_t p=(uint16_t)(zp(b,0xa0)|((unsigned)zp(b,0xa1)<<8));
    bool empty=rd(b,(uint16_t)(p+zp(b,0x20)))==0;
    TheronV1SceneBitmapAction action;
    if (!theron_v1_scene_bitmap_tile(&s->bitmap,d,b,map,false,&st->bitmap,&action))
        return THERON_BITMAP_LOOP_INVALID;
    TheronV1SceneBitmapLoopResult r={0};
    if (action==THERON_SCENE_BITMAP_ROW_CALL_C45DD) {
        /* $C721 leaves A=$21. The last nonempty VDC lookup loads
         * Y from $7A,X at X=7; the empty $C612 path leaves Y=$20. */
        r.row_called=true; r.caller_a=zp(b,0x21);
        r.caller_y=zp(b,empty?0x20:0x81);
        if (!theron_v1_scene_row_callback(&s->row,d,b,map,mpr6,r.caller_a,
                r.caller_y,false,&r.callback) ||
            !theron_v1_scene_bitmap_row_resume(&s->bitmap,b,false,&st->bitmap,&action))
            return THERON_BITMAP_LOOP_INVALID;
    }
    *result=r;
    return action==THERON_SCENE_BITMAP_DONE ? THERON_BITMAP_LOOP_DONE : THERON_BITMAP_LOOP_TILE;
}
