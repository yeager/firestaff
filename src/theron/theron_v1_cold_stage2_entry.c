#include "theron_v1_cold_stage2_entry.h"
#include <string.h>

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2)),&y) && x==lo && y==hi;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
TheronStage2EntryResult theron_v1_cold_stage2_entry_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0x43,0x41,0xb0,0x01,0x60};
    static const uint8_t code[]={
        0xa9,0xac,0x85,0xf8,0xa9,0x41,0x85,0xf9,
        0xa9,0x5e,0x85,0xfa,0xa9,0x50,0x85,0xfb,
        0xa9,0x99,0x85,0xfc,0xa9,0x01,0x85,0xfd,
        0xa9,0x00,0x85,0xfe,0xa9,0x00,0x85,0xff,
        0x20,0x4e,0xe0,0xc9,0x00,0xf0,0x0d,0xa9,0xac,
        0x85,0xf8,0xa9,0x41,0x85,0xf9,0x20,0x54,0xe0,
        0x38,0x60,0x18,0x60
    };
    uint8_t live[sizeof code],v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (cpu->p&0x28u)) return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x40e3u+i),&v) || v!=caller[i])
            return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof live;i++)
        if (!rd(b,(uint16_t)(0x4143u+i),&live[i])) return THERON_STAGE2_ENTRY_INVALID;
    bool jp=live[9]==0x5e && live[13]==0x50;
    bool us=live[9]==0x19 && live[13]==0x53;
    if (!jp && !us) return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (i!=9u && i!=13u && live[i]!=code[i]) return THERON_STAGE2_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc==0x40e3u) {
        if (!frame(b,c.sp,0,0x4f,0x40) ||
            !push(b,&c,0x40) || !push(b,&c,0xe5)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0x4143; n=7;
    } else if (c.pc==0x40e6u || c.pc==0x40e8u) {
        if (!frame(b,c.sp,0,0x4f,0x40)) return THERON_STAGE2_ENTRY_INVALID;
        if (c.pc==0x40e6u) {
            if (c.p&1u) { c.pc=0x40e9; n=4; }
            else { c.pc=0x40e8; n=2; }
        } else {
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x4050; n=7;
        }
    } else if (c.pc==0xe04eu || c.pc==0xe054u) {
        if (!frame(b,c.sp,0,c.pc==0xe04eu ? 0x65 : 0x74,0x41) || !frame(b,c.sp,2,0xe5,0x40) ||
            !frame(b,c.sp,4,0x4f,0x40)) return THERON_STAGE2_ENTRY_INVALID;
        *cycles=0; return THERON_STAGE2_ENTRY_BOUNDARY;
    } else {
        if (!frame(b,c.sp,0,0xe5,0x40) || !frame(b,c.sp,2,0x4f,0x40))
            return THERON_STAGE2_ENTRY_INVALID;
        if (c.pc>=0x4143u && c.pc<=0x4161u && !((c.pc-0x4143u)&1u)) {
            unsigned off=c.pc-0x4143u;
            if ((off&3u)==0) {
                c.a=live[off+1u];
                c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a==0 ? 2u : 0u));
                c.pc+=2; n=2;
            } else {
                if (!wr(b,(uint16_t)(0x2000u|code[off+1u]),c.a)) return THERON_STAGE2_ENTRY_INVALID;
                c.pc+=2; n=4;
            }
        } else switch (c.pc) {
        case 0x4163:
            if (!push(b,&c,0x41) || !push(b,&c,0x65)) return THERON_STAGE2_ENTRY_INVALID;
            c.pc=0xe04e; n=7; break;
        case 0x4166:
            c.p|=1u;
            c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a==0 ? 2u : 0u));
            c.pc=0x4168; n=2; break;
        case 0x4168:
            c.pc=(c.p&2u) ? 0x4177 : 0x416a; n=(c.p&2u) ? 4 : 2; break;
        case 0x416a: case 0x416e:
            c.a=c.pc==0x416a ? 0xac : 0x41;
            c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u));
            c.pc+=2; n=2; break;
        case 0x416c: case 0x4170:
            if (!wr(b,c.pc==0x416c ? 0x20f8 : 0x20f9,c.a)) return THERON_STAGE2_ENTRY_INVALID;
            c.pc+=2; n=4; break;
        case 0x4172:
            if (!push(b,&c,0x41) || !push(b,&c,0x74)) return THERON_STAGE2_ENTRY_INVALID;
            c.pc=0xe054; n=7; break;
        case 0x4175: c.p|=1u; ++c.pc; n=2; break; /* SEC */
        case 0x4176: c.sp=(uint8_t)(c.sp+2u); c.pc=0x40e6; n=7; break;
        case 0x4177: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x4178: c.sp=(uint8_t)(c.sp+2u); c.pc=0x40e6; n=7; break;
        default: return THERON_STAGE2_ENTRY_INVALID;
        }
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_ENTRY_STEP;
}

bool theron_v1_cold_stage2_entry_resume(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1ColdCpu *returned)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x80 || b->mpr[7]!=0 || !cpu || !returned || (cpu->pc!=0xe04eu && cpu->pc!=0xe054u) ||
        returned->pc!=(cpu->pc==0xe04eu ? 0x4166u : 0x4175u) || returned->sp!=(uint8_t)(cpu->sp+2u) ||
        (returned->p&0x28u) || !frame(b,cpu->sp,0,cpu->pc==0xe04eu ? 0x65 : 0x74,0x41) ||
        !frame(b,returned->sp,0,0xe5,0x40) || !frame(b,returned->sp,2,0x4f,0x40))
        return false;
    *cpu=*returned;
    return true;
}
