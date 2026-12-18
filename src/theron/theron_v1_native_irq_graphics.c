#include "theron_v1_native_irq_graphics.h"

/* Original JP $4D0 / US $4D1 raw sector offset $153. The dispatcher resides in
 * MPR2 while it changes MPR3..6. Calls execute in their own source owners. */
static const uint8_t code[]={
    0x43,0x08,0x48,0x43,0x10,0x48,0x43,0x20,0x48,0x43,0x40,0x48,
    0xad,0x0a,0x30,0x53,0x08,0x1a,0x53,0x10,0x1a,0x53,0x20,0x1a,
    0x53,0x40,0xad,0x00,0x00,0x48,0xa6,0x5a,0xf0,0x03,0x4c,0xe2,
    0x49,0x89,0x04,0xd0,0x03,0x4c,0x75,0x49,0x20,0x2b,0x5e,0x4c,
    0xe2,0x49,0x89,0x20,0xd0,0x03,0x4c,0xe2,0x49,0xad,0x69,0x3b,
    0xf0,0x03,0x20,0xe4,0x5c,0x20,0xb0,0x4b,0x09,0x00,0xd0,0x06,
    0xad,0xc3,0x47,0x0a,0x90,0x29,0x03,0x08,0xad,0x10,0x22,0x8d,
    0x02,0x00,0xad,0x11,0x22,0x8d,0x03,0x00,0xad,0x78,0x3b,0xd0,
    0x10,0x03,0x07,0xad,0x0c,0x22,0x8d,0x02,0x00,0xad,0x0d,0x22,
    0x8d,0x03,0x00,0x80,0x06,0x03,0x07,0x13,0x00,0x23,0x00,0x20,
    0xde,0x56,0x20,0x3d,0x56,0x20,0xf1,0x50,0xad,0xc3,0x47,0x0a,
    0x90,0x03,0x20,0xfa,0x49,0x20,0x11,0x51,0x20,0x0a,0x57,0x64,
    0x59,0xad,0x78,0x3b,0xf0,0x09,0x03,0x07,0x13,0x00,0x23,0x00,
    0x9c,0x79,0x3b,0x68,0x29,0x20,0xf0,0x06,0xee,0x33,0x3b,0xee,
    0x49,0x22,0x68,0x53,0x40,0x68,0x53,0x20,0x68,0x53,0x10,0x68,
    0x53,0x08,0x60,
};
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return rd(b,(uint16_t)(0x2100u|++c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static unsigned length(uint8_t op)
{
    switch (op) {
    case 0x43: case 0x53: case 0xa6: case 0x89: case 0xf0: case 0xd0:
    case 0x90: case 0x09: case 0x03: case 0x13: case 0x23: case 0x80:
    case 0x29: case 0x64: return 2;
    case 0xad: case 0x8d: case 0x4c: case 0x20: case 0xee: case 0x9c: return 3;
    case 0x48: case 0x68: case 0x1a: case 0x0a: case 0x60: return 1;
    default: return 0;
    }
}
/* $49FA is entered by the JSR at $49C9 while the graphics banks
 * are mapped. The two callees retain their actual source return frames. */
static bool scene_dispatch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x51,0xf0,0x03,0x20,0x09,0x4a,
        0xa5,0x50,0xf0,0x03,0x20,0x84,0x4a,0x60};
    uint8_t v,lo,hi;
    if (b->mpr[2]!=0x82 || b->mpr[0]!=0xff || !rd(b,0x2100u|(uint8_t)(cpu->sp+1u),&lo) ||
        !rd(b,0x2100u|(uint8_t)(cpu->sp+2u),&hi) || lo!=0xcb || hi!=0x49)
        return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x49fau+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x49fa: case 0x4a01:
        if (!rd(b,c.pc==0x49fa ? 0x2051 : 0x2050,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x49fc: case 0x4a03:
        if (c.p&2u) { c.pc+=5; n=4; }
        else { c.pc+=2; n=2; }
        break;
    case 0x49fe: case 0x4a05: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0x49fe ? 0x4a09 : 0x4a84; n=7; break;
    }
    case 0x4a08:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
static const uint8_t code_4a09[]={
    0xad,0xd3,0x47,0xf0,0x48,0x20,0x32,0x49,0x03,0x00,0xad,0xdb,0x47,0x8d,0x02,0x00,
    0xad,0xdc,0x47,0x8d,0x03,0x00,0x03,0x02,0xa2,0x20,0xc2,0xb9,0xe0,0x47,0x8d,0x02,
    0x00,0xc8,0xb9,0xe0,0x47,0x8d,0x03,0x00,0xc8,0xca,0xd0,0x1d,0xad,0xd8,0x47,0x85,
    0x3b,0xad,0xd5,0x47,0x85,0x3a,0x20,0x24,0x4b,0xa2,0x20,0x03,0x00,0xa5,0x3c,0x8d,
    0x02,0x00,0xa5,0x3d,0x8d,0x03,0x00,0x03,0x02,0xc0,0x40,0xd0,0xce,0xad,0xbc,0x47,
    0x85,0x38,0xad,0xbd,0x47,0x85,0x39,0xa5,0x38,0x05,0x39,0xf0,0x10,0xa5,0x38,0xd0,
    0x02,0xc6,0x39,0xc6,0x38,0xd0,0x06,0xa5,0x39,0xd0,0x02,0x64,0x51,0xa5,0x38,0x8d,
    0xbc,0x47,0xa5,0x39,0x8d,0xbd,0x47,0x9c,0xd3,0x47,0x60
};
static const uint8_t code_4b24[]={
    0x64,0x3c,0xa5,0x3b,0x4a,0x66,0x3c,0x4a,0x66,0x3c,0x85,0x3d,0xa5,0x3a,0x18,0x65,
    0x3c,0x85,0x3c,0x90,0x02,0xe6,0x3d,0x60
};

/* $4A09 updates the VDC from the live scene tables. Its $4B24
 * helper and $4932 port setup retain the caller's source stack. */
static const uint8_t code_4a84[]={
    0xad,0xd4,0x47,0xf0,0x6d,0x20,0x1f,0x49,0x03,0x00,0xad,0x75,0x3b,0x85,0x39,0xad,
    0x74,0x3b,0x0a,0x26,0x39,0x0a,0x26,0x39,0x0a,0x26,0x39,0x18,0x6d,0xdb,0x47,0x8d,
    0x02,0x00,0xa5,0x39,0x6d,0xdc,0x47,0x8d,0x03,0x00,0x03,0x02,0xad,0xd8,0x47,0x18,
    0x6d,0x7a,0x3b,0x85,0x38,0xad,0x7a,0x3b,0x0a,0xa8,0xae,0x7b,0x3b,0xb9,0x20,0x48,
    0x8d,0x02,0x00,0xc8,0xb9,0x20,0x48,0x8d,0x03,0x00,0xc8,0xe6,0x38,0xa9,0x20,0xc5,
    0x38,0xd0,0x1c,0xad,0x7a,0x3b,0x85,0x3b,0xad,0xd5,0x47,0x85,0x3a,0x44,0x41,0x64,
    0x38,0x03,0x00,0xa5,0x3c,0x8d,0x02,0x00,0xa5,0x3d,0x8d,0x03,0x00,0x03,0x02,0xca,
    0xd0,0xcb,0xad,0xba,0x47,0x85,0x38,0xad,0xbb,0x47,0x85,0x39,0xa5,0x38,0x05,0x39,
    0xf0,0x10,0xa5,0x38,0xd0,0x02,0xc6,0x39,0xc6,0x38,0xd0,0x06,0xa5,0x39,0xd0,0x02,
    0x64,0x50,0xa5,0x38,0x8d,0xba,0x47,0xa5,0x39,0x8d,0xbb,0x47,0x9c,0xd4,0x47,0x60
};
static bool scene_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==ret;
}
bool theron_v1_native_irq_scene_owns(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    if (!b || !b->bound || !c || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x82 || b->mpr[7]!=0 || (c->p&0x28u)) return false;
    if (c->pc>=0x4a84 && c->pc<=0x4b23) return scene_frame(b,c->sp,0,0x4a07);
    if (c->pc>=0x491f && c->pc<=0x4931)
        return scene_frame(b,c->sp,0,0x4a8b) && scene_frame(b,c->sp,2,0x4a07);
    if (c->pc>=0x4a09 && c->pc<=0x4a83) return scene_frame(b,c->sp,0,0x4a00);
    if (c->pc>=0x4b24 && c->pc<=0x4b3b)
        return (scene_frame(b,c->sp,0,0x4a41) && scene_frame(b,c->sp,2,0x4a00)) ||
            (scene_frame(b,c->sp,0,0x4ae2) && scene_frame(b,c->sp,2,0x4a07));
    if (c->pc>=0x4932 && c->pc<=0x4942)
        return scene_frame(b,c->sp,0,0x4a10) && scene_frame(b,c->sp,2,0x4a00);
    return false;
}
static unsigned scene_len(uint8_t op)
{
    switch(op) {
    case 0xad: case 0x8d: case 0xb9: case 0x20: case 0x9c:
    case 0x6d: case 0xae: return 3;
    case 0xf0: case 0x03: case 0xa2: case 0xd0: case 0x85: case 0xa5:
    case 0xc0: case 0x05: case 0xc6: case 0x64: case 0x66: case 0x65:
    case 0x90: case 0xe6: case 0x29: case 0x26: case 0xa9: case 0xc5:
    case 0x44: case 0x09: return 2;
    case 0xc2: case 0xc8: case 0xca: case 0x60: case 0x4a: case 0x18:
    case 0x0a: case 0xa8:
        return 1;
    default: return 0;
    }
}
static bool scene_code_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t port[]={0x03,0x05,0xa5,0xf3,0x8d,0x02,0x00,
        0xa5,0xf4,0x29,0x07,0x85,0xf4,0x8d,0x03,0x00,0x60};
    static const uint8_t port_491f[]={0x03,0x05,0xa5,0xf3,0x8d,0x02,0x00,
        0xa5,0xf4,0x29,0x07,0x09,0x10,0x85,0xf4,0x8d,0x03,0x00,0x60};
    const uint8_t *code;
    unsigned base,size;
    if (cpu->pc>=0x4a84 && cpu->pc<=0x4b23) {
        code=code_4a84; base=0x4a84; size=sizeof code_4a84;
    } else if (cpu->pc>=0x491f && cpu->pc<=0x4931) {
        code=port_491f; base=0x491f; size=sizeof port_491f;
    } else if (cpu->pc>=0x4a09 && cpu->pc<=0x4a83) {
        code=code_4a09; base=0x4a09; size=sizeof code_4a09;
    } else if (cpu->pc>=0x4b24 && cpu->pc<=0x4b3b) {
        code=code_4b24; base=0x4b24; size=sizeof code_4b24;
    } else { code=port; base=0x4932; size=sizeof port; }
    unsigned off=0;
    while (base+off<cpu->pc && off<size) {
        unsigned len=scene_len(code[off]); if (!len) return false; off+=len;
    }
    if (base+off!=cpu->pc || off>=size) return false;
    unsigned len=scene_len(code[off]);
    /* Port's AND immediate and VDC store are checked here as well. */
    if (!len && code[off]==0x29) len=2;
    if (!len || off+len>size) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<len;i++)
        if (!rd(b,(uint16_t)(cpu->pc+i),&v) || v!=code[off+i]) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t op=code[off],imm=len>=2 ? code[off+1] : 0;
    uint16_t addr=len==3 ? (uint16_t)(imm|((uint16_t)code[off+2]<<8)) : 0;
    uint16_t next=(uint16_t)(c.pc+len);
    unsigned n;
    switch(op) {
    case 0xad: case 0xb9:
        if (!rd(b,(uint16_t)(addr+(op==0xb9 ? c.y : 0)),&c.a)) return false;
        nz(&c,c.a); n=5; break;
    case 0xa5:
        if (!rd(b,(uint16_t)(0x2000u|imm),&c.a)) return false;
        nz(&c,c.a); n=4; break;
    case 0x85: case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|imm),op==0x85 ? c.a : 0)) return false;
        n=4; break;
    case 0x8d: case 0x9c:
        if (!wr(b,addr,op==0x8d ? c.a : 0)) return false;
        n=addr<0x0800u ? 6 : 5; break;
    case 0x03: if (!wr(b,0,imm)) return false; n=4; break;
    case 0xa2: c.x=imm; nz(&c,c.x); n=2; break;
    case 0xc2: c.y=0; n=2; break; /* CLY preserves P. */
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0xca: --c.x; nz(&c,c.x); n=2; break;
    case 0xc0:
        c.p=(uint8_t)((c.p&~1u)|(c.y>=imm ? 1u : 0u));
        nz(&c,(uint8_t)(c.y-imm)); n=2; break;
    case 0x05:
        if (!rd(b,(uint16_t)(0x2000u|imm),&v)) return false;
        c.a|=v; nz(&c,c.a); n=4; break;
    case 0x29: c.a&=imm; nz(&c,c.a); n=2; break;
    case 0x09: c.a|=imm; nz(&c,c.a); n=2; break;
    case 0xa9: c.a=imm; nz(&c,c.a); n=2; break;
    case 0xae: if (!rd(b,addr,&c.x)) return false; nz(&c,c.x); n=5; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); n=2; break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); n=2; break;
    case 0x26: {
        if (!rd(b,(uint16_t)(0x2000u|imm),&v)) return false;
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry);
        if (!wr(b,(uint16_t)(0x2000u|imm),v)) return false;
        nz(&c,v); n=6; break;
    }
    case 0xc5:
        if (!rd(b,(uint16_t)(0x2000u|imm),&v)) return false;
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        nz(&c,(uint8_t)(c.a-v)); n=4; break;
    case 0xc6: case 0xe6: case 0x66:
        if (!rd(b,(uint16_t)(0x2000u|imm),&v)) return false;
        if (op==0xc6) --v;
        else if (op==0xe6) ++v;
        else { uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(carry<<7)); }
        if (!wr(b,(uint16_t)(0x2000u|imm),v)) return false;
        nz(&c,v); n=6; break;
    case 0x4a:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x65: case 0x6d: {
        if (!rd(b,op==0x65 ? (uint16_t)(0x2000u|imm) : addr,&v)) return false;
        unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t result=(uint8_t)sum;
        bool ov=((~(c.a^v))&(c.a^result)&0x80u)!=0;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|(ov ? 0x40u : 0u));
        c.a=result; nz(&c,c.a); n=op==0x65 ? 4 : 5; break;
    }
    case 0xf0: case 0xd0: case 0x90: {
        bool take=op==0xf0 ? (c.p&2u)!=0 : op==0xd0 ? !(c.p&2u) : !(c.p&1u);
        if (take) next=(uint16_t)(next+(int8_t)imm);
        n=take ? 4 : 2; break;
    }
    case 0x44:
        if (!push(b,&c,(uint8_t)((next-1u)>>8)) || !push(b,&c,(uint8_t)(next-1u)))
            return false;
        next=(uint16_t)(next+(int8_t)imm); n=8; break;
    case 0x20:
        if (!push(b,&c,(uint8_t)((next-1u)>>8)) || !push(b,&c,(uint8_t)(next-1u))) return false;
        next=addr; n=7; break;
    case 0x60:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        next=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return false;
    }
    c.pc=next; *cpu=c; *cycles=n; return true;
}
bool theron_v1_native_irq_graphics_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[1]!=0xf8u)
        return false;
    if (theron_v1_native_irq_scene_owns(b,cpu)) return scene_code_step(b,cpu,cycles);
    if (cpu->pc>=0x49fau && cpu->pc<=0x4a08u) return scene_dispatch(b,cpu,cycles);
    if (cpu->pc<0x4943u ||
        cpu->pc>=0x49fau || (cpu->p&0x20u) || b->mpr[1]!=0xf8u) return false;
    unsigned off=0;
    while (off<(unsigned)(cpu->pc-0x4943u)) {
        unsigned n=length(code[off]);
        if (!n) return false;
        off+=n;
    }
    if (off!=(unsigned)(cpu->pc-0x4943u)) return false;
    unsigned len=length(code[off]);
    if (!len || off+len>sizeof code) return false;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!rd(b,(uint16_t)(cpu->pc+i),&v) || v!=code[off+i]) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t op=code[off],imm=len>=2 ? code[off+1] : 0;
    uint16_t addr=len==3 ? (uint16_t)(imm|((uint16_t)code[off+2]<<8)) : 0;
    uint16_t next=(uint16_t)(c.pc+len);
    unsigned n=0;
    switch (op) {
    case 0x43: case 0x53: {
        unsigned page=0;
        while (page<8 && imm!=(1u<<page)) ++page;
        if (page==8) return false;
        if (op==0x43) { c.a=b->mpr[page]; n=4; }
        else {
            if (!theron_v1_scene_cold_bus_set_mpr(b,page,c.a)) return false;
            n=5;
        }
        break;
    }
    case 0x48: if (!push(b,&c,c.a)) return false; n=3; break;
    case 0x68: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); n=4; break;
    case 0x1a: ++c.a; nz(&c,c.a); n=2; break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        nz(&c,c.a); n=2; break;
    case 0xad:
        if (!rd(b,addr,&c.a)) return false;
        nz(&c,c.a); n=addr<0x0800u ? 6 : 5; break;
    case 0xa6:
        if (!rd(b,(uint16_t)(0x2000u|imm),&c.x)) return false;
        nz(&c,c.x); n=4; break;
    case 0x89:
        c.p=(uint8_t)((c.p&~0xc2u)|(imm&0xc0u)|((c.a&imm) ? 0u : 2u));
        n=2; break;
    case 0x09: c.a|=imm; nz(&c,c.a); n=2; break;
    case 0x29: c.a&=imm; nz(&c,c.a); n=2; break;
    case 0xf0: case 0xd0: case 0x90: case 0x80: {
        bool take=op==0x80 || (op==0xf0 && (c.p&2u)) ||
            (op==0xd0 && !(c.p&2u)) || (op==0x90 && !(c.p&1u));
        if (take) next=(uint16_t)(next+(int8_t)imm);
        n=take ? 4 : 2; break;
    }
    case 0x4c: next=addr; n=4; break;
    case 0x20:
        if (!push(b,&c,(uint8_t)((next-1u)>>8)) ||
            !push(b,&c,(uint8_t)(next-1u))) return false;
        next=addr; n=7; break;
    case 0x03: case 0x13: case 0x23:
        if (!wr(b,(uint16_t)(op==0x03 ? 0 : op==0x13 ? 2 : 3),imm)) return false;
        n=4; break;
    case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|imm),0)) return false;
        n=4; break;
    case 0x8d: case 0x9c:
        if (!wr(b,addr,op==0x8d ? c.a : 0)) return false;
        n=addr<0x0800u ? 6 : 5; break;
    case 0xee:
        if (!rd(b,addr,&v)) return false;
        ++v;
        if (!wr(b,addr,v)) return false;
        nz(&c,v); n=7; break;
    case 0x60: {
        uint8_t lo,hi;
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        next=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return false;
    }
    c.pc=next; *cpu=c; *cycles=n; return true;
}
