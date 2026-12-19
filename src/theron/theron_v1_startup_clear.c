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
    off=(jp?0x81800u:0x82000u)+5u*8192u+(0xd615u&8191u);
    if (!scene_media_copy_user(raw,size,md5,off,s.tail,sizeof s.tail) ||
        fingerprint(s.tail,sizeof s.tail)!=(jp?UINT32_C(0xea5283ff):UINT32_C(0x7557d297)))
        return false;
    if (!scene_media_copy_user(raw,size,md5,(jp?0x81800u:0x82000u)+
            ((jp?0x41e3u:0x41e6u)&8191u),s.post_call,sizeof s.post_call) ||
        !scene_media_copy_user(raw,size,md5,(jp?0x81800u:0x82000u)+
            ((jp?0x421du:0x4220u)&8191u),s.post_code,sizeof s.post_code) ||
        s.post_call[0]!=0x20 || s.post_call[1]!=(jp?0x1d:0x20) ||
        s.post_call[2]!=0x42 ||
        memcmp(s.post_code,(const uint8_t[]){0x64,0xda,0xa9,0x01,0x60},5))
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
    if(!s || s->tag!=CLEAR_TAG || !st || !c || !mpr ||
        mpr[0]!=0xffu || mpr[1]!=0xf8u || mpr[2]!=0x68u ||
        mpr[6]!=0x6du || mpr[7]!=0 ||
        (c->core.p&0x28u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_CLEAR_INVALID;
    /* The far wrapper skips the two inline descriptor bytes when it
     * preserves its caller. The outer $403F frame belongs to JSR $4190. */
    uint8_t sp=c->core.sp;
    uint8_t saved=b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+3u)));
    const uint16_t words[]={s->jp?0x4621u:0x4627u,s->jp?0x41e2u:0x41e5u,0x403fu};
    const unsigned offsets[]={1u,4u,6u};
    if (saved<0x68u || saved>0x87u || (st->active && saved!=st->saved_mpr6))
        return THERON_START_CLEAR_INVALID;
    for (unsigned j=0;j<3;j++)
        if (b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+offsets[j])))!=(uint8_t)words[j] ||
            b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+offsets[j]+1u)))!=(uint8_t)(words[j]>>8u))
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
    st->saved_mpr6=saved; st->next_pc=c->core.pc; st->active=true;
    return THERON_START_CLEAR_STEP;
}

unsigned theron_v1_startup_clear_cycles(uint16_t pc,uint8_t p)
{
    switch(pc) {
    case 0xd5fa: case 0xd5fd: case 0xd604: case 0xd607: case 0xd60a: return 5;
    case 0xd600: case 0xd602: case 0xd60d: case 0xd610: return 2;
    case 0xd60e: return p&0x80u ? 4u : 2u;
    case 0xd612: return 7;
    default: return 0;
    }
}

static uint16_t stack_at(uint8_t sp,unsigned n)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+n)); }
static bool pair(const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned n,uint16_t v)
{
    return b->peek(b->context,stack_at(sp,n))==(uint8_t)v &&
        b->peek(b->context,stack_at(sp,n+1u))==(uint8_t)(v>>8u);
}
static uint8_t pop_tail(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    ++c->core.sp;
    return b->read(b->context,stack_at(c->core.sp,0));
}
static void transfer_tail(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,
    uint16_t src,uint16_t dest,unsigned count,bool alternate)
{
    /* HuC6280 block moves save Y,A,X on the hardware stack. Both source
     * transfers here touch only mapped memory. No interrupt is accepted
     * until the instruction completes. */
    push(c,b,c->y); push(c,b,c->a); push(c,b,c->x);
    for(unsigned i=0;i<count;i++) {
        uint16_t at=(uint16_t)(src+(alternate?(i&1u):i));
        uint8_t v=b->read(b->context,at);
        b->write(b->context,(uint16_t)(dest+i),v);
    }
    c->x=pop_tail(c,b); c->a=pop_tail(c,b); c->y=pop_tail(c,b);
}
TheronV1StartupClearTailResult theron_v1_startup_clear_tail_step(
    const TheronV1StartupClearSource *s,TheronV1StartupClearTail *st,
    TheronV1SystemIrq1Cpu *c,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b,
    unsigned *cycles)
{
    if (!s || s->tag!=CLEAR_TAG || !st || !c || !mpr || !b || !b->peek ||
        !b->read || !b->write || !cycles || (c->core.p&0x28u) ||
        mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 || mpr[3]!=0x76 ||
        mpr[6]!=0x6d || mpr[7]!=0) return THERON_START_TAIL_INVALID;
    *cycles=0;
    if ((!st->active && (st->next_pc || c->core.pc!=0xd615u)) ||
        (st->active && st->next_pc!=c->core.pc)) return THERON_START_TAIL_INVALID;
    uint8_t sp=c->core.sp;
    /* Far wrapper return, saved MPR6, caller JSR and outer $403D frame. */
    uint8_t saved=b->peek(b->context,stack_at(sp,3));
    if (saved<0x68u || saved>0x87u || !pair(b,sp,1,s->jp?0x4621u:0x4627u) ||
        !pair(b,sp,4,s->jp?0x41e2u:0x41e5u) || !pair(b,sp,6,0x403fu))
        return THERON_START_TAIL_INVALID;
    for(unsigned i=0;i<sizeof s->tail;i++)
        if(b->peek(b->context,(uint16_t)(0xd615u+i))!=s->tail[i])
            return THERON_START_TAIL_INVALID;
    TheronV1StartupClearTailResult result=THERON_START_TAIL_STEP;
    uint16_t pc=c->core.pc;
    unsigned off=(uint16_t)(pc-0xd615u);
    unsigned len=0,n=0;
    switch(pc) {
    case 0xd615: transfer_tail(c,b,0x6bf7,0x28bc,32,false); len=7; n=17+6*32; break;
    case 0xd61c: case 0xd61f: {
        uint16_t a=(uint16_t)(s->tail[off+1u]|((uint16_t)s->tail[off+2u]<<8u));
        b->write(b->context,a,0); len=3; n=5; break;
    }
    case 0xd622: case 0xd626: case 0xd62a: case 0xd630:
    case 0xd63e: case 0xd642:
        c->a=s->tail[off+1u]; nz(c,c->a); len=2; n=2; break;
    case 0xd624: case 0xd628: case 0xd62c: case 0xd632:
    case 0xd640: case 0xd644:
        b->write(b->context,(uint16_t)(0x2000u|s->tail[off+1u]),c->a);
        len=2; n=4; break;
    case 0xd62e:
        b->write(b->context,(uint16_t)(0x2000u|s->tail[off+1u]),0);
        len=2; n=4; break;
    case 0xd634: case 0xd646: {
        uint16_t ret=(uint16_t)(pc+2u);
        push(c,b,(uint8_t)(ret>>8u)); push(c,b,(uint8_t)ret);
        c->core.pc=(uint16_t)(s->tail[off+1u]|((uint16_t)s->tail[off+2u]<<8u));
        st->active=true; st->next_pc=(uint16_t)(pc+3u);
        *cycles=7; return THERON_START_TAIL_WAIT;
    }
    case 0xd637:
        transfer_tail(c,b,0x411d,0x28bc,32,true); len=7; n=17+6*32; break;
    case 0xd649: {
        uint8_t v=(uint8_t)(b->read(b->context,0x2926u)+1u);
        b->write(b->context,0x2926u,v); nz(c,v); len=3; n=7; break;
    }
    case 0xd64c: {
        uint16_t ret=pop_tail(c,b); ret|=(uint16_t)pop_tail(c,b)<<8u;
        c->core.pc=(uint16_t)(ret+1u);
        *st=(TheronV1StartupClearTail){0}; *cycles=7;
        return THERON_START_TAIL_RETURN;
    }
    default: return THERON_START_TAIL_INVALID;
    }
    c->core.pc=(uint16_t)(pc+len); st->active=true; st->next_pc=c->core.pc;
    *cycles=n; return result;
}

TheronV1StartupPostResult theron_v1_startup_post_clear_step(
    const TheronV1StartupClearSource *s,TheronV1SystemIrq1Cpu *c,
    const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b,unsigned *cycles)
{
    if (!s || s->tag!=CLEAR_TAG || !c || !mpr || !b || !b->peek ||
        !b->read || !b->write || !cycles || (c->core.p&0x28u) ||
        mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 || mpr[7]!=0)
        return THERON_START_POST_INVALID;
    *cycles=0;
    uint16_t caller=s->jp?0x41e3u:0x41e6u, base=s->jp?0x421du:0x4220u;
    uint16_t pc=c->core.pc;
    uint8_t sp=c->core.sp;
    bool entering=pc==caller;
    if (!entering && pc!=base && pc!=base+2u && pc!=base+4u)
        return THERON_START_POST_INVALID;
    if (!pair(b,sp,entering?1u:3u,0x403fu) ||
        (!entering && !pair(b,sp,1,(uint16_t)(caller+2u))))
        return THERON_START_POST_INVALID;
    for(unsigned i=0;i<sizeof s->post_call;i++)
        if (b->peek(b->context,(uint16_t)(caller+i))!=s->post_call[i])
            return THERON_START_POST_INVALID;
    for(unsigned i=0;i<sizeof s->post_code;i++)
        if (b->peek(b->context,(uint16_t)(base+i))!=s->post_code[i])
            return THERON_START_POST_INVALID;
    if (entering) {
        uint16_t ret=(uint16_t)(caller+2u);
        push(c,b,(uint8_t)(ret>>8u)); push(c,b,(uint8_t)ret);
        c->core.pc=base; *cycles=7;
    } else if (pc==base) {
        b->write(b->context,0x20dau,0); c->core.pc+=2; *cycles=4;
    } else if (pc==base+2u) {
        c->a=1; nz(c,c->a); c->core.pc+=2; *cycles=2;
    } else {
        uint16_t ret=pop_tail(c,b); ret|=(uint16_t)pop_tail(c,b)<<8u;
        c->core.pc=(uint16_t)(ret+1u); *cycles=7;
        return THERON_START_POST_RETURN;
    }
    return THERON_START_POST_STEP;
}
