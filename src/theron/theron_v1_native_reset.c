#include "theron_v1_native_reset.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_syscard_vblank_wait.h"

static void nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p & ~0x82u) | (v ? 0u : 2u) | (v & 0x80u));
}
static void compare(TheronV1ColdCpu *c,uint8_t a,uint8_t b)
{
    nz(c,(uint8_t)(a-b));
    c->p=(uint8_t)((c->p&~1u)|(a>=b ? 1u : 0u));
}
static void add(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t a=c->a;
    unsigned sum=(unsigned)a+v+(c->p&1u);
    c->a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(a^v)&(a^c->a)&0x80u) ? 0x40u : 0u));
    nz(c,c->a);
}
static void shift_right(TheronV1ColdCpu *c)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a&1u)); c->a>>=1; nz(c,c->a);
}
static bool push(TheronV1NativeReset *r,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(r->bus,(uint16_t)(0x2100u|c->sp),v)) return false;
    c->sp--; return true;
}
static bool call(TheronV1NativeReset *r,TheronV1ColdCpu *c,uint16_t ret,uint16_t target)
{
    if (!push(r,c,(uint8_t)(ret>>8)) || !push(r,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
/* System Card display setup uses data streams at $CA0C/$CA56/$CA84.
 * These are projected as display data only. No firmware image is mapped.
 * Stop on any other table address until its source has been verified. */
static bool reset_display_data(uint16_t address,uint8_t *v)
{
    static const uint8_t alphabet_a[]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,
        0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x6b,0x6c,0x6d};
    static const uint8_t alphabet_b[]={0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,
        0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,0x70,0x71,0x72,0x73,0x74,0x75,
        0x76,0x77,0x78,0x79,0x7a,0x7b,0x7c,0x7d};
    static const uint8_t accent[]={0x9a}, upper[]={0x0e,0x0f}, lower[]={0x1e,0x1f};
    static const uint8_t version[]="VER. 3.00";
    static const uint8_t punctuation_a[]={0x40,0x20,0x22,0x23,0x24,0x25,0x26,
        0x27,0x28,0x29,0x2a,0x2b,0x2c,0x2d,0x3d,0x2f,0,0x20,0x3a,0x3b};
    static const uint8_t punctuation_b[]={0x40,0x20,0x5b,0x5c,0x5d,0x5e,0x5f,
        0x3c,0x3e,0x3f,0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x3a,0x3b};
    static const uint8_t font_a[]={0x80,0x81,0x82,0x83,0x84,0x85,0x86,
        0x87,0x88,0x89,0x88,0x8a,0x8c,0x8b,0x8c};
    static const uint8_t font_b[]={0x8e,0x8f,0x90,0x91,0x92,0x93,0x94,
        0x95,0x96,0x97,0x98,0x99,0x6e,0x6f,0x7e,0x7f};
    static const uint8_t symbols[]={0x9b,0x9c,0x9d,0x9e,0x9f,0xa0,0xa1,0xa2,0x9f,0xa3};
    static const uint8_t symbols_b[]={0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xab,0xa8,0xac};
    static const uint8_t mark[]={0x8d,0x10};
    static const uint8_t title[]="PUSH RUN BUTTON!";
    static const uint8_t spaces[]="                   ";
    static const uint8_t wait[]="JUST A MOMENT...";
    static const uint8_t disc[]="PLEASE SET DISC!";
    static const uint8_t cover[]="PLEASE CLOSE COVER!";
    static const uint8_t error[]="LOAD ERROR!";
    typedef struct {uint16_t at; uint8_t high,low,row; const uint8_t *glyph; size_t count;} Row;
    static const Row rows[]={
        {0xc97b,0,1,11,alphabet_a,sizeof alphabet_a}, {0xc99c,0,15,10,accent,sizeof accent},
        {0xc9a1,0,1,12,alphabet_b,sizeof alphabet_b}, {0xc9c2,16,30,11,upper,sizeof upper},
        {0xc9c8,16,30,12,lower,sizeof lower}, {0xc9ce,0,21,14,version,sizeof version-1},
        {0xc9db,0,6,23,punctuation_a,sizeof punctuation_a},
        {0xc9f3,0,6,25,punctuation_b,sizeof punctuation_b},
        {0xca0c,0,8,3,font_a,sizeof font_a}, {0xca1f,0,8,4,font_b,sizeof font_b},
        {0xca33,0,17,5,mark,sizeof mark}, {0xca39,0,11,7,symbols,sizeof symbols},
        {0xca47,0,11,8,symbols_b,sizeof symbols_b},
        {0xca56,0,8,5,font_a,sizeof font_a}, {0xca69,0,8,6,font_b,sizeof font_b},
        {0xca7d,0,17,7,mark,sizeof mark}, {0xca84,16,8,18,title,sizeof title-1},
        {0xca99,0,7,20,spaces,sizeof spaces-1}, {0xcab1,16,8,18,wait,sizeof wait-1},
        {0xcac6,32,8,20,disc,sizeof disc-1}, {0xcadb,32,7,20,cover,sizeof cover-1},
        {0xcaf3,32,10,20,error,sizeof error-1}
    };
    if (!v) return false;
    for (unsigned j=0;j<sizeof rows/sizeof rows[0];j++) {
        const Row *r=&rows[j];
        unsigned i=(unsigned)(address-r->at);
        if (i>=r->count+4) continue;
        *v=i==0 ? r->high : i==1 ? r->low : i==2 ? r->row :
            i==r->count+3 ? 0xff : r->glyph[i-3];
        return true;
    }
    if (address==0xca0b || address==0xca55 || address==0xca83 || address==0xca98 || address==0xcab0 || address==0xcac5 ||
        address==0xcada || address==0xcaf2 || address==0xcb02) {
        *v=0xff; return true;
    }
    return false;
}
static bool reset_display_read(TheronV1NativeReset *r,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t lo,hi;
    if (!theron_v1_scene_cold_bus_read(r->bus,0x20f8,&lo) ||
        !theron_v1_scene_cold_bus_read(r->bus,0x20f9,&hi)) return false;
    return reset_display_data((uint16_t)(((uint16_t)hi<<8|lo)+c->y),v);
}
static bool pop(TheronV1NativeReset *,TheronV1ColdCpu *,uint8_t *);
static bool transfer(TheronV1NativeReset *r,TheronV1ColdCpu *c,
    uint16_t src,uint16_t dst,unsigned length,bool alternate)
{
    /* HuC6280 TII saves Y,A,X before moving bytes, then restores X,A,Y. */
    if (!push(r,c,c->y) || !push(r,c,c->a) || !push(r,c,c->x)) return false;
    for (unsigned i=0;i<length;i++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(r->bus,(uint16_t)(src+(alternate ? (i&1u) : i)),&v) ||
            !theron_v1_scene_cold_bus_write(r->bus,(uint16_t)(dst+i),v)) return false;
    }
    uint8_t x,a,y;
    if (!pop(r,c,&x) || !pop(r,c,&a) || !pop(r,c,&y)) return false;
    c->x=x; c->a=a; c->y=y;
    return true;
}
static bool pop(TheronV1NativeReset *r,TheronV1ColdCpu *c,uint8_t *v)
{
    c->sp++;
    return theron_v1_scene_cold_bus_read(r->bus,(uint16_t)(0x2100u|c->sp),v);
}
bool theron_v1_native_reset_bind(TheronV1NativeReset *r,
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu)
{
    if (!r || !bus || !bus->bound || !cpu) return false;
    *r=(TheronV1NativeReset){.bus=bus,.cpu=cpu,.bound=true};
    bus->mpr[7]=0; cpu->pc=0xe0f3u;
    return true;
}
bool theron_v1_native_reset_irq_suspend(TheronV1NativeReset *r)
{
    if (!r || !r->bound || r->faulted || r->irq_window || !r->cpu) return false;
    r->irq_pc=r->cpu->pc;
    r->irq_window=true;
    return true;
}
bool theron_v1_native_reset_irq_resume(TheronV1NativeReset *r,TheronV1CpuIrqSample sample)
{
    if (!r || !r->bound || r->faulted || !r->irq_window || !r->cpu ||
        r->cpu->pc!=r->irq_pc || theron_v1_cpu_irq_vector(sample)) return false;
    r->irq_window=false; return true;
}
TheronV1NativeResetResult theron_v1_native_reset_step(TheronV1NativeReset *r,
    unsigned *cycles,bool *speed_high)
{
    if (!r || !r->bound || r->faulted || !cycles || !speed_high ||
        !r->bus || !r->bus->bound || !r->cpu || r->bus->mpr[7]!=0)
        return THERON_NATIVE_RESET_FAULT;
    *cycles=0; *speed_high=false;
    if (r->irq_window) return THERON_NATIVE_RESET_IRQ_WINDOW;
    if (r->poll_dispatched) return THERON_NATIVE_RESET_BOUNDARY;
    TheronV1ColdCpu c=*r->cpu;
    uint8_t lo,hi,v;
    if ((c.pc>=0xcc17u && c.pc<=0xcc9du) ||
        (c.pc>=0xe600u && c.pc<=0xe620u)) {
        TheronV1LoadedEntryResult result=theron_v1_native_syscard_msf_step(r->bus,r->cpu,cycles);
        if (result!=THERON_LOADED_ENTRY_STEP) goto fault;
        return THERON_NATIVE_RESET_STEP;
    }
    switch (c.pc) {
    case 0xe0f3: c.p|=4u; c.pc++; *cycles=2; break; /* SEI */
    case 0xe0f4: c.pc++; *cycles=3; *speed_high=true; break; /* CSH */
    case 0xe0f5: c.p&=(uint8_t)~8u; c.pc++; *cycles=2; break; /* CLD */
    case 0xe0f6: c.x=0xff; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xe0f8: c.sp=c.x; c.pc++; *cycles=2; break;
    case 0xe0f9: c.a=c.x; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe0fa: r->bus->mpr[0]=c.a; c.pc+=2; *cycles=5; break;
    case 0xe0fc: c.a=0xf8; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe0fe: r->bus->mpr[1]=c.a; c.pc+=2; *cycles=5; break;
    case 0xe100:
        if (!call(r,&c,0xe101,0xe13a)) goto fault;
        *cycles=8; break;
    case 0xe13a: c.a=0x80; nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe13d: r->bus->mpr[2]=c.a; c.pc+=2; *cycles=5; break;
    case 0xe13f: case 0xe142: case 0xe145: case 0xe148:
        c.a++; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe140: r->bus->mpr[3]=c.a; c.pc+=2; *cycles=5; break;
    case 0xe143: r->bus->mpr[4]=c.a; c.pc+=2; *cycles=5; break;
    case 0xe146: r->bus->mpr[5]=c.a; c.pc+=2; *cycles=5; break;
    case 0xe149: r->bus->mpr[6]=c.a; c.pc+=2; *cycles=5; break;
    case 0xe14b:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xe102: c.a=1; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe104: r->bus->mpr[6]=c.a; c.pc+=2; *cycles=5; break;
    case 0xe106:
        if (!call(r,&c,0xe108,0xcb0f)) goto fault;
        *cycles=7; break;
    case 0xcb0f:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2000,0)) goto fault;
        c.pc+=2; *cycles=4; break; /* STZ zp */
    case 0xcb11:
        if (!transfer(r,&c,0x2000,0x2001,0xff,false)) goto fault;
        c.pc+=7; *cycles=17+6*0xff; break;
    case 0xcb18:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2200,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcb1b:
        if (!transfer(r,&c,0x2200,0x2201,0x1dff,false)) goto fault;
        c.pc+=7; *cycles=17+6*0x1dff; break;
    case 0xcb22:
        if (!call(r,&c,0xcb23,0xcb30)) goto fault;
        *cycles=8; break;
    case 0xcb30: c.a=0; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcb32:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2284,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcb35: c.a=0xe0; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcb37:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2285,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcb3a: c.a=0x80; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcb3c:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20e7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xcb3e:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20e6,0)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xcb40: c.a=0xe2; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcb42:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2200,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcb45: c.a=0xe8; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcb47:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2201,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcb4a:
        if (!transfer(r,&c,0x2200,0x2202,10,true)) goto fault;
        c.pc+=7; *cycles=17+6*10; break;
    case 0xcb51:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f5,0)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xcb53:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcb24:
        if (!call(r,&c,0xcb25,0xcb54)) goto fault;
        *cycles=8; break;
    case 0xcb54:
        if (!call(r,&c,0xcb56,0xe8e3)) goto fault;
        *cycles=7; break;
    case 0xe8e3: c.a=2; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe8e5: {
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1804,&lo) ||
            !theron_v1_scene_cold_bus_write(r->bus,0x1804,(uint8_t)(lo|c.a))) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|((lo&c.a) ? 0u : 2u));
        c.pc+=3; *cycles=7; break;
    }
    case 0xe8e8: c.y=10; nz(&c,c.y); c.pc+=2; *cycles=2; break;
    case 0xe8ea: c.x=0x3b; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xe8ec: c.x--; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe8ed: c.pc=(c.p&2u) ? 0xe8ef : 0xe8ec; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe8ef: c.y--; nz(&c,c.y); c.pc++; *cycles=2; break;
    case 0xe8f0: c.pc=(c.p&2u) ? 0xe8f2 : 0xe8ea; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe8f2:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1804,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe8f5: c.a&=0xfdu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe8f7:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x1804,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe8fa: c.x=0x77; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xe8fc: c.x--; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe8fd: c.pc=(c.p&2u) ? 0xe8ff : 0xe8fc; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe8ff:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcb57: case 0xcb5a:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xcb57 ? 0x1802 : 0x180f,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcb5d:
        if (!call(r,&c,0xcb5f,0xf37f)) goto fault;
        *cycles=7; break;
    case 0xf37f: c.a=0x80; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xf381:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x180d,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xf384: case 0xf387: case 0xf38f:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xf384 ? 0x180d : c.pc==0xf387 ? 0x180b : 0x180e,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xf38a: c.a=0x6f; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xf38c:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1802,&lo) ||
            !theron_v1_scene_cold_bus_write(r->bus,0x1802,(uint8_t)(lo&~c.a))) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|((lo&~c.a) ? 0u : 2u));
        c.pc+=3; *cycles=7; break;
    case 0xf392:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcb60:
        if (!call(r,&c,0xcb62,0xf354)) goto fault;
        *cycles=7; break;
    case 0xf354:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1803,&lo)) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|((lo&0x10u) ? 0u : 2u));
        c.pc+=4; *cycles=8; break;
    case 0xf358: c.pc=(c.p&2u) ? 0xf362 : 0xf35a; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xf35a:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1807,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xf35d:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227e,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xf360: c.p&=(uint8_t)~1u; c.pc++; *cycles=2; break;
    case 0xf362: c.p|=1u; c.pc++; *cycles=2; break;
    case 0xf361: case 0xf363:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcb63:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcb26:
        c.p&=(uint8_t)~4u; c.pc++; *cycles=2; r->irq_window=true; r->irq_pc=c.pc; break; /* CLI */
    case 0xcb27:
        if (!call(r,&c,0xcb28,0xcb64)) goto fault;
        *cycles=8; break;
    case 0xcb64: case 0xcb7b: case 0xcb85: case 0xcb87:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            c.pc==0xcb64 ? 0x20f7 : c.pc==0xcb7b ? 0x20f5 :
            c.pc==0xcb85 ? 0x20f3 : 0x20f4,0)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xcb66: case 0xcb69: case 0xcb6c: case 0xcb6f:
    case 0xcb72: case 0xcb75: case 0xcb78: case 0xcb7d: {
        static const uint16_t address[]={0x0800,0x0801,0x0c00,0x0c01,0x1403,0x1000,0x1402,0x221f};
        unsigned index=c.pc==0xcb66 ? 0 : c.pc==0xcb69 ? 1 :
            c.pc==0xcb6c ? 2 : c.pc==0xcb6f ? 3 : c.pc==0xcb72 ? 4 :
            c.pc==0xcb75 ? 5 : c.pc==0xcb78 ? 6 : 7;
        if (!theron_v1_scene_cold_bus_write(r->bus,address[index],0)) goto fault;
        c.pc+=3; *cycles=5; break;
    }
    case 0xcb80: c.a=0x10; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcb82:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2242,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcb89:
        if (!call(r,&c,0xcb8b,0xe3a4)) goto fault;
        *cycles=7; break;
    case 0xcb8c:
        if (!call(r,&c,0xcb8e,0xe3d3)) goto fault;
        *cycles=7; break;
    case 0xe3a4: case 0xe3a6: case 0xe3d3: {
        uint16_t address=c.pc==0xe3a4 || c.pc==0xe3a6 ? 0x20f4 : 0x20f3;
        uint8_t mask=c.pc==0xe3a4 || c.pc==0xe3d3 ? 8u : 16u;
        if (!theron_v1_scene_cold_bus_read(r->bus,address,&lo) ||
            !theron_v1_scene_cold_bus_write(r->bus,address,(uint8_t)(lo&~mask))) goto fault;
        c.pc+=2; *cycles=7; break;
    }
    case 0xe3a8: case 0xe3d5: c.a=5; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe3aa: case 0xe3d7:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe3ac: case 0xe3d9:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe3af: case 0xe3dc:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xe3af ? 0x20f4 : 0x20f3,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=2; *cycles=4; break;
    case 0xe3b1: case 0xe3de:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xe3b1 ? 3 : 2,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe3b4: case 0xe3e1:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcb8f: c.a=0; c.pc++; *cycles=2; break; /* CLA leaves flags unchanged */
    case 0xcb90: c.x=0x20; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xcb92: c.y=0x1e; nz(&c,c.y); c.pc+=2; *cycles=2; break;
    case 0xcb94:
        if (!call(r,&c,0xcb96,0xe29d)) goto fault;
        *cycles=7; break;
    case 0xe29d: case 0xe2a2: case 0xe2a5: case 0xe2a8: {
        uint16_t address=c.pc==0xe29d || c.pc==0xe2a2 ? 0x2244 :
            c.pc==0xe2a5 ? 0x2245 : 0x2246;
        uint8_t value=c.pc==0xe2a5 ? c.x : c.pc==0xe2a8 ? c.y : c.a;
        if (!theron_v1_scene_cold_bus_write(r->bus,address,value)) goto fault;
        c.pc+=3; *cycles=5; break;
    }
    case 0xe2a0: c.a&=5u; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe2ab: case 0xe2bc:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xe2ab ? 0x2246 : 0x2245,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe2ae: case 0xe2b2: case 0xe2bf: case 0xe2c3:
        compare(&c,c.a,c.pc==0xe2ae || c.pc==0xe2bf ? 0x0a :
            c.pc==0xe2b2 ? 0x1f : 0x23);
        c.pc+=2; *cycles=2; break;
    case 0xe2b0: case 0xe2b4: case 0xe2c1: case 0xe2c5: {
        bool carry=(c.p&1u)!=0;
        bool branch=(c.pc==0xe2b0 || c.pc==0xe2c1) ? !carry : carry;
        if (branch) c.pc=0xe292;
        else c.pc+=2;
        *cycles=branch ? 4 : 2; break;
    }
    case 0xe292: c.a=0; c.pc++; *cycles=2; break; /* CLA */
    case 0xe293: c.x=0x20; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xe295: c.y=0x1e; nz(&c,c.y); c.pc+=2; *cycles=2; break;
    case 0xe297:
        if (!call(r,&c,0xe298,0xe29d)) goto fault;
        *cycles=8; break;
    case 0xe2b6:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2244,&lo)) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|((lo&1u) ? 0u : 2u));
        c.pc+=4; *cycles=8; break;
    case 0xe2ba:
        if (!(c.p&2u)) { c.pc=0xe2fe; *cycles=4; }
        else { c.pc+=2; *cycles=2; }
        break;
    case 0xe2c7:
        if (!call(r,&c,0xe2c8,0xe341)) goto fault;
        *cycles=8; break;
    case 0xe341: case 0xe35b: case 0xe367:
        c.a=c.pc==0xe341 ? 0x0c : c.pc==0xe35b ? 0x0d : 0x0e;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe343: case 0xe35d: case 0xe369:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    /* Absolute VDC writes include the PCE Fast iowrite.inc cycle steal. */
    case 0xe345: case 0xe35f: case 0xe36b:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=6; break;
    case 0xe348:
        if (!theron_v1_scene_cold_bus_write(r->bus,2,2)) goto fault;
        c.pc+=2; *cycles=4; break; /* ST1 */
    case 0xe34a:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2246,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe34d: case 0xe34e: case 0xe34f:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a);
        c.pc++; *cycles=2; break;
    case 0xe350: c.x=c.a; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe351: c.x--; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe352: case 0xe371: shift_right(&c); c.pc++; *cycles=2; break;
    case 0xe353: c.a^=0xffu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe355: c.p&=(uint8_t)~1u; c.pc++; *cycles=2; break;
    case 0xe356: add(&c,0x88); c.pc+=2; *cycles=2; break;
    case 0xe358:
        if (!theron_v1_scene_cold_bus_write(r->bus,3,c.a)) goto fault;
        c.pc+=3; *cycles=6; break;
    case 0xe362:
        if (!theron_v1_scene_cold_bus_write(r->bus,2,c.x)) goto fault;
        c.pc+=3; *cycles=6; break;
    case 0xe365: case 0xe377:
        if (!theron_v1_scene_cold_bus_write(r->bus,3,0)) goto fault;
        c.pc+=2; *cycles=4; break; /* ST2 */
    case 0xe36e: c.a=c.x; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe36f: case 0xe370: c.a++; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe372: add(&c,0x7d); c.pc+=2; *cycles=2; break;
    case 0xe374:
        if (!theron_v1_scene_cold_bus_write(r->bus,2,c.a)) goto fault;
        c.pc+=3; *cycles=6; break;
    case 0xe379:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2244,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe37c: c.a^=4u; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe37e:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x0400,c.a)) goto fault;
        c.pc+=3; *cycles=6; break;
    case 0xe381:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    /* System Card 3 display setup after the first validated dimension path. */
    case 0xe2c9: case 0xe2e7: case 0xe30b: case 0xe329:
        c.a=c.pc==0xe2c9 || c.pc==0xe30b ? 0x0a : 0x0b; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe2cb: case 0xe30d: case 0xe2e9: case 0xe32b:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe2cd: case 0xe30f: case 0xe2eb: case 0xe32d:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=6; break;
    case 0xe2d0: case 0xe312:
        if (!theron_v1_scene_cold_bus_write(r->bus,2,c.pc==0xe2d0 ? 2 : 3)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe2d2: case 0xe314: case 0xe2e1: case 0xe323:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2245,&lo)) goto fault;
        if (c.pc==0xe2d2 || c.pc==0xe314) { c.a=lo; nz(&c,c.a); c.pc+=3; *cycles=5; }
        else { add(&c,lo); c.pc+=3; *cycles=5; }
        break;
    case 0xe2d5: case 0xe317: c.x=c.a; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe2d6: case 0xe318: c.x--; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe2d7: case 0xe319: shift_right(&c); c.pc++; *cycles=2; break;
    case 0xe2d8: case 0xe31a: case 0xe2e4: case 0xe326: c.a^=0xffu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe2da: case 0xe31c: case 0xe2e0: case 0xe322: case 0xe2f2: case 0xe334: c.p&=(uint8_t)~1u; c.pc++; *cycles=2; break;
    case 0xe2db: case 0xe31d: case 0xe2f3: case 0xe335:
        add(&c,c.pc==0xe2db ? 0x13 : c.pc==0xe31d ? 0x19 : c.pc==0xe2f3 ? 0x27 : 0x35); c.pc+=2; *cycles=2; break;
    case 0xe2dd: case 0xe31f: case 0xe2f5: case 0xe337:
        if (!theron_v1_scene_cold_bus_write(r->bus,3,c.a)) goto fault;
        c.pc+=3; *cycles=6; break;
    case 0xe2e6: case 0xe328: c.y=c.a; nz(&c,c.y); c.pc++; *cycles=2; break;
    case 0xe2ee: case 0xe330:
        if (!theron_v1_scene_cold_bus_write(r->bus,2,c.x)) goto fault;
        c.pc+=3; *cycles=6; break;
    case 0xe2f1: case 0xe333: c.a=c.y; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe2f8: c.a=0; c.pc++; *cycles=2; break; /* CLA */
    case 0xe2fe:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2245,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe301: case 0xe305:
        compare(&c,c.a,c.pc==0xe301 ? 0x10 : 0x2d);
        c.pc+=2; *cycles=2; break;
    case 0xe303: case 0xe307: {
        bool branch=c.pc==0xe303 ? !(c.p&1u) : (c.p&1u)!=0;
        if (branch) c.pc=0xe292;
        else c.pc+=2;
        *cycles=branch ? 4 : 2; break;
    }
    case 0xe309:
        if (!call(r,&c,0xe30a,0xe341)) goto fault;
        *cycles=8; break;
    case 0xe33a: c.a=0x0a; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe2f9: case 0xe33c:
        if (!call(r,&c,c.pc==0xe2f9 ? 0xe2fb : 0xe33e,0xe272)) goto fault;
        *cycles=7; break;
    case 0xe272: c.a&=0x8fu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe274: c.y=c.a; nz(&c,c.y); c.pc++; *cycles=2; break;
    case 0xe275: c.a=0x70; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe277: {
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2242,&lo)) goto fault;
        c.a&=lo; nz(&c,c.a); c.pc+=3; *cycles=5; break;
    }
    case 0xe27a: case 0xe281:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2242,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe27d: c.a=c.y; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe27e:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2242,&lo)) goto fault;
        c.a|=lo; nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe284: c.a=9; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe286:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe288:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe28b:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2242,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe28e:
        if (!theron_v1_scene_cold_bus_write(r->bus,2,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe291: case 0xe2fd: case 0xe340:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xe2fc: case 0xe33f: c.p&=(uint8_t)~1u; c.pc++; *cycles=2; break;
    case 0xcb97: case 0xcb9c:
        c.a=0; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcb99:
        if (!call(r,&c,0xcb9b,0xe267)) goto fault;
        *cycles=7; break;
    case 0xe267: c.a&=7u; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe269: case 0xe26a: case 0xe26b: case 0xe26c:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe26d: c.y=c.a; nz(&c,c.y); c.pc++; *cycles=2; break;
    case 0xe26e: c.a=0x8f; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe270: c.pc=0xe277; *cycles=4; break;
    case 0xcb9e:
        if (!call(r,&c,0xcba0,0xe3f8)) goto fault;
        *cycles=7; break;
    case 0xe3f8: c.a&=0x1fu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe3fa:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2243,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe3fd: c.a=0x0f; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe3ff:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe401:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe404:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2243,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe407:
        if (!theron_v1_scene_cold_bus_write(r->bus,2,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe40a:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcba1: c.a=0; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcba3: case 0xcba8:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xcba3 ? 0x2214 : 0x2215,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcba6: c.a=0x10; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcbab: case 0xcbae:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xcbab ? 0x2226 : 0x2227,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcbb1:
        if (!call(r,&c,0xcbb3,0xe49a)) goto fault;
        *cycles=7; break;
    case 0xe49a: case 0xe49f: case 0xe4a5:
        c.a=c.pc==0xe49f ? 3 : 1; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe49c: case 0xe4a1: case 0xe4a7:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x1000,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe4a4: c.y=0; c.pc++; *cycles=2; break; /* CLY */
    case 0xe4aa: if (!push(r,&c,c.a)) goto fault;
        c.pc++; *cycles=3; break;
    case 0xe4ab: if (!pop(r,&c,&c.a)) goto fault;
        nz(&c,c.a); c.pc++; *cycles=4; break;
    case 0xe4ac: case 0xe4ad: c.pc++; *cycles=2; break; /* NOP */
    case 0xe4ae: case 0xe4b4: case 0xe4c5: case 0xe4ca: case 0xe4d2: case 0xe4d5: {
        uint16_t address=c.pc==0xe4ae ? (uint16_t)(0x2228u+c.y) :
            c.pc==0xe4b4 || c.pc==0xe4c5 ? 0x1000 :
            c.pc==0xe4d2 ? (uint16_t)(0x2232u+c.y) : (uint16_t)(0x2228u+c.y);
        if (!theron_v1_scene_cold_bus_read(r->bus,address,&lo)) goto fault;
        if (c.pc==0xe4d2) c.a^=lo;
        else if (c.pc==0xe4d5) c.a&=lo;
        else if (c.pc==0xe4ca) c.a|=lo;
        else c.a=lo;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    }
    case 0xe4b1: case 0xe4bb: case 0xe4cf: case 0xe4d8: {
        uint16_t address=(uint16_t)((c.pc==0xe4b1 ? 0x2232u :
            c.pc==0xe4d8 ? 0x222du : 0x2228u)+c.y);
        if (!theron_v1_scene_cold_bus_write(r->bus,address,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    }
    case 0xe4b7: case 0xe4b8: case 0xe4b9: case 0xe4ba:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe4be:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x1000,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe4c8: c.a&=0x0fu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe4c1: if (!push(r,&c,c.a)) goto fault;
        c.pc++; *cycles=3; break;
    case 0xe4c2: if (!pop(r,&c,&c.a)) goto fault;
        nz(&c,c.a); c.pc++; *cycles=4; break;
    case 0xe4c3: case 0xe4c4: c.pc++; *cycles=2; break;
    case 0xe4cd: c.a^=0xffu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe4db: c.y++; nz(&c,c.y); c.pc++; *cycles=2; break;
    case 0xe4dc: compare(&c,c.y,5); c.pc+=2; *cycles=2; break;
    case 0xe4de:
        c.pc=(c.p&1u) ? 0xe4e0 : 0xe4a5;
        *cycles=(c.p&1u) ? 2 : 4; break;
    case 0xe4e0: c.y=0; c.pc++; *cycles=2; break;
    case 0xe4e1: case 0xe4e9: case 0xe4f0:
        if (!theron_v1_scene_cold_bus_read(r->bus,
            c.pc==0xe4e1 ? 0x2227u : (uint16_t)((c.pc==0xe4e9 ? 0x222du : 0x2228u)+c.y),&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe4e4: {
        /* $E504 is the five-byte source mask table, pinned by the ROM verifier.
         * The runtime owns no System Card ROM. */
        static const uint8_t masks[]={1,2,4,8,16};
        if (c.y>=sizeof masks) goto fault;
        c.a&=masks[c.y]; nz(&c,c.a); c.pc+=3; *cycles=5; break;
    }
    case 0xe4e7:
        c.pc=(c.p&2u) ? 0xe4fe : 0xe4e9; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xe4ec: case 0xe4f3:
        compare(&c,c.a,c.pc==0xe4ec ? 4 : 12); c.pc+=2; *cycles=2; break;
    case 0xe4ee: case 0xe4f5:
        c.pc=(c.p&2u) ? (uint16_t)(c.pc+2u) : 0xe4fe;
        *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe4f7: c.a=0x80; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe4f9:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20e7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe4fb:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2284,&lo) ||
            !theron_v1_scene_cold_bus_read(r->bus,0x2285,&hi)) goto fault;
        c.pc=(uint16_t)((uint16_t)hi<<8|lo); *cycles=7; r->poll_dispatched=true; break;
    case 0xe4fe: c.y++; nz(&c,c.y); c.pc++; *cycles=2; break;
    case 0xe4ff: compare(&c,c.y,5); c.pc+=2; *cycles=2; break;
    case 0xe501:
        c.pc=(c.p&1u) ? 0xe503 : 0xe4e1; *cycles=(c.p&1u) ? 2 : 4; break;
    case 0xe503:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcbb4:
        if (!call(r,&c,0xcbb6,0xe49a)) goto fault;
        *cycles=8; break;
    case 0xcbb7: c.a=0x1f; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcbb9:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2227,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcbbc:
        if (!call(r,&c,0xcbbe,0xe5da)) goto fault;
        *cycles=8; break;
    case 0xe5da: case 0xe5ed:
        c.a=c.pc==0xe5da ? 0 : 2; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe5dc: case 0xe5ef:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe5de: case 0xe5f1:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe5e1: case 0xe5e7:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xe5e1 ? 0x2214 : 0x2215,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe5e4: case 0xe5ea:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xe5e4 ? 2 : 3,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe5f4: c.x=0; c.pc++; *cycles=2; break; /* CLX */
    case 0xe5f5: case 0xe5f7:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xe5f5 ? 2 : 3,0)) goto fault;
        c.pc+=2; *cycles=5; break; /* ST1/ST2 include the VDC access cycle */
    case 0xe5f9: c.x--; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe5fa:
        c.pc=(c.p&2u) ? 0xe5fc : 0xe5f5; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe5fc:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2216,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe5ff:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcbbf:
        if (!call(r,&c,0xcbc1,0xe40b)) goto fault;
        *cycles=8; break;
    case 0xe40b: c.a=0x13; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe40d:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe40f:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe412: case 0xe418:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xe412 ? 0x2214 : 0x2215,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe415: case 0xe41b:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xe415 ? 2 : 3,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe41e:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcb29:
        if (!call(r,&c,0xcb2b,0xe3cf)) goto fault;
        *cycles=7; break;
    case 0xe3cf:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x20f3,&lo) ||
            !theron_v1_scene_cold_bus_write(r->bus,0x20f3,(uint8_t)(lo|8u))) goto fault;
        c.pc+=2; *cycles=7; break;
    case 0xe3d1: c.pc=0xe3d5; *cycles=4; break;
    case 0xcb2c:
        if (!call(r,&c,0xcb2e,0xcbc3)) goto fault;
        *cycles=7; break;
    case 0xcbc3: /* BSR $CBF0 */
        if (!call(r,&c,0xcbc4,0xcbf0)) goto fault;
        *cycles=8; break;
    case 0xcbf0: case 0xcbfb: case 0xcc06:
        c.a=c.pc==0xcbf0 ? 0 : c.pc==0xcbfb ? 2 : 0;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcbf2: case 0xcbfd:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xcbf4: case 0xcbff:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcbf7: case 0xcbf9:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xcbf7 ? 2 : 3,0)) goto fault;
        c.pc+=2; *cycles=4; break; /* ST1/ST2 */
    case 0xcc02: c.y=0x40; nz(&c,c.y); c.pc+=2; *cycles=2; break;
    case 0xcc04: c.x=0x40; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xcc08: case 0xcc0d:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xcc08 ? 2 : 3,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcc0b: c.a=2; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcc10: c.x--; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xcc11:
        c.pc=(c.p&2u) ? 0xcc13 : 0xcc06; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xcc13: c.y--; nz(&c,c.y); c.pc++; *cycles=2; break;
    case 0xcc14:
        c.pc=(c.p&2u) ? 0xcc16 : 0xcc04; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xcc16:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcbc5: case 0xcbcf: c.a=0; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcbca: case 0xcbd4: c.a=0xc8; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcbd9: c.a=4; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcbe1: c.a=2; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcbc7: case 0xcbcc: case 0xcbd1: case 0xcbd6:
    case 0xcbdb: case 0xcbde: case 0xcbe3: {
        uint16_t a=c.pc==0xcbc7 ? 0x2220 : c.pc==0xcbcc ? 0x2221 :
            c.pc==0xcbd1 ? 0x2223 : c.pc==0xcbd6 ? 0x2224 :
            c.pc==0xcbdb ? 0x2222 : c.pc==0xcbde ? 0x2225 : 0x221f;
        if (!theron_v1_scene_cold_bus_write(r->bus,a,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    }
    case 0xcbe6:
        if (!call(r,&c,0xcbe8,0xe3b5)) goto fault;
        *cycles=7; break;
    case 0xe3b5: case 0xe3b9: case 0xe3bc: case 0xe3be:
    case 0xe3c1: case 0xe3c4: case 0xe3c6:
        if (!theron_v1_syscard_vblank_wait_step(r->bus,&c,cycles)) goto fault;
        break;
    case 0xe3b8: /* CLI creates a live IRQ sampling boundary. */
        c.p&=(uint8_t)~4u; c.pc++; *cycles=2;
        r->irq_window=true; r->irq_pc=c.pc; break;
    case 0xcbe9:
        if (!call(r,&c,0xcbeb,0xcc9e)) goto fault;
        *cycles=7; break;
    case 0xcc9e: case 0xcca9: case 0xccb0: case 0xccb4:
        c.a=c.pc==0xcca9 ? 2 : c.pc==0xccb4 ? 0xc0 : 0;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xcca0: case 0xccab: case 0xccb2: case 0xccb6:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            c.pc==0xcca0 || c.pc==0xccab ? 0x20f7 : c.pc==0xccb2 ? 0x20ec : 0x20ed,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xcca2: case 0xccad:
        if (!theron_v1_scene_cold_bus_write(r->bus,0,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xcca5: case 0xcca7:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xcca5 ? 2 : 3,
            c.pc==0xcca5 ? 0 : 0x20)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xccb8:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20ee,0)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xccba: c.x=2; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xccbc: c.y=0; c.pc++; *cycles=2; break; /* CLY preserves flags */
    /* LDA ($EC),Y reads mapped ROM at $C000 on this path. */
    case 0xccbd: return THERON_NATIVE_RESET_BOUNDARY;
    /* System Card bank $01 $CBEC/CBef and bank $00 $E3E2.
     * SMB7 changes the live $20F3 flag without changing processor flags. */
    case 0xcbec:
        if (!call(r,&c,0xcbee,0xe3e2)) goto fault;
        *cycles=7; break;
    case 0xe3e2:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x20f3,&lo) ||
            !theron_v1_scene_cold_bus_write(r->bus,0x20f3,(uint8_t)(lo|0x80u))) goto fault;
        c.pc+=2; *cycles=7; break;
    case 0xe3e4: case 0xcbef: case 0xcb2f:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xcbc2:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xe109:
        if (!call(r,&c,0xe10b,0xc860)) goto fault;
        *cycles=7; break;
    case 0xc860: case 0xc864:
        c.a=c.pc==0xc860 ? 0x7b : 0xc9; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc862: case 0xc866:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xc862 ? 0x20f8 : 0x20f9,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc868:
        if (!call(r,&c,0xc86a,0xc950)) goto fault;
        *cycles=7; break;
    /* $C86B probes the live expansion ports through $FE92. On a
     * matching hardware signature, leave the expansion-specific path to
     * its owner. No System Card ROM is read by this projection. */
    case 0xc86b:
        if (!call(r,&c,0xc86d,0xfe92)) goto fault;
        *cycles=7; break;
    case 0xfe92: case 0xfea5:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xfe92 ? 0x18c5 : 0x18c1,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xfe95: case 0xfea8: case 0xfe9c: case 0xfeaf:
        compare(&c,c.a,(c.pc==0xfe95 || c.pc==0xfea8) ? 0xaa : 0x55);
        c.pc+=2; *cycles=2; break;
    case 0xfe97: case 0xfeaa: case 0xfe9e: case 0xfeb1: {
        uint16_t pc=c.pc;
        c.pc=(c.p&2u) ? (pc==0xfe97 ? 0xfe99 : pc==0xfeaa ? 0xfeac :
            pc==0xfe9e ? 0xfea0 : 0xfeb3) :
            (pc==0xfe97 || pc==0xfe9e ? 0xfea5 : 0xfebf);
        *cycles=(c.p&2u) ? 2 : 4; break;
    }
    case 0xfe99: case 0xfeac:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xfe99 ? 0x18c6 : 0x18c2,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xfea0:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x18c7,&c.x)) goto fault;
        nz(&c,c.x); c.pc=0xfea3; *cycles=5; break;
    case 0xfea3: c.pc=0xfeba; *cycles=4; break;
    case 0xfeba: c.a=0x68; nz(&c,c.a); c.pc=0xfebd; *cycles=5; break;
    case 0xfebd: c.p&=(uint8_t)~1u; ++c.pc; *cycles=2; break;
    case 0xfebe:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xfeb3: return THERON_NATIVE_RESET_BOUNDARY;
    case 0xfebf: c.x=0; c.pc++; *cycles=2; break; /* CLX preserves P */
    case 0xfec0: c.p|=1u; c.pc++; *cycles=2; break;
    case 0xfec1:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xc86e:
        c.pc=(c.p&1u) ? 0xc88c : 0xc870; *cycles=(c.p&1u) ? 4 : 2; break;
    /* Present CD signature selects the display table path. */
    case 0xc870: c.a=c.x; nz(&c,c.a); ++c.pc; *cycles=2; break;
    case 0xc871: c.p=(uint8_t)((c.p&~2u)|((c.a&0x80u) ? 0u : 2u));
        c.pc+=2; *cycles=2; break;
    case 0xc873: c.pc=(c.p&2u) ? 0xc87f : 0xc875; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xc875: c.a=0xaa; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc877: case 0xc87c:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x18c0,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xc87a: c.a=0x55; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc87f: case 0xc883:
        c.a=c.pc==0xc87f ? 0x0c : 0xca; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc881: case 0xc885:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xc881 ? 0x20f8 : 0x20f9,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc887:
        if (!call(r,&c,0xc889,0xc950)) goto fault;
        *cycles=7; break;
    case 0xc88a: c.pc=0xc897; *cycles=4; break;
    case 0xc88c: case 0xc890: case 0xc8a0: case 0xc8a4:
        c.a=c.pc==0xc88c ? 0x56 : c.pc==0xc8a0 ? 0x84 : 0xca;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc88e: case 0xc892: case 0xc8a2: case 0xc8a6:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            (c.pc==0xc88e || c.pc==0xc8a2) ? 0x20f8 : 0x20f9,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc894: case 0xc8a8:
        if (!call(r,&c,(uint16_t)(c.pc+2u),0xc950)) goto fault;
        *cycles=7; break;
    case 0xc897:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2241,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xc89a: c.a&=0x3f; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc89c: compare(&c,c.a,0x20); c.pc+=2; *cycles=2; break;
    case 0xc89e:
        c.pc=(c.p&1u) ? 0xc8ad : 0xc8a0; *cycles=(c.p&1u) ? 4 : 2; break;
    case 0xc8ab: c.pc=0xc8c4; *cycles=4; break;
    case 0xc8ad: c.x=8; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xc8af: c.y=0x12; nz(&c,c.y); c.pc+=2; *cycles=2; break;
    case 0xc8b1:
        if (!call(r,&c,0xc8b3,0xc922)) goto fault;
        *cycles=7; break;
    case 0xc8b4: case 0xc8b9: case 0xc8bd:
        c.a=c.pc==0xc8b4 ? 3 : c.pc==0xc8b9 ? 0x9c : 0xca;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc8b6: case 0xc8bb: case 0xc8bf:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            c.pc==0xc8b6 ? 0x20ff : c.pc==0xc8bb ? 0x20f8 : 0x20f9,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc8b8: c.y=0; c.pc++; *cycles=2; break; /* CLY */
    case 0xc8c1:
        if (!call(r,&c,0xc8c3,0xc96a)) goto fault;
        *cycles=7; break;
    /* $222D is the first pad's pressed-edge byte, written by $E4D8.
     * The source loops through the display until Run ($08) or Select
     * ($04) changes. It never substitutes a host button for this byte. */
    case 0xc8c4:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x222d,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xc8c7: compare(&c,c.a,8); c.pc+=2; *cycles=2; break;
    case 0xc8c9: c.pc=(c.p&2u) ? 0xc8d2 : 0xc8cb; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xc8cb: compare(&c,c.a,4); c.pc+=2; *cycles=2; break;
    case 0xc8cd: c.pc=(c.p&2u) ? 0xc8cf : 0xc897; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xc8cf: c.a=1; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc8d1:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xc8d2: case 0xc8d6: case 0xc8dc: case 0xc8e0:
        c.a=c.pc==0xc8d2 ? 0x99 : c.pc==0xc8dc ? 0xb1 : 0xca;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc8d4: case 0xc8d8: case 0xc8de: case 0xc8e2:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            (c.pc==0xc8d4 || c.pc==0xc8de) ? 0x20f8 : 0x20f9,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc8da: case 0xc8e4:
        if (!call(r,&c,(uint16_t)(c.pc+1u),0xc950)) goto fault;
        *cycles=8; break; /* BSR */
    case 0xc8e6:
        if (!call(r,&c,0xc8e8,0xf091)) goto fault;
        *cycles=7; break;
    case 0xf091:
        if (!call(r,&c,0xf092,0xf0ee)) goto fault;
        *cycles=8; break;
    case 0xf0ee: if (!push(r,&c,c.x)) goto fault; c.pc++; *cycles=3; break;
    case 0xf0ef: c.x=9; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xf0f1:
        if (!theron_v1_scene_cold_bus_write(r->bus,(uint16_t)(0x224cu+c.x),0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xf0f4: --c.x; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xf0f5: c.pc=(c.p&2u) ? 0xf0f7 : 0xf0f1; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xf0f7: if (!pop(r,&c,&c.x)) goto fault; nz(&c,c.x); c.pc++; *cycles=4; break;
    case 0xf0f8:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xf093: c.a=0; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xf095:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x224c,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xf098:
        if (!call(r,&c,0xf09a,0xe900)) goto fault;
        *cycles=7; break;
    case 0xe900:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x22a4,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe903: c.pc=(c.p&2u) ? 0xe905 : 0xe900; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe905:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x229b,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe908: c.a=0x81; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe90a:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x1801,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe90d:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1800,&lo)) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|((lo&0x80u) ? 0u : 2u));
        c.pc+=4; *cycles=8; break;
    case 0xe911: c.pc=(c.p&2u) ? 0xe944 : 0xe913; *cycles=(c.p&2u) ? 4 : 2; break;
    /* $E913–$E9C4: live CD selection and command handshake. */
    case 0xe913: c.a=0x60; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe915: case 0xea31: case 0xea37:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1802,&lo) ||
            !theron_v1_scene_cold_bus_write(r->bus,0x1802,c.pc==0xea37 ?
                (uint8_t)(lo|c.a) : (uint8_t)(lo&~c.a))) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|
            ((c.pc==0xea37 ? (lo|c.a) : (lo&~c.a)) ? 0u : 2u));
        c.pc+=3; *cycles=7; break;
    case 0xe918: case 0xe944:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x1800,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe947: c.x=0; c.pc++; *cycles=2; break; /* CLX preserves P */
    case 0xe91b: case 0xe97a: case 0xe95d:
        if (c.pc==0xe91b) { c.x=0x95; nz(&c,c.x); c.pc+=2; *cycles=2; }
        else if (c.pc==0xe95d) { c.x=0; c.pc++; *cycles=2; }
        else {
            if (!theron_v1_scene_cold_bus_read(r->bus,(uint16_t)(0x224cu+c.x),&c.a)) goto fault;
            nz(&c,c.a); c.pc+=3; *cycles=5;
        }
        break;
    case 0xe91d: case 0xe94f: case 0xea2f: case 0xea35:
        c.a=c.pc==0xe91d ? 0xed : c.pc==0xe94f ? 0x5a : 0x80;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe91f: case 0xe951: --c.a; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe920: case 0xe952:
        c.pc=(c.p&2u) ? (c.pc==0xe920 ? 0xe922 : 0xe954) :
            (c.pc==0xe920 ? 0xe91f : 0xe951);
        *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe922: case 0xe923: case 0xe924:
    case 0xe981: case 0xe982: case 0xe983: case 0xe984:
        c.pc++; *cycles=2; break;
    case 0xe925: case 0xe955: case 0xe97d:
        if (c.pc==0xe97d) ++c.x; else --c.x;
        nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe926: case 0xe956:
        c.pc=(c.p&2u) ? (c.pc==0xe926 ? 0xe928 : 0xe958) :
            (c.pc==0xe926 ? 0xe91d : 0xe948);
        *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe928:
        c.a=0xff; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe92a: case 0xe97e:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x1801,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe92d: case 0xe936: case 0xe93c: case 0xea29:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1800,&lo)) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|
            ((lo&(c.pc==0xe93c ? 0x80u : 0x40u)) ? 0u : 2u));
        c.pc+=4; *cycles=8; break;
    case 0xe931: case 0xe93a: case 0xe940: case 0xea2d:
        if (c.pc==0xe931) c.pc=(c.p&2u) ? 0xe908 : 0xe933;
        else if (c.pc==0xe93a) c.pc=(c.p&2u) ? 0xe93c : 0xe933;
        else if (c.pc==0xe940) c.pc=(c.p&2u) ? 0xe942 : 0xe936;
        else c.pc=(c.p&2u) ? 0xea2f : 0xea29;
        *cycles=(c.p&2u) ? (r->cpu->pc==0xe93a || r->cpu->pc==0xe940 || r->cpu->pc==0xea2d ? 4 : 2) :
            (r->cpu->pc==0xe93a || r->cpu->pc==0xe940 || r->cpu->pc==0xea2d ? 2 : 4);
        break;
    case 0xe933: case 0xe985:
        if (!call(r,&c,(uint16_t)(c.pc+2u),0xea27)) goto fault;
        *cycles=7; break;
    case 0xe942: case 0xe958: case 0xe988:
        c.pc=c.pc==0xe942 ? 0xe908 : c.pc==0xe958 ? 0xe908 : 0xe95e;
        *cycles=4; break;
    case 0xe948: case 0xe95e:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1800,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe94b: case 0xe961: case 0xe96a:
        c.a&=c.pc==0xe94b ? 0x40u : c.pc==0xe961 ? 0xf8u : 0xb8u;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe94d: c.pc=(c.p&2u) ? 0xe94f : 0xe95a; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe954: c.pc++; *cycles=2; break;
    case 0xe95a:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227a,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe963:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227a,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe966: case 0xe96c: case 0xe970: case 0xe974:
        compare(&c,c.a,c.pc==0xe966 ? 0xd0 : c.pc==0xe96c ? 0x98 :
            c.pc==0xe970 ? 0x88 : 0x80);
        c.pc+=2; *cycles=2; break;
    case 0xe968: case 0xe96e: case 0xe972: case 0xe976: {
        uint16_t pc=c.pc;
        c.pc=(c.p&2u) ? (pc==0xe968 ? 0xe97a : 0xe98a) : pc+2u;
        *cycles=(c.p&2u) ? 4 : 2; break;
    }
    case 0xe978: c.pc=0xe95e; *cycles=4; break;
    case 0xea27:
        if (!call(r,&c,0xea28,0xea35)) goto fault;
        *cycles=8; break;
    case 0xea34: case 0xea3a:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xe98a:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x22a4,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe98d:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2248,&lo)) goto fault;
        c.a|=lo; nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe990: c.pc=(c.p&2u) ? 0xe992 : 0xe9c4; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe992:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x224c,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe995: compare(&c,c.a,0xd9); c.pc+=2; *cycles=2; break;
    case 0xe997:
        if (!(c.p&2u)) { c.pc=0xe9a4; *cycles=4; }
        else { c.pc=0xe999; *cycles=2; } break;
    case 0xe999:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x224d,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe99c: case 0xe9a0:
        compare(&c,c.a,c.pc==0xe99c ? 1 : 2); c.pc+=2; *cycles=2; break;
    case 0xe99e: case 0xe9a2:
        c.pc=(c.p&2u) ? 0xe9c4 : c.pc+2u; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xe9a4:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2241,&c.x)) goto fault;
        nz(&c,c.x); c.pc+=3; *cycles=5; break;
    case 0xe9a7:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1800,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe9aa: c.a&=0xf8; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe9ac:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227a,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe9af: c.p=(uint8_t)((c.p&~0xc2u)|0x40u|((c.a&0x40u) ? 0u : 2u)); c.pc+=2; *cycles=2; break;
    case 0xe9b1: c.pc=(c.p&2u) ? 0xe9b3 : 0xe9c4; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe9b3: c.a=c.x; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe9b4: c.p|=1u; c.pc++; *cycles=2; break;
    case 0xe9b5: {
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2241,&lo)) goto fault;
        int diff=(int)c.a-lo-((c.p&1u) ? 0 : 1);
        hi=(uint8_t)diff;
        c.p=(uint8_t)((c.p&~0x41u)|(diff>=0 ? 1u : 0u)|
            (((c.a^lo)&(c.a^hi)&0x80u) ? 0x40u : 0u));
        c.a=hi; nz(&c,c.a); c.pc+=3; *cycles=5; break;
    }
    case 0xe9b8: c.a^=0xffu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe9ba: ++c.a; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe9bb: compare(&c,c.a,0xfe); c.pc+=2; *cycles=2; break;
    case 0xe9bd: c.pc=(c.p&1u) ? 0xe9bf : 0xe9a7; *cycles=(c.p&1u) ? 2 : 4; break;
    case 0xe9bf: c.a=1; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe9c1:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x229b,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe9c4:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xe10c: c.x=c.a; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xe10d: c.pc=(c.p&2u) ? 0xe118 : 0xe10f; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xf09b:
        if (!call(r,&c,0xf09d,0xe9c5)) goto fault;
        *cycles=7; break;
    /* $E9C5: TEST UNIT READY completion. The status/message bytes and
     * interrupt acknowledge are live bus operations. */
    case 0xe9c5:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x229b,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe9c8: c.pc=(c.p&2u) ? 0xe9d3 : 0xe9ca; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xe9ca:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x229b,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe9cd:
        if (!call(r,&c,0xe9cf,0xe8e3)) goto fault;
        *cycles=7; break;
    case 0xe9d0: c.a=6; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe9d2: case 0xe9db: case 0xea26: case 0xf0a8: case 0xc8ec:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xe9d3:
        if (!call(r,&c,0xe9d5,0xe9dc)) goto fault;
        *cycles=7; break;
    case 0xe9d6: c.pc=(c.p&2u) ? 0xe9d8 : 0xe9db; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe9d8:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227c,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe9dc:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227b,0)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe9df: case 0xe9fb:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1800,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe9e2: case 0xe9fe:
        c.a&=0xf8u; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe9e4: case 0xea00: case 0xea10:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227a,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe9e7: case 0xea03: case 0xea07:
        compare(&c,c.a,c.pc==0xea03 ? 0xf8 : 0xd8); c.pc+=2; *cycles=2; break;
    case 0xe9e9: case 0xea05: case 0xea09: {
        uint16_t pc=c.pc;
        c.pc=(c.p&2u) ? (pc==0xe9e9 ? 0xe9eb : pc==0xea05 ? 0xea0d : 0xe9fb) :
            (pc==0xe9e9 ? 0xe9df : pc+2u);
        *cycles=((c.p&2u) == (pc==0xea09 ? 0u : 2u)) ? 4 : 2; break;
    }
    case 0xe9eb: case 0xea0d:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1801,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe9ee:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227b,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe9f1: case 0xea13:
        if (!call(r,&c,(uint16_t)(c.pc+1u),0xea35)) goto fault;
        *cycles=8; break;
    case 0xe9f3: case 0xea15: case 0xea1d:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1800,&lo)) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|
            ((lo&(c.pc==0xea1d ? 0x80u : 0x40u)) ? 0u : 2u));
        c.pc+=4; *cycles=8; break;
    case 0xe9f7: case 0xea19: case 0xea21: {
        uint16_t pc=c.pc;
        c.pc=(c.p&2u) ? pc+2u : (pc==0xe9f7 ? 0xe9f3 : pc==0xea19 ? 0xea15 : 0xea1d);
        *cycles=(c.p&2u) ? 2 : 4; break;
    }
    case 0xe9f9: case 0xea1b:
        if (!call(r,&c,(uint16_t)(c.pc+1u),0xea2f)) goto fault;
        *cycles=8; break;
    case 0xea0b: c.pc=0xe9df; *cycles=4; break;
    case 0xea23:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x227b,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xf09e: compare(&c,c.a,0); c.pc+=2; *cycles=2; break;
    case 0xf0a0: c.pc=(c.p&2u) ? 0xf0a7 : 0xf0a2; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xf0a5: c.p|=1u; c.pc++; *cycles=2; break;
    case 0xf0a7: c.p&=(uint8_t)~1u; c.pc++; *cycles=2; break;
    case 0xc8e9: c.pc=(c.p&1u) ? 0xc8ed : 0xc8eb; *cycles=(c.p&1u) ? 4 : 2; break;
    case 0xc8eb: c.a=0; c.pc++; *cycles=2; break; /* CLA preserves P */
    /* $E118 invokes the two live CD directory queries before the menu
     * selection. $EFF1 saves the caller's zero page while the drive owns it. */
    case 0xe118:
        if (!call(r,&c,0xe11a,0xf0a9)) goto fault;
        *cycles=7; break;
    case 0xf0a9: case 0xf0c8: case 0xf0ca: case 0xf0ce:
        if (c.pc==0xf0a9 || c.pc==0xf0c8) {
            if (!theron_v1_scene_cold_bus_write(r->bus,0x20f8,c.pc==0xf0a9 ? 0 : 1)) goto fault;
            c.pc+=2; *cycles=4;
        } else {
            c.a=c.pc==0xf0ca ? 0x56 : 0x22; nz(&c,c.a); c.pc+=2; *cycles=2;
        }
        break;
    case 0xf0ab: case 0xf0af:
        c.a=c.pc==0xf0ab ? 0x56 : 0x22; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xf0ad: case 0xf0b1: case 0xf0cc: case 0xf0d0:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            (c.pc==0xf0ad || c.pc==0xf0cc) ? 0x20fa : 0x20fb,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xf0b3: case 0xf0d2:
        if (!call(r,&c,(uint16_t)(c.pc+2u),0xeff1)) goto fault;
        *cycles=7; break;
    case 0xf0b6: case 0xf0d5: compare(&c,c.a,0); c.pc+=2; *cycles=2; break;
    case 0xf0b8: case 0xf0d7:
        c.pc=(c.p&2u) ? c.pc+2u : 0xf0ed; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xf0ba: case 0xf0bd: case 0xf0c0: case 0xf0c3:
    case 0xf0da: case 0xf0dd: case 0xf0e0: case 0xf0e3: case 0xf0e6: case 0xf0e9: {
        uint16_t pc=c.pc;
        uint16_t src=pc==0xf0ba || pc==0xf0da ? 0x2256 :
            pc==0xf0c0 || pc==0xf0e0 ? 0x2257 : 0x2258;
        uint16_t dst=pc==0xf0bd ? 0x226a : pc==0xf0c3 ? 0x226b :
            pc==0xf0dd ? 0x226c : pc==0xf0e3 ? 0x226d : 0x226e;
        if (pc==0xf0ba || pc==0xf0c0 || pc==0xf0da || pc==0xf0e0 || pc==0xf0e6) {
            if (!theron_v1_scene_cold_bus_read(r->bus,src,&c.a)) goto fault;
            nz(&c,c.a); c.pc+=3; *cycles=5;
        } else {
            if (!theron_v1_scene_cold_bus_write(r->bus,dst,c.a)) goto fault;
            c.pc+=3; *cycles=5;
        }
        break;
    }
    case 0xf0d9: if (!push(r,&c,c.a)) goto fault; c.pc++; *cycles=3; break;
    case 0xf0ec: case 0xf01d:
        if (!pop(r,&c,&c.a)) goto fault;
        nz(&c,c.a); c.pc++; *cycles=4; break;
    case 0xf0ed: case 0xf02c: case 0xf317: case 0xf326: case 0xea78:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xeff1: case 0xeff4: case 0xf006: case 0xf01a:
        if (!call(r,&c,(uint16_t)(c.pc+2u),c.pc==0xeff1 ? 0xf309 :
            c.pc==0xeff4 ? 0xf0ee : c.pc==0xf006 ? 0xe900 : 0xf318)) goto fault;
        *cycles=7; break;
    case 0xeff7: c.a=0xde; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xeffc: case 0xf001:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xeffc ? 0x20f8 : 0x20f9,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=2; *cycles=4; break;
    case 0xeff9: case 0xeffe: case 0xf003:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            c.pc==0xeff9 ? 0x224c : c.pc==0xeffe ? 0x224d : 0x224e,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xf009: compare(&c,c.a,0xc8); c.pc+=2; *cycles=2; break;
    case 0xf00b: c.pc=(c.p&2u) ? 0xf00d : 0xf016; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xf00d: c.a=4; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xf00f: case 0xf011:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xf00f ? 0x20f8 : 0x20f9,
            c.pc==0xf00f ? c.a : 0)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xf013: case 0xf016:
        if (!call(r,&c,(uint16_t)(c.pc+2u),c.pc==0xf013 ? 0xea3b : 0xe9c5)) goto fault;
        *cycles=7; break;
    case 0xf019: if (!push(r,&c,c.a)) goto fault; c.pc++; *cycles=3; break;
    case 0xf01e: compare(&c,c.a,0); c.pc+=2; *cycles=2; break;
    case 0xf020: c.pc=(c.p&2u) ? 0xf02c : 0xf022; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xf309: case 0xf318:
        if (!push(r,&c,c.x)) goto fault;
        c.pc++; *cycles=3; break;
    case 0xf30a: case 0xf319:
        if (!push(r,&c,c.a)) goto fault;
        c.pc++; *cycles=3; break;
    case 0xf30b: case 0xf31a: c.x=7; nz(&c,c.x); c.pc+=2; *cycles=2; break;
    case 0xf30d: case 0xf31c:
        if (!theron_v1_scene_cold_bus_read(r->bus,
            (uint16_t)((c.pc==0xf30d ? 0x20f8 : 0x2260)+c.x),&c.a)) goto fault;
        nz(&c,c.a); c.pc+=c.pc==0xf30d ? 2 : 3; *cycles=5; break;
    case 0xf30f: case 0xf31f:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            (uint16_t)((c.pc==0xf30f ? 0x2260 : 0x20f8)+c.x),c.a)) goto fault;
        c.pc+=c.pc==0xf30f ? 3 : 2; *cycles=5; break;
    case 0xf312: case 0xf321: --c.x; nz(&c,c.x); c.pc++; *cycles=2; break;
    case 0xf313: case 0xf322:
        c.pc=(c.p&0x80u) ? c.pc+2u : c.pc==0xf313 ? 0xf30d : 0xf31c;
        *cycles=(c.p&0x80u) ? 2 : 4; break;
    case 0xf315: case 0xf316: case 0xf324: case 0xf325:
        if (!pop(r,&c,(c.pc==0xf315 || c.pc==0xf324) ? &c.a : &c.x)) goto fault;
        if (c.pc==0xf315 || c.pc==0xf324) nz(&c,c.a); else nz(&c,c.x);
        c.pc++; *cycles=4; break;
    case 0xf0c6: c.a=1; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    /* $EA3B receives the directory data phase through the live CD port. */
    case 0xea3b: case 0xea67:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1800,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xea3e: case 0xea6a: c.a&=0xf8; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xea40: case 0xea6c:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x227a,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xea43: compare(&c,c.a,0xc8); c.pc+=2; *cycles=2; break;
    case 0xea45: c.pc=(c.p&2u) ? 0xea4d : 0xea47; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xea47: compare(&c,c.a,0xd8); c.pc+=2; *cycles=2; break;
    case 0xea49: c.pc=(c.p&2u) ? 0xea67 : 0xea4b; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xea4b: c.pc=0xea3b; *cycles=4; break;
    case 0xea4d:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x1801,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xea50: {
        uint8_t low,high;
        if (!theron_v1_scene_cold_bus_read(r->bus,0x20fa,&low) ||
            !theron_v1_scene_cold_bus_read(r->bus,0x20fb,&high) ||
            !theron_v1_scene_cold_bus_write(r->bus,(uint16_t)(low|((uint16_t)high<<8)),c.a)) goto fault;
        c.pc+=2; *cycles=7; break;
    }
    case 0xea52:
        if (!call(r,&c,0xea53,0xea27)) goto fault;
        *cycles=8; break;
    case 0xea54: case 0xea58: case 0xea5e: {
        uint16_t pc=c.pc, addr=pc==0xea54 ? 0x20fa : pc==0xea58 ? 0x20fb : 0x20f9;
        if (!theron_v1_scene_cold_bus_read(r->bus,addr,&lo)) goto fault;
        if (pc==0xea5e) --lo; else ++lo;
        if (!theron_v1_scene_cold_bus_write(r->bus,addr,lo)) goto fault;
        nz(&c,lo); c.pc+=2; *cycles=6; break;
    }
    case 0xea56: c.pc=(c.p&2u) ? 0xea58 : 0xea5a; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xea5a: case 0xea63:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xea5a ? 0x20f8 : 0x20f9,&lo)) goto fault;
        if (c.pc==0xea5a) c.a=lo; else c.a|=lo;
        nz(&c,c.a); c.pc+=2; *cycles=4; break;
    case 0xea5c: c.pc=(c.p&2u) ? 0xea5e : 0xea60; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xea60: --c.a; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xea61:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f8,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xea65: c.pc=(c.p&2u) ? 0xea67 : 0xea3b; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xea6f: c.a&=0xb8; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xea71: compare(&c,c.a,0x88); c.pc+=2; *cycles=2; break;
    case 0xea73:
        if (!(c.p&2u)) { c.pc=0xea78; *cycles=4; }
        else { c.pc=0xeb5e; *cycles=4; } /* external error recovery */
        break;
    /* $E11B selects the first data track from live directory entries. */
    case 0xe11b:
        if (!call(r,&c,0xe11c,0xe14c)) goto fault;
        *cycles=8; break;
    case 0xe14c:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x226a,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=3; *cycles=5; break;
    case 0xe14f:
        if (!push(r,&c,c.a)) goto fault;
        c.pc++; *cycles=3; break;
    case 0xe150: case 0xe154: case 0xe158: case 0xe15c:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xe150 ? 0x20f9 :
            c.pc==0xe154 ? 0x20f8 : c.pc==0xe158 ? 0x20fa : 0x20fb,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe152: case 0xe156: case 0xe15a:
        c.a=c.pc==0xe152 ? 2 : c.pc==0xe156 ? 0x56 : 0x22;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe15e:
        if (!call(r,&c,0xe160,0xeff1)) goto fault;
        *cycles=7; break;
    case 0xe161:
        if (!pop(r,&c,&c.a)) goto fault;
        nz(&c,c.a); c.pc++; *cycles=4; break;
    case 0xe162:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x2259,&lo)) goto fault;
        c.p=(uint8_t)((c.p&~0xc2u)|(lo&0xc0u)|((lo&4u) ? 0u : 2u));
        c.pc+=4; *cycles=8; break;
    case 0xe166: c.pc=(c.p&2u) ? 0xe168 : 0xe176; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xe168:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x226b,&lo)) goto fault;
        compare(&c,c.a,lo); c.pc+=3; *cycles=5; break;
    case 0xe16b: c.pc=(c.p&1u) ? 0xe174 : 0xe16d; *cycles=(c.p&1u) ? 4 : 2; break;
    case 0xe16d: c.p|=8u; c.pc++; *cycles=2; break;
    case 0xe16e: case 0xe174: c.p&=(uint8_t)~1u; c.pc++; *cycles=2; break;
    case 0xe16f: {
        uint8_t old=c.a;
        add(&c,1);
        unsigned decimal=(old&15u)+1u;
        if (decimal>9u) c.a=(uint8_t)(c.a+6u);
        if ((unsigned)(old>>4)+(decimal>9u ? 1u : 0u)>9u) {
            c.a=(uint8_t)(c.a+0x60u); c.p|=1u;
        }
        nz(&c,c.a); c.pc+=2; *cycles=3; break;
    }
    case 0xe171: c.p&=(uint8_t)~8u; c.pc++; *cycles=2; break;
    case 0xe172: c.pc=0xe14f; *cycles=4; break;
    case 0xe175:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xe176:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x2269,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xe179:
        if (!call(r,&c,0xe17b,0xcc17)) goto fault;
        *cycles=7; break;
    case 0xe17c: case 0xe183:
        if (!transfer(r,&c,0x20f8,c.pc==0xe17c ? 0x2274 : 0x2277,3,false)) goto fault;
        c.pc+=7; *cycles=35; break;
    case 0xe18a: case 0xe18c: case 0xe18e: case 0xe19f:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xe18a ? 0x20fc :
            c.pc==0xe18c ? 0x20fd : c.pc==0xe18e ? 0x20fe : 0x20f9,0)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe190: case 0xe194: case 0xe198:
        c.a=c.pc==0xe190 ? 0 : c.pc==0xe194 ? 0x28 : 1;
        nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xe192: case 0xe196: case 0xe19a: case 0xe19d:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xe192 ? 0x20fa :
            c.pc==0xe196 ? 0x20fb : c.pc==0xe19a ? 0x20ff : 0x20f8,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xe19c: ++c.a; nz(&c,c.a); c.pc++; *cycles=2; break;
    case 0xe1a1:
        if (!call(r,&c,0xe1a3,0xec05)) goto fault;
        *cycles=7; break;
    case 0xe1a4: case 0xe11d: case 0xe12c: case 0xe12e: case 0xe130:
        return THERON_NATIVE_RESET_BOUNDARY;
    case 0xc950: c.y=0; ++c.pc; *cycles=2; break;
    case 0xc951: case 0xc95e: case 0xc962: case 0xc96a:
        if (!reset_display_read(r,&c,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=2; *cycles=7; break;
    case 0xc953: case 0xc96d: compare(&c,c.a,0xff); c.pc+=2; *cycles=2; break;
    case 0xc955: c.pc=(c.p&2u) ? 0xc957 : 0xc958; *cycles=(c.p&2u) ? 2 : 4; break;
    case 0xc957: case 0xc94f:
        if (!pop(r,&c,&lo) || !pop(r,&c,&hi)) goto fault;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); *cycles=7; break;
    case 0xc958: c.p&=(uint8_t)~1u; ++c.pc; *cycles=2; break;
    case 0xc959: add(&c,3); c.pc+=2; *cycles=2; break;
    case 0xc95b:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20ff,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc95d: case 0xc961: case 0xc969: case 0xc96c:
        ++c.y; nz(&c,c.y); ++c.pc; *cycles=2; break;
    case 0xc960: c.x=c.a; nz(&c,c.x); ++c.pc; *cycles=2; break;
    case 0xc964: if (!push(r,&c,c.y)) goto fault; ++c.pc; *cycles=3; break;
    case 0xc965: c.y=c.a; nz(&c,c.y); ++c.pc; *cycles=2; break;
    case 0xc966: if (!call(r,&c,0xc967,0xc922)) goto fault; *cycles=8; break;
    case 0xc968: if (!pop(r,&c,&c.y)) goto fault; nz(&c,c.y); ++c.pc; *cycles=4; break;
    case 0xc96f: c.pc=(c.p&2u) ? 0xc951 : 0xc971; *cycles=(c.p&2u) ? 4 : 2; break;
    case 0xc971: case 0xc976:
        if (!theron_v1_scene_cold_bus_write(r->bus,c.pc==0xc971 ? 0x0002 : 0x0003,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xc974:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x20ff,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=2; *cycles=4; break;
    case 0xc979: c.pc=0xc96a; *cycles=4; break;
    case 0xc922:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20ec,0)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc924:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20ed,c.y)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc926: case 0xc92a: case 0xc92e: {
        if (!theron_v1_scene_cold_bus_read(r->bus,0x20ed,&v)) goto fault;
        c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1; nz(&c,v);
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20ed,v)) goto fault;
        c.pc+=2; *cycles=6; break;
    }
    case 0xc928: case 0xc92c: case 0xc930: {
        if (!theron_v1_scene_cold_bus_read(r->bus,0x20ec,&v)) goto fault;
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v&1u));
        v=(uint8_t)((v>>1)|(carry<<7)); nz(&c,v);
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20ec,v)) goto fault;
        c.pc+=2; *cycles=6; break;
    }
    case 0xc932: c.a=c.x; nz(&c,c.a); ++c.pc; *cycles=2; break;
    case 0xc933: c.a&=0x3f; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc935:
        if (!theron_v1_scene_cold_bus_read(r->bus,0x20ec,&v)) goto fault;
        c.p=(uint8_t)((c.p&~2u)|((c.a&v) ? 0u : 2u)); v|=c.a;
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20ec,v)) goto fault;
        c.pc+=2; *cycles=6; break;
    case 0xc937: case 0xc948:
        c.a=c.pc==0xc937 ? 0 : 2; nz(&c,c.a); c.pc+=2; *cycles=2; break;
    case 0xc939: case 0xc94a:
        if (!theron_v1_scene_cold_bus_write(r->bus,0x20f7,c.a)) goto fault;
        c.pc+=2; *cycles=4; break;
    case 0xc93b: case 0xc94c: case 0xc940: case 0xc945:
        if (!theron_v1_scene_cold_bus_write(r->bus,
            (c.pc==0xc93b || c.pc==0xc94c) ? 0x0000 : c.pc==0xc940 ? 0x0002 : 0x0003,c.a)) goto fault;
        c.pc+=3; *cycles=5; break;
    case 0xc93e: case 0xc943:
        if (!theron_v1_scene_cold_bus_read(r->bus,c.pc==0xc93e ? 0x20ec : 0x20ed,&c.a)) goto fault;
        nz(&c,c.a); c.pc+=2; *cycles=4; break;
     case 0xf0a2: case 0xc8ed: case 0xe10f: case 0xf022:
        return THERON_NATIVE_RESET_BOUNDARY;
    default: goto fault;
    }
    *r->cpu=c; return THERON_NATIVE_RESET_STEP;
fault:
    r->faulted=true; return THERON_NATIVE_RESET_FAULT;
}
