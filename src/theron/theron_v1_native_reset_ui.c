#include "theron_v1_native_reset_ui.h"

/* Decoded display structure for the authentic bank $01 $C97B..$CA0B
 * table. These are destination coordinates, high-byte selectors and
 * lengths. Firmware glyph/text payload is never stored or reconstructed. */
typedef struct { uint8_t offset,high,x,y,length; } UiRun;
static const UiRun runs[]={
    {0x00,0x00,1,11,29}, {0x21,0x00,15,10,1},
    {0x26,0x00,1,12,29}, {0x47,0x10,30,11,2},
    {0x4d,0x10,30,12,2}, {0x53,0x00,21,14,9},
    {0x60,0x00,6,23,20}, {0x78,0x00,6,25,20}
};
static const UiRun expansion_absent[]={
    {0x00,0x00,8,5,15}, {0x13,0x00,8,6,16}, {0x27,0x00,17,7,2}
};
static const UiRun expansion_present[]={
    {0x00,0x00,8,3,15}, {0x13,0x00,8,4,16}, {0x27,0x00,17,5,2},
    {0x2d,0x00,11,7,10}, {0x3b,0x00,11,8,10}
};
static const UiRun counter_notice[]={{0x00,0x10,8,18,16}};
static const UiRun run_notice[]={{0x00,0x00,7,20,19}};
static bool table(uint16_t base,uint8_t offset,uint8_t *value,bool *unknown)
{
    const UiRun *list;
    unsigned count,end;
    switch (base) {
    case 0xc97b: list=runs; count=sizeof runs/sizeof runs[0]; end=0x90; break;
    case 0xca56: list=expansion_absent; count=sizeof expansion_absent/sizeof expansion_absent[0]; end=0x2d; break;
    case 0xca0c: list=expansion_present; count=sizeof expansion_present/sizeof expansion_present[0]; end=0x49; break;
    case 0xca84: list=counter_notice; count=1; end=0x14; break;
    case 0xca99: list=run_notice; count=1; end=0x17; break;
    case 0xcab1: list=counter_notice; count=1; end=0x14; break;
    case 0xca9c:
        *unknown=offset<19;
        if (*unknown) return true;
        if (offset==19 || offset==20) { *value=0xff; return true; }
        return false;
    default: return false;
    }
    *unknown=false;
    if (offset==end) { *value=0xff; return true; }
    for (unsigned i=0;i<count;i++) {
        const UiRun *r=&list[i];
        unsigned d=(unsigned)offset-r->offset;
        if (d==0) { *value=r->high; return true; }
        if (d==1) { *value=r->x; return true; }
        if (d==2) { *value=r->y; return true; }
        if (d>=3 && d<3u+r->length) { *unknown=true; return true; }
        if (d==3u+r->length) { *value=0xff; return true; }
    }
    return false;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v ? 0u : 2u)|(v&0x80u)); }
static void load(TheronV1ColdCpu *c,TheronV1ResetSplashOpaque *o,uint8_t v)
{ c->a=v; nz(c,v); o->a_unknown=o->nz_unknown=false; }
static bool read8(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool write8(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!write8(b,(uint16_t)(0x2100u|c->sp),v)) return false; c->sp--; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ c->sp++; return read8(b,(uint16_t)(0x2100u|c->sp),v); }
static void cmpff(TheronV1ColdCpu *c,TheronV1ResetSplashOpaque *o)
{
    if (o->a_unknown) {
        /* Payload never contains the $FF terminator. C=0, Z=0;
         * N depends on the opaque byte. */
        c->p&=(uint8_t)~3u; o->nz_unknown=true;
    } else {
        uint8_t t=(uint8_t)(c->a-0xffu);
        c->p=(uint8_t)((c->p&~1u)|(c->a==0xff)); nz(c,t);
        o->nz_unknown=false;
    }
}

TheronV1ResetUiResult theron_v1_native_reset_ui_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,Theron_V1_VdcDevice *v,
    TheronV1ResetSplashOpaque *opaque,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !v || !opaque || !cycles ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[6]!=1 || (cpu->p&0x28))
        return THERON_RESET_UI_INVALID;
    TheronV1ColdCpu c=*cpu;
    TheronV1ResetSplashOpaque o=*opaque;
    unsigned n=0; uint8_t t,u,lo,hi; bool unknown=false;
    TheronV1ResetUiResult result=THERON_RESET_UI_STEP;
    switch (c.pc) {
    case 0xc950: c.y=0; c.pc++; n=2; break; /* CLY */
    case 0xc951: case 0xc95e: case 0xc962: case 0xc96a:
        if (!read8(b,0x20f8,&lo) || !read8(b,0x20f9,&hi) ||
            !table((uint16_t)((unsigned)hi<<8|lo),c.y,&t,&unknown))
            return THERON_RESET_UI_INVALID;
        o.source=(uint16_t)(((unsigned)hi<<8|lo)+c.y);
        if (unknown) { o.a_unknown=o.nz_unknown=true; }
        else load(&c,&o,t);
        c.pc+=2; n=7; break;
    case 0xc953: case 0xc96d: cmpff(&c,&o); c.pc+=2; n=2; break;
    case 0xc955:
        if (o.a_unknown) return THERON_RESET_UI_INVALID;
        c.pc=(c.p&2u) ? 0xc957 : 0xc958; n=(c.p&2u) ? 2 : 4; break;
    case 0xc96f:
        /* Z is known after CMP even when the payload's N is opaque. */
        c.pc=(c.p&2u) ? 0xc951 : 0xc971; n=(c.p&2u) ? 4 : 2; break;
    case 0xc958: c.p&=(uint8_t)~1u; c.pc++; n=2; break;
    case 0xc959: {
        if (o.a_unknown) return THERON_RESET_UI_INVALID;
        unsigned sum=c.a+3u+(c.p&1u); t=c.a; c.a=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255 ? 1u : 0u)|
            ((~(t^3u)&(t^c.a)&0x80u) ? 0x40u : 0u));
        nz(&c,c.a); o.nz_unknown=false; c.pc+=2; n=2; break;
    }
    case 0xc95b: case 0xc939:
        if (o.a_unknown || !write8(b,c.pc==0xc95b ? 0x20ff : 0x20f7,c.a))
            return THERON_RESET_UI_INVALID;
        c.pc+=2; n=4; break;
    case 0xc95d: case 0xc961: case 0xc969: case 0xc96c:
        c.y++; nz(&c,c.y); o.nz_unknown=false; c.pc++; n=2; break;
    case 0xc960:
        if (o.a_unknown) return THERON_RESET_UI_INVALID;
        c.x=c.a; nz(&c,c.x); o.nz_unknown=false; c.pc++; n=2; break;
    case 0xc964:
        if (!push(b,&c,c.y)) return THERON_RESET_UI_INVALID;
        c.pc++; n=3; break;
    case 0xc965:
        if (o.a_unknown) return THERON_RESET_UI_INVALID;
        c.y=c.a; nz(&c,c.y); o.nz_unknown=false; c.pc++; n=2; break;
    case 0xc966:
        if (!push(b,&c,0xc9) || !push(b,&c,0x67)) return THERON_RESET_UI_INVALID;
        c.pc=0xc922; n=8; break;
    case 0xc968:
        if (!pop(b,&c,&c.y)) return THERON_RESET_UI_INVALID;
        nz(&c,c.y); o.nz_unknown=false; c.pc++; n=4; break;
    case 0xc971:
        if (!o.a_unknown || v->ports.selected!=2) return THERON_RESET_UI_INVALID;
        v->vwr_low_unavailable=true; c.pc+=3; n=5; break;
    case 0xc974:
        if (!read8(b,0x20ff,&t)) return THERON_RESET_UI_INVALID;
        load(&c,&o,t); c.pc+=2; n=4; break;
    case 0xc976:
        if (o.a_unknown || !write8(b,3,c.a)) return THERON_RESET_UI_INVALID;
        c.pc+=3; n=5; break;
    case 0xc979: c.pc=0xc96a; n=4; break;
    case 0xc922: case 0xc924:
        if (!write8(b,c.pc==0xc922 ? 0x20ec : 0x20ed,c.pc==0xc922 ? 0 : c.y))
            return THERON_RESET_UI_INVALID;
        c.pc+=2; n=4; break;
    case 0xc926: case 0xc928: case 0xc92a: case 0xc92c: case 0xc92e: case 0xc930: {
        bool high=(c.pc==0xc926 || c.pc==0xc92a || c.pc==0xc92e);
        uint16_t a=high ? 0x20ed : 0x20ec;
        if (!read8(b,a,&t)) return THERON_RESET_UI_INVALID;
        u=high ? t>>1 : (uint8_t)((t>>1)|((c.p&1u)<<7));
        c.p=(uint8_t)((c.p&~1u)|(t&1u)); nz(&c,u); o.nz_unknown=false;
        if (!write8(b,a,u)) return THERON_RESET_UI_INVALID;
        c.pc+=2; n=6; break;
    }
    case 0xc932: load(&c,&o,c.x); c.pc++; n=2; break;
    case 0xc933:
        if (o.a_unknown) return THERON_RESET_UI_INVALID;
        load(&c,&o,c.a&0x3f); c.pc+=2; n=2; break;
    case 0xc935:
        if (o.a_unknown || !read8(b,0x20ec,&t) ||
            !write8(b,0x20ec,(uint8_t)(t|c.a))) return THERON_RESET_UI_INVALID;
        c.p=(uint8_t)((c.p&~2u)|((t&c.a) ? 0u : 2u)); c.pc+=2; n=6; break;
    case 0xc937: case 0xc948:
        load(&c,&o,c.pc==0xc937 ? 0 : 2); c.pc+=2; n=2; break;
    case 0xc93b: case 0xc94c: case 0xc940: case 0xc945:
        if (o.a_unknown || !write8(b,c.pc==0xc93b || c.pc==0xc94c ? 0 :
            c.pc==0xc940 ? 2 : 3,c.a)) return THERON_RESET_UI_INVALID;
        c.pc+=3; n=5; break;
    case 0xc93e: case 0xc943:
        if (!read8(b,c.pc==0xc93e ? 0x20ec : 0x20ed,&t))
            return THERON_RESET_UI_INVALID;
        load(&c,&o,t); c.pc+=2; n=4; break;
    case 0xc94a:
        if (o.a_unknown || !write8(b,0x20f7,c.a)) return THERON_RESET_UI_INVALID;
        c.pc+=2; n=4; break;
    case 0xc94f: case 0xc957:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return THERON_RESET_UI_INVALID;
        c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7;
        if (cpu->pc==0xc957 || (cpu->pc==0xc94f && c.pc!=0xc968))
            result=THERON_RESET_UI_RETURN;
        break;
    default: return THERON_RESET_UI_INVALID;
    }
    *cpu=c; *opaque=o; *cycles=n; return result;
}
