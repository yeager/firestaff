#include "theron_v1_scene_collision_continuation.h"
#include "theron_v1_scene_media_internal.h"

#define CONT_TAG UINT32_C(0x43434e31)

static bool check(const uint8_t *track,size_t size,const char *md5,
    unsigned address,const uint8_t *expected,size_t n)
{
    uint8_t bytes[96];
    size_t off=(scene_media_jp(md5)?0x81800u:0x82000u)+5u*8192u+
        (address&8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,expected,n);
}

bool theron_v1_scene_collision_continuation_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneCollisionContinuationSource *out)
{
    TheronV1SceneCollisionGateSource gate;
    uint8_t code[]={
        0xa5,0x3f,0x1a,0x1a,0x18,0x65,0xb8,0x85,0xb8,0x20,0xe6,0xce,
        0x85,0xb3,0x20,0xf2,0xce,0x85,0xb6,0xa5,0xb8,0x1a,0x20,0xe6,
        0xce,0xc5,0xb3,0xf0,0x07,0x20,0xf2,0xce,0x05,0xb6,0x85,0xb6,
        0xa5,0xb6,0xf0,0x24,0x64,0x8a,0xa9,0x12,0xa6,0x40,0xa4,0x41,
        0x20,0x62,0x5d,0x80,0x17,0xa6,0xba,0xa4,0xb9,0x20,0x5c,0x5d,
        0xf0,0x0e,0xe6,0xb6,0x9c,0xcc,0x27,0xa6,0xba,0xa4,0xb9,0xa9,
        0xff,0x20,0xa3,0x5d,0xa5,0xb6,0xf0,0x06,0x20,0x3a,0xcc,0x07,
        0x3d,0x60
    };
    uint8_t sub[]={
        0x29,0x03,0xa6,0xba,0xa4,0xb9,0x20,0xdd,0x45,0x1f,0x59,0x60,
        0xa2,0x01,0x86,0x8a,0x64,0x8b,0xa2,0x18,0xa0,0x02,0x20,0xdd,
        0x45,0xb8,0xd1,0x60
    };
    static const uint8_t clear[]={0xa0,0x03,0xa9,0x00,0x99,0x04,0x29,
        0x88,0x10,0xfa,0x9c,0x08,0x29,0xa9,0x01,0x8d,0x09,0x29,0x60};
    if (!out || !theron_v1_scene_collision_gate_read(track,size,md5,&gate))
        return false;
    bool jp=scene_media_jp(md5);
    if (!jp) {
        code[49]=0x64; code[58]=0x5e; code[74]=0xa5;
        sub[7]=0xe3; sub[9]=0x32; sub[23]=0xe3;
    }
    if (!check(track,size,md5,0xce4e,code,sizeof code) ||
        !check(track,size,md5,0xcee6,sub,sizeof sub) ||
        !check(track,size,md5,0xcc3a,clear,sizeof clear)) return false;
    *out=(TheronV1SceneCollisionContinuationSource){CONT_TAG,jp};
    return true;
}

static TheronV1SceneCollisionContinuationRoute call(
    TheronV1SceneCollisionContinuation *c,TheronV1SceneCollisionCall *out,
    unsigned phase,uint16_t address,uint8_t a,uint8_t x,uint8_t y)
{
    c->phase=phase;
    *out=(TheronV1SceneCollisionCall){address,a,x,y};
    return THERON_COLLISION_CONT_CALL;
}
static TheronV1SceneCollisionContinuationRoute done(
    TheronV1SceneCollisionContinuation *c,TheronV1SceneCollisionLive *s)
{
    *c=(TheronV1SceneCollisionContinuation){0};
    return s->b6?THERON_COLLISION_CONT_CE9E:THERON_COLLISION_CONT_CEA4;
}
static TheronV1SceneCollisionContinuationRoute after_bits(
    const TheronV1SceneCollisionContinuationSource *src,TheronV1SceneCollisionLive *s,
    TheronV1SceneCollisionContinuation *c,TheronV1SceneCollisionCall *out)
{
    if (!s->b6) return done(c,s);
    s->zp8a=0;
    return call(c,out,5,src->jp?0x5d62:0x5d64,0x12,s->x40,s->y41);
}

TheronV1SceneCollisionContinuationRoute theron_v1_scene_collision_continue_begin(
    const TheronV1SceneCollisionContinuationSource *src,TheronV1SceneCollisionLive *s,
    TheronV1SceneCollisionContinuation *c,bool normal_alu,TheronV1SceneCollisionCall *out)
{
    if (!src || src->tag!=CONT_TAG || !s || !c || c->phase || c->source ||
        c->live || !out || !normal_alu || !s->da || !s->b6)
        return THERON_COLLISION_CONT_INVALID;
    s->b8=(uint8_t)(s->dir_3f+2u+s->b8);
    c->source=src; c->live=s;
    return call(c,out,1,src->jp?0x591f:0x5932,s->b8&3u,s->ba,s->b9);
}

TheronV1SceneCollisionContinuationRoute theron_v1_scene_collision_clear_begin(
    const TheronV1SceneCollisionContinuationSource *src,TheronV1SceneCollisionLive *s,
    TheronV1SceneCollisionContinuation *c,TheronV1SceneCollisionCall *out)
{
    if (!src || src->tag!=CONT_TAG || !s || !c || c->phase || c->source ||
        c->live || !out || !s->da || s->b6)
        return THERON_COLLISION_CONT_INVALID;
    c->source=src; c->live=s;
    return call(c,out,6,src->jp?0x5d5c:0x5d5e,0,s->ba,s->b9);
}

TheronV1SceneCollisionContinuationRoute theron_v1_scene_collision_continue_resume(
    const TheronV1SceneCollisionContinuationSource *src,TheronV1SceneCollisionLive *s,
    TheronV1SceneCollisionContinuation *c,uint8_t a,TheronV1SceneCollisionCall *out)
{
    if (!src || src->tag!=CONT_TAG || !s || !c || !out ||
        c->source!=src || c->live!=s || c->phase<1 || c->phase>7)
        return THERON_COLLISION_CONT_INVALID;
    switch (c->phase) {
    case 1:
        s->b3=a; s->zp8a=1; s->zp8b=0;
        return call(c,out,2,0xd1b8,a,0x18,2);
    case 2:
        s->b6=a;
        return call(c,out,3,src->jp?0x591f:0x5932,(uint8_t)(s->b8+1u)&3u,s->ba,s->b9);
    case 3:
        if (a==s->b3) return after_bits(src,s,c,out);
        s->zp8a=1; s->zp8b=0;
        return call(c,out,4,0xd1b8,a,0x18,2);
    case 4:
        s->b6|=a;
        return after_bits(src,s,c,out);
    case 5:
    case 7:
        return done(c,s);
    case 6:
        if (!a) return done(c,s);
        ++s->b6; s->ram27cc=0;
        return call(c,out,7,src->jp?0x5da3:0x5da5,0xff,s->ba,s->b9);
    default: return THERON_COLLISION_CONT_INVALID;
    }
}

bool theron_v1_scene_collision_return(const TheronV1SceneCollisionContinuationSource *src,
    uint16_t pc,TheronV1SceneCc88Queue *queue,uint8_t *zp3d)
{
    if (!src || src->tag!=CONT_TAG || pc!=0xce9e || !queue || !zp3d) return false;
    memset(queue->value_2904,0,sizeof queue->value_2904);
    queue->read_2908=0; queue->write_2909=1; *zp3d&=0xfeu;
    return true;
}
