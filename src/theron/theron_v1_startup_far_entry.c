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
        !scene_media_copy_user(track,size,md5,base+(0x41a7u&8191u),
            s.bat_call,sizeof s.bat_call) ||
        !scene_media_copy_user(track,size,md5,base+(0x4159u&8191u),
            s.scene_call,sizeof s.scene_call) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x4200u:0x4203u)&8191u),
            s.play_call,sizeof s.play_call) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x420au:0x420du)&8191u),
            s.finish_call,sizeof s.finish_call) ||
        !scene_media_copy_user(track,size,md5,base+0x45u,s.game_call,sizeof s.game_call) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x45ddu:0x45e3u)&8191u),
            s.wrapper,sizeof s.wrapper) ||
        fingerprint(s.wrapper,sizeof s.wrapper)!=(jp?UINT32_C(0x456dc974):UINT32_C(0x7f0be268)) ||
        s.call[0]!=0x20u || s.call[1]!=(jp?0xddu:0xe3u) ||
        s.call[2]!=0x45u || s.call[3]!=0xfau || s.call[4]!=0xb5u ||
        s.bat_call[0]!=0x20u || s.bat_call[1]!=(jp?0xddu:0xe3u) ||
        s.bat_call[2]!=0x45u || s.bat_call[3]!=(jp?0x68u:0xa3u) ||
        s.bat_call[4]!=0xb8u ||
        s.scene_call[0]!=0x20u || s.scene_call[1]!=(jp?0xddu:0xe3u) ||
        s.scene_call[2]!=0x45u || s.scene_call[3]!=(jp?0xb5u:0xf0u) ||
        s.scene_call[4]!=0xb9u || s.play_call[0]!=0x20u ||
        s.play_call[1]!=(jp?0xddu:0xe3u) || s.play_call[2]!=0x45u ||
        s.play_call[3]!=(jp?0x9au:0xadu) || s.play_call[4]!=0x4bu ||
        memcmp(s.finish_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x3a,0xac},5) ||
        memcmp(s.game_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,
            jp?0x60:0x12,jp?0xbc:0xbe},5))
        return false;
    for (unsigned i=0;i<2;i++) {
        unsigned pc=(jp?0xcbb5u:0xcbc8u)+i*10u;
        const uint8_t expected[]={0x20,jp?0xddu:0xe3u,0x45u,
            i?0xe4u:0xd7u,i?0x94u:0x93u};
        if (!scene_media_copy_user(track,size,md5,base+2u*8192u+(pc&8191u),
                s.nested_call[i],5) || memcmp(s.nested_call[i],expected,5))
            return false;
    }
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
unsigned theron_v1_startup_far_entry_cycles(uint16_t pc,bool jp)
{
    if (pc==0x41a7u || pc==0x4159u || pc==(jp?0x41deu:0x41e1u) ||
        pc==(jp?0x4200u:0x4203u) || pc==(jp?0x420au:0x420du) || pc==0x4045u ||
        pc==(jp?0xcbb5u:0xcbc8u) ||
        pc==(jp?0xcbbfu:0xcbd2u)) return 7;
    unsigned off=(uint16_t)(pc-(jp?0x45ddu:0x45e3u));
    switch(off) {
    case 0x00: case 0x02: case 0x04: case 0x05: case 0x06: case 0x08:
    case 0x12: case 0x3a: case 0x3e: case 0x40: return 4;
    case 0x0a: case 0x0b: case 0x0e: case 0x15: case 0x1c: case 0x1f:
    case 0x21: case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c:
    case 0x39: return 2;
    case 0x0d: case 0x10: case 0x11: case 0x14: return 3;
    case 0x17: case 0x1d: case 0x26: case 0x42: return 7;
    case 0x19: case 0x23: case 0x3c: return 5;
    case 0x2d: return 4;
    default: return 0;
    }
}

TheronV1StartupFarResult theron_v1_startup_far_entry_step(
    const TheronV1StartupFarSource *s,TheronV1StartupFarEntry *state,
    TheronV1SystemIrq1Cpu *c,uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    if (!s || s->tag!=FAR_TAG || !state || !c || !mpr || mpr[2]!=0x68u ||
        (c->core.p&0x28u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_FAR_INVALID;
    uint16_t clear_caller=s->jp?0x41deu:0x41e1u, base=s->jp?0x45ddu:0x45e3u;
    uint16_t caller=state->active ? state->caller : c->core.pc;
    bool play=caller==(s->jp?0x4200u:0x4203u);
    bool finish=caller==(s->jp?0x420au:0x420du);
    bool game=caller==0x4045u;
    int nested=caller==(s->jp?0xcbb5u:0xcbc8u)?0:
        caller==(s->jp?0xcbbfu:0xcbd2u)?1:-1;
    if (caller!=0x41a7u && caller!=0x4159u && caller!=clear_caller && !play && !finish && !game && nested<0)
        return THERON_START_FAR_INVALID;
    bool bat=caller==0x41a7u;
    bool scene=caller==0x4159u;
    const uint8_t *call=bat ? s->bat_call : scene ? s->scene_call :
        play ? s->play_call : finish ? s->finish_call : game ? s->game_call :
        nested>=0 ? s->nested_call[nested] : s->call;
    if (!state->active) {
        if (state->next_pc || c->core.pc!=caller ||
            b->peek(b->context,0x2000u)!=0x68u) return THERON_START_FAR_INVALID;
        if ((play || finish) && (mpr[6]!=0x69u ||
            b->peek(b->context,stack(c->core.sp,1))!=0x3fu ||
            b->peek(b->context,stack(c->core.sp,2))!=0x40u))
            return THERON_START_FAR_INVALID;
        if (game && (mpr[6]!=0x69u || c->core.sp!=0xffu ||
            !(b->peek(b->context,0x267cu)&0x80u))) return THERON_START_FAR_INVALID;
        if (nested>=0) {
            uint16_t outer=s->jp?0x4621u:0x4627u;
            uint16_t trampoline=s->jp?0x4577u:0x457du;
            uint16_t resumed=s->jp?0x4204u:0x4207u;
            const uint8_t frame[]={(uint8_t)trampoline,(uint8_t)(trampoline>>8),
                (uint8_t)outer,(uint8_t)(outer>>8),0x69,
                (uint8_t)resumed,(uint8_t)(resumed>>8),0x3f,0x40};
            if (mpr[6]!=0x6au || c->core.sp!=0xf6u)
                return THERON_START_FAR_INVALID;
            for (unsigned i=0;i<sizeof frame;i++)
                if (b->peek(b->context,stack(c->core.sp,i+1u))!=frame[i])
                    return THERON_START_FAR_INVALID;
        }
        for(unsigned i=0;i<sizeof s->call;++i)
            if (b->peek(b->context,(uint16_t)(caller+i))!=call[i])
                return THERON_START_FAR_INVALID;
        state->saved_mpr6=mpr[6];
        state->caller=caller;
        jsr(c,b,base);
        state->next_pc=c->core.pc; state->active=true;
        return THERON_START_FAR_STEP;
    }
    if (c->core.pc!=state->next_pc) return THERON_START_FAR_INVALID;
    unsigned off=(unsigned)(uint16_t)(c->core.pc-base);
    if (off>0x42u || mpr[6]!=(off>0x3cu?(nested>=0?0x6cu:play?0x6au:0x6du):state->saved_mpr6))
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
        if (c->a!=(nested>=0?0x6cu:play?0x6au:0x6du)) return THERON_START_FAR_INVALID;
        mpr[6]=c->a; len=2; break;
    case 0x3e:
        c->y=b->read(b->context,0x20d9u); nz(c,c->y); len=2; break;
    case 0x40:
        c->a=b->read(b->context,0x20d8u); nz(c,c->a); len=2; break;
    case 0x42: {
        uint16_t target=bat?(s->jp?0xd868u:0xd8a3u):
            scene?(s->jp?0xd9b5u:0xd9f0u):
            play?(s->jp?0xcb9au:0xcbadu):finish?0xcc3au:game?
            (s->jp?0xdc60u:0xde12u):nested>=0?
            (nested==0?0xd3d7u:0xd4e4u):0xd5fau;
        if (mpr[6]!=(nested>=0?0x6cu:play?0x6au:0x6du) ||
            b->peek(b->context,(uint16_t)(base+0x43u))!=(uint8_t)target ||
            b->peek(b->context,(uint16_t)(base+0x44u))!=(uint8_t)(target>>8u))
            return THERON_START_FAR_INVALID;
        jsr(c,b,target);
        *state=(TheronV1StartupFarEntry){0};
        return THERON_START_FAR_CALLEE;
    }
    default: return THERON_START_FAR_INVALID;
    }
    if (!len || (off!=0x2du && op==0)) return THERON_START_FAR_INVALID;
    c->core.pc=(uint16_t)(c->core.pc+len);
    state->next_pc=c->core.pc;
    return THERON_START_FAR_STEP;
}
