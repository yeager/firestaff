#include "theron_v1_native_irq_scroll.h"
#include "theron_v1_native_boot_pointer.h"
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c->sp),v); }
static bool bytes(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n)
{
    uint8_t v;
    for (unsigned i=0;i<n;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
bool theron_v1_native_irq_scroll_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0x0a,0x57};
    static const uint8_t code[]={0xad,0xdb,0x58,0xf0,0x0a,0x3a,0x3a,0xf0,
        0x43,0x3a,0xd0,0x03,0x4c,0xc2,0x57,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0)
        return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x49cfu+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x570au+i),&v) || v!=code[i]) return false;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
        lo!=0xd1 || hi!=0x49) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x570a:
        if (!rd(b,0x58db,&c.a)) return false;
        nz(&c,c.a); c.pc=0x570d; n=5; break;
    case 0x570d: case 0x5711: case 0x5714: {
        bool take=c.pc==0x5714 ? !(c.p&2u) : (c.p&2u)!=0;
        uint16_t target=c.pc==0x570d ? 0x5719 : c.pc==0x5711 ? 0x5756 : 0x5719;
        c.pc=take ? target : (uint16_t)(c.pc+2u); n=take ? 4 : 2; break;
    }
    case 0x570f: case 0x5710: case 0x5713:
        --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5716: c.pc=0x57c2; n=4; break;
    case 0x5719:
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x49d2; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $5732 requests eight VBlank transfers. The foreground polls the live
 * counter; $5756 runs under the separate $49CF IRQ call frame. */
bool theron_v1_native_vdc_wait_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t foreground[]={
        0xa9,0x08,0x8d,0xdd,0x58,0xa9,0x09,0x8d,0x98,0x57,
        0x8d,0x1e,0x57,0x9c,0xc7,0x27,0xa9,0x82,0x8d,0xdb,
        0x58,0xad,0xdd,0x58,0xd0,0xfb,0x60};
    static const uint8_t service[]={
        0x9c,0xc7,0x27,0xad,0xdc,0x58,0x3a,0x8d,0xdc,0x58,
        0xf0,0x23,0xad,0xde,0x58,0x85,0x42,0xad,0xdf,0x58,
        0x85,0x43,0x20,0x23,0x58,0xa9,0x80,0x18,0x65,0x42,
        0x85,0x42,0x90,0x02,0xe6,0x43,0xa5,0x42,0x8d,0xde,0x58,
        0xa5,0x43,0x8d,0xdf,0x58,0x60};
    static const uint8_t finish[]={
        0xa9,0xe0,0x8d,0xde,0x58,0xa9,0x58,0x8d,0xdf,0x58,
        0xad,0xdb,0x58,0x09,0x40,0x8d,0xdb,0x58,0xa9,0x09,
        0x8d,0xdc,0x58,0xce,0xdd,0x58,0xd0,0x03,0x9c,0xdb,0x58,0x60};
    static const uint8_t caller[]={0x20,0x0a,0x57};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 ||
        b->mpr[7]!=0 || b->mpr[4]!=(uint8_t)(b->mpr[3]+1u) ||
        b->mpr[5]!=(uint8_t)(b->mpr[3]+2u) ||
        b->mpr[6]!=(uint8_t)(b->mpr[3]+3u)) return false;
    bool fg=cpu->pc>=0x5732u && cpu->pc<=0x574cu;
    bool irq=cpu->pc>=0x5756u && cpu->pc<=0x57a4u;
    if (!fg && !irq) return false;
    if (fg) {
        /* The two bytes after $42BC/$429C are the saved $1D/$1C
         * stream pointer, not a return address. The stage-root walker
         * validates the genuine frames beyond that variable pointer. */
        static const uint8_t stack[]={0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,
            0xd1,0x44,0xbc,0x42,0x9c,0x42};
        uint8_t v;
        if (b->mpr[3]!=0x68) return false;
        for (unsigned i=0;i<sizeof stack;i++)
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+i+1u)),&v) ||
                v!=stack[i]) return false;
        if (!theron_v1_native_stage_root_frame(b,cpu->sp,15)) return false;
    } else {
        if (!frame(b,cpu->sp,0,0x49d1) ||
            !bytes(b,0x49cf,caller,sizeof caller)) return false;
    }
    if (!bytes(b,0x5732,foreground,sizeof foreground) ||
        (irq && !bytes(b,0x5756,service,sizeof service)) ||
        (cpu->pc>=0x5785u && !bytes(b,0x5785,finish,sizeof finish))) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch(c.pc) {
    case 0x5732: case 0x5737: case 0x5742:
        c.a=c.pc==0x5732 ? 8u : c.pc==0x5737 ? 9u : 0x82u;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5734: case 0x5739: case 0x573c: case 0x5744: {
        uint16_t a=c.pc==0x5734 ? 0x58dd : c.pc==0x5739 ? 0x5798 :
            c.pc==0x573c ? 0x571e : 0x58db;
        if (!theron_v1_scene_cold_bus_write(b,a,c.a)) return false;
        c.pc+=3; n=5; break;
    }
    case 0x573f: case 0x5756:
        if (!theron_v1_scene_cold_bus_write(b,0x27c7,0)) return false;
        c.pc+=3; n=5; break;
    case 0x5747: case 0x5759: case 0x5762: case 0x5767:
        if (!rd(b,c.pc==0x5747 ? 0x58dd : c.pc==0x5759 ? 0x58dc :
            c.pc==0x5762 ? 0x58de : 0x58df,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x574a: case 0x5760: {
        bool take=c.pc==0x574a ? !(c.p&2u) : (c.p&2u)!=0;
        c.pc=take ? (c.pc==0x574a ? 0x5747 : 0x5785) : (uint16_t)(c.pc+2u);
        n=take ? 4u : 2u; break;
    }
    case 0x574c:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xd4 || hi!=0x3a)
            return false;
        c.pc=0x3ad5; n=7; break;
    case 0x575c: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x575d:
        if (!theron_v1_scene_cold_bus_write(b,0x58dc,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x5765: case 0x576a:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x5765 ? 0x2042 : 0x2043,c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0x576c:
        if (!push(b,&c,0x57) || !push(b,&c,0x6e)) return false;
        c.pc=0x5823; n=7; break;
    case 0x576f: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5771: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5772: {
        if (!rd(b,0x2042,&v)) return false;
        unsigned sum=(unsigned)c.a+v+(c.p&1u);
        uint8_t result=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(c.a^v)&(c.a^result)&0x80u) ? 0x40u : 0u));
        c.a=result; nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0x5774: case 0x577c: case 0x5781:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x5774 ? 0x2042 :
            c.pc==0x577c ? 0x58de : 0x58df,c.a)) return false;
        c.pc+=c.pc==0x5774 ? 2 : 3; n=c.pc==0x5776 ? 4 : 5; break;
    case 0x5776:
        c.pc=(c.p&1u) ? 0x5778 : 0x577a; n=(c.p&1u) ? 2 : 4; break;
    case 0x5778:
        if (!rd(b,0x2043,&v) || !theron_v1_scene_cold_bus_write(b,0x2043,++v))
            return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x577a: case 0x577f:
        if (!rd(b,c.pc==0x577a ? 0x2042 : 0x2043,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5784:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xd1 || hi!=0x49)
            return false;
        c.pc=0x49d2; n=7; break;
    case 0x5785: case 0x578a: case 0x5797:
        c.a=c.pc==0x5785 ? 0xe0u : c.pc==0x578a ? 0x58u : 9u;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5787: case 0x578c: case 0x5794: case 0x5799:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x5787 ? 0x58de :
            c.pc==0x578c ? 0x58df : c.pc==0x5794 ? 0x58db : 0x58dc,c.a))
            return false;
        c.pc+=3; n=5; break;
    case 0x578f:
        if (!rd(b,0x58db,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5792: c.a|=0x40u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x579c:
        if (!rd(b,0x58dd,&v) || !theron_v1_scene_cold_bus_write(b,0x58dd,--v))
            return false;
        nz(&c,v); c.pc+=3; n=7; break;
    case 0x579f:
        c.pc=(c.p&2u) ? 0x57a1 : 0x57a4; n=(c.p&2u) ? 2 : 4; break;
    case 0x57a1:
        if (!theron_v1_scene_cold_bus_write(b,0x58db,0)) return false;
        c.pc+=3; n=5; break;
    case 0x57a4:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xd1 || hi!=0x49)
            return false;
        c.pc=0x49d2; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The $5823 generator transforms 64 pairs in the live sprite buffer.
 * Each instruction is stepped while IRQs remain masked by the caller.
 * Its pointer and both return frames are checked before any writes. */
static bool indirect42(TheronV1SceneColdMappedBus *b,uint8_t y,uint16_t *addr)
{
    uint8_t lo,hi;
    if (!rd(b,0x2042,&lo) || !rd(b,0x2043,&hi)) return false;
    *addr=(uint16_t)((lo|((uint16_t)hi<<8))+y);
    return true;
}
static void carry(TheronV1ColdCpu *c,unsigned v)
{ c->p=(uint8_t)((c->p&~1u)|(v&1u)); }
bool theron_v1_native_irq_sprite_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xa2,0x40,0xc2,0xda,0x5a,0x64,0x38,0x64,0x39,0xb1,0x42,
        0x29,0x07,0xf0,0x03,0x3a,0x85,0x38,0xb1,0x42,0x29,0x38,
        0xf0,0x07,0x38,0xe9,0x08,0x05,0x38,0x85,0x38,0xb1,0x42,
        0x85,0x39,0xc8,0xb1,0x42,0x4a,0x66,0x39,0xa5,0x39,0x64,
        0x39,0x29,0xe0,0xf0,0x0a,0x38,0xe9,0x20,0x0a,0x26,0x39,
        0x05,0x38,0x85,0x38,0x7a,0xa5,0x38,0x91,0x42,0xc8,0xa5,
        0x39,0x91,0x42,0xc8,0xfa,0xca,0xd0,0xb9,0x60};
    static const uint8_t caller[]={0x20,0x23,0x58};
    static const uint8_t irqcaller[]={0x20,0x0a,0x57};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        !(cpu->p&4u) || cpu->pc<0x5823u || cpu->pc>0x586du ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 ||
        b->mpr[7]!=0 || b->mpr[4]!=(uint8_t)(b->mpr[3]+1u) ||
        b->mpr[5]!=(uint8_t)(b->mpr[3]+2u) ||
        b->mpr[6]!=(uint8_t)(b->mpr[3]+3u)) return false;
    unsigned depth=cpu->pc>=0x5828u && cpu->pc<=0x585eu ? 2u :
        cpu->pc==0x5827u || (cpu->pc>=0x585fu && cpu->pc<=0x5869u) ? 1u : 0u;
    if (!frame(b,cpu->sp,depth,0x576e) || !frame(b,cpu->sp,depth+2u,0x49d1) ||
        !bytes(b,0x576c,caller,sizeof caller) || !bytes(b,0x49cf,irqcaller,sizeof irqcaller) ||
        !bytes(b,0x5823,code,sizeof code)) return false;
    uint8_t lo,hi,count;
    if (!rd(b,0x2042,&lo) || !rd(b,0x2043,&hi) || !rd(b,0x58dc,&count) ||
        count<1u || count>8u ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=(uint16_t)(0x58e0u+(8u-count)*0x80u))
        return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,w;
    uint16_t addr;
    unsigned n;
    switch(c.pc) {
    case 0x5823: c.x=0x40; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x5825: c.y=0; ++c.pc; n=2; break;
    case 0x5826: case 0x5827:
        if (!push(b,&c,c.pc==0x5826 ? c.x : c.y)) return false;
        ++c.pc; n=3; break;
    case 0x5828: case 0x582a: case 0x584e:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x5828 ? 0x2038 : 0x2039,0))
            return false;
        c.pc+=2; n=4; break;
    case 0x582c: case 0x5835: case 0x5842: case 0x5847:
        if (!indirect42(b,c.y,&addr) || !rd(b,addr,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x582e: case 0x5837: case 0x5850:
        c.a&=c.pc==0x582e ? 7u : c.pc==0x5837 ? 0x38u : 0xe0u;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5830: case 0x5839: case 0x5852: case 0x586b: {
        bool take=c.pc==0x586b ? !(c.p&2u) : (c.p&2u)!=0;
        uint16_t dest=c.pc==0x5830 ? 0x5835 : c.pc==0x5839 ? 0x5842 :
            c.pc==0x5852 ? 0x585e : 0x5826;
        c.pc=take ? dest : (uint16_t)(c.pc+2u); n=take ? 4u : 2u; break;
    }
    case 0x5832: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5833: case 0x5840: case 0x5844: case 0x585c:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x5844 ? 0x2039 : 0x2038,c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0x583b: case 0x5854: c.p|=1u; ++c.pc; n=2; break;
    case 0x583c: case 0x5855: {
        uint8_t sub=c.pc==0x583c ? 8u : 0x20u;
        unsigned sum=(unsigned)c.a+(uint8_t)~sub+(c.p&1u);
        uint8_t result=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            (((c.a^sub)&(c.a^result)&0x80u) ? 0x40u : 0u));
        c.a=result; nz(&c,c.a); c.pc+=2; n=2; break;
    }
    case 0x583e: case 0x585a:
        if (!rd(b,0x2038,&v)) return false;
        c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5846: case 0x5863: case 0x5868:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5849:
        carry(&c,c.a); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x584a: case 0x5858:
        if (!rd(b,0x2039,&v)) return false;
        w=c.p&1u;
        if (c.pc==0x584a) { carry(&c,v); v=(uint8_t)((v>>1)|(w<<7)); }
        else { carry(&c,v>>7); v=(uint8_t)((v<<1)|w); }
        if (!theron_v1_scene_cold_bus_write(b,0x2039,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x584c: case 0x585f: case 0x5864:
        if (!rd(b,c.pc==0x585f ? 0x2038 : 0x2039,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5857:
        carry(&c,c.a>>7); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x585e: case 0x5869:
        if (!pop(b,&c,c.pc==0x585e ? &c.y : &c.x)) return false;
        nz(&c,c.pc==0x585e ? c.y : c.x); ++c.pc; n=4; break;
    case 0x5861: case 0x5866:
        if (!indirect42(b,c.y,&addr) || !theron_v1_scene_cold_bus_write(b,addr,c.a))
            return false;
        c.pc+=2; n=7; break;
    case 0x586a: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x586d:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0x6e || hi!=0x57)
            return false;
        c.pc=0x576f; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static void add_byte(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=(unsigned)c->a+v+(c->p&1u);
    uint8_t result=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^result)&0x80u) ? 0x40u : 0u));
    c->a=result; nz(c,result);
}
static bool irq_mapping(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    return b && b->bound && c && !(c->p&0x28u) && (c->p&4u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 &&
        b->mpr[7]==0 && b->mpr[4]==(uint8_t)(b->mpr[3]+1u) &&
        b->mpr[5]==(uint8_t)(b->mpr[3]+2u) &&
        b->mpr[6]==(uint8_t)(b->mpr[3]+3u);
}
/* $57C2 is the palette variant of the VBlank service. */
bool theron_v1_native_irq_palette_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0x9c,0xc7,0x27,0xad,0xdc,0x58,0x3a,0x8d,0xdc,0x58,
        0xf0,0xb7,0xad,0xde,0x58,0x85,0x42,0xad,0xdf,0x58,
        0x85,0x43,0x20,0x6e,0x58,0xa9,0x80,0x18,0x65,0x42,
        0x85,0x42,0x90,0x02,0xe6,0x43,0xa5,0x42,0x8d,0xde,
        0x58,0xa5,0x43,0x8d,0xdf,0x58,0x60};
    static const uint8_t caller[]={0x20,0x0a,0x57};
    if (!irq_mapping(b,cpu) || !cycles || cpu->pc<0x57c2u || cpu->pc>0x57f0u ||
        !frame(b,cpu->sp,0,0x49d1) || !bytes(b,0x49cf,caller,sizeof caller) ||
        !bytes(b,0x57c2,code,sizeof code)) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
    switch(c.pc) {
    case 0x57c2:
        if (!theron_v1_scene_cold_bus_write(b,0x27c7,0)) return false;
        c.pc+=3; n=5; break;
    case 0x57c5: case 0x57ce: case 0x57d3:
        if (!rd(b,c.pc==0x57c5 ? 0x58dc : c.pc==0x57ce ? 0x58de : 0x58df,&c.a))
            return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x57c8: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x57c9: case 0x57e8: case 0x57ed:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x57c9 ? 0x58dc :
            c.pc==0x57e8 ? 0x58de : 0x58df,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x57cc:
        c.pc=(c.p&2u) ? 0x5785 : 0x57ce; n=(c.p&2u) ? 4 : 2; break;
    case 0x57d1: case 0x57d6: case 0x57e0:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x57d6 ? 0x2043 : 0x2042,c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0x57d8:
        if (!push(b,&c,0x57) || !push(b,&c,0xda)) return false;
        c.pc=0x586e; n=7; break;
    case 0x57db: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x57dd: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x57de:
        if (!rd(b,0x2042,&v)) return false;
        add_byte(&c,v); c.pc+=2; n=4; break;
    case 0x57e2:
        c.pc=(c.p&1u) ? 0x57e4 : 0x57e6; n=(c.p&1u) ? 2 : 4; break;
    case 0x57e4:
        if (!rd(b,0x2043,&v) || !theron_v1_scene_cold_bus_write(b,0x2043,++v))
            return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x57e6: case 0x57eb:
        if (!rd(b,c.pc==0x57e6 ? 0x2042 : 0x2043,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x57f0:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xd1 || hi!=0x49)
            return false;
        c.pc=0x49d2; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $586E adjusts the same live sprite pairs in the opposite direction. */
bool theron_v1_native_irq_sprite_alt_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xa2,0x40,0xc2,0xda,0x5a,0xa9,0xff,0x85,0x38,0x85,0x39,
        0xb1,0x42,0x1a,0x29,0x07,0xf0,0x02,0x85,0x38,
        0xb1,0x42,0x18,0x69,0x08,0x29,0x38,0xf0,0x04,0x05,0x38,
        0x85,0x38,0xb1,0x42,0x85,0x39,0xc8,0xb1,0x42,0x4a,0x66,
        0x39,0xa5,0x39,0x18,0x69,0x20,0x29,0xe0,0xf0,0x09,0x0a,
        0x26,0x39,0x05,0x38,0x85,0x38,0x80,0x0a,0xa9,0x01,0x85,
        0x39,0xa5,0x38,0x09,0xc0,0x85,0x38,0x7a,0xa5,0x38,0x91,
        0x42,0xc8,0xa5,0x39,0x91,0x42,0xc8,0xfa,0xca,0xd0,0xad,0x60};
    static const uint8_t caller[]={0x20,0x6e,0x58};
    static const uint8_t irqcaller[]={0x20,0x0a,0x57};
    if (!irq_mapping(b,cpu) || !cycles || cpu->pc<0x586eu || cpu->pc>0x58c4u)
        return false;
    unsigned depth=cpu->pc>=0x5873u && cpu->pc<=0x58b5u ? 2u :
        cpu->pc==0x5872u || (cpu->pc>=0x58b6u && cpu->pc<=0x58c0u) ? 1u : 0u;
    if (!frame(b,cpu->sp,depth,0x57da) || !frame(b,cpu->sp,depth+2u,0x49d1) ||
        !bytes(b,0x57d8,caller,sizeof caller) || !bytes(b,0x49cf,irqcaller,sizeof irqcaller) ||
        !bytes(b,0x586e,code,sizeof code)) return false;
    uint8_t lo,hi,count;
    if (!rd(b,0x2042,&lo) || !rd(b,0x2043,&hi) || !rd(b,0x58dc,&count) ||
        count<1u || count>8u ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=(uint16_t)(0x58e0u+(8u-count)*0x80u))
        return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,w;
    uint16_t addr;
    unsigned n;
    switch(c.pc) {
    case 0x586e: c.x=0x40; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x5870: c.y=0; ++c.pc; n=2; break;
    case 0x5871: case 0x5872:
        if (!push(b,&c,c.pc==0x5871 ? c.x : c.y)) return false;
        ++c.pc; n=3; break;
    case 0x5873: case 0x58ab:
        c.a=c.pc==0x5873 ? 0xffu : 1u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5875: case 0x5877: case 0x5880: case 0x588d:
    case 0x5891: case 0x58a7: case 0x58ad: case 0x58b3:
        if (!theron_v1_scene_cold_bus_write(b,
            c.pc==0x5877 || c.pc==0x5891 || c.pc==0x58ad ? 0x2039 : 0x2038,c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0x5879: case 0x5882: case 0x588f: case 0x5894:
        if (!indirect42(b,c.y,&addr) || !rd(b,addr,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x587b: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x587c: case 0x5887: case 0x589e:
        c.a&=c.pc==0x587c ? 7u : c.pc==0x5887 ? 0x38u : 0xe0u;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x587e: case 0x5889: case 0x58a0: {
        bool take=(c.p&2u)!=0;
        uint16_t dest=c.pc==0x587e ? 0x5882 : c.pc==0x5889 ? 0x588f : 0x58ab;
        c.pc=take ? dest : (uint16_t)(c.pc+2u); n=take ? 4u : 2u; break;
    }
    case 0x5884: case 0x589b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5885: case 0x589c:
        add_byte(&c,c.pc==0x5885 ? 8u : 0x20u); c.pc+=2; n=2; break;
    case 0x588b: case 0x58a5: case 0x58af:
        if (!rd(b,0x2038,&v)) return false;
        c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5893: case 0x58ba: case 0x58bf:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5896:
        carry(&c,c.a); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5897: case 0x58a3:
        if (!rd(b,0x2039,&v)) return false;
        w=c.p&1u;
        if (c.pc==0x5897) { carry(&c,v); v=(uint8_t)((v>>1)|(w<<7)); }
        else { carry(&c,v>>7); v=(uint8_t)((v<<1)|w); }
        if (!theron_v1_scene_cold_bus_write(b,0x2039,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x5899: case 0x58b6: case 0x58bb:
        if (!rd(b,c.pc==0x58b6 ? 0x2038 : 0x2039,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x58a2:
        carry(&c,c.a>>7); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x58a9: c.pc=0x58b5; n=4; break;
    case 0x58b1: c.a|=0xc0u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x58b5: case 0x58c0:
        if (!pop(b,&c,c.pc==0x58b5 ? &c.y : &c.x)) return false;
        nz(&c,c.pc==0x58b5 ? c.y : c.x); ++c.pc; n=4; break;
    case 0x58b8: case 0x58bd:
        if (!indirect42(b,c.y,&addr) || !theron_v1_scene_cold_bus_write(b,addr,c.a))
            return false;
        c.pc+=2; n=7; break;
    case 0x58c1: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x58c2:
        c.pc=(c.p&2u) ? 0x58c4 : 0x5871; n=(c.p&2u) ? 2 : 4; break;
    case 0x58c4:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xda || hi!=0x57)
            return false;
        c.pc=0x57db; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
