#include "theron_v1_native_scene_clip_entry.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x43454e31)
static const uint8_t descriptor[64]={0x64,0x27,0x86,0xa0,0x84,0xa1,0xa0,0x03,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0x85,0x98,0x10,0x11,0x29,0x01,0x9f,0x98,0x07,0xa5,0x28,0x8f,0x98,0x02,0x49,0x01,0x85,0x27,0x8a,0x80,0x1b,0xc5,0x28,0xd0,0x06,0xc8,0xc8,0xc8,0x8a,0x80,0x11,0xa9,0x01,0x85,0x27,0xc8,0xb1,0x01,0x85,0xa0,0xc8,0xb1,0x01,0x85,0xa1,0xc8,0xb1,0x01,0x85,0x9f};
bool theron_v1_native_scene_clip_entry_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneClipEntrySource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=(jp ? 0x81800u : 0x82000u)+8192u;
    static const uint8_t prefix[]={0xf3,0x1d,0x41,0x62,0x20,0x20,0x00,0x20,0x00,0xc2};
    uint8_t check[sizeof prefix];
    TheronV1NativeSceneClipEntrySource s={.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+0x39e,check,sizeof check) ||
        memcmp(check,prefix,sizeof check) ||
        !scene_media_copy_user(track,n,md5,base+0x200,s.code,sizeof s.code) ||
        memcmp(s.code,descriptor,sizeof descriptor)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool indexed(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
        rd(b,(uint16_t)(((uint16_t)hi<<8|lo)+y),v);
}
TheronV1NativeClipEntryResult theron_v1_native_scene_clip_entry_step(
    const TheronV1NativeSceneClipEntrySource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_CLIP_ENTRY_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_CLIP_ENTRY_INVALID; } while (0)
    /* Code is live. Only the TAI source operand may be self-modified. */
    static const uint8_t pre[]={0xf3,0x1d,0x41,0x62,0x20,0x20,0,0x20,0,0xc2};
    for (unsigned i=0;i<sizeof pre;++i) {
        uint8_t v; REQ(rd(b,(uint16_t)(0xc39eu+i),&v));
        if (i!=1 && i!=2) REQ(v==pre[i]);
    }
    for (unsigned i=0;i<sizeof s->code;++i) {
        uint8_t v; REQ(rd(b,(uint16_t)(0xc200u+i),&v)); REQ(v==s->code[i]);
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi; unsigned n=0;
#define ZR(z,d) do { REQ(rd(b,(uint16_t)(0x2000u+(z)),&(d))); } while (0)
#define ZW(z,d) REQ(wr(b,(uint16_t)(0x2000u+(z)),(d)))
    switch (c.pc) {
    case 0xc39e:
        REQ(rd(b,0xc39f,&lo) && rd(b,0xc3a0,&hi));
        REQ(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<32;++i) {
            REQ(rd(b,(uint16_t)(((uint16_t)hi<<8|lo)+(i&1u)),&v));
            REQ(wr(b,(uint16_t)(0x2062u+i),v));
        }
        REQ(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        c.pc=0xc3a5; n=17+6*32; break;
    case 0xc3a5:
        REQ(push(b,&c,0xc3) && push(b,&c,0xa7));
        c.pc=0xc200; n=7; break;
    case 0xc200: ZW(0x27,0); c.pc+=2; n=4; break;
    case 0xc202: ZW(0xa0,c.x); c.pc+=2; n=4; break;
    case 0xc204: ZW(0xa1,c.y); c.pc+=2; n=4; break;
    case 0xc206: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xc208: REQ(indexed(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc20a: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xc20b: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xc20c: REQ(indexed(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc20e: ZW(0x98,c.a); c.pc+=2; n=4; break;
    case 0xc210: c.pc=(c.p&0x80u) ? 0xc212 : 0xc223; n=(c.p&0x80u)?2:4; break;
    case 0xc212: c.a&=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc214: ZR(0x98,v); c.pc=(v&2u)?0xc21e:0xc217; n=(v&2u)?8:6; break;
    case 0xc217: ZR(0x28,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc219: ZR(0x98,v); c.pc=(v&1u)?0xc21e:0xc21c; n=(v&1u)?8:6; break;
    case 0xc21c: c.a^=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc21e: ZW(0x27,c.a); c.pc+=2; n=4; break;
    case 0xc220: case 0xc22a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc221: case 0xc22b: c.pc=0xc23e; n=4; break;
    case 0xc223:
        ZR(0x28,v); lo=(uint8_t)(c.a-v);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,lo); c.pc+=2; n=4; break;
    case 0xc225: c.pc=(c.p&2u)?0xc227:0xc22d; n=(c.p&2u)?2:4; break;
    case 0xc227: case 0xc228: case 0xc229: case 0xc231:
    case 0xc236: case 0xc23b: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xc22d: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc22f: ZW(0x27,c.a); c.pc+=2; n=4; break;
    case 0xc232: case 0xc237: case 0xc23c:
        REQ(indexed(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc234: ZW(0xa0,c.a); c.pc+=2; n=4; break;
    case 0xc239: ZW(0xa1,c.a); c.pc+=2; n=4; break;
    case 0xc23e: ZW(0x9f,c.a); c.pc+=2; n=4; break;
    default: return THERON_NATIVE_CLIP_ENTRY_INVALID;
    }
#undef ZR
#undef ZW
#undef REQ
    *cpu=c; *cycles=n;
    return c.pc==0xc240 ? THERON_NATIVE_CLIP_ENTRY_MAPPER : THERON_NATIVE_CLIP_ENTRY_STEP;
}
