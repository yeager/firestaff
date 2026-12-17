#include "theron_v1_native_reset_splash_tail.h"

/* System Card 3 bank $01, $CCDE–$CCF8. TMA/TAM do not change P.
 * The TIA reads $8000–$9FFF from bank $16 and alternates VDC VWR
 * low/high ports. Firmware bytes are not available to the native runtime.
 * Preserve the resulting unknown VRAM words and address side effects. */
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp; return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),v);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v ? 0u : 2u)|(v&0x80u)); }

TheronV1ResetSplashTailResult theron_v1_native_reset_splash_tail_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,Theron_V1_VdcDevice *vdc,
    unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !vdc || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[6]!=1u || (cpu->p&0x28u))
        return THERON_RESET_SPLASH_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t x,y,a;
    TheronV1ResetSplashTailResult result=THERON_RESET_SPLASH_STEP;
    switch (c.pc) {
    case 0xccde: c.a=b->mpr[4]; c.pc=0xcce0; n=4; break;
    case 0xcce0: if (!push(b,&c,c.a)) return THERON_RESET_SPLASH_INVALID;
        c.pc=0xcce1; n=3; break;
    case 0xcce1: c.a=b->mpr[5]; c.pc=0xcce3; n=4; break;
    case 0xcce3: if (!push(b,&c,c.a)) return THERON_RESET_SPLASH_INVALID;
        c.pc=0xcce4; n=3; break;
    case 0xcce4: c.a=0x16; nz(&c,c.a); c.pc=0xcce6; n=2; break;
    case 0xcce6: b->mpr[4]=c.a; c.pc=0xcce8; n=5; break;
    case 0xcce8: ++c.a; nz(&c,c.a); c.pc=0xcce9; n=2; break;
    case 0xcce9: b->mpr[5]=c.a; c.pc=0xcceb; n=5; break;
    case 0xcceb: {
        static const unsigned inc[]={1,32,64,128};
        if (b->mpr[4]!=0x16 || b->mpr[5]!=0x17 || vdc->ports.selected!=2u)
            return THERON_RESET_SPLASH_INVALID;
        unsigned addr=vdc->ports.registers[0], step=inc[(vdc->ports.registers[5]>>11)&3u];
        /* HuC6280 block transfers save Y/A/X on the stack and restore
         * them afterward. The source bytes affect only VWR and are opaque. */
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x))
            return THERON_RESET_SPLASH_INVALID;
        for (unsigned i=0;i<0x1000u;i++) {
            if (addr<THERON_V1_VDC_VRAM_WORDS &&
                !theron_v1_vdc_device_mark_unavailable(vdc,addr,1))
                return THERON_RESET_SPLASH_INVALID;
            addr=(uint16_t)(addr+step);
        }
        vdc->ports.registers[0]=(uint16_t)addr;
        vdc->vwr_low_unavailable=true;
        if (!pop(b,&c,&x) || !pop(b,&c,&a) || !pop(b,&c,&y))
            return THERON_RESET_SPLASH_INVALID;
        c.x=x; c.a=a; c.y=y; c.pc=0xccf2; n=17u+6u*0x2000u; break;
    }
    case 0xccf2: case 0xccf5:
        if (!pop(b,&c,&c.a)) return THERON_RESET_SPLASH_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0xccf3: b->mpr[5]=c.a; c.pc=0xccf5; n=5; break;
    case 0xccf6: b->mpr[4]=c.a; c.pc=0xccf8; n=5; break;
    case 0xccf8:
        if (!pop(b,&c,&x) || !pop(b,&c,&y)) return THERON_RESET_SPLASH_INVALID;
        c.pc=(uint16_t)((x|((unsigned)y<<8))+1u); n=7;
        result=THERON_RESET_SPLASH_RETURN; break;
    default: return THERON_RESET_SPLASH_INVALID;
    }
    *cpu=c; *cycles=n; return result;
}
