#include "theron_v1_scene_collision_wait.h"
#include "theron_v1_scene_media_internal.h"

#define WAIT_TAG UINT32_C(0x43574c31)
static bool check(const uint8_t *track,size_t size,const char *md5,
    unsigned address,const uint8_t *expected,size_t n)
{
    uint8_t bytes[64];
    size_t off=(scene_media_jp(md5)?0x81800u:0x82000u)+3u*8192u+
        (address&8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,expected,n);
}
bool theron_v1_scene_collision_wait_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneCollisionWaitSource *out)
{
    uint8_t code[]={
        0x48,0x20,0x42,0xe0,0x20,0x45,0xe0,0xc9,0x00,0xd0,0xf9,0x68,
        0x85,0xfa,0x0a,0x65,0xfa,0x0a,0x65,0xfa,0xaa,0xbd,0x2f,0xd0,
        0x85,0xfa,0xbd,0x30,0xd0,0x85,0xfb,0xbd,0x31,0xd0,0x85,0xf8,
        0xbd,0x32,0xd0,0x85,0xf9,0xbd,0x33,0xd0,0x85,0xff,0x64,0xfe,
        0x4c,0x3c,0xe0
    };
    if (!track || !md5 || !out ||
        (!scene_media_jp(md5) && strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
            !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    if (!jp) {
        code[0x16]=0x3d; code[0x1b]=0x3e; code[0x20]=0x3f;
        code[0x25]=0x40; code[0x2a]=0x41;
    }
    if (!check(track,size,md5,jp?0xd18b:0xd199,code,sizeof code)) return false;
    *out=(TheronV1SceneCollisionWaitSource){WAIT_TAG,jp}; return true;
}
TheronV1SceneCollisionWaitRoute theron_v1_scene_collision_wait_begin(
    const TheronV1SceneCollisionWaitSource *source,uint16_t pc,
    TheronV1SceneCollisionRegisters regs,TheronV1SceneCollisionWait *wait)
{
    if (!source || source->tag!=WAIT_TAG || pc!=(source->jp?0xd18b:0xd199) ||
        !wait || wait->source || wait->phase) return THERON_COLLISION_WAIT_INVALID;
    *wait=(TheronV1SceneCollisionWait){source,regs.a,1};
    return THERON_COLLISION_WAIT_CALL_E042;
}
TheronV1SceneCollisionWaitRoute theron_v1_scene_collision_wait_resume(
    const TheronV1SceneCollisionWaitSource *source,TheronV1SceneCollisionWait *wait,
    TheronV1SceneCollisionRegisters regs,bool normal_alu,
    TheronV1SceneGroundBankView view,void *ctx,TheronV1SceneCollisionWaitResult *out)
{
    if (!source || source->tag!=WAIT_TAG || !wait || wait->source!=source ||
        (wait->phase!=1 && wait->phase!=2) || !out)
        return THERON_COLLISION_WAIT_INVALID;
    if (wait->phase==1 || regs.a) {
        wait->phase=2;
        return THERON_COLLISION_WAIT_CALL_E045;
    }
    TheronV1SceneGroundBank bank;
    unsigned a=wait->saved_a,carry=a>>7;
    unsigned v=(uint8_t)(a<<1u)+a+carry;
    a=(uint8_t)v; carry=a>>7;
    v=(uint8_t)(a<<1u)+wait->saved_a+carry;
    uint8_t index=(uint8_t)v;
    unsigned offset=(source->jp?0x102fu:0x103du)+index;
    if (!normal_alu || !view || !view(ctx,0x6bu,&bank) || bank.bank!=0x6bu ||
        !bank.bytes || bank.size>8192u || offset+5u>bank.size)
        return THERON_COLLISION_WAIT_INVALID;
    const uint8_t *p=bank.bytes+offset;
    TheronV1SceneCollisionWaitResult r={
        .regs={p[4],index,regs.y},.index=index,.fa=p[0],.fb=p[1],
        .f8=p[2],.f9=p[3],.ff=p[4],.fe=0
    };
    *out=r; *wait=(TheronV1SceneCollisionWait){0};
    return THERON_COLLISION_WAIT_JUMP_E03C;
}
