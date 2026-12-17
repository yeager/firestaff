#include "theron_v1_syscard_cdda_fade.h"

static void nz(TheronV1ColdCpu *c)
{ c->p=(uint8_t)((c->p&~0x82u)|(c->a&0x80u)|(c->a==0 ? 2u : 0u)); }

/* Check the actual return frame and the caller's JSR bytes. This also keeps
 * an unrelated RAM alias from entering the virtual System Card window. */
static bool caller(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    uint16_t *ret)
{
    uint8_t lo,hi,op,l,h;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi))
        return false;
    uint16_t a=(uint16_t)(lo|((uint16_t)hi<<8));
    if (a<0x2202u || a>0xdffeu) return false;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(a-2u),&op) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(a-1u),&l) ||
        !theron_v1_scene_cold_bus_read(b,a,&h) ||
        op!=0x20u || l!=0x2du || h!=0xe0u) return false;
    *ret=(uint16_t)(a+1u); return true;
}

TheronV1CddaFadeResult theron_v1_syscard_cdda_fade_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CDDA_FADE_INVALID;
    uint16_t ret;
    if (!caller(b,cpu,&ret)) return THERON_CDDA_FADE_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    TheronV1CddaFadeResult result=THERON_CDDA_FADE_STEP;
    switch(c.pc) {
    case 0xe02d: c.pc=0xf379; n=4; break; /* JMP */
    case 0xf379: c.a&=15u; nz(&c); c.pc=0xf37b; n=2; break;
    case 0xf37b:
        if (!theron_v1_scene_cold_bus_write(b,0x180f,c.a))
            return THERON_CDDA_FADE_INVALID;
        c.pc=0xf37e; n=5; break;
    case 0xf37e: c.sp=(uint8_t)(c.sp+2u); c.pc=ret; n=7;
        result=THERON_CDDA_FADE_RETURN; break;
    default: return THERON_CDDA_FADE_INVALID;
    }
    *cpu=c; *cycles=n; return result;
}
