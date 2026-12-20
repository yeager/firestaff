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
    const uint8_t post_sprite[]={0xa5,0xbb,0xc9,0xff,0xd0,0x17,0xa9,0xff,
        0x8d,jp?0x39:0x3a,0x2e,0xa0,8,0x84,7,0xa9,8,0x20,
        jp?0xfb:0x01,jp?0x44:0x45,0x20,jp?0x20:0xa3,0xb9,0,0,0,0x60,
        0x28,0x60,0xa6,0xbb,0x8e,jp?0x39:0x3a,0x2e,0xa6,0xbb,
        0x20,jp?0x10:0x1e,0xc7};
    if (!scene_media_copy_user(raw,n,md5,base+3u*8192u+
            ((jp?0xc7eau:0xc7f8u)&8191u),s.post_sprite,sizeof s.post_sprite) ||
        memcmp(s.post_sprite,post_sprite,sizeof post_sprite)) return false;
    const uint8_t ground[]={0x20,jp?0x3a:0x40,0x45,0x05,0x86,0xbb,
        0xee,0x25,0x29,0xee,0x23,0x29,0xa9,jp?0x57:0x65,0x85,0x8a,
        0xa9,0x78,0x85,0x8b,0xa2,0x06,0xa9,0x80,0x20,jp?0xd2:0xd8,0x46};
    if (!scene_media_copy_user(raw,n,md5,base+3u*8192u+
            ((jp?0xc710u:0xc71eu)&8191u),s.ground,sizeof s.ground) ||
        memcmp(s.ground,ground,sizeof ground)) return false;
    const uint8_t body[]={0x64,0x8d,0x85,0x8c,0xa9,0x03,0x20,jp?0xe7:0xed,0x44,
        0xc2,0xb1,0x8a,0xf0,0x18,0xc8,0xc8,0xc9,0xff,0xf0,0x0f,0xc6,0x8d,
        0x10,0x08,0xb1,0x8a,0x29,0x7f,0x05,0x8c,0x91,0x8a,0xca,0xf0,0x03,
        0xc8,0x80,0xe4,0x60};
    const uint8_t gm[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    if (!scene_media_copy_user(raw,n,md5,base+((jp?0x46d2u:0x46d8u)&8191u),
            s.ground_body,sizeof s.ground_body) ||
        !scene_media_copy_user(raw,n,md5,base+((jp?0x44e7u:0x44edu)&8191u),
            s.ground_map,sizeof s.ground_map) ||
        memcmp(s.ground_body,body,sizeof body) || memcmp(s.ground_map,gm,sizeof gm))
        return false;
    const uint8_t tail[]={0xa2,0x00,0x74,0xb7,0xe4,0xda,0xb0,0x0a,
        0xbd,jp?0x77:0x78,0x29,0x1d,jp?0x7b:0x7c,0x29,0xf0,0x02,
        0xf6,0xb7,0xe8,0xe0,0x04,0x90,0xeb,0x62,0x20,jp?0x58:0x5e,0x49};
    if (!scene_media_copy_user(raw,n,md5,base+3u*8192u+
            ((jp?0xc72bu:0xc739u)&8191u),s.ground_tail,sizeof s.ground_tail) ||
        memcmp(s.ground_tail,tail,sizeof tail)) return false;
    /* Instructions precede the writable inline rectangle descriptor. */
    static const uint8_t jp_band[]={0xaa,0xe0,0x05,0x90,0x13,0xda,0x38,0xe9,0x05,0xaa,0xa9,0x57,0x85,0x8a,0xa9,0x78,0x85,0x8b,0xa9,0x00,0x20,0xf9,0x46,0xfa,0xa9,0x00,0xe0,0x00,0xf0,0x02,0xa9,0x08,0x8d,0x98,0x49,0xa0,0x08,0xe0,0x05,0x90,0x01,0x88,0x8c,0x9c,0x49,0xbd,0x9e,0x49,0x8d,0x99,0x49,0xbd,0xa9,0x49,0x8d,0x9b,0x49,0xa0,0x08,0x84,0x07,0x20,0xa8,0x48};
    static const uint8_t us_band[]={0xaa,0xe0,0x05,0x90,0x13,0xda,0x38,0xe9,0x05,0xaa,0xa9,0x65,0x85,0x8a,0xa9,0x78,0x85,0x8b,0xa9,0x00,0x20,0xff,0x46,0xfa,0xa9,0x00,0xe0,0x00,0xf0,0x02,0xa9,0x08,0x8d,0x9e,0x49,0xa0,0x08,0xe0,0x05,0x90,0x01,0x88,0x8c,0xa2,0x49,0xbd,0xa4,0x49,0x8d,0x9f,0x49,0xbd,0xaf,0x49,0x8d,0xa1,0x49,0xa0,0x08,0x84,0x07,0x20,0xae,0x48};
    if (!scene_media_copy_user(raw,n,md5,base+((jp?0x4958u:0x495eu)&8191u),
            s.ground_band,sizeof s.ground_band) ||
        memcmp(s.ground_band,jp?jp_band:us_band,sizeof s.ground_band))
        return false;
    const uint8_t rect[]={0xa9,8,0x20,jp?0xfb:0x01,jp?0x44:0x45,
        0x4c,jp?0x20:0xa3,0xb9};
    const uint8_t rect_map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
    if (!scene_media_copy_user(raw,n,md5,base+((jp?0x48a8u:0x48aeu)&8191u),
            s.ground_rect,sizeof s.ground_rect) ||
        !scene_media_copy_user(raw,n,md5,base+((jp?0x44fbu:0x4501u)&8191u),
            s.ground_rect_map,sizeof s.ground_rect_map) ||
        memcmp(s.ground_rect,rect,sizeof rect) ||
        memcmp(s.ground_rect_map,rect_map,sizeof rect_map)) return false;
    const uint8_t after_band[]={0xa5,0xbb,0xc9,0x04,0xb0,0x62,0x1a,
        0x20,jp?0x58:0x5e,0x49,0xa6,0xbb,0xbd,jp?0xc2:0xd0,0xc7,
        0x8d,jp?0x6e:0x7c,0xc7,0xa9,0x08,0xa2,0x08,
        0x20,jp?0xe1:0xe3,0x5d,0xa5,0xbb,0x20,jp?0x97:0x99,0x5d};
    if (!scene_media_copy_user(raw,n,md5,base+3u*8192u+
            ((jp?0xc746u:0xc754u)&8191u),s.ground_after_band,sizeof s.ground_after_band) ||
        memcmp(s.ground_after_band,after_band,sizeof after_band)) return false;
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
    /* The selected sprite returns to $C7EA/$C7F8 with the selected
     * gateway frame still live. The $BB branch chooses the next JSR. */
    if (s && s->tag==TAG && b && b->peek && b->read && b->write && c &&
        mpr && cycles && !(c->core.p&0x28u) && mpr[2]==0x68u &&
        mpr[6]==0x6bu) {
        uint16_t base=s->jp?0xc7eau:0xc7f8u, map=s->jp?0x44fbu:0x4501u;
        uint16_t pc=c->core.pc;
        bool in_map=pc>=map && pc<map+10u;
        unsigned off=(uint16_t)(pc-(in_map?map:base));
        unsigned pushed=in_map ? (off==0||off==9?0u:off==1||off==8?1u:2u) : 0u;
        uint8_t anchor=(uint8_t)(c->core.sp+pushed+(in_map?2u:0u));
        if (((pc>=base && pc<base+sizeof s->post_sprite) || in_map) && anchor==0xebu) {
            unsigned n=0;
            if (anchor!=0xebu || !theron_v1_startup_selected_c7_frame(b,anchor,0,s->jp) ||
                (in_map && (!pair(b,c->core.sp,pushed+1u,(uint16_t)(base+19u)) ||
                    !matches(b,map,s->mapper,sizeof s->mapper) ||
                    (off>=7u && mpr[5]!=0x70u))) ||
                (!in_map && !matches(b,base,s->post_sprite,sizeof s->post_sprite)))
                return THERON_START_C7_INVALID;
            if (in_map) {
                switch(off) {
                case 0: push(c,b,(uint8_t)(c->core.p|0x10u)); ++c->core.pc; n=3; break;
                case 1: push(c,b,c->a); ++c->core.pc; n=3; break;
                case 2: c->core.p&=(uint8_t)~1u; ++c->core.pc; n=2; break;
                case 3: {
                    uint8_t v=b->read(b->context,0x2000u),a=c->a;
                    if(v!=0x68u) return THERON_START_C7_INVALID;
                    unsigned sum=(unsigned)a+v+(c->core.p&1u); c->a=(uint8_t)sum;
                    c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>255u?1u:0u)|
                        ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
                    nz(c,c->a); c->core.pc+=2; n=4; break;
                }
                case 5:
                    if(c->a!=0x70u) return THERON_START_C7_INVALID;
                    mpr[5]=c->a; c->core.pc+=2; n=5; break;
                case 7: c->a=pop(c,b); nz(c,c->a); ++c->core.pc; n=4; break;
                case 8: c->core.p=(uint8_t)(pop(c,b)&~0x10u); ++c->core.pc; n=4; break;
                case 9: {
                    uint16_t lo=pop(c,b),hi=pop(c,b);
                    c->core.pc=(uint16_t)((lo|(hi<<8u))+1u); n=7; break;
                }
                default: return THERON_START_C7_INVALID;
                }
            } else {
                switch(off) {
                case 0: c->a=b->read(b->context,0x20bb); nz(c,c->a); c->core.pc+=2; n=4; break;
                case 2: {
                    uint8_t v=(uint8_t)(c->a-0xffu);
                    c->core.p=(uint8_t)((c->core.p&~1u)|(c->a==0xffu?1u:0u));
                    nz(c,v); c->core.pc+=2; n=2; break;
                }
                case 4: c->core.pc+=(c->core.p&2u)?2u:0x19u; n=(c->core.p&2u)?2u:4u; break;
                case 6: c->a=0xff; nz(c,c->a); c->core.pc+=2; n=2; break;
                case 8: b->write(b->context,s->jp?0x2e39:0x2e3a,c->a); c->core.pc+=3; n=5; break;
                case 11: c->y=8; nz(c,c->y); c->core.pc+=2; n=2; break;
                case 13: b->write(b->context,0x2007,c->y); c->core.pc+=2; n=4; break;
                case 15: c->a=8; nz(c,c->a); c->core.pc+=2; n=2; break;
                case 17: jsr(c,b,map); n=7; break;
                case 20:
                    if(mpr[5]!=0x70u) return THERON_START_C7_INVALID;
                    jsr(c,b,s->jp?0xb920u:0xb9a3u); *cycles=7;
                    return THERON_START_C7_POST_BITMAP;
                case 29: c->x=b->read(b->context,0x20bb); nz(c,c->x); c->core.pc+=2; n=4; break;
                case 31: b->write(b->context,s->jp?0x2e39:0x2e3a,c->x); c->core.pc+=3; n=5; break;
                case 34: c->x=b->read(b->context,0x20bb); nz(c,c->x); c->core.pc+=2; n=4; break;
                case 36:
                    jsr(c,b,s->jp?0xc710u:0xc71eu); *cycles=7;
                    return THERON_START_C7_POST_GROUND;
                default: return THERON_START_C7_INVALID;
                }
            }
            *cycles=n; return THERON_START_C7_STEP;
        }
    }
    /* $46D2/$46D8 transforms the selected map bytes. The mapper changes
     * MPR3 inside the JSR, so it remains an instruction-clocked subroutine. */
    if (s && s->tag==TAG && b && b->peek && b->read && b->write &&
        c && mpr && cycles && !(c->core.p&0x28u) &&
        mpr[1]==0xf8u && mpr[2]==0x68u && mpr[6]==0x6bu &&
        mpr[3]>=0x68u && mpr[3]<=0x87u) {
        uint16_t body=s->jp?0x46d2u:0x46d8u, map=s->jp?0x44e7u:0x44edu;
        uint16_t ground=s->jp?0xc710u:0xc71eu, caller=s->jp?0xc80eu:0xc81cu;
        uint16_t pc=c->core.pc;
        bool in_map=pc>=map && pc<map+10u;
        if ((pc>=body && pc<body+sizeof s->ground_body) || in_map) {
            unsigned off=pc-(in_map?map:body), n=0;
            unsigned extra=in_map ? (off==0||off==9?0u:off==1||off==8?1u:2u) : 0u;
            uint8_t anchor=(uint8_t)(c->core.sp+extra+(in_map?2u:0u));
            if (anchor!=0xe5u || !pair(b,anchor,1u,(uint16_t)(ground+26u)) ||
                !pair(b,anchor,3u,s->jp?0x4577u:0x457du) ||
                !pair(b,anchor,5u,(uint16_t)(caller+2u)) ||
                !theron_v1_startup_selected_c7_frame(b,anchor,6u,s->jp) ||
                !matches(b,body,s->ground_body,sizeof s->ground_body) ||
                !matches(b,map,s->ground_map,sizeof s->ground_map) ||
                !matches(b,ground,s->ground,sizeof s->ground) ||
                b->peek(b->context,0x208au)!=(s->jp?0x57u:0x65u) ||
                b->peek(b->context,0x208bu)!=0x78u ||
                (in_map && (!pair(b,c->core.sp,extra+1u,(uint16_t)(body+8u)) ||
                    (off>=7u && mpr[3]!=0x6bu))) ||
                (!in_map && off>=9u && mpr[3]!=0x6bu))
                return THERON_START_C7_INVALID;
            if (in_map) {
                switch(off) {
                case 0: push(c,b,(uint8_t)(c->core.p|0x10u)); ++c->core.pc; n=3; break;
                case 1: push(c,b,c->a); ++c->core.pc; n=3; break;
                case 2: c->core.p&=(uint8_t)~1u; ++c->core.pc; n=2; break;
                case 3: {
                    uint8_t v=b->read(b->context,0x2000u),a=c->a;
                    if(v!=0x68u) return THERON_START_C7_INVALID;
                    unsigned sum=(unsigned)a+v+(c->core.p&1u); c->a=(uint8_t)sum;
                    c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>255u?1u:0u)|
                        ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
                    nz(c,c->a); c->core.pc+=2; n=4; break;
                }
                case 5: if(c->a!=0x6bu) return THERON_START_C7_INVALID;
                    mpr[3]=c->a; c->core.pc+=2; n=5; break;
                case 7: c->a=pop(c,b); nz(c,c->a); ++c->core.pc; n=4; break;
                case 8: c->core.p=pop(c,b); ++c->core.pc; n=4; break;
                case 9: {
                    uint16_t lo=pop(c,b),hi=pop(c,b);
                    c->core.pc=(uint16_t)((lo|(hi<<8u))+1u); n=7; break;
                }
                default: return THERON_START_C7_INVALID;
                }
            } else {
                uint16_t ptr=(uint16_t)(s->jp?0x7857u:0x7865u);
                switch(off) {
                case 0: b->write(b->context,0x208du,0); c->core.pc+=2; n=4; break;
                case 2: b->write(b->context,0x208cu,c->a); c->core.pc+=2; n=4; break;
                case 4: c->a=3; nz(c,c->a); c->core.pc+=2; n=2; break;
                case 6: jsr(c,b,map); n=7; break;
                case 9: c->y=0; ++c->core.pc; n=2; break; /* CLY */
                case 10: case 24:
                    c->a=b->read(b->context,(uint16_t)(ptr+c->y));
                    nz(c,c->a); c->core.pc+=2; n=7; break;
                case 12: case 18: case 33: {
                    bool take=(c->core.p&2u)!=0;
                    unsigned target=off==12?38u:off==18?35u:38u;
                    c->core.pc=take?(uint16_t)(body+target):(uint16_t)(pc+2u);
                    n=take?4:2; break;
                }
                case 14: case 15: case 35: ++c->y; nz(c,c->y); ++c->core.pc; n=2; break;
                case 16: c->core.p=(uint8_t)((c->core.p&~1u)|(c->a==0xffu?1u:0u));
                    nz(c,(uint8_t)(c->a-0xffu)); c->core.pc+=2; n=2; break;
                case 20: {
                    uint8_t v=(uint8_t)(b->read(b->context,0x208du)-1u);
                    b->write(b->context,0x208du,v); nz(c,v); c->core.pc+=2; n=6; break;
                }
                case 22: {
                    bool take=!(c->core.p&0x80u);
                    c->core.pc=take?(uint16_t)(body+32u):(uint16_t)(pc+2u);
                    n=take?4:2; break;
                }
                case 26: c->a&=0x7fu; nz(c,c->a); c->core.pc+=2; n=2; break;
                case 28: c->a|=b->read(b->context,0x208cu); nz(c,c->a); c->core.pc+=2; n=4; break;
                case 30: b->write(b->context,(uint16_t)(ptr+c->y),c->a); c->core.pc+=2; n=7; break;
                case 32: --c->x; nz(c,c->x); ++c->core.pc; n=2; break;
                case 36: c->core.pc=(uint16_t)(body+10u); n=4; break;
                case 38: {
                    uint16_t lo=pop(c,b),hi=pop(c,b);
                    if ((lo|(hi<<8u))!=(uint16_t)(ground+26u))
                        return THERON_START_C7_INVALID;
                    c->core.pc=(uint16_t)((lo|(hi<<8u))+1u); n=7; break;
                }
                default: return THERON_START_C7_INVALID;
                }
            }
            *cycles=n; return THERON_START_C7_STEP;
        }
    }
    /* $C710/$C71E retains the selected gateway and the caller's
     * return below the inline helper. Each instruction is separately clocked. */
    if (s && s->tag==TAG && b && b->peek && b->read && b->write &&
        c && mpr && cycles && !(c->core.p&0x28u) &&
        mpr[1]==0xf8u && mpr[2]==0x68u && mpr[6]==0x6bu) {
        uint16_t ground=s->jp?0xc710u:0xc71eu;
        unsigned d=(uint16_t)(c->core.pc-ground), n=0;
        uint16_t caller=s->jp?0xc80eu:0xc81cu;
        if (d<sizeof s->ground) {
            if (c->core.sp!=(d==0?0xe9u:0xe7u) ||
                (d!=0 && !pair(b,c->core.sp,1u,s->jp?0x4577u:0x457du)) ||
                b->peek(b->context,0x21eau)!=(uint8_t)(caller+2u) ||
                b->peek(b->context,0x21ebu)!=(uint8_t)((caller+2u)>>8u) ||
                !theron_v1_startup_selected_c7_frame(b,0xe9u,2u,s->jp) ||
                !matches(b,ground,s->ground,sizeof s->ground))
                return THERON_START_C7_INVALID;
            uint8_t v;
            switch(d) {
            case 0: jsr(c,b,s->jp?0x453au:0x4540u); n=7; break;
            case 4: b->write(b->context,0x20bbu,c->x); c->core.pc+=2; n=4; break;
            case 6: case 9:
                v=(uint8_t)(b->read(b->context,d==6?0x2925u:0x2923u)+1u);
                b->write(b->context,d==6?0x2925u:0x2923u,v);
                nz(c,v); c->core.pc+=3; n=7; break;
            case 12: case 16: case 22:
                c->a=s->ground[d+1u]; nz(c,c->a); c->core.pc+=2; n=2; break;
            case 14: case 18:
                b->write(b->context,d==14?0x208au:0x208bu,c->a);
                c->core.pc+=2; n=4; break;
            case 20: c->x=6; nz(c,c->x); c->core.pc+=2; n=2; break;
            case 24:
                jsr(c,b,s->jp?0x46d2u:0x46d8u); *cycles=7;
                return THERON_START_C7_GROUND_CALL;
            default: return THERON_START_C7_INVALID;
            }
            *cycles=n; return THERON_START_C7_STEP;
        }
    }
    /* $C72B/$C739 builds the four live stage flags before the first
     * surface-band call. The inline helper's synthetic $4577/$457D
     * remains stacked until the ground routine itself returns. */
    if (s && s->tag==TAG && b && b->peek && b->read && b->write &&
        c && mpr && cycles && !(c->core.p&0x28u) &&
        mpr[1]==0xf8u && mpr[2]==0x68u && mpr[3]==0x6bu && mpr[6]==0x6bu) {
        uint16_t tail=s->jp?0xc72bu:0xc739u, ground=s->jp?0xc710u:0xc71eu;
        unsigned d=(uint16_t)(c->core.pc-tail), n=0;
        if (d<sizeof s->ground_tail) {
            if (c->core.sp!=0xe7u || !pair(b,c->core.sp,1u,s->jp?0x4577u:0x457du) ||
                !pair(b,c->core.sp,3u,s->jp?0xc810u:0xc81eu) ||
                !theron_v1_startup_selected_c7_frame(b,c->core.sp,4u,s->jp) ||
                !matches(b,tail,s->ground_tail,sizeof s->ground_tail) ||
                !matches(b,ground,s->ground,sizeof s->ground))
                return THERON_START_C7_INVALID;
            uint8_t v;
            switch(d) {
            case 0: c->x=0; nz(c,c->x); c->core.pc+=2; n=2; break;
            case 2:
                if(c->x>=4u) return THERON_START_C7_INVALID;
                b->write(b->context,(uint16_t)(0x20b7u+c->x),0);
                c->core.pc+=2; n=4; break;
            case 4:
                if(c->x>=4u) return THERON_START_C7_INVALID;
                v=b->read(b->context,0x20dau);
                c->core.p=(uint8_t)((c->core.p&~1u)|(c->x>=v?1u:0u));
                nz(c,(uint8_t)(c->x-v)); c->core.pc+=2; n=4; break;
            case 6: case 14: case 21: {
                bool take=d==6?(c->core.p&1u)!=0:d==14?(c->core.p&2u)!=0:
                    (c->core.p&1u)==0;
                unsigned dest=d==21?2u:18u;
                c->core.pc=take?(uint16_t)(tail+dest):(uint16_t)(c->core.pc+2u);
                n=take?4:2; break;
            }
            case 8: case 11:
                if(c->x>=4u) return THERON_START_C7_INVALID;
                v=b->read(b->context,(uint16_t)((s->jp?0x2977u:0x2978u)+c->x+(d==11?4u:0u)));
                c->a=d==8?v:(uint8_t)(c->a|v); nz(c,c->a); c->core.pc+=3; n=5; break;
            case 16:
                if(c->x>=4u) return THERON_START_C7_INVALID;
                v=(uint8_t)(b->read(b->context,(uint16_t)(0x20b7u+c->x))+1u);
                b->write(b->context,(uint16_t)(0x20b7u+c->x),v);
                nz(c,v); c->core.pc+=2; n=6; break;
            case 18: ++c->x; nz(c,c->x); ++c->core.pc; n=2; break;
            case 19:
                c->core.p=(uint8_t)((c->core.p&~1u)|(c->x>=4u?1u:0u));
                nz(c,(uint8_t)(c->x-4u)); c->core.pc+=2; n=2; break;
            case 23: c->a=0; ++c->core.pc; n=2; break; /* CLA preserves flags. */
            case 24:
                jsr(c,b,s->jp?0x4958u:0x495eu); *cycles=7;
                return THERON_START_C7_GROUND_BAND_CALL;
            default: return THERON_START_C7_INVALID;
            }
            *cycles=n; return THERON_START_C7_STEP;
        }
    }
    /* The ground bitmap returns through the synthetic trampoline to the
     * first band caller. The second band has the same selected outer frame. */
    if (s && s->tag==TAG && b && b->peek && b->read && b->write && c && mpr &&
        cycles && !(c->core.p&0x28u) && mpr[1]==0xf8u && mpr[2]==0x68u &&
        mpr[3]==0x6bu && mpr[6]==0x6bu) {
        uint16_t start=s->jp?0xc746u:0xc754u, setup=s->jp?0x5de1u:0x5de3u;
        uint16_t pc=c->core.pc;
        bool in_setup=pc>=setup && pc<=setup+4u;
        if (pc==(uint16_t)(start+0x68u)) {
            uint8_t sp=c->core.sp;
            if (sp!=0xe7u || !pair(b,sp,1u,s->jp?0x4577u:0x457du) ||
                !pair(b,sp,3u,s->jp?0xc810u:0xc81eu) ||
                !theron_v1_startup_selected_c7_frame(b,sp,4u,s->jp) ||
                b->peek(b->context,pc)!=0x60u) return THERON_START_C7_INVALID;
            uint16_t lo=pop(c,b),hi=pop(c,b);
            c->core.pc=(uint16_t)((lo|(hi<<8u))+1u); *cycles=7;
            return THERON_START_C7_GROUND_RETURN;
        }
        if ((pc>=start && pc<start+sizeof s->ground_after_band) || in_setup) {
            uint8_t anchor=(uint8_t)(c->core.sp+(in_setup?2u:0u));
            if (anchor!=0xe7u || !pair(b,anchor,1u,s->jp?0x4577u:0x457du) ||
                !pair(b,anchor,3u,s->jp?0xc810u:0xc81eu) ||
                !theron_v1_startup_selected_c7_frame(b,anchor,4u,s->jp) ||
                !matches(b,start,s->ground_after_band,sizeof s->ground_after_band) ||
                (in_setup && (!pair(b,c->core.sp,1u,(uint16_t)(start+24u)) ||
                    !matches(b,setup,(const uint8_t[]){0x85,0x07,0x86,0x09,0x60},5u))))
                return THERON_START_C7_INVALID;
            unsigned d=pc-start, n=0;
            if (in_setup) {
                switch (pc-setup) {
                case 0: b->write(b->context,0x2007u,c->a); c->core.pc+=2; n=4; break;
                case 2: b->write(b->context,0x2009u,c->x); c->core.pc+=2; n=4; break;
                case 4: {
                    uint16_t lo=pop(c,b),hi=pop(c,b);
                    c->core.pc=(uint16_t)((lo|(hi<<8u))+1u); n=7; break;
                }
                default: return THERON_START_C7_INVALID;
                }
            } else {
                switch (d) {
                case 0: case 25:
                    c->a=b->read(b->context,0x20bbu); nz(c,c->a);
                    c->core.pc+=2; n=4; break;
                case 2:
                    c->core.p=(uint8_t)((c->core.p&~1u)|(c->a>=4u?1u:0u));
                    nz(c,(uint8_t)(c->a-4u)); c->core.pc+=2; n=2; break;
                case 4: {
                    bool take=(c->core.p&1u)!=0;
                    c->core.pc=take?(uint16_t)(start+0x68u):(uint16_t)(pc+2u);
                    n=take?4:2; break;
                }
                case 6: ++c->a; nz(c,c->a); ++c->core.pc; n=2; break;
                case 7: jsr(c,b,s->jp?0x4958u:0x495eu); n=7; break;
                case 10:
                    c->x=b->read(b->context,0x20bbu); nz(c,c->x);
                    c->core.pc+=2; n=4; break;
                case 12:
                    c->a=b->read(b->context,(uint16_t)((s->jp?0xc7c2u:0xc7d0u)+c->x));
                    nz(c,c->a); c->core.pc+=3; n=5; break;
                case 15:
                    b->write(b->context,s->jp?0xc76eu:0xc77cu,c->a);
                    c->core.pc+=3; n=5; break;
                case 18: c->a=8; nz(c,c->a); c->core.pc+=2; n=2; break;
                case 20: c->x=8; nz(c,c->x); c->core.pc+=2; n=2; break;
                case 22: jsr(c,b,setup); n=7; break;
                case 27:
                    jsr(c,b,s->jp?0x5d97u:0x5d99u); *cycles=7;
                    return THERON_START_C7_GROUND_5D97_CALL;
                default: return THERON_START_C7_INVALID;
                }
            }
            *cycles=n; return THERON_START_C7_STEP;
        }
    }
    /* $4958/$495E prepares the first stage rectangle. Only the
     * selected ground caller's indices 0..4 are admitted here. The
     * $46F9 neighbor-mask branch has a separate caller and frame. */
    if (s && s->tag==TAG && b && b->peek && b->read && b->write &&
        c && mpr && cycles && !(c->core.p&0x28u) &&
        mpr[1]==0xf8u && mpr[2]==0x68u && mpr[3]==0x6bu && mpr[6]==0x6bu) {
        uint16_t band=s->jp?0x4958u:0x495eu, tail=s->jp?0xc72bu:0xc739u;
        uint16_t ground=s->jp?0xc710u:0xc71eu;
        unsigned d=(uint16_t)(c->core.pc-band), n=0;
        if (d<sizeof s->ground_band) {
            if (c->core.sp!=0xe5u || (d==0?c->a>=5u:c->x>=5u) ||
                (!pair(b,c->core.sp,1u,(uint16_t)(tail+26u)) &&
                 !pair(b,c->core.sp,1u,s->jp?0xc74fu:0xc75du)) ||
                !pair(b,c->core.sp,3u,s->jp?0x4577u:0x457du) ||
                !pair(b,c->core.sp,5u,s->jp?0xc810u:0xc81eu) ||
                !theron_v1_startup_selected_c7_frame(b,c->core.sp,6u,s->jp) ||
                !matches(b,band,s->ground_band,sizeof s->ground_band) ||
                !matches(b,tail,s->ground_tail,sizeof s->ground_tail) ||
                !matches(b,ground,s->ground,sizeof s->ground))
                return THERON_START_C7_INVALID;
            uint8_t v;
            switch(d) {
            case 0:
                if(c->a>=5u) return THERON_START_C7_INVALID;
                c->x=c->a; nz(c,c->x); ++c->core.pc; n=2; break;
            case 1:
                c->core.p=(uint8_t)((c->core.p&~1u)|(c->x>=5u?1u:0u));
                nz(c,(uint8_t)(c->x-5u)); c->core.pc+=2; n=2; break;
            case 3: {
                bool take=!(c->core.p&1u);
                c->core.pc=take?(uint16_t)(band+24u):(uint16_t)(c->core.pc+2u);
                n=take?4:2; break;
            }
            case 24: c->a=0; nz(c,c->a); c->core.pc+=2; n=2; break;
            case 26:
                c->core.p=(uint8_t)((c->core.p&~1u)|(c->x?1u:0u));
                nz(c,c->x); c->core.pc+=2; n=2; break;
            case 28: case 39: {
                bool take=d==28?(c->core.p&2u)!=0:(c->core.p&1u)==0;
                c->core.pc=take?(uint16_t)(band+(d==28?32u:42u)):
                    (uint16_t)(c->core.pc+2u);
                n=take?4:2; break;
            }
            case 30: c->a=8; nz(c,c->a); c->core.pc+=2; n=2; break;
            case 32: case 48: case 54: {
                uint8_t lo=s->ground_band[d+1u],hi=s->ground_band[d+2u];
                b->write(b->context,(uint16_t)(lo|((unsigned)hi<<8u)),c->a);
                c->core.pc+=3; n=5; break;
            }
            case 35: case 57: c->y=8; nz(c,c->y); c->core.pc+=2; n=2; break;
            case 37:
                c->core.p=(uint8_t)((c->core.p&~1u)|(c->x>=5u?1u:0u));
                nz(c,(uint8_t)(c->x-5u)); c->core.pc+=2; n=2; break;
            case 41: --c->y; nz(c,c->y); ++c->core.pc; n=2; break;
            case 42:
                b->write(b->context,(uint16_t)(s->ground_band[d+1u]|
                    ((unsigned)s->ground_band[d+2u]<<8u)),c->y);
                c->core.pc+=3; n=5; break;
            case 45: case 51:
                v=b->read(b->context,(uint16_t)((d==45?(s->jp?0x499eu:0x49a4u):
                    (s->jp?0x49a9u:0x49afu))+c->x));
                c->a=v; nz(c,c->a); c->core.pc+=3; n=5; break;
            case 59: b->write(b->context,0x2007u,c->y); c->core.pc+=2; n=4; break;
            case 61:
                jsr(c,b,s->jp?0x48a8u:0x48aeu); *cycles=7;
                return THERON_START_C7_STEP;
            default: return THERON_START_C7_INVALID;
            }
            *cycles=n; return THERON_START_C7_STEP;
        }
    }
    /* The rectangle maps the bitmap source into MPR5, preserving A/P
     * across the mapper. The JSR frame belongs to the selected ground
     * band; it is distinct from the direct sprite bitmap caller. */
    if (s && s->tag==TAG && b && b->peek && b->read && b->write &&
        c && mpr && cycles && !(c->core.p&0x28u) &&
        mpr[1]==0xf8u && mpr[2]==0x68u && mpr[3]==0x6bu && mpr[6]==0x6bu) {
        uint16_t rect=s->jp?0x48a8u:0x48aeu, map=s->jp?0x44fbu:0x4501u;
        uint16_t pc=c->core.pc;
        bool in_map=pc>=map && pc<map+sizeof s->ground_rect_map;
        if (in_map || (pc>=rect && pc<rect+sizeof s->ground_rect)) {
            unsigned d=pc-(in_map?map:rect), n=0;
            unsigned extra=in_map?(d==0 || d==9?0u:d==1 || d==8?1u:2u):0u;
            uint8_t anchor=(uint8_t)(c->core.sp+extra+(in_map?2u:0u));
            uint16_t tail=s->jp?0xc72bu:0xc739u;
            if (anchor!=0xe3u ||
                !pair(b,anchor,1u,s->jp?0x4997u:0x499du) ||
                (!pair(b,anchor,3u,(uint16_t)(tail+26u)) &&
                 !pair(b,anchor,3u,s->jp?0xc74fu:0xc75du)) ||
                !pair(b,anchor,5u,s->jp?0x4577u:0x457du) ||
                !pair(b,anchor,7u,s->jp?0xc810u:0xc81eu) ||
                !theron_v1_startup_selected_c7_frame(b,anchor,8u,s->jp) ||
                !matches(b,rect,s->ground_rect,sizeof s->ground_rect) ||
                !matches(b,map,s->ground_rect_map,sizeof s->ground_rect_map) ||
                (in_map && !pair(b,c->core.sp,extra+1u,(uint16_t)(rect+4u))) ||
                (in_map && d>=7u && mpr[5]!=0x70u))
                return THERON_START_C7_INVALID;
            if (!in_map) {
                switch(d) {
                case 0: c->a=8; nz(c,c->a); c->core.pc+=2; n=2; break;
                case 2: jsr(c,b,map); n=7; break;
                case 5:
                    if (mpr[5]!=0x70u) return THERON_START_C7_INVALID;
                    c->core.pc=s->jp?0xb920u:0xb9a3u; *cycles=4;
                    return THERON_START_C7_GROUND_BITMAP_CALL;
                default: return THERON_START_C7_INVALID;
                }
            } else {
                switch(d) {
                case 0: push(c,b,(uint8_t)(c->core.p|0x10u)); ++c->core.pc; n=3; break;
                case 1: push(c,b,c->a); ++c->core.pc; n=3; break;
                case 2: c->core.p&=(uint8_t)~1u; ++c->core.pc; n=2; break;
                case 3: {
                    uint8_t v=b->read(b->context,0x2000u), a=c->a;
                    unsigned sum=(unsigned)a+v+(c->core.p&1u);
                    c->a=(uint8_t)sum;
                    c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>255u?1u:0u)|
                        ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
                    nz(c,c->a); c->core.pc+=2; n=4; break;
                }
                case 5:
                    if (c->a!=0x70u) return THERON_START_C7_INVALID;
                    mpr[5]=c->a; c->core.pc+=2; n=5; break;
                case 7: c->a=pop(c,b); nz(c,c->a); ++c->core.pc; n=4; break;
                case 8: c->core.p=pop(c,b); ++c->core.pc; n=4; break;
                case 9: {
                    uint8_t lo=pop(c,b), hi=pop(c,b);
                    c->core.pc=(uint16_t)((lo|((unsigned)hi<<8u))+1u); n=7; break;
                }
                default: return THERON_START_C7_INVALID;
                }
            }
            *cycles=n; return THERON_START_C7_STEP;
        }
    }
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
