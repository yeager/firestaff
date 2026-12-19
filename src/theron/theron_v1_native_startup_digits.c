#include "theron_v1_native_startup_digits.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t w)
{
    uint8_t l,h;
    return rd(b,a,&l) && rd(b,(uint16_t)(a+1u),&h) &&
        (uint16_t)(l|((uint16_t)h<<8))==w;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned n=c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)n;
    c->p=(uint8_t)((c->p&~0x41u)|(n>255u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
static bool frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
    uint8_t l,h,v;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&l) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&h)) return false;
    uint16_t ret=(uint16_t)(l|((uint16_t)h<<8));
    bool ordinary=ret==0xd59cu || ret==0xd5b3u || ret==0xd5cau;
    if (!ordinary && ret!=0xd600u) return false;
    uint16_t call=(uint16_t)(ret-2u);
    if (!rd(b,call,&v) || v!=0x20u || !word(b,(uint16_t)(call+1u),0xd4bau))
        return false;
    /* The second scene far call has one extra return word. */
    unsigned shift=word(b,0x21f0,jp?0x4577u:0x457du)?2u:0u;
    if(c->sp!=(uint8_t)((ordinary?0xefu:0xeeu)-shift)) return false;
    /* The inline-copy trampoline leaves its reverse return below the caller. */
    return word(b,(uint16_t)(0x21f2u-shift),jp?0x4577u:0x457du) &&
        word(b,(uint16_t)(0x21f4u-shift),jp?0x4621u:0x4627u) &&
        rd(b,(uint16_t)(0x21f6u-shift),&v) && v==0x6au &&
        word(b,(uint16_t)(0x21f7u-shift),jp?(shift?0xcbf1u:0xcbefu):0xcc04u) &&
        word(b,(uint16_t)(0x21f9u-shift),jp?0x4577u:0x457du) &&
        word(b,(uint16_t)(0x21fbu-shift),jp?0x4621u:0x4627u) &&
        rd(b,(uint16_t)(0x21fdu-shift),&v) && v==0x69u &&
        word(b,(uint16_t)(0x21feu-shift),jp?0x4204u:0x4207u) && word(b,(uint16_t)(0x2100u+(uint8_t)(0u-shift)),0x403fu);
}
bool theron_v1_native_startup_digits_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[6]!=0x6c || b->mpr[7]!=0 || !frame(b,cpu,jp)) return false;
    uint8_t region,v,code[42];
    if (!rd(b,0x4036,&region) || region!=(jp?0x4a:0x50)) return false;
    uint32_t hash=UINT32_C(2166136261);
    for (unsigned i=0;i<sizeof code;i++) {
        if (!rd(b,(uint16_t)(0xd4bau+i),&code[i])) return false;
        hash=(hash^code[i])*UINT32_C(16777619);
    }
    if (hash!=UINT32_C(0x9db51b9f)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-0xd4bau),n=0;
    uint8_t lo,hi;
    switch (off) {
    case 0: case 2:
        if (!wr(b,(uint16_t)(0x208cu+(off==2u)),0)) return false;
        c.pc+=2; n=4; break;
    case 4:
        if (!rd(b,(uint16_t)(0x27f3u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 7: c.p|=1u; ++c.pc; n=2; break;
    case 8: adc(&c,(uint8_t)~0x41u); c.pc+=2; n=2; break;
    case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 11:
        if (!rd(b,0x208c,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 13:
        if (!wr(b,0x208c,c.a)) return false;
        c.pc+=2; n=4; break;
    case 15: case 21: case 39: {
        bool take=off==15u ? !(c.p&1u) : off==21u ? (c.p&2u)!=0 : true;
        c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0));
        n=take?4:2; break;
    }
    case 17:
        if (!rd(b,0x208d,&v)) return false;
        ++v; if (!wr(b,0x208d,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 19: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 20: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 23: case 25: case 27: case 29: case 31: case 33: case 35: case 37: {
        uint16_t a=(off%4u==3u)?0x208c:0x208d;
        if (!rd(b,a,&v)) return false;
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v>>7));
        v=(uint8_t)((v<<1)|((off%4u==1u)?carry:0u));
        if (!wr(b,a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 41:
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi)) return false;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
