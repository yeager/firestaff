#include "theron_v1_native_scene_tile_cursor.h"
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x54435531)
bool theron_v1_native_scene_tile_cursor_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneTileCursorSource *out)
{
    TheronV1SceneBitmapSource verified;
    if (!out || !theron_v1_scene_bitmap_source_read(track,n,md5,&verified)) return false;
    size_t base=(verified.jp ? 0x81800u : 0x82000u)+8192u;
    TheronV1NativeSceneTileCursorSource s={.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+0x71au,s.cursor,sizeof s.cursor) ||
        !scene_media_copy_user(track,n,md5,base+0x612u,s.empty,sizeof s.empty) ||
        !scene_media_copy_user(track,n,md5,base+0xa98u,s.partial,sizeof s.partial)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool fetch(const TheronV1NativeSceneTileCursorSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t e; uint16_t pc=c->pc;
    if (pc>=0xc71au && pc<0xc748u) e=s->cursor[pc-0xc71au];
    else if (pc>=0xc612u && pc<0xc618u) e=s->empty[pc-0xc612u];
    else if (pc>=0xca98u && pc<0xcb59u) e=s->partial[pc-0xca98u];
    else return false;
    if (!rd(b,pc,v) || *v!=e) return false;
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
TheronV1NativeTileCursorResult theron_v1_native_scene_tile_cursor_step(
    const TheronV1NativeSceneTileCursorSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_TILE_CURSOR_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_TILE_CURSOR_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint8_t op,l=0,h=0,v=0; uint16_t a=0; unsigned n=0;
#define F() REQ(fetch(s,b,&c,&l))
#define ABS() do { F(); REQ(fetch(s,b,&c,&h)); a=(uint16_t)(l|((unsigned)h<<8)); } while (0)
#define ZP() do { F(); a=(uint16_t)(0x2000u|l); } while (0)
#define ZPX() do { F(); a=(uint16_t)(0x2000u|(uint8_t)(l+c.x)); } while (0)
#define READ() REQ(rd(b,a,&v))
#define BR(cond) do { F(); bool take=(cond); if (take) c.pc=(uint16_t)(c.pc+(int8_t)l); n=take?4:2; } while (0)
    REQ(fetch(s,b,&c,&op));
    if ((op&15u)==15u) {
        ZP(); READ(); REQ(fetch(s,b,&c,&l));
        bool take=!!(v&(1u<<((op>>4)&7u)))==!!(op&0x80u);
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)l);
        n=take?8:6;
    } else switch (op) {
    case 0x20: {
        ABS(); REQ(a==0xca98u);
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=a; n=7; break;
    }
    case 0x4c: ABS(); REQ(a==0xc721u); c.pc=a; n=4; break;
    case 0x60: REQ(pop(b,&c,&l) && pop(b,&c,&h)); c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    case 0x03: case 0x13: case 0x23: {
        F(); unsigned port=op==3 ? 0u : op==0x13 ? 2u : 3u;
        REQ(b->storage.write_other && b->storage.write_other(b->storage.other_context,
            0x1fe000u+port,l)); n=4; break;
    }
    case 0x8e: ABS(); REQ(wr(b,a,c.x)); n=5; break;
    case 0x82: c.x=0; n=2; break;
    case 0x48: REQ(push(b,&c,c.a)); n=3; break;
    case 0x68: REQ(pop(b,&c,&c.a)); nz(&c,c.a); n=4; break;
    case 0xfa: REQ(pop(b,&c,&c.x)); nz(&c,c.x); n=4; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x38: c.p|=1u; n=2; break;
    case 0x64: ZP(); REQ(wr(b,a,0)); n=4; break;
    case 0x30: BR(c.p&0x80u); break;
    case 0x90: BR(!(c.p&1u)); break;
    case 0xb0: BR(c.p&1u); break;
    case 0xf0: BR(c.p&2u); break;
    case 0x80: BR(true); break;
    case 0x65: ZP(); READ(); adc(&c,v); n=4; break;
    case 0xe5: ZP(); READ(); adc(&c,(uint8_t)~v); n=4; break;
    case 0x69: F(); adc(&c,l); n=2; break;
    case 0xa9: F(); c.a=l; nz(&c,c.a); n=2; break;
    case 0xc9: F(); c.p=(uint8_t)((c.p&~1u)|(c.a>=l)); nz(&c,(uint8_t)(c.a-l)); n=2; break;
    case 0xe6: case 0xc6:
        ZP(); READ(); v=(uint8_t)(v+(op==0xe6 ? 1u : 255u));
        nz(&c,v); REQ(wr(b,a,v)); n=6; break;
    case 0xe8: ++c.x; nz(&c,c.x); n=2; break;
    case 0xe0: F(); c.p=(uint8_t)((c.p&~1u)|(c.x>=l)); nz(&c,(uint8_t)(c.x-l)); n=2; break;
    case 0xd0: BR(!(c.p&2u)); break;
    case 0xa5: ZP(); READ(); c.a=v; nz(&c,v); n=4; break;
    case 0xa6: ZP(); READ(); c.x=v; nz(&c,v); n=4; break;
    case 0xa4: ZP(); READ(); c.y=v; nz(&c,v); n=4; break;
    case 0xb4: ZPX(); READ(); c.y=v; nz(&c,v); n=4; break;
    case 0x84: ZP(); REQ(wr(b,a,c.y)); n=4; break;
    case 0x85: ZP(); REQ(wr(b,a,c.a)); n=4; break;
    case 0xad: ABS(); READ(); c.a=v; nz(&c,v); n=5; break;
    case 0xbd: ABS(); a=(uint16_t)(a+c.x); READ(); c.a=v; nz(&c,v); n=5; break;
    case 0xb9: ABS(); a=(uint16_t)(a+c.y); READ(); c.a=v; nz(&c,v); n=5; break;
    case 0x8d: ABS(); REQ(wr(b,a,c.a)); n=5; break;
    case 0x35: ZPX(); READ(); c.a&=v; nz(&c,c.a); n=4; break;
    case 0x19: ABS(); a=(uint16_t)(a+c.y); READ(); c.a|=v; nz(&c,c.a); n=5; break;
    default: return THERON_NATIVE_TILE_CURSOR_INVALID;
    }
#undef BR
#undef READ
#undef ZPX
#undef ZP
#undef ABS
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    return op==0x60 && c.pc==0xc525 ? THERON_NATIVE_TILE_CURSOR_RETURN : THERON_NATIVE_TILE_CURSOR_STEP;
}
