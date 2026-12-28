#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_startup_cf3a.h"
#include <string.h>
#include "theron_v1_startup_low_us_wait_scan.h"
#include "theron_v1_startup_low_us_scene_bitmap.h"
#include "theron_v1_startup_low_us_4b45_bitmap.h"
#include "theron_v1_startup_low_us_4ba7_bitmap.h"
#include "theron_v1_startup_low_us_4b88_bitmap.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(a>=v)); nz(c,(uint8_t)(a-v)); }
static bool valid(const TheronV1SelectedBitmapSource *s,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    unsigned draw=s && s->jp ? theron_v1_selected_pixel_low_jp_draw_shift(b) : 0u;
    bool direct=s && !s->jp && theron_v1_startup_low_us_4b88_bitmap_scan_frame(b);
    bool nested=s && !s->jp && theron_v1_startup_low_us_4ba7_bitmap_scan_frame(b);
    bool alt=s && !s->jp && theron_v1_startup_low_us_4b45_bitmap_scan_frame(b);
    bool scene=direct || nested || alt || (s && !s->jp && theron_v1_startup_low_us_scene_bitmap_scan_frame(b));
    bool wait=scene || (s && !s->jp && b && b->mpr[6]==0x69u && lub_wait_scan_frame(b,c));
    uint8_t glyph_sp=0;
    bool glyph=s && theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp);
    bool low=s && (s->jp ? (theron_v1_startup_4e2c_pixel_frame(b) || theron_v1_startup_jp_shape_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) : theron_v1_startup_4e44_pixel_frame(b));
    uint16_t sprite=low ? (s->jp ? theron_v1_startup_jp_c100_bitmap_caller(b) :
        theron_v1_startup_us_c100_bitmap_caller(b)):0;
    unsigned shift=draw?draw:direct?4u:nested?1u:alt?3u:scene?1u:wait?7u:(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?7u:low?(theron_v1_startup_4e44_outline_pixel_frame(b)?theron_v1_startup_4e44_outline_shift(b):theron_v1_startup_jp_shape_frame(b)?(theron_v1_startup_jp_shape_direct_frame(b)?4u:2u):sprite?5u:8u):glyph?(unsigned)((int)glyph_sp-0xdf):
        (b?theron_v1_selected_bitmap_stack_offset(b,s?s->jp:false):0);
    uint8_t lo=0,hi=0;
    if (low && (!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi))) return false;
    uint16_t threshold=draw ? theron_v1_selected_pixel_low_jp_threshold_caller(b) : 0;
    uint16_t caller=threshold?threshold:draw?(draw==1u?0x4b16u:theron_v1_selected_pixel_low_jp_direct_caller(b)):direct?0x4b8au:nested?theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001):alt?0x4b5eu:scene?0x4b1cu:wait?0x4904u:sprite?sprite:low?(uint16_t)(lo|((unsigned)hi<<8)):glyph?(eq(b,0x2001,0x42)?0xda42u:0xda3au):(b?theron_v1_selected_bitmap_caller(b,s?s->jp:false):0);
    static const uint8_t tables[]={0xff,0x7f,0x3f,0x1f,0x0f,0x07,0x03,0x01,
        0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe,0xff};
    if (!s || s->tag!=UINT32_C(0x53425031) || !b || !b->bound || !c ||
        (c->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
        (!wait && !glyph && !low && !draw && (b->mpr[6]!=0x6b || !theron_v1_selected_bitmap_frame(b,s->jp))) ||
        c->sp!=0xddu+shift ||
        !eq(b,(uint16_t)(0x21deu+shift),s->jp?0x5a:0xdd) || !eq(b,(uint16_t)(0x21dfu+shift),0xb9) ||
        !eq(b,0x2001,(uint8_t)caller) || !eq(b,0x2002,(uint8_t)(caller>>8))) return false;
    /* The two indexed tables and the entire instruction window are source
     * authenticated by the selected bitmap's Track 02 binding. */
    uint16_t table=s->jp?0xb991u:0xba14u, base=s->jp?0xb9cdu:0xba50u;
    const uint8_t code[]={
        0xa6,0xb1,0xbd,s->jp?0x91:0x14,s->jp?0xb9:0xba,0x85,0xa9,0x49,0xff,0x85,0xa8,
        0xa5,0xb1,0x18,0x65,0xad,0x3a,0xc9,0x08,0xb0,0x0c,0xaa,0xbd,
        s->jp?0x99:0x1c,s->jp?0xb9:0xba,0x25,0xa9,0x85,0xa9,0x49,0xff,0x85,0xa8,
        0x44,0x15,0x78,0x03,0x00,0x73,0xb4,0x20,0x02,0x00,0x02,0x00,0x03,0x02,
        0xe3,0x62,0x20,0x02,0x00,0x20,0x00,0x58,0x60};
    for (unsigned i=0;i<sizeof tables;i++) if (!eq(b,(uint16_t)(table+i),tables[i])) return false;
    for (unsigned i=0;i<sizeof code;i++) if (!eq(b,(uint16_t)(base+i),code[i])) return false;
    return true;
}
bool theron_v1_selected_bitmap_mask_step(const TheronV1SelectedBitmapSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cycles || !valid(s,b,cpu)) return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t base=s->jp?0xb9cdu:0xba50u;
    unsigned off=(uint16_t)(c.pc-base),n=0;
    uint8_t v;
    switch(off) {
    case 0: if (!rd(b,0x20b1,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
    case 2:
        if (c.x>=8 || !rd(b,(uint16_t)((s->jp?0xb991u:0xba14u)+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 5: case 9: case 27: case 31:
        if (!wr(b,(off==5 || off==27)?0x20a9:0x20a8,c.a)) return false;
        c.pc+=2; n=4; break;
    case 7: case 29: c.a^=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 11: if (!rd(b,0x20b1,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 13: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 14: {
        if (!rd(b,0x20ad,&v)) return false;
        unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|((~(c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
        c.a=r; nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 16: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 17: cmp(&c,c.a,8); c.pc+=2; n=2; break;
    case 19: if (c.p&1u) { c.pc=(uint16_t)(base+33u); n=4; }
             else { c.pc+=2; n=2; } break;
    case 21: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 22:
        if (c.x>=8 || !rd(b,(uint16_t)((s->jp?0xb999u:0xba1cu)+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 25:
        if (!rd(b,0x20a9,&v)) return false;
        c.a&=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 33: {
        uint16_t raw=(uint16_t)(c.pc+1u);
        if (!wr(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(raw>>8))) return false;
        --c.sp;
        if (!wr(b,(uint16_t)(0x2100u|c.sp),(uint8_t)raw)) return false;
        --c.sp; c.pc=(uint16_t)(base+56u); n=8; break;
    }
    case 35: c.p|=4u; ++c.pc; n=2; break; /* SEI */
    case 36: case 45: /* ST0, dedicated VDC register select */
        if (!b->storage.write_other ||
            !b->storage.write_other(b->storage.other_context,0x1fe000u,off==36?0:2))
            return false;
        c.pc+=2; n=4; break;
    case 54: c.p&=(uint8_t)~4u; ++c.pc; n=2; break; /* CLI */
    case 55: {
        uint8_t lo,hi;
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            (uint16_t)(lo|((uint16_t)hi<<8))!=(s->jp?0xb95au:0xb9ddu)) return false;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
bool theron_v1_selected_bitmap_transfer_begin(const TheronV1SelectedBitmapSource *s,
    TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,unsigned ratio)
{
    if (!t || t->active || (ratio!=3 && ratio!=12) || !valid(s,b,c) || !(c->p&4u))
        return false;
    uint16_t base=s->jp?0xb9cdu:0xba50u;
    unsigned len; uint16_t src;
    if (c->pc==(uint16_t)(base+38u)) { src=0x20b4; len=2; } /* TII */
    else if (c->pc==(uint16_t)(base+47u)) { src=0x2062; len=32; } /* TIA */
    else return false;
    uint8_t v;
    for (unsigned i=0;i<len;i++) if (!rd(b,(uint16_t)(src+i),&v)) return false;
    *t=(TheronV1NativeLoadedTia){.src=src,.len=len,.ratio=ratio,.left=17u*ratio,
        .cpu=*c,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
