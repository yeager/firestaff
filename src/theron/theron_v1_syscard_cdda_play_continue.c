#include "theron_v1_syscard_cdda_play_continue.h"
#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_syscard_cdda_play_handshake.h"
#include "theron_v1_syscard_cd_finish.h"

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
{
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),v)) return false;
    ++c->sp; return true;
}
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u));
    nz(c,(uint8_t)(c->a-v));
}
TheronV1CddaPlayContinueResult theron_v1_syscard_cdda_play_continue_step(
    TheronV1CddaPlayContinuation *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || !b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CDDA_CONTINUE_INVALID;
    if (s->phase==1 && cpu->pc!=0xee46u && cpu->pc!=0xeef2u) {
        TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(b,cpu,cycles);
        if (r==THERON_CD_FINISH_BOUNDARY) { *cycles=0; return THERON_CDDA_CONTINUE_BOUNDARY; }
        return r==THERON_CD_FINISH_STEP ? THERON_CDDA_CONTINUE_STEP : THERON_CDDA_CONTINUE_INVALID;
    }
    if (s->phase==2) {
        TheronV1CddaPlayHandshakeResult r=theron_v1_syscard_cdda_play_handshake_step(b,cpu,cycles);
        if (r==THERON_CDDA_PLAY_HANDSHAKE_RETURN && cpu->pc==0xeec1u) {
            s->phase=3; return THERON_CDDA_CONTINUE_STEP;
        }
        return r==THERON_CDDA_PLAY_HANDSHAKE_STEP ? THERON_CDDA_CONTINUE_STEP : THERON_CDDA_CONTINUE_INVALID;
    }
    if (s->phase>3) return THERON_CDDA_CONTINUE_INVALID;
    uint16_t pc=cpu->pc;
    bool valid;
    if (pc>=0xf0eeu && pc<=0xf0f8u) {
        unsigned off=(pc==0xf0eeu || pc==0xf0f8u) ? 0u :
            (pc==0xf0efu || pc==0xf0f7u) ? 1u : 1u;
        valid=frame(b,cpu->sp,off,0xee5fu) &&
            theron_v1_syscard_cdda_play_caller(b,cpu->sp,off+2u);
    } else if (pc>=0xf327u && pc<=0xf336u) {
        valid=cpu->x==4 && (cpu->y==2 || cpu->y==3) &&
            (frame(b,cpu->sp,0,0xee7bu) || frame(b,cpu->sp,0,0xee90u)) &&
            theron_v1_syscard_cdda_play_caller(b,cpu->sp,2);
    } else valid=theron_v1_syscard_cdda_play_caller(b,cpu->sp,0);
    if (!valid) return THERON_CDDA_CONTINUE_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t v;
    switch (c.pc) {
    case 0xee43:
        if (!call(b,&c,0xe9c5)) return THERON_CDDA_CONTINUE_INVALID;
        s->phase=1; n=7; break;
    case 0xee46: cmp(&c,0); c.pc=0xee48; s->phase=0; n=2; break;
    case 0xee48: c.pc=(c.p&2u) ? 0xee55 : 0xee4a; n=(c.p&2u) ? 4 : 2; break;
    case 0xee4a: case 0xee93:
        *cycles=0; return THERON_CDDA_CONTINUE_BOUNDARY;
    case 0xee55:
        if (!rd(b,0x20fb,&c.a)) return THERON_CDDA_CONTINUE_INVALID;
        nz(&c,c.a); c.pc=0xee57; n=4; break;
    case 0xee57: c.a&=1u; nz(&c,c.a); c.pc=0xee59; n=2; break;
    case 0xee59: c.pc=(c.p&2u) ? 0xee5d : 0xee5b; n=(c.p&2u) ? 4 : 2; break;
    case 0xee5b: c.a=0; ++c.pc; n=2; break; /* CLA preserves P */
    case 0xee5c:
        if (!rts(b,&c)) return THERON_CDDA_CONTINUE_INVALID;
        n=7; *cpu=c; *cycles=n; return THERON_CDDA_CONTINUE_DONE;
    case 0xee5d: if (!call(b,&c,0xf0ee)) return THERON_CDDA_CONTINUE_INVALID; n=7; break;
    case 0xee60: c.a=0xd9; nz(&c,c.a); c.pc=0xee62; n=2; break;
    case 0xee62:
        if (!wr(b,0x224c,c.a)) return THERON_CDDA_CONTINUE_INVALID;
        c.pc=0xee65; n=5; break;
    case 0xee65: case 0xee6c:
        if (!rd(b,0x20ff,&c.a)) return THERON_CDDA_CONTINUE_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xee67: case 0xee6e:
        c.a&=c.pc==0xee67 ? 7u : 0xc0u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xee69: case 0xee70:
        if (!wr(b,c.pc==0xee69 ? 0x224d : 0x2255,c.a)) return THERON_CDDA_CONTINUE_INVALID;
        c.pc+=3; n=5; break;
    case 0xee73: c.pc=(c.p&2u) ? 0xee75 : 0xee7e; n=(c.p&2u) ? 2 : 4; break;
    case 0xee75: case 0xee8a: c.x=4; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xee77: case 0xee8c:
        c.y=c.pc==0xee77 ? 3 : 2; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xee79: case 0xee8e:
        if (!call(b,&c,0xf327)) return THERON_CDDA_CONTINUE_INVALID;
        n=7; break;
    case 0xee7c: case 0xee91: c.pc=0xeebe; n=4; break;
    case 0xee7e: case 0xee82: cmp(&c,c.pc==0xee7e ? 0xc0 : 0x80); c.pc+=2; n=2; break;
    case 0xee80: c.pc=(c.p&2u) ? 0xee93 : 0xee82; n=(c.p&2u) ? 4 : 2; break;
    case 0xee84: c.pc=(c.p&2u) ? 0xee86 : 0xee8a; n=(c.p&2u) ? 2 : 4; break;
    case 0xee86: case 0xee88:
        if (!wr(b,c.pc==0xee86 ? 0x20fd : 0x20fe,0)) return THERON_CDDA_CONTINUE_INVALID;
        c.pc+=2; n=4; break;
    case 0xeebe:
        if (!call(b,&c,0xe900)) return THERON_CDDA_CONTINUE_INVALID;
        s->phase=2; n=7; break;
    case 0xeec1: cmp(&c,0xd8); c.pc=0xeec3; n=2; break;
    case 0xeec3: c.pc=(c.p&2u) ? 0xeee5 : 0xeec5; n=(c.p&2u) ? 4 : 2; break;
    case 0xeec5: case 0xeee5:
        if (!rd(b,0x224d,&c.a)) return THERON_CDDA_CONTINUE_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xeec8: case 0xeee8: cmp(&c,4); c.pc+=2; n=2; break;
    case 0xeeca: case 0xeeea:
        c.pc=(c.p&2u) ? (c.pc==0xeeca ? 0xeecc : 0xeeec) :
            (c.pc==0xeeca ? 0xeecf : 0xeeef);
        n=(c.p&2u) ? 2 : 4; break;
    case 0xeecc:
        if (!rd(b,0x229c,&c.a)) return THERON_CDDA_CONTINUE_INVALID;
        nz(&c,c.a); c.pc=0xeecf; n=5; break;
    case 0xeecf: case 0xeeec:
        if (!wr(b,0x229c,c.a)) return THERON_CDDA_CONTINUE_INVALID;
        c.pc+=3; n=5; break;
    case 0xeed2: case 0xeed6: cmp(&c,c.pc==0xeed2 ? 1 : 2); c.pc+=2; n=2; break;
    case 0xeed4: c.pc=(c.p&2u) ? 0xee5b : 0xeed6; n=(c.p&2u) ? 4 : 2; break;
    case 0xeed8: c.pc=(c.p&2u) ? 0xeeda : 0xeee5; n=(c.p&2u) ? 2 : 4; break;
    case 0xeeda:
        if (!wr(b,0x22a4,0)) return THERON_CDDA_CONTINUE_INVALID;
        c.pc=0xeedd; n=5; break;
    case 0xeedd: c.a=0x20; nz(&c,c.a); c.pc=0xeedf; n=2; break;
    case 0xeedf:
        if (!rd(b,0x1802,&v) || !wr(b,0x1802,(uint8_t)(v|c.a)))
            return THERON_CDDA_CONTINUE_INVALID;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v|c.a) ? 0u : 2u));
        c.pc=0xeee2; n=7; break;
    case 0xeee2: c.pc=0xee5b; n=4; break;
    case 0xeeef:
        if (!call(b,&c,0xe9c5)) return THERON_CDDA_CONTINUE_INVALID;
        s->phase=1; n=7; break;
    case 0xeef2: cmp(&c,0); c.pc=0xeef4; s->phase=3; n=2; break;
    case 0xeef4: c.pc=(c.p&2u) ? 0xef01 : 0xeef6; n=(c.p&2u) ? 4 : 2; break;
    case 0xeef6: *cycles=0; return THERON_CDDA_CONTINUE_BOUNDARY;
    case 0xef01:
        if (!rts(b,&c)) return THERON_CDDA_CONTINUE_INVALID;
        *cpu=c; *cycles=7; return THERON_CDDA_CONTINUE_DONE;
    case 0xf0ee: if (!push(b,&c,c.x)) return THERON_CDDA_CONTINUE_INVALID; ++c.pc; n=3; break;
    case 0xf0ef: c.x=9; nz(&c,c.x); c.pc=0xf0f1; n=2; break;
    case 0xf0f1:
        if (c.x>9 || !wr(b,(uint16_t)(0x224cu+c.x),0)) return THERON_CDDA_CONTINUE_INVALID;
        c.pc=0xf0f4; n=5; break;
    case 0xf0f4: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf0f5: c.pc=(c.p&2u) ? 0xf0f7 : 0xf0f1; n=(c.p&2u) ? 2 : 4; break;
    case 0xf0f7: if (!pop(b,&c,&c.x)) return THERON_CDDA_CONTINUE_INVALID; nz(&c,c.x); ++c.pc; n=4; break;
    case 0xf0f8: if (!rts(b,&c)) return THERON_CDDA_CONTINUE_INVALID; n=7; break;
    case 0xf327: case 0xf32c: case 0xf331:
        if (!rd(b,(uint16_t)(0x20f8u+c.x+(c.pc==0xf327 ? 0 : c.pc==0xf32c ? 1 : 2)),&c.a))
            return THERON_CDDA_CONTINUE_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xf329: case 0xf32e: case 0xf333:
        v=c.pc==0xf329 ? 0x4c : c.pc==0xf32e ? 0x4d : 0x4e;
        if (!wr(b,(uint16_t)(0x2200u|v)+c.y,c.a)) return THERON_CDDA_CONTINUE_INVALID;
        c.pc+=3; n=5; break;
    case 0xf336: if (!rts(b,&c)) return THERON_CDDA_CONTINUE_INVALID; n=7; break;
    default: return THERON_CDDA_CONTINUE_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CDDA_CONTINUE_STEP;
}
