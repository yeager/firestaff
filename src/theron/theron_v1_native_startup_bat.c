#include "theron_v1_native_startup_bat.h"

static uint16_t stack(uint8_t sp,unsigned n)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+n)); }
static bool read8(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool write8(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool pair(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned n,uint16_t v)
{
    uint8_t lo,hi;
    return read8(b,stack(sp,n),&lo) && read8(b,stack(sp,n+1u),&hi) &&
        lo==(uint8_t)v && hi==(uint8_t)(v>>8u);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!write8(b,stack(c->sp,0),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return read8(b,stack(c->sp,0),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target,unsigned length)
{
    uint16_t ret=(uint16_t)(c->pc+length-1u);
    if (!push(b,c,(uint8_t)(ret>>8u)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((unsigned)hi<<8u))+1u); return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
static void shift(TheronV1ColdCpu *c,bool rotate)
{
    uint8_t carry=c->p&1u;
    c->p=(uint8_t)((c->p&~1u)|(c->a&1u));
    c->a=(uint8_t)((c->a>>1u)|(rotate?(carry<<7u):0u));
    nz(c,c->a);
}
static void say(TheronV1ColdCpu *c)
{ uint8_t v=c->a; c->a=c->y; c->y=v; }

/* These are the only instruction boundaries in the authenticated body.
 * The size also limits the live code comparison before any effects. */
static unsigned instruction_size(unsigned off)
{
    switch(off) {
    case 0x00: case 0x02: case 0x04: case 0x07: case 0x0b: case 0x0e:
    case 0x14: case 0x16: case 0x18: case 0x1a: case 0x1c: case 0x1e:
    case 0x20: case 0x22: case 0x24: case 0x26: case 0x2c: case 0x2e:
    case 0x30: case 0x33: case 0x35: case 0x37: case 0x3d: case 0x42:
    case 0x44: case 0x46: case 0x4b: case 0x50: case 0x55: case 0x5a:
    case 0x5c: case 0x5f: case 0x61: case 0x63: case 0x6e: case 0x71:
    case 0x74: case 0x78: case 0x80: case 0x83: case 0x85: case 0x8a:
    case 0x8f: case 0x91: case 0x93: case 0x96: case 0x98: case 0x9a:
    case 0x9c: case 0x9e:
        return 2;
    case 0x10: case 0x29: case 0x3a: case 0x3f: case 0x48: case 0x4d:
    case 0x52: case 0x57: case 0x7a: case 0x7d: case 0x87: case 0x8c:
        return 3;
    case 0x06: case 0x09: case 0x0a: case 0x0d: case 0x13: case 0x28:
    case 0x32: case 0x39: case 0x5e: case 0x65: case 0x66: case 0x67:
    case 0x68: case 0x69: case 0x6a: case 0x6b: case 0x6c: case 0x6d:
    case 0x70: case 0x73: case 0x76: case 0x77: case 0x82: case 0x95:
    case 0xa0:
        return 1;
    default: return 0;
    }
}

TheronV1NativeStartupBatResult theron_v1_native_startup_bat_step(
    const TheronV1StartupBatCallSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
#define NEED(x) do { if (!(x)) return THERON_NATIVE_BAT_INVALID; } while (0)
#define R(a,v) read8(b,(uint16_t)(a),&(v))
#define W(a,v) write8(b,(uint16_t)(a),(uint8_t)(v))
    NEED(s && s->tag==UINT32_C(0x42415443) && b && b->bound && cpu && cycles &&
        !(cpu->p&0x28u) && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && b->mpr[6]==0x6d && b->mpr[7]==0);
    uint16_t base=s->jp?0xd868u:0xd8a3u, restore=s->jp?0x4622u:0x4628u;
    unsigned off=(uint16_t)(cpu->pc-base), len=instruction_size(off);
    NEED(len && off+len<=sizeof s->code);
    uint8_t v;
    for(unsigned i=0;i<len;i++) NEED(R(base+off+i,v) && v==s->code[off+i]);
    /* The far wrapper's JSR, saved MPR6 and original caller frame remain
     * below any local BSR and PHY frames. */
    unsigned depth=(off==0x07u || off==0x09u) ? 1u : 0u;
    if(off>=0x3a && off<=0x5e) {
        NEED(pair(b,cpu->sp,1,(uint16_t)(base+3u)) ||
             pair(b,cpu->sp,1,(uint16_t)(base+0x2fu)));
        depth=2;
    } else if(off>=0x5f) {
        if (pair(b,cpu->sp,1,(uint16_t)(base+8u))) depth=3;
        else { NEED(pair(b,cpu->sp,1,(uint16_t)(base+0x38u))); depth=2; }
    }
    NEED(pair(b,cpu->sp,depth+1u,(uint16_t)(restore-1u)) &&
        pair(b,cpu->sp,depth+4u,0x41abu));
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    TheronV1NativeStartupBatResult result=THERON_NATIVE_BAT_STEP;
    switch(off) {
    case 0x00: c.y=0x10; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x02: NEED(call(b,&c,base+0x3a,2)); n=8; break;
    case 0x04:
        if(c.p&2u) {c.pc=base+0x10u;n=4;} else {c.pc+=2;n=2;} break;
    case 0x06: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 0x07: NEED(call(b,&c,base+0x5f,2)); n=8; break;
    case 0x09: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x0a: case 0x32: case 0x70: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x0b: adc(&c,8); c.pc+=2; n=2; break;
    case 0x0d: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x0e: c.pc=base+2u; n=4; break;
    case 0x10: case 0x29:
        NEED(call(b,&c,s->jp?0x4526u:0x452cu,3)); n=7;
        result=THERON_NATIVE_BAT_WAIT; break;
    case 0x13: case 0x77: c.p|=4u; ++c.pc; n=2; break;
    case 0x28: case 0x82: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0x14: case 0x1a: case 0x20: case 0x26: case 0x78: case 0x80:
        NEED(W(0,s->code[off+1u])); c.pc+=2; n=4; break;
    case 0x16: case 0x1c: case 0x22:
        NEED(W(2,s->code[off+1u])); c.pc+=2; n=4; break;
    case 0x18: case 0x1e: case 0x24:
        NEED(W(3,s->code[off+1u])); c.pc+=2; n=4; break;
    case 0x2c: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x2e: NEED(call(b,&c,base+0x3a,2)); n=8; break;
    case 0x30: case 0x85: case 0x8a:
        NEED(R(0x2000u|s->code[off+1u],c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x33: adc(&c,0x19); c.pc+=2; n=2; break;
    case 0x35:
        NEED(W(0x208b,c.a)); c.pc+=2; n=4; break;
    case 0x37: NEED(call(b,&c,base+0x5f,2)); n=8; break;
    case 0x39: case 0x5e: case 0xa0:
        NEED(rts(b,&c)); n=7;
        if(off==0x39) result=THERON_NATIVE_BAT_RESTORE;
        break;
    case 0x3a: case 0x3f: case 0x48: case 0x4d: case 0x52: case 0x57:
        NEED(R((uint16_t)(((unsigned)s->code[off+1u] |
            ((unsigned)s->code[off+2u]<<8u))+c.y),c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3d: case 0x42: case 0x4b: case 0x50: case 0x55: case 0x5a:
        NEED(W(0x2000u|s->code[off+1u],c.a)); c.pc+=2; n=4; break;
    case 0x44:
        NEED(R(0x20a0,v)); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x46:
        if(c.p&2u) {c.pc=base+0x5eu;n=4;} else {c.pc+=2;n=2;} break;
    case 0x5c: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5f: case 0x8f: case 0x93: case 0x98: case 0x9e: case 0x9a: {
        uint16_t addr=(uint16_t)(0x2000u|s->code[off+1u]);
        NEED(R(addr,v)); v=(uint8_t)(v+((off==0x9e||off==0x9a)?-1:1));
        NEED(W(addr,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0x61: NEED(R(0x208b,c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x63: case 0x83:
        NEED(R(off==0x63?0x208a:0x208c,c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x65: c.a=0; ++c.pc; n=2; break;
    case 0x66: case 0x68: case 0x6a: case 0x6c: say(&c); ++c.pc; n=3; break;
    case 0x67: case 0x6b: shift(&c,false); ++c.pc; n=2; break;
    case 0x69: case 0x6d: shift(&c,true); ++c.pc; n=2; break;
    case 0x6e: NEED(W(0x2016,c.x)); c.pc+=2; n=4; break;
    case 0x71: NEED(R(0x2016,v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0x73: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x74:
        if(!(c.p&1u)) {c.pc=base+0x77u;n=4;} else {c.pc+=2;n=2;} break;
    case 0x76: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x7a: NEED(W(2,c.x)); c.pc+=3; n=6; break;
    case 0x7d: NEED(W(3,c.y)); c.pc+=3; n=6; break;
    case 0x87: NEED(W(2,c.a)); c.pc+=3; n=6; break;
    case 0x8c: NEED(W(3,c.a)); c.pc+=3; n=6; break;
    case 0x91:
        if(!(c.p&2u)) {c.pc=base+0x95u;n=4;} else {c.pc+=2;n=2;} break;
    case 0x95: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x96:
        if(!(c.p&2u)) {c.pc=base+0x85u;n=4;} else {c.pc+=2;n=2;} break;
    case 0x9c:
        if(!(c.p&2u)) {c.pc=base+0x61u;n=4;} else {c.pc+=2;n=2;} break;
    default: return THERON_NATIVE_BAT_INVALID;
    }
    *cpu=c; *cycles=n; return result;
#undef W
#undef R
#undef NEED
}
