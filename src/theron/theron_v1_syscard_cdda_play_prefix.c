#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_native_boot_pointer.h"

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
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u));
    nz(c,(uint8_t)(c->a-v));
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
static bool outer(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    uint8_t lo,hi,op,l,h;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi)) return false;
    uint16_t a=(uint16_t)(lo|((uint16_t)hi<<8));
    /* Only the two authenticated regional track-13/17 setup calls. */
    if (b->mpr[2]==0x80u && a==0x4411u) {
        if (!frame(b,sp,off+2u,0x42bcu) || !frame(b,sp,off+4u,0x429cu) ||
            !(frame(b,sp,off+8u,0x401du) ||
              theron_v1_native_stage_root_frame(b,sp,off+2u))) return false;
    } else if (b->mpr[2]!=0x68u || (a!=0x440du && a!=0x4411u)) return false;
    return rd(b,(uint16_t)(a-2u),&op) && rd(b,(uint16_t)(a-1u),&l) &&
        rd(b,a,&h) && op==0x20u && l==0x12u && h==0xe0u;
}
bool theron_v1_syscard_cdda_play_caller(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off)
{
    return b && b->bound && outer(b,sp,off);
}
bool theron_v1_syscard_cdda_play_context(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off)
{
    return b && b->bound && (frame(b,sp,off,0xee42u) || frame(b,sp,off,0xeec0u)) && outer(b,sp,off+2u);
}
/* The source saves registers, clears the CDB, then selects the BH=$80
 * track-address branch. Other address modes are intentionally unsupported. */
TheronV1CddaPlayPrefixResult theron_v1_syscard_cdda_play_prefix_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CDDA_PLAY_PREFIX_INVALID;
    uint16_t pc=cpu->pc;
    bool valid;
    if (pc>=0xf309u && pc<=0xf317u) {
        unsigned off=(pc==0xf309u || pc==0xf317u) ? 0u :
            (pc==0xf30au || pc==0xf316u) ? 1u : 2u;
        valid=frame(b,cpu->sp,off,0xee12u) && outer(b,cpu->sp,off+2u);
    } else if (pc>=0xf0eeu && pc<=0xf0f8u) {
        unsigned off=(pc==0xf0eeu || pc==0xf0f8u) ? 0u : 1u;
        valid=frame(b,cpu->sp,off,0xee15u) && outer(b,cpu->sp,off+2u);
    } else if (pc>=0xe900u && pc<=0xe947u) {
        valid=frame(b,cpu->sp,0,0xee42u) && outer(b,cpu->sp,2);
    } else if (pc>=0xf327u && pc<=0xf336u) {
        valid=cpu->x==0 && cpu->y==2 && frame(b,cpu->sp,0,0xee3fu) &&
            outer(b,cpu->sp,2);
    } else valid=outer(b,cpu->sp,0);
    if (!valid) return THERON_CDDA_PLAY_PREFIX_INVALID;
    if (pc==0xe012u) {
        uint8_t bh;
        if (!rd(b,0x20fb,&bh) || bh!=0x80u) return THERON_CDDA_PLAY_PREFIX_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    TheronV1CddaPlayPrefixResult result=THERON_CDDA_PLAY_PREFIX_STEP;
    uint8_t v;
    switch(c.pc) {
    case 0xe012: c.pc=0xee10; n=4; break;
    case 0xee10: if (!call(b,&c,0xf309)) return THERON_CDDA_PLAY_PREFIX_INVALID; n=7; break;
    case 0xee13: if (!call(b,&c,0xf0ee)) return THERON_CDDA_PLAY_PREFIX_INVALID; n=7; break;
    case 0xee16:
        if (!rd(b,0x20fb,&c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xee18; n=4; break;
    case 0xee18: c.a&=0xc0u; nz(&c,c.a); c.pc=0xee1a; n=2; break;
    case 0xee1a: cmp(&c,0xc0); c.pc=0xee1c; n=2; break;
    case 0xee1c: c.pc=(c.p&2u) ? 0xee55 : 0xee1e; n=(c.p&2u) ? 4 : 2; break;
    case 0xee1e: cmp(&c,0x80); c.pc=0xee20; n=2; break;
    case 0xee20: c.pc=(c.p&2u) ? 0xee22 : 0xee26; n=(c.p&2u) ? 2 : 4; break;
    case 0xee22: case 0xee24:
        if (!wr(b,c.pc==0xee22 ? 0x20f9 : 0x20fa,0)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc+=2; n=4; break;
    case 0xee26:
        if (!wr(b,0x2255,c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc=0xee29; n=5; break;
    case 0xee29: c.a=0xd8; nz(&c,c.a); c.pc=0xee2b; n=2; break;
    case 0xee2b:
        if (!wr(b,0x224c,c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc=0xee2e; n=5; break;
    case 0xee2e:
        if (!rd(b,0x20fb,&c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xee30; n=4; break;
    case 0xee30: c.pc=(c.p&2u) ? 0xee32 : 0xee3a; n=(c.p&2u) ? 2 : 4; break;
    case 0xee3a: c.x=0; ++c.pc; n=2; break; /* CLX preserves P */
    case 0xee3b: c.y=2; nz(&c,c.y); c.pc=0xee3d; n=2; break;
    case 0xee3d: if (!call(b,&c,0xf327)) return THERON_CDDA_PLAY_PREFIX_INVALID; n=7; break;
    case 0xee40:
        if (!call(b,&c,0xe900)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        n=7; break;
    case 0xe900:
        if (!rd(b,0x22a4,&c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xe903; n=5; break;
    case 0xe903: c.pc=(c.p&2u) ? 0xe905 : 0xe900; n=(c.p&2u) ? 2 : 4; break;
    case 0xe905:
        if (!wr(b,0x229b,0)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc=0xe908; n=5; break;
    case 0xe908: c.a=0x81; nz(&c,c.a); c.pc=0xe90a; n=2; break;
    case 0xe90a:
        if (!wr(b,0x1801,c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc=0xe90d; n=5; break;
    case 0xe90d:
        if (!rd(b,0x1800,&v)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&0x80u) ? 0u : 2u));
        c.pc=0xe911; n=8; break;
    case 0xe911: c.pc=(c.p&2u) ? 0xe944 : 0xe913; n=(c.p&2u) ? 4 : 2; break;
    case 0xe913: c.a=0x60; nz(&c,c.a); c.pc=0xe915; n=2; break;
    case 0xe915:
        if (!rd(b,0x1802,&v) || !wr(b,0x1802,(uint8_t)(v&~c.a)))
            return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&~c.a) ? 0u : 2u));
        c.pc=0xe918; n=7; break;
    case 0xe918: case 0xe944:
        if (!wr(b,0x1800,c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc=c.pc==0xe918 ? 0xe91b : 0xe947;
        n=5; result=THERON_CDDA_PLAY_PREFIX_HANDOFF; break;
    case 0xf309: if (!push(b,&c,c.x)) return THERON_CDDA_PLAY_PREFIX_INVALID; ++c.pc; n=3; break;
    case 0xf30a: if (!push(b,&c,c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID; ++c.pc; n=3; break;
    case 0xf30b: c.x=7; nz(&c,c.x); c.pc=0xf30d; n=2; break;
    case 0xf30d:
        if (c.x>7 || !rd(b,(uint16_t)(0x20f8u+c.x),&c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xf30f; n=4; break;
    case 0xf30f:
        if (c.x>7 || !wr(b,(uint16_t)(0x2260u+c.x),c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc=0xf312; n=5; break;
    case 0xf312: --c.x; nz(&c,c.x); c.pc=0xf313; n=2; break;
    case 0xf313: c.pc=(c.p&0x80u) ? 0xf315 : 0xf30d; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf315: if (!pop(b,&c,&c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID; nz(&c,c.a); ++c.pc; n=4; break;
    case 0xf316: if (!pop(b,&c,&c.x)) return THERON_CDDA_PLAY_PREFIX_INVALID; nz(&c,c.x); ++c.pc; n=4; break;
    case 0xf317: if (!rts(b,&c)) return THERON_CDDA_PLAY_PREFIX_INVALID; n=7; break;
    case 0xf0ee: if (!push(b,&c,c.x)) return THERON_CDDA_PLAY_PREFIX_INVALID; ++c.pc; n=3; break;
    case 0xf0ef: c.x=9; nz(&c,c.x); c.pc=0xf0f1; n=2; break;
    case 0xf0f1:
        if (c.x>9 || !wr(b,(uint16_t)(0x224cu+c.x),0)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc=0xf0f4; n=5; break;
    case 0xf0f4: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf0f5: c.pc=(c.p&2u) ? 0xf0f7 : 0xf0f1; n=(c.p&2u) ? 2 : 4; break;
    case 0xf0f7: if (!pop(b,&c,&c.x)) return THERON_CDDA_PLAY_PREFIX_INVALID; nz(&c,c.x); ++c.pc; n=4; break;
    case 0xf0f8: if (!rts(b,&c)) return THERON_CDDA_PLAY_PREFIX_INVALID; n=7; break;
    case 0xf327: case 0xf32c: case 0xf331:
        if (!rd(b,(uint16_t)(0x20f8u+c.x+(c.pc==0xf327 ? 0u : c.pc==0xf32c ? 1u : 2u)),&c.a))
            return THERON_CDDA_PLAY_PREFIX_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xf329: case 0xf32e: case 0xf333:
        v=c.pc==0xf329 ? 0x4c : c.pc==0xf32e ? 0x4d : 0x4e;
        if (!wr(b,(uint16_t)(0x2200u|v)+c.y,c.a)) return THERON_CDDA_PLAY_PREFIX_INVALID;
        c.pc+=3; n=5; break;
    case 0xf336: if (!rts(b,&c)) return THERON_CDDA_PLAY_PREFIX_INVALID; n=7; break;
    default: return THERON_CDDA_PLAY_PREFIX_INVALID;
    }
    *cpu=c; *cycles=n; return result;
}
