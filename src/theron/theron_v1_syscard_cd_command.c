#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cd_command.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
    uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) && x==lo && y==hi;
}
static bool outer(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    if (theron_v1_syscard_cd_save_boot_context(b,sp,off)) return true;
    if (theron_v1_syscard_cd_service_context(b,sp,off)) return true;
    /* $3840 calls $E009. The descriptor caller is $36F5 ->
     * $383E, itself called by $313F -> $36CC. Check every frame. */
    if (frame(b,sp,off,0x42,0x38) && frame(b,sp,off+2u,0xf7,0x36) &&
        frame(b,sp,off+4u,0x41,0x31)) return true;

    /* $383E called by $483E or the banked $32F8 path. */
    if (frame(b,sp,off,0x42,0x38) && (frame(b,sp,off+2u,0x40,0x48) ||
         (theron_v1_syscard_cd_stage_bank(b) &&
          frame(b,sp,off+2u,0xfa,0x32) && frame(b,sp,off+4u,0x41,0x31))))
        return true;

    /* Cold game loader: JSR $E009, inside $2B26, inside $E11D. */
    if (frame(b,sp,off,0x50,0xec) && frame(b,sp,off+2u,0xc9,0x2c) &&
        frame(b,sp,off+4u,0x08,0xe2) && frame(b,sp,off+6u,0x1c,0xe1)) return true;

    if (frame(b,sp,off,0xc9,0x2c) && frame(b,sp,off+2u,0x08,0xe2) &&
        frame(b,sp,off+4u,0x1c,0xe1)) return true;

    if (frame(b,sp,off,0xa3,0xe1) && frame(b,sp,off+2u,0x1c,0xe1))
        return true;
    return (frame(b,sp,off,0xe2,0x81) && frame(b,sp,off+2u,0x11,0x80) &&
            frame(b,sp,off+4u,0x13,0x40)) ||
        (frame(b,sp,off,0xcf,0x40) && frame(b,sp,off+2u,0x6b,0x40)) ||
        (frame(b,sp,off,0xf7,0xeb) && (frame(b,sp,off+2u,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,sp,off+2u)));
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t a=c->a;
    unsigned sum=(unsigned)a+v+(c->p&1u);
    c->a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(a^v)&(a^c->a)&0x80u) ? 0x40u : 0u));
    nz(c,c->a);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
TheronV1CdCommandResult theron_v1_syscard_cd_command_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CD_COMMAND_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool resolve=c.pc>=0xf104u && c.pc<=0xf123u;
    bool encode=c.pc>=0xf327u && c.pc<=0xf336u;
    if (resolve) {
        if (!(theron_v1_syscard_ad_child(b,c.sp,0,0xf3bb) ||
              theron_v1_syscard_cd_seek_context(b,c.sp,0,0xeddb) ||
              (frame(b,c.sp,0,0x15,0xec) && outer(b,c.sp,2))))
            return THERON_CD_COMMAND_INVALID;
    } else if (encode) {
        if (c.x!=4 || c.y!=1 || !(theron_v1_syscard_ad_child(b,c.sp,0,0xf3c2) ||
            theron_v1_syscard_cd_seek_context(b,c.sp,0,0xede2) ||
            (frame(b,c.sp,0,0x1c,0xec) && outer(b,c.sp,2))))
            return THERON_CD_COMMAND_INVALID;
    } else if (!outer(b,c.sp,0)) return THERON_CD_COMMAND_INVALID;
    uint8_t v;
    unsigned n;
    switch (c.pc) {
    case 0xf104: case 0xf109:
        if (!rd(b,0x2273,&v)) return THERON_CD_COMMAND_INVALID;
        if (c.pc==0xf104) { c.a=v; nz(&c,v); c.pc=0xf107; }
        else { adc(&c,v); c.pc=0xf10c; }
        n=5; break;
    case 0xf107:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)(c.a<<1); nz(&c,c.a); c.pc=0xf108; n=2; break;
    case 0xf108: c.p&=(uint8_t)~1u; c.pc=0xf109; n=2; break;
    case 0xf10c: c.y=c.a; nz(&c,c.y); c.pc=0xf10d; n=2; break;
    case 0xf10d: case 0xf115: case 0xf11c: {
        uint16_t a=c.pc==0xf10d ? 0x20fe : c.pc==0xf115 ? 0x20fd : 0x20fc;
        if (!rd(b,a,&c.a)) return THERON_CD_COMMAND_INVALID;
        nz(&c,c.a); c.pc=c.pc==0xf10d ? 0xf10f : c.pc==0xf115 ? 0xf117 : 0xf11e;
        n=4; break;
    }
    case 0xf10f: c.p&=(uint8_t)~1u; c.pc=0xf110; n=2; break;
    case 0xf110: case 0xf117: case 0xf11e: {
        uint16_t a=(uint16_t)((c.pc==0xf110 ? 0x2276u :
            c.pc==0xf117 ? 0x2275u : 0x2274u)+c.y);
        if (!rd(b,a,&v)) return THERON_CD_COMMAND_INVALID;
        adc(&c,v); c.pc+=3; n=5; break;
    }
    case 0xf113: case 0xf11a: case 0xf121:
        if (!wr(b,c.pc==0xf113 ? 0x20fe : c.pc==0xf11a ? 0x20fd : 0x20fc,c.a))
            return THERON_CD_COMMAND_INVALID;
        c.pc+=2; n=4; break;
    case 0xf123:
        c.pc=theron_v1_syscard_cd_seek_context(b,c.sp,0,0xeddb) ? 0xeddc :
            theron_v1_syscard_ad_child(b,c.sp,0,0xf3bb) ? 0xf3bc : 0xec16;
        c.sp=(uint8_t)(c.sp+2u); n=7; break;
    case 0xec16: c.x=4; nz(&c,c.x); c.pc=0xec18; n=2; break;
    case 0xec18: c.y=1; nz(&c,c.y); c.pc=0xec1a; n=2; break;
    case 0xec1a:
        if (c.x!=4 || c.y!=1 || !push(b,&c,0xec) || !push(b,&c,0x1c))
            return THERON_CD_COMMAND_INVALID;
        c.pc=0xf327; n=7; break;
    case 0xf327: case 0xf32c: case 0xf331: {
        uint8_t a=c.pc==0xf327 ? 0xfc : c.pc==0xf32c ? 0xfd : 0xfe;
        if (!rd(b,(uint16_t)(0x2000u|a),&c.a)) return THERON_CD_COMMAND_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xf329: case 0xf32e: case 0xf333:
        if (!wr(b,(uint16_t)((c.pc==0xf329 ? 0x224cu :
            c.pc==0xf32e ? 0x224du : 0x224eu)+c.y),c.a))
            return THERON_CD_COMMAND_INVALID;
        c.pc+=3; n=5; break;
    case 0xf336:
        c.pc=theron_v1_syscard_cd_seek_context(b,c.sp,0,0xede2) ? 0xede3 :
            theron_v1_syscard_ad_child(b,c.sp,0,0xf3c2) ? 0xf3c3 : 0xec1d;
        c.sp=(uint8_t)(c.sp+2u); n=7; break;
    case 0xec1d:
        *cycles=0; return THERON_CD_COMMAND_READY;
    default: return THERON_CD_COMMAND_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_COMMAND_STEP;
}
