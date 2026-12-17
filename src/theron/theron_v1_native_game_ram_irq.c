#include "theron_v1_native_game_ram_irq.h"
#include "theron_v1_scene_media_internal.h"

static const uint8_t code[]={
    0x48,0xda,0x5a,0x43,0x04,0x48,0x18,0xa9,0x02,0x6d,0xf5,0xff,
    0x53,0x04,0x20,0x43,0x49,0xee,0x31,0x3b,0xd0,0x03,0xee,0x32,
    0x3b,0x68,0x53,0x04,0x7a,0xfa,0x68,0x40
};

bool theron_v1_native_game_ram_irq_source(const uint8_t *track,size_t n,
    const char *md5,TheronV1GameRamIrqSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof code];
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5) ||
        /* Raw JP sector $4C4 / US $4C5, user offset $336. */
        !scene_media_copy_user(track,n,md5,
            (size_t)(jp ? 0x4c4u : 0x4c5u)*2048u+0x336u,actual,sizeof actual) ||
        memcmp(actual,code,sizeof code)) return false;
    *out=(TheronV1GameRamIrqSource){true,jp};
    return true;
}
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
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool code_ok(TheronV1SceneColdMappedBus *b)
{
    uint8_t v;
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0)
        return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x3b36u+i),&v) || v!=code[i]) return false;
    return true;
}
bool theron_v1_native_game_ram_irq_begin(TheronV1GameRamIrq *o,
    const TheronV1GameRamIrqSource *s,TheronV1SceneColdHost *h)
{
    if (!o || !s || !s->ready || !h || !h->bound || h->cpu.pc!=0x3b36 ||
        !(h->cpu.p&4u) || !code_ok(&h->bus)) return false;
    *o=(TheronV1GameRamIrq){.source=*s,.active=true};
    return true;
}
TheronV1GameRamIrqResult theron_v1_native_game_ram_irq_step(
    TheronV1GameRamIrq *o,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles)
{
    if (!o || !o->active || !o->source.ready || !cpu || !cycles ||
        !(cpu->p&4u) || !code_ok(b)) return THERON_GAME_RAM_IRQ_INVALID;
    *cycles=0;
    if (o->waiting) {
        if (cpu->pc!=0x3b47 || cpu->sp!=o->call_sp || b->mpr[2]!=0x82)
            return THERON_GAME_RAM_IRQ_INVALID;
        o->waiting=false;
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
    TheronV1GameRamIrqResult result=THERON_GAME_RAM_IRQ_STEP;
    switch (c.pc) {
    case 0x3b36: case 0x3b37: case 0x3b38:
        v=c.pc==0x3b36 ? c.a : c.pc==0x3b37 ? c.x : c.y;
        if (!push(b,&c,v)) return THERON_GAME_RAM_IRQ_INVALID;
        ++c.pc; n=3; break;
    case 0x3b39: c.a=b->mpr[2]; c.pc+=2; n=4; break;
    case 0x3b3b:
        if (!push(b,&c,c.a)) return THERON_GAME_RAM_IRQ_INVALID;
        ++c.pc; n=3; break;
    case 0x3b3c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3b3d: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3b3f: {
        /* System Card 3's $FFF5 bank identity is $80. The native machine
         * does not require the firmware ROM to be present at runtime. */
        unsigned sum=(unsigned)c.a+0x80u+(c.p&1u);
        v=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(c.a^0x80u)&(c.a^v)&0x80u) ? 0x40u : 0u));
        c.a=v; nz(&c,v); c.pc+=3; n=5; break;
    }
    case 0x3b42:
        if (!theron_v1_scene_cold_bus_set_mpr(b,2,c.a)) return THERON_GAME_RAM_IRQ_INVALID;
        c.pc+=2; n=5; break;
    case 0x3b44:
        if (b->mpr[2]!=0x82) return THERON_GAME_RAM_IRQ_INVALID;
        o->call_sp=c.sp;
        if (!push(b,&c,0x3b) || !push(b,&c,0x46)) return THERON_GAME_RAM_IRQ_INVALID;
        c.pc=0x4943; n=7; o->waiting=true; result=THERON_GAME_RAM_IRQ_CALL; break;
    case 0x3b47: case 0x3b4c: {
        uint16_t a=c.pc==0x3b47 ? 0x3b31u : 0x3b32u;
        if (!rd(b,a,&v)) return THERON_GAME_RAM_IRQ_INVALID;
        ++v;
        if (!wr(b,a,v)) return THERON_GAME_RAM_IRQ_INVALID;
        nz(&c,v); c.pc+=3; n=7; break;
    }
    case 0x3b4a: c.pc=(uint16_t)(c.pc+((c.p&2u) ? 2u : 5u)); n=(c.p&2u) ? 2 : 4; break;
    case 0x3b4f: case 0x3b52: case 0x3b53: case 0x3b54:
        if (!pop(b,&c,&v)) return THERON_GAME_RAM_IRQ_INVALID;
        if (c.pc==0x3b52) c.y=v; else if (c.pc==0x3b53) c.x=v; else c.a=v;
        nz(&c,v); ++c.pc; n=4; break;
    case 0x3b50:
        if (!theron_v1_scene_cold_bus_set_mpr(b,2,c.a)) return THERON_GAME_RAM_IRQ_INVALID;
        c.pc+=2; n=5; break;
    case 0x3b55:
        if (!pop(b,&c,&v) || !pop(b,&c,&lo) || !pop(b,&c,&hi))
            return THERON_GAME_RAM_IRQ_INVALID;
        c.p=v; c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7;
        o->active=false; result=THERON_GAME_RAM_IRQ_RETURN; break;
    default: return THERON_GAME_RAM_IRQ_INVALID;
    }
    *cpu=c; *cycles=n;
    return result;
}
