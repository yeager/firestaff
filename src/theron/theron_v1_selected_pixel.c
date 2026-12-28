#include "theron_v1_selected_source_match.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_startup_cf3a.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#include "theron_v1_startup_low_us_wait_scan.h"
#include "theron_v1_startup_low_us_scene_bitmap.h"
#include "theron_v1_startup_low_us_4b45_bitmap.h"
#include "theron_v1_startup_low_us_4ba7_bitmap.h"
#include "theron_v1_startup_low_us_4b88_bitmap.h"
#define TAG UINT32_C(0x50584c31)
bool theron_v1_selected_pixel_read(const uint8_t *raw,size_t n,const char *md5,
    TheronV1SelectedPixelSource *out)
{
    if (!raw || !md5 || !out || !theron_v1_track02_raw_bytes_match_md5(raw,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    if (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5))
        return false;
    size_t base=(jp?0x81800u:0x82000u)+8u*8192u;
    TheronV1SelectedPixelSource s={.tag=TAG,.jp=jp};
    if (!scene_media_copy_user(raw,n,md5,base+((jp?0xb9a1u:0xba24u)&8191u),
            s.prefix,sizeof s.prefix) ||
        !scene_media_copy_user(raw,n,md5,base+((jp?0xba05u:0xba88u)&8191u),
            s.mask,sizeof s.mask)) return false;
    const uint8_t p[]={0xa5,0xb1,0x05,0xba,0xd0,0x12,0xa5,0xad,0xc9,8};
    const uint8_t m[]={0xa5,0xba,0x0a,0xaa,0xa5,0xb8,0x18,0x65,0xba};
    if (memcmp(s.prefix,p,sizeof p) || memcmp(s.mask,m,sizeof m) ||
        s.prefix[43]!=0x58u || s.mask[68]!=0x60u) return false;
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
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t a=c->a; unsigned sum=(unsigned)a+v+(c->p&1u);
    c->a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); nz(c,c->a);
}
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v?1u:0u)); nz(c,(uint8_t)(c->a-v)); }
static bool stack_pair(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d,uint16_t v)
{
    return eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+d)),(uint8_t)v) &&
        eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+d+1u)),(uint8_t)(v>>8));
}
/* Both scene threshold calls retain the $4B6E outer return. The
 * inline descriptor is the JSR return of the particular threshold call. */
static bool low_jp_draw_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[7]!=0 ||
    !stack_pair(b,0xe5,1,0x4621) || !eq(b,0x21e8,0x6a) ||
    !stack_pair(b,0xe8,1,0xc647) || !stack_pair(b,0xea,1,0xc6ad) ||
    !stack_pair(b,0xec,1,0xdbac)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21ef+i),outer[i])) return false;
 return true;
}
/* The second BSR uses the same bitmap body and retains $4B7E. */
bool theron_v1_selected_pixel_low_jp_scene_outer(TheronV1SceneColdMappedBus *b)
{
 if(!b) return false;
 if(stack_pair(b,0xe3,1,0x4b6e)) return true;
 return stack_pair(b,0xe3,1,0x4b7e) &&
  eq(b,0x4b7d,0x44) && eq(b,0x4b7e,0x22) &&
  eq(b,0x4b7f,0x20) && eq(b,0x4b80,0xbf) && eq(b,0x4b81,0x43) &&
  eq(b,0x4b82,0x20) && eq(b,0x4b83,0xa8) && eq(b,0x4b84,0x48);
}
uint16_t theron_v1_selected_pixel_low_jp_threshold_caller(
    TheronV1SceneColdMappedBus *b)
{
 if(!low_jp_draw_outer(b) || b->mpr[3]!=0x6d || b->mpr[6]!=0x69 ||
    !theron_v1_selected_pixel_low_jp_scene_outer(b)) return 0;
 static const uint16_t roots[]={0x4bf7,0x4c50,0x4bff,0x4c18,0x4c2c,0x4c34};
 for(unsigned i=0;i<sizeof roots/sizeof roots[0];i++) {
  uint16_t r=roots[i];
  if(eq(b,0x2001,(uint8_t)r) && eq(b,0x2002,(uint8_t)(r>>8)) &&
     eq(b,(uint16_t)(r-2u),0x20) && eq(b,(uint16_t)(r-1u),0xa8) &&
     eq(b,r,0x48)) return r;
 }
 return 0;
}
/* The second scene's direct bitmap follows the mapper latch call. */
uint16_t theron_v1_selected_pixel_low_jp_direct_caller(TheronV1SceneColdMappedBus *b)
{
 if(eq(b,0x2001,0x84) && eq(b,0x2002,0x4b) &&
    eq(b,0x4b7d,0x44) && eq(b,0x4b7e,0x22) &&
    eq(b,0x4b7f,0x20) && eq(b,0x4b80,0xbf) && eq(b,0x4b81,0x43) &&
    eq(b,0x4b82,0x20) && eq(b,0x4b83,0xa8) && eq(b,0x4b84,0x48))
  return 0x4b84;
 return 0x4b58;
}
/* The low draw has an extra BSR on the $4B0C path. The threshold
 * scene has the same pixel stack depth as that nested path. */
unsigned theron_v1_selected_pixel_low_jp_draw_shift(TheronV1SceneColdMappedBus *b)
{
 if(!low_jp_draw_outer(b)) return 0;
 if(theron_v1_selected_pixel_low_jp_threshold_caller(b)) return 1;
 if(eq(b,0x2001,0x16) && eq(b,0x2002,0x4b) && stack_pair(b,0xe2,1,0x4b2a))
  return 1;
 if(eq(b,0x2001,0x58) && eq(b,0x2002,0x4b)) return 3;
 if(theron_v1_selected_pixel_low_jp_direct_caller(b)==0x4b84) return 4;
 return 0;
}
bool theron_v1_selected_pixel_step(const TheronV1SelectedPixelSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    bool direct=s && !s->jp && theron_v1_startup_low_us_4b88_bitmap_scan_frame(b);
    bool nested=s && !s->jp && theron_v1_startup_low_us_4ba7_bitmap_scan_frame(b);
    bool alt=s && !s->jp && theron_v1_startup_low_us_4b45_bitmap_scan_frame(b);
    bool scene=direct || nested || alt || (s && !s->jp && theron_v1_startup_low_us_scene_bitmap_scan_frame(b));
    bool wait=scene || (s && !s->jp && b && b->mpr[6]==0x69u && lub_wait_scan_frame(b,cpu));
    unsigned draw=s && s->jp ? theron_v1_selected_pixel_low_jp_draw_shift(b) : 0u;
    uint8_t glyph_sp=0;
    bool glyph=s && theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp);
    bool low=s && (s->jp ? (theron_v1_startup_4e2c_pixel_frame(b) || theron_v1_startup_jp_shape_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) : theron_v1_startup_4e44_pixel_frame(b));
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[0]!=0xffu || b->mpr[1]!=0xf8u ||
        b->mpr[2]!=0x68u || b->mpr[5]!=0x70u ||
        (!wait && !glyph && !low && !draw && (b->mpr[6]!=0x6bu || !theron_v1_selected_bitmap_frame(b,s->jp))))
        return false;
    unsigned shift=draw?draw:direct?4u:nested?1u:alt?3u:scene?1u:wait?7u:(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?7u:low?(theron_v1_startup_4e44_outline_pixel_frame(b)?theron_v1_startup_4e44_outline_shift(b):
        theron_v1_startup_jp_shape_frame(b)?(theron_v1_startup_jp_shape_direct_frame(b)?4u:2u):(s->jp ? theron_v1_startup_jp_c100_bitmap_caller(b) :
        theron_v1_startup_us_c100_bitmap_caller(b))?5u:8u):glyph?(unsigned)((int)glyph_sp-0xdf):
        theron_v1_selected_bitmap_stack_offset(b,s->jp);
    unsigned delta=s->jp?0u:0x83u;
    uint16_t q=(uint16_t)(cpu->pc-delta);
    bool prefix=q>=0xb9a1u && q<=0xb9ccu;
    bool mask=q>=0xba05u && q<=0xba49u;
    if ((!prefix && !mask) ||
        (prefix && (cpu->sp!=0xddu+shift || !stack_pair(b,cpu->sp,1,(uint16_t)(0xb95au+delta)))) ||
        (mask && (cpu->sp!=0xdbu+shift || !stack_pair(b,cpu->sp,1,(uint16_t)(0xb9efu+delta)) ||
                    !stack_pair(b,cpu->sp,3,(uint16_t)(0xb95au+delta))))) return false;
    const uint8_t *code=prefix?s->prefix+(q-0xb9a1u):s->mask+(q-0xba05u);
    unsigned len=1,n=0;
    switch(q) {
    case 0xb9a1: case 0xb9a3: case 0xb9a5: case 0xb9a7: case 0xb9a9:
    case 0xb9ab: case 0xb9ad: case 0xb9af: case 0xb9b1: case 0xb9b3:
    case 0xb9b5: case 0xb9b7: case 0xb9ba: case 0xb9c3:
    case 0xba05: case 0xba09: case 0xba0c: case 0xba0e: case 0xba10:
    case 0xba12: case 0xba15: case 0xba18: case 0xba1a: case 0xba1f:
    case 0xba21: case 0xba23: case 0xba25: case 0xba2a: case 0xba2c:
    case 0xba2e: case 0xba30: case 0xba35: case 0xba37: case 0xba39:
    case 0xba3b: case 0xba40: case 0xba42: case 0xba47: len=2; break;
    case 0xba1c: case 0xba27: case 0xba32: case 0xba3d: len=3; break;
    case 0xb9bc: case 0xb9c5: len=7; break;
    case 0xb9b9: case 0xb9cC: case 0xba07: case 0xba08: case 0xba0b:
    case 0xba14: case 0xba17: case 0xba44: case 0xba45: case 0xba46:
    case 0xba49: break;
    default: return false;
    }
    if (!selected_source_matches(b,cpu->pc,code,len)) return false;
    TheronV1ColdCpu c=*cpu; uint8_t v=0;
#define NEED(x) do { if (!(x)) return false; } while (0)
#define ZR(a) NEED(zp(b,(uint8_t)(a),&v))
#define ZW(a,x) NEED(put(b,(uint8_t)(a),(x)))
    switch(q) {
    case 0xb9a1: case 0xb9a7: case 0xb9ad: case 0xb9b3: case 0xba05: case 0xba09:
        ZR(code[1]); c.a=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xb9a3: ZR(code[1]); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xb9a9: case 0xb9af: case 0xba0e:
        cmp(&c,code[1]); c.pc+=2; n=2; break;
    case 0xb9a5: case 0xb9b7:
        c.pc+=2; if (!(c.p&2u)) { c.pc=(uint16_t)(c.pc+(int8_t)code[1]); n=4; } else n=2; break;
    case 0xb9ab: case 0xb9b1: case 0xba10:
        c.pc+=2; if (!(c.p&1u)) { c.pc=(uint16_t)(c.pc+(int8_t)code[1]); n=4; } else n=2; break;
    case 0xb9b5: ZR(code[1]); ZW(code[1],(uint8_t)(v|1u)); c.pc+=2; n=6; break;
    case 0xb9b9: c.p|=4u; ++c.pc; n=2; break;
    case 0xb9ba: case 0xb9c3:
        NEED(wr(b,0x0000u,code[1])); c.pc+=2; n=4; break;
    /* Block transfers must use the resumable device-clocked owner. */
    case 0xb9bc: case 0xb9c5: return false;
    case 0xb9cc: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0xba07:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xba08: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xba0b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xba0c: ZR(code[1]); adc(&c,v); c.pc+=2; n=4; break;
    case 0xba12: c.a=code[1]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xba14: c.p|=1u; ++c.pc; n=2; break;
    case 0xba15: {
        ZR(code[1]); uint8_t a=c.a; unsigned sub=(unsigned)v+((c.p&1u)?0u:1u);
        c.a=(uint8_t)(a-sub);
        c.p=(uint8_t)((c.p&~0x41u)|(a>=sub?1u:0u)|
            (((a^v)&(a^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xba17: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xba18: case 0xba23: case 0xba2e: case 0xba39:
        ZR((uint8_t)(code[1]+c.x)); c.a=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba1a: case 0xba25: case 0xba30: case 0xba3b:
        ZR(code[1]); c.a&=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba1c: case 0xba27: case 0xba32: case 0xba3d: {
        unsigned bit=(q-0xba1cu)/0xbu; ZR(code[1]); c.pc+=3;
        if (!(v&(1u<<bit))) { c.pc=(uint16_t)(c.pc+(int8_t)code[2]); n=8; } else n=6;
        break;
    }
    case 0xba1f: case 0xba2a: case 0xba35: case 0xba40:
        ZR(code[1]); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba21: case 0xba2c: case 0xba37: case 0xba42:
        ZW((uint8_t)(code[1]+c.x),c.a); c.pc+=2; n=4; break;
    case 0xba44: case 0xba45: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xba46: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xba47:
        c.pc+=2; if (!(c.p&2u)) { c.pc=(uint16_t)(c.pc+(int8_t)code[1]); n=4; } else n=2; break;
    case 0xba49: {
        uint8_t lo,hi;
        NEED(stack_pair(b,c.sp,1,(uint16_t)(0xb9efu+delta)) && pop(b,&c,&lo) && pop(b,&c,&hi));
        c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
    }
    default: return false;
    }
#undef ZW
#undef ZR
#undef NEED
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_selected_pixel_transfer_begin(TheronV1NativeLoadedTia *t,
    const TheronV1SelectedPixelSource *s,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,unsigned ratio)
{
    bool direct=s && !s->jp && theron_v1_startup_low_us_4b88_bitmap_scan_frame(b);
    bool nested=s && !s->jp && theron_v1_startup_low_us_4ba7_bitmap_scan_frame(b);
    bool alt=s && !s->jp && theron_v1_startup_low_us_4b45_bitmap_scan_frame(b);
    bool scene=direct || nested || alt || (s && !s->jp && theron_v1_startup_low_us_scene_bitmap_scan_frame(b));
    bool wait=scene || (s && !s->jp && b && b->mpr[6]==0x69u && lub_wait_scan_frame(b,cpu));
    unsigned draw=s && s->jp ? theron_v1_selected_pixel_low_jp_draw_shift(b) : 0u;
    uint8_t glyph_sp=0;
    bool glyph=s && theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp);
    bool low=s && (s->jp ? (theron_v1_startup_4e2c_pixel_frame(b) || theron_v1_startup_jp_shape_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) : theron_v1_startup_4e44_pixel_frame(b));
    unsigned shift=draw?draw:direct?4u:nested?1u:alt?3u:scene?1u:wait?7u:(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?7u:low?(theron_v1_startup_4e44_outline_pixel_frame(b)?theron_v1_startup_4e44_outline_shift(b):
        theron_v1_startup_jp_shape_frame(b)?(theron_v1_startup_jp_shape_direct_frame(b)?4u:2u):(s->jp ? theron_v1_startup_jp_c100_bitmap_caller(b) :
        theron_v1_startup_us_c100_bitmap_caller(b))?5u:8u):glyph?(unsigned)((int)glyph_sp-0xdf):
        (b?theron_v1_selected_bitmap_stack_offset(b,s?s->jp:false):0);
    if (!t || t->active || !s || s->tag!=TAG || !b || !b->bound || !cpu ||
        (ratio!=3u && ratio!=12u) || (cpu->p&0x28u) ||
        b->mpr[0]!=0xffu || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[5]!=0x70u ||
        (!wait && !glyph && !low && !draw && (b->mpr[6]!=0x6bu || !theron_v1_selected_bitmap_frame(b,s->jp))) ||
        cpu->sp!=0xddu+shift ||
        !stack_pair(b,cpu->sp,1,(uint16_t)(s->jp?0xb95au:0xb9ddu))) return false;
    unsigned delta=s->jp?0u:0x83u;
    unsigned mode=cpu->pc==0xb9bcu+delta ? 2u : cpu->pc==0xb9c5u+delta ? 1u : 0u;
    if (!mode) return false;
    const uint8_t *code=s->prefix+(cpu->pc-(0xb9a1u+delta));
    for (unsigned i=0;i<7;i++)
        if (!eq(b,(uint16_t)(cpu->pc+i),code[i])) return false;
    uint16_t src=(uint16_t)(code[1]|((unsigned)code[2]<<8));
    uint16_t dst=(uint16_t)(code[3]|((unsigned)code[4]<<8));
    unsigned len=(unsigned)(code[5]|((unsigned)code[6]<<8));
    if ((mode==2u && (code[0]!=0x73u || src!=0x20b4u || dst!=2u || len!=2u)) ||
        (mode==1u && (code[0]!=0xf3u || src!=2u || dst!=0x2062u || len!=32u))) return false;
    *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,
        .mode=mode,.len=len,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}
