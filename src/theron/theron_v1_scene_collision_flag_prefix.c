#include "theron_v1_scene_collision_flag_prefix.h"
#include "theron_v1_scene_media_internal.h"

#define FLAG_TAG UINT32_C(0x43465031)
static bool check(const uint8_t *track,size_t size,const char *md5,
    unsigned bank,unsigned address,const uint8_t *expected,size_t n)
{
    uint8_t bytes[64];
    size_t off=(scene_media_jp(md5)?0x81800u:0x82000u)+bank*8192u+
        (address&8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,expected,n);
}
bool theron_v1_scene_collision_flag_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneCollisionFlagSource *out)
{
    uint8_t stub[]={0x20,0xdd,0x45,0x21,0x71,0x60};
    uint8_t entry[]={
        0x20,0x9f,0x45,0x86,0x8c,0x84,0x8d,0x85,0x8b,0x0a,0x65,0x8b,
        0x0a,0x65,0x8b,0xaa,0xa5,0x8a,0xf0,0x07,0xa5,0x29,0xc5,0x3e,
        0xf0,0x01,0x60,0xa5,0x8a,0xc9,0x02,0x90,0x24,0xa6,0x29,0x3a,
        0x20,0x9c,0x47,0xa9,0x0c,0x8d
    };
    uint8_t distance[]={
        0xa5,0x8c,0x38,0xe5,0x40,0xb0,0x03,0x49,0xff,0x1a,0x85,0xc4,
        0xa5,0x8d,0x38,0xe5,0x41,0xb0,0x03,0x49,0xff,0x1a,0x18,0x65,
        0xc4,0xdd,0x35,0xd0,0x90,0x01,0x60,0xa5,0x8b,0x44,0x02,0x60,
        0x60
    };
    if (!track || !md5 || !out ||
        (!scene_media_jp(md5) && strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
            !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    if (!jp) {
        stub[1]=0xe3; stub[3]=0x2f;
        entry[1]=0xa5; entry[0x25]=0xa2;
        distance[0x1a]=0x43;
    }
    if (!check(track,size,md5,0,jp?0x5d62:0x5d64,stub,sizeof stub) ||
        !check(track,size,md5,3,jp?0x7121:0x712f,entry,sizeof entry) ||
        !check(track,size,md5,3,jp?0x7166:0x7174,distance,sizeof distance))
        return false;
    *out=(TheronV1SceneCollisionFlagSource){FLAG_TAG,jp};
    return true;
}

/* Return the 8-bit result and carry of a HuC6280 binary ADC. */
static uint8_t adc(uint8_t a,uint8_t b,unsigned *carry)
{
    unsigned v=(unsigned)a+b+*carry;
    *carry=v>>8; return (uint8_t)v;
}
static uint8_t asl(uint8_t a,unsigned *carry)
{
    *carry=a>>7; return (uint8_t)(a<<1u);
}
static uint8_t delta(uint8_t a,uint8_t b)
{
    return a>=b?(uint8_t)(a-b):(uint8_t)(b-a);
}
TheronV1SceneCollisionFlagRoute theron_v1_scene_collision_flag_prefix(
    const TheronV1SceneCollisionFlagSource *source,
    const TheronV1SceneCollisionFlagLive *s,bool normal_alu,
    TheronV1SceneGroundBankView view,void *ctx,TheronV1SceneCollisionFlagResult *out)
{
    if (!source || source->tag!=FLAG_TAG || !s || !normal_alu || !out)
        return THERON_COLLISION_FLAG_INVALID;
    TheronV1SceneCollisionFlagResult r={.y=s->y,.zp_8b=s->a,.zp_8c=s->x,
        .zp_8d=s->y,.zp_c4=s->zp_c4};
    unsigned carry=0;
    uint8_t a=asl(s->a,&carry);
    a=adc(a,s->a,&carry); a=asl(a,&carry); a=adc(a,s->a,&carry);
    r.x=a;
    if (s->mode_8a && s->byte_29!=s->byte_3e) {
        r.a=s->byte_29; *out=r; return THERON_COLLISION_FLAG_RETURN;
    }
    if (s->mode_8a>=2u) {
        r.a=(uint8_t)(s->mode_8a-1u); r.x=s->byte_29;
        r.call_address=source->jp?0x479c:0x47a2;
        *out=r; return THERON_COLLISION_FLAG_CALL_479C;
    }
    TheronV1SceneGroundBank bank;
    unsigned offset=(source->jp?0x1035u:0x1043u)+r.x;
    if (!view || !view(ctx,0x6bu,&bank) || bank.bank!=0x6bu ||
        !bank.bytes || bank.size>8192u || offset>=bank.size)
        return THERON_COLLISION_FLAG_INVALID;
    r.zp_c4=delta(s->x,s->party_40);
    r.a=(uint8_t)(r.zp_c4+delta(s->y,s->party_41));
    if (r.a<bank.bytes[offset]) {
        r.a=s->a;
        r.call_address=source->jp?0xd18b:0xd199;
        *out=r; return THERON_COLLISION_FLAG_CALL_D18B;
    }
    *out=r; return THERON_COLLISION_FLAG_RETURN;
}
