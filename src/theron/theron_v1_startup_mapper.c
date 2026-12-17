#include "theron_v1_startup_mapper.h"
#include "theron_v1_scene_media_internal.h"
#define MAP_TAG UINT32_C(0x4d415031)
bool theron_v1_startup_mapper_source_read(const uint8_t *raw,size_t size,
    const char *md5,TheronV1StartupMapperSource *out)
{
    static const uint8_t expected[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    if(!out || (!jp && !us) || !theron_v1_track02_raw_bytes_match_md5(raw,size,md5))
        return false;
    TheronV1StartupMapperSource s={.tag=MAP_TAG,.jp=jp};
    if(!scene_media_copy_user(raw,size,md5,(jp?0x81800u:0x82000u)+
        ((jp?0x44e7u:0x44edu)&8191u),s.code,sizeof s.code) ||
        memcmp(s.code,expected,sizeof expected)) return false;
    *out=s; return true;
}
static void nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
}
static void push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint8_t v)
{
    b->write(b->context,(uint16_t)(0x2100u|c->core.sp),v); --c->core.sp;
}
static uint8_t pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    ++c->core.sp; return b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
}
TheronV1StartupMapperResult theron_v1_startup_mapper_step(
    const TheronV1StartupMapperSource *s,TheronV1StartupMapper *st,
    TheronV1SystemIrq1Cpu *c,uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    if(!s || s->tag!=MAP_TAG || !st || !c || !mpr || mpr[2]!=0x68u ||
        mpr[6]!=0x6du || (c->core.p&0x28u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_MAPPER_INVALID;
    uint16_t base=s->jp?0x44e7u:0x44edu;
    if((!st->active && (st->next_pc || c->core.pc!=base)) ||
       (st->active && st->next_pc!=c->core.pc)) return THERON_START_MAPPER_INVALID;
    unsigned off=(uint16_t)(c->core.pc-base);
    if(off>=sizeof s->code) return THERON_START_MAPPER_INVALID;
    for(unsigned i=0;i<sizeof s->code;++i)
        if(b->peek(b->context,(uint16_t)(base+i))!=s->code[i])
            return THERON_START_MAPPER_INVALID;
    unsigned len=1;
    switch(off) {
    case 0: c->core.p&=(uint8_t)~0x20u; push(c,b,(uint8_t)(c->core.p|0x10u)); break;
    case 1: push(c,b,c->a); break;
    case 2: c->core.p&=(uint8_t)~1u; break;
    case 3: {
        uint8_t v=b->read(b->context,0x2000u),a=c->a;
        unsigned sum=(unsigned)a+v+(c->core.p&1u);
        c->a=(uint8_t)sum;
        c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>>8u)|
            ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
        nz(c,c->a); len=2; break;
    }
    case 5: mpr[3]=c->a; len=2; break;
    case 7: c->a=pull(c,b); nz(c,c->a); break;
    case 8: c->core.p=pull(c,b); break;
    case 9: {
        uint8_t sp=c->core.sp;
        uint16_t lo=(uint16_t)(0x2100u|(uint8_t)(sp+1u));
        uint16_t hi=(uint16_t)(0x2100u|(uint8_t)(sp+2u));
        if(b->peek(b->context,lo)!=0x14u || b->peek(b->context,hi)!=0xd6u)
            return THERON_START_MAPPER_INVALID;
        uint16_t ret=pull(c,b); ret|=(uint16_t)pull(c,b)<<8u;
        c->core.pc=(uint16_t)(ret+1u);
        *st=(TheronV1StartupMapper){0};
        return THERON_START_MAPPER_RETURN;
    }
    default: return THERON_START_MAPPER_INVALID;
    }
    c->core.pc=(uint16_t)(c->core.pc+len);
    st->next_pc=c->core.pc; st->active=true;
    return THERON_START_MAPPER_STEP;
}
