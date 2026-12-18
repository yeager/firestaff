#include "theron_v1_syscard_cdda_pause_continue.h"

/* System Card 3 CD_PAUSE $EFD2..$EFDE. The live $E900 result
 * selects the data-in phase. $EA3B owns the actual transfer. */
static bool read8(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool write8(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool caller(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    uint8_t lo,hi,op,l,h;
    if (b->mpr[2]!=0x68u ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi)) return false;
    uint16_t raw=(uint16_t)(lo|((uint16_t)hi<<8));
    if (raw!=0x4452u && raw!=0x44a8u && raw!=0x4458u && raw!=0x44aeu) return false;
    return read8(b,(uint16_t)(raw-2u),&op) && read8(b,(uint16_t)(raw-1u),&l) &&
        read8(b,raw,&h) && op==0x20u && l==0x18u && h==0xe0u;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!write8(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool poppc(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
    c->sp+=2u; c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return read8(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        read8(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
TheronV1CddaPauseContinueResult theron_v1_syscard_cdda_pause_continue_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[7]!=0 || (cpu->p&0x28u)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
    uint16_t pc=cpu->pc;
    bool valid;
    if (pc>=0xea35u && pc<=0xea3au)
        valid=frame(b,cpu->sp,0,0xea28u) && frame(b,cpu->sp,2,0xea53u) &&
            frame(b,cpu->sp,4,0xefdeu) && caller(b,cpu->sp,6);
    else if (pc>=0xea27u && pc<=0xea34u)
        valid=frame(b,cpu->sp,0,0xea53u) && frame(b,cpu->sp,2,0xefdeu) &&
            caller(b,cpu->sp,4);
    else if (pc>=0xea3bu && pc<=0xea78u)
        valid=frame(b,cpu->sp,0,0xefdeu) && caller(b,cpu->sp,2);
    else valid=caller(b,cpu->sp,0);
    if (!valid) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    TheronV1CddaPauseContinueResult r=THERON_CDDA_PAUSE_CONTINUE_STEP;
    switch(c.pc) {
    case 0xefd2:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=0xc8u ? 1u : 0u));
        nz(&c,(uint8_t)(c.a-0xc8u)); c.pc=0xefd4; n=2; break;
    case 0xefd4: c.pc=(c.p&2u) ? 0xefd6 : 0xefdf; n=(c.p&2u) ? 2 : 4; break;
    case 0xefd6: c.a=10; nz(&c,c.a); c.pc=0xefd8; n=2; break;
    case 0xefd8:
        if (!write8(b,0x20f8,c.a)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.pc=0xefda; n=4; break;
    case 0xefda:
        if (!write8(b,0x20f9,0)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.pc=0xefdc; n=4; break;
    case 0xefdc:
        if (!push(b,&c,0xef) || !push(b,&c,0xde)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.pc=0xea3b; n=7; r=THERON_CDDA_PAUSE_CONTINUE_INPUT; break;
    case 0xefdf: case 0xea75:
        *cycles=0; return THERON_CDDA_PAUSE_CONTINUE_BOUNDARY;
    case 0xea3b: case 0xea67:
        if (!read8(b,0x1800,&c.a)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xea3e: case 0xea6a: c.a&=0xf8u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xea40: case 0xea6c:
        if (!write8(b,0x227a,c.a)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.pc+=3; n=5; break;
    case 0xea6f: c.a&=0xb8u; nz(&c,c.a); c.pc=0xea71; n=2; break;
    case 0xea43: case 0xea47: case 0xea71: {
        uint8_t v=pc==0xea43 ? 0xc8u : pc==0xea47 ? 0xd8u : 0x88u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2; break;
    }
    case 0xea45: case 0xea49:
        c.pc=(c.p&2u) ? (pc==0xea45 ? 0xea4d : 0xea67) :
            (pc==0xea45 ? 0xea47 : 0xea4b);
        n=(c.p&2u) ? 4 : 2; break;
    case 0xea73:
        c.pc=(c.p&2u) ? 0xea75 : 0xea78; n=(c.p&2u) ? 2 : 4; break;
    case 0xea4b: c.pc=0xea3b; n=4; break;
    case 0xea4d:
        if (!read8(b,0x1801,&c.a)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        nz(&c,c.a); c.pc=0xea50; n=5; break;
    case 0xea50: {
        uint8_t lo,hi;
        if (!read8(b,0x20fa,&lo) || !read8(b,0x20fb,&hi) ||
            !write8(b,(uint16_t)(lo|((uint16_t)hi<<8)),c.a))
            return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.pc=0xea52; n=7; break;
    }
    case 0xea52:
        if (!push(b,&c,0xea) || !push(b,&c,0x53)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.pc=0xea27; n=8; break;
    case 0xea54: case 0xea58: {
        uint16_t a=pc==0xea54 ? 0x20fa : 0x20fb;
        uint8_t v;
        if (!read8(b,a,&v)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        ++v;
        if (!write8(b,a,v)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        nz(&c,v); c.pc=pc==0xea54 ? 0xea56 : 0xea5a; n=6; break;
    }
    case 0xea56: c.pc=(c.p&2u) ? 0xea58 : 0xea5a; n=(c.p&2u) ? 2 : 4; break;
    case 0xea5a: case 0xea63:
        if (pc==0xea5a) {
            if (!read8(b,0x20f8,&c.a)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        } else {
            uint8_t v;
            if (!read8(b,0x20f9,&v)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
            c.a|=v;
        }
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xea5c: case 0xea65:
        c.pc=(c.p&2u) ? (pc==0xea5c ? 0xea5e : 0xea67) :
            (pc==0xea5c ? 0xea60 : 0xea3b);
        n=(c.p&2u) ? 2 : 4; break;
    case 0xea5e: {
        uint8_t v;
        if (!read8(b,0x20f9,&v)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        --v;
        if (!write8(b,0x20f9,v)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        nz(&c,v); c.pc=0xea60; n=6; break;
    }
    case 0xea60: --c.a; nz(&c,c.a); c.pc=0xea61; n=2; break;
    case 0xea61:
        if (!write8(b,0x20f8,c.a)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.pc=0xea63; n=4; break;
    case 0xea27:
        if (!push(b,&c,0xea) || !push(b,&c,0x28)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.pc=0xea35; n=8; break;
    case 0xea2f: case 0xea35: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xea31: case 0xea37: {
        uint8_t v;
        if (!read8(b,0x1802,&v) || !write8(b,0x1802,pc==0xea37 ?
                (uint8_t)(v|c.a) : (uint8_t)(v&~c.a)))
            return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        uint8_t result=pc==0xea37 ? (uint8_t)(v|c.a) : (uint8_t)(v&~c.a);
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|(result ? 0u : 2u));
        c.pc+=3; n=7; break;
    }
    case 0xea29: {
        uint8_t v;
        if (!read8(b,0x1800,&v)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&0x40u) ? 0u : 2u));
        c.pc=0xea2d; n=8; break;
    }
    case 0xea2d: c.pc=(c.p&2u) ? 0xea2f : 0xea29; n=(c.p&2u) ? 2 : 4; break;
    case 0xea34: case 0xea3a: case 0xea78:
        if (!poppc(b,&c)) return THERON_CDDA_PAUSE_CONTINUE_INVALID;
        n=7; break;
    default: return THERON_CDDA_PAUSE_CONTINUE_INVALID;
    }
    *cpu=c; *cycles=n; return r;
}
