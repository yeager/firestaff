#include "theron_v1_native_startup_index.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t w)
{
    uint8_t l,h;
    return rd(b,a,&l) && rd(b,(uint16_t)(a+1u),&h) &&
        (uint16_t)(l|((uint16_t)h<<8))==w;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void asl(TheronV1ColdCpu *c)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>>7)); c->a<<=1; nz(c,c->a); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned n=c->a+v+(c->p&1u); uint8_t r=(uint8_t)n;
    c->p=(uint8_t)((c->p&~0x41u)|(n>255u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
bool theron_v1_native_startup_index_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint8_t region,v,lo,hi;
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[6]!=0x6c || b->mpr[7]!=0 ||
        !rd(b,0x4036,&region) || region!=(jp?0x4a:0x50) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi)) return false;
    uint16_t ret=(uint16_t)(lo|((uint16_t)hi<<8));
    bool saved=ret==0xd5e9u || ret==0xd61eu;
    if (!saved && ret!=0xd65fu && ret!=0xd68cu)
        return false;
    uint16_t call=(uint16_t)(ret-2u),base=jp?0x5b8du:0x5b8fu;
    unsigned shift=word(b,0x21f0,jp?0x4577:0x457d)?2u:0u;
    if(cpu->sp!=(uint8_t)((saved?0xeeu:0xefu)-shift)) return false;
    if (!rd(b,call,&v) || v!=0x20 || !word(b,(uint16_t)(call+1u),base) ||
        !word(b,(uint16_t)(0x21f2u-shift),jp?0x4577:0x457d) || !word(b,(uint16_t)(0x21f4u-shift),jp?0x4621:0x4627) ||
        !rd(b,(uint16_t)(0x21f6u-shift),&v) || v!=0x6a || !word(b,(uint16_t)(0x21f7u-shift),jp?(shift?0xcbf1:0xcbef):0xcc04) ||
        !word(b,(uint16_t)(0x21f9u-shift),jp?0x4577:0x457d) || !word(b,(uint16_t)(0x21fbu-shift),jp?0x4621:0x4627) ||
        !rd(b,(uint16_t)(0x21fdu-shift),&v) || v!=0x69 || !word(b,(uint16_t)(0x21feu-shift),jp?0x4204:0x4207) ||
        !word(b,(uint16_t)(0x2100u+(uint8_t)(0u-shift)),0x403f)) return false;
    static const uint8_t code[]={0x0a,0x0a,0x85,0x8a,0x8a,0x18,0x65,0x8a,0xa8,0x60};
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(base+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 1: asl(&c); ++c.pc; n=2; break;
    case 2:
        if (!theron_v1_scene_cold_bus_write(b,0x208a,c.a)) return false;
        c.pc+=2; n=4; break;
    case 4: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 6:
        if (!rd(b,0x208a,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 9: c.sp+=2; c.pc=(uint16_t)(ret+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
