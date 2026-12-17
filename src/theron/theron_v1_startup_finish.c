#include "theron_v1_startup_finish.h"
#include "theron_v1_scene_media_internal.h"
#define FINISH_TAG UINT32_C(0x46494e31)
bool theron_v1_startup_finish_source_read(const uint8_t *raw,size_t size,
    const char *md5,TheronV1StartupFinishSource *out)
{
    static const uint8_t expected[]={0xee,0x26,0x29,0x60};
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    uint8_t code[sizeof expected];
    if(!out || (!jp && !us) || !theron_v1_track02_raw_bytes_match_md5(raw,size,md5) ||
       !scene_media_copy_user(raw,size,md5,(jp?0x81800u:0x82000u)+5u*8192u+
         (0xd649u&8191u),code,sizeof code) || memcmp(code,expected,sizeof code)) return false;
    *out=(TheronV1StartupFinishSource){FINISH_TAG,jp}; return true;
}
TheronV1StartupFinishResult theron_v1_startup_finish_step(
    const TheronV1StartupFinishSource *s,TheronV1StartupFinish *st,
    TheronV1SystemIrq1Cpu *c,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    static const uint8_t code[]={0xee,0x26,0x29,0x60};
    if(!s || s->tag!=FINISH_TAG || !st || !c || !mpr || mpr[6]!=0x6du ||
       (c->core.p&0x20u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_FINISH_INVALID;
    if((!st->active && (st->next_pc || c->core.pc!=0xd649u)) ||
       (st->active && st->next_pc!=c->core.pc)) return THERON_START_FINISH_INVALID;
    for(unsigned i=0;i<sizeof code;++i)
        if(b->peek(b->context,(uint16_t)(0xd649u+i))!=code[i])
            return THERON_START_FINISH_INVALID;
    if(c->core.pc==0xd649u) {
        uint8_t v=(uint8_t)(b->read(b->context,0x2926u)+1u);
        c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
        b->write(b->context,0x2926u,v); c->core.pc=0xd64cu;
        st->active=true; st->next_pc=c->core.pc; return THERON_START_FINISH_STEP;
    }
    if(c->core.pc!=0xd64cu) return THERON_START_FINISH_INVALID;
    uint8_t sp=c->core.sp;
    uint16_t lo=(uint16_t)(0x2100u|(uint8_t)(sp+1u));
    uint16_t hi=(uint16_t)(0x2100u|(uint8_t)(sp+2u));
    if(b->peek(b->context,lo)!=(s->jp?0x21u:0x27u) || b->peek(b->context,hi)!=0x46u)
        return THERON_START_FINISH_INVALID;
    ++c->core.sp; uint16_t ret=b->read(b->context,lo);
    ++c->core.sp; ret|=(uint16_t)b->read(b->context,hi)<<8u;
    c->core.pc=(uint16_t)(ret+1u); *st=(TheronV1StartupFinish){0};
    return THERON_START_FINISH_WRAPPER;
}
