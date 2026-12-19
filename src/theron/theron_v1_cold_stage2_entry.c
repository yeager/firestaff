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
/* $40E9 calls System Card $E069 ($E267). The firmware path is
 * source-locked separately. Each step retains the actual live shadows,
 * stack and VDC bus effects. $40EE remains the next game-call boundary. */
static bool geometry_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,uint8_t lo,uint8_t hi)
{ return frame(b,sp,off,lo,hi); }
static void geometry_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool geometry_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static TheronStage2EntryResult geometry_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool loaded,bool reset)
{
    static const uint8_t caller[]={0xa9,0x01,0x20,0x69,0xe0,0x20,0xcd,0x44,0x20,0x7c,0x44};
    uint8_t v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_STAGE2_ENTRY_INVALID;
    if (reset) {
        static const uint8_t caller_reset[]={0x62,0x20,0x69,0xe0};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a || b->mpr[6]!=0x6b)
            return THERON_STAGE2_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof caller_reset;i++)
            if (!rd(b,(uint16_t)(0x4066u+i),&v) || v!=caller_reset[i])
                return THERON_STAGE2_ENTRY_INVALID;
        if (cpu->pc==0xe069 || (cpu->pc>=0xe267 && cpu->pc<=0xe291)) {
            if (!frame(b,cpu->sp,0,0x69,0x40)) return THERON_STAGE2_ENTRY_INVALID;
        } else if (cpu->sp!=0xff) return THERON_STAGE2_ENTRY_INVALID;
        const uint8_t *rom=b->storage.system_rom;
        static const uint8_t vector[]={0x4c,0x67,0xe2};
        static const uint8_t entry[]={
            0x29,0x07,0x0a,0x0a,0x0a,0x0a,0xa8,0xa9,0x8f,0x80,0x05,
            0x29,0x8f,0xa8,0xa9,0x70,0x2d,0x42,0x22,0x8d,0x42,0x22,
            0x98,0x0d,0x42,0x22,0x8d,0x42,0x22,0xa9,0x09,0x85,0xf7,
            0x8d,0x00,0x00,0xad,0x42,0x22,0x8d,0x02,0x00,0x60};
        if (rom && (memcmp(rom+0x69,vector,sizeof vector) ||
            memcmp(rom+0x267,entry,sizeof entry))) return THERON_STAGE2_ENTRY_INVALID;
    } else if (loaded) {
        static const uint8_t call[]={0x20,0x0b,0x81};
        static const uint8_t body[]={0xa9,1,0x20,0x69,0xe0,0x60};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_STAGE2_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof call;i++)
            if (!rd(b,(uint16_t)(0x801bu+i),&v) || v!=call[i])
                return THERON_STAGE2_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof body;i++)
            if (!rd(b,(uint16_t)(0x810bu+i),&v) || v!=body[i])
                return THERON_STAGE2_ENTRY_INVALID;
        if (cpu->pc==0x801b) {
            if (!frame(b,cpu->sp,0,0x13,0x40)) return THERON_STAGE2_ENTRY_INVALID;
        } else {
            unsigned off=(cpu->pc==0x810b || cpu->pc==0x810d || cpu->pc==0x8110) ? 0u : 2u;
            if ((off && !frame(b,cpu->sp,0,0x0f,0x81)) ||
                !frame(b,cpu->sp,off,0x1d,0x80) ||
                !frame(b,cpu->sp,off+2u,0x13,0x40)) return THERON_STAGE2_ENTRY_INVALID;
        }
    } else {
        for (unsigned i=0;i<sizeof caller;i++)
            if (!rd(b,(uint16_t)(0x40e9u+i),&v) || v!=caller[i])
                return THERON_STAGE2_ENTRY_INVALID;
        bool game=cpu->pc==0x40e9 || cpu->pc==0x40eb || cpu->pc==0x40ee;
        if (game ? !geometry_frame(b,cpu->sp,0,0x4f,0x40) :
            (!geometry_frame(b,cpu->sp,0,0xed,0x40) ||
             !geometry_frame(b,cpu->sp,2,0x4f,0x40)))
            return THERON_STAGE2_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x4066: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x4067:
        if (c.a!=0 || !geometry_push(b,&c,0x40) || !geometry_push(b,&c,0x69))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0xe069; n=7; break;
    case 0x801b:
        if (!geometry_push(b,&c,0x80) || !geometry_push(b,&c,0x1d))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0x810b; n=7; break;
    case 0x810b: c.a=1; geometry_nz(&c,c.a); c.pc=0x810d; n=2; break;
    case 0x810d:
        if (c.a!=1 || !geometry_push(b,&c,0x81) || !geometry_push(b,&c,0x0f))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0xe069; n=7; break;
    case 0x8110: {
        uint8_t lo,hi;
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0x1d || hi!=0x80) return THERON_STAGE2_ENTRY_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x801e; n=7; break;
    }
    case 0x40e9: c.a=1; geometry_nz(&c,c.a); c.pc=0x40eb; n=2; break;
    case 0x40eb:
        if (c.a!=1 || !geometry_push(b,&c,0x40) || !geometry_push(b,&c,0xed))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0xe069; n=7; break;
    case 0xe069: c.pc=0xe267; n=4; break;
    case 0xe267:
        if (c.a!=(reset ? 0 : 1)) return THERON_STAGE2_ENTRY_INVALID;
        c.a&=7u; geometry_nz(&c,c.a); c.pc=0xe269; n=2; break;
    case 0xe269: case 0xe26a: case 0xe26b: case 0xe26c:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        geometry_nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe26d: c.y=c.a; geometry_nz(&c,c.y); ++c.pc; n=2; break;
    case 0xe26e: c.a=0x8f; geometry_nz(&c,c.a); c.pc=0xe270; n=2; break;
    case 0xe270: c.pc=0xe277; n=4; break; /* BRA */
    case 0xe277:
        if (!rd(b,0x2242,&v)) return THERON_STAGE2_ENTRY_INVALID;
        c.a&=v; geometry_nz(&c,c.a); c.pc=0xe27a; n=5; break;
    case 0xe27a: case 0xe281:
        if (!wr(b,0x2242,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc=c.pc==0xe27a ? 0xe27d : 0xe284; n=5; break;
    case 0xe27d: c.a=c.y; geometry_nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe27e:
        if (!rd(b,0x2242,&v)) return THERON_STAGE2_ENTRY_INVALID;
        c.a|=v; geometry_nz(&c,c.a); c.pc=0xe281; n=5; break;
    case 0xe284: c.a=9; geometry_nz(&c,c.a); c.pc=0xe286; n=2; break;
    case 0xe286:
        if (!wr(b,0x20f7,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0xe288; n=4; break;
    case 0xe288:
        if (!wr(b,0,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0xe28b; n=6; break;
    case 0xe28b:
        if (!rd(b,0x2242,&c.a)) return THERON_STAGE2_ENTRY_INVALID;
        geometry_nz(&c,c.a); c.pc=0xe28e; n=5; break;
    case 0xe28e:
        if (!wr(b,2,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0xe291; n=6; break;
    case 0xe291:
        c.sp=(uint8_t)(c.sp+2u); c.pc=reset ? 0x406a : loaded ? 0x8110 : 0x40ee; n=7; break;
    case 0x40ee:
        if (!geometry_push(b,&c,0x40) || !geometry_push(b,&c,0xf0))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0x44cd; n=7; break;
    default: return THERON_STAGE2_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_ENTRY_STEP;
}

TheronStage2EntryResult theron_v1_cold_stage2_loaded_geometry_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cpu || (cpu->pc!=0x801b && cpu->pc!=0x810b && cpu->pc!=0x810d &&
        cpu->pc!=0x8110 && cpu->pc!=0xe069 &&
        (cpu->pc<0xe267 || cpu->pc>0xe291)))
        return THERON_STAGE2_ENTRY_INVALID;
    return geometry_step(b,cpu,cycles,true,false);
}

TheronStage2EntryResult theron_v1_cold_stage2_reset_geometry_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cpu || (cpu->pc!=0x4066 && cpu->pc!=0x4067 && cpu->pc!=0xe069 &&
        (cpu->pc<0xe267 || cpu->pc>0xe291))) return THERON_STAGE2_ENTRY_INVALID;
    return geometry_step(b,cpu,cycles,false,true);
}

/* $447C writes four VCE entries through the live palette ports.
 * $40F4 is the next source call boundary. */
static TheronStage2EntryResult palette_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,0xcc,0x8d,0x02,0x04,0xa9,0x00,0x8d,0x03,0x04,0xa9,0x00,0x8d,0x04,0x04,0xa9,0x00,0x8d,0x05,0x04,0xa9,0xcf,0x8d,0x02,0x04,0xa9,0x00,0x8d,0x03,0x04,0xa9,0xff,0x8d,0x04,0x04,0xa9,0x01,0x8d,0x05,0x04,0xa9,0xdc,0x8d,0x02,0x04,0xa9,0x00,0x8d,0x03,0x04,0xa9,0x07,0x8d,0x04,0x04,0xa9,0x00,0x8d,0x05,0x04,0xa9,0xdf,0x8d,0x02,0x04,0xa9,0x00,0x8d,0x03,0x04,0xa9,0xff,0x8d,0x04,0x04,0xa9,0x01,0x8d,0x05,0x04,0x60};
    static const uint8_t caller[]={0x20,0x7c,0x44,0x20,0x38,0x44};
    uint8_t v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x40f1u+i),&v) || v!=caller[i])
            return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x447cu+i),&v) || v!=code[i])
            return THERON_STAGE2_ENTRY_INVALID;
    if (cpu->pc==0x40f4) {
        if (!frame(b,cpu->sp,0,0x4f,0x40)) return THERON_STAGE2_ENTRY_INVALID;
        *cycles=0; return THERON_STAGE2_ENTRY_BOUNDARY;
    }
    if (!frame(b,cpu->sp,0,0xf3,0x40) || !frame(b,cpu->sp,2,0x4f,0x40) ||
        cpu->pc<0x447c || cpu->pc>0x44cc) return THERON_STAGE2_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off=c.pc-0x447c, n;
    if (off==sizeof code-1u) {
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x40f4; n=7;
    } else if (off%5u==0) {
        c.a=code[off+1u]; geometry_nz(&c,c.a); c.pc+=2; n=2;
    } else if (off%5u==2) {
        uint16_t address=(uint16_t)(code[off+1u]|((uint16_t)code[off+2u]<<8));
        if (!wr(b,address,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=3; n=5;
    } else return THERON_STAGE2_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_STAGE2_ENTRY_STEP;
}

/* $44CD clears VRAM and initializes the first BAT words. The two
 * ST1/ST2/DEX/BNE loops are grouped per word. IRQs are masked during
 * the writes; the caller owns clock advancement and scanout. */
static TheronStage2EntryResult clear_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x78,0x03,0x05,0xa5,0xf3,0x29,0x3f,0x85,0xf3,0x8d,0x02,0x00,0x03,0x00,0x13,0x00,0x23,0x00,0x03,0x02,0xa2,0x00,0xa0,0x80,0x13,0x00,0x23,0x00,0xca,0xd0,0xf9,0x88,0xd0,0xf6,0x03,0x00,0x13,0x00,0x23,0x00,0x03,0x02,0xa2,0x00,0xa0,0x08,0x13,0x00,0x23,0x01,0xca,0xd0,0xf9,0x88,0xd0,0xf6,0x03,0x05,0xa5,0xf3,0x09,0x80,0x85,0xf3,0x8d,0x02,0x00,0x58,0x60};
    static const uint8_t caller[]={0x20,0xcd,0x44,0x20,0x7c,0x44};
    uint8_t v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x40eeu+i),&v) || v!=caller[i])
            return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x44cdu+i),&v) || v!=code[i])
            return THERON_STAGE2_ENTRY_INVALID;
    if (cpu->pc==0x40f1) {
        if (!frame(b,cpu->sp,0,0x4f,0x40)) return THERON_STAGE2_ENTRY_INVALID;
        TheronV1ColdCpu c=*cpu;
        if (!geometry_push(b,&c,0x40) || !geometry_push(b,&c,0xf3))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0x447c; *cpu=c; *cycles=7; return THERON_STAGE2_ENTRY_STEP;
    }
    if (!frame(b,cpu->sp,0,0xf0,0x40) || !frame(b,cpu->sp,2,0x4f,0x40))
        return THERON_STAGE2_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x44cd: c.p|=4u; ++c.pc; n=2; break; /* SEI */
    case 0x44ce: case 0x44d9: case 0x44df: case 0x44ef: case 0x44f5: case 0x4505: {
        uint8_t reg=c.pc==0x44ce || c.pc==0x4505 ? 5 :
            c.pc==0x44df || c.pc==0x44f5 ? 2 : 0;
        if (!wr(b,0,reg)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    }
    case 0x44d0: case 0x4507:
        if (!rd(b,0x20f3,&c.a)) return THERON_STAGE2_ENTRY_INVALID;
        geometry_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x44d2: c.a&=0x3f; geometry_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4509: c.a|=0x80; geometry_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x44d4: case 0x450b:
        if (!wr(b,0x20f3,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x44d6: case 0x450d:
        if (!wr(b,2,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x44db: case 0x44dd: case 0x44f1: case 0x44f3:
        if (!wr(b,(c.pc==0x44db || c.pc==0x44f1) ? 2 : 3,0))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x44e1: case 0x44f7: c.x=0; geometry_nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x44e3: case 0x44f9:
        c.y=c.pc==0x44e3 ? 0x80 : 8;
        geometry_nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x44e5: case 0x44fb: {
        bool bat=c.pc==0x44fb;
        /* ST1 #$00, ST2 #$00/#$01, DEX, BNE. */
        if (!wr(b,2,0) || !wr(b,3,bat ? 1 : 0)) return THERON_STAGE2_ENTRY_INVALID;
        --c.x; geometry_nz(&c,c.x);
        c.pc=c.x ? c.pc : bat ? 0x4502 : 0x44ec;
        n=c.x ? 14 : 12; break;
    }
    case 0x44ec: case 0x4502: --c.y; geometry_nz(&c,c.y); ++c.pc; n=2; break;
    case 0x44ed: case 0x4503: {
        bool bat=c.pc==0x4503;
        c.pc=c.y ? (bat ? 0x44fb : 0x44e5) : (bat ? 0x4505 : 0x44ef);
        n=c.y ? 4 : 2; break;
    }
    case 0x4510: c.p&=(uint8_t)~4u; ++c.pc; n=2; break; /* CLI */
    case 0x4511: c.sp=(uint8_t)(c.sp+2u); c.pc=0x40f1; n=7; break;
    default: return THERON_STAGE2_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_ENTRY_STEP;
}

TheronStage2EntryResult theron_v1_cold_stage2_entry_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (cpu && ((cpu->pc>=0x447c && cpu->pc<=0x44cc) || cpu->pc==0x40f4))
        return palette_step(b,cpu,cycles);
    if (cpu && ((cpu->pc>=0x44cd && cpu->pc<=0x4511) || cpu->pc==0x40f1))
        return clear_step(b,cpu,cycles);
    if (cpu && (cpu->pc==0x40e9 || cpu->pc==0x40eb || cpu->pc==0x40ee ||
        cpu->pc==0xe069 || (cpu->pc>=0xe267 && cpu->pc<=0xe291)))
        return geometry_step(b,cpu,cycles,false,false);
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
