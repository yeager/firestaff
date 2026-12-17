#include "theron_v1_startup_far_entry.h"
#include "theron_v1_scene_media_internal.h"

#define FAR_TAG UINT32_C(0x46524152)
static uint32_t fingerprint(const uint8_t *p,size_t n)
{
    uint32_t h=UINT32_C(2166136261);
    while(n--) h=(h^*p++)*UINT32_C(16777619);
    return h;
}
bool theron_v1_startup_far_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1StartupFarSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t base=jp?0x81800u:0x82000u;
    TheronV1StartupFarSource s={.tag=FAR_TAG,.jp=jp};
    if (!scene_media_copy_user(track,size,md5,base+((jp?0x41deu:0x41e1u)&8191u),
            s.call,sizeof s.call) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x45ddu:0x45e3u)&8191u),
            s.wrapper,sizeof s.wrapper) ||
        fingerprint(s.wrapper,sizeof s.wrapper)!=(jp?UINT32_C(0x456dc974):UINT32_C(0x7f0be268)) ||
        s.call[0]!=0x20u || s.call[1]!=(jp?0xddu:0xe3u) ||
        s.call[2]!=0x45u || s.call[3]!=0xfau || s.call[4]!=0xb5u)
        return false;
    *out=s;
    return true;
}
static void nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
}
static uint16_t stack(uint8_t sp,unsigned add)
{
    return (uint16_t)(0x2100u|(uint8_t)(sp+add));
}
static void push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint8_t v)
{
    b->write(b->context,stack(c->core.sp,0),v);
    --c->core.sp;
}
static uint8_t pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    ++c->core.sp;
    return b->read(b->context,stack(c->core.sp,0));
}
static void jsr(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,
    uint16_t target)
{
    uint16_t ret=(uint16_t)(c->core.pc+2u);
    push(c,b,(uint8_t)(ret>>8u)); push(c,b,(uint8_t)ret);
    c->core.pc=target;
}
static void adc(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    uint8_t a=c->a;
    unsigned sum=(unsigned)a+v+(c->core.p&1u);
    c->a=(uint8_t)sum;
    c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>>8u)|
        ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
    nz(c,c->a);
}
static uint8_t indirect(const TheronV1HostCpuIrqBus *b,uint8_t y)
{
    uint8_t lo=b->read(b->context,0x20d4u);
    uint8_t hi=b->read(b->context,0x20d5u);
    return b->read(b->context,(uint16_t)((lo|((uint16_t)hi<<8u))+y));
}
TheronV1StartupFarResult theron_v1_startup_far_entry_step(
    const TheronV1StartupFarSource *s,TheronV1StartupFarEntry *state,
    TheronV1SystemIrq1Cpu *c,uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    if (!s || s->tag!=FAR_TAG || !state || !c || !mpr || mpr[2]!=0x68u ||
        (c->core.p&0x28u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_FAR_INVALID;
    uint16_t caller=s->jp?0x41deu:0x41e1u, base=s->jp?0x45ddu:0x45e3u;
    if (!state->active) {
        if (state->next_pc || c->core.pc!=caller ||
            b->peek(b->context,0x2000u)!=0x68u) return THERON_START_FAR_INVALID;
        for(unsigned i=0;i<sizeof s->call;++i)
            if (b->peek(b->context,(uint16_t)(caller+i))!=s->call[i])
                return THERON_START_FAR_INVALID;
        state->saved_mpr6=mpr[6];
        jsr(c,b,base);
        state->next_pc=c->core.pc; state->active=true;
        return THERON_START_FAR_STEP;
    }
    if (c->core.pc!=state->next_pc) return THERON_START_FAR_INVALID;
    unsigned off=(unsigned)(uint16_t)(c->core.pc-base);
    if (off>0x42u || mpr[6]!=(off>0x3cu?0x6du:state->saved_mpr6))
        return THERON_START_FAR_INVALID;
    /* The wrapper modifies its JSR operand at offsets $43/$44. */
    for(unsigned i=0;i<sizeof s->wrapper;++i)
        if (i!=0x43u && i!=0x44u &&
            b->peek(b->context,(uint16_t)(base+i))!=s->wrapper[i])
            return THERON_START_FAR_INVALID;
    uint8_t op=s->wrapper[off], v=s->wrapper[off+1u];
    unsigned len=1;
    switch(off) {
    case 0x00: b->write(b->context,0x20d8u,c->a); len=2; break;
    case 0x02: b->write(b->context,0x20d9u,c->y); len=2; break;
    case 0x04:
        if (b->peek(b->context,stack(c->core.sp,1))!=(uint8_t)(caller+2u))
            return THERON_START_FAR_INVALID;
        c->a=pull(c,b); nz(c,c->a); break;
    case 0x05:
        if (b->peek(b->context,stack(c->core.sp,1))!=(uint8_t)((caller+2u)>>8u))
            return THERON_START_FAR_INVALID;
        c->y=pull(c,b); nz(c,c->y); break;
    case 0x06: b->write(b->context,0x20d4u,c->a); len=2; break;
    case 0x08: b->write(b->context,0x20d5u,c->y); len=2; break;
    case 0x0a: c->core.p&=(uint8_t)~1u; break;
    case 0x0b: adc(c,v); len=2; break;
    case 0x0d: { uint8_t t=c->a; c->a=c->y; c->y=t; break; }
    case 0x0e: adc(c,v); len=2; break;
    case 0x10: push(c,b,c->a); break;
    case 0x11: push(c,b,c->y); break;
    case 0x12: c->a=mpr[6]; len=2; break;
    case 0x14:
        if (c->a!=state->saved_mpr6) return THERON_START_FAR_INVALID;
        push(c,b,c->a); break;
    case 0x15: c->y=v; nz(c,c->y); len=2; break;
    case 0x17: case 0x1d: case 0x26:
        c->a=indirect(b,c->y); nz(c,c->a); len=2; break;
    case 0x19: case 0x23: {
        uint16_t addr=(uint16_t)(s->wrapper[off+1u]|((uint16_t)s->wrapper[off+2u]<<8u));
        b->write(b->context,addr,c->a); len=3; break;
    }
    case 0x1c: ++c->y; nz(c,c->y); break;
    case 0x1f: c->a&=v; nz(c,c->a); len=2; break;
    case 0x21: c->a|=v; nz(c,c->a); len=2; break;
    case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c:
        c->core.p=(uint8_t)((c->core.p&~1u)|(c->a&1u));
        c->a>>=1u; nz(c,c->a); break;
    case 0x2d:
        if (c->core.p&2u) return THERON_START_FAR_INVALID;
        len=0x0cu; break; /* BNE to $4616/$461C */
    case 0x39: c->core.p&=(uint8_t)~1u; break;
    case 0x3a:
        v=b->read(b->context,0x2000u);
        if (v!=0x68u) return THERON_START_FAR_INVALID;
        adc(c,v); len=2; break;
    case 0x3c:
        if (c->a!=0x6du) return THERON_START_FAR_INVALID;
        mpr[6]=c->a; len=2; break;
    case 0x3e:
        c->y=b->read(b->context,0x20d9u); nz(c,c->y); len=2; break;
    case 0x40:
        c->a=b->read(b->context,0x20d8u); nz(c,c->a); len=2; break;
    case 0x42:
        if (mpr[6]!=0x6du || b->peek(b->context,(uint16_t)(base+0x43u))!=0xfau ||
            b->peek(b->context,(uint16_t)(base+0x44u))!=0xd5u)
            return THERON_START_FAR_INVALID;
        jsr(c,b,0xd5fau);
        *state=(TheronV1StartupFarEntry){0};
        return THERON_START_FAR_CALLEE;
    default: return THERON_START_FAR_INVALID;
    }
    if (!len || (off!=0x2du && op==0)) return THERON_START_FAR_INVALID;
    c->core.pc=(uint16_t)(c->core.pc+len);
    state->next_pc=c->core.pc;
    return THERON_START_FAR_STEP;
}
