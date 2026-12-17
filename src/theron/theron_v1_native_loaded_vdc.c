#include "theron_v1_native_loaded_vdc.h"
#include <string.h>

static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
TheronV1LoadedEntryResult theron_v1_native_loaded_vdc_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[3]!=0x81 || b->mpr[4]!=0x84)
        return THERON_LOADED_ENTRY_INVALID;
#define REQ(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    uint8_t lo,hi,v;
    REQ(rd(b,0x8012,&v) && v==0x20 && rd(b,0x8013,&lo) && rd(b,0x8014,&hi));
    uint16_t entry=(uint16_t)(lo|((unsigned)hi<<8));
    REQ(entry==0x83ed || entry==0x83b8);
    uint16_t table=(uint16_t)(entry+0x20u);
    uint8_t code[]={0xa9,4,0x8d,0,4,0x82,0xbd,0,0,0x8d,0,0,0xe8,
        0xbd,0,0,0x8d,2,0,0xe8,0xbd,0,0,0x8d,3,0,0xe8,0xe0,0x24,0x90,0xe7,0x60};
    code[7]=code[14]=code[21]=(uint8_t)table;
    code[8]=code[15]=code[22]=(uint8_t)(table>>8);
    for (unsigned i=0;i<sizeof code;i++) {
        REQ(rd(b,(uint16_t)(entry+i),&v) && v==code[i]);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    if (c.pc==0x8012) {
        REQ(wr(b,(uint16_t)(0x2100u|c.sp),0x80)); --c.sp;
        REQ(wr(b,(uint16_t)(0x2100u|c.sp),0x14)); --c.sp;
        c.pc=entry; n=7;
    } else {
        REQ(c.pc>=entry && c.pc<=entry+31u);
        REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) && lo==0x14 && hi==0x80);
        unsigned off=(unsigned)c.pc-entry;
        switch (off) {
        case 0: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
        case 2: REQ(wr(b,0x0400,c.a)); c.pc+=3; n=5; break;
        case 5: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
        case 6: case 13: case 20:
            REQ(c.x<0x24 && rd(b,(uint16_t)(table+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 9: case 16: case 23:
            REQ(wr(b,off==9 ? 0u : off==16 ? 2u : 3u,c.a));
            c.pc+=3; n=5; break;
        case 12: case 19: case 26: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 27:
            c.p=(uint8_t)((c.p&~1u)|(c.x>=0x24 ? 1u : 0u));
            nz(&c,(uint8_t)(c.x-0x24)); c.pc+=2; n=2; break;
        case 29:
            if (!(c.p&1u)) { c.pc=(uint16_t)(entry+6u); n=4; }
            else { c.pc+=2; n=2; }
            break;
        case 31:
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x8015; n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    }
#undef REQ
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

TheronV1LoadedEntryResult theron_v1_native_loaded_video_bank_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define REQ(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    static const uint8_t call[]={0x20,0x54,0x80};
    static const uint8_t code[]={0x18,0xa9,2,0x6d,0xf5,0xff,0x53,4,
        0x44,8,0x18,0x62,0x6d,0xf5,0xff,0x53,4,0x60};
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof call;i++) REQ(rd(b,(uint16_t)(0x8015u+i),&v) && v==call[i]);
    for (unsigned i=0;i<sizeof code;i++) REQ(rd(b,(uint16_t)(0x8054u+i),&v) && v==code[i]);
    /* System Card 3's $FFF5 bank byte is pinned to $80 by the boot ABI. */
    if (b->storage.system_rom) REQ(rd(b,0xfff5,&v) && v==0x80);
    TheronV1ColdCpu c=*cpu;
    bool restoring=c.pc>=0x805c && c.pc<=0x8063;
    REQ(b->mpr[2]==(restoring ? 0x82u : 0x80u));
    if (c.pc!=0x8015)
        REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) && lo==0x17 && hi==0x80);
    unsigned n=0;
    TheronV1LoadedEntryResult result=THERON_LOADED_ENTRY_STEP;
    switch (c.pc) {
    case 0x8015:
        REQ(wr(b,(uint16_t)(0x2100u|c.sp),0x80)); --c.sp;
        REQ(wr(b,(uint16_t)(0x2100u|c.sp),0x17)); --c.sp;
        c.pc=0x8054; n=7; break;
    case 0x8054: case 0x805e: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x8055: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x805f: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x8057: case 0x8060: {
        unsigned sum=c.a+0x80u+(c.p&1u); uint8_t r=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(c.a^0x80u)&(c.a^r)&0x80u) ? 0x40u : 0u));
        c.a=r; nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0x805a: case 0x8063:
        REQ(c.a==(c.pc==0x805a ? 0x82u : 0x80u) &&
            theron_v1_scene_cold_bus_set_mpr(b,2,c.a));
        c.pc+=2; n=5; break;
    case 0x805c:
        REQ(wr(b,(uint16_t)(0x2100u|c.sp),0x80)); --c.sp;
        REQ(wr(b,(uint16_t)(0x2100u|c.sp),0x5d)); --c.sp;
        c.pc=0x8066; n=8; result=THERON_LOADED_ENTRY_CALL; break;
    case 0x8065:
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x8018; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef REQ
    *cpu=c; *cycles=n; return result;
}
