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
        memcmp(s.caller,caller,sizeof caller) || memcmp(s.child,child,sizeof child) ||
        memcmp(s.mapper,map,sizeof map)) return false;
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
    if (!s || s->tag!=TAG || !b || !b->peek || !b->read || !b->write ||
        !c || !mpr || !cycles || mpr[2]!=0x68u || mpr[6]!=0x6bu ||
        (c->core.p&0x28u)) return THERON_START_C7_INVALID;
    uint16_t pc=c->core.pc, caller=s->jp?0x492cu:0x4932u;
    uint16_t child=s->jp?0xc7f5u:0xc803u, map=s->jp?0x44fbu:0x4501u;
    unsigned n=0;
    bool in_map=pc>=map && pc<map+10u;
    unsigned off=0;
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
            case 7: *cycles=0; return THERON_START_C7_FAR_BOUNDARY;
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
