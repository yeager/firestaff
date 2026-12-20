#include "theron_v1_native_save_manager.h"
#include <stddef.h>

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(a>=v ? 1u : 0u));
    nz(c,(uint8_t)(a-v));
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool fingerprint(TheronV1SceneColdMappedBus *b,uint16_t a,unsigned n,uint32_t expected)
{
    uint32_t hash=2166136261u;
    for (unsigned i=0;i<n;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(a+i),&v)) return false;
        hash=(hash^v)*16777619u;
    }
    return hash==expected;
}
/* The source-qualified PCs select translated operations directly. */
static uint8_t operation(uint16_t pc)
{
    switch (pc) {
    case 0xde21:
        return 0xadu;
    case 0xde24:
        return 0x29u;
    case 0xde26: case 0xde77:
        return 0x8du;
    case 0xde29:
        return 0xaeu;
    case 0xde2c: case 0xde6e:
        return 0xf0u;
    case 0xde38: case 0xde6c:
        return 0xc9u;
    case 0xde3a: case 0xde91: case 0xdea2: case 0xded1:
        return 0x90u;
    case 0xdf07:
        return 0xaau;
    case 0xdf03:
        return 0xa8u;
    case 0xdefe: case 0xdeff:
        return 0x0au;
    case 0xdf00:
        return 0x18u;
    case 0xdf01: case 0xdf05:
        return 0x69u;
    case 0xdf04:
        return 0x62u;
    case 0xde35: case 0xde3c: case 0xdf0b: case 0xdf2a:
        return 0x4cu;
    case 0xdf10:
        return 0x64u;
    case 0xdf12:
        return 0x86u;
    case 0xdf14:
        return 0x84u;
    case 0xde30:
        return 0xa0u;
    case 0xde32: case 0xdefb: case 0xdf08:
        return 0xadu;
    case 0xdf16: case 0xdf1a: case 0xdf1e: case 0xdf22:
        return 0xa9u;
    case 0xdf18: case 0xdf1c: case 0xdf20: case 0xdf24:
        return 0x85u;
    case 0xdf26:
        return 0x20u;
    case 0xdf0f:
        return 0x48u;
    case 0xdf29:
        return 0x68u;
    case 0xde3f:
        return 0xaau;
    case 0xde40:
        return 0xbdu;
    case 0xde43:
        return 0x48u;
    case 0xde44: case 0xde48: case 0xde4c: case 0xde50: case 0xde54: case 0xde58:
    case 0xded3: case 0xded7: case 0xdedb: case 0xdedf: case 0xdee3: case 0xdee7:
        return 0xa9u;
    case 0xde46: case 0xde4a: case 0xde4e: case 0xde52: case 0xde56: case 0xde5a:
    case 0xde62: case 0xde67: case 0xded5: case 0xded9: case 0xdedd: case 0xdee1:
    case 0xdee5: case 0xdee9: case 0xdef1: case 0xdef6:
        return 0x85u;
    case 0xde5c: case 0xdeeb:
        return 0xacu;
    case 0xde5f: case 0xde64: case 0xde7c: case 0xde82: case 0xde95: case 0xdea6:
    case 0xdeac: case 0xdeb2: case 0xdeb8: case 0xdebe: case 0xdec4: case 0xdeee:
    case 0xdef3:
        return 0xb9u;
    case 0xde69: case 0xdef8:
        return 0x20u;
    case 0xde70:
        return 0x9cu;
    case 0xde73:
        return 0x68u;
    case 0xde74:
        return 0x0du;
    case 0xde7a: case 0xde93: case 0xdea4:
        return 0x82u;
    case 0xde7b: case 0xde94: case 0xdea5:
        return 0xc2u;
    case 0xde7f: case 0xde85: case 0xde98: case 0xdea9: case 0xdeaf: case 0xdeb5:
    case 0xdebb: case 0xdec1: case 0xdec7:
        return 0x9du;
    case 0xde88:
        return 0x98u;
    case 0xde89:
        return 0x18u;
    case 0xde8a:
        return 0x69u;
    case 0xde8c:
        return 0xa8u;
    case 0xde8d: case 0xde8e: case 0xde9f: case 0xdece:
        return 0xe8u;
    case 0xde8f: case 0xdea0: case 0xdecf:
        return 0xe0u;
    case 0xde9b: case 0xde9c: case 0xde9d: case 0xde9e: case 0xdeca: case 0xdecb:
    case 0xdecc: case 0xdecd:
        return 0xc8u;
    case 0xde2e:
        return 0xa2u;
    default: return 0;
    }
}

bool theron_v1_native_save_manager_owns(TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]<0x68 || b->mpr[2]>0x87 || b->mpr[6]!=0x6d || b->mpr[7]!=0)
        return false;
    bool jp=pc>=0xdc6fu && pc<=0xdd78u;
    unsigned delta=jp ? 0x1b2u : 0u;
    if (!operation((uint16_t)(pc+delta))) return false;
    return fingerprint(b,(uint16_t)(0xde21u-delta),0xdau,jp ? 0xfee3c918u : 0xda9bdf29u) &&
        fingerprint(b,(uint16_t)(0xdefbu-delta),0x13,jp ? 0x6c7602d5u : 0x30791019u) &&
        fingerprint(b,(uint16_t)(0xdf0fu-delta),0x1e,0xeae3f836u) &&
        fingerprint(b,(uint16_t)(0xde0bu-delta),6,0xda135a06u) &&
        fingerprint(b,(uint16_t)(0xddf8u-delta),8,0x5192da64u);
}

bool theron_v1_native_save_manager_cd_context(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]<0x68 || b->mpr[2]>0x87 || b->mpr[6]!=0x6d || b->mpr[7]!=0)
        return false;
    uint8_t lo,hi,op,addrlo,addrhi,pla;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi)) return false;
    uint16_t raw=(uint16_t)(lo|((uint16_t)hi<<8));
    if (raw!=0xdf28 && raw!=0xdd76) return false;
    uint16_t call=(uint16_t)(raw-2u);
    return rd(b,call,&op) && op==0x20 &&
        rd(b,(uint16_t)(call+1u),&addrlo) && addrlo==0x09 &&
        rd(b,(uint16_t)(call+2u),&addrhi) && addrhi==0xe0 &&
        rd(b,(uint16_t)(raw+1u),&pla) && pla==0x68;
}
bool theron_v1_native_save_manager_cd_request(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    uint8_t lo,hi,cmd,destlo,desthi,mid,lba_hi,lba_lo,count,saved,selector;
    if (!theron_v1_native_save_manager_cd_context(b,sp,0) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&hi) ||
        !theron_v1_native_save_manager_owns(b,(uint16_t)((lo|((uint16_t)hi<<8))+1u)) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+3u)),&saved) ||
        !rd(b,lo==0x76u && hi==0xddu ? 0x2dfcu : 0x2dfdu,&selector)) return false;
    /* The final JSR $E009 shares $DF0F's PHA with the direct-load
     * path. $DEFB/$DD49 computes the sector from the saved ordinal with two
     * byte ASLs and CLC/ADC #$C7. A nonzero $2DF[C-D] instead selects
     * X=$03,Y=$C3 before the PHA. $267C may have bit 7 set. */
    unsigned scaled=((unsigned)(uint8_t)(saved<<2))+0xc7u;
    uint8_t expected_hi=selector ? 3u : (uint8_t)(3u+(scaled>>8));
    uint8_t expected_lo=selector ? 0xc3u : (uint8_t)scaled;
    if (!selector && saved>0x7fu) return false;
    return rd(b,0x20f8,&cmd) && cmd==4 &&
        rd(b,0x20fa,&destlo) && destlo==0 &&
        rd(b,0x20fb,&desthi) && desthi==0x40 &&
        rd(b,0x20fc,&mid) && mid==0 &&
        rd(b,0x20fd,&lba_hi) && lba_hi==expected_hi &&
        rd(b,0x20fe,&lba_lo) && lba_lo==expected_lo &&
        rd(b,0x20ff,&count) && count==1;
}
TheronV1SaveManagerResult theron_v1_native_save_manager_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (cycles) *cycles=0;
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_native_save_manager_owns(b,cpu->pc)) return THERON_SAVE_MANAGER_INVALID;
    /* The JP and US resident programs share control flow. Their code and
     * scratch addresses differ, so qualify each original image separately. */
    bool jp=cpu->pc>=0xdc6fu && cpu->pc<=0xdd78u;
    unsigned delta=jp ? 0x1b2u : 0u;
    uint16_t source_pc=(uint16_t)(cpu->pc+delta);
    TheronV1ColdCpu c=*cpu;
    uint16_t pc=c.pc,a=0;
    uint8_t op=0,lo=0,hi=0,v=0;
    unsigned n=0;
#define R(addr,dst) do { if (!rd(b,(uint16_t)(addr),&(dst))) return THERON_SAVE_MANAGER_INVALID; } while (0)
#define W(addr,val) do { if (!wr(b,(uint16_t)(addr),(uint8_t)(val))) return THERON_SAVE_MANAGER_INVALID; } while (0)
    op=operation(source_pc);
    switch(op) {
    case 0xad: /* LDA absolute */
    case 0xae: /* LDX absolute */
    case 0xac: /* LDY absolute */
    case 0xbd: /* LDA absolute,X */
    case 0xb9: /* LDA absolute,Y */
    case 0x8d: /* STA absolute */
    case 0x9d: /* STA absolute,X */
    case 0x9c: /* STZ absolute */
    case 0x0d: /* ORA absolute */
    case 0x4c: /* JMP */
    case 0x20: /* JSR */
        R(pc+1u,lo); R(pc+2u,hi); a=(uint16_t)(lo|((uint16_t)hi<<8)); break;
    default: break;
    }
    if ((op==0xbd && (source_pc!=0xde40 || c.x>5)) ||
        (op==0x9d && ((source_pc==0xde7f || source_pc==0xde85) ? c.x>=6 :
            source_pc==0xde98 ? c.x>=7 : c.x>=20)) ||
        (op==0xb9 && ((source_pc==0xde5f || source_pc==0xde64 || source_pc==0xdeee || source_pc==0xdef3) ?
            (c.y<1 || c.y>3) : c.y>76)))
        return THERON_SAVE_MANAGER_BOUNDARY;
    switch(op) {
    case 0xad: R(a,c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xae: R(a,c.x); nz(&c,c.x); c.pc+=3; n=5; break;
    case 0xac:
        R(a,c.y); nz(&c,c.y); c.pc+=3; n=5;
        if (c.y<1 || c.y>3) return THERON_SAVE_MANAGER_BOUNDARY;
        break;
    case 0xbd: R((uint16_t)(a+c.x),c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xb9: R((uint16_t)(a+c.y),c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x8d: W(a,c.a); c.pc+=3; n=5; break;
    case 0x9d: W((uint16_t)(a+c.x),c.a); c.pc+=3; n=5; break;
    case 0x9c: W(a,0); c.pc+=3; n=5; break;
    case 0x0d: R(a,v); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x85: case 0x64: case 0x86: case 0x84:
        R(pc+1u,lo);
        W(0x2000u|lo,op==0x85 ? c.a : op==0x86 ? c.x : op==0x84 ? c.y : 0);
        c.pc+=2; n=4; break;
    case 0x4c: c.pc=a; n=4; break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x62: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0xa9: case 0xa2: case 0xa0:
        R(pc+1u,v);
        if (op==0xa9) c.a=v; else if (op==0xa2) c.x=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=2; break;
    case 0x29: R(pc+1u,v); c.a&=v; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc9: case 0xe0:
        R(pc+1u,v); cmp(&c,op==0xc9 ? c.a : c.x,v); c.pc+=2; n=2; break;
    case 0xf0: case 0x90: {
        R(pc+1u,v);
        bool taken=op==0xf0 ? (c.p&2u)!=0 : (c.p&1u)==0;
        c.pc=(uint16_t)(pc+2u+(taken ? (int8_t)v : 0)); n=taken ? 4 : 2;
        break;
    }
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x98: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x48: if (!push(b,&c,c.a)) return THERON_SAVE_MANAGER_INVALID;
        ++c.pc; n=3; break;
    case 0x68: {
        uint8_t ordinal,mask;
        if (source_pc==0xde73 && (!rd(b,(uint16_t)(0xdf0eu-delta),&ordinal) || ordinal>5 ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&mask) ||
            mask!=(uint8_t)(1u<<ordinal))) return THERON_SAVE_MANAGER_INVALID;
        if (!pop(b,&c,&c.a)) return THERON_SAVE_MANAGER_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    }
    case 0x82: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
    case 0xc2: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags */
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x69: {
        R(pc+1u,v); unsigned sum=c.a+v+(c.p&1u);
        uint8_t result=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(c.a^v)&(c.a^result)&0x80u) ? 0x40u : 0u));
        c.a=result; nz(&c,c.a); c.pc+=2; n=2; break;
    }
    case 0x20: {
        uint16_t ret=(uint16_t)(pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_SAVE_MANAGER_INVALID;
        c.pc=a; n=7; *cpu=c; *cycles=n; return THERON_SAVE_MANAGER_CALL;
    }
    default: return THERON_SAVE_MANAGER_INVALID;
    }
#undef W
#undef R
    *cpu=c; *cycles=n; return THERON_SAVE_MANAGER_STEP;
}
