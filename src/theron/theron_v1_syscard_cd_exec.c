#include "theron_v1_syscard_cd_exec.h"
#include "theron_v1_syscard_cd_context.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
    uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) && x==lo && y==hi;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
TheronV1CdExecResult theron_v1_syscard_cd_exec_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CD_EXEC_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi;
    unsigned n;
    if (c.pc!=0xec02u && c.pc!=0xec05u &&
        !(frame(b,c.sp,0,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,c.sp,0))) return THERON_CD_EXEC_INVALID;
    switch (c.pc) {
    case 0xe00f:
        if (!(frame(b,c.sp,0,0xa6,0x40) ||
              (theron_v1_syscard_cd_save_exec_frame(b,c.sp,0) &&
               ((theron_v1_syscard_ad_frame(b,c.sp,0,0x40a0) &&
                 theron_v1_scene_cold_bus_read(b,0x409e,&lo) && lo==0x20 &&
                 theron_v1_scene_cold_bus_read(b,0x409f,&lo) && lo==0x0f &&
                 theron_v1_scene_cold_bus_read(b,0x40a0,&lo) && lo==0xe0) ||
                (theron_v1_syscard_ad_frame(b,c.sp,0,0x40a4) &&
                 theron_v1_scene_cold_bus_read(b,0x40a2,&lo) && lo==0x20 &&
                 theron_v1_scene_cold_bus_read(b,0x40a3,&lo) && lo==0x0f &&
                 theron_v1_scene_cold_bus_read(b,0x40a4,&lo) && lo==0xe0)))) ||
            !rd(b,0x20fa,&lo) || !rd(b,0x20fb,&hi) || lo || hi!=0x40u)
            return THERON_CD_EXEC_INVALID;
        c.pc=0xebec; n=4; break;
    case 0xebec: case 0xebf1:
        if (!rd(b,c.pc==0xebec ? 0x20fa : 0x20fb,&c.a))
            return THERON_CD_EXEC_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xebee: case 0xebf3:
        if (!wr(b,c.pc==0xebee ? 0x2282 : 0x2283,c.a))
            return THERON_CD_EXEC_INVALID;
        c.pc+=3; n=5; break;
    case 0xebf6:
        if (!push(b,&c,0xeb) || !push(b,&c,0xf7))
            return THERON_CD_EXEC_INVALID;
        c.pc=0xec05; n=8; break;
    case 0xec05:
        if (!frame(b,c.sp,0,0xf7,0xeb) || !(frame(b,c.sp,2,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,c.sp,2)))
            return THERON_CD_EXEC_INVALID;
        *cycles=0; return THERON_CD_EXEC_READ;
    case 0xebf8:
        c.p=(uint8_t)((c.p&~1u)|1u); nz(&c,c.a);
        c.pc=0xebfa; n=2; break;
    case 0xebfa:
        c.pc=(c.p&2u) ? 0xebff : 0xebfc;
        n=(c.p&2u) ? 4 : 2; break;
    case 0xebfc:
        c.pc=0xe0f3; n=4; break;
    case 0xe0f3:
        *cycles=0; return THERON_CD_EXEC_ERROR;
    case 0xebff: c.x=0xff; nz(&c,c.x); c.pc=0xec01; n=2; break;
    case 0xec01: c.sp=c.x; c.pc=0xec02; n=2; break;
    case 0xec02:
        if (!rd(b,0x2282,&lo) || !rd(b,0x2283,&hi) || lo || hi!=0x40u ||
            c.sp!=0xffu) return THERON_CD_EXEC_INVALID;
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7;
        *cpu=c; *cycles=n; return THERON_CD_EXEC_JUMP;
    default: return THERON_CD_EXEC_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_EXEC_STEP;
}
