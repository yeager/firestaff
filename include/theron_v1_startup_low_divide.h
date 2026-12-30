#ifndef THERON_V1_STARTUP_LOW_DIVIDE_H
#define THERON_V1_STARTUP_LOW_DIVIDE_H
#include "theron_v1_native_loaded_entry.h"

/* The low scene calls the same division instructions in bank $68.
 * The saved return and the complete enclosing far frames identify this
 * use independently of other copies at the same logical address. */
static inline bool ldiv_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool ldiv_eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return ldiv_read(b,a,&x) && x==v; }
static inline bool ldiv_word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{ return ldiv_eq(b,a,(uint8_t)v) && ldiv_eq(b,(uint16_t)(a+1u),(uint8_t)(v>>8)); }
static inline bool ldiv_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,bool jp)
{
    static const uint8_t jp_outer[]={0x78,0xd9,0x77,0x45,0xe8,0xda,0x77,0x45,
        0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    static const uint8_t us_outer[]={0,0xd9,0x7d,0x45,0xfb,0xda,0x7d,0x45,
        0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
    if (!b || !b->bound || sp!=0xe6u || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[3]!=0x6f || b->mpr[4]!=0x70 ||
        b->mpr[5]!=0x70 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
        !ldiv_word(b,0x21e7,jp?0xd9f0:0xda03) ||
        !ldiv_eq(b,jp?0xd9ee:0xda01,0x20) ||
        !ldiv_word(b,jp?0xd9ef:0xda02,jp?0x5abd:0x5abf)) return false;
    if (!jp && !ldiv_word(b,0x21e9,0xd98b) &&
        !ldiv_word(b,0x21e9,0xd9a1) && !ldiv_word(b,0x21e9,0xd9c9)) return false;
    bool second=jp && ldiv_word(b,0x21e9,0xd98e);
    bool third=jp && ldiv_word(b,0x21e9,0xd9b6);
    if ((second && !ldiv_word(b,0xd98d,0x3544)) ||
        (third && !ldiv_word(b,0xd9b5,0x0d44))) return false;
    const uint8_t *outer=jp?jp_outer:us_outer;
    for (unsigned i=jp && !second && !third?0u:2u;i<sizeof jp_outer;i++)
        if (!ldiv_eq(b,(uint16_t)(0x21e9u+i),outer[i])) return false;
    return true;
}
static inline void ldiv_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static inline void ldiv_cmp(TheronV1ColdCpu *c,uint8_t reg,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(reg>=v?1u:0u)); ldiv_nz(c,(uint8_t)(reg-v)); }
/* Return one original instruction at a time, including the zero-divisor
 * branch into the preceding TAX/TAY/RTS. No host division is substituted. */
static inline bool ldiv_us_extent_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    static const uint8_t frame[]={0x03,0xda,0x8b,0xd9,0x7d,0x45,0xfb,0xda,
        0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
    if (!b || !b->bound || sp!=0xe8u || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[3]!=0x74 || b->mpr[4]!=0x79 ||
        b->mpr[5]!=0x70 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
        !ldiv_eq(b,0xda01,0x20) || !ldiv_word(b,0xda02,0x5abf)) return false;
    for (unsigned i=0;i<sizeof frame;i++) {
        uint8_t v;
        if (!ldiv_read(b,(uint16_t)(0x21e9u+i),&v) ||
            (i==2u ? (v!=0x8bu && v!=0xa1u && v!=0xc9u) : v!=frame[i])) return false;
    }
    return true;
}
static inline bool ldiv_step_qualified(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool extent)
{
    static const uint8_t code[]={
        0xaa,0xa8,0x60,
        0xa5,0x11,0x05,0x12,0xf0,0xf7,0x64,0x13,0xa2,0x10,0x86,0xc4,
        0xa6,0x0f,0xa4,0x10,0xc4,0x12,0x90,0x11,0xd0,0x04,0xe4,0x11,
        0x90,0x0b,0xe6,0xc4,0x06,0x11,0x26,0x12,0x38,0x26,0x13,0x80,0xeb,
        0x06,0x0d,0x26,0x0e,0x8a,0x2a,0xaa,0x98,0x2a,0xa8,0xc4,0x12,
        0x90,0x11,0xd0,0x04,0xe4,0x11,0x90,0x0b,0x8a,0x38,0xe5,0x11,
        0xaa,0x98,0xe5,0x12,0xa8,0xe6,0x0d,0xc6,0xc4,0xd0,0xdd,
        0x8a,0x25,0x13,0xa4,0x0e,0xa6,0x0d,0x60
    };
    uint16_t base=jp?0x5abdu:0x5abfu;
    unsigned off=cpu?(uint16_t)(cpu->pc-(base-3u)):0xffffu;
    if (!cpu || !cycles || (cpu->p&0x28u) || off>=sizeof code ||
        !(extent ? (!jp && ldiv_us_extent_frame(b,cpu->sp)) : ldiv_frame(b,cpu->sp,jp))) return false;
    /* The switch lists instruction boundaries and lengths in the original. */
    unsigned len=2;
    switch(off) {
    case 0: case 1: case 2:
    case 3+32: case 3+41: case 3+42: case 3+43: case 3+44:
    case 3+45: case 3+46: case 3+57: case 3+58: case 3+61:
    case 3+62: case 3+65: case 3+72: case 3+79: len=1; break;
    case 3+0: case 3+2: case 3+4: case 3+6: case 3+8: case 3+10:
    case 3+12: case 3+14: case 3+16: case 3+18: case 3+20:
    case 3+22: case 3+24: case 3+26: case 3+28: case 3+30:
    case 3+33: case 3+35: case 3+37: case 3+39: case 3+47:
    case 3+49: case 3+51: case 3+53: case 3+55: case 3+59:
    case 3+63: case 3+66: case 3+68: case 3+70: case 3+73:
    case 3+75: case 3+77: break;
    default: return false;
    }
    for (unsigned i=0;i<len;i++)
        if (!ldiv_eq(b,(uint16_t)(cpu->pc+i),code[off+i])) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v=0,lo=0,hi=0;
    unsigned n=2;
    int o=(int)off-3;
    uint16_t a=len==2u ? (uint16_t)(0x2000u|code[off+1u]) : 0;
#define R(addr,dst) do { if (!ldiv_read(b,(addr),&(dst))) return false; } while (0)
#define W(addr,val) do { if (!theron_v1_scene_cold_bus_write(b,(addr),(val))) return false; } while (0)
    c.pc=(uint16_t)(c.pc+len);
    switch(o) {
    case -3: c.x=c.a; ldiv_nz(&c,c.x); break;
    case -2: c.y=c.a; ldiv_nz(&c,c.y); break;
    case -1: case 79:
        R((uint16_t)(0x2100u|++c.sp),lo);
        R((uint16_t)(0x2100u|++c.sp),hi);
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    case 0: R(0x2011,c.a); ldiv_nz(&c,c.a); n=4; break;
    case 2: R(0x2012,v); c.a|=v; ldiv_nz(&c,c.a); n=4; break;
    case 4: case 18: case 20: case 24: case 35: case 49: case 51:
    case 55: case 70: {
        bool take=o==35 || (o==4 ? !!(c.p&2u) :
            (o==18 || o==24 || o==49 || o==55) ? !(c.p&1u) :
            o==20 || o==51 ? !(c.p&2u) : !(c.p&2u));
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)code[off+1u]);
        n=take?4:2; break;
    }
    case 6: W(0x2013,0); n=4; break;
    case 8: c.x=0x10; ldiv_nz(&c,c.x); break;
    case 10: W(0x20c4,c.x); n=4; break;
    case 12: case 77: R(a,c.x); ldiv_nz(&c,c.x); n=4; break;
    case 14: case 75: R(a,c.y); ldiv_nz(&c,c.y); n=4; break;
    case 16: case 47: R(0x2012,v); ldiv_cmp(&c,c.y,v); n=4; break;
    case 22: case 53: R(0x2011,v); ldiv_cmp(&c,c.x,v); n=4; break;
    case 26: case 66: {
        R(a,v); ++v; W(a,v); ldiv_nz(&c,v); n=6; break;
    }
    case 68: R(a,v); --v; W(a,v); ldiv_nz(&c,v); n=6; break;
    case 28: case 30: case 33: case 37: case 39: {
        R(a,v); uint8_t carry=c.p&1u;
        bool rot=o==30 || o==33 || o==39;
        c.p=(uint8_t)((c.p&~1u)|(v>>7));
        v=(uint8_t)((v<<1)|(rot?carry:0u)); W(a,v); ldiv_nz(&c,v); n=6; break;
    }
    case 32: case 58: c.p|=1u; break;
    case 41: case 57: c.a=c.x; ldiv_nz(&c,c.a); break;
    case 42: case 45: {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|carry); ldiv_nz(&c,c.a); break;
    }
    case 43: case 61: c.x=c.a; ldiv_nz(&c,c.x); break;
    case 44: case 62: c.a=c.y; ldiv_nz(&c,c.a); break;
    case 46: case 65: c.y=c.a; ldiv_nz(&c,c.y); break;
    case 59: case 63: {
        R(a,v); unsigned borrow=(c.p&1u)?0u:1u;
        uint8_t old=c.a,result=(uint8_t)(old-v-borrow);
        c.p=(uint8_t)((c.p&~0x41u)|((unsigned)old>=(unsigned)v+borrow?1u:0u)|
            (((old^v)&(old^result)&0x80u)?0x40u:0u));
        c.a=result; ldiv_nz(&c,c.a); n=4; break;
    }
    case 72: c.a=c.x; ldiv_nz(&c,c.a); break;
    case 73: R(a,v); c.a&=v; ldiv_nz(&c,c.a); n=4; break;
    default: return false;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_low_divide_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{ return ldiv_step_qualified(b,cpu,cycles,jp,false); }
static inline bool theron_v1_us_extent_divide_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{ return ldiv_step_qualified(b,cpu,cycles,false,true); }
#endif
