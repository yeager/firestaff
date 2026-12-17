#include "theron_v1_native_reset_splash_loop.h"

static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v ? 0u : 2u)|(v&0x80u)); }

TheronV1ResetSplashLoopResult theron_v1_native_reset_splash_loop_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,Theron_V1_VdcDevice *v,
    TheronV1ResetSplashOpaque *opaque,TheronV1CpuIrqSample irq,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !v || !opaque || !cycles ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[6]!=1 || (cpu->p&0x28))
        return THERON_SPLASH_LOOP_INVALID;
    if (theron_v1_cpu_irq_vector(irq))
        return opaque->a_unknown || opaque->nz_unknown ?
            THERON_SPLASH_LOOP_IRQ_OPAQUE : THERON_SPLASH_LOOP_IRQ;
    TheronV1ColdCpu c=*cpu;
    TheronV1ResetSplashOpaque o=*opaque;
    unsigned n=0;
    uint8_t lo,hi,t;
    switch (c.pc) {
    case 0xccba: c.x=2; nz(&c,c.x); o.nz_unknown=false; c.pc=0xccbc; n=2; break;
    case 0xccbc: c.y=0; c.pc=0xccbd; n=2; break;
    case 0xccbd: {
        if (!theron_v1_scene_cold_bus_read(b,0x20ec,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x20ed,&hi)) return THERON_SPLASH_LOOP_INVALID;
        uint16_t addr=(uint16_t)(((unsigned)hi<<8|lo)+c.y);
        if (addr<0xc000 || addr>=0xd000) return THERON_SPLASH_LOOP_INVALID;
        o.a_unknown=o.nz_unknown=true; o.source=addr;
        c.pc=0xccbf; n=7; break;
    }
    case 0xccbf:
        if (!o.a_unknown || v->ports.selected!=2) return THERON_SPLASH_LOOP_INVALID;
        v->vwr_low_unavailable=true; c.pc=0xccc2; n=5; break;
    case 0xccc2: {
        static const unsigned inc[]={1,32,64,128};
        if (!o.a_unknown || v->ports.selected!=2 || !v->vwr_low_unavailable)
            return THERON_SPLASH_LOOP_INVALID;
        unsigned addr=v->ports.registers[0],step=inc[(v->ports.registers[5]>>11)&3];
        if (addr<THERON_V1_VDC_VRAM_WORDS && !theron_v1_vdc_device_mark_unavailable(v,addr,1))
            return THERON_SPLASH_LOOP_INVALID;
        v->ports.registers[0]=(uint16_t)(addr+step);
        c.pc=0xccc5; n=5; break;
    }
    case 0xccc5: ++c.y; nz(&c,c.y); o.nz_unknown=false; c.pc=0xccc6; n=2; break;
    case 0xccc6:
        t=(uint8_t)(c.y-8); nz(&c,t); c.p=(uint8_t)((c.p&~1u)|(c.y>=8));
        o.nz_unknown=false; c.pc=0xccc8; n=2; break;
    case 0xccc8:
        c.pc=(c.p&1) ? 0xccca : 0xccbd; n=(c.p&1) ? 2 : 4; break;
    case 0xccca: --c.x; nz(&c,c.x); o.nz_unknown=false; c.pc=0xcccb; n=2; break;
    case 0xcccb:
        if (o.nz_unknown) return THERON_SPLASH_LOOP_INVALID;
        c.pc=(c.p&2) ? 0xcccd : 0xccbc; n=(c.p&2) ? 2 : 4; break;
    case 0xcccd: c.p&=(uint8_t)~1u; c.pc=0xccce; n=2; break;
    case 0xccce: case 0xccd4:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0xccce ? 0x20ec : 0x20ed,&c.a))
            return THERON_SPLASH_LOOP_INVALID;
        o.a_unknown=o.nz_unknown=false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xccd0: case 0xccd6: {
        if (o.a_unknown) return THERON_SPLASH_LOOP_INVALID;
        unsigned sum=c.a+(c.pc==0xccd0 ? 8u : 0u)+(c.p&1u);
        uint8_t old=c.a,operand=c.pc==0xccd0 ? 8 : 0;
        c.a=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255 ? 1u : 0u)|
            ((~(old^operand)&(old^c.a)&0x80u) ? 0x40u : 0u));
        nz(&c,c.a); o.nz_unknown=false; c.pc+=2; n=2; break;
    }
    case 0xccd2: case 0xccd8:
        if (o.a_unknown || !theron_v1_scene_cold_bus_write(b,c.pc==0xccd2 ? 0x20ec : 0x20ed,c.a))
            return THERON_SPLASH_LOOP_INVALID;
        c.pc+=2; n=4; break;
    case 0xccda:
        if (!theron_v1_scene_cold_bus_read(b,0x20ee,&t)) return THERON_SPLASH_LOOP_INVALID;
        --t;
        if (!theron_v1_scene_cold_bus_write(b,0x20ee,t)) return THERON_SPLASH_LOOP_INVALID;
        nz(&c,t); o.nz_unknown=false; c.pc=0xccdc; n=6; break;
    case 0xccdc:
        if (o.nz_unknown) return THERON_SPLASH_LOOP_INVALID;
        c.pc=(c.p&2) ? 0xccde : 0xccba; n=(c.p&2) ? 2 : 4; break;
    case 0xccde:
        if (o.a_unknown || o.nz_unknown) return THERON_SPLASH_LOOP_INVALID;
        *cycles=0; return THERON_SPLASH_LOOP_DONE;
    default: return THERON_SPLASH_LOOP_INVALID;
    }
    *cpu=c; *opaque=o; *cycles=n; return THERON_SPLASH_LOOP_STEP;
}
