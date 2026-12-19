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
        (b->mpr[6]!=0x6c && b->mpr[6]!=0x6a) || b->mpr[7]!=0 ||
        !rd(b,0x4036,&region) || region!=(jp?0x4a:0x50) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi)) return false;
    uint16_t ret=(uint16_t)(lo|((uint16_t)hi<<8));
    bool reference=b->mpr[6]==0x6au && ret==(jp?0xcb8cu:0xcb9fu);
    bool selected=b->mpr[6]==0x6au && ret==(jp?0xd80eu:0xd821u);
    if (reference) {
        uint16_t call=jp?0xcb8au:0xcb9du,base=jp?0x5b8du:0x5b8fu;
        static const uint16_t jp_returns[]={0xcc88u,0xccdbu,0xccfcu,0xcd0au,0xcd15u,0xcd23u};
        static const uint16_t us_returns[]={0xcc9bu,0xcceeu,0xcd0fu,0xcd1du,0xcd28u,0xcd36u};
        uint8_t dl,dh;
        if (cpu->sp!=0xf2u || !rd(b,call,&v) || v!=0x20u ||
            !word(b,(uint16_t)(call+1u),base) ||
            !rd(b,0x21f5u,&dl) || !rd(b,0x21f6u,&dh)) return false;
        uint16_t outer=(uint16_t)(dl|((uint16_t)dh<<8));
        bool known=false;
        for (unsigned i=0;i<sizeof jp_returns/sizeof *jp_returns;i++)
            if (outer==(jp?jp_returns[i]:us_returns[i])) known=true;
        if (!known || !rd(b,(uint16_t)(outer-2u),&v) || v!=0x20u ||
            !word(b,(uint16_t)(outer-1u),call) ||
            !word(b,0x21f7u,jp?0x4577u:0x457du) ||
            !word(b,0x21f9u,jp?0x4621u:0x4627u) ||
            !rd(b,0x21fbu,&v) || v!=0x69u ||
            !word(b,0x21fcu,jp?0x4204u:0x4207u) ||
            !word(b,0x21feu,0x403fu)) return false;
    } else if (b->mpr[6]==0x6au && ret==(jp?0xcda0u:0xcdb3u)) {
        uint16_t call=jp?0xcd9eu:0xcdb1u,base=jp?0x5b8du:0x5b8fu;
        if (cpu->sp!=0xf0u || !rd(b,call,&v) || v!=0x20u ||
            !word(b,(uint16_t)(call+1u),base) ||
            !word(b,0x21f3u,jp?0x4577u:0x457du) ||
            !word(b,0x21f5u,jp?0xcca9u:0xccbcu) ||
            !word(b,0x21f7u,jp?0x4577u:0x457du) ||
            !word(b,0x21f9u,jp?0x4621u:0x4627u) ||
            !rd(b,0x21fbu,&v) || v!=0x69u ||
            !word(b,0x21fcu,jp?0x4204u:0x4207u) ||
            !word(b,0x21feu,0x403fu)) return false;
    } else if (selected) {
        uint16_t call=(uint16_t)(ret-2u),base=jp?0x5b8du:0x5b8fu;
        if (cpu->sp!=0xf0u || !rd(b,call,&v) || v!=0x20u ||
            !word(b,(uint16_t)(call+1u),base) ||
            !word(b,0x21f3u,jp?0x4577u:0x457du) ||
            !word(b,0x21f5u,jp?0xcc94u:0xcca7u) ||
            !word(b,0x21f7u,jp?0x4577u:0x457du) ||
            !word(b,0x21f9u,jp?0x4621u:0x4627u) ||
            !rd(b,0x21fbu,&v) || v!=0x69u ||
            !word(b,0x21fcu,jp?0x4204u:0x4207u) ||
            !word(b,0x21feu,0x403fu)) return false;
    } else {
    if (b->mpr[6]!=0x6cu) return false;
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
    }
    uint16_t base=jp?0x5b8du:0x5b8fu;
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

/* The selected-reference occupancy wrapper tests the two slot bytes.
 * Its caller is a JSR in the $CCB7/$CCCA selection loop. */
bool theron_v1_native_startup_reference_occupancy_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint16_t jp_returns[]={0xcc88u,0xccdbu,0xccfcu,0xcd0au,0xcd15u,0xcd23u};
    static const uint16_t us_returns[]={0xcc9bu,0xcceeu,0xcd0fu,0xcd1du,0xcd28u,0xcd36u};
    uint16_t base=jp?0xcb8au:0xcb9du,index=jp?0x5b8du:0x5b8fu;
    uint8_t v,lo,hi;
    if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
       b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
       b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
       !rd(b,0x4036,&v) || v!=(jp?0x4a:0x50) || cpu->sp!=0xf4u ||
       !rd(b,0x21f5,&lo) || !rd(b,0x21f6,&hi)) return false;
    uint16_t outer=(uint16_t)(lo|((uint16_t)hi<<8));
    bool known=false;
    for(unsigned i=0;i<sizeof jp_returns/sizeof *jp_returns;i++)
        if(outer==(jp?jp_returns[i]:us_returns[i])) known=true;
    if(!known || !rd(b,(uint16_t)(outer-2u),&v) || v!=0x20 ||
       !word(b,(uint16_t)(outer-1u),base) ||
       !word(b,0x21f7u,jp?0x4577u:0x457du) ||
       !word(b,0x21f9u,jp?0x4621u:0x4627u) ||
       !rd(b,0x21fb,&v) || v!=0x69 ||
       !word(b,0x21fcu,jp?0x4204u:0x4207u) || !word(b,0x21feu,0x403fu))
        return false;
    const uint8_t code[]={0x20,(uint8_t)index,(uint8_t)(index>>8),
        0xb9,jp?0x0b:0x0c,0x2c,0xc9,0xff,0xd0,0x05,
        0xb9,jp?0x83:0x84,0x2c,0xc9,0xff,0x60};
    for(unsigned i=0;i<sizeof code;i++)
        if(!rd(b,(uint16_t)(base+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch((uint16_t)(c.pc-base)) {
    case 0: {
        uint16_t raw=(uint16_t)(c.pc+2u);
        if(!theron_v1_scene_cold_bus_write(b,0x21f4u,(uint8_t)(raw>>8)) ||
           !theron_v1_scene_cold_bus_write(b,0x21f3u,(uint8_t)raw)) return false;
        c.sp-=2; c.pc=index; n=7; break;
    }
    case 3: case 10: {
        uint16_t addr=(uint16_t)((((c.pc-base)==3)?(jp?0x2c0bu:0x2c0cu):
            (jp?0x2c83u:0x2c84u))+c.y);
        if(!rd(b,addr,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 6: case 13:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu));
        c.pc+=2; n=2; break;
    case 8:
        if(!(c.p&2u)) { c.pc=(uint16_t)(c.pc+7u); n=4; }
        else { c.pc+=2; n=2; } break;
    case 15:
        c.sp+=2; c.pc=(uint16_t)(outer+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
