#include "theron_v1_startup_c7_prefix.h"
#include "theron_v1_startup_reference_far_frame.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x43375031)
bool theron_v1_startup_c7_prefix_read(const uint8_t *raw,size_t n,const char *md5,
    TheronV1StartupC7PrefixSource *out)
{
    if (!raw || !md5 || !out || !theron_v1_track02_raw_bytes_match_md5(raw,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    if (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5))
        return false;
    size_t base=jp?0x81800u:0x82000u;
    TheronV1StartupC7PrefixSource s={.jp=jp,.tag=TAG};
    const uint8_t caller[]={0xa9,8,0x20,jp?0xfb:0x01,jp?0x44:0x45,0xa9,8,0x20,jp?0x4a:0xcd,0xba};
    const uint8_t child[]={0xa0,8,0x84,7,0xa9,8,0x20,jp?0xfb:0x01,jp?0x44:0x45,0x20,jp?0x20:0xa3,0xb9};
    const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
    if (!scene_media_copy_user(raw,n,md5,base+((jp?0x492cu:0x4932u)&8191u),s.caller,sizeof s.caller) ||
        !scene_media_copy_user(raw,n,md5,base+3u*8192u+((jp?0xc7f5u:0xc803u)&8191u),s.child,sizeof s.child) ||
        !scene_media_copy_user(raw,n,md5,base+((jp?0x44fbu:0x4501u)&8191u),s.mapper,sizeof s.mapper) ||
        !scene_media_copy_user(raw,n,md5,base+8u*8192u+((jp?0xba4au:0xbacdu)&8191u),s.direct,sizeof s.direct) ||
        !scene_media_copy_user(raw,n,md5,base+((jp?0x5981u:0x5983u)&8191u),s.helper,sizeof s.helper) ||
        memcmp(s.caller,caller,sizeof caller) || memcmp(s.child,child,sizeof child) ||
        memcmp(s.mapper,map,sizeof map)) return false;
    const uint8_t jp_start[]={0x73,0xa7,0x20,0x2c,0x2f,0x15,0x00,0x85,0xb7,0x20,0x81,0x59},
        us_start[]={0x73,0xa7,0x20,0x09,0x2f,0x15,0x00,0x85,0xb7,0x20,0x83,0x59};
    if (memcmp(s.direct,jp?jp_start:us_start,sizeof s.direct) ||
        s.helper[0]!=0xfau || s.helper[1]!=0x7au ||
        s.helper[31]!=0x6cu || s.helper[32]!=0x03u || s.helper[33]!=0x20u) return false;
    const uint8_t post[]={0xa9,1,0x20,jp?0x05:0x0b,0x45,0x20,0xdf,0xc1};
    const uint8_t post_map[]={0x08,0x48,0x18,0x65,0,0x53,0x40,0x68,0x28,0x60};
    if (!scene_media_copy_user(raw,n,md5,base+((jp?0x494bu:0x4951u)&8191u),
            s.post,sizeof s.post) ||
        !scene_media_copy_user(raw,n,md5,base+((jp?0x4505u:0x450bu)&8191u),
            s.post_mapper,sizeof s.post_mapper) ||
        memcmp(s.post,post,sizeof post) || memcmp(s.post_mapper,post_map,sizeof post_map))
        return false;
    *out=s; return true;
}
static uint16_t st(uint8_t sp,unsigned n)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+n)); }
static bool pair(const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned n,uint16_t v)
{ return b->peek(b->context,st(sp,n))==(uint8_t)v &&
         b->peek(b->context,st(sp,n+1u))==(uint8_t)(v>>8); }
static bool frame(const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned d,bool jp,bool child)
{
    uint16_t ret=jp?0x4621u:0x4627u;
    if (child) {
        if (!pair(b,sp,d+1u,ret) || b->peek(b->context,st(sp,d+3u))!=0x6bu ||
            !pair(b,sp,d+4u,jp?0x492bu:0x4931u)) return false;
        d+=5u;
    }
    return pair(b,sp,d+1u,ret) && b->peek(b->context,st(sp,d+3u))==0x6bu &&
        pair(b,sp,d+4u,jp?0xc7e9u:0xc7f7u) &&
        theron_v1_startup_selected_c7_frame(b,sp,d+5u,jp);
}
static void nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{ c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint8_t v)
{ b->write(b->context,st(c->core.sp,0),v); --c->core.sp; }
static uint8_t pop(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{ ++c->core.sp; return b->read(b->context,st(c->core.sp,0)); }
static void jsr(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint16_t target)
{
    uint16_t raw=(uint16_t)(c->core.pc+2u);
    push(c,b,(uint8_t)(raw>>8)); push(c,b,(uint8_t)raw); c->core.pc=target;
}
static bool matches(const TheronV1HostCpuIrqBus *b,uint16_t pc,const uint8_t *v,unsigned n)
{
    for (unsigned i=0;i<n;i++) if (b->peek(b->context,(uint16_t)(pc+i))!=v[i]) return false;
    return true;
}
TheronV1StartupC7PrefixResult theron_v1_startup_c7_prefix_step(
    const TheronV1StartupC7PrefixSource *s,const TheronV1HostCpuIrqBus *b,
    TheronV1SystemIrq1Cpu *c,uint8_t mpr[8],unsigned *cycles)
{
    /* The selected outline terminates at the caller's LDA. Its next
     * mapper changes MPR6 to $69 before the direct JSR $C1DF. */
    if (s && s->tag==TAG && b && b->peek && b->read && b->write &&
        c && mpr && cycles && !(c->core.p&0x28u) && mpr[2]==0x68u &&
        mpr[5]==0x70u) {
        uint16_t post=s->jp?0x494bu:0x4951u, map=s->jp?0x4505u:0x450bu;
        uint16_t pc=c->core.pc;
        if ((pc>=post && pc<post+sizeof s->post) ||
            (pc>=map && pc<map+sizeof s->post_mapper)) {
            bool in_mapper=pc>=map && pc<map+sizeof s->post_mapper;
            unsigned d=pc-(in_mapper?map:post), n=0;
            unsigned pushed=in_mapper ? (d==0 || d==9 ? 0u : d==1 || d==8 ? 1u : 2u) : 0u;
            uint8_t base=(uint8_t)(c->core.sp+pushed+(in_mapper?2u:0u));
            if (base!=0xe6u || !frame(b,base,0,s->jp,false) ||
                !matches(b,post,s->post,sizeof s->post) ||
                !matches(b,map,s->post_mapper,sizeof s->post_mapper) ||
                mpr[6]!=(in_mapper && d>=7u?0x69u:in_mapper?0x6bu:d==5u?0x69u:0x6bu) ||
                (in_mapper && !pair(b,c->core.sp,pushed+1u,(uint16_t)(post+4u))))
                return THERON_START_C7_INVALID;
            if (!in_mapper) {
                if (d==0) { c->a=1; nz(c,c->a); c->core.pc+=2; n=2; }
                else if (d==2) { jsr(c,b,map); n=7; }
                else if (d==5) {
                    jsr(c,b,0xc1dfu); *cycles=7; return THERON_START_C7_SPRITE;
                } else return THERON_START_C7_INVALID;
            } else switch (d) {
            case 0: push(c,b,(uint8_t)(c->core.p|0x10u)); ++c->core.pc; n=3; break;
            case 1: push(c,b,c->a); ++c->core.pc; n=3; break;
            case 2: c->core.p&=(uint8_t)~1u; ++c->core.pc; n=2; break;
            case 3: {
                uint8_t v=b->read(b->context,0x2000u),a=c->a;
                if (v!=0x68u) return THERON_START_C7_INVALID;
                unsigned sum=(unsigned)a+v+(c->core.p&1u); c->a=(uint8_t)sum;
                c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>255u?1u:0u)|
                    ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
                nz(c,c->a); c->core.pc+=2; n=4; break;
            }
            case 5:
                if (c->a!=0x69u) return THERON_START_C7_INVALID;
                mpr[6]=c->a; c->core.pc+=2; n=5; break;
            case 7: c->a=pop(c,b); nz(c,c->a); ++c->core.pc; n=4; break;
            case 8: c->core.p=(uint8_t)(pop(c,b)&~0x10u); ++c->core.pc; n=4; break;
            case 9: {
                uint16_t lo=pop(c,b),hi=pop(c,b);
                c->core.pc=(uint16_t)((lo|(hi<<8u))+1u); n=7; break;
            }
            default: return THERON_START_C7_INVALID;
            }
            *cycles=n; return THERON_START_C7_STEP;
        }
    }
    if (!s || s->tag!=TAG || !b || !b->peek || !b->read || !b->write ||
        !c || !mpr || !cycles || mpr[2]!=0x68u || mpr[6]!=0x6bu ||
        (c->core.p&0x28u)) return THERON_START_C7_INVALID;
    uint16_t pc=c->core.pc, caller=s->jp?0x492cu:0x4932u;
    uint16_t child=s->jp?0xc7f5u:0xc803u, map=s->jp?0x44fbu:0x4501u;
    unsigned n=0;
    bool in_map=pc>=map && pc<map+10u;
    unsigned off=0;
    uint16_t direct=s->jp?0xba4au:0xbacdu;
    if (pc>=direct && pc<=direct+9u) {
        unsigned d=pc-direct;
        if ((d!=0 && d!=7 && d!=9) || c->core.sp!=0xe4u || mpr[5]!=0x70u ||
            !pair(b,c->core.sp,1,(uint16_t)(caller+9u)) ||
            !frame(b,0xe6u,0,s->jp,false) || !matches(b,direct,s->direct,sizeof s->direct))
            return THERON_START_C7_INVALID;
        if (d==0) return THERON_START_C7_INVALID; /* timed transfer owner */
        if (d==7) {
            b->write(b->context,0x20b7,c->a); c->core.pc+=2; *cycles=4;
        } else {
            jsr(c,b,s->jp?0x5981u:0x5983u); *cycles=7;
            return THERON_START_C7_DIRECT;
        }
        return THERON_START_C7_STEP;
    }
    uint16_t helper=s->jp?0x5981u:0x5983u;
    if (pc>=helper && pc<helper+sizeof s->helper) {
        unsigned d=pc-helper;
        uint8_t sp=0;
        switch(d) {
        case 0: sp=0xe2; break;
        case 1: sp=0xe3; break;
        case 2: case 3: case 5: case 6: case 8: case 10: case 12: case 14: sp=0xe4; break;
        case 15: case 17: sp=0xe5; break;
        case 18: case 20: sp=0xe6; break;
        case 21: sp=0xe5; break;
        case 22: case 24: case 26: case 27: case 28: case 30: case 31: sp=0xe4; break;
        default: return THERON_START_C7_INVALID;
        }
        if (c->core.sp!=sp || mpr[5]!=0x70u || !frame(b,0xe6u,0,s->jp,false) ||
            !matches(b,helper,s->helper,sizeof s->helper) ||
            (d==0 && !pair(b,sp,1,(uint16_t)(direct+11u))) ||
            (d<=14 && !pair(b,0xe4u,1,(uint16_t)(caller+9u))) ||
            ((d==15 || d==17) && b->peek(b->context,0x21e6u)!=(uint8_t)((caller+9u)>>8)) ||
            (d==18 && b->peek(b->context,0x2001u)!=(uint8_t)(caller+9u)) ||
            (d>=20 && (b->peek(b->context,0x2001u)!=(uint8_t)(caller+9u) ||
                        b->peek(b->context,0x2002u)!=(uint8_t)((caller+9u)>>8))))
            return THERON_START_C7_INVALID;
        switch(d) {
        case 0: c->x=pop(c,b); nz(c,c->x); ++c->core.pc; n=4; break;
        case 1: c->y=pop(c,b); nz(c,c->y); ++c->core.pc; n=4; break;
        case 2: ++c->x; nz(c,c->x); ++c->core.pc; n=2; break;
        case 3: c->core.pc+=(c->core.p&2u)?2u:3u; n=(c->core.p&2u)?2u:4u; break;
        case 5: ++c->y; nz(c,c->y); ++c->core.pc; n=2; break;
        case 6: b->write(b->context,0x2003,c->x); c->core.pc+=2; n=4; break;
        case 8: b->write(b->context,0x2004,c->y); c->core.pc+=2; n=4; break;
        case 10: c->x=b->read(b->context,0x2001); nz(c,c->x); c->core.pc+=2; n=4; break;
        case 12: c->y=b->read(b->context,0x2002); nz(c,c->y); c->core.pc+=2; n=4; break;
        case 14: c->a=pop(c,b); nz(c,c->a); ++c->core.pc; n=4; break;
        case 15: b->write(b->context,0x2001,c->a); c->core.pc+=2; n=4; break;
        case 17: c->a=pop(c,b); nz(c,c->a); ++c->core.pc; n=4; break;
        case 18: b->write(b->context,0x2002,c->a); c->core.pc+=2; n=4; break;
        case 20: push(c,b,c->y); ++c->core.pc; n=3; break;
        case 21: push(c,b,c->x); ++c->core.pc; n=3; break;
        case 22: c->y=1; nz(c,c->y); c->core.pc+=2; n=2; break;
        case 24: case 28: {
            uint16_t a=(uint16_t)(b->read(b->context,0x2001)|((unsigned)b->read(b->context,0x2002)<<8));
            c->a=b->read(b->context,(uint16_t)(a+c->y)); nz(c,c->a); c->core.pc+=2; n=7; break;
        }
        case 26: c->x=c->a; nz(c,c->x); ++c->core.pc; n=2; break;
        case 27: ++c->y; nz(c,c->y); ++c->core.pc; n=2; break;
        case 30: c->y=c->a; nz(c,c->y); ++c->core.pc; n=2; break;
        case 31: {
            uint16_t lo=b->read(b->context,0x2003),hi=b->read(b->context,0x2004);
            uint16_t target=(uint16_t)(lo|(hi<<8u));
            if (target!=direct+12u) return THERON_START_C7_INVALID;
            c->core.pc=target; *cycles=7; return THERON_START_C7_INLINE;
        }
        default: return THERON_START_C7_INVALID;
        }
        *cycles=n; return THERON_START_C7_STEP;
    }
    if (in_map) {
        off=pc-map;
        unsigned pushed=off==0||off==9?0u:off==1||off==8?1u:2u;
        uint8_t base=(uint8_t)(c->core.sp+pushed+2u);
        bool ch=base==0xe1u;
        if ((!ch && base!=0xe6u) || !frame(b,base,0,s->jp,ch) ||
            !pair(b,c->core.sp,pushed+1u,ch?(s->jp?0xc7fdu:0xc80bu):(s->jp?0x4930u:0x4936u)) ||
            !matches(b,map,s->mapper,sizeof s->mapper)) return THERON_START_C7_INVALID;
    } else {
        bool ch=pc>=child && pc<=child+9u;
        if ((!ch && !(pc>=caller && pc<=caller+7u)) ||
            c->core.sp!=(ch?0xe1u:0xe6u) || !frame(b,c->core.sp,0,s->jp,ch) ||
            !matches(b,ch?child:caller,ch?s->child:s->caller,ch?sizeof s->child:sizeof s->caller))
            return THERON_START_C7_INVALID;
        off=pc-(ch?child:caller);
        if (ch) {
            switch(off) {
            case 0: c->y=8; nz(c,c->y); c->core.pc+=2; n=2; break;
            case 2: b->write(b->context,0x2007u,c->y); c->core.pc+=2; n=4; break;
            case 4: c->a=8; nz(c,c->a); c->core.pc+=2; n=2; break;
            case 6: jsr(c,b,map); n=7; break;
            case 9:
                jsr(c,b,s->jp?0xb920u:0xb9a3u); *cycles=7;
                return THERON_START_C7_BITMAP;
            default: return THERON_START_C7_INVALID;
            }
        } else {
            switch(off) {
            case 0: case 5: c->a=8; nz(c,c->a); c->core.pc+=2; n=2; break;
            case 2: jsr(c,b,map); n=7; break;
            case 7:
                if (mpr[5]!=0x70u || !matches(b,s->jp?0xba4au:0xbacdu,s->direct,sizeof s->direct))
                    return THERON_START_C7_INVALID;
                jsr(c,b,s->jp?0xba4au:0xbacdu); n=7; break;
            default: return THERON_START_C7_INVALID;
            }
        }
        *cycles=n; return THERON_START_C7_STEP;
    }
    switch(off) {
    case 0: push(c,b,(uint8_t)(c->core.p|0x10u)); ++c->core.pc; n=3; break;
    case 1: push(c,b,c->a); ++c->core.pc; n=3; break;
    case 2: c->core.p&=(uint8_t)~1u; ++c->core.pc; n=2; break;
    case 3: {
        uint8_t v=b->read(b->context,0x2000u),a=c->a;
        unsigned sum=(unsigned)a+v+(c->core.p&1u); c->a=(uint8_t)sum;
        c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>255u?1u:0u)|
            ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
        nz(c,c->a); c->core.pc+=2; n=4; break;
    }
    case 5: mpr[5]=c->a; c->core.pc+=2; n=5; break;
    case 7: c->a=pop(c,b); nz(c,c->a); ++c->core.pc; n=4; break;
    case 8: c->core.p=(uint8_t)(pop(c,b)&~0x10u); ++c->core.pc; n=4; break;
    case 9: {
        uint16_t lo=pop(c,b),hi=pop(c,b);
        c->core.pc=(uint16_t)((lo|(hi<<8u))+1u); n=7; break;
    }
    default: return THERON_START_C7_INVALID;
    }
    *cycles=n; return THERON_START_C7_STEP;
}


typedef struct { TheronV1SceneColdMappedBus *bus; bool failed; } C7Peek;
static uint8_t c7_peek(void *ctx,uint16_t address)
{
    C7Peek *p=ctx; uint8_t v=0;
    if (!theron_v1_scene_cold_bus_read(p->bus,address,&v)) p->failed=true;
    return v;
}
bool theron_v1_startup_c7_transfer_begin(TheronV1NativeLoadedTia *t,
    const TheronV1StartupC7PrefixSource *s,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,unsigned ratio)
{
    if (!t || t->active || !s || s->tag!=TAG || !b || !b->bound || !cpu ||
        (ratio!=3u && ratio!=12u) || (cpu->p&0x28u) || cpu->sp!=0xe4u ||
        b->mpr[0]!=0xffu || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[5]!=0x70u || b->mpr[6]!=0x6bu ||
        cpu->pc!=(s->jp?0xba4au:0xbacdu)) return false;
    C7Peek peek={.bus=b};
    TheronV1HostCpuIrqBus io={.context=&peek,.peek=c7_peek};
    if (!frame(&io,0xe6u,0,s->jp,false) ||
        !pair(&io,cpu->sp,1,s->jp?0x4935u:0x493bu) ||
        !matches(&io,cpu->pc,s->direct,sizeof s->direct) || peek.failed)
        return false;
    for (unsigned j=0;j<21;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x20a7u+j),&v))
            return false;
    }
    *t=(TheronV1NativeLoadedTia){.src=0x20a7u,.dst=s->jp?0x2f2cu:0x2f09u,
        .mode=3,.len=21,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}
