#include "theron_v1_startup_cf3a.h"
#include "theron_v1_selected_source_match.h"
#include "theron_v1_selected_bitmap_tail.h"
#include "theron_v1_selected_pixel.h"
#include <string.h>
#include "theron_v1_startup_low_us_wait_scan.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static bool raw(TheronV1SceneColdMappedBus *b,uint8_t sp,uint16_t v)
{ return eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),(uint8_t)v) &&
    eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),(uint8_t)(v>>8)); }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void add(TheronV1ColdCpu *c,uint8_t v,bool sub)
{
    uint8_t a=c->a,operand=sub?(uint8_t)~v:v;
    unsigned sum=(unsigned)a+operand+(c->p&1u); c->a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(a^operand)&(a^c->a)&0x80u)?0x40u:0u)); nz(c,c->a);
}
static uint16_t delta(bool jp) { return jp?0u:0x83u; }
/* $59A3 restores $01/$02 after saving the dispatch target in $03/$04.
 * The original draw pointer is no longer available after STA $01. */
static unsigned draw_shift(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    unsigned shift=theron_v1_selected_pixel_low_jp_draw_shift(b);
    if (shift || !b || !c || c->pc<0x59a3u || c->pc>0x59b6u ||
        b->mpr[5]!=0x70u) return shift;
    static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
        0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    if (b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[7]!=0 ||
        !eq(b,0x21e6,0x21) || !eq(b,0x21e7,0x46) || !eq(b,0x21e8,0x6a) ||
        !eq(b,0x21e9,0x47) || !eq(b,0x21ea,0xc6) ||
        !eq(b,0x21eb,0xad) || !eq(b,0x21ec,0xc6) ||
        !eq(b,0x21ed,0xac) || !eq(b,0x21ee,0xdb)) return 0;
    for (unsigned i=0;i<sizeof outer;i++) if (!eq(b,(uint16_t)(0x21ef+i),outer[i])) return 0;
    /* The $4BFF inline root becomes $4CFF after INC $02.
     * The saved pointer is $0000 on this frame. */
    if (b->mpr[3]==0x6d && b->mpr[6]==0x69 &&
        theron_v1_selected_pixel_low_jp_scene_outer(b) &&
        eq(b,0x21e1,0x00) && eq(b,0x21e2,0x00) && eq(b,0x21e3,0xff) &&
        eq(b,0x4bfd,0x20) && eq(b,0x4bfe,0xa8) && eq(b,0x4bff,0x48)) {
        uint8_t expected_sp=c->pc<=0x59b0u?0xe0:
            (c->pc==0x59b1u || c->pc==0x59b3u)?0xe1:0xe2;
        bool instruction=c->pc==0x59a3u || c->pc==0x59a4u || c->pc==0x59a6u ||
            c->pc==0x59a8u || c->pc==0x59aau || c->pc==0x59acu || c->pc==0x59aeu ||
            c->pc==0x59b0u || c->pc==0x59b1u || c->pc==0x59b3u ||
            c->pc==0x59b4u || c->pc==0x59b6u;
        bool pointer=c->pc<0x59acu ? eq(b,0x2001,0xff) && eq(b,0x2002,0x4b) :
            c->pc<0x59b3u ? eq(b,0x2001,0xff) && eq(b,0x2002,0x4c) :
            c->pc<0x59b6u ? eq(b,0x2001,0x00) && eq(b,0x2002,0x4c) :
            eq(b,0x2001,0x00) && eq(b,0x2002,0x00);
        if (instruction && c->sp==expected_sp && pointer &&
            (c->pc<0x59a8u || eq(b,0x2003,0x05)) &&
            (c->pc<0x59b0u || eq(b,0x2004,0x4c))) return 1;
    }
    if (c->pc<0x59b3u) return 0;
    /* $59A3 has saved the dispatch target in $03/$04. */
    if (b->mpr[3]==0x6d && b->mpr[6]==0x69 &&
        theron_v1_selected_pixel_low_jp_scene_outer(b) &&
        c->sp==(c->pc==0x59b3u?0xe1u:0xe2u)) {
        static const uint16_t roots[]={0x4bf7,0x4c50,0x4bff,0x4c18,0x4c2c,0x4c34};
        for (unsigned i=0;i<sizeof roots/sizeof roots[0];i++) {
            uint16_t root=roots[i], target=(uint16_t)(root+6u);
            if (eq(b,0x2003,(uint8_t)target) && eq(b,0x2004,(uint8_t)(target>>8)) &&
                eq(b,(uint16_t)(root-2u),0x20) && eq(b,(uint16_t)(root-1u),0xa8) &&
                eq(b,root,0x48)) return 1;
        }
    }
    if (c->sp==(c->pc==0x59b3u?0xe1u:0xe2u) && eq(b,0x21e3,0x2a) && eq(b,0x21e4,0x4b) &&
        eq(b,0x2003,0x1c) && eq(b,0x2004,0x4b)) return 1;
    if (c->sp==(c->pc==0x59b3u?0xe4u:0xe5u) &&
        eq(b,0x2003,0x8a) && eq(b,0x2004,0x4b) &&
        eq(b,0x4b82,0x20) && eq(b,0x4b83,0xa8) && eq(b,0x4b84,0x48))
        return 4;
    if (c->sp==(c->pc==0x59b3u?0xe3u:0xe4u) && eq(b,0x2003,0x5e) && eq(b,0x2004,0x4b)) return 3;
    return 0;
}

/* Resolve the inline descriptor before or after $59A3 restores it.
 * Call only after draw_shift has authenticated the corresponding frame. */
static uint16_t draw_caller(TheronV1SceneColdMappedBus *b,unsigned draw,
    const TheronV1ColdCpu *c)
{
    uint16_t threshold=theron_v1_selected_pixel_low_jp_threshold_caller(b);
    if (threshold) return threshold;
    if (draw==1u && c && c->pc>=0x59acu && c->pc<=0x59b6u &&
        eq(b,0x2003,0x05)) return 0x4bffu;
    if (draw==1u && c && c->pc>=0x59b3u && c->pc<=0x59b6u) {
        static const uint16_t roots[]={0x4bf7,0x4c50,0x4bff,0x4c18,0x4c2c,0x4c34};
        for (unsigned i=0;i<sizeof roots/sizeof roots[0];i++) {
            uint16_t target=(uint16_t)(roots[i]+6u);
            if (eq(b,0x2003,(uint8_t)target) && eq(b,0x2004,(uint8_t)(target>>8)))
                return roots[i];
        }
    }
    if(draw==4u) return 0x4b84u;
    if(draw==3u && c && c->pc>=0x59b3u && c->pc<=0x59b6u &&
       eq(b,0x2003,0x8a) && eq(b,0x2004,0x4b)) return 0x4b84u;
    return draw==1u?0x4b16u:theron_v1_selected_pixel_low_jp_direct_caller(b);
}

static bool valid(const TheronV1SelectedBitmapSource *s,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    if (!s || s->tag!=UINT32_C(0x53425031) || !b || !b->bound || !c ||
        (c->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68) return false;
    /* After TAM restores $71, the bitmap code is no longer mapped. */
    if (b->mpr[5]==0x71u && c->pc==0xda4bu && s->jp) {
        uint8_t anchor;
        return theron_v1_selected_bitmap_glyph_frame(b,true,&anchor) && (anchor==0xdbu || anchor==0xcau);
    }
    if (b->mpr[5]!=0x70u) return false;
    uint8_t glyph_sp;
    unsigned draw=s->jp ? draw_shift(b,c) : 0u;
    if (!draw && !(s->jp ? (theron_v1_startup_4e2c_pixel_frame(b) || theron_v1_startup_jp_shape_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) : theron_v1_startup_4e44_pixel_frame(b)) &&
        !theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp) &&
        !(!s->jp && lub_wait_scan_frame(b,c)) &&
        (b->mpr[6]!=0x6b || !theron_v1_selected_bitmap_frame(b,s->jp))) return false;
    const uint8_t code[]={0xa5,0xad,0x18,0x65,0xb1,0x38,0xe9,0x08,0x90,0x0b,
        0xf0,0x09,0x85,0xad,0x64,0xb1,0x20,s->jp?0xb7:0x3a,s->jp?0xb8:0xb9,
        0x80,0xe9,0xa5,0xb8,0x18,0x65,0xba,0x38,0xe9,0x08,0x90,0x0b,
        0xf0,0x09,0x85,0xb8,0x64,0xba,0x20,s->jp?0xa9:0x2c,s->jp?0xb8:0xb9,
        0x80,0xc3,0x73,s->jp?0x2c:0x09,0x2f,0xa7,0x20,0x15,0x00,0xa9,0x06,
        0x4c,s->jp?0xa3:0xa5,0x59};
    static const uint8_t helper[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,
        0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
    uint16_t base=s->jp?0xb95b:0xb9de, hp=s->jp?0x59a3:0x59a5;
    if (!selected_source_matches(b,base,code,sizeof code) ||
        !selected_source_matches(b,hp,helper,sizeof helper)) return false;
    return true;
}
bool theron_v1_selected_bitmap_tail_owns(const TheronV1SelectedBitmapSource *s,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    if (!s || !b || !c) return false;
    uint16_t d=delta(s->jp),q=(uint16_t)(c->pc-d), hp=s->jp?0x59a3:0x59a5;
    /* The inline zero-size exit lands on the child RTS, with the
     * selected far trampoline still at the top of the stack. */
    bool wait=!s->jp && b->mpr[6]==0x69u && lub_wait_scan_frame(b,c);
    uint8_t glyph_sp=0;
    bool glyph=theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp);
    bool low=(s->jp ? (theron_v1_startup_4e2c_pixel_frame(b) || theron_v1_startup_jp_shape_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) : theron_v1_startup_4e44_pixel_frame(b));
    uint16_t sprite=low?(s->jp?theron_v1_startup_jp_c100_bitmap_caller(b):
        theron_v1_startup_us_c100_bitmap_caller(b)):0;
    unsigned draw=s->jp ? draw_shift(b,c) : 0u;
    unsigned shift=draw?draw:wait?7u:(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?7u:low?(theron_v1_startup_4e44_outline_pixel_frame(b)?theron_v1_startup_4e44_outline_shift(b):theron_v1_startup_jp_shape_frame(b)?(theron_v1_startup_jp_shape_direct_frame(b)?4u:2u):sprite?5u:8u):glyph?(unsigned)((int)glyph_sp-0xdf):
        theron_v1_selected_bitmap_stack_offset(b,s->jp);
    if (glyph && c->pc==(uint16_t)0xda40u) return false;
    if (glyph && (glyph_sp==0xe8u || glyph_sp==0xdbu || glyph_sp==0xcau) &&
        (c->pc==0xda48u || c->pc==0xda49u || c->pc==0xda4bu) &&
        ((eq(b,0x2001,0x42) && eq(b,0x2002,0xda)) ||
         (eq(b,0x2003,0x48) && eq(b,0x2004,0xda))) &&
        eq(b,0xda48,0x68) && eq(b,0xda49,0x53) &&
        eq(b,0xda4a,0x20) && eq(b,0xda4b,0x60)) {
        uint8_t expected=(uint8_t)(glyph_sp+(c->pc==0xda48u?2u:3u));
        return c->sp==expected && (c->pc==0xda48u ?
            eq(b,(uint16_t)(0x2100u|(uint8_t)(glyph_sp+3u)),(glyph_sp==0xdbu || glyph_sp==0xcau)?0x71:0x70) :
            raw(b,c->sp,0x4621u));
    }
    if (glyph && q>=0xb946u && q<=0xb959u) return c->sp==glyph_sp;
    if (theron_v1_selected_bitmap_second_frame(b,s->jp) &&
        c->pc==(uint16_t)((s->jp?0xc871u:0xc87fu)+6u)) return false;
    if (low && s->jp && (c->pc==0x4e47u || c->pc==0x4e55u)) return false;
    if ((draw==4u && c->pc==0x4b8au) ||
        c->pc==(uint16_t)(theron_v1_selected_bitmap_caller(b,s->jp)+6u))
        return c->sp==0xe1u+shift && raw(b,c->sp,(shift && draw!=4u)?
            theron_v1_selected_bitmap_ground_return(b,s->jp):(s->jp?0x4621u:0x4627u));
    if (q>=0xb95bu && q<=0xb98eu) return c->sp==0xdfu+shift;
    if (c->pc>=hp && c->pc<=hp+19u) return !low || s->jp || theron_v1_startup_4e44_outline_pixel_frame(b);
    if (glyph && q>=0xb8a9u && q<=0xb8c2u &&
        c->sp==(uint8_t)(glyph_sp-4u))
        return (raw(b,c->sp,0xb8f4u) || raw(b,c->sp,0xb908u)) &&
            eq(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+3u)),0x47) &&
            eq(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+4u)),0xb9);
    if (glyph && q>=0xb8dfu && q<=0xb91fu && c->sp==(uint8_t)(glyph_sp-2u))
        return raw(b,c->sp,0xb947u);
    if (q>=0xb8a9u && q<=0xb8c2u && c->sp==0xddu+shift)
        return raw(b,c->sp,(uint16_t)(0xb96du+d)) ||
            raw(b,c->sp,(uint16_t)(0xb982u+d));
    return false;
}
bool theron_v1_selected_bitmap_tail_step(const TheronV1SelectedRectAddressSource *r,
    const TheronV1SelectedBitmapSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cycles || !valid(s,b,cpu) || !theron_v1_selected_bitmap_tail_owns(s,b,cpu))
        return false;
    TheronV1ColdCpu c=*cpu; uint16_t d=delta(s->jp),q=(uint16_t)(c.pc-d);
    if (c.pc==0xda48u || c.pc==0xda49u || c.pc==0xda4bu) {
        uint8_t lo,hi;
        if(c.pc==0xda48u) {
            if(!pop(b,&c,&c.a) || (c.a!=0x70u && c.a!=0x71u)) return false;
            nz(&c,c.a); ++c.pc; *cycles=4;
        } else if(c.pc==0xda49u) {
            uint8_t anchor=0;
            if(!theron_v1_selected_bitmap_glyph_frame(b,s->jp,&anchor) ||
               c.a!=((anchor==0xdbu || anchor==0xcau)?0x71u:0x70u) ||
               !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
            c.pc+=2; *cycles=5;
        } else {
            if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0x4621u)
                return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); *cycles=7;
        }
        *cpu=c; return true;
    }
    uint16_t hp=s->jp?0x59a3:0x59a5;
    if ((q>=0xb8a9u && q<=0xb8c2u) ||
        (q>=0xb8dfu && q<=0xb91fu))
        return theron_v1_selected_rect_address_step(r,b,cpu,cycles);
    bool wait=!s->jp && b->mpr[6]==0x69u && lub_wait_scan_frame(b,cpu);
    uint8_t glyph_sp=0;
    bool glyph=theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp);
    bool low=(s->jp ? (theron_v1_startup_4e2c_pixel_frame(b) || theron_v1_startup_jp_shape_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) : theron_v1_startup_4e44_pixel_frame(b));
    uint16_t sprite=low?(s->jp?theron_v1_startup_jp_c100_bitmap_caller(b):
        theron_v1_startup_us_c100_bitmap_caller(b)):0;
    unsigned draw=s->jp ? draw_shift(b,cpu) : 0u;
    unsigned shift=draw?draw:wait?7u:(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?7u:low?(theron_v1_startup_4e44_outline_pixel_frame(b)?theron_v1_startup_4e44_outline_shift(b):theron_v1_startup_jp_shape_frame(b)?(theron_v1_startup_jp_shape_direct_frame(b)?4u:2u):sprite?5u:8u):glyph?(unsigned)((int)glyph_sp-0xdf):
        theron_v1_selected_bitmap_stack_offset(b,s->jp);
    uint16_t caller=draw?draw_caller(b,draw,cpu):wait?0x4904u:(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?0x48feu:theron_v1_startup_4e44_outline_pixel_frame(b)?(eq(b,0x2001,0x0d) || eq(b,0x2003,0x13) ? 0x4f0du : eq(b,0x2001,0x3a) || eq(b,0x2003,0x40) ? 0x4f3au:0x4f32u):sprite?sprite:glyph?(eq(b,0x2001,0x42)?0xda42u:0xda3au):low?(s->jp?(theron_v1_startup_jp_shape_frame(b)?(eq(b,0x2001,0x08)?0x4f08u:eq(b,0x2001,0x2d)?0x4f2du:0x4f35u):(eq(b,0x2001,0x41)?0x4e41u:0x4e4fu)):(eq(b,0x2001,0x46)?0x4e46u:0x4e54u)):theron_v1_selected_bitmap_caller(b,s->jp);
    unsigned n=0; uint8_t v,lo,hi;
    if (glyph && q>=0xb946u && q<=0xb959u) {
        /* $B952 is a timed TII. The caller must start it separately. */
        if(q==0xb952u) return false;
        return theron_v1_selected_rect_address_step(r,b,cpu,cycles);
    }
    if (c.pc==(uint16_t)(caller+6u)) {
        uint16_t pc=c.pc;
        if (c.sp!=0xe1u+shift || (!shift && !eq(b,(uint16_t)(pc-1u),0x28u)) || !eq(b,pc,0x60u) ||
            !raw(b,c.sp,(shift && draw!=4u)?theron_v1_selected_bitmap_ground_return(b,s->jp):(s->jp?0x4621u:0x4627u)) ||
            !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
        *cpu=c; *cycles=7; return true;
    }
    if (c.pc>=hp && c.pc<=hp+19u) {
        unsigned off=c.pc-hp;
        uint8_t sp=off==14u || off==16u ? 0xe0u+shift :
            off==17u || off==19u ? 0xe1u+shift : 0xdfu+shift;
        if (c.sp!=sp) return false;
        switch (off) {
        case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 1: if (!rd(b,0x2001,&v)) return false; add(&c,v,false); c.pc+=2; n=4; break;
        case 3: if (!wr(b,0x2003,c.a)) return false; c.pc+=2; n=4; break;
        case 5: if (!(c.p&1u)) { c.pc+=4; n=4; } else { c.pc+=2; n=2; } break;
        case 7:
            if (!rd(b,0x2002,&v)) return false;
            ++v; if (!wr(b,0x2002,v)) return false; nz(&c,v); c.pc+=2; n=6; break;
        case 9: if (!rd(b,0x2002,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
        case 11: if (!wr(b,0x2004,c.a)) return false; c.pc+=2; n=4; break;
        case 13: case 16: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
        case 14: case 17:
            if (!wr(b,off==14u?0x2001:0x2002,c.a)) return false;
            c.pc+=2; n=4; break;
        case 19: {
            if (!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi)) return false;
            uint16_t target=(uint16_t)(lo|((unsigned)hi<<8));
            /* The helper has already restored $01/$02. Its saved jump
             * pointer identifies which glyph JSR supplied the return. */
            if (glyph && s->jp) {
                if ((target!=0xda40u && target!=0xda48u) ||
                    !eq(b,(uint16_t)(target-8u),0x20u) ||
                    !eq(b,(uint16_t)(target-7u),0x20u) ||
                    !eq(b,(uint16_t)(target-6u),0xb9u)) return false;
            } else if (draw) {
                if (target!=(uint16_t)(caller+6u)) return false;
            } else if (wait) {
                if (target!=0x490au) return false;
            } else if (theron_v1_startup_4e44_outline_pixel_frame(b)) {
                if (target!=0x4f38u && target!=0x4f40u && target!=0x4f13u) return false;
            } else if (low && s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b)) {
                if (target!=0x4904u) return false;
            } else if (low && s->jp && theron_v1_startup_jp_shape_frame(b)) {
                if (target!=0x4f33u && target!=0x4f3bu && target!=0x4f0eu) return false;
            } else if (low && s->jp) {
                if (target!=0x4e47u && target!=0x4e55u) return false;
            } else if (target!=(uint16_t)(caller+6u)) return false;
            c.pc=target; n=7; break;
        }
        default: return false;
        }
    } else {
        if (!eq(b,0x2001,(uint8_t)caller) || !eq(b,0x2002,(uint8_t)(caller>>8))) return false;
        unsigned off=(uint16_t)(q-0xb95bu);
        switch (off) {
        case 0: case 21:
            if (!rd(b,off?0x20b8:0x20ad,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: case 23: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: case 24:
            if (!rd(b,off==3?0x20b1:0x20ba,&v)) return false;
            add(&c,v,false); c.pc+=2; n=4; break;
        case 5: case 26: c.p|=1u; ++c.pc; n=2; break;
        case 6: case 27: add(&c,8,true); c.pc+=2; n=2; break;
        case 8: case 29:
            if (!(c.p&1u)) { c.pc=(uint16_t)(0xb970u+d+(off==29?0x15u:0)); n=4; }
            else { c.pc+=2; n=2; } break;
        case 10: case 31:
            if (c.p&2u) { c.pc=(uint16_t)(0xb970u+d+(off==31?0x15u:0)); n=4; }
            else { c.pc+=2; n=2; } break;
        case 12: case 33:
            if (!wr(b,off==12?0x20ad:0x20b8,c.a)) return false;
            c.pc+=2; n=4; break;
        case 14: case 35:
            if (!wr(b,off==14?0x20b1:0x20ba,0)) return false;
            c.pc+=2; n=4; break;
        case 16: case 37: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!wr(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8))) return false;
            --c.sp;
            if (!wr(b,(uint16_t)(0x2100u|c.sp),(uint8_t)ret)) return false;
            --c.sp; c.pc=(uint16_t)((off==16?0xb8b7u:0xb8a9u)+d); n=7; break;
        }
        case 19: c.pc=(uint16_t)(0xb959u+d); n=4; break;
        case 37+3: c.pc=(uint16_t)(0xb948u+d); n=4; break;
        case 49: c.a=6; nz(&c,c.a); c.pc+=2; n=2; break;
        case 51: c.pc=hp; n=4; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}
bool theron_v1_selected_bitmap_zero_begin(const TheronV1SelectedBitmapSource *s,
    TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,unsigned ratio)
{
    uint8_t glyph_sp=0;
    bool glyph=s && theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp);
    bool low=s && (s->jp ? (theron_v1_startup_4e2c_pixel_frame(b) || theron_v1_startup_jp_shape_frame(b) || theron_v1_startup_low_jp_48_bitmap_frame(b)) : theron_v1_startup_4e44_pixel_frame(b));
    uint16_t sprite=low?(s->jp?theron_v1_startup_jp_c100_bitmap_caller(b):
        theron_v1_startup_us_c100_bitmap_caller(b)):0;
    unsigned draw=s && s->jp ? theron_v1_selected_pixel_low_jp_draw_shift(b) : 0u;
    uint16_t caller=draw?draw_caller(b,draw,c):(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?0x48feu:theron_v1_startup_4e44_outline_pixel_frame(b)?(eq(b,0x2001,0x0d) || eq(b,0x2003,0x13) ? 0x4f0du : eq(b,0x2001,0x3a) || eq(b,0x2003,0x40) ? 0x4f3au:0x4f32u):sprite?sprite:glyph?(eq(b,0x2001,0x42)?0xda42u:0xda3au):low?(s->jp?(theron_v1_startup_jp_shape_frame(b)?(eq(b,0x2001,0x08)?0x4f08u:eq(b,0x2001,0x2d)?0x4f2du:0x4f35u):(eq(b,0x2001,0x41)?0x4e41u:0x4e4fu)):(eq(b,0x2001,0x46)?0x4e46u:0x4e54u)):(b?theron_v1_selected_bitmap_caller(b,s?s->jp:false):0);
    unsigned shift=draw?draw:(s->jp && theron_v1_startup_low_jp_48_bitmap_frame(b))?7u:low?(theron_v1_startup_4e44_outline_pixel_frame(b)?theron_v1_startup_4e44_outline_shift(b):theron_v1_startup_jp_shape_frame(b)?(theron_v1_startup_jp_shape_direct_frame(b)?4u:2u):sprite?5u:8u):glyph?(unsigned)((int)glyph_sp-0xdf):
        (b?theron_v1_selected_bitmap_stack_offset(b,s?s->jp:false):0);
    if (!t || t->active || (ratio!=3 && ratio!=12) || !valid(s,b,c) ||
        c->sp!=0xdfu+shift || c->pc!=(s->jp?0xb985u:0xba08u) ||
        !eq(b,0x2001,(uint8_t)caller) || !eq(b,0x2002,(uint8_t)(caller>>8))) return false;
    uint16_t src=s->jp?0x2f2c:0x2f09; uint8_t v;
    for (unsigned i=0;i<21;i++)
        if (!rd(b,(uint16_t)(src+i),&v)) return false;
    *t=(TheronV1NativeLoadedTia){.src=src,.dst=0x20a7,.mode=2u,
        .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}

/* The glyph's two-byte RAM copy is interrupt-atomic and clocked by the
 * same device scheduler as the zero-size copy. */
bool theron_v1_selected_bitmap_glyph_tii_begin(
    const TheronV1SelectedBitmapSource *s,TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
    uint8_t sp, code[7]; uint16_t src,dst;
    if (!t || t->active || (ratio!=3 && ratio!=12) || !valid(s,b,c) ||
        !theron_v1_selected_bitmap_glyph_frame(b,s->jp,&sp) ||
        !eq(b,0x2002,0xda) ||
        !(eq(b,0x2001,0x3a) || (eq(b,0x2001,0x42) &&
          eq(b,0xda40,0x20) && eq(b,0xda41,0x20) && eq(b,0xda42,0xb9)))) return false;
    switch(c->pc) {
    case 0xb952:
        if(c->sp!=sp) return false;
        src=0x20aa; dst=0x20b4; break;
    case 0xb8f8:
        if(c->sp!=(uint8_t)(sp-2u) || !raw(b,c->sp,0xb947)) return false;
        src=0x20aa; dst=0x20b4; break;
    case 0xb90c:
        if(c->sp!=(uint8_t)(sp-2u) || !raw(b,c->sp,0xb947)) return false;
        src=0x20b4; dst=0x20aa; break;
    default: return false;
    }
    const uint8_t expected[]={0x73,(uint8_t)src,(uint8_t)(src>>8),
        (uint8_t)dst,(uint8_t)(dst>>8),2,0};
    for(unsigned i=0;i<sizeof code;i++)
        if(!rd(b,(uint16_t)(c->pc+i),&code[i]) || code[i]!=expected[i]) return false;
    *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,
        .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
