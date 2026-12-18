#include "theron_v1_syscard_bm_write_body.h"

/* System Card 3 $F958..$FA12, $FAE2..$FC31 and $FCD3..$FDA8.
 * Translate the bounded formatted-directory path to live CPU and bus
 * operations. The caller preflights the write request before the prefix.
 * The instruction timings follow the HuC6280 cycle counts. */
typedef enum { IMM,ZP,ABS,AX,IZ,IY } Mode;
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool address(TheronV1SceneColdMappedBus *b,Mode m,uint16_t a,
    uint8_t x,uint8_t y,uint16_t *out)
{
    uint8_t lo,hi;
    switch (m) {
    case ZP: *out=(uint16_t)(0x2000u|a); return true;
    case ABS: *out=a; return true;
    case AX: *out=(uint16_t)(a+x); return true;
    case IZ: case IY:
        if (!rd(b,(uint16_t)(0x2000u|a),&lo) ||
            !rd(b,(uint16_t)(0x2000u|(uint8_t)(a+1u)),&hi)) return false;
        *out=(uint16_t)((((uint16_t)hi<<8)|lo)+(m==IY ? y : 0u)); return true;
    default: return false;
    }
}
static bool load(TheronV1SceneColdMappedBus *b,Mode m,uint16_t a,uint8_t x,uint8_t y,uint8_t *v)
{ uint16_t at; return address(b,m,a,x,y,&at) && rd(b,at,v); }
static bool store(TheronV1SceneColdMappedBus *b,Mode m,uint16_t a,uint8_t x,uint8_t y,uint8_t v)
{ uint16_t at; return address(b,m,a,x,y,&at) && wr(b,at,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void compare(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(a>=v ? 1u : 0u)); nz(c,(uint8_t)(a-v)); }
static void arith(TheronV1ColdCpu *c,uint8_t v,bool sub)
{
    uint8_t a=c->a, rhs=sub ? (uint8_t)~v : v;
    unsigned sum=(unsigned)a+rhs+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(a^rhs)&(a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }

static bool execute(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    TheronV1ColdCpu c=*cpu;
    uint16_t pc=c.pc;
    uint8_t v=0,lo=0,hi=0;
    unsigned n=0;
    switch (c.pc) {
    /* $F8E6..$F952 and $FD17..$FD2B: live BM_READ, sharing
     * the directory scan, checksum and MPR helpers below. */
    case 0xf8e6: /* JSR */ { if (!push(b,&c,0xf8) || !push(b,&c,0xe8)) return false; c.pc=0xfb96; n=7; break; }
    case 0xf8e9: /* BCS */ { if (c.p&1u) { c.pc=0xf94b; n=4; } else { c.pc=0xf8eb; n=2; } break; }
    case 0xf8eb: /* LDY */ { c.y=0x01; nz(&c,c.y); c.pc=0xf8ed; n=2; break; }
    case 0xf8ed: /* LDA */ { if (!load(b, ZP, 0x00ffu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf8ef; n=4; break; }
    case 0xf8ef: /* CMP */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; compare(&c,c.a,v); c.pc=0xf8f1; n=7; break; }
    case 0xf8f1: /* BNE */ { if (!(c.p&2u)) { c.pc=0xf8f7; n=4; } else { c.pc=0xf8f3; n=2; } break; }
    case 0xf8f3: /* LDA */ { if (!load(b, ZP, 0x00feu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf8f5; n=4; break; }
    case 0xf8f5: /* CMP */ { if (!load(b, IZ, 0x00f0u, c.x, c.y, &v)) return false; compare(&c,c.a,v); c.pc=0xf8f7; n=7; break; }
    case 0xf8f7: /* BCS */ { if (c.p&1u) { c.pc=0xf943; n=4; } else { c.pc=0xf8f9; n=2; } break; }
    case 0xf8f9: /* JSR */ { if (!push(b,&c,0xf8) || !push(b,&c,0xfb)) return false; c.pc=0xfbfc; n=7; break; }
    case 0xf8fc: /* LDY */ { c.y=0x02; nz(&c,c.y); c.pc=0xf8fe; n=2; break; }
    case 0xf8fe: /* LDA */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf900; n=7; break; }
    case 0xf900: /* INY */ { ++c.y; nz(&c,c.y); c.pc=0xf901; n=2; break; }
    case 0xf901: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xf902; n=2; break; }
    case 0xf902: /* ADC */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf904; n=4; break; }
    case 0xf904: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xf906; n=4; break; }
    case 0xf906: /* LDA */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf908; n=7; break; }
    case 0xf908: /* ADC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf90a; n=4; break; }
    case 0xf90a: /* ORA */ { if (!load(b,ZP,0xee,c.x,c.y,&v)) return false; c.a|=v; nz(&c,c.a); c.pc=0xf90c; n=4; break; }
    case 0xf90c: /* PHA */ { if (!push(b,&c,c.a)) return false; c.pc=0xf90d; n=3; break; }
    case 0xf90d: /* JSR */ { if (!push(b,&c,0xf9) || !push(b,&c,0x0f)) return false; c.pc=0xfb46; n=7; break; }
    case 0xf910: /* BMI */ { if (c.p&0x80u) { c.pc=0xf923; n=4; } else { c.pc=0xf912; n=2; } break; }
    case 0xf912: /* LDA */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf915; n=5; break; }
    case 0xf915: /* SEC */ { c.p|=1u; c.pc=0xf916; n=2; break; }
    case 0xf916: /* SBC */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xf918; n=4; break; }
    case 0xf918: /* STA */ { if (!store(b, ABS, 0x22b3u, c.x, c.y, c.a)) return false; c.pc=0xf91b; n=5; break; }
    case 0xf91b: /* LDA */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf91e; n=5; break; }
    case 0xf91e: /* SBC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xf920; n=4; break; }
    case 0xf920: /* STA */ { if (!store(b, ABS, 0x22b4u, c.x, c.y, c.a)) return false; c.pc=0xf923; n=5; break; }
    case 0xf923: /* LDA */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf926; n=5; break; }
    case 0xf926: /* STA */ { if (!store(b, ZP, 0x00fcu, c.x, c.y, c.a)) return false; c.pc=0xf928; n=4; break; }
    case 0xf928: /* LDA */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf92b; n=5; break; }
    case 0xf92b: /* STA */ { if (!store(b, ZP, 0x00fdu, c.x, c.y, c.a)) return false; c.pc=0xf92d; n=4; break; }
    case 0xf92d: /* ORA */ { if (!load(b,ZP,0xfc,c.x,c.y,&v)) return false; c.a|=v; nz(&c,c.a); c.pc=0xf930; n=4; break; }
    case 0xf930: /* BEQ */ { if (c.p&2u) { c.pc=0xf93d; n=4; } else { c.pc=0xf932; n=2; } break; }
    case 0xf932: /* LDA */ { if (!load(b, ZP, 0x00fau, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf934; n=4; break; }
    case 0xf934: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xf936; n=4; break; }
    case 0xf936: /* LDA */ { if (!load(b, ZP, 0x00fbu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf938; n=4; break; }
    case 0xf938: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xf93a; n=4; break; }
    case 0xf93a: /* JSR */ { if (!push(b,&c,0xf9) || !push(b,&c,0x3c)) return false; c.pc=0xfd17; n=7; break; }
    case 0xf93d: /* PLA */ { if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); c.pc=0xf93e; n=4; break; }
    case 0xf93e: /* BNE */ { if (!(c.p&2u)) { c.pc=0xf950; n=4; } else { c.pc=0xf940; n=2; } break; }
    case 0xf940: /* JMP */ {  c.pc=0xfc7f; n=4; break; }
    case 0xf943: /* STZ */ { if (!store(b,ZP,0xfd,c.x,c.y,0)) return false; c.pc=0xf945; n=4; break; }
    case 0xf945: /* STZ */ { if (!store(b,ZP,0xfc,c.x,c.y,0)) return false; c.pc=0xf947; n=4; break; }
    case 0xf947: /* CLA */ { c.a=0; c.pc=0xf948; n=2; break; }
    case 0xf948: /* JMP */ {  c.pc=0xfc7f; n=4; break; }
    case 0xf94b: /* LDA */ { c.a=0x01; nz(&c,c.a); c.pc=0xf94d; n=2; break; }
    case 0xf94d: /* JMP */ {  c.pc=0xfc7f; n=4; break; }
    case 0xf950: /* LDA */ { c.a=0x02; nz(&c,c.a); c.pc=0xf952; n=2; break; }
    case 0xf952: /* JMP */ {  c.pc=0xfc7f; n=4; break; }
    case 0xfd17: /* JSR */ { if (!push(b,&c,0xfd) || !push(b,&c,0x19)) return false; c.pc=0xfd7b; n=7; break; }
    case 0xfd1a: /* CLY */ { c.y=0; c.pc=0xfd1b; n=2; break; }
    case 0xfd1b: /* LDA */ { if (!load(b, IY, 0x00ecu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd1d; n=7; break; }
    case 0xfd1d: /* STA */ { if (!store(b, IY, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfd1f; n=7; break; }
    case 0xfd1f: /* INY */ { ++c.y; nz(&c,c.y); c.pc=0xfd20; n=2; break; }
    case 0xfd20: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfd26; n=4; } else { c.pc=0xfd22; n=2; } break; }
    case 0xfd22: /* INC */ { if (!load(b,ZP,0xed,c.x,c.y,&v)) return false; ++v; nz(&c,v); if (!store(b,ZP,0xed,c.x,c.y,v)) return false; c.pc=0xfd24; n=6; break; }
    case 0xfd24: /* INC */ { if (!load(b,ZP,0xef,c.x,c.y,&v)) return false; ++v; nz(&c,v); if (!store(b,ZP,0xef,c.x,c.y,v)) return false; c.pc=0xfd26; n=6; break; }
    case 0xfd26: /* JSR */ { if (!push(b,&c,0xfd) || !push(b,&c,0x28)) return false; c.pc=0xfd97; n=7; break; }
    case 0xfd29: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfd1b; n=4; } else { c.pc=0xfd2b; n=2; } break; }
    case 0xfd2b: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    /* $FA1A BM_DELETE has already executed its $FC32 prefix. The
     * shared $FB96 scan and $FCD3 move operate on the live backup window.
     * A missing name returns 1 without modifying the directory. */
    case 0xfa1d: if (!push(b,&c,0xfa) || !push(b,&c,0x1f)) return false; c.pc=0xfb96; n=7; break;
    case 0xfa20: if (c.p&1u) { c.pc=0xfa6d; n=4; } else { c.pc=0xfa22; n=2; } break;
    case 0xfa22: case 0xfa26: case 0xfa36: case 0xfa3e:
        if (!load(b,ZP,pc==0xfa22 || pc==0xfa36 ? 0xf0 : 0xf1,c.x,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xfa24: case 0xfa28: case 0xfa3c: case 0xfa43:
        if (!store(b,ZP,pc==0xfa24 ? 0xee : pc==0xfa28 ? 0xef : pc==0xfa3c ? 0xec : 0xed,c.x,c.y,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xfa2a: case 0xfa31: {
        Mode m=pc==0xfa2a ? IZ : IY;
        if (!load(b,m,0xf0,c.x,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0xfa2c: case 0xfa33: case 0xfa4b: case 0xfa53:
        if (!store(b,ABS,pc==0xfa2c || pc==0xfa4b ? 0x22b3 : 0x22b4,c.x,c.y,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xfa2f: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xfa38: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xfa39: case 0xfa40:
        if (!load(b,ABS,pc==0xfa39 ? 0x22b3 : 0x22b4,c.x,c.y,&v)) return false;
        arith(&c,v,false); c.pc+=3; n=5; break;
    case 0xfa45: case 0xfa4e: case 0xfa56: case 0xfa5f:
        if (!load(b,ABS,pc==0xfa45 || pc==0xfa56 ? 0x8006 : 0x8007,c.x,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xfa48: case 0xfa59: c.p|=1u; ++c.pc; n=2; break;
    case 0xfa49: case 0xfa51:
        if (!load(b,ZP,pc==0xfa49 ? 0xec : 0xed,c.x,c.y,&v)) return false;
        arith(&c,v,true); c.pc+=2; n=4; break;
    case 0xfa5a: case 0xfa62:
        if (!load(b,pc==0xfa5a ? IZ : IY,0xf0,c.x,c.y,&v)) return false;
        arith(&c,v,true); c.pc+=2; n=7; break;
    case 0xfa5c: case 0xfa64:
        if (!store(b,ABS,pc==0xfa5c ? 0x8006 : 0x8007,c.x,c.y,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xfa67: if (!push(b,&c,0xfa) || !push(b,&c,0x69)) return false; c.pc=0xfcd3; n=7; break;
    case 0xfa6a: c.pc=0xfc7f; n=4; break;
    case 0xfa6d: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfa6f: c.pc=0xfc7f; n=4; break;
    case 0xf958: /* JSR */ { if (!push(b,&c,0xf9) || !push(b,&c,0x5a)) return false; c.pc=0xfb96; n=7; break; }
    case 0xf95b: /* BCC */ { if (!(c.p&1u)) { c.pc=0xf965; n=4; } else { c.pc=0xf95d; n=2; } break; }
    case 0xf95d: /* JSR */ { if (!push(b,&c,0xf9) || !push(b,&c,0x5f)) return false; c.pc=0xfae2; n=7; break; }
    case 0xf960: /* BCC */ { if (!(c.p&1u)) { c.pc=0xf965; n=4; } else { c.pc=0xf962; n=2; } break; }
    case 0xf962: /* JMP */ { c.pc=0xfa15; n=4; break; }
    case 0xf965: /* JSR */ { if (!push(b,&c,0xf9) || !push(b,&c,0x67)) return false; c.pc=0xfb46; n=7; break; }
    case 0xf968: /* BPL */ { if (!(c.p&0x80u)) { c.pc=0xf96d; n=4; } else { c.pc=0xf96a; n=2; } break; }
    case 0xf96a: /* JMP */ { c.pc=0xf9f5; n=4; break; }
    case 0xf96d: /* LDA */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf96f; n=4; break; }
    case 0xf96f: /* STA */ { if (!store(b, ABS, 0x22b3u, c.x, c.y, c.a)) return false; c.pc=0xf972; n=5; break; }
    case 0xf972: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf974; n=4; break; }
    case 0xf974: /* STA */ { if (!store(b, ABS, 0x22b4u, c.x, c.y, c.a)) return false; c.pc=0xf977; n=5; break; }
    case 0xf977: /* LDA */ { if (!load(b, ABS, 0x8006u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf97a; n=5; break; }
    case 0xf97a: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xf97b; n=2; break; }
    case 0xf97b: /* ADC */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf97e; n=5; break; }
    case 0xf97e: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xf980; n=4; break; }
    case 0xf980: /* LDA */ { if (!load(b, ABS, 0x8007u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf983; n=5; break; }
    case 0xf983: /* ADC */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf986; n=5; break; }
    case 0xf986: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xf988; n=4; break; }
    case 0xf988: /* LDA */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf98a; n=4; break; }
    case 0xf98a: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xf98b; n=2; break; }
    case 0xf98b: /* ADC */ { v=0x0002u; arith(&c,v,false); c.pc=0xf98d; n=2; break; }
    case 0xf98d: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xf98f; n=4; break; }
    case 0xf98f: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf991; n=4; break; }
    case 0xf991: /* ADC */ { v=0x0000u; arith(&c,v,false); c.pc=0xf993; n=2; break; }
    case 0xf993: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xf995; n=4; break; }
    case 0xf995: /* LDA */ { if (!load(b, ABS, 0x8004u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf998; n=5; break; }
    case 0xf998: /* CMP */ { if (!load(b, ZP, 0x00ecu, c.x, c.y, &v)) return false; compare(&c,c.a,v); c.pc=0xf99a; n=4; break; }
    case 0xf99a: /* LDA */ { if (!load(b, ABS, 0x8005u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf99d; n=5; break; }
    case 0xf99d: /* SBC */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xf99f; n=4; break; }
    case 0xf99f: /* BCC */ { if (!(c.p&1u)) { c.pc=0xfa15; n=4; } else { c.pc=0xf9a1; n=2; } break; }
    case 0xf9a1: /* LDA */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9a3; n=4; break; }
    case 0xf9a3: /* STA */ { if (!store(b, ABS, 0x8006u, c.x, c.y, c.a)) return false; c.pc=0xf9a6; n=5; break; }
    case 0xf9a6: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9a8; n=4; break; }
    case 0xf9a8: /* STA */ { if (!store(b, ABS, 0x8007u, c.x, c.y, c.a)) return false; c.pc=0xf9ab; n=5; break; }
    case 0xf9ab: /* LDY */ { v=0x0001u; c.y=v; nz(&c,v); c.pc=0xf9ad; n=2; break; }
    case 0xf9ad: /* LDA */ { if (!load(b, IZ, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9af; n=7; break; }
    case 0xf9af: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xf9b0; n=2; break; }
    case 0xf9b0: /* ADC */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf9b2; n=4; break; }
    case 0xf9b2: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xf9b4; n=4; break; }
    case 0xf9b4: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xf9b6; n=4; break; }
    case 0xf9b6: /* LDA */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9b8; n=7; break; }
    case 0xf9b8: /* ADC */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf9ba; n=4; break; }
    case 0xf9ba: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xf9bc; n=4; break; }
    case 0xf9bc: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xf9be; n=4; break; }
    case 0xf9be: /* LDY */ { v=0x0001u; c.y=v; nz(&c,v); c.pc=0xf9c0; n=2; break; }
    case 0xf9c0: /* LDA */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9c3; n=5; break; }
    case 0xf9c3: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xf9c4; n=2; break; }
    case 0xf9c4: /* ADC */ { if (!load(b, IZ, 0x00f0u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf9c6; n=7; break; }
    case 0xf9c6: /* STA */ { if (!store(b, IZ, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xf9c8; n=7; break; }
    case 0xf9c8: /* LDA */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9cb; n=5; break; }
    case 0xf9cb: /* ADC */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf9cd; n=7; break; }
    case 0xf9cd: /* STA */ { if (!store(b, IY, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xf9cf; n=7; break; }
    case 0xf9cf: /* LDA */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9d2; n=5; break; }
    case 0xf9d2: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xf9d3; n=2; break; }
    case 0xf9d3: /* ADC */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf9d5; n=4; break; }
    case 0xf9d5: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xf9d7; n=4; break; }
    case 0xf9d7: /* LDA */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9da; n=5; break; }
    case 0xf9da: /* ADC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xf9dc; n=4; break; }
    case 0xf9dc: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xf9de; n=4; break; }
    case 0xf9de: /* LDA */ { if (!load(b, ABS, 0x8006u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9e1; n=5; break; }
    case 0xf9e1: /* SEC */ { c.p|=1u; c.pc=0xf9e2; n=2; break; }
    case 0xf9e2: /* SBC */ { if (!load(b, ZP, 0x00ecu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xf9e4; n=4; break; }
    case 0xf9e4: /* STA */ { if (!store(b, ABS, 0x22b3u, c.x, c.y, c.a)) return false; c.pc=0xf9e7; n=5; break; }
    case 0xf9e7: /* LDA */ { if (!load(b, ABS, 0x8007u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9ea; n=5; break; }
    case 0xf9ea: /* SBC */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xf9ec; n=4; break; }
    case 0xf9ec: /* STA */ { if (!store(b, ABS, 0x22b4u, c.x, c.y, c.a)) return false; c.pc=0xf9ef; n=5; break; }
    case 0xf9ef: /* JSR */ { if (!push(b,&c,0xf9) || !push(b,&c,0xf1)) return false; c.pc=0xfcd3; n=7; break; }
    case 0xf9f2: /* JSR */ { if (!push(b,&c,0xf9) || !push(b,&c,0xf4)) return false; c.pc=0xfb46; n=7; break; }
    case 0xf9f5: /* LDA */ { if (!load(b, ZP, 0x00fau, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9f7; n=4; break; }
    case 0xf9f7: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xf9f9; n=4; break; }
    case 0xf9f9: /* LDA */ { if (!load(b, ZP, 0x00fbu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xf9fb; n=4; break; }
    case 0xf9fb: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xf9fd; n=4; break; }
    case 0xf9fd: /* JSR */ { if (!push(b,&c,0xf9) || !push(b,&c,0xff)) return false; c.pc=0xfd2c; n=7; break; }
    case 0xfa00: /* JSR */ { if (!push(b,&c,0xfa) || !push(b,&c,0x02)) return false; c.pc=0xfbfc; n=7; break; }
    case 0xfa03: /* LDY */ { v=0x0002u; c.y=v; nz(&c,v); c.pc=0xfa05; n=2; break; }
    case 0xfa05: /* CLA */ { c.a=0; c.pc=0xfa06; n=2; break; }
    case 0xfa06: /* SEC */ { c.p|=1u; c.pc=0xfa07; n=2; break; }
    case 0xfa07: /* SBC */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xfa09; n=4; break; }
    case 0xfa09: /* STA */ { if (!store(b, IY, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfa0b; n=7; break; }
    case 0xfa0b: /* INY */ { ++c.y; nz(&c,c.y); c.pc=0xfa0c; n=2; break; }
    case 0xfa0c: /* CLA */ { c.a=0; c.pc=0xfa0d; n=2; break; }
    case 0xfa0d: /* SBC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xfa0f; n=4; break; }
    case 0xfa0f: /* STA */ { if (!store(b, IY, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfa11; n=7; break; }
    case 0xfa11: /* CLA */ { c.a=0; c.pc=0xfa12; n=2; break; }
    case 0xfa12: /* JMP */ { c.pc=0xfc7f; n=4; break; }
    case 0xfae2: /* LDA */ { if (!load(b, ABS, 0x8006u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfae5; n=5; break; }
    case 0xfae5: /* STA */ { if (!store(b, ZP, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfae7; n=4; break; }
    case 0xfae7: /* LDA */ { if (!load(b, ABS, 0x8007u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfaea; n=5; break; }
    case 0xfaea: /* STA */ { if (!store(b, ZP, 0x00f1u, c.x, c.y, c.a)) return false; c.pc=0xfaec; n=4; break; }
    case 0xfaec: /* LDA */ { if (!load(b, ABS, 0x8004u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfaef; n=5; break; }
    case 0xfaef: /* SEC */ { c.p|=1u; c.pc=0xfaf0; n=2; break; }
    case 0xfaf0: /* SBC */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xfaf2; n=4; break; }
    case 0xfaf2: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfaf4; n=4; break; }
    case 0xfaf4: /* LDA */ { if (!load(b, ABS, 0x8005u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfaf7; n=5; break; }
    case 0xfaf7: /* SBC */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xfaf9; n=4; break; }
    case 0xfaf9: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xfafb; n=4; break; }
    case 0xfafb: /* LDA */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfafd; n=4; break; }
    case 0xfafd: /* CMP */ { v=0x0010u; compare(&c,c.a,v); c.pc=0xfaff; n=2; break; }
    case 0xfaff: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb01; n=4; break; }
    case 0xfb01: /* SBC */ { v=0x0000u; arith(&c,v,true); c.pc=0xfb03; n=2; break; }
    case 0xfb03: /* BCC */ { if (!(c.p&1u)) { c.pc=0xfb44; n=4; } else { c.pc=0xfb05; n=2; } break; }
    case 0xfb05: /* LDA */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb07; n=4; break; }
    case 0xfb07: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfb08; n=2; break; }
    case 0xfb08: /* ADC */ { v=0x0004u; arith(&c,v,false); c.pc=0xfb0a; n=2; break; }
    case 0xfb0a: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfb0c; n=4; break; }
    case 0xfb0c: /* LDA */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb0e; n=4; break; }
    case 0xfb0e: /* ADC */ { v=0x0000u; arith(&c,v,false); c.pc=0xfb10; n=2; break; }
    case 0xfb10: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xfb12; n=4; break; }
    case 0xfb12: /* LDA */ { if (!load(b, ZP, 0x00f8u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb14; n=4; break; }
    case 0xfb14: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfb16; n=4; break; }
    case 0xfb16: /* LDA */ { if (!load(b, ZP, 0x00f9u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb18; n=4; break; }
    case 0xfb18: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xfb1a; n=4; break; }
    case 0xfb1a: /* JSR */ { if (!push(b,&c,0xfb) || !push(b,&c,0x1c)) return false; c.pc=0xfd7b; n=7; break; }
    case 0xfb1d: /* CLY */ { c.y=0; c.pc=0xfb1e; n=2; break; }
    case 0xfb1e: /* LDA */ { if (!load(b, IY, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb20; n=7; break; }
    case 0xfb20: /* STA */ { if (!store(b, IY, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfb22; n=7; break; }
    case 0xfb22: /* INY */ { ++c.y; nz(&c,c.y); c.pc=0xfb23; n=2; break; }
    case 0xfb23: /* CPY */ { v=0x000cu; compare(&c,c.y,v); c.pc=0xfb25; n=2; break; }
    case 0xfb25: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfb1e; n=4; } else { c.pc=0xfb27; n=2; } break; }
    case 0xfb27: /* LDA */ { if (!load(b, ABS, 0x8006u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb2a; n=5; break; }
    case 0xfb2a: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfb2b; n=2; break; }
    case 0xfb2b: /* ADC */ { v=0x0010u; arith(&c,v,false); c.pc=0xfb2d; n=2; break; }
    case 0xfb2d: /* STA */ { if (!store(b, ABS, 0x8006u, c.x, c.y, c.a)) return false; c.pc=0xfb30; n=5; break; }
    case 0xfb30: /* LDA */ { if (!load(b, ABS, 0x8007u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb33; n=5; break; }
    case 0xfb33: /* ADC */ { v=0x0000u; arith(&c,v,false); c.pc=0xfb35; n=2; break; }
    case 0xfb35: /* STA */ { if (!store(b, ABS, 0x8007u, c.x, c.y, c.a)) return false; c.pc=0xfb38; n=5; break; }
    case 0xfb38: /* LDY */ { v=0x0001u; c.y=v; nz(&c,v); c.pc=0xfb3a; n=2; break; }
    case 0xfb3a: /* LDA */ { v=0x0010u; c.a=v; nz(&c,v); c.pc=0xfb3c; n=2; break; }
    case 0xfb3c: /* STA */ { if (!store(b, IZ, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfb3e; n=7; break; }
    case 0xfb3e: /* LDA */ { v=0x0000u; c.a=v; nz(&c,v); c.pc=0xfb40; n=2; break; }
    case 0xfb40: /* STA */ { if (!store(b, IY, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfb42; n=7; break; }
    case 0xfb42: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfb43; n=2; break; }
    case 0xfb43: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfb44: /* SEC */ { c.p|=1u; c.pc=0xfb45; n=2; break; }
    case 0xfb45: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfb46: /* LDA */ { if (!load(b, ZP, 0x00feu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb48; n=4; break; }
    case 0xfb48: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfb49; n=2; break; }
    case 0xfb49: /* ADC */ { if (!load(b, ZP, 0x00fcu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfb4b; n=4; break; }
    case 0xfb4b: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfb4d; n=4; break; }
    case 0xfb4d: /* LDA */ { if (!load(b, ZP, 0x00ffu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb4f; n=4; break; }
    case 0xfb4f: /* ADC */ { if (!load(b, ZP, 0x00fdu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfb51; n=4; break; }
    case 0xfb51: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xfb53; n=4; break; }
    case 0xfb53: /* LDA */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb55; n=4; break; }
    case 0xfb55: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfb56; n=2; break; }
    case 0xfb56: /* ADC */ { v=0x0010u; arith(&c,v,false); c.pc=0xfb58; n=2; break; }
    case 0xfb58: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfb5a; n=4; break; }
    case 0xfb5a: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb5c; n=4; break; }
    case 0xfb5c: /* ADC */ { v=0x0000u; arith(&c,v,false); c.pc=0xfb5e; n=2; break; }
    case 0xfb5e: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xfb60; n=4; break; }
    case 0xfb60: /* LDY */ { v=0x0001u; c.y=v; nz(&c,v); c.pc=0xfb62; n=2; break; }
    case 0xfb62: /* LDA */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb64; n=4; break; }
    case 0xfb64: /* SEC */ { c.p|=1u; c.pc=0xfb65; n=2; break; }
    case 0xfb65: /* SBC */ { if (!load(b, IZ, 0x00f0u, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xfb67; n=7; break; }
    case 0xfb67: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfb69; n=4; break; }
    case 0xfb69: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb6b; n=4; break; }
    case 0xfb6b: /* SBC */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xfb6d; n=7; break; }
    case 0xfb6d: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xfb6f; n=4; break; }
    case 0xfb6f: /* LDA */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb71; n=4; break; }
    case 0xfb71: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfb72; n=2; break; }
    case 0xfb72: /* ADC */ { v=0x0010u; arith(&c,v,false); c.pc=0xfb74; n=2; break; }
    case 0xfb74: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfb76; n=4; break; }
    case 0xfb76: /* LDA */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb78; n=4; break; }
    case 0xfb78: /* ADC */ { v=0x0000u; arith(&c,v,false); c.pc=0xfb7a; n=2; break; }
    case 0xfb7a: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xfb7c; n=4; break; }
    case 0xfb7c: /* LDA */ { if (!load(b, ZP, 0x00feu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb7e; n=4; break; }
    case 0xfb7e: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfb7f; n=2; break; }
    case 0xfb7f: /* ADC */ { if (!load(b, ZP, 0x00ecu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfb81; n=4; break; }
    case 0xfb81: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfb83; n=4; break; }
    case 0xfb83: /* LDA */ { if (!load(b, ZP, 0x00ffu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb85; n=4; break; }
    case 0xfb85: /* ADC */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfb87; n=4; break; }
    case 0xfb87: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xfb89; n=4; break; }
    case 0xfb89: /* LDA */ { if (!load(b, ZP, 0x00fcu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb8b; n=4; break; }
    case 0xfb8b: /* STA */ { if (!store(b, ABS, 0x22b3u, c.x, c.y, c.a)) return false; c.pc=0xfb8e; n=5; break; }
    case 0xfb8e: /* LDA */ { if (!load(b, ZP, 0x00fdu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb90; n=4; break; }
    case 0xfb90: /* STA */ { if (!store(b, ABS, 0x22b4u, c.x, c.y, c.a)) return false; c.pc=0xfb93; n=5; break; }
    case 0xfb93: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb95; n=4; break; }
    case 0xfb95: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfb96: /* LDA */ { if (!load(b, ZP, 0x00f8u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb98; n=4; break; }
    case 0xfb98: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfb9a; n=4; break; }
    case 0xfb9a: /* LDA */ { if (!load(b, ZP, 0x00f9u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfb9c; n=4; break; }
    case 0xfb9c: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xfb9e; n=4; break; }
    case 0xfb9e: /* JSR */ { if (!push(b,&c,0xfb) || !push(b,&c,0xa0)) return false; c.pc=0xfd7b; n=7; break; }
    case 0xfba1: /* LDA */ { v=0x0010u; c.a=v; nz(&c,v); c.pc=0xfba3; n=2; break; }
    case 0xfba3: /* STA */ { if (!store(b, ZP, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfba5; n=4; break; }
    case 0xfba5: /* LDA */ { v=0x0080u; c.a=v; nz(&c,v); c.pc=0xfba7; n=2; break; }
    case 0xfba7: /* STA */ { if (!store(b, ZP, 0x00f1u, c.x, c.y, c.a)) return false; c.pc=0xfba9; n=4; break; }
    case 0xfba9: /* LDY */ { v=0x0001u; c.y=v; nz(&c,v); c.pc=0xfbab; n=2; break; }
    case 0xfbab: /* LDA */ { if (!load(b, IZ, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbad; n=7; break; }
    case 0xfbad: /* ORA */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; c.a |= v; nz(&c,c.a); c.pc=0xfbaf; n=7; break; }
    case 0xfbaf: /* BEQ */ { if ((c.p&2u)) { c.pc=0xfbfa; n=4; } else { c.pc=0xfbb1; n=2; } break; }
    case 0xfbb1: /* LDA */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbb3; n=4; break; }
    case 0xfbb3: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfbb4; n=2; break; }
    case 0xfbb4: /* ADC */ { v=0x0004u; arith(&c,v,false); c.pc=0xfbb6; n=2; break; }
    case 0xfbb6: /* STA */ { if (!store(b, ZP, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfbb8; n=4; break; }
    case 0xfbb8: /* LDA */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbba; n=4; break; }
    case 0xfbba: /* ADC */ { v=0x0000u; arith(&c,v,false); c.pc=0xfbbc; n=2; break; }
    case 0xfbbc: /* STA */ { if (!store(b, ZP, 0x00f1u, c.x, c.y, c.a)) return false; c.pc=0xfbbe; n=4; break; }
    case 0xfbbe: /* CLY */ { c.y=0; c.pc=0xfbbf; n=2; break; }
    case 0xfbbf: /* LDA */ { if (!load(b, IY, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbc1; n=7; break; }
    case 0xfbc1: /* CMP */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; compare(&c,c.a,v); c.pc=0xfbc3; n=7; break; }
    case 0xfbc3: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfbd9; n=4; } else { c.pc=0xfbc5; n=2; } break; }
    case 0xfbc5: /* INY */ { ++c.y; nz(&c,c.y); c.pc=0xfbc6; n=2; break; }
    case 0xfbc6: /* CPY */ { v=0x000cu; compare(&c,c.y,v); c.pc=0xfbc8; n=2; break; }
    case 0xfbc8: /* BCC */ { if (!(c.p&1u)) { c.pc=0xfbbf; n=4; } else { c.pc=0xfbca; n=2; } break; }
    case 0xfbca: /* LDA */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbcc; n=4; break; }
    case 0xfbcc: /* SEC */ { c.p|=1u; c.pc=0xfbcd; n=2; break; }
    case 0xfbcd: /* SBC */ { v=0x0004u; arith(&c,v,true); c.pc=0xfbcf; n=2; break; }
    case 0xfbcf: /* STA */ { if (!store(b, ZP, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfbd1; n=4; break; }
    case 0xfbd1: /* LDA */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbd3; n=4; break; }
    case 0xfbd3: /* SBC */ { v=0x0000u; arith(&c,v,true); c.pc=0xfbd5; n=2; break; }
    case 0xfbd5: /* STA */ { if (!store(b, ZP, 0x00f1u, c.x, c.y, c.a)) return false; c.pc=0xfbd7; n=4; break; }
    case 0xfbd7: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfbd8; n=2; break; }
    case 0xfbd8: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfbd9: /* LDA */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbdb; n=4; break; }
    case 0xfbdb: /* SEC */ { c.p|=1u; c.pc=0xfbdc; n=2; break; }
    case 0xfbdc: /* SBC */ { v=0x0004u; arith(&c,v,true); c.pc=0xfbde; n=2; break; }
    case 0xfbde: /* STA */ { if (!store(b, ZP, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfbe0; n=4; break; }
    case 0xfbe0: /* LDA */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbe2; n=4; break; }
    case 0xfbe2: /* SBC */ { v=0x0000u; arith(&c,v,true); c.pc=0xfbe4; n=2; break; }
    case 0xfbe4: /* STA */ { if (!store(b, ZP, 0x00f1u, c.x, c.y, c.a)) return false; c.pc=0xfbe6; n=4; break; }
    case 0xfbe6: /* LDY */ { v=0x0001u; c.y=v; nz(&c,v); c.pc=0xfbe8; n=2; break; }
    case 0xfbe8: /* LDA */ { if (!load(b, IY, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbea; n=7; break; }
    case 0xfbea: /* PHA */ { if (!push(b,&c,c.a)) return false; c.pc=0xfbeb; n=3; break; }
    case 0xfbeb: /* LDA */ { if (!load(b, IZ, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbed; n=7; break; }
    case 0xfbed: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfbee; n=2; break; }
    case 0xfbee: /* ADC */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfbf0; n=4; break; }
    case 0xfbf0: /* STA */ { if (!store(b, ZP, 0x00f0u, c.x, c.y, c.a)) return false; c.pc=0xfbf2; n=4; break; }
    case 0xfbf2: /* PLA */ { if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); c.pc=0xfbf3; n=4; break; }
    case 0xfbf3: /* ADC */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfbf5; n=4; break; }
    case 0xfbf5: /* STA */ { if (!store(b, ZP, 0x00f1u, c.x, c.y, c.a)) return false; c.pc=0xfbf7; n=4; break; }
    case 0xfbf7: /* JMP */ { c.pc=0xfba9; n=4; break; }
    case 0xfbfa: /* SEC */ { c.p|=1u; c.pc=0xfbfb; n=2; break; }
    case 0xfbfb: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfbfc: /* LDA */ { if (!load(b, ZP, 0x00f0u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfbfe; n=4; break; }
    case 0xfbfe: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfc00; n=4; break; }
    case 0xfc00: /* LDA */ { if (!load(b, ZP, 0x00f1u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfc02; n=4; break; }
    case 0xfc02: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xfc04; n=4; break; }
    case 0xfc04: /* LDY */ { v=0x0001u; c.y=v; nz(&c,v); c.pc=0xfc06; n=2; break; }
    case 0xfc06: /* LDA */ { if (!load(b, IZ, 0x00ecu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfc08; n=7; break; }
    case 0xfc08: /* SEC */ { c.p|=1u; c.pc=0xfc09; n=2; break; }
    case 0xfc09: /* SBC */ { v=0x0004u; arith(&c,v,true); c.pc=0xfc0b; n=2; break; }
    case 0xfc0b: /* STA */ { if (!store(b, ABS, 0x22b3u, c.x, c.y, c.a)) return false; c.pc=0xfc0e; n=5; break; }
    case 0xfc0e: /* LDA */ { if (!load(b, IY, 0x00ecu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfc10; n=7; break; }
    case 0xfc10: /* SBC */ { v=0x0000u; arith(&c,v,true); c.pc=0xfc12; n=2; break; }
    case 0xfc12: /* STA */ { if (!store(b, ABS, 0x22b4u, c.x, c.y, c.a)) return false; c.pc=0xfc15; n=5; break; }
    case 0xfc15: /* STZ */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, 0)) return false; c.pc=0xfc17; n=4; break; }
    case 0xfc17: /* STZ */ { if (!store(b, ZP, 0x00efu, c.x, c.y, 0)) return false; c.pc=0xfc19; n=4; break; }
    case 0xfc19: /* LDY */ { v=0x0004u; c.y=v; nz(&c,v); c.pc=0xfc1b; n=2; break; }
    case 0xfc1b: /* LDA */ { if (!load(b, IY, 0x00ecu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfc1d; n=7; break; }
    case 0xfc1d: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfc1e; n=2; break; }
    case 0xfc1e: /* ADC */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfc20; n=4; break; }
    case 0xfc20: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfc22; n=4; break; }
    case 0xfc22: /* CLA */ { c.a=0; c.pc=0xfc23; n=2; break; }
    case 0xfc23: /* ADC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfc25; n=4; break; }
    case 0xfc25: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xfc27; n=4; break; }
    case 0xfc27: /* INY */ { ++c.y; nz(&c,c.y); c.pc=0xfc28; n=2; break; }
    case 0xfc28: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfc2c; n=4; } else { c.pc=0xfc2a; n=2; } break; }
    case 0xfc2a: /* INC */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; ++v; nz(&c,v); if (!store(b, ZP, 0x00edu, c.x, c.y, v)) return false; c.pc=0xfc2c; n=6; break; }
    case 0xfc2c: /* JSR */ { if (!push(b,&c,0xfc) || !push(b,&c,0x2e)) return false; c.pc=0xfd97; n=7; break; }
    case 0xfc2f: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfc1b; n=4; } else { c.pc=0xfc31; n=2; } break; }
    case 0xfc31: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfcd3: /* LDA */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfcd6; n=5; break; }
    case 0xfcd6: /* ORA */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; c.a |= v; nz(&c,c.a); c.pc=0xfcd9; n=5; break; }
    case 0xfcd9: /* BEQ */ { if ((c.p&2u)) { c.pc=0xfd05; n=4; } else { c.pc=0xfcdb; n=2; } break; }
    case 0xfcdb: /* JSR */ { if (!push(b,&c,0xfc) || !push(b,&c,0xdd)) return false; c.pc=0xfd41; n=7; break; }
    case 0xfcde: /* CLY */ { c.y=0; c.pc=0xfcdf; n=2; break; }
    case 0xfcdf: /* TXA */ { c.a=c.x; nz(&c,c.a); c.pc=0xfce0; n=2; break; }
    case 0xfce0: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfcf5; n=4; } else { c.pc=0xfce2; n=2; } break; }
    case 0xfce2: /* LDA */ { if (!load(b, IY, 0x00ecu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfce4; n=7; break; }
    case 0xfce4: /* STA */ { if (!store(b, IY, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfce6; n=7; break; }
    case 0xfce6: /* TYA */ { c.a=c.y; nz(&c,c.a); c.pc=0xfce7; n=2; break; }
    case 0xfce7: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfced; n=4; } else { c.pc=0xfce9; n=2; } break; }
    case 0xfce9: /* DEC */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; --v; nz(&c,v); if (!store(b, ZP, 0x00edu, c.x, c.y, v)) return false; c.pc=0xfceb; n=6; break; }
    case 0xfceb: /* DEC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; --v; nz(&c,v); if (!store(b, ZP, 0x00efu, c.x, c.y, v)) return false; c.pc=0xfced; n=6; break; }
    case 0xfced: /* DEY */ { --c.y; nz(&c,c.y); c.pc=0xfcee; n=2; break; }
    case 0xfcee: /* JSR */ { if (!push(b,&c,0xfc) || !push(b,&c,0xf0)) return false; c.pc=0xfd97; n=7; break; }
    case 0xfcf1: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfce2; n=4; } else { c.pc=0xfcf3; n=2; } break; }
    case 0xfcf3: /* BEQ */ { if ((c.p&2u)) { c.pc=0xfd05; n=4; } else { c.pc=0xfcf5; n=2; } break; }
    case 0xfcf5: /* LDA */ { if (!load(b, IY, 0x00ecu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfcf7; n=7; break; }
    case 0xfcf7: /* STA */ { if (!store(b, IY, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfcf9; n=7; break; }
    case 0xfcf9: /* INY */ { ++c.y; nz(&c,c.y); c.pc=0xfcfa; n=2; break; }
    case 0xfcfa: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfd00; n=4; } else { c.pc=0xfcfc; n=2; } break; }
    case 0xfcfc: /* INC */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; ++v; nz(&c,v); if (!store(b, ZP, 0x00edu, c.x, c.y, v)) return false; c.pc=0xfcfe; n=6; break; }
    case 0xfcfe: /* INC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; ++v; nz(&c,v); if (!store(b, ZP, 0x00efu, c.x, c.y, v)) return false; c.pc=0xfd00; n=6; break; }
    case 0xfd00: /* JSR */ { if (!push(b,&c,0xfd) || !push(b,&c,0x02)) return false; c.pc=0xfd97; n=7; break; }
    case 0xfd03: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfcf5; n=4; } else { c.pc=0xfd05; n=2; } break; }
    case 0xfd05: /* LDA */ { if (!load(b, ABS, 0x8006u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd08; n=5; break; }
    case 0xfd08: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfd0a; n=4; break; }
    case 0xfd0a: /* LDA */ { if (!load(b, ABS, 0x8007u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd0d; n=5; break; }
    case 0xfd0d: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xfd0f; n=4; break; }
    case 0xfd0f: /* LDY */ { v=0x0001u; c.y=v; nz(&c,v); c.pc=0xfd11; n=2; break; }
    case 0xfd11: /* CLA */ { c.a=0; c.pc=0xfd12; n=2; break; }
    case 0xfd12: /* STA */ { if (!store(b, IZ, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfd14; n=7; break; }
    case 0xfd14: /* STA */ { if (!store(b, IY, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfd16; n=7; break; }
    case 0xfd16: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfd2c: /* JSR */ { if (!push(b,&c,0xfd) || !push(b,&c,0x2e)) return false; c.pc=0xfd7b; n=7; break; }
    case 0xfd2f: /* CLY */ { c.y=0; c.pc=0xfd30; n=2; break; }
    case 0xfd30: /* LDA */ { if (!load(b, IY, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd32; n=7; break; }
    case 0xfd32: /* STA */ { if (!store(b, IY, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfd34; n=7; break; }
    case 0xfd34: /* INY */ { ++c.y; nz(&c,c.y); c.pc=0xfd35; n=2; break; }
    case 0xfd35: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfd3b; n=4; } else { c.pc=0xfd37; n=2; } break; }
    case 0xfd37: /* INC */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; ++v; nz(&c,v); if (!store(b, ZP, 0x00edu, c.x, c.y, v)) return false; c.pc=0xfd39; n=6; break; }
    case 0xfd39: /* INC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; ++v; nz(&c,v); if (!store(b, ZP, 0x00efu, c.x, c.y, v)) return false; c.pc=0xfd3b; n=6; break; }
    case 0xfd3b: /* JSR */ { if (!push(b,&c,0xfd) || !push(b,&c,0x3d)) return false; c.pc=0xfd97; n=7; break; }
    case 0xfd3e: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfd30; n=4; } else { c.pc=0xfd40; n=2; } break; }
    case 0xfd40: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfd41: /* LDA */ { if (!load(b, ZP, 0x00ecu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd43; n=4; break; }
    case 0xfd43: /* SEC */ { c.p|=1u; c.pc=0xfd44; n=2; break; }
    case 0xfd44: /* SBC */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xfd46; n=4; break; }
    case 0xfd46: /* LDA */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd48; n=4; break; }
    case 0xfd48: /* SBC */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; arith(&c,v,true); c.pc=0xfd4a; n=4; break; }
    case 0xfd4a: /* BCS */ { if ((c.p&1u)) { c.pc=0xfd78; n=4; } else { c.pc=0xfd4c; n=2; } break; }
    case 0xfd4c: /* JSR */ { if (!push(b,&c,0xfd) || !push(b,&c,0x4e)) return false; c.pc=0xfd97; n=7; break; }
    case 0xfd4f: /* LDA */ { if (!load(b, ZP, 0x00ecu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd51; n=4; break; }
    case 0xfd51: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfd52; n=2; break; }
    case 0xfd52: /* ADC */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfd55; n=5; break; }
    case 0xfd55: /* STA */ { if (!store(b, ZP, 0x00ecu, c.x, c.y, c.a)) return false; c.pc=0xfd57; n=4; break; }
    case 0xfd57: /* LDA */ { if (!load(b, ZP, 0x00edu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd59; n=4; break; }
    case 0xfd59: /* ADC */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfd5c; n=5; break; }
    case 0xfd5c: /* STA */ { if (!store(b, ZP, 0x00edu, c.x, c.y, c.a)) return false; c.pc=0xfd5e; n=4; break; }
    case 0xfd5e: /* LDA */ { if (!load(b, ZP, 0x00eeu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd60; n=4; break; }
    case 0xfd60: /* CLC */ { c.p&=(uint8_t)~1u; c.pc=0xfd61; n=2; break; }
    case 0xfd61: /* ADC */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfd64; n=5; break; }
    case 0xfd64: /* STA */ { if (!store(b, ZP, 0x00eeu, c.x, c.y, c.a)) return false; c.pc=0xfd66; n=4; break; }
    case 0xfd66: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd68; n=4; break; }
    case 0xfd68: /* ADC */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; arith(&c,v,false); c.pc=0xfd6b; n=5; break; }
    case 0xfd6b: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xfd6d; n=4; break; }
    case 0xfd6d: /* INC */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; ++v; nz(&c,v); if (!store(b, ABS, 0x22b3u, c.x, c.y, v)) return false; c.pc=0xfd70; n=7; break; }
    case 0xfd70: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfd75; n=4; } else { c.pc=0xfd72; n=2; } break; }
    case 0xfd72: /* INC */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; ++v; nz(&c,v); if (!store(b, ABS, 0x22b4u, c.x, c.y, v)) return false; c.pc=0xfd75; n=7; break; }
    case 0xfd75: /* LDX */ { v=0x0000u; c.x=v; nz(&c,v); c.pc=0xfd77; n=2; break; }
    case 0xfd77: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfd78: /* LDX */ { v=0x0002u; c.x=v; nz(&c,v); c.pc=0xfd7a; n=2; break; }
    case 0xfd7a: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfd7b: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd7d; n=4; break; }
    case 0xfd7d: /* ROL */ { { uint8_t carry=c.a>>7; c.a=(uint8_t)((c.a<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); nz(&c,c.a); } c.pc=0xfd7e; n=2; break; }
    case 0xfd7e: /* ROL */ { { uint8_t carry=c.a>>7; c.a=(uint8_t)((c.a<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); nz(&c,c.a); } c.pc=0xfd7f; n=2; break; }
    case 0xfd7f: /* ROL */ { { uint8_t carry=c.a>>7; c.a=(uint8_t)((c.a<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); nz(&c,c.a); } c.pc=0xfd80; n=2; break; }
    case 0xfd80: /* ROL */ { { uint8_t carry=c.a>>7; c.a=(uint8_t)((c.a<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); nz(&c,c.a); } c.pc=0xfd81; n=2; break; }
    case 0xfd81: /* AND */ { v=0x0007u; c.a &= v; nz(&c,c.a); c.pc=0xfd83; n=2; break; }
    case 0xfd83: /* TAX */ { c.x=c.a; nz(&c,c.x); c.pc=0xfd84; n=2; break; }
    case 0xfd84: /* LDA */ { if (!load(b, AX, 0x22b5u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd87; n=5; break; }
    case 0xfd87: /* TAM */ { if (!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false; c.pc=0xfd89; n=5; break; }
    case 0xfd89: /* LDA */ { if (!load(b, AX, 0x22b6u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd8c; n=5; break; }
    case 0xfd8c: /* TAM */ { if (!theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false; c.pc=0xfd8e; n=5; break; }
    case 0xfd8e: /* LDA */ { if (!load(b, ZP, 0x00efu, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd90; n=4; break; }
    case 0xfd90: /* AND */ { v=0x001fu; c.a &= v; nz(&c,c.a); c.pc=0xfd92; n=2; break; }
    case 0xfd92: /* ORA */ { v=0x00a0u; c.a |= v; nz(&c,c.a); c.pc=0xfd94; n=2; break; }
    case 0xfd94: /* STA */ { if (!store(b, ZP, 0x00efu, c.x, c.y, c.a)) return false; c.pc=0xfd96; n=4; break; }
    case 0xfd96: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    case 0xfd97: /* LDA */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfd9a; n=5; break; }
    case 0xfd9a: /* BNE */ { if (!(c.p&2u)) { c.pc=0xfd9f; n=4; } else { c.pc=0xfd9c; n=2; } break; }
    case 0xfd9c: /* DEC */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; --v; nz(&c,v); if (!store(b, ABS, 0x22b4u, c.x, c.y, v)) return false; c.pc=0xfd9f; n=7; break; }
    case 0xfd9f: /* DEC */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; --v; nz(&c,v); if (!store(b, ABS, 0x22b3u, c.x, c.y, v)) return false; c.pc=0xfda2; n=7; break; }
    case 0xfda2: /* LDA */ { if (!load(b, ABS, 0x22b3u, c.x, c.y, &v)) return false; c.a=v; nz(&c,v); c.pc=0xfda5; n=5; break; }
    case 0xfda5: /* ORA */ { if (!load(b, ABS, 0x22b4u, c.x, c.y, &v)) return false; c.a |= v; nz(&c,c.a); c.pc=0xfda8; n=5; break; }
    case 0xfda8: /* RTS */ { if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false; c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
TheronV1BmBodyResult theron_v1_syscard_bm_write_body_step(TheronV1BmEmptyBody *s,
    TheronV1HostAudioClockBridge *audio,uint64_t budget)
{
    if (!s || !s->bound || s->faulted || !s->host || !audio ||
        !audio->line || !audio->audio || s->host->cpu.pc!=s->pc ||
        !(s->host->cpu.p&4u) || s->speed!=THERON_CPU_CLOCK_LOW)
        return THERON_BM_BODY_ERROR;
    if (audio->line->between_frames) return THERON_BM_BODY_FRAME;
    if (s->remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(audio,s->remaining,budget,&used);
        if (used>s->remaining) goto fault;
        s->remaining-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BM_BODY_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED || s->remaining) goto fault;
        return THERON_BM_BODY_STEP;
    }
    if (s->pc==0xfc7f) return THERON_BM_BODY_READY;
    if (!theron_v1_host_line_clock_can_advance(audio->line,84u,budget)) goto fault;
    TheronV1AdpcmSchedule probe=*audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,84u)!=THERON_V1_ADPCM_ADVANCE_OK) goto fault;
    unsigned cycles;
    if (!execute(&s->host->bus,&s->host->cpu,&cycles) || cycles>7) goto fault;
    s->pc=s->host->cpu.pc; s->remaining=(uint64_t)cycles*12u;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(audio,s->remaining,budget,&used);
    if (used>s->remaining) goto fault;
    s->remaining-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BM_BODY_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED || s->remaining) goto fault;
    return THERON_BM_BODY_STEP;
fault:
    s->faulted=true; return THERON_BM_BODY_ERROR;
}

TheronV1BmBodyResult theron_v1_syscard_bm_read_body_step(TheronV1BmEmptyBody *s,
    TheronV1HostAudioClockBridge *audio,uint64_t budget)
{
    return theron_v1_syscard_bm_write_body_step(s,audio,budget);
}
