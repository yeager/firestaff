#include "theron_v1_native_save_restore_gate.h"

static uint16_t gate_base(bool jp) { return jp ? 0x4245u : 0x4248u; }
static uint16_t caller_base(bool jp) { return jp ? 0xcbf2u : 0xcc05u; }

static bool matches(TheronV1SceneColdMappedBus *b,bool jp)
{
    static const uint8_t gate[]={
        0xad,0x7c,0x26,0xf0,0x06,0x29,0x7f,0xc9,0x07,0x90,0x01,0x60,0x82,0xc2
    };
    const uint8_t caller[]={0xad,jp ? 0xfbu : 0xfcu,0x2e,0xf0,0x03,
                            0x20,jp ? 0x45u : 0x48u,0x42};
    if (!b || !b->bound || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6au) return false;
    for (unsigned i=0;i<sizeof gate;i++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(gate_base(jp)+i),&v) ||
            v!=gate[i]) return false;
    }
    for (unsigned i=0;i<sizeof caller;i++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller_base(jp)+i),&v) ||
            v!=caller[i]) return false;
    }
    return true;
}
static uint16_t stack_at(uint8_t sp,unsigned delta)
{ return (uint16_t)(0x2100u | (uint8_t)(sp+delta)); }
static bool frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
    uint8_t lo,hi;
    uint16_t ret=(uint16_t)(caller_base(jp)+7u);
    return theron_v1_scene_cold_bus_read(b,stack_at(c->sp,1),&lo) &&
           theron_v1_scene_cold_bus_read(b,stack_at(c->sp,2),&hi) &&
           lo==(uint8_t)ret && hi==(uint8_t)(ret>>8);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }

bool theron_v1_native_save_restore_gate_begin(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (cycles) *cycles=0;
    if (!cpu || !cycles || (cpu->p&0x2au) || cpu->pc!=caller_base(jp)+5u ||
        !matches(b,jp)) return false;
    uint16_t ret=(uint16_t)(caller_base(jp)+7u);
    /* Both writes target mapped work RAM after matches has qualified MPR1. */
    if (!theron_v1_scene_cold_bus_write(b,stack_at(cpu->sp,0),(uint8_t)(ret>>8)) ||
        !theron_v1_scene_cold_bus_write(b,stack_at(cpu->sp,255),(uint8_t)ret))
        return false;
    cpu->sp=(uint8_t)(cpu->sp-2u); cpu->pc=gate_base(jp); *cycles=7;
    return true;
}

TheronV1RestoreGateResult theron_v1_native_save_restore_gate_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (cycles) *cycles=0;
    if (!cpu || !cycles || (cpu->p&0x28u) || !matches(b,jp) || !frame(b,cpu,jp))
        return THERON_RESTORE_GATE_INVALID;
    uint16_t base=gate_base(jp);
    unsigned off=(uint16_t)(cpu->pc-base);
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    TheronV1RestoreGateResult result=THERON_RESTORE_GATE_STEP;
    switch (off) {
    case 0:
        if (!theron_v1_scene_cold_bus_read(b,0x267c,&c.a))
            return THERON_RESTORE_GATE_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 3:
        if (c.p&2u) { c.pc=base+11u; n=4; result=THERON_RESTORE_GATE_RETURN; }
        else { c.pc+=2; n=2; }
        break;
    case 5: c.a&=0x7fu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 7: {
        uint8_t v=(uint8_t)(c.a-7u);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=7u ? 1u : 0u));
        nz(&c,v); c.pc+=2; n=2; break;
    }
    case 9:
        if (!(c.p&1u)) { c.pc=base+12u; n=4; result=THERON_RESTORE_GATE_COPY; }
        else { c.pc=base+11u; n=2; result=THERON_RESTORE_GATE_RETURN; }
        break;
    default: return THERON_RESTORE_GATE_INVALID;
    }
    *cpu=c; *cycles=n; return result;
}

bool theron_v1_native_save_restore_gate_return(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (cycles) *cycles=0;
    if (!cpu || !cycles || (cpu->p&0x28u) || cpu->pc!=gate_base(jp)+11u ||
        !matches(b,jp) || !frame(b,cpu,jp)) return false;
    cpu->pc=(uint16_t)(caller_base(jp)+8u);
    cpu->sp=(uint8_t)(cpu->sp+2u); *cycles=7; return true;
}

bool theron_v1_native_save_restore_bounds(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,
    unsigned *cycles,bool *done)
{
    static const uint8_t prefix[]={
        0x82,0xc2,0xbd,0x7d,0x26,0x99,0x78,0x29,0x99,0x80,0x29,
        0xbd,0x7e,0x26,0x99,0x7c,0x29,0x99,0x84,0x29,0x98,0x18,
        0x69,0x10,0xa8,0xe8,0xe8,0xe0,0x06,0x90,0xe3
    };
    if(cycles) *cycles=0;
    if(done) *done=false;
    if(!cpu || !cycles || !done || (cpu->p&0x28u) ||
       !matches(b,jp) || !frame(b,cpu,jp)) return false;
    uint16_t base=gate_base(jp);
    unsigned off=(uint16_t)(cpu->pc-base);
    if(off!=12u && (off!=14u || (cpu->x!=2u && cpu->x!=4u) ||
                    cpu->y!=8u*cpu->x)) return false;
    for(unsigned i=0;i<sizeof prefix;i++) {
        uint8_t v,expected=prefix[i];
        if(jp) {
            if(i==6u) expected=0x77;
            if(i==9u) expected=0x7f;
            if(i==15u) expected=0x7b;
            if(i==18u) expected=0x83;
        }
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+12u+i),&v) ||
           v!=expected) return false;
    }
    TheronV1ColdCpu c=*cpu;
    if(off==12u) { c.x=0; c.y=0; } /* CLX / CLY preserve flags. */
    uint8_t lo,hi;
    if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x267du+c.x),&lo) ||
       !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x267eu+c.x),&hi))
        return false;
    /* All destinations are work RAM under the qualified MPR1. */
    uint16_t shift=jp ? 1u : 0u;
    const uint16_t dst[]={
        (uint16_t)(0x2978u-shift+c.y),(uint16_t)(0x2980u-shift+c.y),
        (uint16_t)(0x297cu-shift+c.y),(uint16_t)(0x2984u-shift+c.y)
    };
    for(unsigned i=0;i<4;i++)
        if(!theron_v1_scene_cold_bus_write(b,dst[i],i<2 ? lo : hi)) return false;
    unsigned sum=(unsigned)c.y+0x10u;
    uint8_t a=(uint8_t)sum;
    c.p=(uint8_t)((c.p&~0x40u)|((~(c.y^0x10u)&(c.y^a)&0x80u) ? 0x40u : 0u));
    c.a=c.y=a;
    c.x=(uint8_t)(c.x+2u);
    uint8_t diff=(uint8_t)(c.x-6u);
    c.p=(uint8_t)((c.p&~0x83u)|(diff&0x80u)|(diff ? 0u : 2u)|(c.x>=6u ? 1u : 0u));
    *done=c.x==6u;
    c.pc=(uint16_t)(base+(*done ? 43u : 14u));
    *cycles=(off==12u ? 4u : 0u)+
        6u*5u+7u*2u+(*done ? 2u : 4u);
    *cpu=c;
    return true;
}

bool theron_v1_native_save_restore_bounds_second(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,
    unsigned *cycles,bool *done)
{
    static const uint8_t prefix[]={
        0x82,0xc2,0xbd,0x83,0x26,0x99,0xf4,0x29,0x99,0x10,
        0x2a,0xc8,0xc8,0xc8,0xc8,0xe8,0xe0,0x07,0x90,0xee
    };
    if(cycles) *cycles=0;
    if(done) *done=false;
    if(!cpu || !cycles || !done || (cpu->p&0x28u) ||
       !matches(b,jp) || !frame(b,cpu,jp)) return false;
    uint16_t base=gate_base(jp);
    unsigned off=(uint16_t)(cpu->pc-base);
    if(off!=43u && (off!=45u || cpu->x<1u || cpu->x>6u ||
                    cpu->y!=4u*cpu->x)) return false;
    for(unsigned i=0;i<sizeof prefix;i++) {
        uint8_t v,expected=prefix[i];
        if(jp && i==6u) expected=0xf3;
        if(jp && i==9u) expected=0x0f;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+43u+i),&v) ||
           v!=expected) return false;
    }
    TheronV1ColdCpu c=*cpu;
    if(off==43u) { c.x=0; c.y=0; } /* CLX / CLY preserve flags. */
    uint8_t v;
    if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2683u+c.x),&v))
        return false;
    uint16_t shift=jp ? 1u : 0u;
    if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x29f4u-shift+c.y),v) ||
       !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2a10u-shift+c.y),v))
        return false;
    c.a=v;
    c.y=(uint8_t)(c.y+4u);
    ++c.x;
    uint8_t diff=(uint8_t)(c.x-7u);
    c.p=(uint8_t)((c.p&~0x83u)|(diff&0x80u)|(diff ? 0u : 2u)|(c.x>=7u ? 1u : 0u));
    *done=c.x==7u;
    c.pc=(uint16_t)(base+(*done ? 63u : 45u));
    *cycles=(off==43u ? 4u : 0u)+3u*5u+4u*2u+2u+2u+(*done ? 2u : 4u);
    *cpu=c;
    return true;
}

static bool third_code(TheronV1SceneColdMappedBus *b,bool jp)
{
    static const uint8_t prefix[]={
        0x82,0xc2,0xbd,0x8a,0x26,0x99,0x2c,0x2a,
        0xbd,0x9e,0x26,0x99,0x7c,0x2a,
        0xbd,0xb2,0x26,0x99,0xcc,0x2a,
        0xbd,0xc6,0x26,0x99,0x1c,0x2b,
        0xbd,0xda,0x26,0x99,0x6c,0x2b,
        0xbd,0xee,0x26,0x99,0xbc,0x2b,
        0xc8,0xc8,0xc8,0xc8,0xe8,0xe0,0x14,0x90,0xd3,0x60
    };
    for(unsigned i=0;i<sizeof prefix;i++) {
        uint8_t v,expected=prefix[i];
        if(jp && (i==6u || i==12u || i==18u || i==24u || i==30u || i==36u))
            --expected;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(gate_base(jp)+63u+i),&v) ||
           v!=expected) return false;
    }
    return true;
}

bool theron_v1_native_save_restore_bounds_third(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,
    unsigned *cycles,bool *done)
{
    if(cycles) *cycles=0;
    if(done) *done=false;
    if(!cpu || !cycles || !done || (cpu->p&0x28u) || !matches(b,jp) ||
       !frame(b,cpu,jp) || !third_code(b,jp)) return false;
    uint16_t base=gate_base(jp);
    unsigned off=(uint16_t)(cpu->pc-base);
    if(off!=63u && (off!=65u || cpu->x<1u || cpu->x>19u ||
                    cpu->y!=4u*cpu->x)) return false;
    TheronV1ColdCpu c=*cpu;
    if(off==63u) { c.x=0; c.y=0; } /* CLX / CLY preserve flags. */
    static const uint16_t src[]={0x268a,0x269e,0x26b2,0x26c6,0x26da,0x26ee};
    static const uint16_t dst[]={0x2a2c,0x2a7c,0x2acc,0x2b1c,0x2b6c,0x2bbc};
    uint8_t values[6];
    for(unsigned i=0;i<6;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(src[i]+c.x),&values[i]))
            return false;
    for(unsigned i=0;i<6;i++)
        if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(dst[i]-(jp ? 1u : 0u)+c.y),values[i]))
            return false;
    c.a=values[5]; c.y=(uint8_t)(c.y+4u); ++c.x;
    uint8_t diff=(uint8_t)(c.x-20u);
    c.p=(uint8_t)((c.p&~0x83u)|(diff&0x80u)|(diff ? 0u : 2u)|(c.x>=20u ? 1u : 0u));
    *done=c.x==20u;
    c.pc=(uint16_t)(base+(*done ? 110u : 65u));
    *cycles=(off==63u ? 4u : 0u)+12u*5u+4u*2u+2u+2u+(*done ? 2u : 4u);
    *cpu=c;
    return true;
}

bool theron_v1_native_save_restore_bounds_return(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if(cycles) *cycles=0;
    if(!cpu || !cycles || (cpu->p&0x28u) || cpu->pc!=gate_base(jp)+110u ||
       cpu->x!=20u || cpu->y!=80u || (cpu->p&0x83u)!=3u ||
       !matches(b,jp) || !frame(b,cpu,jp) || !third_code(b,jp)) return false;
    cpu->pc=(uint16_t)(caller_base(jp)+8u);
    cpu->sp=(uint8_t)(cpu->sp+2u); *cycles=7;
    return true;
}
