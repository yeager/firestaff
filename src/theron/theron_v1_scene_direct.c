#include "theron_v1_scene_direct.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x44495231)
static const uint8_t entry_jp[]={
    0xa5,0xc1,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0xa0,0x05,0xb1,
    0xbe,0xc8,0x85,0xc2,0x84,0xc0,0x18,0x62,0x0f,0xc2,0x02,0x69,
    0x02,0x1f,0xc2,0x02,0x69,0x02,0x2f,0xc2,0x02,0x69,0x02,0x3f,
    0xc2,0x02,0x69,0x02,0x4f,0xc2,0x02,0x69,0x02,0x3a,0x3a,0x85,
    0xc3,0x43,0x20,0x48,0x20,0x5a,0xcb,0x68,0x53,0x20,0x20,0x17,
    0x59,0xad,0x2b,0x27,0x4c,0xa3,0x59,
};
static const uint8_t entry_us[]={
    0xa5,0xc1,0x20,0xed,0x44,0x1a,0x20,0xf7,0x44,0xa0,0x05,0xb1,
    0xbe,0xc8,0x85,0xc2,0x84,0xc0,0x18,0x62,0x0f,0xc2,0x02,0x69,
    0x02,0x1f,0xc2,0x02,0x69,0x02,0x2f,0xc2,0x02,0x69,0x02,0x3f,
    0xc2,0x02,0x69,0x02,0x4f,0xc2,0x02,0x69,0x02,0x3a,0x3a,0x85,
    0xc3,0x43,0x20,0x48,0x20,0x5a,0xcb,0x68,0x53,0x20,0x20,0x19,
    0x59,0xad,0x2b,0x27,0x4c,0xa5,0x59,
};
static const uint8_t loop_jp[]={
    0x02,0x01,0x03,0x00,0x73,0xbe,0x20,0xa5,0x27,0x03,0x00,0xa5,
    0x9f,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0x20,0xab,0xc4,0xae,
    0xa2,0x27,0xbd,0x56,0xcb,0x8d,0xa2,0x27,0x8d,0xa3,0x27,0xf0,
    0x0a,0x48,0xa9,0x04,0x20,0xf9,0xcb,0x68,0x3a,0xd0,0xf6,0xa5,
    0x8f,0x85,0xc4,0x9c,0xa4,0x27,0x73,0xbe,0x20,0xa8,0x27,0x03,
    0x00,0xa5,0x22,0x48,0xa5,0x21,0x48,0x20,0x9b,0xcc,0xad,0xa4,
    0x27,0x1a,0x29,0x03,0x8d,0xa4,0x27,0xd0,0x07,0x73,0xa8,0x27,
    0xbe,0x20,0x03,0x00,0xc6,0xc4,
};
static const uint8_t loop_us[]={
    0x02,0x01,0x03,0x00,0x73,0xbe,0x20,0xa5,0x27,0x03,0x00,0xa5,
    0x9f,0x20,0xed,0x44,0x1a,0x20,0xf7,0x44,0x20,0xab,0xc4,0xae,
    0xa2,0x27,0xbd,0x56,0xcb,0x8d,0xa2,0x27,0x8d,0xa3,0x27,0xf0,
    0x0a,0x48,0xa9,0x04,0x20,0xf9,0xcb,0x68,0x3a,0xd0,0xf6,0xa5,
    0x8f,0x85,0xc4,0x9c,0xa4,0x27,0x73,0xbe,0x20,0xa8,0x27,0x03,
    0x00,0xa5,0x22,0x48,0xa5,0x21,0x48,0x20,0x9b,0xcc,0xad,0xa4,
    0x27,0x1a,0x29,0x03,0x8d,0xa4,0x27,0xd0,0x07,0x73,0xa8,0x27,
    0xbe,0x20,0x03,0x00,0xc6,0xc4,
};
static const uint8_t mapper[]={
    0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60,0x08,0x48,
    0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60,
};

static bool check(const uint8_t *data,size_t size,const char *md5,size_t base,
    unsigned bank,unsigned pc,const uint8_t *expected,size_t n)
{
    uint8_t actual[96];
    return n<=sizeof actual && scene_media_copy_user(data,size,md5,
        base+bank*8192u+(pc&8191u),actual,n) && !memcmp(actual,expected,n);
}
bool theron_v1_scene_direct_read(const uint8_t *data,size_t size,const char *md5,
    TheronV1SceneDirectSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(data,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp?0x81800u:0x82000u;
    TheronV1SceneDirectSource s={.tag=TAG,.jp=jp};
    if (!check(data,size,md5,base,1,0xc19cu,jp?entry_jp:entry_us,sizeof entry_jp) ||
        !check(data,size,md5,base,1,0xcb56u,jp?loop_jp:loop_us,sizeof loop_jp) ||
        !check(data,size,md5,base,0,jp?0x44e7u:0x44edu,mapper,sizeof mapper) ||
        !theron_v1_scene_bitmap_source_read(data,size,md5,&s.bitmap)) return false;
    *out=s; return true;
}
static uint8_t rd(const TheronV1BitmapBlockBus *b,unsigned a)
{ return b->read(b->context,(uint16_t)a); }
static void wr(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v)
{ b->write(b->context,(uint16_t)a,v); }
static uint8_t z(const TheronV1BitmapBlockBus *b,unsigned a) { return rd(b,0x2000u+a); }
static void put(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v) { wr(b,0x2000u+a,v); }
static bool valid(const TheronV1SceneDirectSource *s,const TheronV1BitmapBlockBus *b,
    const TheronV1SceneDirect *st,const TheronV1SceneDirectCall *out)
{
    return s && s->tag==TAG && b && b->read && b->write && b->map_mpr5 && st && out;
}
static void copy3(const TheronV1BitmapBlockBus *b,unsigned dest)
{
    /* TII $20BE, destination, $0003 */
    for (unsigned i=0;i<3u;++i) wr(b,dest+i,rd(b,0x20beu+i));
}
static TheronV1SceneDirectAction rows(const TheronV1BitmapBlockBus *b,
    TheronV1SceneDirect *st,TheronV1SceneDirectCall *out)
{
    put(b,0xc4,z(b,0x8f)); wr(b,0x27a4,0); copy3(b,0x27a8);
    /* $CB93 PHA $22; $CB96 PHA $21; JSR $CC9B. */
    st->phase=2;
    *out=(TheronV1SceneDirectCall){.pc=0xcc9b,.return_pc=0xcb9c,.a=z(b,0x21)};
    return THERON_DIRECT_ROWS;
}
TheronV1SceneDirectAction theron_v1_scene_direct_begin(
    const TheronV1SceneDirectSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t mpr5,uint8_t mpr6,bool decimal,
    uint16_t saved,TheronV1SceneDirect *st,TheronV1SceneDirectCall *out)
{
    if (!valid(s,b,st,out) || st->phase || !map || mpr5!=0x70u || mpr6!=0x69u ||
        decimal) return THERON_DIRECT_INVALID;
    const uint8_t *code=s->jp?entry_jp:entry_us;
    /* Check live immutable entry instructions before projecting effects. */
    for (unsigned i=0;i<58u;++i)
        if (rd(b,0xc19cu+i)!=code[i]) return THERON_DIRECT_INVALID;
    for (unsigned i=4u;i<43u;++i)
        if (rd(b,0xcb56u+i)!=(s->jp?loop_jp:loop_us)[i])
            return THERON_DIRECT_INVALID;
    *st=(TheronV1SceneDirect){.saved_pointer=saved,.saved_mpr5=mpr5,.phase=1};
    uint8_t bank=z(b,0xc1),base=z(b,0);
    map(b->context,3,(uint8_t)(base+bank));
    map(b->context,4,(uint8_t)(base+(uint8_t)(bank+1u)));
    uint16_t ptr=(uint16_t)(z(b,0xbe)|((unsigned)z(b,0xbf)<<8));
    uint8_t value=rd(b,(uint16_t)(ptr+5u));
    put(b,0xc2,value); put(b,0xc0,6);
    unsigned count=0;
    for (unsigned bit=0;bit<5u;++bit) count+=(value>>bit)&1u;
    put(b,0xc3,(uint8_t)(2u*count-2u));
    copy3(b,0x27a5);
    bank=z(b,0x9f);
    map(b->context,3,(uint8_t)(base+bank));
    map(b->context,4,(uint8_t)(base+(uint8_t)(bank+1u)));
    if (!theron_v1_scene_bitmap_prepare(&s->bitmap,b,false)) return THERON_DIRECT_INVALID;
    uint8_t index=rd(b,0x27a2);
    st->remaining=rd(b,(uint16_t)(0xcb56u+index));
    wr(b,0x27a2,st->remaining); wr(b,0x27a3,st->remaining);
    if (!st->remaining) return rows(b,st,out);
    *out=(TheronV1SceneDirectCall){.pc=0xcbf9,.return_pc=0xcb81,.a=4,.x=index};
    return THERON_DIRECT_PLANE;
}
TheronV1SceneDirectAction theron_v1_scene_direct_plane_return(
    const TheronV1SceneDirectSource *s,const TheronV1BitmapBlockBus *b,uint16_t returned,
    TheronV1SceneDirect *st,TheronV1SceneDirectCall *out)
{
    if (!valid(s,b,st,out) || st->phase!=1u || returned!=0xcb81u || !st->remaining)
        return THERON_DIRECT_INVALID;
    --st->remaining;
    if (!st->remaining) return rows(b,st,out);
    *out=(TheronV1SceneDirectCall){.pc=0xcbf9,.return_pc=0xcb81,.a=4};
    return THERON_DIRECT_PLANE;
}
TheronV1SceneDirectAction theron_v1_scene_direct_run_planes(
    const TheronV1SceneDirectSource *source,const TheronV1ScenePlaneSource *plane,
    const TheronV1BitmapBlockBus *bus,TheronV1SceneMapMpr map,uint8_t mpr5,
    uint8_t mpr6,bool decimal,uint16_t saved,TheronV1SceneDirect *state,
    TheronV1SceneDirectCall *call)
{
    if (!source || !plane || source->jp!=plane->jp) return THERON_DIRECT_INVALID;
    TheronV1SceneDirectAction action=theron_v1_scene_direct_begin(source,bus,map,
        mpr5,mpr6,decimal,saved,state,call);
    while (action==THERON_DIRECT_PLANE) {
        TheronV1ScenePlaneResult result;
        if (call->pc!=0xcbf9u || call->a!=4u ||
            !theron_v1_scene_plane_execute(plane,bus,map,mpr6,decimal,&result) ||
            result.pc!=call->return_pc) return THERON_DIRECT_INVALID;
        action=theron_v1_scene_direct_plane_return(source,bus,result.pc,state,call);
    }
    return action;
}

TheronV1SceneDirectAction theron_v1_scene_direct_finish(
    const TheronV1SceneDirectSource *s,const TheronV1BitmapBlockBus *b,uint8_t *ram,
    size_t size,uint16_t returned,bool decimal,TheronV1SceneDirect *st,
    TheronV1SceneDirectCall *out)
{
    if (!valid(s,b,st,out) || !ram || size<8192u || decimal || st->phase!=2u ||
        returned!=0xc1d3u) return THERON_DIRECT_INVALID;
    b->map_mpr5(b->context,st->saved_mpr5);
    ram[0x727]=0; ram[0x720]=0; ram[0x721]=0; ram[0x71b]=0xff;
    unsigned lo=(unsigned)ram[1]+ram[0x72b];
    uint8_t hi=ram[2];
    if (lo>255u) hi=(uint8_t)(hi+1u);
    ram[3]=(uint8_t)lo; ram[4]=hi;
    ram[1]=(uint8_t)st->saved_pointer; ram[2]=(uint8_t)(st->saved_pointer>>8);
    st->phase=3;
    *out=(TheronV1SceneDirectCall){.pc=(uint16_t)(((unsigned)hi<<8u)|(uint8_t)lo),
        .a=ram[2]};
    return THERON_DIRECT_RETURN;
}
