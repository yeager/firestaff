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
        bool nested=c.sp==0xe1u && theron_v1_startup_cf91_nested_frame(b,jp);
        if ((!nested && (c.sp!=0xe7u || !code(b,0x21e8,
            (const uint8_t[]){(uint8_t)(builder+2u),(uint8_t)((builder+2u)>>8),
                0xbc,0xcf},4))) || (nested && !code(b,0x21e2,
            (const uint8_t[]){(uint8_t)(builder+2u),(uint8_t)((builder+2u)>>8)},2))) return false;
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
        bool nested=c.sp==0xe3u && theron_v1_startup_cf91_nested_frame(b,jp) &&
            code(b,0x21e4,(const uint8_t[]){jp?0xc9:0xce,0x51},2);
        if (!nested && (c.sp!=0xe9u || !code(b,0x21ea,(const uint8_t[]){0xbc,0xcf},2)))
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

/* The selected scene's table and code are mutable CD RAM. Authenticate
 * the complete bounded source range and the terminated lookup table. */
static bool digest(TheronV1SceneColdMappedBus *b,uint16_t start,unsigned len,
    uint32_t expected)
{
    uint32_t h=UINT32_C(2166136261); uint8_t v;
    for (unsigned i=0;i<len;i++) {
        if (!rd(b,(uint16_t)(start+i),&v)) return false;
        h=(h^v)*UINT32_C(16777619);
    }
    return h==expected;
}
static void cmp_x(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(c->x>=v)); nz(c,(uint8_t)(c->x-v));
}

bool theron_v1_startup_cf91_fallback_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xebu ||
        !theron_v1_startup_cf91_frame(b,jp) ||
        !code(b,0x21ec,(const uint8_t[]){jp?0x77:0x7d,0x45},2) ||
        !digest(b,0xcfc8,0x9eu,jp?UINT32_C(0x21c088a6):UINT32_C(0x47b55740)) ||
        !digest(b,0xd0b7,0x1du,UINT32_C(0xe66f83c9))) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
#define LOAD_A(addr) do { if (!rd(b,(addr),&c.a)) return false; nz(&c,c.a); } while (0)
#define LOAD_X(addr) do { if (!rd(b,(addr),&c.x)) return false; nz(&c,c.x); } while (0)
#define IMM_A(value) do { c.a=(value); nz(&c,c.a); } while (0)
#define IMM_X(value) do { c.x=(value); nz(&c,c.x); } while (0)
#define BR(test,t,f) do { if (test) { c.pc=(t); n=4; } else { c.pc=(f); n=2; } } while (0)
    switch (c.pc) {
    case 0xcfc8: LOAD_X(0x20ba); c.pc=0xcfca; n=4; break;
    case 0xcfca: LOAD_A(0x20b9); c.pc=0xcfcc; n=4; break;
    case 0xcfcc: cmp_a(&c,0x3c); c.pc=0xcfce; n=2; break;
    case 0xcfce: BR(!(c.p&2u),0xcfda,0xcfd0); break;
    case 0xcfd0: cmp_x(&c,0x1e); c.pc=0xcfd2; n=2; break;
    case 0xcfd2: BR(c.p&1u,0xcfda,0xcfd4); break;
    case 0xcfd4: IMM_A(0); c.pc=0xcfd6; n=2; break;
    case 0xcfd6: IMM_X(10); c.pc=0xcfd8; n=2; break;
    case 0xcfd8: c.pc=0xcfe6; n=4; break;
    case 0xcfda: cmp_x(&c,1); c.pc=0xcfdc; n=2; break;
    case 0xcfdc: BR(!(c.p&2u),0xd005,0xcfde); break;
    case 0xcfde: cmp_a(&c,0xfa); c.pc=0xcfe0; n=2; break;
    case 0xcfe0: BR(!(c.p&2u),0xcfe9,0xcfe2); break;
    case 0xcfe2: IMM_A(1); c.pc=0xcfe4; n=2; break;
    case 0xcfe4: IMM_X(5); c.pc=0xcfe6; n=2; break;
    case 0xcfe6: c.pc=0xd060; n=4; break;
    case 0xcfe9: c.x=0; c.pc=0xcfea; n=2; break;
    case 0xcfea:
        if (c.x>0x1cu || !rd(b,(uint16_t)(0xd0b7u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc=0xcfed; n=5; break;
    case 0xcfed: cmp_a(&c,0xff); c.pc=0xcfef; n=2; break;
    case 0xcfef: BR(c.p&2u,0xcff9,0xcff1); break;
    case 0xcff1: if (!rd(b,0x20b9,&v)) return false;
        cmp_a(&c,v); c.pc=0xcff3; n=4; break;
    case 0xcff3: BR(c.p&2u,0xcffc,0xcff5); break;
    case 0xcff5: ++c.x; nz(&c,c.x); c.pc=0xcff6; n=2; break;
    case 0xcff6: ++c.x; nz(&c,c.x); c.pc=0xcff7; n=2; break;
    case 0xcff7: c.pc=0xcfea; n=4; break;
    case 0xcff9: c.x=0; c.pc=0xcffa; n=2; break;
    case 0xcffa: c.pc=0xd001; n=4; break;
    case 0xcffc: ++c.x; nz(&c,c.x); c.pc=0xcffd; n=2; break;
    case 0xcffd:
        if (c.x>0x1cu || !rd(b,(uint16_t)(0xd0b7u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc=0xd000; n=5; break;
    case 0xd000: c.x=c.a; nz(&c,c.x); c.pc=0xd001; n=2; break;
    case 0xd001: IMM_A(8); c.pc=0xd003; n=2; break;
    case 0xd003: c.pc=0xd060; n=4; break;
    case 0xd005: cmp_x(&c,4); c.pc=0xd007; n=2; break;
    case 0xd007: BR(!(c.p&2u),0xd013,0xd009); break;
    case 0xd009: cmp_a(&c,0xfa); c.pc=0xd00b; n=2; break;
    case 0xd00b: BR(!(c.p&2u),0xd064,0xd00d); break;
    case 0xd00d: IMM_A(1); c.pc=0xd00f; n=2; break;
    case 0xd00f: IMM_X(10); c.pc=0xd011; n=2; break;
    case 0xd011: c.pc=0xd060; n=4; break;
    case 0xd013: cmp_x(&c,2); c.pc=0xd015; n=2; break;
    case 0xd015: BR(!(c.p&2u),0xd02b,0xd017); break;
    case 0xd017: cmp_a(&c,0xfa); c.pc=0xd019; n=2; break;
    case 0xd019: BR(!(c.p&2u),0xd021,0xd01b); break;
    case 0xd01b: IMM_A(3); c.pc=0xd01d; n=2; break;
    case 0xd01d: IMM_X(10); c.pc=0xd01f; n=2; break;
    case 0xd01f: c.pc=0xd060; n=4; break;
    case 0xd021: cmp_a(&c,0x3d); c.pc=0xd023; n=2; break;
    case 0xd023: BR(!(c.p&2u),0xd064,0xd025); break;
    case 0xd025: IMM_A(2); c.pc=0xd027; n=2; break;
    case 0xd027: IMM_X(10); c.pc=0xd029; n=2; break;
    case 0xd029: c.pc=0xd060; n=4; break;
    case 0xd02b: cmp_x(&c,3); c.pc=0xd02d; n=2; break;
    case 0xd02d: BR(!(c.p&2u),0xd043,0xd02f); break;
    case 0xd02f: cmp_a(&c,0xfa); c.pc=0xd031; n=2; break;
    case 0xd031: BR(!(c.p&2u),0xd039,0xd033); break;
    case 0xd033: IMM_A(6); c.pc=0xd035; n=2; break;
    case 0xd035: IMM_X(12); c.pc=0xd037; n=2; break;
    case 0xd037: c.pc=0xd060; n=4; break;
    case 0xd039: cmp_a(&c,0xfa); c.pc=0xd03b; n=2; break;
    case 0xd03b: BR(!(c.p&2u),0xd064,0xd03d); break;
    case 0xd03d: IMM_A(2); c.pc=0xd03f; n=2; break;
    case 0xd03f: IMM_X(8); c.pc=0xd041; n=2; break;
    case 0xd041: c.pc=0xd060; n=4; break;
    case 0xd043: cmp_x(&c,10); c.pc=0xd045; n=2; break;
    case 0xd045: BR(!(c.p&2u),0xd064,0xd047); break;
    /* $D047 is an external JSR. The caller must execute it. */
    case 0xd04a: BR(c.p&2u,0xd052,0xd04c); break;
    case 0xd04c: IMM_A(5); c.pc=0xd04e; n=2; break;
    case 0xd04e: IMM_X(15); c.pc=0xd050; n=2; break;
    case 0xd050: c.pc=0xd060; n=4; break;
    case 0xd052: LOAD_A(0x20b9); c.pc=0xd054; n=4; break;
    case 0xd054: cmp_a(&c,0xfa); c.pc=0xd056; n=2; break;
    case 0xd056: BR(c.p&2u,0xd03d,0xd058); break;
    case 0xd058: cmp_a(&c,0xfa); c.pc=0xd05a; n=2; break;
    case 0xd05a: BR(!(c.p&2u),0xd064,0xd05c); break;
    case 0xd05c: IMM_A(8); c.pc=0xd05e; n=2; break;
    case 0xd05e: IMM_X(3); c.pc=0xd060; n=2; break;
    default: return false;
    }
#undef LOAD_A
#undef LOAD_X
#undef IMM_A
#undef IMM_X
#undef BR
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_cf91_range_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    const uint8_t call[]={0x20,jp?0xfb:0xfd,0x58};
    const uint8_t entry[]={0xa0,0xfa,0x80,0xe7};
    const uint8_t setup[]={0x84,0x8a,0xc8,0x80,0xdb};
    const uint8_t predicate[]={0xc8,0x84,0x8b,0xc5,0x8a,0x90,0x07,
        0xc5,0x8b,0xb0,0x03,0xa9,0x01,0x60,0xa9,0x00,0x60};
    uint16_t delta=jp?0u:2u, start=(uint16_t)(0x58fbu+delta);
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_startup_cf91_frame(b,jp) ||
        !code(b,0x21ec,(const uint8_t[]){jp?0x77:0x7d,0x45},2) ||
        !code(b,0xd047,call,sizeof call) ||
        !code(b,start,entry,sizeof entry) ||
        !code(b,(uint16_t)(0x58e6u+delta),setup,sizeof setup) ||
        !code(b,(uint16_t)(0x58c6u+delta),predicate,sizeof predicate))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0;
    if (c.pc==0xd047u) {
        if (c.sp!=0xebu || !push(b,&c,0xd0) || !push(b,&c,0x49)) return false;
        c.pc=start; n=7;
    } else {
        if (c.sp!=0xe9u || !code(b,0x21ea,(const uint8_t[]){0x49,0xd0},2))
            return false;
        /* Regional addresses differ by two throughout this bounded path. */
        switch ((uint16_t)(c.pc-delta)) {
        case 0x58fb: c.y=0xfa; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0x58fd: c.pc=(uint16_t)(0x58e6u+delta); n=4; break;
        case 0x58e6: if (!wr(b,0x208a,c.y)) return false; c.pc+=2; n=4; break;
        case 0x58e8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x58e9: c.pc=(uint16_t)(0x58c6u+delta); n=4; break;
        case 0x58c6: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x58c7: if (!wr(b,0x208b,c.y)) return false; c.pc+=2; n=4; break;
        case 0x58c9: {
            uint8_t v; if (!rd(b,0x208a,&v)) return false;
            cmp_a(&c,v); c.pc+=2; n=4; break;
        }
        case 0x58cb: c.pc=(uint16_t)((c.p&1u?0x58cdu:0x58d4u)+delta);
            n=(c.p&1u)?2:4; break;
        case 0x58cd: {
            uint8_t v; if (!rd(b,0x208b,&v)) return false;
            cmp_a(&c,v); c.pc+=2; n=4; break;
        }
        case 0x58cf: c.pc=(uint16_t)((c.p&1u?0x58d4u:0x58d1u)+delta);
            n=(c.p&1u)?4:2; break;
        case 0x58d1: case 0x58d4:
            c.a=(uint8_t)((uint16_t)(c.pc-delta)==0x58d1u); nz(&c,c.a);
            c.pc+=2; n=2; break;
        case 0x58d3: case 0x58d6: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        }
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

static void add_a(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}

bool theron_v1_startup_cf91_post_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_startup_cf91_frame(b,jp) ||
        !code(b,0x21ec,(const uint8_t[]){jp?0x77:0x7d,0x45},2) ||
        !digest(b,0xd060,0x57u,jp?UINT32_C(0x1d862e66):UINT32_C(0x4e882d28)))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    uint16_t low=jp?0x299fu:0x29a0u, high=jp?0x29a3u:0x29a4u;
    uint16_t row=jp?0x29d7u:0x29d8u;
    bool sub=c.pc>=0xd0a8u && c.pc<=0xd0b6u;
    if (sub) {
        if (c.sp!=0xe9u || !rd(b,0x21eau,&lo) || !rd(b,0x21ebu,&hi) ||
            hi!=0xd0u || (lo!=0x9bu && lo!=0x9du && lo!=0x9fu)) return false;
    } else if (c.sp!=0xebu) return false;
#define R(a,vp) do { if (!rd(b,(a),(vp))) return false; } while (0)
#define W(a,vv) do { if (!wr(b,(a),(vv))) return false; } while (0)
#define BR(test,t,f) do { if (test) { c.pc=(t); n=4; } else { c.pc=(f); n=2; } } while (0)
    switch (c.pc) {
    case 0xd060: W(0x20b7,c.a); c.pc=0xd062; n=4; break;
    case 0xd062: W(0x20b6,c.x); c.pc=0xd064; n=4; break;
    case 0xd064: R(0x20b6,&c.a); nz(&c,c.a); c.pc=0xd066; n=4; break;
    case 0xd066: BR(c.p&2u,0xd0a7,0xd068); break;
    case 0xd068:
        R(0x20b8,&v); c.pc=(v&0x80u)?0xd06b:0xd070;
        n=(v&0x80u)?6:8; break;
    case 0xd06b: c.a^=0xffu; nz(&c,c.a); c.pc=0xd06d; n=2; break;
    case 0xd06d: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xd06e: W(0x20b6,c.a); c.pc=0xd070; n=4; break;
    case 0xd070: R(0x20b7,&c.x); nz(&c,c.x); c.pc=0xd072; n=4; break;
    case 0xd072: cmp_x(&c,8); c.pc=0xd074; n=2; break;
    case 0xd074: BR(!(c.p&2u),0xd090,0xd076); break;
    case 0xd076: R(0x20bb,&c.x); nz(&c,c.x); c.pc=0xd078; n=4; break;
    case 0xd078: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xd079: R((uint16_t)(low+c.x),&v); add_a(&c,v); c.pc=0xd07c; n=5; break;
    case 0xd07c: W((uint16_t)(low+c.x),c.a); c.pc=0xd07f; n=5; break;
    case 0xd07f:
        R(0x20b6,&v); c.pc=(v&0x80u)?0xd082:0xd089;
        n=(v&0x80u)?6:8; break;
    case 0xd082: BR(c.p&1u,0xd0a0,0xd084); break;
    case 0xd084: R((uint16_t)(high+c.x),&v); --v;
        W((uint16_t)(high+c.x),v); nz(&c,v); c.pc=0xd087; n=7; break;
    case 0xd087: c.pc=0xd0a0; n=4; break;
    case 0xd089: BR(!(c.p&1u),0xd0a0,0xd08b); break;
    case 0xd08b: R((uint16_t)(high+c.x),&v); ++v;
        W((uint16_t)(high+c.x),v); nz(&c,v); c.pc=0xd08e; n=7; break;
    case 0xd08e: c.pc=0xd0a0; n=4; break;
    case 0xd090: cmp_x(&c,7); c.pc=0xd092; n=2; break;
    case 0xd092: BR(c.p&1u,0xd0a0,0xd094); break;
    case 0xd094: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xd095: R(0x20bb,&c.x); nz(&c,c.x); c.pc=0xd097; n=4; break;
    /* $D097 and $D0A4 are external calls. */
    case 0xd09a: case 0xd09c: case 0xd09e: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=0xd0a8; n=8; break;
    }
    case 0xd0a0: R(0x20bb,&c.x); nz(&c,c.x); c.pc=0xd0a2; n=4; break;
    case 0xd0a2: c.a=10; nz(&c,c.a); c.pc=0xd0a4; n=2; break;
    case 0xd0a7: case 0xd0b6:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    case 0xd0a8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xd0a9: R(0x20b6,&c.a); nz(&c,c.a); c.pc=0xd0ab; n=4; break;
    case 0xd0ab: R((uint16_t)(row+c.y),&v); add_a(&c,v); c.pc=0xd0ae; n=5; break;
    case 0xd0ae: W((uint16_t)(row+c.y),c.a); c.pc=0xd0b1; n=5; break;
    case 0xd0b1: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xd0b2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xd0b3: add_a(&c,0x1c); c.pc=0xd0b5; n=2; break;
    case 0xd0b5: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    default: return false;
    }
#undef R
#undef W
#undef BR
    *cpu=c; *cycles=n; return true;
}

/* The selected builder calls the shared MPR3 mapper. Keep its temporary
 * PHP/PHA stack and the two return words visible at instruction boundaries. */
bool theron_v1_startup_cf91_builder_map_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    uint16_t builder=jp?0x5142u:0x5147u, mapper=jp?0x44e7u:0x44edu;
    const uint8_t call[]={0x20,jp?0x0c:0x11,0x51,0xaa,0xa9,0x0c,
        0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),0xda};
    const uint8_t code_bytes[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_startup_cf91_frame(b,jp) ||
        !code(b,builder,call,sizeof call) || !code(b,mapper,code_bytes,sizeof code_bytes))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t lo,hi,v;
    if (c.pc==builder+6u || c.pc==builder+51u) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        bool nested=c.sp==0xe3u && theron_v1_startup_cf91_nested_frame(b,jp) &&
            code(b,0x21e4,(const uint8_t[]){jp?0xc9:0xce,0x51},2);
        if ((!nested && (c.sp!=0xe9u || !code(b,0x21ea,(const uint8_t[]){0xbc,0xcf},2))) ||
            (c.pc==builder+51u && !code(b,c.pc,
                (const uint8_t[]){0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),0x60},4)) ||
            !push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=mapper; n=7;
    } else {
        unsigned off=(uint16_t)(c.pc-mapper);
        if (off!=0 && off!=1 && off!=2 && off!=3 && off!=5 && off!=7 && off!=8 && off!=9)
            return false;
        unsigned extra=off==0 || off==9?0u:off==1 || off==8?1u:2u;
        bool nested=c.sp==(uint8_t)(0xe1u-extra) && theron_v1_startup_cf91_nested_frame(b,jp) &&
            code(b,0x21e4,(const uint8_t[]){jp?0xc9:0xce,0x51},2);
        if (!nested && c.sp!=(uint8_t)(0xe7u-extra)) return false;
        uint16_t at=(uint16_t)(0x2100u|(uint8_t)(c.sp+extra+1u));
        const uint8_t first_frame[]={(uint8_t)(builder+8u),(uint8_t)((builder+8u)>>8),0xbc,0xcf};
        const uint8_t second_frame[]={(uint8_t)(builder+53u),(uint8_t)((builder+53u)>>8),0xbc,0xcf};
        if (nested) {
            if (!(code(b,at,first_frame,2) ||
                (code(b,builder+51u,(const uint8_t[]){0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),0x60},4) &&
                 code(b,at,second_frame,2)))) return false;
        } else if (!code(b,at,first_frame,sizeof first_frame) &&
            !(code(b,builder+51u,(const uint8_t[]){0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),0x60},4) &&
              code(b,at,second_frame,sizeof second_frame))) return false;
        switch(off) {
        case 0: if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
        case 1: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: {
            if (!rd(b,0x2000,&v)) return false;
            unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
                ((~(c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
            c.a=r; nz(&c,r); c.pc+=2; n=4; break;
        }
        case 5: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
            c.pc+=2; n=5; break;
        case 7: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
        case 8: if (!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected builder saves X across the product routine. The table reads
 * use the newly mapped MPR3, so they must occur after the mapper's RTS. */
bool theron_v1_startup_cf91_project_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    uint16_t base=jp?0x514bu:0x5150u, first=jp?0x69e3u:0x69b7u;
    uint16_t lo=jp?0x69f3u:0x69c7u, hi=jp?0x6a03u:0x69d7u;
    uint16_t bank=jp?0x6a13u:0x69e7u, product=jp?0x59b9u:0x59bbu;
    uint16_t mapper=jp?0x44e7u:0x44edu;
    const uint8_t bytes[]={0xda,0xbd,(uint8_t)first,(uint8_t)(first>>8),
        0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,0x29,3,
        0x85,0x15,0x20,(uint8_t)product,(uint8_t)(product>>8),0xfa,
        0xbd,(uint8_t)lo,(uint8_t)(lo>>8),0x18,0x65,0x1a,0x85,0x3a,
        0xbd,(uint8_t)hi,(uint8_t)(hi>>8),0x65,0x1b,0x85,0x3b,
        0xbd,(uint8_t)bank,(uint8_t)(bank>>8),0x85,0x3c,
        0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),0x60};
    bool nested=cpu && (cpu->sp==0xe2u || cpu->sp==0xe3u) &&
        theron_v1_startup_cf91_nested_frame(b,jp) &&
        code(b,0x21e4,(const uint8_t[]){jp?0xc9:0xce,0x51},2);
    uint8_t base_sp=nested?0xe3u:0xe9u;
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_startup_cf91_frame(b,jp) || !code(b,base,bytes,sizeof bytes) ||
        (!nested && !code(b,0x21ea,(const uint8_t[]){0xbc,0xcf},2))) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base), n=0;
    uint8_t v,l,h;
    if (off==0u) {
        if (c.sp!=base_sp || c.x>15u || !push(b,&c,c.x)) return false;
        ++c.pc; n=3;
    } else {
        if (off<=21u) {
            if (c.sp!=(uint8_t)(base_sp-1u) || !rd(b,(uint16_t)(0x2100u|base_sp),&v) || v>15u) return false;
        } else if (c.sp!=base_sp) return false;
        switch (off) {
        case 1: case 22: case 30: case 37: {
            uint16_t table=off==1u?first:off==22u?lo:off==30u?hi:bank;
            if (!rd(b,(uint16_t)(table+c.x),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 4: case 6: case 10: case 16: case 28: case 35: case 40: {
            uint8_t addr=off==4u?0x16:off==6u?0x17:off==10u?0x14:
                off==16u?0x15:off==28u?0x3a:off==35u?0x3b:0x3c;
            if (!wr(b,(uint16_t)(0x2000u|addr),off==6u?0:c.a)) return false;
            c.pc+=2; n=4; break;
        }
        case 8: case 12:
            if (!rd(b,off==8u?0x2036:0x2037,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 14: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 18: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=product; n=7; break;
        }
        case 21:
            if (!pop(b,&c,&c.x)) return false;
            nz(&c,c.x); ++c.pc; n=4; break;
        case 25: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 26: case 33: {
            if (!rd(b,off==26u?0x201a:0x201b,&v)) return false;
            uint8_t a=c.a; unsigned sum=a+v+(c.p&1u); c.a=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
                ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u));
            nz(&c,c.a); c.pc+=2; n=4; break;
        }
        case 42: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=mapper; n=7; break;
        }
        case 45:
            if (!pop(b,&c,&l) || !pop(b,&c,&h)) return false;
            c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected scene keeps its $4577/$CC94 far frame below the
 * predicate's JSR return. The older $D047 caller has a different frame. */
static bool selected_range_frame(TheronV1SceneColdMappedBus *b,bool jp,
    uint8_t sp,unsigned depth)
{
    const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x94:0xa7,0xcc,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
        jp?0x04:0x07,0x42,0x3f,0x40};
    uint8_t v;
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
        b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
        !rd(b,0x4036,&v) || v!=(jp?0x4a:0x50)) return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth+1u+i)),&v) ||
            v!=frame[i]) return false;
    return true;
}
bool theron_v1_startup_selected_range_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    uint16_t delta=jp?0u:2u, caller=jp?0xd85du:0xd870u;
    uint16_t entry=(uint16_t)(0x58e4u+delta);
    const uint8_t prefix[]={0xa5,0xb9,0x20,(uint8_t)entry,0x58,0xf0,0x09};
    const uint8_t setup[]={0xa0,0x0e,0x84,0x8a,0xc8,0x80,0xdb};
    const uint8_t predicate[]={0xc8,0x84,0x8b,0xc5,0x8a,0x90,0x07,
        0xc5,0x8b,0xb0,0x03,0xa9,0x01,0x60,0xa9,0x00,0x60};
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !code(b,caller,prefix,sizeof prefix) ||
        !code(b,entry,setup,sizeof setup) ||
        !code(b,(uint16_t)(0x58c6u+delta),predicate,sizeof predicate))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    if (c.sp==0xf2u && selected_range_frame(b,jp,c.sp,0u)) {
        switch ((uint16_t)(c.pc-caller)) {
        case 0:
            if (!rd(b,0x20b9,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: {
            uint16_t raw=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw))
                return false;
            c.pc=entry; n=7; break;
        }
        case 5:
            if (c.p&2u) { c.pc=(uint16_t)(c.pc+2u+9u); n=4; }
            else { c.pc+=2; n=2; }
            break;
        default: return false;
        }
    } else {
        const uint8_t ret[]={(uint8_t)(caller+4u),(uint8_t)((caller+4u)>>8)};
        if (c.sp!=0xf0u || !selected_range_frame(b,jp,c.sp,2u) ||
            !code(b,0x21f1,ret,2)) return false;
        if (c.pc==entry) { c.y=0x0e; nz(&c,c.y); c.pc+=2; n=2; }
        else if (c.pc==entry+2u) {
            if (!wr(b,0x208a,c.y)) return false;
            c.pc+=2; n=4;
        } else if (c.pc==entry+4u) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
        else if (c.pc==entry+5u) { c.pc=(uint16_t)(0x58c6u+delta); n=4; }
        else switch ((uint16_t)(c.pc-delta)) {
        case 0x58c6: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x58c7:
            if (!wr(b,0x208b,c.y)) return false;
            c.pc+=2; n=4; break;
        case 0x58c9: case 0x58cd:
            if (!rd(b,c.pc-delta==0x58c9?0x208a:0x208b,&v)) return false;
            cmp_a(&c,v); c.pc+=2; n=4; break;
        case 0x58cb:
            c.pc=(uint16_t)((c.p&1u?0x58cdu:0x58d4u)+delta);
            n=(c.p&1u)?2:4; break;
        case 0x58cf:
            c.pc=(uint16_t)((c.p&1u?0x58d4u:0x58d1u)+delta);
            n=(c.p&1u)?4:2; break;
        case 0x58d1: case 0x58d4:
            c.a=(uint8_t)((uint16_t)(c.pc-delta)==0x58d1u); nz(&c,c.a);
            c.pc+=2; n=2; break;
        case 0x58d3: case 0x58d6:
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected classifier's second call reads through the pointer helper.
 * That helper calls the builder again with A/Y and X saved on the stack. */
bool theron_v1_startup_cf91_secondary_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    uint16_t wrap=jp?0x52c3u:0x52c8u, reader=jp?0x51c5u:0x51cau;
    uint16_t builder=jp?0x5142u:0x5147u;
    const uint8_t wrapper[]={0xa9,3,0x20,(uint8_t)reader,(uint8_t)(reader>>8),0x29,1,0x60};
    const uint8_t readcode[]={0x48,0xda,0x20,(uint8_t)builder,(uint8_t)(builder>>8),
        0xfa,0x7a,0xb1,0x3a,0x60};
    const uint8_t call[]={0x20,(uint8_t)wrap,(uint8_t)(wrap>>8),0xf0,0x06};
    if (!cpu || !cycles || (cpu->p&0x28u) || !theron_v1_startup_cf91_frame(b,jp) ||
        !code(b,wrap,wrapper,sizeof wrapper) || !code(b,reader,readcode,sizeof readcode) ||
        !code(b,0xcfbd,call,sizeof call) ||
        !code(b,0x21ea,(const uint8_t[]){0xbf,0xcf},2)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0; uint8_t lo,hi,v;
    if (c.pc>=wrap && c.pc<=wrap+7u) {
        unsigned off=(uint16_t)(c.pc-wrap);
        if (c.sp!=0xe9u) return false;
        switch(off) {
        case 0: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 2: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=reader; n=7; break;
        }
        case 5: c.a&=1u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 7: if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
    } else if (c.pc==0xcfc0u) {
        if (c.sp!=0xebu) return false;
        c.pc=(c.p&2u)?0xcfc8u:0xcfc2u; n=(c.p&2u)?4:2;
    } else if (c.pc>=0xcfc2u && c.pc<=0xcfc6u) {
        const uint8_t fallback[]={0xa9,0x00,0xa2,0xfd,0x80,0x1e};
        if (c.sp!=0xebu || !code(b,0xcfc2,fallback,sizeof fallback)) return false;
        switch(c.pc) {
        case 0xcfc2: c.a=0; nz(&c,c.a); c.pc=0xcfc4; n=2; break;
        case 0xcfc4: c.x=0xfd; nz(&c,c.x); c.pc=0xcfc6; n=2; break;
        case 0xcfc6: c.pc=0xcfe6; n=4; break;
        default: return false;
        }
    } else {
        unsigned off=(uint16_t)(c.pc-reader);
        uint8_t sp=off==0u || off==7u || off==9u?0xe7u:
            off==1u || off==6u?0xe6u:0xe5u;
        if (off>9u || c.sp!=sp || !code(b,0x21e8,(const uint8_t[]){
            (uint8_t)(wrap+4u),(uint8_t)((wrap+4u)>>8)},2)) return false;
        switch(off) {
        case 0: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 1: if (!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
        case 2: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=builder; n=7; break;
        }
        case 5: if (!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
        case 6: if (!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; break;
        case 7:
            if (!rd(b,0x203a,&lo) || !rd(b,0x203b,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&v)) return false;
            c.a=v; nz(&c,c.a); c.pc+=2; n=7; break;
        case 9: if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}
