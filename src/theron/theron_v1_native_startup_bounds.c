#include "theron_v1_native_startup_bounds.h"
#include "theron_v1_scene_media_internal.h"

#define BOUNDS_TAG UINT32_C(0x424e4431)

bool theron_v1_native_startup_bounds_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1NativeStartupBoundsSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,size,md5))
        return false;
    bool jp=scene_media_jp(md5);
    if (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5))
        return false;
    size_t base=jp?0x81800u:0x82000u;
    unsigned entry=jp?0x4245u:0x4248u,caller=jp?0xcbf7u:0xcc0au;
    TheronV1NativeStartupBoundsSource s={.jp=jp,.tag=BOUNDS_TAG};
    if (!scene_media_copy_user(track,size,md5,base+(entry&8191u),s.code,sizeof s.code) ||
        !scene_media_copy_user(track,size,md5,base+2u*8192u+(caller&8191u),s.call,sizeof s.call) ||
        s.code[0]!=0xad || s.code[1]!=0x7c || s.code[2]!=0x26 ||
        s.code[0x0b]!=0x60 || s.code[sizeof s.code-1u]!=0x60 ||
        s.call[0]!=0x20 || s.call[1]!=(uint8_t)entry || s.call[2]!=(uint8_t)(entry>>8))
        return false;
    *out=s;
    return true;
}

static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void compare(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(a>=v)); nz(c,(uint8_t)(a-v));
}
static void add(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
static bool frame(TheronV1SceneColdMappedBus *b,bool jp)
{
    const uint8_t bytes[]={jp?0xf9:0x0c,jp?0xcb:0xcc,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    uint8_t v;
    for (unsigned i=0;i<sizeof bytes;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f5u+i),&v) || v!=bytes[i])
            return false;
    return true;
}
bool theron_v1_native_startup_bounds_step(const TheronV1NativeStartupBoundsSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=BOUNDS_TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || cpu->sp!=0xf4u || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6au || b->mpr[7]!=0 ||
        !frame(b,s->jp)) return false;
    uint16_t base=s->jp?0x4245u:0x4248u, caller=s->jp?0xcbf7u:0xcc0au;
    unsigned off=(uint16_t)(cpu->pc-base);
    /* Only instruction boundaries in the authenticated routine are owned. */
    static const uint8_t boundaries[]={
        0x00,0x03,0x05,0x07,0x09,0x0b,0x0c,0x0d,0x0e,0x11,0x14,0x17,
        0x1a,0x1d,0x20,0x21,0x22,0x24,0x25,0x26,0x27,0x29,0x2b,0x2c,
        0x2d,0x30,0x33,0x36,0x37,0x38,0x39,0x3a,0x3b,0x3d,0x3f,0x40,
        0x41,0x44,0x47,0x4a,0x4d,0x50,0x53,0x56,0x59,0x5c,0x5f,0x62,
        0x65,0x66,0x67,0x68,0x69,0x6a,0x6c,0x6e};
    bool boundary=false;
    for (unsigned i=0;i<sizeof boundaries;i++) if (off==boundaries[i]) boundary=true;
    if (!boundary || off>=sizeof s->code) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof s->call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=s->call[i])
            return false;
    uint8_t op=s->code[off];
    unsigned len=(op==0xad || op==0xbd || op==0x99)?3u:
        (op==0xf0 || op==0x29 || op==0xc9 || op==0x90 || op==0x69 || op==0xe0)?2u:1u;
    if (len>sizeof s->code-off) return false;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+i),&v) || v!=s->code[off+i])
            return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t a=len==3u?(uint16_t)(s->code[off+1u]|((uint16_t)s->code[off+2u]<<8)):0;
    uint8_t imm=len==2u?s->code[off+1u]:0;
    unsigned n;
    switch (op) {
    case 0xad: case 0xbd:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+(op==0xbd?c.x:0)),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x99:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(a+c.y),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xf0: case 0x90: {
        bool take=op==0xf0 ? (c.p&2u)!=0 : (c.p&1u)==0;
        c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)imm:0)); n=take?4:2; break;
    }
    case 0x29: c.a&=imm; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc9: compare(&c,c.a,imm); c.pc+=2; n=2; break;
    case 0xe0: compare(&c,c.x,imm); c.pc+=2; n=2; break;
    case 0x82: c.x=0; ++c.pc; n=2; break;
    case 0xc2: c.y=0; ++c.pc; n=2; break;
    case 0x98: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x69: add(&c,imm); c.pc+=2; n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x60:
        c.sp=(uint8_t)(c.sp+2u);
        c.pc=(uint16_t)((s->jp?0xcbf9u:0xcc0cu)+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n;
    return true;
}
