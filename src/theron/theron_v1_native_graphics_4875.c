#include "theron_v1_native_graphics_4875.h"
static const uint8_t code[]={
    0xc6,0x5a,0x44,0x2d,0x03,0x05,0xa5,0xf3,0x29,0x3b,0x85,0xf3,0x8d,0x02,0x00,
    0x9c,0x78,0x3b,0xa9,0xff,0x8d,0x70,0x3b,0x8d,0x71,0x3b,0x8d,0x72,0x3b,
    0x8d,0x73,0x3b,0x9c,0x74,0x3b,0x9c,0x75,0x3b,0x9c,0x76,0x3b,0xa9,0x01,
    0x8d,0x77,0x3b,0x64,0x5a,0x60,0x9c,0x33,0x3b,0xad,0x33,0x3b,0xf0,0xfb,0x60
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
static bool stack(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t v)
{
    uint8_t x;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) && x==v;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static unsigned len(uint8_t op)
{
    switch (op) {
    case 0xc6: case 0x44: case 0x03: case 0xa5: case 0x29: case 0x85:
    case 0xa9: case 0x64: case 0xf0: return 2;
    case 0x8d: case 0x9c: case 0xad: return 3;
    case 0x60: return 1;
    default: return 0;
    }
}
bool theron_v1_native_graphics_4875_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0)
        return false;
    uint16_t pc=cpu->pc;
    if (pc<0x4875 || pc>=0x4875+sizeof code) return false;
    unsigned off=0;
    while (off<(unsigned)(pc-0x4875)) {
        unsigned n=len(code[off]); if (!n) return false; off+=n;
    }
    if (off!=(unsigned)(pc-0x4875)) return false;
    unsigned n=len(code[off]);
    if (!n || off+n>sizeof code) return false;
    bool sub=pc>=0x48a6;
    unsigned k=sub ? 2u : 0u;
    if ((sub && !((stack(b,cpu->sp,0,0x78) || stack(b,cpu->sp,0,0x63)) &&
                 stack(b,cpu->sp,1,0x48))) ||
        !stack(b,cpu->sp,k,0xd4) || !stack(b,cpu->sp,k+1,0x3a) ||
        !stack(b,cpu->sp,k+2,0x6b) || !stack(b,cpu->sp,k+3,0x6a) ||
        !stack(b,cpu->sp,k+4,0x69) || !stack(b,cpu->sp,k+5,0x81) ||
        !stack(b,cpu->sp,k+6,0x80) ||
        !((stack(b,cpu->sp,k+7,0x4b) && stack(b,cpu->sp,k+8,0x46)) ||
          (stack(b,cpu->sp,k+7,0xf4) && stack(b,cpu->sp,k+8,0x45)))) return false;
    uint8_t v;
    for (unsigned i=0;i<n;i++)
        if (!rd(b,(uint16_t)(pc+i),&v) || v!=code[off+i]) return false;
    uint8_t op=code[off],arg=n>1 ? code[off+1] : 0;
    uint16_t addr=n==3 ? (uint16_t)(arg|((uint16_t)code[off+2]<<8)) : arg;
    TheronV1ColdCpu c=*cpu;
    uint16_t next=(uint16_t)(pc+n);
    unsigned ticks;
    switch (op) {
    case 0xc6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        --v; if (!wr(b,(uint16_t)(0x2000u|arg),v)) return false;
        nz(&c,v); ticks=6; break;
    case 0x44:
        if (!push(b,&c,(uint8_t)((next-1u)>>8)) ||
            !push(b,&c,(uint8_t)(next-1u))) return false;
        next=(uint16_t)(next+(int8_t)arg); ticks=8; break;
    case 0x03:
        if (!wr(b,0,arg)) return false;
        ticks=4; break;
    case 0xa5: case 0xad:
        if (!rd(b,op==0xa5 ? (uint16_t)(0x2000u|arg) : addr,&c.a)) return false;
        nz(&c,c.a); ticks=op==0xa5 ? 4 : 5; break;
    case 0x29: c.a&=arg; nz(&c,c.a); ticks=2; break;
    case 0x85:
        if (!wr(b,(uint16_t)(0x2000u|arg),c.a)) return false;
        ticks=4; break;
    case 0x8d: case 0x9c:
        if (!wr(b,addr,op==0x8d ? c.a : 0)) return false;
        ticks=addr<0x0800u ? 6 : 5; break;
    case 0xa9: c.a=arg; nz(&c,c.a); ticks=2; break;
    case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),0)) return false;
        ticks=4; break;
    case 0xf0:
        if (c.p&2u) { next=(uint16_t)(next+(int8_t)arg); ticks=4; }
        else ticks=2;
        break;
    case 0x60:
        if (!pop(b,&c,&v)) return false;
        { uint8_t hi; if (!pop(b,&c,&hi)) return false;
          next=(uint16_t)((v|((uint16_t)hi<<8))+1u); }
        ticks=7; break;
    default: return false;
    }
    c.pc=next; *cpu=c; *cycles=ticks; return true;
}

/* $4860 clears the display flags after the interrupt-driven $48A6 wait.
 * The far-call frame remains live until the RTS at $4874. */
bool theron_v1_native_graphics_4860_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t bytes[]={0xc6,0x5a,0x44,0x42,0x03,0x05,
        0xa5,0xf3,0x09,0x88,0x0d,0xd9,0x27,0x85,0xf3,
        0x8d,0x02,0x00,0x64,0x5a,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 ||
        b->mpr[7]!=0 || cpu->pc<0x4860 || cpu->pc>0x4874) return false;
    unsigned off=0;
    while (off<(unsigned)(cpu->pc-0x4860)) {
        unsigned n= len(bytes[off]);
        if (bytes[off]==0x09 || bytes[off]==0x0d) n=bytes[off]==0x09 ? 2 : 3;
        if (!n) return false;
        off+=n;
    }
    if (off!=(unsigned)(cpu->pc-0x4860)) return false;
    unsigned n=len(bytes[off]);
    if (bytes[off]==0x09 || bytes[off]==0x0d) n=bytes[off]==0x09 ? 2 : 3;
    if (!n || off+n>sizeof bytes) return false;
    if (!stack(b,cpu->sp,0,0xd4) || !stack(b,cpu->sp,1,0x3a) ||
        !stack(b,cpu->sp,2,0x6b) || !stack(b,cpu->sp,3,0x6a) ||
        !stack(b,cpu->sp,4,0x69) || !stack(b,cpu->sp,5,0x81) ||
        !stack(b,cpu->sp,6,0x80) ||
        !((stack(b,cpu->sp,7,0x4b) && stack(b,cpu->sp,8,0x46)) ||
          (stack(b,cpu->sp,7,0xf4) && stack(b,cpu->sp,8,0x45)))) return false;
    uint8_t v;
    for (unsigned i=0;i<n;i++)
        if (!rd(b,(uint16_t)(cpu->pc+i),&v) || v!=bytes[off+i]) return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t next=(uint16_t)(c.pc+n);
    unsigned ticks;
    switch (bytes[off]) {
    case 0xc6:
        if (!rd(b,0x205a,&v) || !wr(b,0x205a,(uint8_t)(v-1u))) return false;
        nz(&c,(uint8_t)(v-1u)); ticks=6; break;
    case 0x44:
        if (!push(b,&c,(uint8_t)((next-1u)>>8)) ||
            !push(b,&c,(uint8_t)(next-1u))) return false;
        next=(uint16_t)(next+(int8_t)bytes[off+1]); ticks=8; break;
    case 0x03: if (!wr(b,0,bytes[off+1])) return false; ticks=4; break;
    case 0xa5:
        if (!rd(b,(uint16_t)(0x2000u|bytes[off+1]),&c.a)) return false;
        nz(&c,c.a); ticks=4; break;
    case 0x09: c.a|=bytes[off+1]; nz(&c,c.a); ticks=2; break;
    case 0x0d:
        if (!rd(b,(uint16_t)(bytes[off+1]|((uint16_t)bytes[off+2]<<8)),&v)) return false;
        c.a|=v; nz(&c,c.a); ticks=5; break;
    case 0x85:
        if (!wr(b,(uint16_t)(0x2000u|bytes[off+1]),c.a)) return false;
        ticks=4; break;
    case 0x8d: if (!wr(b,2,c.a)) return false; ticks=6; break;
    case 0x64: if (!wr(b,0x205a,0)) return false; ticks=4; break;
    case 0x60: {
        uint8_t hi;
        if (!pop(b,&c,&v) || !pop(b,&c,&hi)) return false;
        next=(uint16_t)((v|((uint16_t)hi<<8))+1u); ticks=7; break;
    }
    default: return false;
    }
    c.pc=next; *cpu=c; *cycles=ticks; return true;
}
