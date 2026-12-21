#include "theron_v1_startup_cf3a.h"
#include "theron_v1_selected_rect_address.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#include "theron_v1_startup_low_us_wait_scan.h"
#define TAG UINT32_C(0x52414431)
bool theron_v1_selected_rect_address_read(const uint8_t *raw,size_t n,
    const char *md5,TheronV1SelectedRectAddressSource *out)
{
    if (!raw || !md5 || !out || !theron_v1_track02_raw_bytes_match_md5(raw,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    if (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5))
        return false;
    size_t base=jp?0x81800u:0x82000u, bank=base+8u*8192u;
    unsigned delta=jp?0u:0x83u;
    TheronV1SelectedRectAddressSource s={.tag=TAG,.jp=jp};
    if (!scene_media_copy_user(raw,n,md5,bank+((0xb8a9u+delta)&8191u),s.arithmetic,sizeof s.arithmetic) ||
        !scene_media_copy_user(raw,n,md5,bank+((0xb8dfu+delta)&8191u),s.helper,sizeof s.helper) ||
        !scene_media_copy_user(raw,n,md5,bank+((0xb946u+delta)&8191u),s.caller,sizeof s.caller) ||
        !scene_media_copy_user(raw,n,md5,bank+((0xb9a1u+delta)&8191u),s.draw,sizeof s.draw) ||
        !scene_media_copy_user(raw,n,md5,base+((jp?0x4844u:0x484au)&8191u),s.table,sizeof s.table))
        return false;
    const uint8_t a[]={0xa5,0xaa,0x18,0x65,0xb2,0x85,0xaa};
    const uint8_t h[]={0xa6,0xb6,0xbd,jp?0x44:0x4a,0x48,0x85,0xaa};
    const uint8_t c[]={0x44,0x97,0x64,0xa7,0xa5,0xbb,0x85,0xb1};
    const uint8_t d[]={0xa5,0xb1,0x05,0xba,0xd0,0x12,0xa5,0xad};
    if (memcmp(s.arithmetic,a,sizeof a) || memcmp(s.helper,h,sizeof h) ||
        memcmp(s.caller,c,sizeof c) || memcmp(s.draw,d,sizeof d)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool zp(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t *v)
{ return rd(b,(uint16_t)(0x2000u|a),v); }
static bool put(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t v)
{ return wr(b,(uint16_t)(0x2000u|a),v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static bool rawret(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    return eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+off)),(uint8_t)ret) &&
        eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),(uint8_t)(ret>>8));
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void add(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t a=c->a; unsigned sum=(unsigned)a+v+(c->p&1u);
    c->a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); nz(c,c->a);
}
static bool copy2(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint16_t src,uint16_t dst)
{
    uint8_t v;
    if (!push(b,c,c->y) || !push(b,c,c->a) || !push(b,c,c->x)) return false;
    for (unsigned i=0;i<2;i++)
        if (!rd(b,(uint16_t)(src+i),&v) || !wr(b,(uint16_t)(dst+i),v)) return false;
    return pop(b,c,&c->x) && pop(b,c,&c->a) && pop(b,c,&c->y);
}
static bool bsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
    uint16_t ret=(uint16_t)(c->pc+1u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); return true;
}
bool theron_v1_selected_rect_address_step(const TheronV1SelectedRectAddressSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t glyph_sp=0;
    unsigned draw=s && s->jp ? theron_v1_selected_pixel_low_jp_draw_shift(b) : 0u;
    bool wait=s && !s->jp && b && b->mpr[6]==0x69u && lub_wait_scan_frame(b,cpu);
    bool glyph=s && theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp);
    bool low=s && (s->jp ? (theron_v1_startup_4e2c_pixel_frame(b) || theron_v1_startup_jp_shape_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) : theron_v1_startup_4e44_pixel_frame(b));
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[5]!=0x70u ||
        (!wait && !low && !glyph && !draw && (b->mpr[6]!=0x6bu || !theron_v1_selected_bitmap_frame(b,s->jp))))
        return false;
    uint16_t sprite=low?(s->jp?theron_v1_startup_jp_c100_bitmap_caller(b):
        theron_v1_startup_us_c100_bitmap_caller(b)):0;
    unsigned shift=draw?draw:wait?7u:(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?7u:low?(theron_v1_startup_4e44_outline_pixel_frame(b)?theron_v1_startup_4e44_outline_shift(b):theron_v1_startup_jp_shape_frame(b)?(theron_v1_startup_jp_shape_direct_frame(b)?4u:2u):sprite?5u:8u):glyph?(unsigned)((int)glyph_sp-0xdf):
        theron_v1_selected_bitmap_stack_offset(b,s->jp);
    unsigned delta=s->jp?0u:0x83u;
    uint16_t pc=cpu->pc, q=(uint16_t)(pc-delta);
    bool ar=q>=0xb8a9u && q<=0xb8c2u;
    bool hp=q>=0xb8dfu && q<=0xb91fu;
    bool ca=q>=0xb946u && q<=0xb959u;
    if (!ar && !hp && !ca) return false;
    if (ar) {
        uint16_t ret=q<0xb8b7u?0xb8f4u:0xb908u;
        bool direct=cpu->sp==0xddu+shift &&
            ((q>=0xb8a9u && q<=0xb8b6u &&
              rawret(b,cpu->sp,1,(uint16_t)(0xb982u+delta))) ||
             (q>=0xb8b7u && q<=0xb8c2u &&
              rawret(b,cpu->sp,1,(uint16_t)(0xb96du+delta))));
        if (!direct && (cpu->sp!=0xdbu+shift || !rawret(b,cpu->sp,1,(uint16_t)(ret+delta)) ||
            !rawret(b,cpu->sp,3,(uint16_t)(0xb947u+delta)))) return false;
    } else if (hp) {
        if (cpu->sp!=0xddu+shift || !rawret(b,cpu->sp,1,(uint16_t)(0xb947u+delta))) return false;
    } else if (cpu->sp!=0xdfu+shift) return false;
    const uint8_t *code=ar?s->arithmetic+(q-0xb8a9u):
        hp?s->helper+(q-0xb8dfu):s->caller+(q-0xb946u);
    /* Instruction lengths and opcodes are checked at each executed boundary.
     * The two indexed table reads also check the original table byte. */
    unsigned len=1,n=0; uint8_t op=code[0],v=0; uint16_t target=0;
    switch(q) {
    case 0xb8a9: case 0xb8ac: case 0xb8ae: case 0xb8b0: case 0xb8b2:
    case 0xb8b4: case 0xb8b7: case 0xb8bc: case 0xb8c0:
    case 0xb8df: case 0xb8e4: case 0xb8e9: case 0xb8eb: case 0xb8ff:
    case 0xb913: case 0xb915: case 0xb917: case 0xb919: case 0xb91b: case 0xb91d:
    case 0xb948: case 0xb94a: case 0xb94c: case 0xb94e: case 0xb950: len=2; break;
    case 0xb8e1: case 0xb8e6: len=3; break;
    case 0xb8f1: case 0xb8f3: case 0xb8f6: case 0xb905: case 0xb907: case 0xb90a:
    case 0xb8ba: case 0xb8be: case 0xb946: case 0xb959: len=2; break;
    case 0xb8f8: case 0xb90c: case 0xb952: len=7; break;
    case 0xb8ab: case 0xb8b6: case 0xb8b9: case 0xb8c2:
    case 0xb8ed: case 0xb8ee: case 0xb8ef: case 0xb8f0: case 0xb8f5:
    case 0xb901: case 0xb902: case 0xb903: case 0xb904: case 0xb909: case 0xb91f:
        break;
    default: return false;
    }
    for (unsigned i=0;i<len;i++)
        if (!eq(b,(uint16_t)(pc+i),code[i])) return false;
    if (op==0x44u || op==0xd0u || op==0xf0u || op==0x90u)
        target=(uint16_t)(pc+2u+(int8_t)code[1]);
    TheronV1ColdCpu c=*cpu;
#define NEED(x) do { if (!(x)) return false; } while (0)
#define ZR(a) NEED(zp(b,(a),&v))
#define ZW(a,x) NEED(put(b,(a),(x)))
    switch(q) {
    case 0xb946: case 0xb8f3: case 0xb907: case 0xb959:
        NEED(bsr(b,&c,target)); n=8; break;
    case 0xb8a9: case 0xb8b0: case 0xb8b7: case 0xb8eb: case 0xb8ff:
    case 0xb913: case 0xb919: case 0xb94a: case 0xb94e:
        ZR(code[1]); c.a=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xb8df: ZR(code[1]); c.x=v; nz(&c,c.x); c.pc+=2; n=4; break;
    case 0xb8e1: case 0xb8e6: {
        uint16_t base=(uint16_t)(code[1]|((unsigned)code[2]<<8));
        unsigned idx=c.x+(q==0xb8e6u?1u:0u);
        NEED(idx<sizeof s->table && base==(s->jp?0x4844u:0x484au)+(q==0xb8e6u?1u:0u));
        NEED(rd(b,(uint16_t)(base+c.x),&v) && v==s->table[idx]);
        c.a=v; nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0xb8ae: case 0xb8b4: case 0xb8bc: case 0xb8e4: case 0xb8e9:
    case 0xb917: case 0xb91d: case 0xb94c: case 0xb950:
        ZW(code[1],c.a); c.pc+=2; n=4; break;
    case 0xb8ab: case 0xb8b9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xb8ac: case 0xb8b2: ZR(code[1]); add(&c,v); c.pc+=2; n=4; break;
    case 0xb8ba: add(&c,code[1]); c.pc+=2; n=2; break;
    case 0xb8be:
        c.pc+=2; if (!(c.p&1u)) { c.pc=target; n=4; } else n=2; break;
    case 0xb8c0: ZR(code[1]); ++v; ZW(code[1],v); nz(&c,v); c.pc+=2; n=6; break;
    case 0xb8b6: case 0xb8c2: case 0xb91f:
        NEED(rts(b,&c)); n=7; break;
    case 0xb8ed: case 0xb8ee: case 0xb8ef: case 0xb901: case 0xb902: case 0xb903:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xb8f0: case 0xb904: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xb8f1: case 0xb905:
        c.pc+=2; if (c.p&2u) { c.pc=target; n=4; } else n=2; break;
    case 0xb8f5: case 0xb909: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xb8f6: case 0xb90a:
        c.pc+=2; if (!(c.p&2u)) { c.pc=target; n=4; } else n=2; break;
    case 0xb8f8: case 0xb90c: case 0xb952: {
        uint16_t src=(uint16_t)(code[1]|((unsigned)code[2]<<8));
        uint16_t dst=(uint16_t)(code[3]|((unsigned)code[4]<<8));
        NEED(code[5]==2 && code[6]==0 && copy2(b,&c,src,dst));
        c.pc+=7; n=29; break;
    }
    case 0xb915: case 0xb91b: c.a&=code[1]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xb948: ZW(code[1],0); c.pc+=2; n=4; break;
    default: return false;
    }
#undef ZW
#undef ZR
#undef NEED
    *cpu=c; *cycles=n; return true;
}
