#include "theron_v1_syscard_ad_read.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_syscard_cd_context.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint16_t dest,unsigned length)
{
    uint16_t raw=(uint16_t)(c->pc+length-1u);
    if (!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
    c->pc=dest; return true;
}
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
    c->sp+=2; c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
/* Check the genuine $3861 call and descriptor frames. The saved stream
 * pointer following $42BC/$429C is data and may change. */
static bool outer(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    uint8_t op,lo,hi;
    bool record=theron_v1_syscard_ad_frame(b,sp,off+2,0x3510);
    bool alternate=record || theron_v1_syscard_ad_frame(b,sp,off+2,0x355d);
    bool mapped=!record && alternate && theron_v1_syscard_ad_frame(b,sp,off+4,0x3655);
    bool banks=b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
        b->mpr[5]==0x6a && b->mpr[6]==0x6b;
    unsigned base=off+2;
    if (record) {
        banks=true;
        for (unsigned j=0;j<4;j++) if (b->mpr[3+j]!=(uint8_t)(0x68u+j)) banks=false;
    } else if (alternate) {
        banks=theron_v1_syscard_ad_frame(b,sp,off+4,mapped ? 0x3655 : 0x3548);
        for (unsigned j=0;j<4;j++) {
            uint8_t v;
            if (!rd(b,(uint16_t)(0x3b7eu+j),&v) || b->mpr[3+j]!=v) banks=false;
        }
        base=off+4;
    }
    bool direct=!alternate && theron_v1_syscard_ad_frame(b,sp,base+10,0x49d0);
    return b->mpr[2]==0x80 && banks &&
        theron_v1_syscard_ad_frame(b,sp,off,0x3863) &&
        (alternate || theron_v1_syscard_ad_frame(b,sp,off+2,0x361b)) &&
        theron_v1_syscard_ad_frame(b,sp,base+2,0x3141) &&
        theron_v1_syscard_ad_frame(b,sp,base+4,0x0080) &&
        theron_v1_syscard_ad_frame(b,sp,base+6,0x3117) &&
        theron_v1_syscard_ad_frame(b,sp,base+8,0x4f64) &&
        (mapped ?
         (theron_v1_syscard_ad_frame(b,sp,base+10,0x4a38) &&
          theron_v1_syscard_ad_frame(b,sp,base+12,0x42bc) &&
          theron_v1_syscard_ad_frame(b,sp,base+14,0x429c) &&
          theron_v1_native_stage_root_frame(b,sp,base+12)) : record ?
         (theron_v1_syscard_ad_frame(b,sp,base+10,0x4c10) &&
          theron_v1_syscard_ad_frame(b,sp,base+12,0x49b8) &&
          theron_v1_syscard_ad_frame(b,sp,base+14,0x42bc) &&
          theron_v1_syscard_ad_frame(b,sp,base+16,0x429c) &&
          theron_v1_native_stage_root_frame(b,sp,base+14)) : direct ?
         (theron_v1_syscard_ad_frame(b,sp,base+12,0x42bc) &&
          theron_v1_syscard_ad_frame(b,sp,base+14,0x429c) &&
          theron_v1_native_stage_root_frame(b,sp,base+12)) :
         (theron_v1_syscard_ad_frame(b,sp,base+10,0x4c29) &&
          theron_v1_syscard_ad_frame(b,sp,base+12,0x4a18) &&
          theron_v1_syscard_ad_frame(b,sp,base+14,0x42bc) &&
          theron_v1_syscard_ad_frame(b,sp,base+16,0x429c) &&
          theron_v1_native_stage_root_frame(b,sp,base+14))) &&
        rd(b,0x3861,&op) && op==0x20 && rd(b,0x3862,&lo) && lo==0x36 &&
        rd(b,0x3863,&hi) && hi==0xe0;
}
/* Helpers execute under a real JSR/BSR frame above the caller. */
static bool context(TheronV1SceneColdMappedBus *b,uint8_t sp,uint16_t pc)
{
    uint16_t raw=0; unsigned depth=0;
    if (pc>=0xf6db && pc<=0xf6f4) raw=0xf409,depth=2;
    else if (pc>=0xf729 && pc<=0xf72f) raw=0xf412,depth=2;
    else if ((pc>=0xf6ff && pc<=0xf70e) || (pc>=0xf725 && pc<=0xf728)) raw=0xf415,depth=2;
    else if (pc>=0xf3fe && pc<=0xf406) {
        if (!(theron_v1_syscard_ad_frame(b,sp,0,0xf417) ||
              theron_v1_syscard_ad_frame(b,sp,0,0xf44f) ||
              theron_v1_syscard_ad_frame(b,sp,0,0xf424))) return false;
        return outer(b,sp,2);
    } else if (pc>=0xf337 && pc<=0xf346) {
        return theron_v1_syscard_ad_frame(b,sp,0,0xf6f7) &&
            theron_v1_syscard_ad_frame(b,sp,2,0xf446) && outer(b,sp,4);
    } else if (pc>=0xf6f5 && pc<=0xf6fe) raw=0xf446,depth=2;
    if (depth && !theron_v1_syscard_ad_frame(b,sp,0,raw)) return false;
    return outer(b,sp,depth);
}
#define R(a,v) do { if (!rd(b,(a),&(v))) return THERON_AD_READ_INVALID; } while (0)
#define W(a,v) do { if (!wr(b,(a),(v))) return THERON_AD_READ_INVALID; } while (0)
#define C(a,l) do { if (!call(b,&c,(a),(l))) return THERON_AD_READ_INVALID; } while (0)
#define T() do { if (!ret(b,&c)) return THERON_AD_READ_INVALID; } while (0)
TheronV1AdReadResult theron_v1_syscard_ad_read_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u) ||
        !context(b,cpu->sp,cpu->pc)) return THERON_AD_READ_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t v,hi;
    switch(c.pc) {
    case 0xe036: R(0x20ff,v); if (v!=0 && v!=0xff) return THERON_AD_READ_INVALID;
        c.pc=0xf407; n=4; break;
    case 0xf407: C(0xf6db,3); n=7; break;
    case 0xf6db: case 0xf6e2: case 0xf6e8: case 0xf6ef:
        R(c.pc==0xf6db ? 0x180c : c.pc==0xf6e2 ? 0x1803 :
          c.pc==0xf6e8 ? 0x180d : 0x180c,c.a);
        nz(&c,c.a); c.pc=c.pc==0xf6db ? 0xf6de : c.pc==0xf6e2 ? 0xf6e5 :
            c.pc==0xf6e8 ? 0xf6eb : 0xf6f2; n=5; break;
    case 0xf6de: case 0xf6e5: case 0xf6eb: case 0xf6f2:
        c.a&=c.pc==0xf6de ? 1u : c.pc==0xf6e5 ? 4u : c.pc==0xf6eb ? 0x20u : 8u;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf6e0: case 0xf6ed: {
        bool take=!(c.p&2u);
        c.pc=take ? (c.pc==0xf6e0 ? 0xf6e7 : 0xf6f4) : (uint16_t)(c.pc+2u);
        n=take ? 4 : 2; break;
    }
    case 0xf6e7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf6f4: T(); n=7; break;
    case 0xf40a: c.pc=(c.p&2u) ? 0xf40c : 0xf407; n=(c.p&2u) ? 2 : 4; break;
    case 0xf40c: case 0xf40e:
        R(c.pc==0xf40c ? 0x20fc : 0x20fd,v);
        if (c.pc==0xf40c) c.x=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0xf410: C(0xf729,3); n=7; break;
    case 0xf729: W(0x1808,c.x); c.pc=0xf72c; n=5; break;
    case 0xf72c: W(0x1809,c.y); c.pc=0xf72f; n=5; break;
    case 0xf72f: T(); n=7; break;
    case 0xf413: C(0xf6ff,3); n=7; break;
    case 0xf6ff: c.a=8; nz(&c,c.a); c.pc=0xf701; n=2; break;
    case 0xf701: case 0xf725:
        R(0x180d,v);
        W(0x180d,c.pc==0xf701 ? (uint8_t)(v|c.a) : (uint8_t)(v&~c.a));
        /* HuC6280 TSB/TRB set N and V from the original byte,
         * and Z from the resulting value. */
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|
            (((c.pc==0xf701 ? (uint8_t)(v|c.a) : (uint8_t)(v&~c.a))==0) ? 2u : 0u));
        c.pc=c.pc==0xf701 ? 0xf704 : 0xf728; n=7; break;
    case 0xf704: R(0x180a,c.a); nz(&c,c.a); c.pc=0xf707; n=5; break;
    case 0xf707: c.a=5; nz(&c,c.a); c.pc=0xf709; n=2; break;
    case 0xf709: --c.a; nz(&c,c.a); c.pc=0xf70a; n=2; break;
    case 0xf70a: c.pc=(c.p&2u) ? 0xf70c : 0xf709; n=(c.p&2u) ? 2 : 4; break;
    case 0xf70c: c.a=8; nz(&c,c.a); c.pc=0xf70e; n=2; break;
    case 0xf70e: c.pc=0xf725; n=4; break;
    case 0xf728: T(); n=7; break;
    case 0xf416: C(0xf3fe,2); n=8; break;
    case 0xf3fe: case 0xf403:
        R(c.pc==0xf3fe ? 0x180c : 0x180a,c.a); nz(&c,c.a);
        c.pc=c.pc==0xf3fe ? 0xf401 : 0xf406; n=5; break;
    case 0xf401: c.pc=(c.p&0x80u) ? 0xf3fe : 0xf403; n=(c.p&0x80u) ? 4 : 2; break;
    case 0xf406: T(); n=7; break;
    case 0xf418: R(0x20ff,c.a); nz(&c,c.a); c.pc=0xf41a; n=4; break;
    case 0xf41a:
        c.pc=(c.p&2u) ? 0xf423 : 0xf41c; n=(c.p&2u) ? 4 : 2; break;
    case 0xf41c: {
        uint8_t v2=(uint8_t)(c.a-0xffu);
        c.p=(uint8_t)((c.p&~1u)|(c.a==0xffu ? 1u : 0u)); nz(&c,v2);
        c.pc=0xf41e; n=2; break;
    }
    case 0xf41e:
        if (!(c.p&2u)) return THERON_AD_READ_INVALID;
        c.pc=0xf43d; n=4; break;
    /* Zero mode streams ADPCM bytes to the caller's indirect RAM
     * destination. Device and ROM destinations remain unsupported. */
    case 0xf423: C(0xf3fe,2); n=8; break;
    case 0xf425: {
        uint8_t lo,hi;
        R(0x20fa,lo); R(0x20fb,hi);
        uint16_t address=(uint16_t)(lo|((uint16_t)hi<<8));
        uint8_t bank=b->mpr[address>>13];
        if (!((bank>=0x68 && bank<=0x87) || (bank>=0xf8 && bank<=0xfb)))
            return THERON_AD_READ_INVALID;
        W(address,c.a); c.pc=0xf427; n=7; break;
    }
    case 0xf427: case 0xf42b: case 0xf431: case 0xf433: {
        uint16_t address=c.pc==0xf427 ? 0x20fa : c.pc==0xf42b ? 0x20fb :
            c.pc==0xf431 ? 0x20f9 : 0x20f8;
        R(address,v);
        v=(uint8_t)(v+((c.pc==0xf427 || c.pc==0xf42b) ? 1 : -1));
        W(address,v); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0xf429: case 0xf42f: case 0xf439: {
        bool take=!(c.p&2u);
        uint16_t target=c.pc==0xf429 ? 0xf42d : c.pc==0xf42f ? 0xf433 : 0xf423;
        c.pc=take ? target : (uint16_t)(c.pc+2u); n=take ? 4 : 2; break;
    }
    case 0xf42d: case 0xf435:
        R(0x20f8,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xf437: R(0x20f9,v); c.a|=v; nz(&c,c.a); c.pc=0xf439; n=4; break;
    case 0xf43b: c.a=0; c.pc=0xf43c; n=2; break;
    case 0xf43c: T(); if (c.pc!=0x3864) return THERON_AD_READ_INVALID;
        *cpu=c; *cycles=7; return THERON_AD_READ_RETURN;
    case 0xf43d: c.a=0; nz(&c,c.a); c.pc=0xf43f; n=2; break;
    case 0xf43f: W(0x20f7,c.a); c.pc=0xf441; n=4; break;
    case 0xf441: W(0x0000,c.a); c.pc=0xf444; n=6; break;
    case 0xf444: C(0xf6f5,3); n=7; break;
    case 0xf6f5: C(0xf337,3); n=7; break;
    case 0xf337: c.a=1; nz(&c,c.a); c.pc=0xf339; n=2; break;
    case 0xf339: W(0x2272,c.a); c.pc=0xf33c; n=5; break;
    case 0xf33c: case 0xf341:
        R(c.pc==0xf33c ? 0x20fa : 0x20fb,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xf33e: case 0xf343:
        W(c.pc==0xf33e ? 0x0002 : 0x0003,c.a); c.pc+=3; n=6; break;
    case 0xf346: T(); n=7; break;
    case 0xf6f8: c.a=2; nz(&c,c.a); c.pc=0xf6fa; n=2; break;
    case 0xf6fa: W(0x20fa,c.a); c.pc=0xf6fc; n=4; break;
    case 0xf6fc: W(0x20fb,0); c.pc=0xf6fe; n=4; break;
    case 0xf6fe: T(); n=7; break;
    case 0xf447: c.a=2; nz(&c,c.a); c.pc=0xf449; n=2; break;
    case 0xf449: W(0x20f7,c.a); c.pc=0xf44b; n=4; break;
    case 0xf44b: W(0x0000,c.a); c.pc=0xf44e; n=6; break;
    case 0xf44e: C(0xf3fe,2); n=8; break;
    case 0xf450:
        R(0x20fa,v); R(0x20fb,hi);
        if (hi || (v!=2 && v!=3)) return THERON_AD_READ_INVALID;
        W(v,c.a); c.pc=0xf452; n=8; break;
    case 0xf452: R(0x20fa,c.a); nz(&c,c.a); c.pc=0xf454; n=4; break;
    case 0xf454: c.a^=1; nz(&c,c.a); c.pc=0xf456; n=2; break;
    case 0xf456: W(0x20fa,c.a); c.pc=0xf458; n=4; break;
    case 0xf458: R(0x20f8,c.a); nz(&c,c.a); c.pc=0xf45a; n=4; break;
    case 0xf45a: c.pc=(c.p&2u) ? 0xf45c : 0xf45e; n=(c.p&2u) ? 2 : 4; break;
    case 0xf45c: case 0xf45e:
        R(c.pc==0xf45c ? 0x20f9 : 0x20f8,v); --v;
        W(c.pc==0xf45c ? 0x20f9 : 0x20f8,v); nz(&c,v);
        c.pc=c.pc==0xf45c ? 0xf45e : 0xf460; n=6; break;
    case 0xf460: R(0x20f8,c.a); nz(&c,c.a); c.pc=0xf462; n=4; break;
    case 0xf462: R(0x20f9,v); c.a|=v; nz(&c,c.a); c.pc=0xf464; n=4; break;
    case 0xf464: c.pc=(c.p&2u) ? 0xf466 : 0xf44e; n=(c.p&2u) ? 2 : 4; break;
    case 0xf466: W(0x2272,0); c.pc=0xf469; n=5; break;
    case 0xf469: c.a=0; c.pc=0xf46a; n=2; break;
    case 0xf46a: T(); if (c.pc!=0x3864) return THERON_AD_READ_INVALID;
        *cpu=c; *cycles=7; return THERON_AD_READ_RETURN;
    default: return THERON_AD_READ_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_AD_READ_STEP;
}
