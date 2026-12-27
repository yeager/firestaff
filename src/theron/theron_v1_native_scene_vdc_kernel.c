#include "theron_v1_native_scene_vdc_kernel.h"
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x564b5231)
bool theron_v1_native_scene_vdc_kernel_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneVdcKernelSource *out)
{
    TheronV1SceneBitmapSource verified;
    if (!out || !theron_v1_scene_bitmap_source_read(track,n,md5,&verified)) return false;
    size_t base=(verified.jp ? 0x81800u : 0x82000u)+8192u;
    TheronV1NativeSceneVdcKernelSource s={.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+0x70du,s.kernel,sizeof s.kernel) ||
        !scene_media_copy_user(track,n,md5,base+0x5a5u,s.mask,sizeof s.mask)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool fetch(const TheronV1NativeSceneVdcKernelSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t e; uint16_t pc=c->pc;
    if (pc>=0xc70du && pc<0xca98u) e=s->kernel[pc-0xc70du];
    else if (pc>=0xc5a5u && pc<0xc5e1u) e=s->mask[pc-0xc5a5u];
    else return false;
    if (!rd(b,pc,v)) return false;
    bool patch=pc==0xc715u || pc==0xc716u || pc==0xc718u || pc==0xc719u ||
        pc==0xc874u || pc==0xc875u || pc==0xca0cu || pc==0xca0du;
    if (!patch && *v!=e) return false;
    ++c->pc; return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
TheronV1NativeVdcKernelResult theron_v1_native_scene_vdc_kernel_step(
    const TheronV1NativeSceneVdcKernelSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_VDC_KERNEL_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_VDC_KERNEL_INVALID; } while (0)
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
        ABS(); REQ((a>=0xc70du && a<0xca98u) || a==0xc5a5u || a==0x4501u || a==0x44fbu);
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=a; n=7; break;
    }
    case 0x4c: ABS(); REQ(a>=0xc70du && a<0xca98u); c.pc=a; n=4; break;
    case 0x60: REQ(pop(b,&c,&l) && pop(b,&c,&h)); c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    case 0x03: case 0x13: case 0x23: {
        F(); unsigned port=op==3 ? 0u : op==0x13 ? 2u : 3u;
        REQ(b->storage.write_other && b->storage.write_other(b->storage.other_context,
            0x1fe000u+port,l)); n=4; break;
    }
    case 0x8e: ABS(); REQ(wr(b,a,c.x)); n=5; break;
    case 0x82: c.x=0; n=2; break;
    case 0xe8: ++c.x; nz(&c,c.x); n=2; break;
    case 0xe0: F(); c.p=(uint8_t)((c.p&~1u)|(c.x>=l)); nz(&c,(uint8_t)(c.x-l)); n=2; break;
    case 0xd0: BR(!(c.p&2u)); break;
    case 0xa5: ZP(); READ(); c.a=v; nz(&c,v); n=4; break;
    case 0xa6: ZP(); READ(); c.x=v; nz(&c,v); n=4; break;
    case 0xa4: ZP(); READ(); c.y=v; nz(&c,v); n=4; break;
    case 0xb4: ZPX(); READ(); c.y=v; nz(&c,v); n=4; break;
    case 0x85: ZP(); REQ(wr(b,a,c.a)); n=4; break;
    case 0xad: ABS(); READ(); c.a=v; nz(&c,v); n=5; break;
    case 0xbd: ABS(); a=(uint16_t)(a+c.x); READ(); c.a=v; nz(&c,v); n=5; break;
    case 0xb9: ABS(); a=(uint16_t)(a+c.y); READ(); c.a=v; nz(&c,v); n=5; break;
    case 0x8d: ABS(); REQ(wr(b,a,c.a)); n=5; break;
    case 0x35: ZPX(); READ(); c.a&=v; nz(&c,c.a); n=4; break;
    case 0x19: ABS(); a=(uint16_t)(a+c.y); READ(); c.a|=v; nz(&c,c.a); n=5; break;
    default: return THERON_NATIVE_VDC_KERNEL_INVALID;
    }
#undef BR
#undef READ
#undef ZPX
#undef ZP
#undef ABS
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    return c.pc==0xc71a ? THERON_NATIVE_VDC_KERNEL_DONE : THERON_NATIVE_VDC_KERNEL_STEP;
}
