#include "theron_v1_startup_clear.h"
#include "theron_v1_scene_media_internal.h"
#define CLEAR_TAG UINT32_C(0x434c5231)
static uint32_t fingerprint(const uint8_t *p,size_t n)
{
    uint32_t h=UINT32_C(2166136261);
    while(n--) h=(h^*p++)*UINT32_C(16777619);
    return h;
}
bool theron_v1_startup_clear_source_read(const uint8_t *raw,size_t size,
    const char *md5,TheronV1StartupClearSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    if(!out || (!jp && !us) || !theron_v1_track02_raw_bytes_match_md5(raw,size,md5))
        return false;
    TheronV1StartupClearSource s={.tag=CLEAR_TAG,.jp=jp};
    /* Initial CD load bank $6D is source block 5 from the startup image. */
    size_t off=(jp?0x81800u:0x82000u)+5u*8192u+(0xd5fau&8191u);
    if(!scene_media_copy_user(raw,size,md5,off,s.code,sizeof s.code) ||
        fingerprint(s.code,sizeof s.code)!=(jp?UINT32_C(0xb05baf56):UINT32_C(0x3fddc043)))
        return false;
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
TheronV1StartupClearResult theron_v1_startup_clear_step(
    const TheronV1StartupClearSource *s,TheronV1StartupClear *st,
    TheronV1SystemIrq1Cpu *c,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    if(!s || s->tag!=CLEAR_TAG || !st || !c || !mpr || mpr[6]!=0x6du ||
        (c->core.p&0x28u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_CLEAR_INVALID;
    if((!st->active && (st->next_pc || c->core.pc!=0xd5fau)) ||
        (st->active && c->core.pc!=st->next_pc))
        return THERON_START_CLEAR_INVALID;
    unsigned off=(uint16_t)(c->core.pc-0xd5fau);
    if(off>0x18u) return THERON_START_CLEAR_INVALID;
    for(unsigned i=0;i<sizeof s->code;++i)
        if(b->peek(b->context,(uint16_t)(0xd5fau+i))!=s->code[i])
            return THERON_START_CLEAR_INVALID;
    unsigned len=1;
    switch(off) {
    case 0: case 3: {
        uint16_t a=(uint16_t)(s->code[off+1u]|((uint16_t)s->code[off+2u]<<8u));
        b->write(b->context,a,0); len=3; break;
    }
    case 6: c->x=s->code[off+1u]; nz(c,c->x); len=2; break;
    case 8: c->a=s->code[off+1u]; nz(c,c->a); len=2; break;
    case 0x0a: case 0x0d: case 0x10: {
        uint16_t a=(uint16_t)(s->code[off+1u]|((uint16_t)s->code[off+2u]<<8u));
        b->write(b->context,(uint16_t)(a+c->x),c->a); len=3; break;
    }
    case 0x13: --c->x; nz(c,c->x); break;
    case 0x14:
        if(c->core.p&0x80u) len=2;
        else { c->core.pc=0xd604u; len=0; }
        break;
    case 0x16: c->a=s->code[off+1u]; nz(c,c->a); len=2; break;
    case 0x18: {
        uint16_t ret=(uint16_t)(c->core.pc+2u);
        push(c,b,(uint8_t)(ret>>8u)); push(c,b,(uint8_t)ret);
        c->core.pc=(uint16_t)(s->code[off+1u]|((uint16_t)s->code[off+2u]<<8u));
        *st=(TheronV1StartupClear){0};
        return THERON_START_CLEAR_MAPPER;
    }
    default: return THERON_START_CLEAR_INVALID;
    }
    c->core.pc=(uint16_t)(c->core.pc+len);
    st->next_pc=c->core.pc; st->active=true;
    return THERON_START_CLEAR_STEP;
}
