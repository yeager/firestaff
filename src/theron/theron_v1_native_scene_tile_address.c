#include "theron_v1_native_scene_tile_address.h"
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x54414431)
bool theron_v1_native_scene_tile_address_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneTileAddressSource *out)
{
    TheronV1SceneBitmapSource verified;
    if (!out || !theron_v1_scene_bitmap_source_read(track,n,md5,&verified)) return false;
    size_t base=verified.jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneTileAddressSource s={.map3_pc=verified.jp?0x44e7u:0x44edu,
        .map5_pc=verified.jp?0x44fbu:0x4501u,.tag=TAG};
    static const uint8_t m3[]={8,0x48,0x18,0x65,0,0x53,8,0x68,0x28,0x60};
    static const uint8_t m5[]={8,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
    if (!scene_media_copy_user(track,n,md5,base+8192u+0x6b2u,s.code,sizeof s.code) ||
        !scene_media_copy_user(track,n,md5,base+(s.map3_pc&0x1fffu),s.map3,sizeof s.map3) ||
        !scene_media_copy_user(track,n,md5,base+(s.map5_pc&0x1fffu),s.map5,sizeof s.map5) ||
        memcmp(s.map3,m3,sizeof m3) || memcmp(s.map5,m5,sizeof m5)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool code(const TheronV1NativeSceneTileAddressSource *s,uint16_t pc,uint8_t *v)
{
    if (pc>=0xc6b2u && pc<0xc70du) *v=s->code[pc-0xc6b2u];
    else if (pc>=s->map3_pc && pc<s->map3_pc+10u) *v=s->map3[pc-s->map3_pc];
    else if (pc>=s->map5_pc && pc<s->map5_pc+10u) *v=s->map5[pc-s->map5_pc];
    else return false;
    return true;
}
static bool fetch(const TheronV1NativeSceneTileAddressSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t e;
    if (!code(s,c->pc,&e) || !rd(b,c->pc,v) || *v!=e) return false;
    ++c->pc; return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
TheronV1NativeTileAddressResult theron_v1_native_scene_tile_address_step(
    const TheronV1NativeSceneTileAddressSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_TILE_ADDRESS_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_TILE_ADDRESS_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint8_t op,l=0,h=0,v=0; uint16_t a=0; unsigned n=0;
#define F() REQ(fetch(s,b,&c,&l))
#define ABS() do { F(); REQ(fetch(s,b,&c,&h)); a=(uint16_t)(l|((unsigned)h<<8)); } while (0)
#define ZP() do { F(); a=(uint16_t)(0x2000u|l); } while (0)
#define READ() REQ(rd(b,a,&v))
#define BR(cond) do { F(); bool take=(cond); if (take) c.pc=(uint16_t)(c.pc+(int8_t)l); n=take?4:2; } while (0)
    REQ(fetch(s,b,&c,&op));
    if ((op&15u)==15u) {
        F(); a=(uint16_t)(0x2000u|l); READ(); REQ(fetch(s,b,&c,&l));
        bool take=!!(v&(1u<<((op>>4)&7u)))==!!(op&0x80u);
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)l);
        n=take?8:6;
    } else if ((op&15u)==7u) {
        ZP(); READ(); unsigned bit=(op>>4)&7u;
        v=(uint8_t)((op&0x80u) ? v|(1u<<bit) : v&~(1u<<bit));
        REQ(wr(b,a,v)); n=7;
    } else switch (op) {
    case 0x20: {
        ABS(); uint8_t ignored; REQ(code(s,a,&ignored));
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=a; n=7; break;
    }
    case 0x60: REQ(pop(b,&c,&l) && pop(b,&c,&h)); c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    case 0x08: REQ(push(b,&c,(uint8_t)(c.p|0x10u))); n=3; break;
    case 0x48: REQ(push(b,&c,c.a)); n=3; break;
    case 0x68: REQ(pop(b,&c,&c.a)); nz(&c,c.a); n=4; break;
    case 0x7a: REQ(pop(b,&c,&c.y)); nz(&c,c.y); n=4; break;
    case 0x28: REQ(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; n=4; break;
    case 0xf0: BR(c.p&2u); break;
    case 0xd0: BR(!(c.p&2u)); break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x82: c.x=0; n=2; break;
    case 0xca: --c.x; nz(&c,c.x); n=2; break;
    case 0xa9: F(); c.a=l; nz(&c,c.a); n=2; break;
    case 0xa5: ZP(); READ(); c.a=v; nz(&c,v); n=4; break;
    case 0xa6: ZP(); READ(); c.x=v; nz(&c,v); n=4; break;
    case 0x85: ZP(); REQ(wr(b,a,c.a)); n=4; break;
    case 0x86: ZP(); REQ(wr(b,a,c.x)); n=4; break;
    case 0x84: ZP(); REQ(wr(b,a,c.y)); n=4; break;
    case 0x65: ZP(); READ(); adc(&c,v); n=4; break;
    case 0x69: F(); adc(&c,l); n=2; break;
    case 0x8d: ABS(); REQ(wr(b,a,c.a)); n=5; break;
    case 0x8e: ABS(); REQ(wr(b,a,c.x)); n=5; break;
    case 0x74: F(); REQ(wr(b,(uint16_t)(0x2000u|(uint8_t)(l+c.x)),0)); n=4; break;
    case 0x95: F(); REQ(wr(b,(uint16_t)(0x2000u|(uint8_t)(l+c.x)),c.a)); n=4; break;
    case 0x03: case 0x13: case 0x23: {
        F(); unsigned port=op==3 ? 0u : op==0x13 ? 2u : 3u;
        REQ(b->storage.write_other && b->storage.write_other(b->storage.other_context,
            0x1fe000u+port,l)); n=4; break;
    }
    case 0x53: F(); REQ(l==8 || l==0x20);
        REQ(theron_v1_scene_cold_bus_set_mpr(b,l==8 ? 3u : 5u,c.a)); n=5; break;
    case 0xf3: {
        uint16_t src,dst,len; ABS(); src=a; ABS(); dst=a; ABS(); len=a; REQ(len==8);
        REQ(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<len;++i) {
            REQ(rd(b,(uint16_t)(src+(i&1u)),&v)); REQ(wr(b,(uint16_t)(dst+i),v));
        }
        REQ(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y)); n=17+6*len; break;
    }
    default: return THERON_NATIVE_TILE_ADDRESS_INVALID;
    }
#undef BR
#undef READ
#undef ZP
#undef ABS
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    return c.pc==0xc70d ? THERON_NATIVE_TILE_ADDRESS_TRANSFER : THERON_NATIVE_TILE_ADDRESS_STEP;
}
