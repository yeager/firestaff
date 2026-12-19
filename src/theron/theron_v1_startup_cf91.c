#include "theron_v1_startup_cf91.h"
#include "theron_v1_native_game_command.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool code(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n)
{
    uint8_t v;
    for (unsigned i=0;i<n;i++)
        if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    return true;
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

bool theron_v1_startup_cf91_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    const uint8_t prefix[]={0x20,jp?0x3a:0x40,0x45,0x06,0x85,0xba,0x86,0xbb,
        0xa5,0x8a,0x85,0xb9,0xa5,0x8b,0x85,0xb8,0x64,0xb6,
        0x20,jp?0x0c:0x11,0x51};
    const uint8_t type[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    uint16_t helper=jp?0x453a:0x4540, t=jp?0x510c:0x5111;
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_startup_cf91_frame(b,jp) ||
        !code(b,0xcf91,prefix,sizeof prefix) || !code(b,t,type,sizeof type))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0; uint8_t lo,hi,v;
    if (c.pc>=helper && c.pc<=helper+61u) {
        unsigned off=(uint16_t)(c.pc-helper);
        uint8_t sp=off<=4u?0xebu:off<=10u?0xecu:
            off<=17u?0xedu:off<=20u?0xecu:off<=23u?0xebu:
            off<=26u?0xeau:0xe9u;
        if (c.sp!=sp || !theron_v1_native_game_command_helper_owns(b,c.pc,jp) ||
            (off<=4u && !code(b,0x21ecu,(const uint8_t[]){0x93,0xcf},2)) ||
            (off>=18u && (!rd(b,0x21edu,&v) || v!=0x45u)) ||
            (off>=21u && !code(b,0x21ecu,(const uint8_t[]){jp?0x77:0x7d,0x45},2)) ||
            !theron_v1_native_game_command_helper_step(b,&c,jp,&n)) return false;
    } else if (c.pc>=t && c.pc<=t+6u) {
        if (c.sp!=0xe9u || !code(b,0x21eau,(const uint8_t[]){0xa5,0xcf},2))
            return false;
        switch(c.pc-t) {
        case 0: if (!rd(b,0x2037,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 4: case 5:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 6:
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return false;
        }
    } else {
        if (c.pc==0xcf91u ? c.sp!=0xedu :
            (c.sp!=0xebu || !code(b,0x21ecu,(const uint8_t[]){jp?0x77:0x7d,0x45},2)))
            return false;
        switch(c.pc) {
        case 0xcf91:
            if (c.sp!=0xedu || !push(b,&c,0xcf) || !push(b,&c,0x93)) return false;
            c.pc=helper; n=7; break;
        case 0xcf95:
            if (!wr(b,0x20ba,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xcf97:
            if (!wr(b,0x20bb,c.x)) return false;
            c.pc+=2; n=4; break;
        case 0xcf99:
            if (!rd(b,0x208a,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcf9b:
            if (!wr(b,0x20b9,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xcf9d:
            if (!rd(b,0x208b,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcf9f:
            if (!wr(b,0x20b8,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xcfa1:
            if (!wr(b,0x20b6,0)) return false;
            c.pc+=2; n=4; break;
        case 0xcfa3:
            if (!push(b,&c,0xcf) || !push(b,&c,0xa5)) return false;
            c.pc=t; n=7; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

static void cmp_a(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t r=(uint8_t)(c->a-v);
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,r);
}

bool theron_v1_startup_cf91_classify_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    /* The two calls following the range check are regional. They are
     * authenticated here but handed off before execution. */
    const uint8_t bytes[]={0x85,0xb7,0xc9,0x05,0xf0,0x04,0xc9,0x06,
        0xd0,0x18,0xa5,0xba,0xc9,0x00,0x90,0x12,0xc9,0x0d,0xb0,0x0e,
        0x20,jp?0x42:0x47,0x51,0x20,jp?0xc3:0xc8,0x52,0xf0,0x06,
        0xa9,0x00,0xa2,0xfd,0x80,0x1e,0xa6,0xba};
    if (!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xebu ||
        !theron_v1_startup_cf91_frame(b,jp) ||
        !code(b,0x21ec,(const uint8_t[]){jp?0x77:0x7d,0x45},2) ||
        !code(b,0xcfa6,bytes,sizeof bytes)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0;
    switch(c.pc) {
    case 0xcfa6: if (!wr(b,0x20b7,c.a)) return false; c.pc=0xcfa8; n=4; break;
    case 0xcfa8: cmp_a(&c,5); c.pc=0xcfaa; n=2; break;
    case 0xcfaa: if (c.p&2u) { c.pc=0xcfb0; n=4; }
        else { c.pc=0xcfac; n=2; } break;
    case 0xcfac: cmp_a(&c,6); c.pc=0xcfae; n=2; break;
    case 0xcfae: if (!(c.p&2u)) { c.pc=0xcfc8; n=4; }
        else { c.pc=0xcfb0; n=2; } break;
    case 0xcfb0: if (!rd(b,0x20ba,&c.a)) return false;
        nz(&c,c.a); c.pc=0xcfb2; n=4; break;
    case 0xcfb2: cmp_a(&c,0); c.pc=0xcfb4; n=2; break;
    case 0xcfb4: if (!(c.p&1u)) { c.pc=0xcfc8; n=4; }
        else { c.pc=0xcfb6; n=2; } break;
    case 0xcfb6: cmp_a(&c,13); c.pc=0xcfb8; n=2; break;
    case 0xcfb8: if (c.p&1u) { c.pc=0xcfc8; n=4; }
        else { c.pc=0xcfba; n=2; } break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_cf91_lookup_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    const uint8_t call1[]={0x20,jp?0x42:0x47,0x51,0x20,jp?0xc3:0xc8,0x52};
    const uint8_t select[]={0x20,jp?0x0c:0x11,0x51,0xaa,0xa9,0x0c,
        0x20,jp?0xe7:0xed,0x44};
    const uint8_t type[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    const uint8_t second[]={0xa9,0x03,0x20,jp?0xc5:0xca,0x51,0x29,0x01,0x60};
    const uint8_t inner[]={0x48,0xda,0x20}; /* authenticated at the next handoff */
    uint16_t builder=jp?0x5142u:0x5147u, other=jp?0x52c3u:0x52c8u;
    uint16_t t=jp?0x510cu:0x5111u, indirect=jp?0x51c5u:0x51cau;
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_startup_cf91_frame(b,jp) ||
        !code(b,0x21ec,(const uint8_t[]){jp?0x77:0x7d,0x45},2) ||
        !code(b,0xcfba,call1,sizeof call1) ||
        !code(b,builder,select,sizeof select) || !code(b,t,type,sizeof type) ||
        !code(b,other,second,sizeof second) || !code(b,indirect,inner,sizeof inner))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0;
    uint8_t raw[2];
    if (c.pc==0xcfbau || c.pc==0xcfbdu) {
        if (c.sp!=0xebu) return false;
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0xcfbau?builder:other; n=7;
    } else if (c.pc>=t && c.pc<=t+6u) {
        if (c.sp!=0xe7u || !code(b,0x21e8,
            (const uint8_t[]){(uint8_t)(builder+2u),(uint8_t)((builder+2u)>>8),
                0xbc,0xcf},4)) return false;
        switch(c.pc-t) {
        case 0: if (!rd(b,0x2037,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 6: if (!pop(b,&c,&raw[0]) || !pop(b,&c,&raw[1])) return false;
            c.pc=(uint16_t)((raw[0]|((unsigned)raw[1]<<8))+1u); n=7; break;
        default: return false;
        }
    } else if (c.pc>=builder && c.pc<=builder+4u) {
        if (c.sp!=0xe9u || !code(b,0x21ea,(const uint8_t[]){0xbc,0xcf},2))
            return false;
        switch(c.pc-builder) {
        case 0: {
            uint16_t ret=(uint16_t)(builder+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=t; n=7; break;
        }
        case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
        default: return false;
        }
    } else if (c.pc==other) {
        if (c.sp!=0xe9u || !code(b,0x21ea,(const uint8_t[]){0xbf,0xcf},2))
            return false;
        c.a=3; nz(&c,c.a); c.pc+=2; n=2;
    } else return false;
    *cpu=c; *cycles=n; return true;
}
