#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_syscard_cd_context.h"

/* A completed stage record scan can leave the four CD windows mapped. */
static bool stage_record_windows(const TheronV1SceneColdMappedBus *b)
{
    return b && b->mpr[3]>=0x68 && b->mpr[3]<=0x84 && !(b->mpr[3]&3u) &&
        b->mpr[4]==b->mpr[3]+1u && b->mpr[5]==b->mpr[3]+2u &&
        b->mpr[6]==b->mpr[3]+3u;
}

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
    uint8_t lo,uint8_t hi)
{
    uint8_t l,h;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&l) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&h) && l==lo && h==hi;
}
/* $4446 is shared by the $4433 BSR and $45CA JSR callers. */
static bool stream_parent(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return frame(b,sp,off,0x34,0x44) || frame(b,sp,off,0xcc,0x45);
}
static bool jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint16_t ret,uint16_t target)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),(uint8_t)(ret>>8)) ||
        !wr(b,(uint16_t)(0x2100u|(uint8_t)(c->sp-1u)),(uint8_t)ret)) return false;
    c->sp=(uint8_t)(c->sp-2u); c->pc=target; return true;
}
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t zp,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2000u|zp),&lo) &&
        rd(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)),&hi) &&
        rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+y),v);
}

bool theron_v1_native_boot_pointer_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x64,0x02,0x20,0x14,0x48};
    static const uint8_t code[]={
        0xa9,0xd3,0x85,0x00,0xa9,0x37,0x85,0x01,0x18,0xa0,0x01,
        0xa5,0x02,0x71,0x00,0x85,0x24,0xc8,0x62,0x71,0x00,0x85,0x23,
        0x62,0x72,0x00,0x85,0x22,0xa9,0x00,0x85,0x20,0xa9,0x28,
        0x85,0x21,0xa9,0x01,0x85,0x1e,0x85,0x25,0x20,0x3e,0x38};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[5]!=0x85 ||
        b->mpr[6]!=0x86 || b->mpr[7]!=0) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x40b7u+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4814u+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    if (c.pc==0x40b7 || c.pc==0x40b9) {
        if (!frame(b,c.sp,0,0x1d,0x40)) return false;
    } else if (c.pc<0x4814 || c.pc>0x483e ||
        !frame(b,c.sp,0,0xbb,0x40) || !frame(b,c.sp,2,0x1d,0x40)) return false;
    unsigned n;
    switch (c.pc) {
    case 0x40b7:
        if (!wr(b,0x2002,0)) return false;
        c.pc=0x40b9; n=4; break;
    case 0x40b9:
        if (!jsr(b,&c,0x40bb,0x4814)) return false;
        n=7; break;
    case 0x4814: case 0x4818: case 0x4830: case 0x4834: case 0x4838:
        c.a=c.pc==0x4814 ? 0xd3 : c.pc==0x4818 ? 0x37 :
            c.pc==0x4830 ? 0 : c.pc==0x4834 ? 0x28 : 1;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4816: case 0x481a: case 0x4823: case 0x4829: case 0x482e:
    case 0x4832: case 0x4836: case 0x483a: case 0x483c: {
        uint8_t zp=c.pc==0x4816 ? 0 : c.pc==0x481a ? 1 : c.pc==0x4823 ? 0x24 :
            c.pc==0x4829 ? 0x23 : c.pc==0x482e ? 0x22 : c.pc==0x4832 ? 0x20 :
            c.pc==0x4836 ? 0x21 : c.pc==0x483a ? 0x1e : 0x25;
        if (!wr(b,(uint16_t)(0x2000u|zp),c.a)) return false;
        c.pc+=2; n=4; break;
    }
    case 0x481c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x481d: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x481f:
        if (!rd(b,0x2002,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4821: case 0x4827: case 0x482c:
        if (!indirect(b,0,c.pc==0x482c ? 0 : c.y,&v)) return false;
        adc(&c,v); c.pc+=2; n=7; break;
    case 0x4825: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4826: case 0x482b: c.a=0; ++c.pc; n=2; break; /* CLA */
    case 0x483e:
        if (!jsr(b,&c,0x4840,0x383e)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Instruction signatures from the JP/US game path, including the game
 * loaded RAM trampoline. Operand bytes after a one-byte opcode are unused. */
typedef struct { uint16_t pc; uint8_t op,lo,hi; } BootInstruction;
static const BootInstruction boot_return_code[]={
    {0x3114,0xc6,0x5b,0x44},
    {0x3116,0x44,0x03,0x64},
    {0x3118,0x64,0x5b,0x60},
    {0x311a,0x60,0x8e,0x28},
    {0x311b,0x8e,0x28,0x31},
    {0x311e,0x8e,0x48,0x31},
    {0x3121,0x8c,0x29,0x31},
    {0x3124,0x8c,0x49,0x31},
    {0x3127,0x73,0xc1,0x4e},
    {0x312e,0xa8,0xad,0x7a},
    {0x312f,0xad,0x7a,0x30},
    {0x3132,0x48,0x43,0x04},
    {0x3133,0x43,0x04,0x48},
    {0x3135,0x48,0xa9,0x31},
    {0x3136,0xa9,0x31,0x48},
    {0x3138,0x48,0xa9,0x41},
    {0x3139,0xa9,0x41,0x48},
    {0x313b,0x48,0x98,0x0a},
    {0x313c,0x98,0x0a,0xaa},
    {0x313d,0x0a,0xaa,0x7c},
    {0x313e,0xaa,0x7c,0x56},
    {0x313f,0x7c,0x56,0x31},
    {0x3142,0x68,0x53,0x04},
    {0x3143,0x53,0x04,0x73},
    {0x3145,0x73,0x00,0x30},
    {0x314c,0x68,0xb0,0x02},
    {0x314d,0xb0,0x02,0x98},
    {0x314f,0x98,0x60,0x8d},
    {0x3150,0x60,0x8d,0x7a},
    {0x3151,0x8d,0x7a,0x30},
    {0x3154,0x98,0x60,0x00},
    {0x3155,0x60,0x00,0x00},
    {0x31fd,0xa9,0x7b,0x85},
    {0x31ff,0x85,0x00,0xa9},
    {0x3201,0xa9,0x30,0x85},
    {0x3203,0x85,0x01,0x60},
    {0x3205,0x60,0xa9,0xa3},
    {0x3206,0xa9,0xa3,0x85},
    {0x3208,0x85,0x00,0xa9},
    {0x320a,0xa9,0x30,0x85},
    {0x320c,0x85,0x01,0x60},
    {0x320e,0x60,0xa9,0x8f},
    {0x329b,0xac,0x00,0x30},
    {0x329e,0x20,0xfd,0x31},
    {0x32a1,0xb1,0x00,0xf0},
    {0x32a3,0xf0,0x36,0x8c},
    {0x32a5,0x8c,0x7a,0x30},
    {0x32a8,0x44,0x33,0xb1},
    {0x32aa,0xb1,0x00,0x18},
    {0x32ac,0x18,0x6d,0x08},
    {0x32ad,0x6d,0x08,0x30},
    {0x32b0,0x53,0x08,0xc8},
    {0x32b2,0xc8,0xb1,0x00},
    {0x32b3,0xb1,0x00,0xc9},
    {0x32b5,0xc9,0xff,0xf0},
    {0x32b7,0xf0,0x20,0x18},
    {0x32b9,0x18,0x6d,0x08},
    {0x32ba,0x6d,0x08,0x30},
    {0x32bd,0x53,0x10,0xc8},
    {0x32bf,0xc8,0xb1,0x00},
    {0x32c0,0xb1,0x00,0xc9},
    {0x32c2,0xc9,0xff,0xf0},
    {0x32c4,0xf0,0x13,0x18},
    {0x32c6,0x18,0x6d,0x08},
    {0x32c7,0x6d,0x08,0x30},
    {0x32ca,0x53,0x20,0xc8},
    {0x32cc,0xc8,0xb1,0x00},
    {0x32cd,0xb1,0x00,0xc9},
    {0x32cf,0xc9,0xff,0xf0},
    {0x32d1,0xf0,0x06,0x18},
    {0x32d3,0x18,0x6d,0x08},
    {0x32d4,0x6d,0x08,0x30},
    {0x32d7,0x53,0x40,0x18},
    {0x32d9,0x18,0x60,0x38},
    {0x32da,0x60,0x38,0x60},
    {0x32db,0x38,0x60,0x00},
    {0x32dc,0x60,0x00,0x00},
    {0x32dd,0x20,0x06,0x32},
    {0x32e0,0xad,0x7a,0x30},
    {0x32e3,0x0a,0x0a,0xa8},
    {0x32e4,0x0a,0xa8,0x60},
    {0x32e5,0xa8,0x60,0x44},
    {0x32e6,0x60,0x44,0xb2},
    {0x32e7,0x44,0xb2,0xb0},
    {0x32e9,0xb0,0xf0,0x00},
    {0x32eb,0xad,0x01,0x30},
    {0x32ee,0x8d,0xcc,0x37},
    {0x32f1,0x20,0xd8,0x37},
    {0x32f4,0x44,0x0a,0x90},
    {0x32f6,0x90,0xe3,0x20},
    {0x32f8,0x20,0x3e,0x38},
    {0x32fb,0x20,0x92,0x36},
    {0x32fe,0x18,0x00,0x00},
    {0x32ff,0x60,0x00,0x00},
    {0x3300,0x18,0x00,0x00},
    {0x3301,0xad,0x02,0x30},
    {0x3304,0x85,0x20,0x00},
    {0x3306,0x6d,0xd0,0x37},
    {0x3309,0x85,0x02,0x00},
    {0x330b,0xad,0x03,0x30},
    {0x330e,0x85,0x21,0x00},
    {0x3310,0x6d,0xd1,0x37},
    {0x3313,0x85,0x03,0x00},
    {0x3315,0x44,0xc6,0x00},
    {0x3317,0xa9,0x00,0x00},
    {0x3319,0x85,0x04,0x00},
    {0x331b,0xa9,0x60,0x00},
    {0x331d,0x85,0x05,0x00},
    {0x331f,0xa2,0x04,0x00},
    {0x3321,0xca,0x00,0x00},
    {0x3322,0x30,0x10,0x00},
    {0x3324,0xb1,0x00,0x00},
    {0x3326,0xc8,0x00,0x00},
    {0x3327,0xc9,0xff,0x00},
    {0x3329,0xf0,0x09,0x00},
    {0x332b,0x18,0x00,0x00},
    {0x332c,0xa5,0x05,0x00},
    {0x332e,0x69,0x20,0x00},
    {0x3330,0x85,0x05,0x00},
    {0x3332,0x80,0xed,0x00},
    {0x3334,0xa5,0x05,0x00},
    {0x3336,0xc5,0x03,0x00},
    {0x3338,0x90,0x06,0x00},
    {0x333a,0xd0,0x04,0x00},
    {0x333c,0xa5,0x04,0x00},
    {0x333e,0xc5,0x02,0x00},
    {0x3340,0x60,0x00,0x00},
    {0x3341,0x38,0x00,0x00},
    {0x3342,0x60,0x00,0x00},
    /* $32FB calls the RAM register restore after the transfer. */
    /* Empty stage list returns carry set to the indexed dispatcher. */
    {0x3516,0x38,0x60,0x00},
    {0x3517,0x60,0x00,0x00},
    {0x3692,0xad,0xd0,0x37},
    {0x3695,0x8d,0x06,0x30},
    {0x3698,0xad,0xd1,0x37},
    {0x369b,0x8d,0x07,0x30},
    {0x369e,0x60,0x00,0x00},
    /* $369F is the indexed stage $08 entry. */
    {0x369f,0xad,0x01,0x30},
    {0x36a2,0x8d,0xcc,0x37},
    {0x36a5,0x20,0xd8,0x37},
    {0x36a8,0x20,0x87,0x3a},
    {0x36ab,0xb0,0x1e,0x00},
    {0x36ad,0xad,0x0c,0x30},
    {0x36b0,0x85,0x20,0x00},
    {0x36b2,0xad,0x0d,0x30},
    {0x36b5,0x85,0x21,0x00},
    {0x36b7,0x64,0x25,0x00},
    /* The indexed stage uploads its descriptor through AD_TRANS. */
    {0x36b9,0x20,0x48,0x38},
    {0x36bc,0x20,0x33,0xe0},
    {0x36bf,0xc9,0x00,0x00},
    {0x36c1,0xd0,0xf6,0x00},
    {0x36c3,0x20,0x76,0x38},
    {0x36c6,0x20,0x92,0x36},
    {0x36c9,0x18,0x00,0x00},
    {0x36ca,0x60,0x00,0x00},
    {0x36cb,0x60,0x00,0x00},
    {0x36cc,0xad,0x01,0x30},
    {0x36cf,0x8d,0xcc,0x37},
    {0x36d2,0x20,0xd8,0x37},
    {0x36d5,0xa9,0xfe,0x85},
    {0x36d7,0x85,0x25,0xad},
    {0x36d9,0xad,0x02,0x30},
    {0x36dc,0x85,0x20,0xad},
    {0x36de,0xad,0x03,0x30},
    {0x36e1,0x85,0x21,0xad},
    {0x36e3,0xad,0xd0,0x37},
    {0x36e6,0x85,0x1e,0x8d},
    {0x36e8,0x8d,0x06,0x30},
    {0x36eb,0xad,0xd1,0x37},
    {0x36ee,0x85,0x1f,0x8d},
    {0x36f0,0x8d,0x07,0x30},
    {0x36f3,0xc6,0x5a,0x20},
    {0x36f5,0x20,0x3e,0x38},
    {0x36f8,0x64,0x5a,0x18},
    {0x36fa,0x18,0x60,0x00},
    {0x36fb,0x60,0x00,0x00},
    /* $3A87 returns the quotient test and adjusted bank in carry/A. */
    /* $3876 initializes the live $300B record cursor before $3879. */
    {0x3876,0x20,0x1a,0x3a},
    {0x3a1a,0xa9,0x0b,0x00},
    {0x3a1c,0x85,0x00,0x00},
    {0x3a1e,0xa9,0x30,0x00},
    {0x3a20,0x85,0x01,0x00},
    {0x3a22,0x60,0x00,0x00},
    {0x3a87,0x64,0x01,0x00},
    {0x3a89,0xa5,0x1e,0x00},
    {0x3a8b,0xa2,0x05,0x00},
    {0x3a8d,0x4a,0x00,0x00},
    {0x3a8e,0x66,0x01,0x00},
    {0x3a90,0xca,0x00,0x00},
    {0x3a91,0xd0,0xfa,0x00},
    {0x3a93,0xc9,0x00,0x00},
    {0x3a95,0xd0,0x07,0x00},
    {0x3a97,0x18,0x00,0x00},
    {0x3a98,0xad,0x0d,0x30},
    {0x3a9b,0x65,0x01,0x00},
    {0x3a9d,0x60,0x00,0x00},
    {0x3a9e,0x38,0x00,0x00},
    {0x3a9f,0x60,0x00,0x00},
    {0x40bc,0x9c,0xc1,0x4e},
    {0x40bf,0xa9,0x02,0x20},
    {0x40c1,0x20,0x5e,0x4f},
    {0x40c4,0xa9,0x00,0x85},
    {0x40c6,0x85,0x1c,0xa9},
    {0x40c8,0xa9,0x60,0x85},
    {0x40ca,0x85,0x1d,0x20},
    {0x40cc,0x20,0xf7,0x4a},
    /* $44BD selects a far service using the live stage stream. */
    {0x44bd,0xc8,0,0},
    {0x44be,0xb1,0x1c,0},
    {0x44c0,0xd0,0x07,0},
    {0x44c2,0xa9,0x10,0},
    {0x44c4,0x20,0xb7,0x3a},
    {0x44c7,0x80,0x1b,0},
    {0x44c9,0xc9,0x01,0},
    {0x44cb,0xd0,0x07,0},
    {0x44cd,0xa9,0x11,0},
    {0x44cf,0x20,0xb7,0x3a},
    {0x44d2,0x80,0x10,0},
    {0x44d4,0xc9,0x02,0},
    {0x44d6,0xd0,0x07,0},
    {0x44d8,0xa9,0x12,0},
    {0x44da,0x20,0xb7,0x3a},
    {0x44dd,0x80,0x05,0},
    {0x44df,0xa9,0x16,0},
    {0x44e1,0x20,0xb7,0x3a},
    {0x44e4,0x4c,0xf5,0x40},
    {0x4841,0x60,0xc8,0xb1},
    {0x4af7,0x18,0xad,0xf5},
    {0x4af8,0xad,0xf5,0xff},
    {0x4afb,0x69,0x01,0x53},
    {0x4afd,0x53,0x08,0x60},
    {0x4aff,0x60,0xad,0x09},
    /* Authenticated JP/US $4BB0 scroll service. */
    {0x4bb0,0xad,0x11,0x4c},
    {0x4bb3,0xf0,0x57,0x00},
    {0x4bb5,0xad,0x10,0x4c},
    {0x4bb8,0x3a,0x00,0x00},
    {0x4bb9,0x8d,0x10,0x4c},
    {0x4bbc,0xd0,0x4e,0x00},
    {0x4bbe,0xad,0x0f,0x4c},
    {0x4bc1,0x8d,0x10,0x4c},
    {0x4bc4,0xa0,0x69,0x00},
    {0x4bc6,0xad,0x0d,0x4c},
    {0x4bc9,0xf0,0x1c,0x00},
    {0x4bcb,0x49,0xff,0x00},
    {0x4bcd,0x1a,0x00,0x00},
    {0x4bce,0x8d,0x0d,0x4c},
    {0x4bd1,0x10,0x02,0x00},
    {0x4bd3,0xa0,0xe9,0x00},
    {0x4bd5,0x8c,0xe2,0x4b},
    {0x4bd8,0x18,0x00,0x00},
    {0x4bd9,0x6d,0x0c,0x22},
    {0x4bdc,0x8d,0x0c,0x22},
    {0x4bdf,0xad,0x0d,0x22},
    {0x4be2,0x69,0x00,0x00},
    {0x4be4,0x8d,0x0d,0x22},
    {0x4be7,0xa0,0x69,0x00},
    {0x4be9,0xf0,0x1f,0x00},
    {0x4beb,0xad,0x0e,0x4c},
    {0x4bee,0x49,0xff,0x00},
    {0x4bf0,0x1a,0x00,0x00},
    {0x4bf1,0x8d,0x0e,0x4c},
    {0x4bf4,0x10,0x02,0x00},
    {0x4bf6,0xa0,0xe9,0x00},
    {0x4bf8,0x8c,0x05,0x4c},
    {0x4bfb,0x18,0x00,0x00},
    {0x4bfc,0x6d,0x10,0x22},
    {0x4bff,0x8d,0x10,0x22},
    {0x4c02,0xad,0x11,0x22},
    {0x4c05,0x69,0x00,0x00},
    {0x4c07,0x8d,0x11,0x22},
    {0x4c0a,0xa9,0x01,0x00},
    {0x4c0c,0x60,0x00,0x00},
    /* $4EF4 prepares the selected stream for the RAM transfer. */
    {0x4ef4,0xc6,0x5b,0x00},
    {0x4ef6,0xad,0xc2,0x4e},
    {0x4ef9,0x8d,0xcc,0x37},
    {0x4efc,0xad,0xc7,0x4e},
    {0x4eff,0x8d,0xd0,0x37},
    {0x4f02,0xad,0xc8,0x4e},
    {0x4f05,0x8d,0xd1,0x37},
    {0x4f08,0x20,0x31,0x4f},
    {0x4f0b,0x20,0x79,0x38},
    {0x4f0e,0x64,0x5b,0x00},
    {0x4f10,0x60,0x00,0x00},
    {0x4f5e,0xa2,0xc1,0xa0},
    {0x4f60,0xa0,0x4e,0x20},
    {0x4f62,0x20,0x14,0x31},
    {0x4f65,0x60,0x48,0xda},
};
/* Keep boot_return_code ordered by PC. This lookup runs for every
 * instruction, including instructions owned by other native handlers. */
static const BootInstruction *boot_return_find(uint16_t pc)
{
    size_t lo=0, hi=sizeof boot_return_code/sizeof boot_return_code[0];
    if (pc<boot_return_code[0].pc || pc>boot_return_code[hi-1].pc) return NULL;
    while (lo<hi) {
        size_t mid=lo+(hi-lo)/2u;
        uint16_t key=boot_return_code[mid].pc;
        if (pc==key) return &boot_return_code[mid];
        if (pc<key) hi=mid;
        else lo=mid+1u;
    }
    return NULL;
}
bool theron_v1_native_boot_return_owns(uint16_t pc)
{
    return boot_return_find(pc)!=NULL;
}
static unsigned boot_length(uint8_t op)
{
    switch(op) {
    case 0x9c: case 0x20: case 0x8e: case 0x8c: case 0xad:
    case 0x7c: case 0x6d: case 0xac: case 0x8d: case 0x4c: return 3;
    case 0x73: return 7;
    case 0xc6: case 0x44: case 0x64: case 0x43: case 0x53:
    case 0xa9: case 0xa2: case 0xa0: case 0x85: case 0xb1:
    case 0xf0: case 0xc9: case 0xb0: case 0x69: case 0xe9:
    case 0x49: case 0xd0: case 0x10: case 0x30: case 0x80:
    case 0x90: case 0xa5: case 0xc5: case 0x65: case 0x66: return 2;
    default: return 1;
    }
}
static bool boot_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool boot_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v);
}
static bool boot_return(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint16_t expected)
{
    uint8_t lo,hi;
    if (!boot_pop(b,c,&lo) || !boot_pop(b,c,&hi) ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=expected) return false;
    c->pc=(uint16_t)(expected+1u); return true;
}
static bool boot_call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint16_t ret,uint16_t target)
{
    if (!boot_push(b,c,(uint8_t)(ret>>8)) || !boot_push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
static bool stage_zero_frame(TheronV1SceneColdMappedBus *,uint8_t,unsigned,uint8_t,uint8_t);
/* The two saved return words identify one of the stage callers. */
static bool stage_record_parent(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return (frame(b,sp,off,0x10,0x4c) && frame(b,sp,off+2u,0xb8,0x49)) ||
        (frame(b,sp,off,0x29,0x4c) && frame(b,sp,off+2u,0x18,0x4a));
}
/* $34FA calls $3300 under either record initializer. */
static bool stage_record_call_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t bank;
    return b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
        b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
        frame(b,sp,off,(uint8_t)ret,(uint8_t)(ret>>8)) && frame(b,sp,off+2u,0x41,0x31) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+5u)),&bank) && bank==0x80 &&
        frame(b,sp,off+6u,0x17,0x31) && frame(b,sp,off+8u,0x64,0x4f) &&
        stage_record_parent(b,sp,off+10u) &&
        frame(b,sp,off+14u,0xbc,0x42) && frame(b,sp,off+16u,0x9c,0x42) &&
        theron_v1_native_stage_root_frame(b,sp,off+14u);
}

/* $3629 is a distinct caller of $329B. Saved A is data, and the
 * surrounding stage frames identify this invocation through nested calls. */
static bool stage_bank_swap_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    uint8_t bank;
    return b->mpr[2]==0x80 && frame(b,sp,off,0x2b,0x36) &&
        frame(b,sp,off+3u,0x41,0x31) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+6u)),&bank) && bank==0x80 &&
        frame(b,sp,off+7u,0x17,0x31) && frame(b,sp,off+9u,0x64,0x4f) &&
        frame(b,sp,off+11u,0x38,0x4a) && frame(b,sp,off+13u,0xbc,0x42) &&
        frame(b,sp,off+15u,0x9c,0x42) &&
        theron_v1_native_stage_root_frame(b,sp,off+13u);
}

bool theron_v1_native_boot_return_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
#define BREQ(x) do { if (!(x)) return false; } while (0)
    BREQ(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && (b->mpr[2]==0x80 || b->mpr[2]==0x82) && b->mpr[7]==0);
    const BootInstruction *ins=boot_return_find(cpu->pc);
    BREQ(ins);
    if (cpu->pc>=0x369fu && cpu->pc<=0x36cbu) {
        BREQ(frame(b,cpu->sp,0,0x41,0x31) &&
            frame(b,cpu->sp,4,0x17,0x31) &&
            frame(b,cpu->sp,6,0x64,0x4f) &&
            frame(b,cpu->sp,8,0xb1,0x49) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,10));
    }
    if (cpu->pc==0x3876u || (cpu->pc>=0x3a1au && cpu->pc<=0x3a22u)) {
        unsigned off=cpu->pc==0x3876u ? 0u : 2u;
        BREQ((!off || frame(b,cpu->sp,0,0x78,0x38)) &&
            frame(b,cpu->sp,off,0xc5,0x36) &&
            frame(b,cpu->sp,off+2u,0x41,0x31) &&
            frame(b,cpu->sp,off+6u,0x17,0x31) &&
            frame(b,cpu->sp,off+8u,0x64,0x4f) &&
            frame(b,cpu->sp,off+10u,0xb1,0x49) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,off+12u));
    }
    if (cpu->pc>=0x3a87u && cpu->pc<=0x3a9fu) {
        BREQ(frame(b,cpu->sp,0,0xaa,0x36) &&
            frame(b,cpu->sp,2,0x41,0x31) &&
            frame(b,cpu->sp,6,0x17,0x31) &&
            frame(b,cpu->sp,8,0x64,0x4f) &&
            frame(b,cpu->sp,10,0xb1,0x49) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,12));
    }
    if (cpu->pc>=0x44bdu && cpu->pc<=0x44e4u) {
        BREQ(b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
            frame(b,cpu->sp,0,0xbc,0x42) &&
            frame(b,cpu->sp,2,0x9c,0x42) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,0));
    }
    /* $3678 maps the published cursor under the $3656 caller. */
    if (cpu->pc>=0x329bu && cpu->pc<=0x32dcu && frame(b,cpu->sp,0,0x7a,0x36)) {
        uint8_t bank;
        BREQ(b->mpr[2]==0x80 && frame(b,cpu->sp,2,0x41,0x31) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+5u)),&bank) && bank==0x80 &&
            frame(b,cpu->sp,6,0x17,0x31) && frame(b,cpu->sp,8,0x64,0x4f) &&
            frame(b,cpu->sp,10,0x38,0x4a) && frame(b,cpu->sp,12,0xbc,0x42) &&
            frame(b,cpu->sp,14,0x9c,0x42) && theron_v1_native_stage_root_frame(b,cpu->sp,12));
        static const uint16_t changed[]={0x32b2,0x32bf,0x32cc,0x32d9};
        for (unsigned j=0;j<4;j++) {
            if (cpu->pc<changed[j]) BREQ(rd(b,(uint16_t)(0x3b82u+j),&bank) && b->mpr[3+j]==bank);
            else BREQ(b->mpr[3+j]>=0x68 && b->mpr[3+j]<=0x87 &&
                b->mpr[3+j]==b->mpr[3]+j);
        }
    }
    /* Validate the $3629 frame before executing its nested mapper calls. */
    if (cpu->pc>=0x329bu && cpu->pc<=0x32dcu && frame(b,cpu->sp,0,0x2b,0x36)) {
        BREQ(stage_bank_swap_frame(b,cpu->sp,0));
        static const uint16_t changed[]={0x32b2,0x32bf,0x32cc,0x32d9};
        static const uint8_t before[]={0x81,0x69,0x6a,0x6b};
        for (unsigned j=0;j<4;j++) {
            if (cpu->pc<changed[j]) BREQ(b->mpr[3+j]==before[j]);
            else BREQ(b->mpr[3+j]>=0x68 && b->mpr[3+j]<=0x87 &&
                b->mpr[3+j]==b->mpr[3]+j);
        }
    }
    if (cpu->pc>=0x31fdu && cpu->pc<=0x3205u && frame(b,cpu->sp,0,0xa0,0x32) &&
        frame(b,cpu->sp,2,0x2b,0x36))
        BREQ(stage_bank_swap_frame(b,cpu->sp,2));
    if (cpu->pc>=0x3300u && cpu->pc<=0x3342u && frame(b,cpu->sp,0,0xa9,0x32) &&
        frame(b,cpu->sp,2,0x2b,0x36))
        BREQ(stage_bank_swap_frame(b,cpu->sp,2));
    if (cpu->pc>=0x32ddu && cpu->pc<=0x32e6u && frame(b,cpu->sp,0,0x16,0x33) &&
        frame(b,cpu->sp,2,0xa9,0x32) && frame(b,cpu->sp,4,0x2b,0x36))
        BREQ(stage_bank_swap_frame(b,cpu->sp,4));
    if (cpu->pc>=0x3206u && cpu->pc<=0x320eu && frame(b,cpu->sp,0,0xdf,0x32) &&
        frame(b,cpu->sp,2,0x16,0x33) && frame(b,cpu->sp,4,0xa9,0x32) &&
        frame(b,cpu->sp,6,0x2b,0x36))
        BREQ(stage_bank_swap_frame(b,cpu->sp,6));
    if (cpu->pc>=0x329bu && cpu->pc<=0x32dcu && frame(b,cpu->sp,0,0x01,0x35)) {
        uint8_t bank;
        BREQ(b->mpr[2]==0x80 && frame(b,cpu->sp,2,0x41,0x31) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+5u)),&bank) && bank==0x80 &&
            frame(b,cpu->sp,6,0x17,0x31) && frame(b,cpu->sp,8,0x64,0x4f) &&
            stage_record_parent(b,cpu->sp,10) &&
            frame(b,cpu->sp,14,0xbc,0x42) && frame(b,cpu->sp,16,0x9c,0x42) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,14));
        static const uint16_t changed[]={0x32b2,0x32bf,0x32cc,0x32d9};
        static const uint8_t before[]={0x81,0x69,0x6a,0x6b};
        for (unsigned j=0;j<4;j++) {
            if (cpu->pc<changed[j]) BREQ(b->mpr[3+j]==before[j]);
            else BREQ(b->mpr[3+j]>=0x68 && b->mpr[3+j]<=0x87 &&
                (j==0 || b->mpr[3+j]==b->mpr[3]+j));
        }
    }
    if (cpu->pc>=0x329bu && cpu->pc<=0x32dcu && frame(b,cpu->sp,0,0x4b,0x35)) {
        uint8_t bank;
        BREQ(b->mpr[2]==0x80 && frame(b,cpu->sp,2,0x41,0x31) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+5u)),&bank) && bank==0x80 &&
            frame(b,cpu->sp,6,0x17,0x31) && frame(b,cpu->sp,8,0x64,0x4f) &&
            frame(b,cpu->sp,10,0x29,0x4c) && frame(b,cpu->sp,12,0x18,0x4a) &&
            frame(b,cpu->sp,14,0xbc,0x42) && frame(b,cpu->sp,16,0x9c,0x42) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,14));
        for (unsigned j=0;j<4;j++) {
            BREQ(rd(b,(uint16_t)(0x3b7eu+j),&bank));
            if (b->mpr[3+j]!=bank) {
                static const uint16_t changed[]={0x32b2,0x32bf,0x32cc,0x32d9};
                BREQ(cpu->pc>=changed[j] && b->mpr[3+j]>=0x68 &&
                    b->mpr[3+j]<=0x87 && (j==0 || b->mpr[3+j]==b->mpr[3]+j));
            }
        }
    }
    if (cpu->pc>=0x329bu && cpu->pc<=0x32dcu && !frame(b,cpu->sp,0,0x4b,0x35) &&
        !frame(b,cpu->sp,0,0x01,0x35) &&
        (frame(b,cpu->sp,0,0x2f,0x35) || frame(b,cpu->sp,10,0x29,0x4c))) {
        BREQ(frame(b,cpu->sp,0,0x2f,0x35) && b->mpr[2]==0x80 &&
            (b->mpr[3]==0x81 || (cpu->pc>=0x32b2u && b->mpr[3]==0x68)) && b->mpr[4]==0x69 &&
            b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
            frame(b,cpu->sp,2,0x41,0x31) && frame(b,cpu->sp,6,0x17,0x31) &&
            frame(b,cpu->sp,8,0x64,0x4f) && stage_record_parent(b,cpu->sp,10) && frame(b,cpu->sp,14,0xbc,0x42) &&
            frame(b,cpu->sp,16,0x9c,0x42) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,14));
    }
    if (cpu->pc==0x3516u || cpu->pc==0x3517u) {
        uint8_t bank;
        bool alternate=frame(b,cpu->sp,8,0x10,0x4c) && frame(b,cpu->sp,10,0xb8,0x49);
        BREQ(b->mpr[2]==0x80 && (b->mpr[3]==0x81 || b->mpr[3]==0x68) &&
            b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
            frame(b,cpu->sp,0,0x41,0x31) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+3u)),&bank) && bank==0x80 &&
            frame(b,cpu->sp,4,0x17,0x31) && frame(b,cpu->sp,6,0x64,0x4f) &&
            frame(b,cpu->sp,8,alternate ? 0x10 : 0x29,0x4c) &&
            frame(b,cpu->sp,10,alternate ? 0xb8 : 0x18,alternate ? 0x49 : 0x4a) &&
            frame(b,cpu->sp,12,0xbc,0x42) && frame(b,cpu->sp,14,0x9c,0x42) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,12));
    }
    if (cpu->pc>=0x3142u && cpu->pc<=0x3155u) {
        unsigned off=cpu->pc==0x3142u ? 2u : cpu->pc<=0x314cu ? 1u : 0u;
        if (frame(b,cpu->sp,off+4u,0x38,0x4a)) {
            uint8_t bank;
            BREQ(frame(b,cpu->sp,off,0x17,0x31) && frame(b,cpu->sp,off+2u,0x64,0x4f) &&
                frame(b,cpu->sp,off+6u,0xbc,0x42) && frame(b,cpu->sp,off+8u,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,cpu->sp,off+6u));
            for (unsigned j=0;j<4;j++)
                BREQ(rd(b,(uint16_t)(0x3b7eu+j),&bank) &&
                    (b->mpr[3+j]==bank || (b->mpr[3]>=0x68 && b->mpr[3]<=0x84 &&
                     b->mpr[3+j]==b->mpr[3]+j)));
        } else if (frame(b,cpu->sp,off+4u,0x29,0x4c) || frame(b,cpu->sp,off+4u,0x10,0x4c) ||
            cpu->pc==0x3151u || cpu->pc==0x3154u || cpu->pc==0x3155u) {
            uint8_t bank;
            bool alternate=frame(b,cpu->sp,off+4u,0x10,0x4c) &&
                frame(b,cpu->sp,off+6u,0xb8,0x49);
            /* $4214 calls $4F5E through $422D after its $4217 BSR.
             * The two caller words differ from the record-reader frames. */
            bool tile=frame(b,cpu->sp,off+2u,0x64,0x4f) &&
                frame(b,cpu->sp,off+4u,0x2f,0x42) &&
                frame(b,cpu->sp,off+6u,0x18,0x42);
            if (tile) {
                static const uint8_t call[]={0x20,0x5e,0x4f,0xb0,0x01,0x60};
                static const uint8_t branch[]={0x44,0x03,0x4c,0xf5,0x40};
                uint8_t v;
                for (unsigned j=0;j<sizeof call;j++)
                    BREQ(rd(b,(uint16_t)(0x422du+j),&v) && v==call[j]);
                for (unsigned j=0;j<sizeof branch;j++)
                    BREQ(rd(b,(uint16_t)(0x4217u+j),&v) && v==branch[j]);
            }
            bool record=frame(b,cpu->sp,off+2u,0x64,0x4f) &&
                (alternate || frame(b,cpu->sp,off+6u,0x18,0x4a));
            if (record) {
                for (unsigned j=0;j<4;j++) {
                    BREQ(rd(b,(uint16_t)(0x3b7eu+j),&bank) &&
                        (b->mpr[3+j]==bank || (b->mpr[3]>=0x68 && b->mpr[3]<=0x84 &&
                         b->mpr[3+j]==b->mpr[3]+j)));
                }
            }
            BREQ((record || ((b->mpr[3]==0x81 || b->mpr[3]==0x68) && b->mpr[4]==0x69 &&
                b->mpr[5]==0x6a && b->mpr[6]==0x6b)) &&
                frame(b,cpu->sp,off,0x17,0x31) && frame(b,cpu->sp,off+2u,0x64,0x4f) &&
                frame(b,cpu->sp,off+4u,tile ? 0x2f : alternate ? 0x10 : 0x29,tile ? 0x42 : 0x4c) &&
                frame(b,cpu->sp,off+6u,alternate ? 0xb8 : 0x18,tile ? 0x42 : alternate ? 0x49 : 0x4a) &&
                frame(b,cpu->sp,off+8u,0xbc,0x42) &&
                frame(b,cpu->sp,off+10u,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,cpu->sp,off+8u));
        }
    }
    if (cpu->pc>=0x3300u && cpu->pc<=0x3342u && frame(b,cpu->sp,0,0xfc,0x34))
        BREQ(stage_record_call_frame(b,cpu->sp,0,0x34fc));
    if (cpu->pc>=0x32ddu && cpu->pc<=0x32e6u &&
        frame(b,cpu->sp,0,0x16,0x33) && frame(b,cpu->sp,2,0xfc,0x34))
        BREQ(stage_record_call_frame(b,cpu->sp,2,0x34fc));
    if (cpu->pc>=0x3206u && cpu->pc<=0x320eu &&
        frame(b,cpu->sp,0,0xdf,0x32) && frame(b,cpu->sp,2,0x16,0x33) &&
        frame(b,cpu->sp,4,0xfc,0x34))
        BREQ(stage_record_call_frame(b,cpu->sp,4,0x34fc));
    if (cpu->pc>=0x3315u && cpu->pc<=0x3342u &&
        (frame(b,cpu->sp,0,0x2a,0x35) ||
         (!frame(b,cpu->sp,0,0xfc,0x34) && stage_record_parent(b,cpu->sp,10)))) {
        BREQ(frame(b,cpu->sp,0,0x2a,0x35) && b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
            b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
            frame(b,cpu->sp,2,0x41,0x31) && frame(b,cpu->sp,6,0x17,0x31) &&
            frame(b,cpu->sp,8,0x64,0x4f) && stage_record_parent(b,cpu->sp,10) && frame(b,cpu->sp,14,0xbc,0x42) &&
            frame(b,cpu->sp,16,0x9c,0x42) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,14));
    }
    if (cpu->pc>=0x4ef4u && cpu->pc<=0x4f10u) {
        uint8_t sl,sh,ol,oh;
        BREQ(b->mpr[2]==0x80 &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&sl) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&sh) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+3u)),&ol) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+4u)),&oh) &&
            ((sl==0xe4 && sh==0x4b) || (sl==0x2e && sh==0x4c) || (sl==0x15 && sh==0x4c)));
        if (sl==0x15 && sh==0x4c) {
            BREQ(ol==0xb8 && oh==0x49 && stage_record_windows(b) &&
                stage_zero_frame(b,cpu->sp,4,0xbc,0x42) &&
                stage_zero_frame(b,cpu->sp,6,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,cpu->sp,4));
        } else if (sl==0x2e && sh==0x4c) {
            bool stream_banks=b->mpr[3]>=0x68 && b->mpr[3]<=0x84 &&
                !(b->mpr[3]&3u) && b->mpr[4]==b->mpr[3]+1u &&
                b->mpr[5]==b->mpr[3]+2u && b->mpr[6]==b->mpr[3]+3u;
            BREQ(ol==0x18 && oh==0x4a &&
                (stream_banks || (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
                 b->mpr[5]==0x6a && b->mpr[6]==0x6b)) &&
                stage_zero_frame(b,cpu->sp,4,0xbc,0x42) &&
                stage_zero_frame(b,cpu->sp,6,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,cpu->sp,10));
        } else if (ol==0xd7 && oh==0x49) {
            /* The idle scene uses the same command frame in a selected
             * CD RAM window. Its enclosing stage stack owns the return. */
            bool idle_bank=theron_v1_syscard_cd_stage_bank(b) && b->mpr[3]!=0x68;
            BREQ((b->mpr[3]==0x68 || idle_bank) &&
                theron_v1_native_stage_root_frame(b,cpu->sp,4));
        }
        else if (ol==0xf4 && oh==0x42)
            BREQ(b->mpr[3]==0x68 && theron_v1_native_stage_root_frame(b,cpu->sp,4));
        else {
            BREQ(ol==0x5d && oh==0x44 && b->mpr[3]==0x68 &&
                stream_parent(b,cpu->sp,4) &&
                theron_v1_native_stage_root_frame(b,cpu->sp,6));
        }
    }
    if ((cpu->pc>=0x32fbu && cpu->pc<=0x32ffu) ||
        (cpu->pc>=0x3692u && cpu->pc<=0x369eu)) {
        uint8_t sl,sh;
        unsigned off=cpu->pc>=0x3692u ? 2u : 0u;
        bool idle_bank=theron_v1_syscard_cd_stage_bank(b) && b->mpr[3]!=0x68;
        bool indexed=off && frame(b,cpu->sp,0,0xc8,0x36) &&
            frame(b,cpu->sp,2,0x41,0x31) && frame(b,cpu->sp,6,0x17,0x31) &&
            frame(b,cpu->sp,8,0x64,0x4f) && frame(b,cpu->sp,10,0xb1,0x49) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,12);
        bool record=off && frame(b,cpu->sp,0,0x13,0x35);
        if (record) {
            uint8_t bank;
            BREQ(b->mpr[2]==0x80 && b->mpr[3]==0x68 && b->mpr[4]==0x69 &&
                b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
                frame(b,cpu->sp,2,0x41,0x31) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+5u)),&bank) && bank==0x80 &&
                frame(b,cpu->sp,6,0x17,0x31) && frame(b,cpu->sp,8,0x64,0x4f) &&
                stage_record_parent(b,cpu->sp,10) &&
                frame(b,cpu->sp,14,0xbc,0x42) && frame(b,cpu->sp,16,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,cpu->sp,14));
        }
        if (!indexed && !record) {
            BREQ((b->mpr[3]==0x68 || (idle_bank && frame(b,cpu->sp,off,0x41,0x31))) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+1u)),&sl) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+2u)),&sh) &&
                sl==0x41 && sh==0x31);
            if (off) {
                BREQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&sl) &&
                    rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&sh) &&
                    sl==0xfd && sh==0x32);
            }
        }
    }
    uint8_t v,lo=0,hi=0;
    unsigned len=boot_length(ins->op);
    BREQ(rd(b,cpu->pc,&v));
    uint8_t opcode=v;
    if (cpu->pc==0x4be2 || cpu->pc==0x4c05)
        BREQ(opcode==0x69 || opcode==0xe9);
    else BREQ(opcode==ins->op);
    /* $3128/29 and $3148/49 are patched by $311B..$3124. */
    for (unsigned i=1;i<len;i++) {
        BREQ(rd(b,(uint16_t)(cpu->pc+i),&v));
        if ((cpu->pc==0x3127 && (i==1 || i==2)) ||
            (cpu->pc==0x3145 && (i==3 || i==4))) continue;
        if (i==1) { lo=v; BREQ(v==ins->lo); }
        else if (i==2) { hi=v; BREQ(v==ins->hi); }
        else if (cpu->pc==0x3127 || cpu->pc==0x3145) {
            /* The remaining TII operands are fixed by the source. */
            static const uint8_t a[]={0xc1,0x4e,0,0x30,8,0};
            static const uint8_t z[]={0,0x30,0xc1,0x4e,8,0};
            BREQ(v==(cpu->pc==0x3127 ? a : z)[i-1]);
        }
    }
    uint16_t addr=(uint16_t)(lo|((uint16_t)hi<<8));
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(opcode) {
    case 0x8d:
        BREQ(wr(b,addr,c.a)); c.pc+=3; n=5; break;
    case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x4a:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x66:
        BREQ(rd(b,(uint16_t)(0x2000u|lo),&v));
        { uint8_t carry=c.p&1u;
          c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(carry<<7)); }
        BREQ(wr(b,(uint16_t)(0x2000u|lo),v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x65:
        BREQ(rd(b,(uint16_t)(0x2000u|lo),&v));
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x49: c.a^=lo; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd0: case 0x10: {
        bool take=opcode==0xd0 ? !(c.p&2u) : !(c.p&0x80u);
        c.pc=(uint16_t)(c.pc+2+(take ? (int8_t)lo : 0));
        n=take ? 4 : 2; break;
    }
    case 0xe9: {
        unsigned sum=(unsigned)c.a+(uint8_t)~lo+(c.p&1u);
        uint8_t result=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            (((c.a^lo)&(c.a^result)&0x80u) ? 0x40u : 0u));
        c.a=result; nz(&c,c.a); c.pc+=2; n=2; break;
    }
    case 0x9c: BREQ(wr(b,addr,0)); c.pc+=3; n=5; break;
    case 0xc6:
        BREQ(rd(b,(uint16_t)(0x2000u|lo),&v)); --v;
        BREQ(wr(b,(uint16_t)(0x2000u|lo),v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x64: BREQ(wr(b,(uint16_t)(0x2000u|lo),0)); c.pc+=2; n=4; break;
    case 0xa9: c.a=lo; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xa2: c.x=lo; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xa0: c.y=lo; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x8e: case 0x8c:
        BREQ(wr(b,addr,ins->op==0x8e ? c.x : c.y)); c.pc+=3; n=5; break;
    case 0x85: BREQ(wr(b,(uint16_t)(0x2000u|lo),c.a)); c.pc+=2; n=4; break;
    case 0x20: case 0x44: {
        uint16_t ret=(uint16_t)(c.pc+len-1u);
        uint16_t target=ins->op==0x20 ? addr : (uint16_t)(c.pc+2+(int8_t)lo);
        BREQ(boot_call(b,&c,ret,target)); n=ins->op==0x20 ? 7 : 8; break;
    }
    case 0x60: {
        uint16_t ret;
        switch(c.pc) {
        case 0x4841: ret=0x40bb; break;
        case 0x311a: ret=0x4f64; break;
        case 0x3150: case 0x3155: ret=0x3117; break;
        case 0x3517: ret=0x3141; break;
        case 0x3205: ret=0x32a0; break;
        case 0x320e: ret=0x32df; break;
        case 0x32e6: {
            uint8_t sl,sh;
            BREQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&sl) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&sh));
            ret=(uint16_t)(sl|((uint16_t)sh<<8));
            BREQ(ret==0x32a9 || ret==0x3316);
            break;
        }
        case 0x3340: case 0x3342:
            ret=frame(b,c.sp,0,0xfc,0x34) ? 0x34fc :
                frame(b,c.sp,0,0x2a,0x35) ? 0x352a :
                frame(b,c.sp,0,0xa9,0x32) ? 0x32a9 : 0x32f5; break;
        case 0x4f10: ret=frame(b,c.sp,0,0x2e,0x4c) ? 0x4c2e :
            frame(b,c.sp,0,0x15,0x4c) ? 0x4c15 : 0x4be4; break;
        case 0x369e: ret=frame(b,c.sp,0,0xc8,0x36) ? 0x36c8 :
            frame(b,c.sp,0,0x13,0x35) ? 0x3513 : 0x32fd; break;
        case 0x3a22: ret=0x3878; break;
        case 0x36ca: ret=0x3141; break;
        case 0x36cb: ret=0x3141; break;
        case 0x3a9d: case 0x3a9f: ret=0x36aa; break;
        case 0x32ff: ret=frame(b,c.sp,0,0x16,0x33) ? 0x3316 : 0x3141; break;
        case 0x32da: case 0x32dc: {
            uint8_t sl,sh;
            BREQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&sl) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&sh));
            ret=(uint16_t)(sl|((uint16_t)sh<<8));
            BREQ(ret==0x362b || ret==0x3141 || ret==0x32e8 || ret==0x352f || ret==0x354b || ret==0x3501 || ret==0x367a);
            break;
        }
        case 0x36fb: ret=0x3141; break;
        case 0x4c0c: ret=0x4986; break;
        case 0x4f65: {
            uint8_t sl,sh,op,tl,th;
            BREQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&sl) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&sh));
            ret=(uint16_t)(sl|((uint16_t)sh<<8));
            BREQ(rd(b,(uint16_t)(ret-2u),&op) && op==0x20 &&
                 rd(b,(uint16_t)(ret-1u),&tl) && tl==0x5e &&
                 rd(b,ret,&th) && th==0x4f);
            break;
        }
        case 0x4aff: ret=0x40ce; break;
        default: return false;
        }
        BREQ(boot_return(b,&c,ret)); n=7; break;
    }
    case 0x73: {
        uint16_t src,dst;
        if (c.pc==0x3127) {
            BREQ(rd(b,0x3128,&v)); src=v;
            BREQ(rd(b,0x3129,&v)); src|=(uint16_t)v<<8; dst=0x3000;
        } else {
            src=0x3000; BREQ(rd(b,0x3148,&v)); dst=v;
            BREQ(rd(b,0x3149,&v)); dst|=(uint16_t)v<<8;
        }
        BREQ(src==(c.pc==0x3127 ? 0x4ec1 : 0x3000) &&
             dst==(c.pc==0x3127 ? 0x3000 : 0x4ec1));
        BREQ(boot_push(b,&c,c.y) && boot_push(b,&c,c.a) && boot_push(b,&c,c.x));
        for (unsigned i=0;i<8;i++) BREQ(rd(b,(uint16_t)(src+i),&v) && wr(b,(uint16_t)(dst+i),v));
        BREQ(boot_pop(b,&c,&c.x) && boot_pop(b,&c,&c.a) && boot_pop(b,&c,&c.y));
        c.pc+=7; n=65; break;
    }
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xad: case 0xac:
        if (c.pc==0x4af8) {
            /* System Card 3's $FFF5 is the pinned $80 bank byte.
             * If a reference ROM is bound, validate it. */
            if (b->storage.system_rom) BREQ(rd(b,addr,&v) && v==0x80);
            v=0x80;
        } else BREQ(rd(b,addr,&v));
        if (ins->op==0xac) c.y=v; else c.a=v;
        nz(&c,v); c.pc+=3; n=5; break;
    case 0x4c: c.pc=addr; n=4; break;
    case 0x48: BREQ(boot_push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x68: BREQ(boot_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x43:
        BREQ(lo==4); c.a=b->mpr[2]; ++c.pc; ++c.pc; n=4; break;
    case 0x53: {
        unsigned page=lo==4 ? 2 : lo==8 ? 3 : lo==16 ? 4 : lo==32 ? 5 : lo==64 ? 6 : 8;
        BREQ(page<8 && theron_v1_scene_cold_bus_set_mpr(b,page,c.a));
        c.pc+=2; n=5; break;
    }
    case 0x98: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x7c:
        /* The $4C17 stage initializer calls $4F5E with index $0A.
         * Its saved banks and stage root remain on the live stack. */
        if (c.pc==0x313fu && frame(b,c.sp,8,0x29,0x4c)) {
            BREQ(c.x==0x0au && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
                b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
                frame(b,c.sp,0,0x41,0x31) &&
                frame(b,c.sp,4,0x17,0x31) &&
                frame(b,c.sp,6,0x64,0x4f) &&
                frame(b,c.sp,10,0x18,0x4a) &&
                frame(b,c.sp,12,0xbc,0x42) &&
                frame(b,c.sp,14,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,c.sp,18) &&
                rd(b,(uint16_t)(addr+c.x),&lo) &&
                rd(b,(uint16_t)(addr+c.x+1u),&hi) && lo==0xe1 && hi==0x34);
            c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
        }
        /* $4C0E selects record initializer $34E1 through $4F5E. */
        if (c.pc==0x313fu && frame(b,c.sp,8,0x10,0x4c)) {
            BREQ(c.x==0x0au && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
                b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
                frame(b,c.sp,0,0x41,0x31) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&v) && v==0x80 &&
                frame(b,c.sp,4,0x17,0x31) && frame(b,c.sp,6,0x64,0x4f) &&
                frame(b,c.sp,10,0xb8,0x49) && frame(b,c.sp,12,0xbc,0x42) &&
                frame(b,c.sp,14,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,c.sp,12) &&
                rd(b,(uint16_t)(addr+c.x),&lo) &&
                rd(b,(uint16_t)(addr+c.x+1u),&hi) && lo==0xe1 && hi==0x34);
            c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
        }
        /* ID $50 calls the same $35F6 initializer through $4F5E.
         * The return to $4A39 distinguishes it from the $49BB caller. */
        if (c.pc==0x313fu && frame(b,c.sp,4,0x17,0x31) &&
            frame(b,c.sp,6,0x64,0x4f) && frame(b,c.sp,8,0x38,0x4a)) {
            BREQ(c.x==0x0eu && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
                b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
                frame(b,c.sp,0,0x41,0x31) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&v) && v==0x80 &&
                frame(b,c.sp,10,0xbc,0x42) && frame(b,c.sp,12,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,c.sp,10) &&
                rd(b,(uint16_t)(addr+c.x),&lo) &&
                rd(b,(uint16_t)(addr+c.x+1u),&hi) && lo==0xf6 && hi==0x35);
            c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
        }
        /* $49BB's stage stream calls $4F5E, which invokes this RAM
         * dispatcher. The live $0E index selects the $35F6 entry. */
        if (c.pc==0x313fu && frame(b,c.sp,4,0x17,0x31) &&
            frame(b,c.sp,6,0x64,0x4f) && frame(b,c.sp,8,0xd0,0x49)) {
            BREQ(c.x==0x0eu && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
                b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
                frame(b,c.sp,0,0x41,0x31) &&
                frame(b,c.sp,4,0x17,0x31) &&
                frame(b,c.sp,6,0x64,0x4f) &&
                frame(b,c.sp,8,0xd0,0x49) &&
                frame(b,c.sp,10,0xbc,0x42) &&
                frame(b,c.sp,12,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,c.sp,16) &&
                rd(b,(uint16_t)(addr+c.x),&lo) &&
                rd(b,(uint16_t)(addr+c.x+1u),&hi) && lo==0xf6 && hi==0x35);
            c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
        }
        BREQ((c.x==4 || c.x==6 || c.x==0x10 || c.x==0x12) && rd(b,(uint16_t)(addr+c.x),&lo) &&
            rd(b,(uint16_t)(addr+c.x+1u),&hi));
        BREQ(c.x==4 ? (lo==0x9b && hi==0x32) :
            c.x==6 ? (lo==0xe7 && hi==0x32) :
            c.x==0x10 ? (lo==0x9f && hi==0x36 &&
                frame(b,c.sp,0,0x41,0x31) && frame(b,c.sp,4,0x17,0x31) &&
                frame(b,c.sp,6,0x64,0x4f) && frame(b,c.sp,8,0xb1,0x49) &&
                theron_v1_native_stage_root_frame(b,c.sp,10)) :
                (lo==0xcc && hi==0x36));
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
    case 0xb1: {
        uint8_t h;
        BREQ(rd(b,(uint16_t)(0x2000u|lo),&v) &&
            rd(b,(uint16_t)(0x2000u|(uint8_t)(lo+1u)),&h) &&
            rd(b,(uint16_t)((v|((uint16_t)h<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0xf0:
        if (c.pc>=0x4bb0u && c.pc<=0x4c0cu) {
            bool take=(c.p&2u)!=0;
            c.pc=(uint16_t)(c.pc+2+(take ? (int8_t)lo : 0)); n=take ? 4 : 2;
        } else {
            bool take=(c.p&2u)!=0;
            c.pc=(uint16_t)(c.pc+2+(take ? (int8_t)lo : 0));
            n=take ? 4 : 2;
        } break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x6d:
        BREQ(rd(b,addr,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 0x69: adc(&c,lo); c.pc+=2; n=2; break;
    case 0xc9: {
        uint8_t r=(uint8_t)(c.a-lo);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=lo ? 1u : 0u));
        nz(&c,r); c.pc+=2; n=2; break;
    }
    case 0xa5:
        BREQ(rd(b,(uint16_t)(0x2000u|lo),&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc5: {
        BREQ(rd(b,(uint16_t)(0x2000u|lo),&v));
        uint8_t r=(uint8_t)(c.a-v);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        nz(&c,r); c.pc+=2; n=4; break;
    }
    case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x30: case 0x90: case 0x80: {
        bool take=opcode==0x30 ? (c.p&0x80u)!=0 : opcode==0x90 ? !(c.p&1u) : true;
        c.pc=(uint16_t)(c.pc+2+(take ? (int8_t)lo : 0));
        n=take ? 4 : 2; break;
    }
    case 0x38: c.p|=1u; ++c.pc; n=2; break;
    case 0xb0: {
        /* Carry-set returns from the indexed stage or the stream helper. */
        if (c.pc==0x314d || c.pc==0x32e9 || c.pc==0x36ab) {
            bool take=(c.p&1u)!=0;
            c.pc=(uint16_t)(c.pc+2+(take ? (int8_t)lo : 0));
            n=take ? 4 : 2;
        } else {
            BREQ(!(c.p&1u)); c.pc+=2; n=2;
        }
        break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
#undef BREQ
}

/* First stage dispatch after $E063 returns to $40D2. Both branches
 * converge at CLY. $40E3 is the high operand of the indexed JMP. */
bool theron_v1_native_joy_dispatch_owns(uint16_t pc)
{
    switch(pc) {
    case 0x40d2: case 0x40d5: case 0x40d7: case 0x40d9: case 0x40da:
    case 0x40db: case 0x40dc: case 0x40dd: case 0x40df: case 0x40e0:
    case 0x40e1: return true;
    default: return false;
    }
}
/* The initial call has a $401D frame. The retry's TXS creates a
 * top-level stack at $FF instead. Nested calls still have real frames. */
bool theron_v1_native_stage_root_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    /* Nested stage calls retain the stream pointer beneath their return
     * frames. Walk only the two source-defined call layouts. */
    while (off<240u) {
        if ((uint8_t)(sp+off)==0xffu) return true;
        uint8_t lo,hi;
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi)) return false;
        if (lo==0x1d && hi==0x40) return true;
        /* Regional stage retains $4D60 beneath $42BC/$429C while
         * the far trampoline temporarily maps bank $82. */
        if (lo==0xbc && hi==0x42 && b->mpr[2]==0x82 &&
            (b->mpr[3]==0x68 || b->mpr[3]==0x81) &&
            b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
            b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[7]==0) {
            static const uint8_t outer[]={0x9c,0x42,0x60,0x4d};
            bool frames=true;
            for (unsigned j=0;j<sizeof outer;j++) {
                uint16_t a=(uint16_t)(0x2100u|(uint8_t)(sp+off+3u+j));
                uint8_t v;
                if (!rd(b,a,&v) || v!=outer[j]) frames=false;
            }
            if (frames) {
                TheronV1SceneColdMappedBus view=*b;
                view.mpr[2]=0x80;
                static const struct { uint16_t address; uint8_t size; uint8_t code[4]; } spans[]={
                    {0x42ba,3,{0x20,0xcc,0x40}},
                    {0x429b,2,{0x44,0x09}},
                    {0x4d60,3,{0xad,0xc1,0x4e}}
                };
                for (unsigned j=0;j<sizeof spans/sizeof spans[0];j++)
                    for (unsigned k=0;k<spans[j].size;k++) {
                        uint8_t v;
                        if (!rd(&view,(uint16_t)(spans[j].address+k),&v) ||
                            v!=spans[j].code[k]) return false;
                    }
                return true;
            }
        }
        if (lo==0xbc && hi==0x42) {
            uint8_t l,h;
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+3u)),&l) ||
                !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+4u)),&h) ||
                l!=0x9c || h!=0x42) return false;
            off+=6u;
        } else if (lo==0xc9 && hi==0x42) off+=4u;
        else return false;
    }
    return false;
}
static bool boot_dispatch_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    return theron_v1_native_stage_root_frame(b,sp,0);
}
bool theron_v1_native_joy_dispatch_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xad,0x28,0x22,0x29,0x0c,0xf0,0x03,0xea,0xea,0xea,
        0xc2,0xb2,0x1c,0x0a,0xaa,0x7c,0x0d,0x41};
    /* Original stage dispatch table, including entries overlapping code. */
    static const uint16_t targets[]={
        0x41c5,0x41cb,0x41d8,0x41de,0x41e6,0x41ec,0x41f0,0x41f4,
        0x4214,0x4253,0x4254,0x4259,0x4263,0x4271,0x4280,0x4288,
        0x4291,0x42d3,0x4319,0x45f0,0x45f8,0x45fe,0x4615,0x461d,
        0x4623,0x4635,0x4629,0x462f,0x4345,0x4497,0x4433,0x445f,
        0x4647,0x464f,0x4234,0x42fb,0x4334,0x4916,0x4910,0x45ca,
        0x4375,0x43dd,0x4409,0x4653,0x4674,0x468f,0x46ca,0x4794,
        0x47a6,0x47c5,0x47d3,0x469d,0x44bd,0x46b8,0x4361,0x480a,
        0x47f3,0x4842,0x485f,0x447f,0x4862,0x489f,0x48ac,0x4901,
        0x491b,0x42be,0x4973,0x4995,0x45eb,0x49ab,0x49b4,0x49bb,
        0x4a5e,0x44eb,0x4a81,0x4aca,0x49d3,0x49e8,0x4a3b,0x4a14,
        0x4a1b,0x4a42,0x4a50,0x49fb,0x484e};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_native_joy_dispatch_owns(cpu->pc) ||
        !boot_dispatch_frame(b,cpu->sp)) return false;
    uint8_t v,lo,hi;
    bool installed=true;
    for (unsigned i=0;i<sizeof code;i++) {
        if (!rd(b,(uint16_t)(0x40d2u+i),&v)) return false;
        if (i>=7u && i<=9u) continue;
        if (v!=code[i]) return false;
    }
    uint8_t retry[3];
    for (unsigned i=0;i<3;i++)
        if (!rd(b,(uint16_t)(0x40d9u+i),&retry[i])) return false;
    installed=retry[0]==0x4c && (retry[1]==0x48 || retry[1]==0x6b) && retry[2]==0x61;
    if (!installed && (retry[0]!=0xea || retry[1]!=0xea || retry[2]!=0xea))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(c.pc) {
    case 0x40d2:
        if (!rd(b,0x2228,&c.a)) return false;
        nz(&c,c.a); c.pc=0x40d5; n=5; break;
    case 0x40d5: c.a&=0x0c; nz(&c,c.a); c.pc=0x40d7; n=2; break;
    case 0x40d7: c.pc=(c.p&2u) ? 0x40dc : 0x40d9; n=(c.p&2u) ? 4 : 2; break;
    case 0x40d9:
        if (installed) { c.pc=(uint16_t)(0x6100u|retry[1]); n=4; break; }
        ++c.pc; n=2; break;
    case 0x40da: case 0x40db:
        if (installed) return false;
        ++c.pc; n=2; break;
    case 0x40dc: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags */
    case 0x40dd:
        if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
            !rd(b,(uint16_t)(lo|((uint16_t)hi<<8)),&c.a)) return false;
        nz(&c,c.a); c.pc=0x40df; n=7; break;
    case 0x40df:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x40e0: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x40e1: {
        /* The indexed jump reads the live table. Validate its selected
         * entry against the original game table before handing off. */
        if ((c.x&1u) || c.x/2u>=sizeof targets/sizeof targets[0]) return false;
        uint16_t a=(uint16_t)(0x410du+c.x);
        if (!rd(b,a,&lo) || !rd(b,(uint16_t)(a+1u),&hi)) return false;
        uint16_t target=(uint16_t)(lo|((uint16_t)hi<<8));
        if (target!=targets[c.x/2u]) return false;
        c.pc=target; n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_stage_zero_owns(uint16_t pc)
{
    switch(pc) {
    case 0x41c5: case 0x41c7: case 0x41c8: case 0x41b9: case 0x41ba: case 0x41bc:
    case 0x41bd: case 0x41be: case 0x41c0: case 0x41c2: case 0x41c4:
    case 0x40e4: case 0x40e5: case 0x40e7: case 0x40e9: case 0x40ea:
    case 0x40ec: case 0x40ee: return true;
    default: return false;
    }
}
static bool stage_zero_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned offset,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+offset+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+offset+2u)),&y) && x==lo && y==hi;
}
bool theron_v1_native_stage_zero_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t helper[]={0xc8,0xb1,0x1c,0xaa,0xc8,0xb1,0x1c,
        0x85,0x1d,0x86,0x1c,0x60,0x44,0xf2,0x62,0x4c,0xe4,0x40};
    static const uint8_t advance[]={0x18,0x65,0x1c,0x85,0x1c,0x62,0x65,
        0x1d,0x85,0x1d,0x80,0xdc};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_native_stage_zero_owns(cpu->pc))
        return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof helper;i++)
        if (!rd(b,(uint16_t)(0x41b9u+i),&v) || v!=helper[i]) return false;
    for (unsigned i=0;i<sizeof advance;i++)
        if (!rd(b,(uint16_t)(0x40e4u+i),&v) || v!=advance[i]) return false;
    TheronV1ColdCpu c=*cpu;
    bool nested=c.pc>=0x41b9u && c.pc<=0x41c4u;
    if (nested) {
        if (stage_zero_frame(b,c.sp,0,0x21,0x43)) {
            if (!theron_v1_native_stage_root_frame(b,c.sp,4)) return false;
        } else if ((!stage_zero_frame(b,c.sp,0,0xc6,0x41) &&
                    !stage_zero_frame(b,c.sp,0,0xd0,0x41)) ||
                   !theron_v1_native_stage_root_frame(b,c.sp,2)) return false;
    } else if (!theron_v1_native_stage_root_frame(b,c.sp,0)) return false;
    unsigned n=0;
    switch(c.pc) {
    case 0x41c5:
        if (!boot_call(b,&c,0x41c6,0x41b9)) return false;
        n=8; break;
    case 0x41b9: case 0x41bd: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x41ba: case 0x41be:
        if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x41bc: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x41c0: case 0x41c2:
        if (!wr(b,c.pc==0x41c0 ? 0x201d : 0x201c,c.pc==0x41c0 ? c.a : c.x))
            return false;
        c.pc+=2; n=4; break;
    case 0x41c4:
        if (stage_zero_frame(b,c.sp,0,0xc6,0x41)) {
            if (!boot_return(b,&c,0x41c6)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xd0,0x41)) {
            if (!boot_return(b,&c,0x41d0)) return false;
        } else if (!boot_return(b,&c,0x4321)) return false;
        n=7; break;
    case 0x41c7: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x41c8: c.pc=0x40e4; n=4; break;
    case 0x40e4: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x40e5: case 0x40ea:
        if (!rd(b,c.pc==0x40e5 ? 0x201c : 0x201d,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x40e7: case 0x40ec:
        if (!wr(b,c.pc==0x40e7 ? 0x201c : 0x201d,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x40e9: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x40ee: c.pc=0x40cc; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_stage_one_owns(uint16_t pc)
{
    switch(pc) {
    case 0x41cb: case 0x41cd: case 0x41cf: case 0x41d1: case 0x41d2:
    case 0x41d5: case 0x4105: case 0x4107: case 0x4101: case 0x4103: case 0x41f8: case 0x41f9:
    case 0x41fb: case 0x41fc: case 0x41ff: case 0x4200: case 0x4202:
        return true;
    default: return false;
    }
}
bool theron_v1_native_stage_one_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x44,0x2b,0xd0,0x06,0x44,0xe8,0x62,
        0x4c,0xe4,0x40,0x4c,0x01,0x41};
    static const uint8_t compare[]={0xc8,0xb1,0x1c,0xaa,0xbd,0x80,0x27,
        0xc8,0xd1,0x1c,0x60};
    static const uint8_t increment[]={0xa9,0x05,0x80,0xdf,0xa9,0x07,0x80,0xdb};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_native_stage_one_owns(cpu->pc)) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x41cbu+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof compare;i++)
        if (!rd(b,(uint16_t)(0x41f8u+i),&v) || v!=compare[i]) return false;
    for (unsigned i=0;i<sizeof increment;i++)
        if (!rd(b,(uint16_t)(0x4101u+i),&v) || v!=increment[i]) return false;
    TheronV1ColdCpu c=*cpu;
    bool nested=c.pc>=0x41f8u && c.pc<=0x4202u;
    if (nested) {
        if (!(stage_zero_frame(b,c.sp,0,0xcc,0x41) ||
              stage_zero_frame(b,c.sp,0,0x5b,0x42) ||
              stage_zero_frame(b,c.sp,0,0x65,0x42) ||
              stage_zero_frame(b,c.sp,0,0x73,0x42) ||
              stage_zero_frame(b,c.sp,0,0x82,0x42) ||
              stage_zero_frame(b,c.sp,0,0x8a,0x42)) ||
            !theron_v1_native_stage_root_frame(b,c.sp,2)) return false;
    } else if (!theron_v1_native_stage_root_frame(b,c.sp,0)) return false;
    unsigned n=0;
    switch(c.pc) {
    case 0x41cb:
        if (!boot_call(b,&c,0x41cc,0x41f8)) return false;
        n=8; break;
    case 0x41cd: c.pc=(c.p&2u) ? 0x41cf : 0x41d5; n=(c.p&2u) ? 2 : 4; break;
    case 0x41cf:
        if (!boot_call(b,&c,0x41d0,0x41b9)) return false;
        n=8; break;
    case 0x41d1: c.a=0; ++c.pc; n=2; break;
    case 0x41d2: c.pc=0x40e4; n=4; break;
    case 0x41d5: c.pc=0x4101; n=4; break;
    case 0x4105: c.a=7; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4107: c.pc=0x40e4; n=4; break;
    case 0x4101: c.a=5; nz(&c,c.a); c.pc=0x4103; n=2; break;
    case 0x4103: c.pc=0x40e4; n=4; break;
    case 0x41f8: case 0x41ff: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x41f9: case 0x4200:
        if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v)) return false;
        if (c.pc==0x41f9) { c.a=v; nz(&c,c.a); n=7; }
        else { c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
            nz(&c,(uint8_t)(c.a-v)); n=7; }
        c.pc+=2; break;
    case 0x41fb: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x41fc:
        if (!rd(b,(uint16_t)(0x2780u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4202: {
        static const uint16_t returns[]={0x41cc,0x425b,0x4265,0x4273,0x4282,0x428a};
        bool ok=false;
        for (unsigned i=0;i<sizeof returns/sizeof returns[0];i++)
            if (stage_zero_frame(b,c.sp,0,(uint8_t)returns[i],(uint8_t)(returns[i]>>8))) {
                if (!boot_return(b,&c,returns[i])) return false;
                ok=true; break;
            }
        if (!ok) return false;
        n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_stage_call_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4319: case 0x431b: case 0x431c: case 0x431e: case 0x431f:
    case 0x4322: case 0x4324: case 0x4325: case 0x4327: case 0x4328:
    case 0x61c4: case 0x401e: case 0x401f:
    case 0x4022: case 0x4023: case 0x4026:
    case 0x4029: case 0x402c: case 0x40ae: case 0x40b0:
    case 0x40b2: case 0x40b4: case 0x40b6:
    case 0x402f: case 0x4030: case 0x4032: case 0x4034:
    case 0x4035: case 0x4036: case 0x4038: case 0x403a:
    case 0x403d: case 0x403f: case 0x4041: case 0x4044:
    case 0x4047: case 0x404a: case 0x404c:
    case 0x404f: case 0x4051: case 0x4053: case 0x4055:
    case 0x406a: case 0x406d: case 0x4074:
    case 0x4077: case 0x407e: case 0x4080: case 0x4082:
    case 0x4084: case 0x4086: case 0x4088: case 0x408a:
    case 0x408c: case 0x408e: case 0x4090:
    case 0x4093: case 0x4095: case 0x4097: case 0x409a:
    case 0x409d: case 0x40a0: case 0x40a1: case 0x40a4: case 0x40ab:
        return true;
    default: return false;
    }
}
bool theron_v1_native_stage_call_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    /* The second CD_READ returns here without a caller frame. On success
     * the table supplies X/A/Y, then the original overlapping TII clears
     * $2700..$37FF before jumping to the newly loaded $3800 code. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x4093u || cpu->pc==0x4095u || cpu->pc==0x4097u ||
         cpu->pc==0x409au || cpu->pc==0x409du || cpu->pc==0x40a0u ||
         cpu->pc==0x40a1u || cpu->pc==0x40a4u || cpu->pc==0x40abu)) {
        static const uint8_t code[]={0xc9,0x00,0xd0,0xe7,0xad,0x8a,0x27,
            0xae,0x8b,0x27,0xac,0x8c,0x27,0xc8,0x9c,0xff,0x26,
            0x73,0xff,0x26,0x00,0x27,0x00,0x11,0x4c,0x00,0x38};
        if ((cpu->p&0x28u) || cpu->sp!=0xffu ||
            b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
            b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x4093u+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x4093:
            c.p=(uint8_t)(c.p|1u); nz(&c,c.a); c.pc=0x4095; n=2; break;
        case 0x4095: c.pc=(c.p&2u) ? 0x4097 : 0x407e; n=(c.p&2u) ? 2 : 4; break;
        case 0x4097: case 0x409a: case 0x409d:
            if (!rd(b,c.pc==0x4097 ? 0x278a : c.pc==0x409a ? 0x278b : 0x278c,&v))
                return false;
            if (c.pc==0x4097) c.a=v;
            else if (c.pc==0x409a) c.x=v;
            else c.y=v;
            nz(&c,v); c.pc+=3; n=5; break;
        case 0x40a0: ++c.y; nz(&c,c.y); c.pc=0x40a1; n=2; break;
        case 0x40a1:
            if (!wr(b,0x26ff,0)) return false;
            c.pc=0x40a4; n=5; break;
        case 0x40a4: {
            uint8_t x,a,y;
            if (!boot_push(b,&c,c.y) || !boot_push(b,&c,c.a) || !boot_push(b,&c,c.x))
                return false;
            for (unsigned j=0;j<0x1100u;j++)
                if (!rd(b,(uint16_t)(0x26ffu+j),&v) ||
                    !wr(b,(uint16_t)(0x2700u+j),v)) return false;
            if (!boot_pop(b,&c,&x) || !boot_pop(b,&c,&a) || !boot_pop(b,&c,&y))
                return false;
            c.x=x; c.a=a; c.y=y; c.pc=0x40ab; n=17+6*0x1100; break;
        }
        default: c.pc=0x3800; n=4; break;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* $E069 returns to the startup interrupt-mask initialization.
     * TII copies the newly cleared byte forward through the overlapping
     * destination, clearing all eight bytes before the $E07B call. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x406au || cpu->pc==0x406du || cpu->pc==0x4074u)) {
        static const uint8_t code[]={0x9c,0x0c,0x22,0x73,0x0c,0x22,0x0d,
            0x22,0x07,0x00,0x20,0x7b,0xe0};
        if ((cpu->p&0x28u) || cpu->sp!=0xffu ||
            b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
            b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x406au+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x406a:
            if (!wr(b,0x220c,0)) return false;
            c.pc=0x406d; n=5; break;
        case 0x406d: {
            uint8_t x,a,y;
            if (!boot_push(b,&c,c.y) || !boot_push(b,&c,c.a) || !boot_push(b,&c,c.x))
                return false;
            for (unsigned i=0;i<7;i++)
                if (!rd(b,(uint16_t)(0x220cu+i),&v) ||
                    !wr(b,(uint16_t)(0x220du+i),v)) return false;
            if (!boot_pop(b,&c,&x) || !boot_pop(b,&c,&a) || !boot_pop(b,&c,&y))
                return false;
            c.x=x; c.a=a; c.y=y; c.pc=0x4074; n=17+6*7; break;
        }
        default: if (!boot_call(b,&c,0x4076,0xe07b)) return false; n=7; break;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The startup $E07B service returns to a RAM block transfer.
     * TII saves and restores Y/A/X and completes as one instruction. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x4077u || cpu->pc==0x407eu ||
         (cpu->pc>=0x4080u && cpu->pc<=0x4090u))) {
        static const uint8_t code[]={0x73,0x00,0x27,0x00,0x20,0x80,0x00,
            0x44,0x2e,0xa9,0x01,0x85,0xf8,0xa9,0x01,0x85,0xff,
            0xa9,0x00,0x85,0xfa,0xa9,0x38,0x85,0xfb,0x20,0x09,0xe0};
        if ((cpu->p&0x28u) || cpu->sp!=0xffu ||
            b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
            b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x4077u+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x4077: {
            uint8_t data[128],x,a,y;
            for (unsigned i=0;i<128;i++)
                if (!rd(b,(uint16_t)(0x2700u+i),&data[i])) return false;
            if (!boot_push(b,&c,c.y) || !boot_push(b,&c,c.a) || !boot_push(b,&c,c.x))
                return false;
            for (unsigned i=0;i<128;i++)
                if (!wr(b,(uint16_t)(0x2000u+i),data[i])) return false;
            if (!boot_pop(b,&c,&x) || !boot_pop(b,&c,&a) || !boot_pop(b,&c,&y))
                return false;
            c.x=x; c.a=a; c.y=y; c.pc=0x407e; n=17+6*128; break;
        }
        case 0x407e: if (!boot_call(b,&c,0x407f,0x40ae)) return false; n=8; break;
        case 0x4080: case 0x4084: case 0x4088: case 0x408c:
            c.a=c.pc==0x4080 || c.pc==0x4084 ? 1 : c.pc==0x4088 ? 0 : 0x38;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4082: case 0x4086: case 0x408a: case 0x408e:
            if (!wr(b,(uint16_t)(0x2000u|code[c.pc-0x4077u+1u]),c.a)) return false;
            c.pc+=2; n=4; break;
        case 0x4090: if (!boot_call(b,&c,0x4092,0xe009)) return false; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The same $40AE initializer is also called by startup $407E. */
    if (b && b->bound && cpu && cycles &&
        cpu->pc>=0x40aeu && cpu->pc<=0x40b6u &&
        frame(b,cpu->sp,0,0x7f,0x40)) {
        static const uint8_t call[]={0x44,0x2e};
        static const uint8_t code[]={0xa9,0x02,0x85,0xfe,0x64,0xfd,0x64,0xfc,0x60};
        if ((cpu->p&0x28u) || cpu->sp!=0xfdu ||
            b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
            b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof call;i++)
            if (!rd(b,(uint16_t)(0x407eu+i),&v) || v!=call[i]) return false;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x40aeu+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x40ae: c.a=2; nz(&c,c.a); c.pc=0x40b0; n=2; break;
        case 0x40b0:
            if (!wr(b,0x20fe,c.a)) return false;
            c.pc=0x40b2; n=4; break;
        case 0x40b2: case 0x40b4:
            if (!wr(b,c.pc==0x40b2 ? 0x20fd : 0x20fc,0)) return false;
            c.pc+=2; n=4; break;
        case 0x40b6: if (!boot_return(b,&c,0x407f)) return false; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The $E06C video call returns to the startup geometry arguments.
     * Leave $E06F to its own System Card service owner. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x404fu || cpu->pc==0x4051u ||
         cpu->pc==0x4053u || cpu->pc==0x4055u)) {
        static const uint8_t code[]={0xa9,0x00,0xa2,0x20,0xa0,0x1e,0x20,0x6f,0xe0};
        if ((cpu->p&0x28u) || cpu->sp!=0xffu ||
            b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
            b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x404fu+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x404f: c.a=0; nz(&c,c.a); c.pc=0x4051; n=2; break;
        case 0x4051: c.x=0x20; nz(&c,c.x); c.pc=0x4053; n=2; break;
        case 0x4053: c.y=0x1e; nz(&c,c.y); c.pc=0x4055; n=2; break;
        default: if (!boot_call(b,&c,0x4057,0xe06f)) return false; n=7; break;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The delay at $4B2D returns to $4047. The port-clear helper and
     * the following System Card call each get their own JSR frame. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x4047u || cpu->pc==0x404au || cpu->pc==0x404cu)) {
        static const uint8_t code[]={0x20,0x73,0x4b,0xa9,0x00,0x20,0x6c,0xe0};
        if ((cpu->p&0x28u) || cpu->sp!=0xffu ||
            b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
            b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x4047u+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x4047: if (!boot_call(b,&c,0x4049,0x4b73)) return false; n=7; break;
        case 0x404a: c.a=0; nz(&c,c.a); c.pc=0x404c; n=2; break;
        default: if (!boot_call(b,&c,0x404e,0xe06c)) return false; n=7; break;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The first $E0D8 returns to $403D. Set the next subfunction,
     * call it, and enter the following $4B2D helper with a real JSR frame. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x403du || cpu->pc==0x403fu ||
         cpu->pc==0x4041u || cpu->pc==0x4044u)) {
        static const uint8_t code[]={0xa9,0x01,0x85,0xff,0x20,0xd8,0xe0,
                                      0x20,0x2d,0x4b};
        if ((cpu->p&0x28u) || cpu->sp!=0xffu ||
            b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
            b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x403du+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x403d: c.a=1; nz(&c,c.a); c.pc=0x403f; n=2; break;
        case 0x403f:
            if (!wr(b,0x20ff,c.a)) return false;
            c.pc=0x4041; n=4; break;
        case 0x4041: if (!boot_call(b,&c,0x4043,0xe0d8)) return false; n=7; break;
        default: if (!boot_call(b,&c,0x4046,0x4b2d)) return false; n=7; break;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* CD_SEEK returns to the bank-$80 startup. TXS deliberately discards
     * the $432A frame and establishes a new top-level stack. Stop at the
     * first $E0D8 service entry with its real JSR frame intact. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x402fu || cpu->pc==0x4030u || cpu->pc==0x4032u ||
         cpu->pc==0x4034u || cpu->pc==0x4035u || cpu->pc==0x4036u ||
         cpu->pc==0x4038u || cpu->pc==0x403au)) {
        static const uint8_t code[]={0x78,0x64,0xf5,0xa2,0xff,0x9a,0x58,
            0xa9,0x10,0x85,0xff,0x20,0xd8,0xe0};
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[4]!=0x69 ||
            b->mpr[5]!=0x6a || b->mpr[6]!=0x6b || b->mpr[7]!=0)
            return false;
        if (cpu->pc<=0x4034u) {
            if (!stage_zero_frame(b,cpu->sp,0,0x2a,0x43) ||
                !theron_v1_native_stage_root_frame(b,cpu->sp,4u)) return false;
        } else if (cpu->sp!=0xffu) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x402fu+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x402f: c.p|=4u; ++c.pc; n=2; break; /* SEI */
        case 0x4030:
            if (!wr(b,0x20f5,0)) return false;
            c.pc=0x4032; n=4; break;
        case 0x4032: c.x=0xff; nz(&c,c.x); c.pc=0x4034; n=2; break;
        case 0x4034: c.sp=c.x; ++c.pc; n=2; break;
        case 0x4035: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
        case 0x4036: c.a=0x10; nz(&c,c.a); c.pc=0x4038; n=2; break;
        case 0x4038:
            if (!wr(b,0x20ff,c.a)) return false;
            c.pc=0x403a; n=4; break;
        default: if (!boot_call(b,&c,0x403c,0xe0d8)) return false; n=7; break;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* After CD_PAUSE, the bank-$80 stub calls $40AE to initialize
     * the three zero-page bytes, then calls CD_SEEK. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x4029u || cpu->pc==0x402cu ||
         cpu->pc==0x40aeu || cpu->pc==0x40b0u || cpu->pc==0x40b2u ||
         cpu->pc==0x40b4u || cpu->pc==0x40b6u)) {
        static const uint8_t call[]={0x20,0xae,0x40,0x20,0x0c,0xe0};
        static const uint8_t init[]={0xa9,0x02,0x85,0xfe,0x64,0xfd,0x64,0xfc,0x60};
        bool inner=cpu->pc>=0x40aeu && cpu->pc<=0x40b6u;
        uint8_t v;
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[4]!=0x69 ||
            b->mpr[5]!=0x6a || b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
            (inner && !stage_zero_frame(b,cpu->sp,0,0x2b,0x40)) ||
            !stage_zero_frame(b,cpu->sp,inner ? 2u : 0u,0x2a,0x43) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,inner ? 6u : 4u))
            return false;
        for (unsigned i=0;i<sizeof call;i++)
            if (!rd(b,(uint16_t)(0x4029u+i),&v) || v!=call[i]) return false;
        for (unsigned i=0;i<sizeof init;i++)
            if (!rd(b,(uint16_t)(0x40aeu+i),&v) || v!=init[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x4029: if (!boot_call(b,&c,0x402b,0x40ae)) return false; n=7; break;
        case 0x402c: if (!boot_call(b,&c,0x402e,0xe00c)) return false; n=7; break;
        case 0x40ae: c.a=2; nz(&c,c.a); c.pc=0x40b0; n=2; break;
        case 0x40b0:
            if (!wr(b,0x20fe,c.a)) return false;
            c.pc=0x40b2; n=4; break;
        case 0x40b2: case 0x40b4:
            if (!wr(b,c.pc==0x40b2 ? 0x20fd : 0x20fc,0)) return false;
            c.pc+=2; n=4; break;
        default: if (!boot_return(b,&c,0x402b)) return false; n=7; break;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The $401F AD_STOP returns to this bank-$80 stub. CD_FADE
     * and CD_PAUSE retain their own System Card instruction owners. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x4022u || cpu->pc==0x4023u || cpu->pc==0x4026u)) {
        static const uint8_t stub[]={0xea,0x20,0x42,0xe0,0x62,0x20,0x2d,
            0xe0,0x20,0x18,0xe0};
        uint8_t v;
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[4]!=0x69 ||
            b->mpr[5]!=0x6a || b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
            !stage_zero_frame(b,cpu->sp,0,0x2a,0x43)) return false;
        for (unsigned i=0;i<sizeof stub;i++)
            if (!rd(b,(uint16_t)(0x401eu+i),&v) || v!=stub[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        if (c.pc==0x4022u) { c.a=0; ++c.pc; n=2; } /* CLA preserves P */
        else if (c.pc==0x4023u) {
            if (!boot_call(b,&c,0x4025,0xe02d)) return false;
            n=7;
        } else {
            if (!boot_call(b,&c,0x4028,0xe018)) return false;
            n=7;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The stage stream can select bank $81:$61C4. Both original
     * editions contain JMP $401E there, in bank $80's startup stub.
     * Its $432A return word was pushed by $4319, not by a JSR here. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x61c4u || cpu->pc==0x401eu || cpu->pc==0x401fu)) {
        static const uint8_t jump[]={0x4c,0x1e,0x40};
        static const uint8_t stub[]={0xea,0x20,0x42,0xe0};
        uint8_t v;
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
            !stage_zero_frame(b,cpu->sp,0,0x2a,0x43)) return false;
        for (unsigned i=0;i<sizeof jump;i++)
            if (!rd(b,(uint16_t)(0x61c4u+i),&v) || v!=jump[i]) return false;
        for (unsigned i=0;i<sizeof stub;i++)
            if (!rd(b,(uint16_t)(0x401eu+i),&v) || v!=stub[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        if (c.pc==0x61c4u) { c.pc=0x401e; n=4; }
        else if (c.pc==0x401eu) { c.pc=0x401f; n=2; }
        else {
            if (!boot_call(b,&c,0x4021,0xe042)) return false;
            n=7;
        }
        *cpu=c; *cycles=n; return true;
    }
    static const uint8_t code[]={0xa5,0x1c,0x48,0xa5,0x1d,0x48,0x20,0xb9,
        0x41,0xa9,0x43,0x48,0xa9,0x2a,0x48,0x6c,0x1c,0x20};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_native_stage_call_owns(cpu->pc)) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4319u+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned outer=c.pc<=0x431b ? 0u : c.pc<=0x431e ? 1u :
        c.pc<=0x4324 ? 2u : c.pc<=0x4327 ? 3u : 4u;
    if (!theron_v1_native_stage_root_frame(b,c.sp,outer)) return false;
    if (c.pc==0x4328u && !stage_zero_frame(b,c.sp,0,0x2a,0x43)) return false;
    unsigned n=0;
    switch(c.pc) {
    case 0x4319: case 0x431c:
        if (!rd(b,c.pc==0x4319 ? 0x201c : 0x201d,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x431b: case 0x431e: case 0x4324: case 0x4327:
        if (!boot_push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0x431f:
        if (!boot_call(b,&c,0x4321,0x41b9)) return false;
        n=7; break;
    case 0x4322: case 0x4325:
        c.a=c.pc==0x4322 ? 0x43 : 0x2a;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4328: {
        if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi)) return false;
        uint16_t target=(uint16_t)(lo|((uint16_t)hi<<8));
        /* $4328 is an indirect jump after the source pushes $432A as
         * its return word. The live target can select CD_PAUSE. */
        if (target==0xe018u) {
            if (b->mpr[3]!=0x81u || b->mpr[4]!=0x69u ||
                b->mpr[5]!=0x6au || b->mpr[6]!=0x6bu ||
                !theron_v1_native_stage_root_frame(b,c.sp,4u)) return false;
        } else {
            if (target<0x4000u || target>=0xc000u) return false;
            uint8_t bank=b->mpr[target>>13];
            if (!((bank>=0x68u && bank<=0x87u) || (bank>=0xf8u && bank<=0xfbu)))
                return false;
        }
        c.pc=target; n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_stage_install_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4253: case 0x42bd: case 0x429d: case 0x429e: case 0x42a0: case 0x42a1: case 0x42a3: case 0x42ca: case 0x42cb: case 0x42cd: case 0x42ce: case 0x42d0:
    case 0x6138: case 0x613a: case 0x613d: case 0x613f: case 0x6142:
    case 0x6144: case 0x6147: case 0x615b: case 0x615d: case 0x6160:
    case 0x6162: case 0x6165: case 0x6167: case 0x616a: case 0x432b: case 0x432c: case 0x432e:
    case 0x432f: case 0x4331: case 0x40f9: case 0x40fb: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_install_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,0x4c,0x8d,0xd9,0x40,0xa9,0x48,
        0x8d,0xda,0x40,0xa9,0x61,0x8d,0xdb,0x40,0x60};
    static const uint8_t alternate[]={0xa9,0x4c,0x8d,0xd9,0x40,0xa9,0x6b,
        0x8d,0xda,0x40,0xa9,0x61,0x8d,0xdb,0x40,0x60};
    static const uint8_t resume[]={0x68,0x85,0x1d,0x68,0x85,0x1c,0x4c,0xf9,0x40};
    static const uint8_t advance[]={0xa9,0x03,0x80,0xe7};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_install_owns(cpu->pc)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x6138u+i),&v) || v!=code[i]) return false;
    for (unsigned i=0;i<sizeof resume;i++)
        if (!rd(b,(uint16_t)(0x432bu+i),&v) || v!=resume[i]) return false;
    for (unsigned i=0;i<sizeof advance;i++)
        if (!rd(b,(uint16_t)(0x40f9u+i),&v) || v!=advance[i]) return false;
    static const uint8_t nested[]={0x68,0x85,0x1d,0x68,0x85,0x1c,0x4c,0xf9,0x40};
    if (cpu->pc>=0x615bu && cpu->pc<=0x616au)
        for (unsigned i=0;i<sizeof alternate;i++)
            if (!rd(b,(uint16_t)(0x615bu+i),&v) || v!=alternate[i]) return false;
    TheronV1ColdCpu c=*cpu;
    /* $4253 RTS can also unwind the $42BA/$429B cursor-reader path.
     * Its two return words precede the saved, variable stream pointer. */
    if (c.pc==0x42bdu || c.pc==0x429du || c.pc==0x429eu ||
        c.pc==0x42a0u || c.pc==0x42a1u || c.pc==0x42a3u) {
        static const uint8_t restore[]={0x68,0x85,0x1d,0x68,0x85,0x1c,0x4c,0xf5,0x40};
        for (unsigned i=0;i<sizeof restore;i++)
            if (!rd(b,(uint16_t)(0x429du+i),&v) || v!=restore[i]) return false;
        if (!rd(b,0x42bd,&v) || v!=0x60) return false;
        if (c.pc==0x42bdu) {
            if (!stage_zero_frame(b,c.sp,0,0x9c,0x42) ||
                !theron_v1_native_stage_root_frame(b,c.sp,4)) return false;
        } else {
            unsigned off=c.pc==0x429du ? 2u : c.pc==0x429eu || c.pc==0x42a0u ? 1u : 0u;
            if (!theron_v1_native_stage_root_frame(b,c.sp,off)) return false;
        }
    } else if (c.pc==0x4253u || (c.pc>=0x42cau && c.pc<=0x42d0u)) {
        uint8_t rts;
        if (!rd(b,0x4253,&rts) || rts!=0x60) return false;
        for (unsigned i=0;i<sizeof nested;i++)
            if (!rd(b,(uint16_t)(0x42cau+i),&v) || v!=nested[i]) return false;
        unsigned off=c.pc==0x42cau ? 2u : c.pc==0x42cbu || c.pc==0x42cdu ? 1u : 0u;
        if (c.pc==0x4253u) {
            if ((!stage_zero_frame(b,c.sp,0,0xc9,0x42) &&
                 !stage_zero_frame(b,c.sp,0,0xbc,0x42)) ||
                !theron_v1_native_stage_root_frame(b,c.sp,0)) return false;
        } else if (!theron_v1_native_stage_root_frame(b,c.sp,off)) return false;
    } else if (c.pc>=0x6138u) {
        if (!stage_zero_frame(b,c.sp,0,0x2a,0x43) ||
            !theron_v1_native_stage_root_frame(b,c.sp,4)) return false;
    } else {
        unsigned off=c.pc==0x432b ? 2u : c.pc==0x432c || c.pc==0x432e ? 1u : 0u;
        if (!theron_v1_native_stage_root_frame(b,c.sp,off)) return false;
    }
    unsigned n=0;
    switch(c.pc) {
    case 0x4253:
        if (!boot_return(b,&c,stage_zero_frame(b,c.sp,0,0xbc,0x42) ? 0x42bc : 0x42c9))
            return false;
        n=7; break;
    case 0x42bd:
        if (!boot_return(b,&c,0x429c)) return false;
        n=7; break;
    case 0x429d: case 0x42a0:
        if (!boot_pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x429e: case 0x42a1:
        if (!wr(b,c.pc==0x429e ? 0x201d : 0x201c,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x42a3: c.pc=0x40f5; n=4; break;
    case 0x42ca: case 0x42cd:
        if (!boot_pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x42cb: case 0x42ce:
        if (!wr(b,c.pc==0x42cb ? 0x201d : 0x201c,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x42d0: c.pc=0x40f9; n=4; break;
    case 0x6138: case 0x613d: case 0x6142:
        c.a=c.pc==0x6138 ? 0x4c : c.pc==0x613d ? 0x48 : 0x61;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x613a: case 0x613f: case 0x6144:
        if (!wr(b,c.pc==0x613a ? 0x40d9 : c.pc==0x613f ? 0x40da : 0x40db,c.a))
            return false;
        c.pc+=3; n=5; break;
    case 0x615b: case 0x6160: case 0x6165:
        c.a=c.pc==0x615b ? 0x4c : c.pc==0x6160 ? 0x6b : 0x61;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x615d: case 0x6162: case 0x6167:
        if (!wr(b,c.pc==0x615d ? 0x40d9 : c.pc==0x6162 ? 0x40da : 0x40db,c.a))
            return false;
        c.pc+=3; n=5; break;
    case 0x6147: case 0x616a:
        if (!boot_return(b,&c,0x432a)) return false;
        n=7; break;
    case 0x432b: case 0x432e:
        if (!boot_pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x432c: case 0x432f:
        if (!wr(b,c.pc==0x432c ? 0x201d : 0x201c,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x4331: c.pc=0x40f9; n=4; break;
    case 0x40f9: c.a=3; nz(&c,c.a); c.pc=0x40fb; n=2; break;
    case 0x40fb: c.pc=0x40e4; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_stage_restart_owns(uint16_t pc)
{
    switch(pc) {
    case 0x6148: case 0x6109: case 0x610b: case 0x610e: case 0x6111:
    case 0x6114: case 0x614b: case 0x614c: case 0x614e: case 0x614f:
    case 0x6150: case 0x6152: case 0x6154: case 0x6156: case 0x6158: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_restart_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t clear[]={0xa9,0xea,0x8d,0xd9,0x40,0x8d,0xda,0x40,
        0x8d,0xdb,0x40,0x60};
    static const uint8_t code[]={0x20,0x09,0x61,0x78,0xa2,0xff,0x9a,0x58,
        0xa9,0x40,0x85,0x1c,0xa9,0x60,0x85,0x1d,0x4c,0xdc,0x40};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_restart_owns(cpu->pc)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof clear;i++)
        if (!rd(b,(uint16_t)(0x6109u+i),&v) || v!=clear[i]) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x6148u+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    if (c.pc>=0x6109u && c.pc<=0x6114u) {
        bool restart=stage_zero_frame(b,c.sp,0,0x4a,0x61) &&
            theron_v1_native_stage_root_frame(b,c.sp,2);
        bool trampoline=stage_zero_frame(b,c.sp,0,0x2a,0x43) &&
            theron_v1_native_stage_root_frame(b,c.sp,4);
        if (!restart && !trampoline) return false;
    } else if (c.pc<=0x614eu) {
        if (!theron_v1_native_stage_root_frame(b,c.sp,0)) return false;
    } else if (c.sp!=0xffu) return false;
    unsigned n=0;
    switch(c.pc) {
    case 0x6148:
        if (!boot_call(b,&c,0x614a,0x6109)) return false;
        n=7; break;
    case 0x6109: c.a=0xea; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x610b: case 0x610e: case 0x6111:
        if (!wr(b,c.pc==0x610b ? 0x40d9 : c.pc==0x610e ? 0x40da : 0x40db,c.a))
            return false;
        c.pc+=3; n=5; break;
    case 0x6114:
        if (stage_zero_frame(b,c.sp,0,0x4a,0x61)) {
            if (!boot_return(b,&c,0x614a)) return false;
        } else if (!boot_return(b,&c,0x432a)) return false;
        n=7; break;
    case 0x614b: c.p|=4u; ++c.pc; n=2; break;
    case 0x614c: c.x=0xff; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x614e: c.sp=c.x; ++c.pc; n=2; break;
    case 0x614f: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0x6150: case 0x6154:
        c.a=c.pc==0x6150 ? 0x40 : 0x60; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x6152: case 0x6156:
        if (!wr(b,c.pc==0x6152 ? 0x201c : 0x201d,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x6158: c.pc=0x40dc; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_stage_tile_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4214: case 0x4215: case 0x4217: case 0x4219: case 0x421c:
    case 0x421f: case 0x4222: case 0x4223: case 0x4224: case 0x4225:
    case 0x4228: case 0x422b: case 0x422d: case 0x4230: case 0x4232:
    case 0x40f5: case 0x40f7:
    case 0x4be7: case 0x4be9: case 0x4bec: case 0x4bee: case 0x4bf0:
    case 0x4bf2: case 0x4bf4: case 0x4bf7: case 0x4bfa: case 0x4bfd:
    case 0x4bff:
    case 0x37a0: case 0x37a3: case 0x37a5: case 0x37a6: case 0x37a8:
    case 0x37aa: case 0x37ac: case 0x37ae: case 0x37b0: case 0x37b3:
    case 0x37b5: case 0x37b7: case 0x37b9: case 0x37bb: case 0x37bd:
    case 0x37bf: case 0x37c0: case 0x37c2: case 0x37c3: case 0x37c4:
    case 0x37c5: case 0x37c7: case 0x37c8: case 0x37ca: case 0x37cb:
    case 0x4842: case 0x4843: case 0x4845: case 0x4848: case 0x484b:
        return true;
    default: return false;
    }
}
bool theron_v1_native_stage_tile_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    /* Bank $80's direct $4BE7 entry and its RAM record writer. */
    if (b && b->bound && cpu && cycles &&
        ((cpu->pc>=0x4be7u && cpu->pc<=0x4bffu) ||
         (cpu->pc>=0x37a0u && cpu->pc<=0x37cbu))) {
        static const uint8_t maincode[]={0xc6,0x5b,0x20,0x31,0x4f,0xa5,0x00,
            0x85,0x02,0xa5,0x01,0x85,0x03,0xad,0xc2,0x4e,0x8d,0xcc,0x37,
            0x20,0xa0,0x37,0x64,0x5b,0x60};
        static const uint8_t writer[]={0x20,0x2e,0x3a,0xb0,0x26,0x18,0xa5,0x00,
            0x69,0x06,0x85,0x00,0x90,0x02,0xe6,0x01,0xad,0xd2,0x37,0xd2,
            0x02,0xf0,0x14,0x92,0x02,0xa0,0x02,0xa2,0x01,0xb1,0x00,0x02,
            0x91,0x02,0xe8,0xc8,0x02,0xb1,0x00,0x02,0x91,0x02,0x18,0x60};
        bool sub=cpu->pc<0x4000u;
        uint8_t v,lo,hi;
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
            (sub && !stage_zero_frame(b,cpu->sp,0,0xfc,0x4b)) ||
            !stage_zero_frame(b,cpu->sp,sub ? 2 : 0,0x4a,0x48) ||
            !stage_zero_frame(b,cpu->sp,sub ? 4 : 2,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,sub ? 6 : 4,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,sub ? 4 : 2))
            return false;
        const uint8_t *code=sub ? writer : maincode;
        uint16_t start=sub ? 0x37a0 : 0x4be7;
        unsigned size=sub ? sizeof writer : sizeof maincode;
        for(unsigned i=0;i<size;i++)
            if (!rd(b,(uint16_t)(start+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n=0;
        switch(c.pc) {
        case 0x4be7:
            if(!rd(b,0x205b,&v) || !wr(b,0x205b,(uint8_t)(v-1u))) return false;
            nz(&c,(uint8_t)(v-1u)); c.pc+=2; n=6; break;
        case 0x4be9: if(!boot_call(b,&c,0x4beb,0x4f31)) return false; n=7; break;
        case 0x4bec: case 0x4bf0:
            if(!rd(b,(uint16_t)(0x2000u+(c.pc==0x4bf0)),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x4bee: case 0x4bf2:
            if(!wr(b,(uint16_t)(0x2002u+(c.pc==0x4bf2)),c.a)) return false;
            c.pc+=2; n=4; break;
        case 0x4bf4: if(!rd(b,0x4ec2,&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4bf7: if(!wr(b,0x37cc,c.a)) return false; c.pc+=3; n=5; break;
        case 0x4bfa: if(!boot_call(b,&c,0x4bfc,0x37a0)) return false; n=7; break;
        case 0x4bfd: if(!wr(b,0x205b,0)) return false; c.pc+=2; n=4; break;
        case 0x4bff: if(!boot_return(b,&c,0x484a)) return false; n=7; break;
        case 0x37a0: if(!boot_call(b,&c,0x37a2,0x3a2e)) return false; n=7; break;
        case 0x37a3: if(c.p&1u) {c.pc=0x37cb;n=4;} else {c.pc+=2;n=2;} break;
        case 0x37a5: case 0x37ca: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x37a6: if(!rd(b,0x2000,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x37a8: adc(&c,6); c.pc+=2; n=2; break;
        case 0x37aa: if(!wr(b,0x2000,c.a)) return false; c.pc+=2; n=4; break;
        case 0x37ac: if(!(c.p&1u)) {c.pc+=2;n=2;} else {c.pc=0x37b0;n=4;} break;
        case 0x37ae: if(!rd(b,0x2001,&v) || !wr(b,0x2001,(uint8_t)(v+1u))) return false;
            nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
        case 0x37b0: if(!rd(b,0x37d2,&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x37b3: if(!rd(b,0x2002,&lo) || !rd(b,0x2003,&hi) ||
            !rd(b,(uint16_t)(lo|((uint16_t)hi<<8)),&v)) return false;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=2; n=7; break;
        case 0x37b5: if(c.p&2u) {c.pc=0x37cb;n=4;} else {c.pc+=2;n=2;} break;
        case 0x37b7: case 0x37c0: case 0x37c8:
            if(!rd(b,0x2002,&lo) || !rd(b,0x2003,&hi) ||
                !wr(b,(uint16_t)((lo|((uint16_t)hi<<8))+
                (c.pc==0x37b7 ? 0u : c.y)),c.a)) return false;
            c.pc+=2; n=7; break;
        case 0x37b9: c.y=2; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0x37bb: c.x=1; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0x37bd: case 0x37c5:
            if(!rd(b,0x2000,&lo) || !rd(b,0x2001,&hi) ||
                !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x37bf: case 0x37c4: case 0x37c7:
            v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; break;
        case 0x37c2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x37c3: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x37cb: if(!boot_return(b,&c,0x4bfc)) return false; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* $4842 is an indexed stage entry in its own right. It consumes
     * the live stream, then calls the scroll service before advancing. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x4842u || cpu->pc==0x4843u || cpu->pc==0x4845u ||
         cpu->pc==0x4848u || cpu->pc==0x484bu)) {
        static const uint8_t entry[]={0xc8,0xb1,0x1c,0x8d,0xc2,0x4e,
            0x20,0xe7,0x4b,0x4c,0xf5,0x40};
        uint8_t v,lo,hi;
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
            !stage_zero_frame(b,cpu->sp,0,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,2,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,0))
            return false;
        for (unsigned i=0;i<sizeof entry;i++)
            if (!rd(b,(uint16_t)(0x4842u+i),&v) || v!=entry[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x4842: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x4843:
            if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
                !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x4845:
            if (!wr(b,0x4ec2,c.a)) return false;
            c.pc+=3; n=5; break;
        case 0x4848:
            if (!boot_call(b,&c,0x484a,0x4be7)) return false;
            n=7; break;
        default: c.pc=0x40f5; n=4; break;
        }
        *cpu=c; *cycles=n; return true;
    }
    static const uint8_t code[]={0xc8,0xb1,0x1c,0x44,0x03,0x4c,0xf5,0x40,
        0x8d,0xc1,0x4e,0x8d,0x7b,0x4d,0x0a,0x0a,0x18,0x6d,0x08,0x30,
        0x8d,0x09,0x30,0xa9,0x02,0x20,0x5e,0x4f,0xb0,0x01,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_tile_owns(cpu->pc)) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4214u+i),&v) || v!=code[i]) return false;
    static const uint8_t advance[]={0xa9,0x02,0x80,0xeb};
    for (unsigned i=0;i<sizeof advance;i++)
        if (!rd(b,(uint16_t)(0x40f5u+i),&v) || v!=advance[i]) return false;
    TheronV1ColdCpu c=*cpu;
    bool nested=c.pc>=0x421cu && c.pc<=0x4232u;
    if (nested) {
        if (!stage_zero_frame(b,c.sp,0,0x18,0x42) || !theron_v1_native_stage_root_frame(b,c.sp,2))
            return false;
    } else if (!theron_v1_native_stage_root_frame(b,c.sp,0)) return false;
    unsigned n=0;
    switch(c.pc) {
    case 0x4214: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4215:
        if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4217:
        if (!boot_call(b,&c,0x4218,0x421c)) return false;
        n=8; break;
    case 0x4219: c.pc=0x40f5; n=4; break;
    case 0x421c: case 0x421f: case 0x4228:
        if (!wr(b,c.pc==0x421c ? 0x4ec1 : c.pc==0x421f ? 0x4d7b : 0x3009,c.a))
            return false;
        c.pc+=3; n=5; break;
    case 0x4222: case 0x4223:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4224: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x4225:
        if (!rd(b,0x3008,&v)) return false;
        adc(&c,v); c.pc+=3; n=5; break;
    case 0x422b: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x422d:
        if (!boot_call(b,&c,0x422f,0x4f5e)) return false;
        n=7; break;
    case 0x4230:
        /* Carry set executes the following BRK, outside this owner. */
        c.pc=(c.p&1u) ? 0x4233 : 0x4232; n=(c.p&1u) ? 4 : 2; break;
    case 0x4232:
        if (!boot_return(b,&c,0x4218)) return false;
        n=7; break;
    case 0x40f5: c.a=2; nz(&c,c.a); c.pc=0x40f7; n=2; break;
    case 0x40f7: c.pc=0x40e4; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_stage_work_clear_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4910: case 0x3177: case 0x317a: case 0x317d: case 0x3180:
    case 0x4916: case 0x4919: case 0x4913: case 0x40f1: case 0x40f3:
    case 0x4f11: case 0x4f14: case 0x4f15: case 0x4f16: case 0x4f18:
    case 0x4f19: case 0x4f1b: case 0x4f1d: case 0x4f1e: case 0x4f20:
    case 0x4f22: case 0x4f31: case 0x4f33: case 0x4f35: case 0x4f37:
    case 0x4f39: case 0x4f3c: case 0x4f3d: case 0x4f3e: case 0x4f40:
    case 0x4f42: case 0x4f43: case 0x4f45: case 0x4f47: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_work_clear_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x4c,0xf1,0x40,0x20,0x11,0x4f,0x80,0xf8};
    static const uint8_t clear[]={0x20,0x31,0x4f,0xc2,0x62,0x92,0x00,0xc8,
        0xa9,0x00,0x91,0x00,0xc8,0xa9,0x60,0x91,0x00,0x60};
    static const uint8_t pointer[]={0xa9,0x7c,0x85,0x02,0xa9,0x4d,0x85,0x03,
        0xad,0x7b,0x4d,0x0a,0xa8,0xb1,0x02,0x85,0x00,0xc8,0xb1,0x02,
        0x85,0x01,0x60};
    static const uint8_t advance[]={0xa9,0x01,0x80,0xef};
    static const uint8_t ram[]={0x9c,0x0b,0x30,0x9c,0x0c,0x30,0x9c,0x0d,0x30,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_work_clear_owns(cpu->pc)) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x4913u+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof clear;i++)
        if (!rd(b,(uint16_t)(0x4f11u+i),&v) || v!=clear[i]) return false;
    for (unsigned i=0;i<sizeof pointer;i++)
        if (!rd(b,(uint16_t)(0x4f31u+i),&v) || v!=pointer[i]) return false;
    for (unsigned i=0;i<sizeof advance;i++)
        if (!rd(b,(uint16_t)(0x40f1u+i),&v) || v!=advance[i]) return false;
    if (cpu->pc==0x4910u || (cpu->pc>=0x3177u && cpu->pc<=0x3180u)) {
        for (unsigned i=0;i<sizeof ram;i++)
            if (!rd(b,(uint16_t)(0x3177u+i),&v) || v!=ram[i]) return false;
    }
    TheronV1ColdCpu c=*cpu;
    if (c.pc>=0x3177u && c.pc<=0x3180u) {
        if (!stage_zero_frame(b,c.sp,0,0x12,0x49) || !theron_v1_native_stage_root_frame(b,c.sp,2))
            return false;
    } else if (c.pc>=0x4f31u && c.pc<=0x4f47u &&
        stage_zero_frame(b,c.sp,0,0xeb,0x4b)) {
        if (!stage_zero_frame(b,c.sp,2,0x4a,0x48) ||
            !stage_zero_frame(b,c.sp,4,0xbc,0x42) ||
            !stage_zero_frame(b,c.sp,6,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,c.sp,4)) return false;
    } else if (c.pc>=0x4f31u && c.pc<=0x4f47u) {
        if (!stage_zero_frame(b,c.sp,0,0x13,0x4f) ||
            !stage_zero_frame(b,c.sp,2,0x18,0x49) || !theron_v1_native_stage_root_frame(b,c.sp,4))
            return false;
    } else if (c.pc==0x4f11u) {
        if (!stage_zero_frame(b,c.sp,0,0x18,0x49) || !theron_v1_native_stage_root_frame(b,c.sp,2))
            return false;
    } else if (c.pc>=0x4f14u && c.pc<=0x4f22u) {
        if (!stage_zero_frame(b,c.sp,0,0x18,0x49) || !theron_v1_native_stage_root_frame(b,c.sp,2))
            return false;
    } else if (!theron_v1_native_stage_root_frame(b,c.sp,0)) return false;
    unsigned n=0;
    switch(c.pc) {
    case 0x4910:
        if (!boot_call(b,&c,0x4912,0x3177)) return false;
        n=7; break;
    case 0x3177: case 0x317a: case 0x317d:
        if (!wr(b,(uint16_t)(0x300bu+(c.pc-0x3177u)/3u),0)) return false;
        c.pc+=3; n=5; break;
    case 0x3180:
        if (!boot_return(b,&c,0x4912)) return false;
        n=7; break;
    case 0x4916:
        if (!boot_call(b,&c,0x4918,0x4f11)) return false;
        n=7; break;
    case 0x4919: c.pc=0x4913; n=4; break;
    case 0x4913: c.pc=0x40f1; n=4; break;
    case 0x40f1: c.a=1; nz(&c,c.a); c.pc=0x40f3; n=2; break;
    case 0x40f3: c.pc=0x40e4; n=4; break;
    case 0x4f11:
        if (!boot_call(b,&c,0x4f13,0x4f31)) return false;
        n=7; break;
    case 0x4f14: c.y=0; ++c.pc; n=2; break; /* CLY */
    case 0x4f15: c.a=0; ++c.pc; n=2; break; /* CLA */
    case 0x4f16: case 0x4f1b: case 0x4f20: {
        if (!rd(b,0x2000,&lo) || !rd(b,0x2001,&hi)) return false;
        uint16_t a=(uint16_t)((lo|((uint16_t)hi<<8))+(c.pc==0x4f16 ? 0u : c.y));
        if (a<0x2000u || a>=0xc000u || !wr(b,a,c.a)) return false;
        c.pc+=2; n=7; break;
    }
    case 0x4f18: case 0x4f1d: case 0x4f42: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4f19: case 0x4f1e: case 0x4f31: case 0x4f35:
        c.a=c.pc==0x4f19 ? 0 : c.pc==0x4f1e ? 0x60 : c.pc==0x4f31 ? 0x7c : 0x4d;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4f33: case 0x4f37: case 0x4f40: case 0x4f45:
        if (!wr(b,(uint16_t)(0x2000u|(c.pc==0x4f33 ? 2 : c.pc==0x4f37 ? 3 :
                c.pc==0x4f40 ? 0 : 1)),c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x4f39:
        if (!rd(b,0x4d7b,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4f3c:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4f3d: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4f3e: case 0x4f43:
        if (!rd(b,0x2002,&lo) || !rd(b,0x2003,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4f47:
        if (!boot_return(b,&c,stage_zero_frame(b,c.sp,0,0xeb,0x4b) ? 0x4beb : 0x4f13)) return false;
        n=7; break;
    case 0x4f22:
        if (!boot_return(b,&c,0x4918)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The stage calls the game bank trampoline with index 2 or 3. The
 * System Card byte read at $FFF5 by $3AA3 is $80 on the supported
 * boot path. Its game-bank base is already established by MPR2 at
 * the caller. Use that live mapping so no firmware ROM is required. */
bool theron_v1_native_stage_far_owns(uint16_t pc)
{
    switch(pc) {
    case 0x45f0: case 0x45f2: case 0x45f5: case 0x460f: case 0x4612: case 0x4615: case 0x4617: case 0x461a:
    case 0x4647: case 0x4649: case 0x464c: case 0x464f: case 0x4651:
    case 0x3aa0: case 0x3aa1: case 0x3aa3: case 0x3aa6: case 0x3aa8:
    case 0x3aab: case 0x3aad: case 0x3aae: case 0x3ab0: case 0x3ab1:
    case 0x3ab3: case 0x3ab4: case 0x3ab6:
    case 0x3ab7: case 0x3ab8: case 0x3abb: case 0x3abc: case 0x3abe:
    case 0x3ac1: case 0x3ac4: case 0x3ac7: case 0x3ac9: case 0x3acb:
    case 0x3acc: case 0x3ace: case 0x3acf: case 0x3ad0: case 0x3ad1:
    case 0x3aba: case 0x3abd: case 0x3ac0: case 0x3ac3: case 0x3ac6:
    case 0x3ad2: case 0x3ad5: case 0x3ad6: case 0x3ad8: case 0x3ad9:
    case 0x3adb: case 0x3adc: case 0x3ade: case 0x3adf: case 0x3ae1:
    case 0x3ae2: case 0x3ae4: return true;
    default: return false;
    }
}
/* The trampoline preserves the wrapper return and its source caller. */
/* A cursor update saves its indexed slot between the BSR and the
 * $6E80/$6E88 call. The byte is data, not a return address. */
bool theron_v1_native_stage_far_cursor_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off,uint16_t wrapper)
{
    static const struct { uint16_t inner,caller; uint8_t delta; } frames[]={
        {0x6e1d,0x6dd9,0x30},{0x6e1d,0x6dea,0x1f},
        {0x6e21,0x6dd9,0x30},{0x6e21,0x6dea,0x1f},
        {0x6e38,0x6de1,0x41},{0x6e38,0x6df2,0x30},
        {0x6e3c,0x6de1,0x41},{0x6e3c,0x6df2,0x30}
    };
    if (!b || !b->bound || b->mpr[1]!=0xf8 ||
        (wrapper!=0x6e86u && wrapper!=0x6e8eu)) return false;
    TheronV1SceneColdMappedBus source=*b;
    if (b->mpr[3]!=0x81) {
        /* The far trampoline saves bank $81 beneath its own return
         * while mapping $68. Read the caller through that saved bank. */
        if (b->mpr[2]!=0x82 || b->mpr[3]!=0x68 || off<4u ||
            !stage_zero_frame(b,sp,off-4u,0x81,0x80)) return false;
        source.mpr[3]=0x81;
    }
    for (unsigned i=0;i<sizeof frames/sizeof frames[0];i++) {
        uint16_t inner=frames[i].inner,caller=frames[i].caller;
        unsigned saved=wrapper==0x6e86u ? 1u : 0u;
        if ((wrapper==0x6e86u ? (inner!=0x6e1du && inner!=0x6e38u) :
                (inner!=0x6e21u && inner!=0x6e3cu)) ||
            !stage_zero_frame(b,sp,off,(uint8_t)inner,(uint8_t)(inner>>8)) ||
            !stage_zero_frame(b,sp,off+2u+saved,(uint8_t)caller,(uint8_t)(caller>>8)) ||
            !stage_zero_frame(b,sp,off+4u+saved,0x2a,0x43) ||
            !stage_zero_frame(b,sp,off+8u+saved,0xbc,0x42) ||
            !stage_zero_frame(b,sp,off+10u+saved,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,sp,off+8u+saved)) continue;
        uint8_t op,delta;
        if (!rd(&source,(uint16_t)(caller-1u),&op) || op!=0x44 ||
            !rd(&source,caller,&delta) || delta!=frames[i].delta) return false;
        static const uint8_t calls[]={0x20,0x80,0x6e,0x68,0x20,0x88,0x6e};
        uint16_t start=inner<0x6e30u ? 0x6e1bu : 0x6e36u;
        for (unsigned j=0;j<sizeof calls;j++)
            if (!rd(&source,(uint16_t)(start+j),&op) || op!=calls[j]) return false;
        return true;
    }
    return false;
}

static bool stage_far_pad_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    if ((stage_zero_frame(b,sp,off,0x86,0x6e) &&
            theron_v1_native_stage_far_cursor_frame(b,sp,off+2u,0x6e86)) ||
        (stage_zero_frame(b,sp,off,0x8e,0x6e) &&
            theron_v1_native_stage_far_cursor_frame(b,sp,off+2u,0x6e8e))) return true;
    static const struct { uint16_t wrapper,caller; } pairs[]={
        {0x6e86,0x6db4},{0x6e8e,0x6db9},
        {0x6e86,0x6e5d},{0x6e86,0x6e6c},{0x6e86,0x6e76},
        {0x6e8e,0x6e61},{0x6e8e,0x6e70},{0x6e8e,0x6e7e},{0x6e96,0x6e7a}
    };
    for (unsigned i=0;i<sizeof pairs/sizeof pairs[0];i++) {
        uint16_t w=pairs[i].wrapper, c=pairs[i].caller;
        if (!stage_zero_frame(b,sp,off,(uint8_t)w,(uint8_t)(w>>8)) ||
            !stage_zero_frame(b,sp,off+2u,(uint8_t)c,(uint8_t)(c>>8))) continue;
        if (!stage_zero_frame(b,sp,off+4u,0x2a,0x43)) return false;
        if (c==0x6db4 || c==0x6db9)
            return stage_zero_frame(b,sp,off+8u,0xbc,0x42) &&
                stage_zero_frame(b,sp,off+10u,0x9c,0x42) &&
                theron_v1_native_stage_root_frame(b,sp,off+8u);
        return theron_v1_native_stage_root_frame(b,sp,off+8u);
    }
    return false;
}
bool theron_v1_native_stage_far_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t ram[]={
        0x18,0xa9,0x02,0x6d,0xf5,0xff,0x53,0x04,0xad,0x09,0x30,
        0x53,0x08,0x1a,0x53,0x10,0x1a,0x53,0x20,0x1a,0x53,0x40,0x60,
        0xa8,0x43,0x04,0x48,0x43,0x08,0x48,0x43,0x10,0x48,0x43,0x20,
        0x48,0x43,0x40,0x48,0x44,0xd7,0xa2,0x3a,0xda,0xa2,0xd4,0xda,
        0x98,0x0a,0xaa,0x7c,0xe5,0x3a,0x68,0x53,0x40,0x68,0x53,0x20,
        0x68,0x53,0x10,0x68,0x53,0x08,0x68,0x53,0x04,0x60};
    static const uint8_t call[]={0xa9,0x02,0x20,0xb7,0x3a,0x4c,0xf1,0x40,
        0xa9,0x03,0x80,0xf6};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_far_owns(cpu->pc)) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof ram;i++)
        if (!rd(b,(uint16_t)(0x3aa0u+i),&v) || v!=ram[i]) return false;
    static const uint8_t call7[]={0xa9,0x07,0x20,0xb7,0x3a,0x4c,0xf1,0x40};
    if (cpu->pc==0x45f0u || cpu->pc==0x45f2u || cpu->pc==0x45f5u) {
        static const uint8_t call6[]={0xa9,0x06,0x20,0xb7,0x3a,0x4c,0xf1,0x40};
        if (b->mpr[2]!=0x80 || !theron_v1_native_stage_root_frame(b,cpu->sp,0))
            return false;
        for (unsigned i=0;i<sizeof call6;i++)
            if (!rd(b,(uint16_t)(0x45f0u+i),&v) || v!=call6[i]) return false;
    } else if (cpu->pc==0x460fu || cpu->pc==0x4612u) {
        static const uint8_t call8[]={0x20,0xb7,0x3a,0x4c,0xf9,0x40};
        if (b->mpr[2]!=0x80 || !theron_v1_native_stage_root_frame(b,cpu->sp,0))
            return false;
        for (unsigned i=0;i<sizeof call8;i++)
            if (!rd(b,(uint16_t)(0x460fu+i),&v) || v!=call8[i]) return false;
    } else if (cpu->pc>=0x4615u && cpu->pc<=0x461au) {
        if (b->mpr[2]!=0x80 || !theron_v1_native_stage_root_frame(b,cpu->sp,0)) return false;
        for (unsigned i=0;i<sizeof call7;i++)
            if (!rd(b,(uint16_t)(0x4615u+i),&v) || v!=call7[i]) return false;
    } else if (cpu->pc>=0x4647u && cpu->pc<=0x4651u) {
        if (b->mpr[2]!=0x80 || !theron_v1_native_stage_root_frame(b,cpu->sp,0)) return false;
        for (unsigned i=0;i<sizeof call;i++)
            if (!rd(b,(uint16_t)(0x4647u+i),&v) || v!=call[i]) return false;
    } else {
        unsigned saved=0;
        switch(cpu->pc) {
        case 0x3abb: case 0x3abd: saved=1; break;
        case 0x3abe: case 0x3ac0: saved=2; break;
        case 0x3ac1: case 0x3ac3: saved=3; break;
        case 0x3ac4: case 0x3ac6: saved=4; break;
        case 0x3ac7: case 0x3ac9: case 0x3acb: saved=5; break;
        case 0x3acc: case 0x3ace: saved=6; break;
        case 0x3acf: case 0x3ad0: case 0x3ad1: case 0x3ad2: saved=7; break;
        default: break;
        }
        /* At TAM3 the restored bank has been popped into A but is
         * not yet visible in the live mapping. Validate the caller
         * through that pending source mapping without changing the bus. */
        TheronV1SceneColdMappedBus frame_view=*b;
        if (cpu->pc==0x3adfu && cpu->a==0x81 && b->mpr[2]==0x82 &&
            b->mpr[3]==0x68 && (stage_zero_frame(b,cpu->sp,0,0x80,0x86) ||
                stage_zero_frame(b,cpu->sp,0,0x80,0x8e))) {
            frame_view.mpr[3]=0x81;
        }
        if (cpu->pc>=0x3ad5u) {
            switch(cpu->pc) {
            case 0x3ad5: saved=5; break;
            case 0x3ad6: case 0x3ad8: saved=4; break;
            case 0x3ad9: case 0x3adb: saved=3; break;
            case 0x3adc: case 0x3ade: saved=2; break;
            case 0x3adf: case 0x3ae1: saved=1; break;
            default: saved=0; break;
            }
        }
        if (cpu->pc>=0x3aa0u && cpu->pc<=0x3ab6u) {
            if (!stage_zero_frame(b,cpu->sp,0,0xc8,0x3a)) return false;
            saved=7;
        }
        if ((!stage_zero_frame(b,cpu->sp,saved,0xf4,0x45) &&
             !stage_zero_frame(b,cpu->sp,saved,0x11,0x46) &&
             !stage_zero_frame(b,cpu->sp,saved,0x4b,0x46) &&
             !stage_zero_frame(b,cpu->sp,saved,0x43,0x46) &&
             !stage_zero_frame(b,cpu->sp,saved,0x19,0x46) &&
             !stage_zero_frame(b,cpu->sp,saved,0x42,0x44) &&
             !stage_zero_frame(b,cpu->sp,saved,0xe7,0x45) &&
             !stage_zero_frame(b,cpu->sp,saved,0xb9,0x44) &&
             !stage_zero_frame(b,cpu->sp,saved,0xc6,0x44) &&
             !stage_zero_frame(b,cpu->sp,saved,0xd1,0x44) &&
             !stage_zero_frame(b,cpu->sp,saved,0xdc,0x44) &&
             !stage_zero_frame(b,cpu->sp,saved,0xe3,0x44) &&
             !stage_zero_frame(b,cpu->sp,saved,0x6f,0x43) &&
             !stage_zero_frame(b,cpu->sp,saved,0x5d,0x43) &&
             !stage_far_pad_frame(&frame_view,cpu->sp,saved)) ||
            (!stage_far_pad_frame(&frame_view,cpu->sp,saved) &&
             !theron_v1_native_stage_root_frame(&frame_view,cpu->sp,saved+2u))) return false;
        if (stage_zero_frame(b,cpu->sp,saved,0x5d,0x43)) {
            TheronV1SceneColdMappedBus source=*b;
            source.mpr[2]=0x80;
            static const uint8_t caller[]={0x20,0xb7,0x3a,0x4c,0x01,0x41};
            for (unsigned i=0;i<sizeof caller;i++)
                if (!rd(&source,(uint16_t)(0x435bu+i),&v) || v!=caller[i]) return false;
        }
        if (stage_zero_frame(b,cpu->sp,saved,0x6f,0x43)) {
            TheronV1SceneColdMappedBus source=*b;
            source.mpr[2]=0x80;
            static const uint8_t caller[]={0x20,0xb7,0x3a,0x4c,0xf9,0x40};
            for (unsigned i=0;i<sizeof caller;i++)
                if (!rd(&source,(uint16_t)(0x436du+i),&v) || v!=caller[i]) return false;
        }
        if (b->mpr[2]==0x80 && stage_zero_frame(b,cpu->sp,saved,0xb9,0x44)) {
            static const uint8_t caller[]={0x20,0xb7,0x3a,0x4c,0x05,0x41};
            for (unsigned i=0;i<sizeof caller;i++)
                if (!rd(b,(uint16_t)(0x44b7u+i),&v) || v!=caller[i]) return false;
        }
        static const uint16_t scene_returns[]={0x44c6,0x44d1,0x44dc,0x44e3,0x46c1};
        if (b->mpr[2]==0x80) for (unsigned j=0;j<sizeof scene_returns/sizeof scene_returns[0];j++) {
            uint16_t ret=scene_returns[j];
            if (stage_zero_frame(b,cpu->sp,saved,(uint8_t)ret,(uint8_t)(ret>>8))) {
                if (b->mpr[3]!=0x81 || !stage_zero_frame(b,cpu->sp,saved+2,0xbc,0x42) ||
                    !stage_zero_frame(b,cpu->sp,saved+4,0x9c,0x42)) return false;
                for (unsigned k=0;k<3;k++)
                    if (!rd(b,(uint16_t)(ret-2u+k),&v) ||
                        v!=(k==0 ? 0x20 : k==1 ? 0xb7 : 0x3a)) return false;
            }
        }
        if (b->mpr[2]==0x80 && stage_zero_frame(b,cpu->sp,saved,0xe7,0x45)) {
            static const uint8_t caller[]={0x20,0xb7,0x3a,0x4c,0xf5,0x40};
            for (unsigned i=0;i<sizeof caller;i++)
                if (!rd(b,(uint16_t)(0x45e5u+i),&v) || v!=caller[i]) return false;
        }
        if (b->mpr[2]==0x80 && stage_zero_frame(b,cpu->sp,saved,0x43,0x46)) {
            static const uint8_t caller[]={0x20,0xb7,0x3a,0x4c,0xf5,0x40};
            for (unsigned i=0;i<sizeof caller;i++)
                if (!rd(b,(uint16_t)(0x4641u+i),&v) || v!=caller[i]) return false;
        }
        if (b->mpr[2]==0x80 && stage_zero_frame(b,cpu->sp,saved,0x42,0x44)) {
            static const uint8_t caller[]={0x20,0xb7,0x3a,0x4c,0xf5,0x40};
            for (unsigned i=0;i<sizeof caller;i++)
                if (!rd(b,(uint16_t)(0x4440u+i),&v) || v!=caller[i]) return false;
        }
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(c.pc) {
    case 0x45f0: c.a=6; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x45f2:
        if (!boot_call(b,&c,0x45f4,0x3ab7)) return false;
        n=7; break;
    case 0x45f5: c.pc=0x40f1; n=4; break;
    case 0x460f:
        if (!boot_call(b,&c,0x4611,0x3ab7)) return false;
        n=7; break;
    case 0x4612: c.pc=0x40f9; n=4; break;
    case 0x4615: case 0x4647: case 0x464f:
        c.a=c.pc==0x4615 ? 7 : c.pc==0x4647 ? 2 : 3; nz(&c,c.a);
        c.pc+=2; n=2; break;
    case 0x4651: c.pc=0x4649; n=4; break;
    case 0x4617:
        if (!boot_call(b,&c,0x4619,0x3ab7)) return false;
        n=7; break;
    case 0x4649:
        if (!boot_call(b,&c,0x464b,0x3ab7)) return false;
        n=7; break;
    case 0x461a: case 0x464c: c.pc=0x40f1; n=4; break;
    case 0x3ab7: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x3ab8: case 0x3abb: case 0x3abe: case 0x3ac1: case 0x3ac4: {
        unsigned k=c.pc==0x3ab8 ? 2u : c.pc==0x3abb ? 3u :
            c.pc==0x3abe ? 4u : c.pc==0x3ac1 ? 5u : 6u;
        c.a=b->mpr[k]; c.pc+=2; n=4; break;
    }
    case 0x3aba: case 0x3abd: case 0x3ac0: case 0x3ac3: case 0x3ac6:
        if (!boot_push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0x3ac7:
        if (!boot_call(b,&c,0x3ac8,0x3aa0)) return false;
        n=8; break;
    case 0x3aa0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3aa1: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3aa3:
        if (b->mpr[2]!=0x80) return false;
        adc(&c,b->mpr[2]); c.pc+=3; n=5; break;
    case 0x3aa6: b->mpr[2]=c.a; c.pc+=2; n=5; break;
    case 0x3aa8:
        if (!rd(b,0x3009,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3aab: case 0x3aae: case 0x3ab1: case 0x3ab4: {
        unsigned k=c.pc==0x3aab ? 3u : c.pc==0x3aae ? 4u :
            c.pc==0x3ab1 ? 5u : 6u;
        b->mpr[k]=c.a; c.pc+=2; n=5; break;
    }
    case 0x3aad: case 0x3ab0: case 0x3ab3:
        ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x3ab6:
        if (!boot_return(b,&c,0x3ac8)) return false;
        n=7; break;
    case 0x3ac9: case 0x3acc:
        c.x=c.pc==0x3ac9 ? 0x3a : 0xd4; nz(&c,c.x);
        c.pc+=2; n=2; break;
    case 0x3acb: case 0x3ace:
        if (!boot_push(b,&c,c.x)) return false;
        ++c.pc; n=3; break;
    case 0x3acf: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x3ad0:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x3ad1: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x3ad5: case 0x3ad8: case 0x3adb: case 0x3ade: case 0x3ae1:
        if (!boot_pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x3ad6: case 0x3ad9: case 0x3adc: case 0x3adf: case 0x3ae2: {
        unsigned k=c.pc==0x3ad6 ? 6u : c.pc==0x3ad9 ? 5u :
            c.pc==0x3adc ? 4u : c.pc==0x3adf ? 3u : 2u;
        b->mpr[k]=c.a; c.pc+=2; n=5; break;
    }
    case 0x3ae4:
        if (stage_far_pad_frame(b,c.sp,0)) {
            uint8_t l,h;
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&l) ||
                !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&h) ||
                !boot_return(b,&c,(uint16_t)(l|((uint16_t)h<<8)))) return false;
        } else if (stage_zero_frame(b,c.sp,0,0x5d,0x43)) {
            if (!boot_return(b,&c,0x435d)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0x6f,0x43)) {
            if (!boot_return(b,&c,0x436f)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xc1,0x46)) {
            if (!boot_return(b,&c,0x46c1)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0x19,0x46)) {
            if (!boot_return(b,&c,0x4619)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xb9,0x44)) {
            if (!boot_return(b,&c,0x44b9)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xc6,0x44)) {
            if (!boot_return(b,&c,0x44c6)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xd1,0x44)) {
            if (!boot_return(b,&c,0x44d1)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xdc,0x44)) {
            if (!boot_return(b,&c,0x44dc)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xe3,0x44)) {
            if (!boot_return(b,&c,0x44e3)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xe7,0x45)) {
            if (!boot_return(b,&c,0x45e7)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0x42,0x44)) {
            if (!boot_return(b,&c,0x4442)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0xf4,0x45)) {
            if (!boot_return(b,&c,0x45f4)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0x43,0x46)) {
            if (!boot_return(b,&c,0x4643)) return false;
        } else if (stage_zero_frame(b,c.sp,0,0x11,0x46)) {
            if (!boot_return(b,&c,0x4611)) return false;
        } else if (!boot_return(b,&c,0x464b)) return false;
        n=7; break;
    case 0x3ad2:
        if ((c.x!=0 && c.x!=2 && c.x!=4 && c.x!=6 && c.x!=8 && c.x!=10 && c.x!=12 && c.x!=14 && c.x!=16 && c.x!=18 && c.x!=20 && c.x!=24 && c.x!=26 && c.x!=28 && c.x!=32 && c.x!=34 && c.x!=40) || !rd(b,(uint16_t)(0x3ae5u+c.x),&lo) ||
            !rd(b,(uint16_t)(0x3ae6u+c.x),&hi)) return false;
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8));
        if (c.pc!=(c.x==0 ? 0x4000 : c.x==2 ? 0x45b1 : c.x==4 ? 0x4860 : c.x==6 ? 0x4875 : c.x==8 ? 0x40c4 : c.x==10 ? 0x4c16 : c.x==12 ? 0x4cbf : c.x==14 ? 0x4ce3 : c.x==16 ? 0x4cfe : c.x==18 ? 0x4d3f : c.x==20 ? 0x4d55 : c.x==24 ? 0x4dbb : c.x==26 ? 0x4dc2 : c.x==28 ? 0x4dc8 : c.x==32 ? 0x48af : c.x==40 ? 0x40bc : 0x5732)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The nested stage dispatcher uses the same bank setup as the initial
 * dispatcher. The source reads the SysCard bank byte at $FFF5. */
bool theron_v1_native_stage_scan_entry_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xf7,0x4a,0x20,0x63,0xe0};
    static const uint8_t bank[]={0x18,0xad,0xf5,0xff,0x69,0x01,0x53,0x08,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof call;i++)
        if (!rd(b,(uint16_t)(0x40ccu+i),&v) || v!=call[i]) return false;
    for (unsigned i=0;i<sizeof bank;i++)
        if (!rd(b,(uint16_t)(0x4af7u+i),&v) || v!=bank[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc==0x40ccu) {
        if (!theron_v1_native_stage_root_frame(b,c.sp,0) || !boot_call(b,&c,0x40ce,0x4af7)) return false;
        n=7;
    } else {
        if (c.pc!=0x4af7u && c.pc!=0x4af8u && c.pc!=0x4afbu &&
            c.pc!=0x4afdu && c.pc!=0x4affu) return false;
        if (!stage_zero_frame(b,c.sp,0,0xce,0x40) || !theron_v1_native_stage_root_frame(b,c.sp,2))
            return false;
        switch(c.pc) {
        case 0x4af7: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x4af8:
            if (b->storage.system_rom && (!rd(b,0xfff5,&v) || v!=0x80)) return false;
            c.a=0x80; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4afb: adc(&c,1); c.pc+=2; n=2; break;
        case 0x4afd: b->mpr[3]=c.a; c.pc+=2; n=5; break;
        default: if (!boot_return(b,&c,0x40ce)) return false; n=7; break;
        }
    }
    *cpu=c; *cycles=n; return true;
}

/* The $445F stage writes three source bytes to the transfer descriptor,
 * calls the shared $4F5E service, and advances the stream by four bytes. */
bool theron_v1_native_stage_descriptor_owns(uint16_t pc)
{
    switch(pc) {
    case 0x445f: case 0x4460: case 0x4462: case 0x4465: case 0x4466:
    case 0x4468: case 0x446b: case 0x446e: case 0x446f: case 0x4471:
    case 0x4474: case 0x4477: case 0x4479: case 0x447c:
    case 0x40fd: case 0x40ff: case 0x49d1: case 0x49db: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_descriptor_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc8,0xb1,0x1c,0x8d,0xc2,0x4e,
        0xc8,0xb1,0x1c,0x8d,0xc3,0x4e,0x8d,0x31,0x44,
        0xc8,0xb1,0x1c,0x8d,0xc4,0x4e,0x8d,0x32,0x44,
        0xa9,0x09,0x20,0x5e,0x4f,0x4c,0xfd,0x40};
    static const uint8_t advance[]={0xa9,0x04,0x80,0xe3};
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0x49d1u || cpu->pc==0x49dbu)) {
        static const uint8_t tail[]={0x80,0x08,0x44,0x0c,0x20,0xd2,0x4b,
            0x4c,0xf5,0x40,0x4c,0xfd,0x40};
        uint8_t v;
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[4]!=0x69 ||
            b->mpr[5]!=0x6a || b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
            !stage_zero_frame(b,cpu->sp,0,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,2,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,6)) return false;
        for (unsigned i=0;i<sizeof tail;i++)
            if (!rd(b,(uint16_t)(0x49d1u+i),&v) || v!=tail[i]) return false;
        cpu->pc=cpu->pc==0x49d1u ? 0x49dbu : 0x40fdu;
        *cycles=4; return true;
    }
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_native_stage_descriptor_owns(cpu->pc) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,0)) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++) {
        if (!rd(b,(uint16_t)(0x445fu+i),&v)) return false;
        if (v!=code[i]) return false;
    }
    for (unsigned i=0;i<sizeof advance;i++)
        if (!rd(b,(uint16_t)(0x40fdu+i),&v) || v!=advance[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(c.pc) {
    case 0x445f: case 0x4465: case 0x446e:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4460: case 0x4466: case 0x446f:
        if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4462: case 0x4468: case 0x446b: case 0x4471: case 0x4474:
        if (!wr(b,c.pc==0x4462 ? 0x4ec2 : c.pc==0x4468 ? 0x4ec3 :
            c.pc==0x446b ? 0x4431 : c.pc==0x4471 ? 0x4ec4 : 0x4432,c.a))
            return false;
        c.pc+=3; n=5; break;
    case 0x4477: c.a=9; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4479:
        if (!boot_call(b,&c,0x447b,0x4f5e)) return false;
        n=7; break;
    case 0x447c: c.pc=0x40fd; n=4; break;
    case 0x40fd: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x40ff: c.pc=0x40e4; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The stage $4615 far call enters this bank-$82 routine. Its
 * initialization uses the same $5111 and $50F6 helpers as the IRQ path. */
/* The selector's sprite slot commands use a shared live pointer setup.
 * The third command polls the addressed byte and remains interruptible. */
static bool stage_sprite_slot_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x44,0x12,0xa9,0x01,0x91,0x00,0x60,
        0x44,0x0b,0x62,0x91,0x00,0x60,0x44,0x05,0xb1,0x00,0xd0,0xfc,0x60,
        0xa9,0xdb,0x85,0x00,0xa9,0x4d,0x85,0x01,0xa4,0x0e,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0)
        return false;
    bool sub=cpu->pc>=0x4dcf && cpu->pc<=0x4dd9;
    if (sub && !stage_zero_frame(b,cpu->sp,0,0xbc,0x4d) &&
        !stage_zero_frame(b,cpu->sp,0,0xc3,0x4d) &&
        !stage_zero_frame(b,cpu->sp,0,0xc9,0x4d)) return false;
    unsigned off=sub ? 2u : 0u;
    if (!stage_zero_frame(b,cpu->sp,off,0xd4,0x3a) ||
        (!(stage_zero_frame(b,cpu->sp,off+7,0x43,0x46) &&
           theron_v1_native_stage_root_frame(b,cpu->sp,off+9)) &&
         !stage_far_pad_frame(b,cpu->sp,off+7))) return false;
    uint8_t v;
    for(unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4dbbu+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x4dbb: case 0x4dc2: case 0x4dc8:
        if (!boot_call(b,&c,(uint16_t)(c.pc+1u),0x4dcf)) return false;
        n=8; break;
    case 0x4dbd: case 0x4dcf: case 0x4dd3:
        c.a=c.pc==0x4dbd ? 1 : c.pc==0x4dcf ? 0xdb : 0x4d;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4dbf: case 0x4dca: {
        if (c.pc==0x4dbf) {
            uint8_t lo,hi;
            if (!rd(b,0x2000,&lo) || !rd(b,0x2001,&hi) ||
                !wr(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)) return false;
        } else {
            if (!indirect(b,0,c.y,&c.a)) return false;
            nz(&c,c.a);
        }
        c.pc+=2; n=7; break;
    }
    case 0x4dc4: c.a=0; ++c.pc; n=2; break;
    case 0x4dc5: {
        uint8_t lo,hi;
        if (!rd(b,0x2000,&lo) || !rd(b,0x2001,&hi) ||
            !wr(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)) return false;
        c.pc+=2; n=7; break;
    }
    case 0x4dcc:
        if (!(c.p&2u)) {c.pc=0x4dca;n=4;} else {c.pc+=2;n=2;} break;
    case 0x4dd1: case 0x4dd5:
        if (!wr(b,c.pc==0x4dd1 ? 0x2000 : 0x2001,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x4dd7:
        if (!rd(b,0x200e,&c.y)) return false;
        nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x4dd9:
        if (!boot_return(b,&c,stage_zero_frame(b,c.sp,0,0xbc,0x4d) ? 0x4dbc :
            stage_zero_frame(b,c.sp,0,0xc3,0x4d) ? 0x4dc3 : 0x4dc9)) return false;
        n=7; break;
    case 0x4dc1: case 0x4dc7: case 0x4dce:
        if (!boot_return(b,&c,0x3ad4)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_stage_far_work_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4dbb: case 0x4dbd: case 0x4dbf: case 0x4dc1: case 0x4dc2:
    case 0x4dc4: case 0x4dc5: case 0x4dc7: case 0x4dc8: case 0x4dca:
    case 0x4dcc: case 0x4dce: case 0x4dcf: case 0x4dd1: case 0x4dd3:
    case 0x4dd5: case 0x4dd7: case 0x4dd9: return true;
    case 0x4ce3: case 0x4ce5: case 0x4ce8: case 0x4ceb: case 0x4cee:
    case 0x4cf1: case 0x4cf3: case 0x4cf6: case 0x4cfd: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_far_work_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (cpu && cpu->pc>=0x4dbb && cpu->pc<=0x4dd9)
        return stage_sprite_slot_step(b,cpu,cycles);

    static const uint8_t code[]={0xc6,0x5a,0x9c,0xda,0x4d,0x20,0x11,0x51,
        0x20,0xf6,0x50,0x9c,0xd9,0x27,0x64,0x5a,0x9c,0xef,0x4d,
        0x73,0xef,0x4d,0xf0,0x4d,0xff,0x00,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_far_work_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,7,0x19,0x46) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,9)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4ce3u+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x4ce3:
        if (!rd(b,0x205a,&v) || !wr(b,0x205a,--v)) return false;
        nz(&c,v); c.pc=0x4ce5; n=6; break;
    case 0x4ce5:
        if (!wr(b,0x4dda,0)) return false;
        c.pc=0x4ce8; n=5; break;
    case 0x4ce8:
        if (!boot_call(b,&c,0x4cea,0x5111)) return false;
        n=7; break;
    case 0x4ceb:
        if (!boot_call(b,&c,0x4ced,0x50f6)) return false;
        n=7; break;
    case 0x4cee: case 0x4cf1: case 0x4cf3:
        if (!wr(b,c.pc==0x4cee ? 0x27d9 : c.pc==0x4cf1 ? 0x205a : 0x4def,0))
            return false;
        c.pc+=c.pc==0x4cf1 ? 2u : 3u; n=c.pc==0x4cf3 ? 4u : 5u; break;
    case 0x4cf6:
        if (!boot_push(b,&c,c.y) || !boot_push(b,&c,c.a) || !boot_push(b,&c,c.x))
            return false;
        for (unsigned i=0;i<255u;i++)
            if (!rd(b,(uint16_t)(0x4defu+i),&v) ||
                !wr(b,(uint16_t)(0x4df0u+i),v)) return false;
        if (!boot_pop(b,&c,&c.x) || !boot_pop(b,&c,&c.a) || !boot_pop(b,&c,&c.y))
            return false;
        c.pc=0x4cfd; n=17u+6u*255u; break;
    case 0x4cfd:
        if (!boot_return(b,&c,0x3ad4)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4973 is the stage stream flag reader in bank $80. The same
 * logical address in another bank belongs to a different routine. */
bool theron_v1_native_stage_flags_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4973: case 0x4974: case 0x4976: case 0x4978: case 0x4979:
    case 0x497b: case 0x497e: case 0x497f: case 0x4981: case 0x4984:
    case 0x4987: case 0x4989: case 0x498c: case 0x498e: case 0x4991: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_flags_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc8,0xb1,0x1c,0xd0,0x16,0xc8,0xb1,0x1c,
        0x8d,0xc2,0x27,0xc8,0xb1,0x1c,0x8d,0xc3,0x27,0x9c,0xc6,0x27,
        0xa9,0xff,0x8d,0xc7,0x27,0x80,0x03,0x9c,0xc7,0x27,0x4c,0xfd,0x40};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_flags_owns(cpu->pc) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,0)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4973u+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x4973: case 0x4978: case 0x497e:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4974: case 0x4979: case 0x497f: {
        uint8_t lo,hi;
        if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0x4976: c.pc=(c.p&2u) ? 0x4978 : 0x498e; n=(c.p&2u) ? 2 : 4; break;
    case 0x497b: case 0x4981: case 0x4984: case 0x4989: case 0x498e: {
        uint16_t a=c.pc==0x497b ? 0x27c2 : c.pc==0x4981 ? 0x27c3 :
            c.pc==0x4984 ? 0x27c6 : 0x27c7;
        if (!wr(b,a,(c.pc==0x4984 || c.pc==0x498e) ? 0 : c.a)) return false;
        c.pc+=3; n=5; break;
    }
    case 0x4987: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x498c: c.pc=0x4991; n=4; break;
    case 0x4991: c.pc=0x40fd; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Bank $80 stage command $49D3. The nested table lookup is shared by
 * $4F48 and $4F5E. Keep the stream, pointer and return frames on the live bus. */
static bool stage49_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==ret;
}
bool theron_v1_native_stage_49d3_owns(uint16_t pc)
{
    switch(pc) {
    case 0x49ab: case 0x49ad: case 0x49af: case 0x49b2:
    case 0x49b4: case 0x49b6: case 0x49b9:
    case 0x4c00: case 0x4c03: case 0x4c06: case 0x4c09: case 0x4c0c:
    case 0x4c0e: case 0x4c11: case 0x4c13: case 0x4c16:
    case 0x49d3: case 0x49d5: case 0x49d8: case 0x49de: case 0x4a14: case 0x4a16:
    case 0x4a19:
    case 0x4a1b: case 0x4a1d: case 0x4a1e: case 0x4a20:
    case 0x4a23: case 0x4a24: case 0x4a26: case 0x4a29: case 0x4a2a:
    case 0x4a2c: case 0x4a2f: case 0x4a31: case 0x4a34: case 0x4a36:
    case 0x4a39:
    case 0x34e1: case 0x34e4: case 0x34e7:
    case 0x4c17: case 0x4c1a: case 0x4c1d: case 0x4c1f:
    case 0x4c22: case 0x4c25: case 0x4c27: case 0x4c2a:
    case 0x4c2c: case 0x4c2f:
    case 0x49e1: case 0x49e2: case 0x49e4: case 0x49e7:
    case 0x49fb: case 0x49fd: case 0x49fe: case 0x4a00:
    case 0x4a03: case 0x4a04: case 0x4a06: case 0x4a09:
    case 0x4a0a: case 0x4a0c: case 0x4a0f: case 0x4a12:
    case 0x3221: case 0x3223: case 0x3225: case 0x3227: case 0x3229:
    case 0x33bf: case 0x33c1: case 0x33c4: case 0x33c6: case 0x33c9: case 0x33cb: case 0x33ce: case 0x33d0:
    case 0x33d2: case 0x33d4: case 0x33d7: case 0x33d8: case 0x33da: case 0x33dd: case 0x33e0: case 0x33e2:
    case 0x33e5: case 0x33e8: case 0x33ea: case 0x33ed: case 0x33ef: case 0x33f1: case 0x33f3:
    case 0x33f6: case 0x33f8: case 0x33fa: case 0x33fd: case 0x33ff: case 0x3402:
    case 0x33a1: case 0x33a3: case 0x33a4: case 0x33a6:
    case 0x33a8: case 0x33aa: case 0x33ac: case 0x33ad:
    case 0x33af: case 0x33b1: case 0x33b2: case 0x33b4:
    case 0x33b6: case 0x33b7: case 0x33b9: case 0x33ba: case 0x33bd:
    case 0x4c71: case 0x4c74: case 0x4c76: case 0x4c79:
    case 0x4c7b: case 0x4c7d: case 0x4c7f: case 0x4c81:
    case 0x4c83: case 0x4c85: case 0x4c87: case 0x4c89:
    case 0x4c8b: case 0x4c8e: case 0x4c90: case 0x4c93:
    case 0x4c95: case 0x4c97: case 0x4c99: case 0x4c9b: case 0x4c9d:
    case 0x4c62: case 0x4c64: case 0x4c65: case 0x4c67: case 0x4c68:
    case 0x4c6a: case 0x4c6b: case 0x4c6d: case 0x4c6e:
    case 0x4b00: case 0x4b03: case 0x4b05: case 0x4b06:
    case 0x4b08: case 0x4b09: case 0x4b0b: case 0x4b0c: case 0x4b0e:
    case 0x4c49: case 0x4c4c: case 0x4c4d: case 0x4c4e: case 0x4c4f:
    case 0x4c50: case 0x4c51: case 0x4c53: case 0x4c56: case 0x4c59:
    case 0x4c5c: case 0x4c5d: case 0x4c5e: case 0x4c60:
    case 0x4c3b: case 0x4c3c: case 0x4c3e: case 0x4c3f: case 0x4c42: case 0x4c44: case 0x4c46:
    case 0x4bd2: case 0x4bd5: case 0x4bd8: case 0x4bdb:
    case 0x4bdd: case 0x4be0: case 0x4be2: case 0x4be5:
    case 0x4f31: case 0x4f33: case 0x4f35: case 0x4f37:
    case 0x4f39: case 0x4f3c: case 0x4f3d: case 0x4f3e:
    case 0x4f40: case 0x4f42: case 0x4f43: case 0x4f45: case 0x4f47:
    case 0x4f48: case 0x4f4a: case 0x4f4c: case 0x4f4e:
    case 0x4f51: case 0x4f54: case 0x4f55: case 0x4f57:
    case 0x4f5a: case 0x4f5d: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_49d3_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t stream[]={0x44,0x0c,0x20,0xd2,0x4b,0x4c,0xf5,0x40};
    static const uint8_t reader[]={0xc8,0xb1,0x1c,0x8d,0xc2,0x4e,0x60};
    static const uint8_t service[]={0x20,0x48,0x4f,0xad,0x7b,0x4d,
        0x8d,0xc1,0x4e,0xa9,0x03,0x20,0x5e,0x4f,0xb0,0x04,0x20,0xf4,0x4e,0x60};
    static const uint8_t table[]={0xa9,0x7c,0x85,0x02,0xa9,0x4d,0x85,0x03,
        0xad,0x7b,0x4d,0x0a,0xa8,0xb1,0x02,0x85,0x00,0xc8,0xb1,0x02,
        0x85,0x01,0x60,0x44,0xe7,0xa0,0x01,0xb1,0x00,0x8d,0xc3,0x4e,
        0x8d,0x79,0x4d,0xc8,0xb1,0x00,0x8d,0xc4,0x4e,0x8d,0x7a,0x4d,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        (b->mpr[2]!=0x80 &&
         !(cpu->pc>=0x33bfu && cpu->pc<=0x3402u) &&
         !(cpu->pc>=0x33b7u && cpu->pc<=0x33bdu &&
           b->mpr[2]>=0x68u && b->mpr[2]<=0x87u)) ||
        b->mpr[7]!=0 || !theron_v1_native_stage_49d3_owns(cpu->pc)) return false;
    uint16_t pc=cpu->pc;
    /* ID $54 uses the same $49E1 reader as the earlier record paths.
     * Its three stream bytes and $4C3F call belong to the live $80 window. */
    bool record54=pc==0x49fbu || pc==0x49fdu || pc==0x49feu ||
        pc==0x4a00u || pc==0x4a03u || pc==0x4a04u || pc==0x4a06u ||
        pc==0x4a09u || pc==0x4a0au || pc==0x4a0cu ||
        pc==0x4a0fu || pc==0x4a12u;
    bool reader54=(pc==0x49e1u || pc==0x49e2u || pc==0x49e4u || pc==0x49e7u) &&
        stage49_frame(b,cpu->sp,0,0x49fc);
    if (record54 || reader54) {
        static const uint8_t code[]={0x44,0xe4,0xc8,0xb1,0x1c,0x8d,0xc1,0x4e,
            0xc8,0xb1,0x1c,0x8d,0xc5,0x4e,0xc8,0xb1,0x1c,0x8d,0xc6,0x4e,
            0x20,0x3f,0x4c,0x80,0xca};
        unsigned depth=reader54 ? 2u : 0u;
        uint8_t v,lo,hi;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x6d || b->mpr[5]!=0x6e ||
            b->mpr[6]!=0x6f || !stage49_frame(b,cpu->sp,depth,0x42bc) ||
            !stage49_frame(b,cpu->sp,depth+2u,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,depth)) return false;
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x49fbu+j),&v) || v!=code[j]) return false;
        for (unsigned j=0;j<sizeof reader;j++)
            if (!rd(b,(uint16_t)(0x49e1u+j),&v) || v!=reader[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x49fb: if (!boot_call(b,&c,0x49fc,0x49e1)) return false; n=8; break;
        case 0x49e1: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x49e2: case 0x49fe: case 0x4a04: case 0x4a0a:
            if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
                !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x49e4: case 0x4a00: case 0x4a06: case 0x4a0c:
            if (!wr(b,pc==0x49e4 ? 0x4ec2 : pc==0x4a00 ? 0x4ec1 :
                pc==0x4a06 ? 0x4ec5 : 0x4ec6,c.a)) return false;
            c.pc+=3; n=5; break;
        case 0x49e7: if (!boot_return(b,&c,0x49fc)) return false; n=7; break;
        case 0x49fd: case 0x4a03: case 0x4a09:
            ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x4a0f: if (!boot_call(b,&c,0x4a11,0x4c3f)) return false; n=7; break;
        case 0x4a12: c.pc=0x49de; n=4; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* Work-RAM pointer setter called by $4C46 in the selected window. */
    if (pc>=0x3221u && pc<=0x3229u) {
        static const uint8_t code[]={0xa9,0xa3,0x85,0x02,0xa9,0x30,0x85,0x03,0x60};
        uint8_t v;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x6d || b->mpr[5]!=0x6e ||
            b->mpr[6]!=0x6f || !stage49_frame(b,cpu->sp,0,0x4c48) ||
            !stage49_frame(b,cpu->sp,2,0x4a11) ||
            !stage49_frame(b,cpu->sp,4,0x42bc) ||
            !stage49_frame(b,cpu->sp,6,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,4)) return false;
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x3221u+j),&v) || v!=code[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x3221: case 0x3225:
            c.a=pc==0x3221?0xa3:0x30; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x3223: case 0x3227:
            if (!wr(b,pc==0x3223?0x2002:0x2003,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0x3229: if (!boot_return(b,&c,0x4c48)) return false; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* Renderer clipping setup after the dynamic MPR2 selection.
     * $3402 calls the self-modifying TII at $343F. */
    if (pc>=0x33bfu && pc<=0x3402u) {
        static const uint8_t code[]={
            0xa5,0x0e,0x8d,0x40,0x34,0xa5,0x0f,0x8d,0x41,0x34,
            0xa5,0x10,0x8d,0x42,0x34,0xa5,0x11,0x29,0x1f,0x09,
            0x40,0x8d,0x43,0x34,0x38,0xa9,0x00,0xed,0x42,0x34,
            0x8d,0x44,0x34,0xa9,0x60,0xed,0x43,0x34,0x8d,0x45,
            0x34,0xa5,0x13,0xcd,0x45,0x34,0x90,0x07,0xd0,0x05,
            0xa5,0x12,0xcd,0x44,0x34,0xb0,0x0a,0xa5,0x12,0x8d,
            0x44,0x34,0xa5,0x13,0x8d,0x45,0x34,0x44,0x3b};
        static const uint8_t saved[]={0x6f,0x6e,0x6d,0x81};
        uint8_t bank,v,lo,hi;
        if (cpu->y>3u || !rd(b,0x3447u+cpu->y,&v) || !rd(b,0x3008,&lo) ||
            b->mpr[2]!=(uint8_t)(v+lo) || !rd(b,0x3009,&bank) ||
            !stage49_frame(b,cpu->sp,1,0x4c9f) ||
            !stage49_frame(b,cpu->sp,7,0x4a11) ||
            !stage49_frame(b,cpu->sp,9,0x42bc) ||
            !stage49_frame(b,cpu->sp,11,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,9) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&v) || v!=0x80)
            return false;
        for (unsigned j=0;j<4;j++) {
            if (b->mpr[3u+j]!=(uint8_t)(bank+j) ||
                !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+4u+j)),&v) ||
                v!=saved[j]) return false;
        }
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x33bfu+j),&v) || v!=code[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x33bf: case 0x33c4: case 0x33c9: case 0x33ce:
        case 0x33e8: case 0x33f1: case 0x33f8: case 0x33fd:
            lo=pc==0x33bf?0x0e:pc==0x33c4?0x0f:pc==0x33c9?0x10:
                pc==0x33ce?0x11:pc==0x33e8 || pc==0x33fd?0x13:0x12;
            if (!rd(b,(uint16_t)(0x2000u|lo),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x33c1: case 0x33c6: case 0x33cb: case 0x33d4:
        case 0x33dd: case 0x33e5: case 0x33fa: case 0x33ff: {
            uint16_t addr=pc==0x33c1?0x3440:pc==0x33c6?0x3441:
                pc==0x33cb?0x3442:pc==0x33d4?0x3443:
                pc==0x33dd || pc==0x33fa?0x3444:0x3445;
            if (!wr(b,addr,c.a)) return false;
            c.pc+=3; n=5; break;
        }
        case 0x33d0: c.a&=0x1f; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x33d2: c.a|=0x40; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x33d7: c.p|=1u; ++c.pc; n=2; break;
        case 0x33d8: case 0x33e0:
            c.a=pc==0x33d8?0:0x60; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x33da: case 0x33e2:
            if (!rd(b,pc==0x33da?0x3442:0x3443,&v)) return false;
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0x33ea: case 0x33f3:
            if (!rd(b,pc==0x33ea?0x3445:0x3444,&v)) return false;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0x33ed: case 0x33ef: case 0x33f6: {
            bool take=pc==0x33ed?!(c.p&1u):pc==0x33ef?!(c.p&2u):(c.p&1u)!=0;
            if (take) { c.pc=pc==0x33f6?0x3402:0x33f6; n=4; }
            else { c.pc+=2; n=2; }
            break;
        }
        case 0x3402: if (!boot_call(b,&c,0x3403,0x343f)) return false; n=8; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* Work-RAM renderer entry. Save MPR2 before selecting the data bank. */
    if (pc>=0x33a1u && pc<=0x33bdu) {
        static const uint8_t code[]={0x43,0x04,0x48,0xa0,0x03,0xa5,0x11,
            0xc9,0xc0,0xb0,0x0b,0x88,0xc9,0xa0,0xb0,0x06,0x88,
            0xc9,0x80,0xb0,0x01,0x88,0xb1,0x00,0x18,0x6d,0x08,0x30,0x53,0x04};
        unsigned depth=pc<=0x33a3u?0u:1u;
        uint8_t bank,v;
        if (!rd(b,0x3009,&bank) || !stage49_frame(b,cpu->sp,depth,0x4c9f) ||
            !stage49_frame(b,cpu->sp,depth+6u,0x4a11) ||
            !stage49_frame(b,cpu->sp,depth+8u,0x42bc) ||
            !stage49_frame(b,cpu->sp,depth+10u,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,depth+8u)) return false;
        static const uint8_t saved[]={0x6f,0x6e,0x6d,0x81};
        for (unsigned j=0;j<4;j++) {
            if (b->mpr[3u+j]!=(uint8_t)(bank+j) ||
                !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+depth+3u+j)),&v) ||
                v!=saved[j]) return false;
        }
        if (depth && (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&v) ||
            v!=0x80)) return false;
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x33a1u+j),&v) || v!=code[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x33a1: c.a=b->mpr[2]; c.pc+=2; n=4; break;
        case 0x33a3: if (!boot_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 0x33a4: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0x33a6:
            if (!rd(b,0x2011,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x33a8: case 0x33ad: case 0x33b2: {
            uint8_t value=pc==0x33a8?0xc0:pc==0x33ad?0xa0:0x80;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=value));
            nz(&c,(uint8_t)(c.a-value)); c.pc+=2; n=2; break;
        }
        case 0x33aa: case 0x33af: case 0x33b4:
            if (c.p&1u) { c.pc=0x33b7; n=4; }
            else { c.pc+=2; n=2; }
            break;
        case 0x33ac: case 0x33b1: case 0x33b6:
            --c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x33b7:
            if (!indirect(b,0,c.y,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x33b9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x33ba:
            if (!rd(b,0x3008,&v)) return false;
            adc(&c,v); c.pc+=3; n=5; break;
        case 0x33bd:
            if (!theron_v1_scene_cold_bus_set_mpr(b,2,c.a)) return false;
            c.pc+=2; n=5; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* Initialize the renderer's working pointers after selecting its banks. */
    if (pc>=0x4c71u && pc<=0x4c9du) {
        static const uint8_t code[]={
            0xad,0xc3,0x4e,0x85,0x0e,0xad,0xc4,0x4e,0x85,0x0f,
            0xa9,0x00,0x85,0x2e,0x85,0x30,0x85,0x10,
            0xa9,0x60,0x85,0x2f,0x85,0x31,0x85,0x11,
            0xad,0xc7,0x4e,0x85,0x12,0xad,0xc8,0x4e,0x85,0x13,
            0xa9,0x47,0x85,0x00,0xa9,0x34,0x85,0x01,0x20,0xa1,0x33};
        static const uint8_t saved[]={0x6f,0x6e,0x6d,0x81};
        uint8_t bank,v;
        if (!rd(b,0x3009,&bank) || !stage49_frame(b,cpu->sp,4,0x4a11) ||
            !stage49_frame(b,cpu->sp,6,0x42bc) ||
            !stage49_frame(b,cpu->sp,8,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,6)) return false;
        for (unsigned j=0;j<4;j++) {
            if (b->mpr[3u+j]!=(uint8_t)(bank+j) ||
                !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u+j)),&v) ||
                v!=saved[j]) return false;
        }
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x4c71u+j),&v) || v!=code[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x4c71: case 0x4c76: case 0x4c8b: case 0x4c90:
            if (!rd(b,pc==0x4c71?0x4ec3:pc==0x4c76?0x4ec4:
                pc==0x4c8b?0x4ec7:0x4ec8,&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4c74: case 0x4c79: case 0x4c8e: case 0x4c93: {
            unsigned zp=pc==0x4c74?0x0e:pc==0x4c79?0x0f:pc==0x4c8e?0x12:0x13;
            if (!wr(b,(uint16_t)(0x2000u|zp),c.a)) return false;
            c.pc+=2; n=4; break;
        }
        case 0x4c7b: case 0x4c83: case 0x4c95: case 0x4c99:
            c.a=pc==0x4c7b?0:pc==0x4c83?0x60:pc==0x4c95?0x47:0x34;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4c7d: case 0x4c7f: case 0x4c81: case 0x4c85:
        case 0x4c87: case 0x4c89: case 0x4c97: case 0x4c9b: {
            unsigned zp=pc==0x4c7d?0x2e:pc==0x4c7f?0x30:pc==0x4c81?0x10:
                pc==0x4c85?0x2f:pc==0x4c87?0x31:pc==0x4c89?0x11:
                pc==0x4c97?0:1;
            if (!wr(b,(uint16_t)(0x2000u|zp),c.a)) return false;
            c.pc+=2; n=4; break;
        }
        case 0x4c9d: if (!boot_call(b,&c,0x4c9f,0x33a1)) return false; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* Save the four CD windows and install the source-selected banks.
     * The saved windows remain on the stack for the caller's later restore. */
    if ((pc>=0x4c62u && pc<=0x4c6eu) || (pc>=0x4b00u && pc<=0x4b0eu)) {
        static const uint8_t prefix[]={0x43,0x08,0x48,0x43,0x10,0x48,0x43,0x20,
            0x48,0x43,0x40,0x48,0x20,0x00,0x4b};
        static const uint8_t mapper[]={0xad,0x09,0x30,0x53,0x08,0x1a,0x53,0x10,
            0x1a,0x53,0x20,0x1a,0x53,0x40,0x60};
        static const uint8_t saved[]={0x6f,0x6e,0x6d,0x81};
        bool sub=pc<0x4c00u;
        unsigned pushed=sub?4u:(unsigned)(pc>=0x4c64u)+(pc>=0x4c67u)+
            (pc>=0x4c6au)+(pc>=0x4c6du);
        /* A PHA is complete at the following instruction. */
        if (!sub) pushed=(unsigned)(pc>=0x4c65u)+(pc>=0x4c68u)+
            (pc>=0x4c6bu)+(pc>=0x4c6eu);
        unsigned depth=sub?6u:pushed;
        if ((!sub && (b->mpr[3]!=0x81 || b->mpr[4]!=0x6d ||
            b->mpr[5]!=0x6e || b->mpr[6]!=0x6f)) ||
            (sub && !stage49_frame(b,cpu->sp,0,0x4c70)) ||
            !stage49_frame(b,cpu->sp,depth,0x4a11) ||
            !stage49_frame(b,cpu->sp,depth+2u,0x42bc) ||
            !stage49_frame(b,cpu->sp,depth+4u,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,depth+2u)) return false;
        for (unsigned j=0;j<pushed;j++) {
            uint8_t v;
            unsigned offset=(sub?3u:1u)+j;
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+offset)),&v) ||
                v!=saved[4u-pushed+j]) return false;
        }
        uint8_t v;
        if (sub) {
            uint8_t bank;
            if (!rd(b,0x3009,&bank)) return false;
            static const uint8_t original[]={0x81,0x6d,0x6e,0x6f};
            for (unsigned j=0;j<4;j++) {
                bool installed=pc>(uint16_t)(0x4b03u+3u*j);
                if (b->mpr[3u+j]!=(installed?(uint8_t)(bank+j):original[j]))
                    return false;
            }
        }
        for (unsigned j=0;j<sizeof prefix;j++)
            if (!rd(b,(uint16_t)(0x4c62u+j),&v) || v!=prefix[j]) return false;
        for (unsigned j=0;j<sizeof mapper;j++)
            if (!rd(b,(uint16_t)(0x4b00u+j),&v) || v!=mapper[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x4c62: case 0x4c65: case 0x4c68: case 0x4c6b:
            c.a=b->mpr[3u+(pc-0x4c62u)/3u]; c.pc+=2; n=4; break;
        case 0x4c64: case 0x4c67: case 0x4c6a: case 0x4c6d:
            if (!boot_push(b,&c,c.a)) return false;
            ++c.pc; n=3; break;
        case 0x4c6e: if (!boot_call(b,&c,0x4c70,0x4b00)) return false; n=7; break;
        case 0x4b00:
            if (!rd(b,0x3009,&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4b03: case 0x4b06: case 0x4b09: case 0x4b0c:
            if (!theron_v1_scene_cold_bus_set_mpr(b,3u+(pc-0x4b03u)/3u,c.a))
                return false;
            c.pc+=2; n=5; break;
        case 0x4b05: case 0x4b08: case 0x4b0b:
            ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x4b0e: if (!boot_return(b,&c,0x4c70)) return false; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* Selected record's four-byte conversion, following the $3221 setter. */
    if (pc>=0x4c49u && pc<=0x4c60u) {
        static const uint8_t code[]={0xad,0xc1,0x4e,0x0a,0x0a,0xa8,0x82,0x18,
            0xb1,0x02,0x9d,0x47,0x34,0x6d,0x08,0x30,0x9d,0x7e,0x3b,
            0xc8,0xe8,0xe0,0x04,0xd0,0xee};
        uint8_t v;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x6d || b->mpr[5]!=0x6e ||
            b->mpr[6]!=0x6f || !stage49_frame(b,cpu->sp,0,0x4a11) ||
            !stage49_frame(b,cpu->sp,2,0x42bc) ||
            !stage49_frame(b,cpu->sp,4,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,2)) return false;
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x4c49u+j),&v) || v!=code[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x4c49:
            if (!rd(b,0x4ec1,&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4c4c: case 0x4c4d:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0x4c4e: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x4c4f: c.x=0; ++c.pc; n=2; break;
        case 0x4c50: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x4c51:
            if (!indirect(b,2,c.y,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x4c53: case 0x4c59:
            if (!wr(b,(uint16_t)((pc==0x4c53?0x3447u:0x3b7eu)+c.x),c.a)) return false;
            c.pc+=3; n=5; break;
        case 0x4c56:
            if (!rd(b,0x3008,&v)) return false;
            adc(&c,v); c.pc+=3; n=5; break;
        case 0x4c5c: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x4c5d: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x4c5e:
            c.p=(uint8_t)((c.p&~1u)|(c.x>=4u)); nz(&c,(uint8_t)(c.x-4u));
            c.pc+=2; n=2; break;
        case 0x4c60:
            if (!(c.p&2u)) { c.pc=0x4c50; n=4; }
            else { c.pc=0x4c62; n=2; }
            break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (pc==0x4c3bu || pc==0x4c3cu || pc==0x4c3eu || pc==0x4c3fu ||
        pc==0x4c42u || pc==0x4c44u || pc==0x4c46u) {
        static const uint8_t code[]={0x38,0x64,0x5b,0x60,0x20,0xc9,0x4e,0xb0,0xf7,
            0xc6,0x5b,0x20,0x21,0x32};
        uint8_t v;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x6d || b->mpr[5]!=0x6e ||
            b->mpr[6]!=0x6f || !stage49_frame(b,cpu->sp,0,0x4a11) ||
            !stage49_frame(b,cpu->sp,2,0x42bc) ||
            !stage49_frame(b,cpu->sp,4,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,2)) return false;
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x4c3bu+j),&v) || v!=code[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x4c3b: c.p|=1u; ++c.pc; n=2; break;
        case 0x4c3c: if (!wr(b,0x205b,0)) return false; c.pc+=2; n=4; break;
        case 0x4c3e: if (!boot_return(b,&c,0x4a11)) return false; n=7; break;
        case 0x4c3f: if (!boot_call(b,&c,0x4c41,0x4ec9)) return false; n=7; break;
        case 0x4c42: c.pc=(c.p&1u) ? 0x4c3b : 0x4c44;
            n=(c.p&1u) ? 4u : 2u; break;
        case 0x4c44:
            if (!rd(b,0x205b,&v) || !wr(b,0x205b,--v)) return false;
            nz(&c,v); c.pc+=2; n=6; break;
        case 0x4c46: if (!boot_call(b,&c,0x4c48,0x3221)) return false; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    unsigned off=0;
    if (pc>=0x4c00u && pc<=0x4c16u) {
        static const uint8_t code[]={0xad,0x7b,0x4d,0x8d,0xc1,0x4e,0x9c,0xc5,0x4e,
            0x20,0x48,0x4f,0xa9,0x05,0x20,0x5e,0x4f,0xb0,0x03,0x20,0xf4,0x4e,0x60};
        uint8_t v;
        if (!(stage_record_windows(b) || (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
            b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || !stage49_frame(b,cpu->sp,0,0x49b8) ||
            !stage49_frame(b,cpu->sp,2,0x42bc) || !stage49_frame(b,cpu->sp,4,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,2)) return false;
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x4c00u+j),&v) || v!=code[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x4c00: if (!rd(b,0x4d7b,&c.a)) return false; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4c03: if (!wr(b,0x4ec1,c.a)) return false; c.pc+=3; n=5; break;
        case 0x4c06: if (!wr(b,0x4ec5,0)) return false; c.pc+=3; n=5; break;
        case 0x4c09: if (!boot_call(b,&c,0x4c0b,0x4f48)) return false; n=7; break;
        case 0x4c0c: c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4c0e: if (!boot_call(b,&c,0x4c10,0x4f5e)) return false; n=7; break;
        case 0x4c11: c.pc=(c.p&1u) ? 0x4c16 : 0x4c13; n=(c.p&1u) ? 4 : 2; break;
        case 0x4c13: if (!boot_call(b,&c,0x4c15,0x4ef4)) return false; n=7; break;
        case 0x4c16: if (!boot_return(b,&c,0x49b8)) return false; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (pc>=0x4f31u && pc<=0x4f47u) {
        bool lookup=stage49_frame(b,cpu->sp,0,0x4f49) &&
            stage49_frame(b,cpu->sp,2,0x4bd4);
        bool transfer=stage49_frame(b,cpu->sp,0,0x4f0a) &&
            stage49_frame(b,cpu->sp,2,0x4be4);
        bool direct=stage49_frame(b,cpu->sp,0,0x4f49) &&
            stage49_frame(b,cpu->sp,2,0x444e) &&
            stream_parent(b,cpu->sp,4) && (b->mpr[3]==0x81 || b->mpr[3]==0x68);
        if (stage49_frame(b,cpu->sp,0,0x4f49) &&
            stage49_frame(b,cpu->sp,2,0x4660) &&
            (stage_record_windows(b) || (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
             b->mpr[5]==0x6a && b->mpr[6]==0x6b)) &&
            stage49_frame(b,cpu->sp,5,0x42bc) && stage49_frame(b,cpu->sp,7,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,5)) off=5;
        else if (stage49_frame(b,cpu->sp,0,0x4f49) &&
            stage49_frame(b,cpu->sp,2,0x4c24) &&
            stage49_frame(b,cpu->sp,4,0x4a18) &&
            (stage_record_windows(b) || (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
             b->mpr[5]==0x6a && b->mpr[6]==0x6b)) &&
            stage49_frame(b,cpu->sp,6,0x42bc) &&
            stage49_frame(b,cpu->sp,8,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,6)) off=6;
        else if (stage49_frame(b,cpu->sp,0,0x4f0a) &&
            stage49_frame(b,cpu->sp,2,0x4c15) && stage49_frame(b,cpu->sp,4,0x49b8) &&
            stage_record_windows(b) && stage49_frame(b,cpu->sp,6,0x42bc) &&
            stage49_frame(b,cpu->sp,8,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,6)) off=6;
        else if (stage49_frame(b,cpu->sp,0,0x4f0a) &&
            stage49_frame(b,cpu->sp,2,0x4c2e) &&
            stage49_frame(b,cpu->sp,4,0x4a18) &&
            (stage_record_windows(b) || (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
             b->mpr[5]==0x6a && b->mpr[6]==0x6b)) &&
            stage49_frame(b,cpu->sp,6,0x42bc) &&
            stage49_frame(b,cpu->sp,8,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,6)) off=6;
        else if (stage49_frame(b,cpu->sp,0,0x4f49) &&
            stage49_frame(b,cpu->sp,2,0x4c0b) && b->mpr[3]==0x81 &&
            b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
            stage49_frame(b,cpu->sp,4,0x49b8) && stage49_frame(b,cpu->sp,6,0x42bc) &&
            stage49_frame(b,cpu->sp,8,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,6)) off=6;
        else if (stage49_frame(b,cpu->sp,0,0x4f49) &&
            stage49_frame(b,cpu->sp,2,0x4bd4) &&
            stage_zero_frame(b,cpu->sp,4,0xf4,0x42)) off=6;
        else if (stage49_frame(b,cpu->sp,0,0x4f49) &&
            stage49_frame(b,cpu->sp,2,0x4304)) off=5;
        else if (stage49_frame(b,cpu->sp,0,0x4f49) &&
            stage49_frame(b,cpu->sp,2,0x42e7)) off=4;
        else if (direct) off=6;
        else if (!lookup && !transfer) return false;
        else if (stage49_frame(b,cpu->sp,4,0x49d7)) {
            bool idle_bank=theron_v1_syscard_cd_stage_bank(b) && b->mpr[3]!=0x68;
            if (transfer && b->mpr[3]!=0x68 && !idle_bank) return false;
            off=6;
        } else if (transfer && stage49_frame(b,cpu->sp,4,0x4bd4) &&
                   stage49_frame(b,cpu->sp,6,0x42f4)) {
            if (b->mpr[3]!=0x68) return false;
            off=8;
        } else if (transfer && stage_zero_frame(b,cpu->sp,4,0xf4,0x42)) {
            if (b->mpr[3]!=0x68) return false;
            off=6;
        } else {
            if (!stream_parent(b,cpu->sp,6) ||
                !stage49_frame(b,cpu->sp,4,0x445d) ||
                (b->mpr[3]!=0x81 && b->mpr[3]!=0x68)) return false;
            off=8;
        }
    } else if (pc>=0x4f48u && pc<=0x4f5du) {
        if (stage49_frame(b,cpu->sp,0,0x4660) &&
            (stage_record_windows(b) || (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
             b->mpr[5]==0x6a && b->mpr[6]==0x6b)) &&
            stage49_frame(b,cpu->sp,3,0x42bc) && stage49_frame(b,cpu->sp,5,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,3)) off=3;
        else if (stage49_frame(b,cpu->sp,0,0x4c24) &&
            stage49_frame(b,cpu->sp,2,0x4a18) &&
            (stage_record_windows(b) || (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
             b->mpr[5]==0x6a && b->mpr[6]==0x6b)) &&
            stage49_frame(b,cpu->sp,4,0x42bc) &&
            stage49_frame(b,cpu->sp,6,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,4)) off=4;
        else if (stage49_frame(b,cpu->sp,0,0x4c15) &&
            stage49_frame(b,cpu->sp,2,0x49b8) && stage_record_windows(b) &&
            stage49_frame(b,cpu->sp,4,0x42bc) && stage49_frame(b,cpu->sp,6,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,4)) off=4;
        else if (stage49_frame(b,cpu->sp,0,0x4c0b) &&
            stage49_frame(b,cpu->sp,2,0x49b8) && b->mpr[3]==0x81 &&
            b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
            stage49_frame(b,cpu->sp,4,0x42bc) && stage49_frame(b,cpu->sp,6,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,4)) off=4;
        else if (stage49_frame(b,cpu->sp,0,0x4bd4)) {
            if (stage49_frame(b,cpu->sp,2,0x49d7) ||
                stage49_frame(b,cpu->sp,2,0x42f4)) off=4;
            else if (stage49_frame(b,cpu->sp,2,0x445d) &&
                     stream_parent(b,cpu->sp,4)) off=6;
            else return false;
        } else if (stage49_frame(b,cpu->sp,0,0x444e) &&
                   stream_parent(b,cpu->sp,2)) off=4;
        else if (stage49_frame(b,cpu->sp,0,0x4304)) off=3;
        else if (stage49_frame(b,cpu->sp,0,0x42e7)) off=2;
        else return false;
    } else if (pc>=0x4bd2u && pc<=0x4be5u) {
        if (stage49_frame(b,cpu->sp,0,0x42f4)) off=2;
        else if (stage49_frame(b,cpu->sp,0,0x49d7)) off=2;
        else if (stage49_frame(b,cpu->sp,0,0x445d) &&
                 stream_parent(b,cpu->sp,2)) off=4;
        else return false;
    } else if (pc>=0x49e1u && pc<=0x49e7u) {
        if (!stage49_frame(b,cpu->sp,0,0x49d4) &&
            !stage49_frame(b,cpu->sp,0,0x49ac) &&
            !(stage49_frame(b,cpu->sp,0,0x49b5) && b->mpr[3]==0x81 &&
              b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
              stage49_frame(b,cpu->sp,2,0x42bc) && stage49_frame(b,cpu->sp,4,0x429c) &&
              theron_v1_native_stage_root_frame(b,cpu->sp,8)) &&
            !((stage49_frame(b,cpu->sp,0,0x4a15) ||
               stage49_frame(b,cpu->sp,0,0x4a1c)) &&
              b->mpr[3]==0x81 && b->mpr[4]==0x69 && b->mpr[5]==0x6a &&
              b->mpr[6]==0x6b && stage49_frame(b,cpu->sp,2,0x42bc) &&
              stage49_frame(b,cpu->sp,4,0x429c) &&
              theron_v1_native_stage_root_frame(b,cpu->sp,
                  stage49_frame(b,cpu->sp,0,0x4a1c) ? 2u : 8u))) return false;
        off=2;
    } else if (pc==0x34e1u || pc==0x34e4u || pc==0x34e7u) {
        static const uint8_t code[]={0xad,0x01,0x30,0x8d,0xcc,0x37,0x20,0x2c,0x3a,
            0xb0,0x2a,0x20,0x85,0x37,0xad,0x04,0x30,0xd0,0x24};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || !stage49_frame(b,cpu->sp,0,0x3141) ||
            !stage49_frame(b,cpu->sp,4,0x3117) ||
            !stage49_frame(b,cpu->sp,6,0x4f64) ||
            !((stage49_frame(b,cpu->sp,8,0x4c29) &&
               stage49_frame(b,cpu->sp,10,0x4a18) &&
               stage49_frame(b,cpu->sp,12,0x42bc) &&
               stage49_frame(b,cpu->sp,14,0x429c) &&
               theron_v1_native_stage_root_frame(b,cpu->sp,12)) ||
              (stage49_frame(b,cpu->sp,8,0x4c10) &&
               stage49_frame(b,cpu->sp,10,0x49b8) &&
               stage49_frame(b,cpu->sp,12,0x42bc) &&
               stage49_frame(b,cpu->sp,14,0x429c) &&
               theron_v1_native_stage_root_frame(b,cpu->sp,12)))) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x34e1u+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        if (pc==0x34e1u) {
            if (!rd(b,0x3001,&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5;
        } else if (pc==0x34e4u) {
            if (!wr(b,0x37cc,c.a)) return false;
            c.pc+=3; n=5;
        } else {
            if (!boot_call(b,&c,0x34e9,0x3a2c)) return false;
            n=7;
        }
        *cpu=c; *cycles=n; return true;
    } else if (pc==0x49deu) {
        uint8_t op,lo,hi;
        bool selected_window=b->mpr[3]==0x81 && b->mpr[4]==0x6d &&
            b->mpr[5]==0x6e && b->mpr[6]==0x6f;
        if (!(selected_window || stage_record_windows(b) ||
            (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
             b->mpr[5]==0x6a && b->mpr[6]==0x6b)) ||
            !stage49_frame(b,cpu->sp,0,0x42bc) ||
            !stage49_frame(b,cpu->sp,2,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,0) ||
            !rd(b,pc,&op) || op!=0x4c || !rd(b,0x49df,&lo) || lo!=1 ||
            !rd(b,0x49e0,&hi) || hi!=0x41) return false;
        cpu->pc=0x4101; *cycles=4; return true;
    } else if (pc>=0x4a1bu && pc<=0x4a39u) {
        /* ID $50 reads three live stream bytes before the $4F5E service. */
        static const uint8_t code[]={0x44,0xc4,0xc8,0xb1,0x1c,0x8d,0xc1,0x4e,
            0xc8,0xb1,0x1c,0x8d,0xc3,0x4e,0xc8,0xb1,0x1c,0x8d,0xc4,0x4e,
            0xa9,0x01,0x8d,0xc5,0x4e,0xa9,0x07,0x20,0x5e,0x4f,0x80,0xa3};
        if (!(stage_record_windows(b) || (b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
            b->mpr[5]==0x6a && b->mpr[6]==0x6b)) ||
            !stage49_frame(b,cpu->sp,0,0x42bc) ||
            !stage49_frame(b,cpu->sp,2,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,0)) return false;
        uint8_t v,lo,hi;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x4a1bu+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(pc) {
        case 0x4a1b: if (!boot_call(b,&c,0x4a1c,0x49e1)) return false; n=8; break;
        case 0x4a1d: case 0x4a23: case 0x4a29:
            ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x4a1e: case 0x4a24: case 0x4a2a:
            if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
                !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x4a20: case 0x4a26: case 0x4a2c: case 0x4a31:
            if (!wr(b,pc==0x4a20 ? 0x4ec1 : pc==0x4a26 ? 0x4ec3 :
                pc==0x4a2c ? 0x4ec4 : 0x4ec5,c.a)) return false;
            c.pc+=3; n=5; break;
        case 0x4a2f: case 0x4a34: c.a=pc==0x4a2f ? 1 : 7;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4a36: if (!boot_call(b,&c,0x4a38,0x4f5e)) return false; n=7; break;
        case 0x4a39: c.pc=0x49de; n=4; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    } else if (pc==0x4a19u) {
        uint8_t op,disp;
        if ((!stage_record_windows(b) && !(b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
            b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || !stage49_frame(b,cpu->sp,0,0x42bc) ||
            !stage49_frame(b,cpu->sp,2,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,6) ||
            !rd(b,0x4a19,&op) || op!=0x80 || !rd(b,0x4a1a,&disp) || disp!=0xbd)
            return false;
        cpu->pc=0x49d8; *cycles=4; return true;
    } else if (pc>=0x4c17u && pc<=0x4c2fu) {
        static const uint8_t code[]={0xad,0x7b,0x4d,0x8d,0xc1,0x4e,
            0xa9,0x01,0x8d,0xc5,0x4e,0x20,0x48,0x4f,0xa9,0x05,
            0x20,0x5e,0x4f,0xb0,0x03,0x20,0xf4,0x4e,0x60};
        unsigned off=0;
        if (pc==0x4c17u) {
            if (!stage49_frame(b,cpu->sp,0,0x4a18)) return false;
            off=2;
        } else if (pc==0x4c1au || pc==0x4c1du || pc==0x4c1fu ||
                   pc==0x4c22u || pc==0x4c25u || pc==0x4c27u ||
                   pc==0x4c2au || pc==0x4c2cu || pc==0x4c2fu) {
            if (!stage49_frame(b,cpu->sp,0,0x4a18)) return false;
            off=2;
        } else return false;
        bool stream_banks=b->mpr[3]>=0x68 && b->mpr[3]<=0x84 &&
            !(b->mpr[3]&3u) && b->mpr[4]==b->mpr[3]+1u &&
            b->mpr[5]==b->mpr[3]+2u && b->mpr[6]==b->mpr[3]+3u;
        if ((!stream_banks && !(b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
            b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || !stage49_frame(b,cpu->sp,off,0x42bc) ||
            !stage49_frame(b,cpu->sp,off+2,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+6)) return false;
        uint8_t v;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x4c17u+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n=0;
        switch(pc) {
        case 0x4c17: if (!rd(b,0x4d7b,&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4c1a: if (!wr(b,0x4ec1,c.a)) return false;
            c.pc+=3; n=5; break;
        case 0x4c1d: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4c1f: if (!wr(b,0x4ec5,c.a)) return false;
            c.pc+=3; n=5; break;
        case 0x4c22: if (!boot_call(b,&c,0x4c24,0x4f48)) return false;
            n=7; break;
        case 0x4c25: c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4c27: if (!boot_call(b,&c,0x4c29,0x4f5e)) return false;
            n=7; break;
        case 0x4c2a: c.pc=(c.p&1u) ? 0x4c2fu : 0x4c2cu;
            n=(c.p&1u) ? 4u : 2u; break;
        case 0x4c2c: if (!boot_call(b,&c,0x4c2e,0x4ef4)) return false;
            n=7; break;
        case 0x4c2f: if (!boot_return(b,&c,0x4a18)) return false;
            n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    } else if (pc==0x4a14u || pc==0x4a16u) {
        static const uint8_t code[]={0x44,0xcb,0x20,0x17,0x4c,0x80,0xbd};
        uint8_t v;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b || !stage49_frame(b,cpu->sp,0,0x42bc) ||
            !stage49_frame(b,cpu->sp,2,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,6)) return false;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x4a14u+i),&v) || v!=code[i]) return false;
        TheronV1ColdCpu c=*cpu;
        if (!boot_call(b,&c,pc==0x4a14u ? 0x4a15 : 0x4a18,
                pc==0x4a14u ? 0x49e1 : 0x4c17)) return false;
        *cpu=c; *cycles=pc==0x4a14u ? 8u : 7u; return true;
    }
    if (!theron_v1_native_stage_root_frame(b,cpu->sp,off)) return false;
    if (pc>=0x49b4u && pc<=0x49b9u) {
        static const uint8_t code[]={0x44,0x2b,0x20,0x00,0x4c,0x80,0x1d};
        uint8_t v;
        if (!(b->mpr[3]==0x81 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b) &&
            !(pc==0x49b9u && stage_record_windows(b))) return false;
        for (unsigned j=0;j<sizeof code;j++)
            if (!rd(b,(uint16_t)(0x49b4u+j),&v) || v!=code[j]) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        if (pc==0x49b4u) {
            if (!boot_call(b,&c,0x49b5,0x49e1)) return false;
            n=8;
        } else if (pc==0x49b6u) {
            if (!boot_call(b,&c,0x49b8,0x4c00)) return false;
            n=7;
        } else if (pc==0x49b9u) { c.pc=0x49d8; n=4; }
        else return false;
        *cpu=c; *cycles=n; return true;
    }
    if (pc>=0x49abu && pc<=0x49b2u) {
        /* Dispatch ID $45 reads one stream byte and calls stage service $08. */
        static const uint8_t root[]={0x44,0x34,0xa9,0x08,0x20,0x5e,0x4f,0x80,0x24};
        for (unsigned i=0;i<sizeof root;i++) {
            uint8_t v;
            if (!rd(b,(uint16_t)(0x49abu+i),&v) || v!=root[i]) return false;
        }
    }
    struct {uint16_t addr; const uint8_t *bytes; size_t len;} blocks[]={
        {0x49d3,stream,sizeof stream},{0x49e1,reader,sizeof reader},
        {0x4bd2,service,sizeof service},{0x4f31,table,sizeof table}};
    for (unsigned j=0;j<sizeof blocks/sizeof blocks[0];j++)
        for (unsigned i=0;i<blocks[j].len;i++) {
            uint8_t v;
            if (!rd(b,(uint16_t)(blocks[j].addr+i),&v) || v!=blocks[j].bytes[i])
                return false;
        }
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t lo,hi;
    switch(pc) {
    case 0x49ab: if (!boot_call(b,&c,0x49ac,0x49e1)) return false; n=8; break;
    case 0x49ad: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x49af: if (!boot_call(b,&c,0x49b1,0x4f5e)) return false; n=7; break;
    case 0x49b2: c.pc=0x49d8; n=4; break;
    case 0x49d3: if (!boot_call(b,&c,0x49d4,0x49e1)) return false; n=8; break;
    case 0x49d5: if (!boot_call(b,&c,0x49d7,0x4bd2)) return false; n=7; break;
    case 0x49d8: c.pc=0x40f5; n=4; break;
    case 0x49e1: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x49e2: case 0x4f4c: case 0x4f55:
    case 0x4f3e: case 0x4f43: {
        uint8_t zp=pc==0x49e2 ? 0x1c : pc==0x4f3e || pc==0x4f43 ? 2 : 0;
        if (!rd(b,(uint16_t)(0x2000u|zp),&lo) ||
            !rd(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)),&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0x49e4: if (!wr(b,0x4ec2,c.a)) return false; c.pc+=3; n=5; break;
    case 0x49e7:
        if (!boot_return(b,&c,stage49_frame(b,c.sp,0,0x49ac) ? 0x49ac :
                stage49_frame(b,c.sp,0,0x4a15) ? 0x4a15 :
                stage49_frame(b,c.sp,0,0x4a1c) ? 0x4a1c :
                stage49_frame(b,c.sp,0,0x49b5) ? 0x49b5 : 0x49d4))
            return false;
        n=7; break;
    case 0x4bd2: if (!boot_call(b,&c,0x4bd4,0x4f48)) return false; n=7; break;
    case 0x4bd5: if (!rd(b,0x4d7b,&c.a)) return false; nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4bd8: if (!wr(b,0x4ec1,c.a)) return false; c.pc+=3; n=5; break;
    case 0x4bdb: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4bdd: if (!boot_call(b,&c,0x4bdf,0x4f5e)) return false; n=7; break;
    case 0x4be0: c.pc=(c.p&1u) ? 0x4be6 : 0x4be2; n=(c.p&1u) ? 4 : 2; break;
    case 0x4be2: if (!boot_call(b,&c,0x4be4,0x4ef4)) return false; n=7; break;
    case 0x4be5:
        if (!boot_return(b,&c,stage49_frame(b,c.sp,0,0x42f4) ? 0x42f4 :
            stage49_frame(b,c.sp,0,0x445d) ? 0x445d : 0x49d7))
            return false;
        n=7; break;
    case 0x4f31: case 0x4f35:
        c.a=pc==0x4f31 ? 0x7c : 0x4d; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4f33: case 0x4f37:
        if (!wr(b,pc==0x4f33 ? 0x2002 : 0x2003,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x4f39: if (!rd(b,0x4d7b,&c.a)) return false; nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4f3c:
        c.p=(uint8_t)((c.p&~1u)|((c.a>>7)&1u)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4f3d: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4f45: if (!wr(b,0x2001,c.a)) return false; c.pc+=2; n=4; break;
    case 0x4f40: if (!wr(b,0x2000,c.a)) return false; c.pc+=2; n=4; break;
    case 0x4f42: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4f47: {
        uint16_t ret=stage49_frame(b,c.sp,0,0x4f0a) ? 0x4f0a : 0x4f49;
        if (!boot_return(b,&c,ret)) return false;
        n=7; break;
    }
    case 0x4f48: if (!boot_call(b,&c,0x4f49,0x4f31)) return false; n=8; break;
    case 0x4f4a: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x4f4e: case 0x4f51: case 0x4f57: case 0x4f5a:
        if (!wr(b,pc==0x4f4e ? 0x4ec3 : pc==0x4f51 ? 0x4d79 :
            pc==0x4f57 ? 0x4ec4 : 0x4d7a,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x4f54: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4f5d:
        if (!boot_return(b,&c,stage49_frame(b,c.sp,0,0x4660) ? 0x4660 :
            stage49_frame(b,c.sp,0,0x4c24) ? 0x4c24 :
            stage49_frame(b,c.sp,0,0x4c0b) ? 0x4c0b :
            stage49_frame(b,c.sp,0,0x4c15) ? 0x4c15 :
            stage49_frame(b,c.sp,0,0x42e7) ? 0x42e7 :
            stage49_frame(b,c.sp,0,0x444e) ? 0x444e :
            stage49_frame(b,c.sp,0,0x4304) ? 0x4304 : 0x4bd4))
            return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $3879 appends one six-byte stage record to the live destination.
 * $38C3 is the byte patched by the index multiplication at $38C5. */
bool theron_v1_native_stage_3879_owns(uint16_t pc)
{
    switch(pc) {
    case 0x3879:
    case 0x387b:
    case 0x387e:
    case 0x387f:
    case 0x3881:
    case 0x3882:
    case 0x3885:
    case 0x3887:
    case 0x388a:
    case 0x388b:
    case 0x388d:
    case 0x388e:
    case 0x3890:
    case 0x3891:
    case 0x3893:
    case 0x3894:
    case 0x3896:
    case 0x3897:
    case 0x3898:
    case 0x3899:
    case 0x389b:
    case 0x389c:
    case 0x389e:
    case 0x389f:
    case 0x38a2:
    case 0x38a4:
    case 0x38a5:
    case 0x38a8:
    case 0x38aa:
    case 0x38ac:
    case 0x38ad:
    case 0x38b0:
    case 0x38b2:
    case 0x38b4:
    case 0x38b7:
    case 0x38b8:
    case 0x38ba:
    case 0x38bc:
    case 0x38be:
    case 0x38bf:
    case 0x38c1:
    case 0x38c2:
    case 0x38c4:
    case 0x38c5:
    case 0x38c8:
    case 0x38c9:
    case 0x38ca:
    case 0x38cd:
    case 0x38ce:
        return true;
    default: return false;
    }
}
static bool stage3879_ind(TheronV1SceneColdMappedBus *b,uint8_t y,uint16_t *addr)
{
    uint8_t lo,hi;
    if (!rd(b,0x2000,&lo) || !rd(b,0x2001,&hi)) return false;
    *addr=(uint16_t)((lo|((uint16_t)hi<<8))+y); return true;
}
bool theron_v1_native_stage_3879_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xb2,0x00,0x20,0xc4,0x38,0x18,0x69,0x03,0xa8,0xad,0xcc,0x37,0x91,0x00,0xad,0xcd,0x37,0xc8,0x91,0x00,0xc8,0xa2,0x01,0x02,0xb1,0x00,0x02,0x91,0x00,0xc8,0xe8,0x02,0xb1,0x00,0x02,0x91,0x00,0xc8,0xad,0xd0,0x37,0x91,0x00,0xc8,0xad,0xd1,0x37,0x91,0x00,0xa0,0x01,0x18,0xad,0xd0,0x37,0x71,0x00,0x91,0x00,0xad,0xd1,0x37,0xc8,0x71,0x00,0x91,0x00,0xb2,0x00,0x1a,0x92,0x00,0x18,0x60,0x00,0x0a,0x8d,0xc3,0x38,0x0a,0x18,0x6d,0xc3,0x38,0xaa,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_native_stage_3879_owns(cpu->pc))
        return false;
    bool sub=cpu->pc>=0x38c4u;
    unsigned off=sub ? 2u : 0u;
    bool indexed=stage49_frame(b,cpu->sp,off,0x36c5) &&
        stage49_frame(b,cpu->sp,off+2u,0x3141) &&
        stage49_frame(b,cpu->sp,off+6u,0x3117) &&
        stage49_frame(b,cpu->sp,off+8u,0x4f64) &&
        stage49_frame(b,cpu->sp,off+10u,0x49b1) &&
        theron_v1_native_stage_root_frame(b,cpu->sp,off+12u);
    if (sub && !stage49_frame(b,cpu->sp,0,0x387d)) return false;
    if (!indexed && stage49_frame(b,cpu->sp,off,0x4f0d) &&
        stage49_frame(b,cpu->sp,off+2u,0x4c2e) &&
        stage49_frame(b,cpu->sp,off+4u,0x4a18)) {
        if ((!stage_record_windows(b) && !(b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
            b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || !stage49_frame(b,cpu->sp,off+6u,0x42bc) ||
            !stage49_frame(b,cpu->sp,off+8u,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+6u)) return false;
    } else if (!indexed && stage49_frame(b,cpu->sp,off,0x4f0d) &&
        stage49_frame(b,cpu->sp,off+2u,0x4c15) &&
        stage49_frame(b,cpu->sp,off+4u,0x49b8)) {
        if (!stage_record_windows(b) || !stage49_frame(b,cpu->sp,off+6u,0x42bc) ||
            !stage49_frame(b,cpu->sp,off+8u,0x429c) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+6u)) return false;
    } else if (!indexed) {
        if (!stage49_frame(b,cpu->sp,off,0x4f0d) ||
            !stage49_frame(b,cpu->sp,off+2u,0x4be4)) return false;
        bool idle_bank=theron_v1_syscard_cd_stage_bank(b) && b->mpr[3]!=0x68;
        if (idle_bank && stage49_frame(b,cpu->sp,off+4u,0x49d7)) off+=6u;
        else if (b->mpr[3]==0x68 && stage49_frame(b,cpu->sp,off+4u,0x42f4)) off+=6u;
        else if (b->mpr[3]==0x68 && stage49_frame(b,cpu->sp,off+4u,0x49d7)) off+=6u;
        else if ((b->mpr[3]==0x81 || b->mpr[3]==0x68) && stage49_frame(b,cpu->sp,off+4u,0x445d) &&
                 stream_parent(b,cpu->sp,off+6u)) off+=8u;
        else return false;
        if (!theron_v1_native_stage_root_frame(b,cpu->sp,off)) return false;
    }
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t v;
        if (0x3879u+i==0x38c3u) continue;
        if (!rd(b,(uint16_t)(0x3879u+i),&v) || v!=code[i]) return false;
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t v; uint16_t a; unsigned n;
    uint8_t op=code[c.pc-0x3879u];
    switch(op) {
    case 0xb2:
        if (!stage3879_ind(b,0,&a) || !rd(b,a,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x20:
        if (c.pc!=0x387bu || !boot_call(b,&c,0x387d,0x38c4)) return false;
        n=7; break;
    case 0x18: c.p&=~1u; ++c.pc; n=2; break;
    case 0x69: adc(&c,code[c.pc-0x3879u+1u]); c.pc+=2; n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xad: {
        unsigned i=c.pc-0x3879u;
        a=(uint16_t)(code[i+1u]|((uint16_t)code[i+2u]<<8));
        if (!rd(b,a,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0x91:
        if (!stage3879_ind(b,c.y,&a) || !wr(b,a,c.a)) return false;
        c.pc+=2; n=7; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xa2: c.x=code[c.pc-0x3879u+1u]; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xa0: c.y=code[c.pc-0x3879u+1u]; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x02: v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; break;
    case 0xb1:
        if (!stage3879_ind(b,c.y,&a) || !rd(b,a,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x71:
        if (!stage3879_ind(b,c.y,&a) || !rd(b,a,&v)) return false;
        adc(&c,v); c.pc+=2; n=7; break;
    case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x92:
        if (!stage3879_ind(b,0,&a) || !wr(b,a,c.a)) return false;
        c.pc+=2; n=7; break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x8d: if (!wr(b,0x38c3,c.a)) return false; c.pc+=3; n=5; break;
    case 0x6d: if (!rd(b,0x38c3,&v)) return false; adc(&c,v); c.pc+=3; n=5; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x60:
        if (!boot_return(b,&c,sub ? 0x387d : indexed ? 0x36c5 : 0x4f0d)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $48AC reads a stage command. Its $48DE subroutine clears the VCE
 * palette through the live ports, including the source countdown loop. */
bool theron_v1_native_stage_48ac_owns(uint16_t pc)
{
    switch(pc) {
    case 0x48ac:
    case 0x48ad:
    case 0x48af:
    case 0x48b1:
    case 0x48b2:
    case 0x48b5:
    case 0x48b6:
    case 0x48b8:
    case 0x48ba:
    case 0x48bc:
    case 0x48be:
    case 0x48bf:
    case 0x48c1:
    case 0x48c3:
    case 0x48c5:
    case 0x48c8:
    case 0x48c9:
    case 0x48cb:
    case 0x48ce:
    case 0x48d0:
    case 0x48d3:
    case 0x48d6:
    case 0x48d8:
    case 0x48db:
    case 0x48de:
    case 0x48e1:
    case 0x48e4:
    case 0x48e6:
    case 0x48e8:
    case 0x48ea:
    case 0x48ec:
    case 0x48ef:
    case 0x48f2:
    case 0x48f4:
    case 0x48f6:
    case 0x48f8:
    case 0x48fa:
    case 0x48fc:
    case 0x48fe:
    case 0x4900:
        return true;
    default: return false;
    }
}
bool theron_v1_native_stage_48ac_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc8,0xb1,0x1c,0xd0,0x0d,0x3a,0x8d,0x68,0x3b,0xc8,0xb1,0x1c,0xd0,0x21,0x44,0x22,0x80,0x1d,0xc8,0xb1,0x1c,0xc9,0xff,0xf0,0x09,0x8d,0x6e,0x3b,0xc8,0xb1,0x1c,0x8d,0x6f,0x3b,0xa9,0xff,0x8d,0x69,0x3b,0xad,0x69,0x3b,0xd0,0xfb,0x9c,0x68,0x3b,0x4c,0xfd,0x40,0x9c,0x02,0x04,0x9c,0x03,0x04,0xa9,0x00,0x85,0x00,0xa9,0x04,0x85,0x01,0x9c,0x04,0x04,0x9c,0x05,0x04,0xa5,0x00,0xd0,0x02,0xc6,0x01,0xc6,0x00,0xa5,0x00,0x05,0x01,0xd0,0xec,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 || !theron_v1_native_stage_48ac_owns(cpu->pc))
        return false;
    bool sub=cpu->pc>=0x48deu;
    if ((sub && !stage49_frame(b,cpu->sp,0,0x48bb)) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,sub ? 2u : 0u)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned off=c.pc-0x48acu;
    uint8_t op=code[off], lo=off+1u<sizeof code ? code[off+1u] : 0,v,h;
    uint16_t addr=off+2u<sizeof code ? (uint16_t)(lo|((uint16_t)code[off+2u]<<8)) : 0;
    unsigned len=0,n=0;
    switch(op) {
    case 0x8d: case 0xad: case 0x9c: case 0x4c: len=3; break;
    case 0xb1: case 0xd0: case 0x44: case 0x80: case 0xc9: case 0xf0:
    case 0xa9: case 0x85: case 0xa5: case 0xc6: case 0x05: len=2; break;
    default: len=1; break;
    }
    for (unsigned i=0;i<len;i++)
        if (!rd(b,(uint16_t)(c.pc+i),&v) || v!=code[off+i]) return false;
    uint16_t next=(uint16_t)(c.pc+len);
    switch(op) {
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0xb1:
        if (!rd(b,0x201c,&v) || !rd(b,0x201d,&h) ||
            !rd(b,(uint16_t)((v|((uint16_t)h<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); n=7; break;
    case 0x3a: --c.a; nz(&c,c.a); n=2; break;
    case 0x8d: case 0x9c:
        if (!wr(b,addr,op==0x8d ? c.a : 0)) return false;
        n=5; break;
    case 0xad: if (!rd(b,addr,&c.a)) return false; nz(&c,c.a); n=5; break;
    case 0xd0: case 0xf0: case 0x80: {
        bool take=op==0x80 || (op==0xd0 ? !(c.p&2u) : (c.p&2u)!=0);
        if (take) next=(uint16_t)(next+(int8_t)lo);
        n=take ? 4 : 2; break;
    }
    case 0x44:
        if (c.pc!=0x48ba || !boot_call(b,&c,0x48bb,0x48de)) return false;
        *cpu=c; *cycles=8; return true;
    case 0xc9: {
        uint8_t r=(uint8_t)(c.a-lo);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=lo ? 1u : 0u)); nz(&c,r); n=2; break;
    }
    case 0xa9: c.a=lo; nz(&c,c.a); n=2; break;
    case 0x85: if (!wr(b,(uint16_t)(0x2000u|lo),c.a)) return false; n=4; break;
    case 0xa5: if (!rd(b,(uint16_t)(0x2000u|lo),&c.a)) return false; nz(&c,c.a); n=4; break;
    case 0xc6:
        if (!rd(b,(uint16_t)(0x2000u|lo),&v)) return false;
        --v; if (!wr(b,(uint16_t)(0x2000u|lo),v)) return false;
        nz(&c,v); n=6; break;
    case 0x05:
        if (!rd(b,(uint16_t)(0x2000u|lo),&v)) return false;
        c.a|=v; nz(&c,c.a); n=4; break;
    case 0x4c: next=addr; n=4; break;
    case 0x60:
        if (!sub || !boot_return(b,&c,0x48bb)) return false;
        *cpu=c; *cycles=7; return true;
    default: return false;
    }
    c.pc=next; *cpu=c; *cycles=n; return true;
}

/* $4433 calls the record reader, reloads the next pointer, then enters
 * the banked initializer. Stop at its JSR until the far-call owner takes it. */
bool theron_v1_native_stage_4433_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4433: case 0x4435: case 0x4438: case 0x443a: case 0x443d:
    case 0x443f: case 0x4440: case 0x4443: case 0x4446: case 0x4447: case 0x4449: case 0x444c:
    case 0x444f: case 0x4452: case 0x4455: case 0x4458: case 0x445b:
    case 0x445e: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4433_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t head[]={0x44,0x11,0xad,0x2f,0x44,0x85,0x00,
        0xad,0x30,0x44,0x85,0x01,0x62,0x20,0xb7,0x3a,0x4c,0xf5,0x40};
    static const uint8_t body[]={0xc8,0xb1,0x1c,0x8d,0xc2,0x4e,0x20,0x48,
        0x4f,0xad,0x79,0x4d,0x8d,0x2f,0x44,0xad,0x7a,0x4d,0x8d,0x30,
        0x44,0x20,0xd2,0x4b,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        (b->mpr[3]!=0x81 && b->mpr[3]!=0x68) || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4433_owns(cpu->pc)) return false;
    bool body_pc=cpu->pc>=0x4446u;
    if (body_pc && !stream_parent(b,cpu->sp,0)) return false;
    if (!theron_v1_native_stage_root_frame(b,cpu->sp,body_pc ? 2u : 0u)) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof head;i++)
        if (!rd(b,(uint16_t)(0x4433u+i),&v) || v!=head[i]) return false;
    for (unsigned i=0;i<sizeof body;i++)
        if (!rd(b,(uint16_t)(0x4446u+i),&v) || v!=body[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(c.pc) {
    case 0x4433: if (!boot_call(b,&c,0x4434,0x4446)) return false; n=8; break;
    case 0x4435: case 0x443a: case 0x444f: case 0x4455:
        if (!rd(b,c.pc==0x4435 ? 0x442f : c.pc==0x443a ? 0x4430 :
            c.pc==0x444f ? 0x4d79 : 0x4d7a,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4438: case 0x443d:
        if (!wr(b,c.pc==0x4438 ? 0x2000 : 0x2001,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x443f: c.a=0; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4440: if (!boot_call(b,&c,0x4442,0x3ab7)) return false; n=7; break;
    case 0x4443: c.pc=0x40f5; n=4; break;
    case 0x4446: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4447:
        if (!rd(b,0x201c,&lo) || !rd(b,0x201d,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4449: case 0x4452: case 0x4458:
        if (!wr(b,c.pc==0x4449 ? 0x4ec2 : c.pc==0x4452 ? 0x442f : 0x4430,c.a))
            return false;
        c.pc+=3; n=5; break;
    case 0x444c: case 0x445b:
        if (!boot_call(b,&c,c.pc==0x444c ? 0x444e : 0x445d,
                       c.pc==0x444c ? 0x4f48 : 0x4bd2)) return false;
        n=7; break;
    case 0x445e: if (!boot_return(b,&c,stage49_frame(b,c.sp,0,0x45cc) ? 0x45cc : 0x4434)) return false; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Bank $82 $4000 initializes the display before the next game service.
 * The far trampoline supplies its return frame and restores the old MPRs. */
bool theron_v1_native_stage_bank82_init_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4000: case 0x4002: case 0x4005: case 0x4008: case 0x400b:
    case 0x400e: case 0x4010: case 0x4012: case 0x4014: case 0x4016:
    case 0x4018: case 0x401a: case 0x401c:
    case 0x45a6: case 0x45a9: case 0x45b0:
    case 0x401f:
    case 0x4021:
    case 0x4023:
    case 0x4025:
    case 0x4027:
    case 0x4029:
    case 0x402a:
    case 0x402c:
    case 0x402e:
    case 0x4030:
    case 0x4032:
    case 0x4034:
    case 0x4037:
    case 0x4039:
    case 0x403c:
    case 0x403e:
    case 0x403f:
    case 0x4041:
    case 0x4043:
    case 0x4045:
    case 0x4048:
    case 0x404a:
    case 0x404d:
    case 0x404f:
    case 0x4052:
    case 0x4054:
    case 0x4057:
    case 0x4059:
    case 0x405b:
    case 0x405e:
    case 0x4060:
    case 0x4062:
    case 0x4063:
    case 0x4065:
    case 0x4068:
    case 0x406a: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_bank82_init_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc6,0x5a,0x9c,0x0c,0x22,0x9c,0x0d,0x22,
        0x9c,0x10,0x22,0x9c,0x11,0x22,0x03,0x08,0x13,0x00,0x23,0x00,
        0x03,0x07,0x13,0x00,0x23,0x00,0x64,0x5a,0x20,0xa6,0x45};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_bank82_init_owns(cpu->pc)) return false;
    bool sub=cpu->pc>=0x45a6u;
    unsigned off=sub ? 2u : 0u;
    if ((sub && !stage_zero_frame(b,cpu->sp,0,0x1e,0x40)) ||
        !stage_zero_frame(b,cpu->sp,off,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,off+7u,0x42,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+9u)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4000u+i),&v) || v!=code[i]) return false;
    static const uint8_t clear[]={0x9c,0xb8,0x47,0x73,0xb8,0x47,0xb9,0x47,0xa7,0x00,0x60};
    for (unsigned i=0;i<sizeof clear;i++)
        if (!rd(b,(uint16_t)(0x45a6u+i),&v) || v!=clear[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc>=0x401fu && c.pc<=0x406au) {
        /* Source-checked setup for the $4696 arithmetic service. */
        static const uint8_t setup[]={0xa5,0x00,0x85,0x4c,0xa5,0x01,0x85,0x4d,0xa9,0x08,0x18,0x65,0x00,0x85,0x00,0x90,0x02,0xe6,0x01,0xa5,0x00,0x8d,0xcb,0x47,0xa5,0x01,0x8d,0xcc,0x47,0xa5,0x01,0x18,0x69,0x10,0x85,0x01,0xa5,0x00,0x8d,0xcd,0x47,0xa5,0x01,0x8d,0xce,0x47,0xa9,0x00,0x8d,0xc7,0x47,0xa9,0x01,0x8d,0xc8,0x47,0xa0,0x04,0xb1,0x4c,0x8d,0xbf,0x47,0x85,0x0e,0x64,0x0f,0xc8,0xb1,0x4c,0x8d,0xbe,0x47,0x85,0x10,0x20,0x96,0x46};
        for (unsigned i=0;i<sizeof setup;i++)
            if (!rd(b,(uint16_t)(0x401fu+i),&v) || v!=setup[i]) return false;
        unsigned i=c.pc-0x401fu;
        uint8_t op=setup[i], arg=setup[i+1u];
        switch(op) {
        case 0xa5:
            if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x85: case 0x64:
            if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
            c.pc+=2; n=4; break;
        case 0x8d:
            if (!wr(b,(uint16_t)(arg|((uint16_t)setup[i+2u]<<8)),c.a)) return false;
            c.pc+=3; n=5; break;
        case 0xa9: case 0xa0:
            if (op==0xa9) c.a=arg; else c.y=arg;
            nz(&c,arg); c.pc+=2; n=2; break;
        case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x65: case 0x69:
            v=arg;
            if (op==0x65 && !rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
            adc(&c,v); c.pc+=2; n=op==0x65 ? 4 : 2; break;
        case 0x90: {
            bool take=!(c.p&1u);
            c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
            n=take ? 4 : 2; break;
        }
        case 0xe6:
            if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
                !wr(b,(uint16_t)(0x2000u|arg),++v)) return false;
            nz(&c,v); c.pc+=2; n=6; break;
        case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xb1:
            if (!indirect(b,arg,c.y,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x20:
            if (!boot_call(b,&c,0x406c,0x4696)) return false;
            n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    switch(c.pc) {
    case 0x4000:
        if (!rd(b,0x205a,&v) || !wr(b,0x205a,--v)) return false;
        nz(&c,v); c.pc=0x4002; n=6; break;
    case 0x4002: case 0x4005: case 0x4008: case 0x400b:
        if (!wr(b,c.pc==0x4002 ? 0x220c : c.pc==0x4005 ? 0x220d :
            c.pc==0x4008 ? 0x2210 : 0x2211,0)) return false;
        c.pc+=3; n=5; break;
    case 0x400e: case 0x4014:
        if (!wr(b,0,c.pc==0x400e ? 8 : 7)) return false;
        c.pc+=2; n=4; break;
    case 0x4010: case 0x4016:
        if (!wr(b,2,0)) return false;
        c.pc+=2; n=4; break;
    case 0x4012: case 0x4018:
        if (!wr(b,3,0)) return false;
        c.pc+=2; n=4; break;
    case 0x401a:
        if (!wr(b,0x205a,0)) return false;
        c.pc+=2; n=4; break;
    case 0x401c:
        if (!boot_call(b,&c,0x401e,0x45a6)) return false;
        n=7; break;
    case 0x45a6:
        if (!wr(b,0x47b8,0)) return false;
        c.pc+=3; n=5; break;
    case 0x45a9:
        /* TII copies the preceding byte forward, propagating the zero.
         * Its three temporary register pushes are visible on the stack. */
        if (!boot_push(b,&c,c.y) || !boot_push(b,&c,c.a) || !boot_push(b,&c,c.x))
            return false;
        for (unsigned i=0;i<0xa7u;i++)
            if (!rd(b,(uint16_t)(0x47b8u+i),&v) ||
                !wr(b,(uint16_t)(0x47b9u+i),v)) return false;
        if (!boot_pop(b,&c,&c.x) || !boot_pop(b,&c,&c.a) || !boot_pop(b,&c,&c.y))
            return false;
        c.pc+=7; n=17u+6u*0xa7u; break;
    case 0x45b0:
        if (!boot_return(b,&c,0x401e)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4696 multiplies the live two-byte multiplicand by the byte at $0E.
 * Execute its bit scan and shift/add loop at instruction boundaries. */
bool theron_v1_native_stage_4696_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4696: case 0x4698: case 0x469a: case 0x469c: case 0x469e: case 0x46a0: case 0x46a2: case 0x46a5: case 0x46a8: case 0x46ab: case 0x46ae: case 0x46b1: case 0x46b4: case 0x46b7: case 0x46ba: case 0x46bb: case 0x46bc: case 0x46bd: case 0x46be: case 0x46bf: case 0x46c0: case 0x46c1: case 0x46c2: case 0x46c4: case 0x46c6: case 0x46c7: case 0x46c9: case 0x46cb: case 0x46cd: case 0x46cf: case 0x46d1: case 0x46d3: case 0x46d5: case 0x46d7: case 0x46d8: case 0x46da: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4696_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x64,0x0f,0x64,0x11,0xa5,0x0e,0x85,0x12,0x64,0x0e,0xa2,0x01,0xff,0x12,0x16,0xef,0x12,0x14,0xdf,0x12,0x12,0xcf,0x12,0x10,0xbf,0x12,0x0e,0xaf,0x12,0x0c,0x9f,0x12,0x0a,0x8f,0x12,0x08,0x60,0xe8,0xe8,0xe8,0xe8,0xe8,0xe8,0xe8,0x46,0x12,0x90,0x0d,0x18,0xa5,0x10,0x65,0x0e,0x85,0x0e,0xa5,0x11,0x65,0x0f,0x85,0x0f,0x06,0x10,0x26,0x11,0xca,0xd0,0xe8,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4696_owns(cpu->pc)) return false;
    bool initial=stage_zero_frame(b,cpu->sp,0,0x6c,0x40);
    if (initial) {
        if (!stage_zero_frame(b,cpu->sp,2,0xd4,0x3a) ||
            !stage_zero_frame(b,cpu->sp,9,0x42,0x44) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,11)) return false;
    } else {
        if (!(stage_zero_frame(b,cpu->sp,0,0xbc,0x45) ||
              stage_zero_frame(b,cpu->sp,0,0xcd,0x45)) ||
            !stage_zero_frame(b,cpu->sp,3,0xd4,0x3a) ||
            !stage_zero_frame(b,cpu->sp,10,0xb9,0x44) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,12)) return false;
    }
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4696u+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x4696u,n=0;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0;
    if ((op&15u)==15u) {
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        bool take=(v & (1u<<((op>>4)&7u)))!=0;
        c.pc=(uint16_t)(c.pc+3u+(take ? (int8_t)code[i+2u] : 0));
        n=take ? 8 : 6;
    } else switch(op) {
    case 0x64: case 0x85:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xa5:
        if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xa2: c.x=arg; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x65:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x46: case 0x06: case 0x26: {
        uint16_t a=(uint16_t)(0x2000u|arg);
        if (!rd(b,a,&v)) return false;
        unsigned carry=c.p&1u;
        uint8_t out=op==0x46 ? (uint8_t)(v>>1) :
            (uint8_t)((v<<1)|(op==0x26 ? carry : 0u));
        c.p=(uint8_t)((c.p&~1u)|(op==0x46 ? v&1u : v>>7));
        if (!wr(b,a,out)) return false;
        nz(&c,out); c.pc+=2; n=6; break;
    }
    case 0x90: case 0xd0: {
        bool take=op==0x90 ? !(c.p&1u) : !(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x60: {
        uint16_t ret=initial ? 0x406c :
            stage_zero_frame(b,c.sp,0,0xbc,0x45) ? 0x45bc : 0x45cd;
        if (!boot_return(b,&c,ret)) return false;
        n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $406D completes the bank-$82 record setup after the multiplication. */
bool theron_v1_native_stage_406d_owns(uint16_t pc)
{
    switch(pc) {
    case 0x406d: case 0x406f: case 0x4072: case 0x4074: case 0x4077: case 0x4079: case 0x407b: case 0x407d: case 0x407e: case 0x4080: case 0x4082: case 0x4084: case 0x4085: case 0x4087: case 0x4089: case 0x408b: case 0x408d: case 0x408f: case 0x4091: case 0x4094: case 0x4096: case 0x4099: case 0x409b: case 0x409e: case 0x40a0: case 0x40a3: case 0x40a5: case 0x40a7: case 0x40a9: case 0x40ab: case 0x40ae: case 0x40af: case 0x40b0: case 0x40b1: case 0x40b2: case 0x40b3: case 0x40b6: case 0x40b8: case 0x40bb: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_406d_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x0e,0x8d,0xc9,0x47,0xa5,0x0f,0x8d,0xca,0x47,0xa0,0x02,0xb1,0x4c,0x85,0x00,0xc8,0xb1,0x4c,0x85,0x01,0xa5,0x4c,0x18,0x65,0x00,0x85,0x00,0xa5,0x4d,0x65,0x01,0x85,0x01,0xa5,0x00,0x8d,0x6a,0x3b,0xa5,0x01,0x8d,0x6b,0x3b,0xa5,0x00,0x8d,0xd1,0x47,0xa5,0x01,0x8d,0xd2,0x47,0x64,0x02,0x64,0x03,0xa0,0x06,0xb1,0x4c,0x8d,0x6f,0x3b,0x0a,0x0a,0x0a,0x0a,0xaa,0xad,0x68,0x3b,0xd0,0x03,0x20,0xfc,0x48,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_406d_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,7,0x42,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,9)) return false;
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++)
        if (!rd(b,(uint16_t)(0x406du+j),&v) || v!=code[j]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x406du,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0;
    uint16_t addr=(uint16_t)(arg|((uint16_t)(i+2u<sizeof code ? code[i+2u] : 0)<<8));
    switch(op) {
    case 0xa5:
        if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xad:
        if (!rd(b,addr,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x85: case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x8d:
        if (!wr(b,addr,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xa0: c.y=arg; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xb1:
        if (!indirect(b,arg,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x65:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd0: {
        bool take=!(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x20:
        if (!boot_call(b,&c,0x40ba,0x48fc)) return false;
        n=7; break;
    case 0x60:
        if (!boot_return(b,&c,0x3ad4)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $45CA reuses the $4446 stream reader before selecting a banked service. */
bool theron_v1_native_stage_45ca_owns(uint16_t pc)
{
    switch(pc) {
    case 0x45ca: case 0x45cd: case 0x45d0: case 0x45d2: case 0x45d5:
    case 0x45d7: case 0x45da: case 0x45db: case 0x45dc: case 0x45dd:
    case 0x45e0: case 0x45e3: case 0x45e5: case 0x45e8: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_45ca_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0x46,0x44,0xad,0x2f,0x44,0x85,0x00,
        0xad,0x30,0x44,0x85,0x01,0xad,0x7b,0x4d,0x0a,0x0a,0x18,0x6d,
        0x08,0x30,0x8d,0x0a,0x30,0xa9,0x05,0x20,0xb7,0x3a,0x4c,0xf5,0x40};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        (b->mpr[3]!=0x81 && b->mpr[3]!=0x68) || b->mpr[7]!=0 ||
        !theron_v1_native_stage_45ca_owns(cpu->pc) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,0)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x45cau+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x45ca: if (!boot_call(b,&c,0x45cc,0x4446)) return false; n=7; break;
    case 0x45cd: case 0x45d2: case 0x45d7:
        if (!rd(b,c.pc==0x45cd ? 0x442f : c.pc==0x45d2 ? 0x4430 : 0x4d7b,&c.a))
            return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x45d0: case 0x45d5:
        if (!wr(b,c.pc==0x45d0 ? 0x2000 : 0x2001,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x45da: case 0x45db:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x45dc: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x45dd:
        if (!rd(b,0x3008,&v)) return false;
        adc(&c,v); c.pc+=3; n=5; break;
    case 0x45e0: if (!wr(b,0x300a,c.a)) return false; c.pc+=3; n=5; break;
    case 0x45e3: c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x45e5: if (!boot_call(b,&c,0x45e7,0x3ab7)) return false; n=7; break;
    case 0x45e8: c.pc=0x40f5; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The bank-$82 initializer builds four word offsets and uploads the
 * source palette through the VCE. The upload loop retains live I/O. */
bool theron_v1_native_stage_4c16_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4c16: case 0x4c19: case 0x4c20: case 0x4c22: case 0x4c25: case 0x4c27: case 0x4c2a: case 0x4c2b: case 0x4c2d: case 0x4c30: case 0x4c31: case 0x4c33: case 0x4c36: case 0x4c38: case 0x4c39: case 0x4c3c: case 0x4c3f: case 0x4c41: case 0x4c44: case 0x4c47: case 0x4c48: case 0x4c4a: case 0x4c4d: case 0x4c4e: case 0x4c50: case 0x4c53: case 0x4c55: case 0x4c56: case 0x4c59: case 0x4c5c: case 0x4c5e: case 0x4c61: case 0x4c64: case 0x4c65: case 0x4c67: case 0x4c6a: case 0x4c6b: case 0x4c6d: case 0x4c70: case 0x4c72: case 0x4c73: case 0x4c76: case 0x4c79: case 0x4c7b: case 0x4c7e: case 0x4c81: case 0x4c82: case 0x4c84: case 0x4c87: case 0x4c88: case 0x4c8a: case 0x4c8d: case 0x4c8f: case 0x4c90: case 0x4c93: case 0x4c96: case 0x4c98: case 0x4c9b: case 0x4c9e: case 0x4ca1: case 0x4ca3: case 0x4ca6: case 0x4ca8: case 0x4caa: case 0x4cac: case 0x4cae: case 0x4cb0: case 0x4cb1: case 0x4cb4: case 0x4cb6: case 0x4cb9: case 0x4cbb: case 0x4cbe: case 0x48fc: case 0x48fe: case 0x4900: case 0x4903: case 0x4905: case 0x4908: case 0x4909: case 0x490b: case 0x490e: case 0x490f: case 0x4911: case 0x4914: case 0x4915: case 0x4917: case 0x4919: case 0x491a: case 0x491c: case 0x491e: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4c16_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t init[]={0x9c,0xda,0x4d,0x73,0xda,0x4d,0xdb,0x4d,0x16,0x03,0xa5,0x00,0x8d,0xe3,0x4d,0xa5,0x01,0x8d,0xe4,0x4d,0xc2,0xb1,0x00,0x8d,0xe5,0x4d,0xc8,0xb1,0x00,0x8d,0xe6,0x4d,0xa5,0x00,0x18,0x6d,0xe5,0x4d,0x8d,0xe5,0x4d,0xa5,0x01,0x6d,0xe6,0x4d,0x8d,0xe6,0x4d,0xc8,0xb1,0x00,0x8d,0xe7,0x4d,0xc8,0xb1,0x00,0x8d,0xe8,0x4d,0xa5,0x00,0x18,0x6d,0xe7,0x4d,0x8d,0xe7,0x4d,0xa5,0x01,0x6d,0xe8,0x4d,0x8d,0xe8,0x4d,0xc8,0xb1,0x00,0x8d,0xe9,0x4d,0xc8,0xb1,0x00,0x8d,0xea,0x4d,0xa5,0x00,0x18,0x6d,0xe9,0x4d,0x8d,0xe9,0x4d,0xa5,0x01,0x6d,0xea,0x4d,0x8d,0xea,0x4d,0xc8,0xb1,0x00,0x8d,0xeb,0x4d,0xc8,0xb1,0x00,0x8d,0xec,0x4d,0xa5,0x00,0x18,0x6d,0xeb,0x4d,0x8d,0xeb,0x4d,0xa5,0x01,0x6d,0xec,0x4d,0x8d,0xec,0x4d,0xad,0xeb,0x4d,0x85,0x00,0xad,0xec,0x4d,0x85,0x01,0xa9,0x00,0x85,0x02,0xa9,0x01,0x85,0x03,0x82,0x20,0xfc,0x48,0xa9,0xf1,0x8d,0xef,0x4e,0xa9,0x4e,0x8d,0xf0,0x4e,0x60};
    static const uint8_t upload[]={0xc6,0x5a,0xa5,0x02,0x8d,0x02,0x04,0xa5,0x03,0x8d,0x03,0x04,0xc2,0xb1,0x00,0x8d,0x04,0x04,0xc8,0xb1,0x00,0x8d,0x05,0x04,0xc8,0xd0,0x02,0xe6,0x01,0xca,0xd0,0xed,0x64,0x5a,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4c16_owns(cpu->pc)) return false;
    bool sub=cpu->pc>=0x48fcu && cpu->pc<=0x491eu;
    unsigned off=sub ? 2u : 0u;
    /* $40B8 also calls the same upload with the $4442 stage frame.
     * Its saved banks precede the live $4244 return. */
    bool upload_40ba=sub && stage_zero_frame(b,cpu->sp,0,0xba,0x40);
    if (upload_40ba) {
        static const uint8_t saved[]={0xd4,0x3a,0x6b,0x6a,0x69,0x68,0x80,0x42,0x44};
        if (b->mpr[3]!=0x68 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
            b->mpr[6]!=0x6b) return false;
        for (unsigned j=0;j<sizeof saved;j++) {
            uint8_t v;
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+3u+j)),&v) ||
                v!=saved[j]) return false;
        }
        if (!theron_v1_native_stage_root_frame(b,cpu->sp,11u)) return false;
    } else if ((sub && !stage_zero_frame(b,cpu->sp,0,0xb3,0x4c)) ||
        !stage_zero_frame(b,cpu->sp,off,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,off+7u,0xe7,0x45) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+9u)) return false;
    TheronV1ColdCpu c=*cpu;
    const uint8_t *code=sub ? upload : init;
    unsigned i=c.pc-(sub ? 0x48fcu : 0x4c16u);
    uint8_t op=code[i],arg=i+1u<(sub ? sizeof upload : sizeof init) ? code[i+1u] : 0,v;
    uint16_t addr=(uint16_t)(arg|((uint16_t)(i+2u<(sub ? sizeof upload : sizeof init) ? code[i+2u] : 0)<<8));
    unsigned len=1,n=0;
    switch(op) {
    case 0x9c: case 0x8d: case 0x6d: case 0xad: case 0x20: len=3; break;
    case 0x73: len=7; break;
    case 0xa5: case 0xb1: case 0x85: case 0xa9: case 0x64: case 0xc6:
    case 0xd0: case 0xe6: len=2; break;
    default: break;
    }
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0x9c: case 0x8d:
        if (!wr(b,addr,op==0x9c ? 0 : c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x73:
        if (!boot_push(b,&c,c.y) || !boot_push(b,&c,c.a) || !boot_push(b,&c,c.x))
            return false;
        for (unsigned j=0;j<0x16u;j++)
            if (!rd(b,(uint16_t)(0x4ddau+j),&v) ||
                !wr(b,(uint16_t)(0x4ddbu+j),v)) return false;
        if (!boot_pop(b,&c,&c.x) || !boot_pop(b,&c,&c.a) || !boot_pop(b,&c,&c.y))
            return false;
        c.pc+=7; n=17u+6u*0x16u; break;
    case 0xa5: case 0xad:
        if (!rd(b,op==0xa5 ? (uint16_t)(0x2000u|arg) : addr,&c.a)) return false;
        nz(&c,c.a); c.pc+=len; n=op==0xa5 ? 4 : 5; break;
    case 0x85: case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc2: c.y=0; ++c.pc; n=2; break;
    case 0x82: c.x=0; ++c.pc; n=2; break;
    case 0xb1:
        if (!indirect(b,arg,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x6d:
        if (!rd(b,addr,&v)) return false;
        adc(&c,v); c.pc+=3; n=5; break;
    case 0xc6: case 0xe6: {
        uint16_t a=(uint16_t)(0x2000u|arg);
        if (!rd(b,a,&v)) return false;
        v=(uint8_t)(v+(op==0xc6 ? -1 : 1));
        if (!wr(b,a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd0: {
        bool take=!(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x20: if (!boot_call(b,&c,0x4cb3,0x48fc)) return false; n=7; break;
    case 0x60: if (!boot_return(b,&c,upload_40ba ? 0x40ba : sub ? 0x4cb3 : 0x3ad4)) return false; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The stage command table selects one of these live $2780,X operations. */
bool theron_v1_native_stage_4259_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4259: case 0x425c: case 0x425e: case 0x4261: case 0x4263: case 0x4266: case 0x4268: case 0x4269: case 0x426c: case 0x426f: case 0x4271: case 0x4274: case 0x4276: case 0x4277: case 0x427a: case 0x427d: case 0x4280: case 0x4283: case 0x4286: case 0x4288: case 0x428b: case 0x428e: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4259_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0xf8,0x41,0xb1,0x1c,0x9d,0x80,0x27,0x80,0x1a,0x20,0xf8,0x41,0xb1,0x1c,0x18,0x7d,0x80,0x27,0x9d,0x80,0x27,0x80,0x0c,0x20,0xf8,0x41,0xb1,0x1c,0x38,0xfd,0x80,0x27,0x9d,0x80,0x27,0x4c,0xf9,0x40,0x20,0xf8,0x41,0xfe,0x80,0x27,0x80,0x06,0x20,0xf8,0x41,0xde,0x80,0x27,0x4c,0xf5,0x40};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4259_owns(cpu->pc) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,0)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x4259u,n;
    uint8_t op=code[i],arg=code[i+1u],v;
    uint16_t addr=(uint16_t)(arg|((uint16_t)(i+2u<sizeof code ? code[i+2u] : 0)<<8));
    unsigned len=op==0x20 || op==0x9d || op==0x7d || op==0xfd ||
        op==0x4c || op==0xfe || op==0xde ? 3u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0x20:
        if (!boot_call(b,&c,(uint16_t)(c.pc+2u),0x41f8)) return false;
        n=7; break;
    case 0xb1:
        if (!indirect(b,0x1c,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x9d:
        if (!wr(b,(uint16_t)(addr+c.x),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x38: c.p|=1u; ++c.pc; n=2; break;
    case 0x7d: case 0xfd:
        if (!rd(b,(uint16_t)(addr+c.x),&v)) return false;
        adc(&c,op==0xfd ? (uint8_t)~v : v); c.pc+=3; n=5; break;
    case 0xfe: case 0xde: {
        uint16_t a=(uint16_t)(addr+c.x);
        if (!rd(b,a,&v)) return false;
        v=(uint8_t)(v+(op==0xfe ? 1 : -1));
        if (!wr(b,a,v)) return false;
        nz(&c,v); c.pc+=3; n=7; break;
    }
    case 0x80: c.pc=(uint16_t)(c.pc+2u+(int8_t)arg); n=4; break;
    case 0x4c: c.pc=addr; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The stage command table calls the bank-$81 record service. Its
 * return address is supplied by the $4319 indirect-call trampoline. */
bool theron_v1_native_stage_dynamic_owns(uint16_t pc)
{
    switch(pc) {
    case 0x78ea: case 0x78ec: case 0x78ed: case 0x78ef: case 0x78f0: case 0x78f2: case 0x78f3: case 0x78f5: case 0x78f6: case 0x78f8: case 0x78f9: case 0x78fb: case 0x78fc: case 0x78fe: case 0x78ff: case 0x7901:
    case 0x4ec9: case 0x4ecb: case 0x4ece: case 0x4ed1: case 0x4ed4:
    case 0x4ed7: case 0x4ed9: case 0x4edc: case 0x4edf: case 0x4ee2:
    case 0x4ee5: case 0x4ee8: case 0x4eeb: case 0x4eee: case 0x4ef1:
    case 0x4ef3:
    case 0x4f31: case 0x4f33: case 0x4f35: case 0x4f37: case 0x4f39:
    case 0x4f3c: case 0x4f3d: case 0x4f3e: case 0x4f40: case 0x4f42:
    case 0x4f43: case 0x4f45: case 0x4f47: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_dynamic_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t maincode[]={0xad,0x80,0x27,0x8d,0xc2,0x4e,
        0x20,0xc9,0x4e,0xad,0xce,0x37,0x8d,0x6a,0x3b,0xad,0xcf,0x37,
        0x8d,0x6b,0x3b,0x60};
    static const uint8_t service[]={0xc6,0x5b,0xad,0xc2,0x4e,0x8d,0xcc,0x37,
        0x20,0x31,0x4f,0x20,0x2e,0x3a,0xb0,0x18,0xad,0xce,0x37,0x8d,0xc3,
        0x4e,0xad,0xcf,0x37,0x8d,0xc4,0x4e,0xad,0xd0,0x37,0x8d,0xc7,0x4e,
        0xad,0xd1,0x37,0x8d,0xc8,0x4e,0x64,0x5b,0x60};
    static const uint8_t lookup[]={0xa9,0x7c,0x85,0x02,0xa9,0x4d,0x85,0x03,
        0xad,0x7b,0x4d,0x0a,0xa8,0xb1,0x02,0x85,0x00,0xc8,0xb1,0x02,
        0x85,0x01,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_dynamic_owns(cpu->pc)) return false;
    uint8_t v;
    if (!rd(b,0x78ea,&v)) return false;
    uint16_t base=v==0xad ? 0x78ea : 0x78ec;
    bool main=cpu->pc>=base && cpu->pc<base+sizeof maincode;
    bool sub=cpu->pc>=0x4f31u && cpu->pc<=0x4f47u;
    unsigned off=main ? 0u : sub ? 4u : 2u;
    bool record=!main && (stage_zero_frame(b,cpu->sp,sub ? 2u : 0u,0x8b,0x44) ||
        stage_zero_frame(b,cpu->sp,sub ? 2u : 0u,0xed,0x45));
    uint16_t ret=record ? (stage_zero_frame(b,cpu->sp,sub ? 2u : 0u,0x8b,0x44)
        ? 0x448b : 0x45ed) : (uint16_t)(base+8u);
    bool record54=stage_zero_frame(b,cpu->sp,sub ? 2u : 0u,0x41,0x4c) &&
        stage_zero_frame(b,cpu->sp,sub ? 4u : 2u,0x11,0x4a);
    if (sub && !stage_zero_frame(b,cpu->sp,0,0xd3,0x4e)) return false;
    if (!main && !stage_zero_frame(b,cpu->sp,sub ? 2u : 0u,
        (uint8_t)(record54 ? 0x4c41u : ret),(uint8_t)((record54 ? 0x4c41u : ret)>>8)))
        return false;
    if (record54) {
        if (!stage_zero_frame(b,cpu->sp,off+2u,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,off+4u,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+2u)) return false;
    } else if (record) {
        if (!(stage_zero_frame(b,cpu->sp,off,0x80,0x44) ||
              stage_zero_frame(b,cpu->sp,off,0xed,0x45)) ||
            !stage_zero_frame(b,cpu->sp,off+2u,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,off+4u,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+2u)) return false;
    } else if (!stage_zero_frame(b,cpu->sp,off,0x2a,0x43) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+4u)) return false;
    const uint8_t *code=main ? maincode : sub ? lookup : service;
    uint16_t start=main ? base : sub ? 0x4f31 : 0x4ec9;
    size_t size=main ? sizeof maincode : sub ? sizeof lookup : sizeof service;
    unsigned i=cpu->pc-start;
    if (i>=size) return false;
    uint8_t op=code[i],arg=i+1u<size ? code[i+1u] : 0;
    uint16_t addr=(uint16_t)(arg|((uint16_t)(i+2u<size ? code[i+2u] : 0)<<8));
    unsigned len=op==0xad || op==0x8d || op==0x20 ? 3u :
        op==0xc6 || op==0xa9 || op==0x85 || op==0xb0 || op==0x64 || op==0xb1 ? 2u : 1u;
    if (i+len>size) return false;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(cpu->pc+j),&v) || v!=code[i+j]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(op) {
    case 0xad: case 0xa9:
        if (op==0xad) { if (!rd(b,addr,&c.a)) return false; }
        else c.a=arg;
        nz(&c,c.a); c.pc+=len; n=op==0xad ? 5 : 2; break;
    case 0x8d: if (!wr(b,addr,c.a)) return false; c.pc+=3; n=5; break;
    case 0x85: case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc6:
        if (!rd(b,0x205b,&v) || !wr(b,0x205b,--v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x20: if (!boot_call(b,&c,(uint16_t)(c.pc+2u),addr)) return false;
        n=7; break;
    case 0xb0: {
        bool take=(c.p&1u)!=0;
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xb1: if (!indirect(b,arg,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x60:
        if (!boot_return(b,&c,main ? 0x432a : sub ? 0x4ed3 :
                record54 ? 0x4c41 : ret)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $3A2E searches the live three-byte records, then copies the selected
 * pointer fields. The scan and its carry result remain interruptible. */
bool theron_v1_native_stage_3a2e_owns(uint16_t pc)
{
    switch(pc) {
    case 0x3a2e: case 0x3a30: case 0x3a32: case 0x3a34: case 0x3a35: case 0x3a38: case 0x3a3a: case 0x3a3c: case 0x3a3d: case 0x3a3e: case 0x3a40: case 0x3a42: case 0x3a44: case 0x3a46: case 0x3a48: case 0x3a4b: case 0x3a4d: case 0x3a50: case 0x3a52: case 0x3a55: case 0x3a58: case 0x3a59: case 0x3a5b: case 0x3a5c: case 0x3a5d: case 0x3a5e: case 0x3a5f: case 0x3a61: case 0x3a63: case 0x3a66: case 0x3a67: case 0x3a69: case 0x3a6c: case 0x3a6d: case 0x3a6f: case 0x3a72: case 0x3a73: case 0x3a75: case 0x3a78: case 0x3965: case 0x3966: case 0x3968: case 0x396a: case 0x396c: case 0x396e: case 0x3970: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_3a2e_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t scan[]={0x44,0x05,0xb0,0x02,0x44,0x2b,0x60,0x9c,0xd2,0x37,0xb2,0x00,0xf0,0x1f,0xaa,0x18,0xa5,0x00,0x69,0x03,0x85,0x00,0x90,0x02,0xe6,0x01,0xee,0xd2,0x37,0xb2,0x00,0xcd,0xcc,0x37,0xf0,0x0b,0x20,0x65,0x39,0xee,0xd2,0x37,0xca,0xd0,0xf0,0x38,0x60,0x18,0x60,0xa0,0x02,0xb1,0x00,0x8d,0xce,0x37,0xc8,0xb1,0x00,0x8d,0xcf,0x37,0xc8,0xb1,0x00,0x8d,0xd0,0x37,0xc8,0xb1,0x00,0x8d,0xd1,0x37,0x60};
    static const uint8_t advance[]={0x18,0xa5,0x00,0x69,0x06,0x85,0x00,0x90,0x02,0xe6,0x01,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_3a2e_owns(cpu->pc)) return false;
    bool adv=cpu->pc>=0x3965u && cpu->pc<=0x3970u;
    bool copy=cpu->pc>=0x3a5fu;
    bool inner=cpu->pc>=0x3a35u;
    unsigned off=0;
    if (adv) {
        if (!stage_zero_frame(b,cpu->sp,off,0x54,0x3a)) return false;
        off+=2;
    }
    if (inner || adv) {
        if (!stage_zero_frame(b,cpu->sp,off,copy ? 0x33 : 0x2f,0x3a))
            return false;
        off+=2;
    }
    bool stream=stage_zero_frame(b,cpu->sp,off,0xfe,0x35);
    bool stage_stream=stage_zero_frame(b,cpu->sp,off,0xe9,0x34);
    if (stage_zero_frame(b,cpu->sp,off,0xa2,0x37)) {
        if (!stage_zero_frame(b,cpu->sp,off+2u,0xfc,0x4b) ||
            !stage_zero_frame(b,cpu->sp,off+4u,0x4a,0x48) ||
            !stage_zero_frame(b,cpu->sp,off+6u,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,off+8u,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+6u)) return false;
    } else if (stage_stream) {
        off+=2;
        uint8_t saved_bank;
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+3u)),&saved_bank) ||
            saved_bank!=0x80) return false;
        if (!stage_zero_frame(b,cpu->sp,off,0x41,0x31) ||
            !stage_zero_frame(b,cpu->sp,off+4u,0x17,0x31) ||
            !stage_zero_frame(b,cpu->sp,off+6u,0x64,0x4f) ||
            !((stage_zero_frame(b,cpu->sp,off+8u,0x29,0x4c) &&
               stage_zero_frame(b,cpu->sp,off+10u,0x18,0x4a)) ||
              (stage_zero_frame(b,cpu->sp,off+8u,0x10,0x4c) &&
               stage_zero_frame(b,cpu->sp,off+10u,0xb8,0x49))) ||
            !stage_zero_frame(b,cpu->sp,off+12u,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,off+14u,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+12u)) return false;
    } else if (stream) {
        off+=2;
        if (!stage_zero_frame(b,cpu->sp,off,0x41,0x31) ||
            !stage_zero_frame(b,cpu->sp,off+4u,0x17,0x31) ||
            !stage_zero_frame(b,cpu->sp,off+6u,0x64,0x4f) ||
            !(stage_zero_frame(b,cpu->sp,off+8u,0xd0,0x49) ||
              stage_zero_frame(b,cpu->sp,off+8u,0x38,0x4a)) ||
            !stage_zero_frame(b,cpu->sp,off+10u,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,off+12u,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,
                off+(stage_zero_frame(b,cpu->sp,off+8u,0x38,0x4a) ? 10u : 16u))) return false;
    } else if (stage_zero_frame(b,cpu->sp,off,0xd6,0x4e) &&
               stage_zero_frame(b,cpu->sp,off+2u,0x41,0x4c) &&
               stage_zero_frame(b,cpu->sp,off+4u,0x11,0x4a)) {
        if (!stage_zero_frame(b,cpu->sp,off+6u,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,off+8u,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+6u)) return false;
    } else if (stage_zero_frame(b,cpu->sp,off,0xd6,0x4e) &&
               stage_zero_frame(b,cpu->sp,off+2u,0x8b,0x44)) {
        if (!(stage_zero_frame(b,cpu->sp,off+4u,0x80,0x44) ||
              stage_zero_frame(b,cpu->sp,off+4u,0xed,0x45)) ||
            !stage_zero_frame(b,cpu->sp,off+6u,0xbc,0x42) ||
            !stage_zero_frame(b,cpu->sp,off+8u,0x9c,0x42) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+6u)) return false;
    } else {
        if (!stage_zero_frame(b,cpu->sp,off,0xd6,0x4e)) return false;
        off+=2;
        if (!(stage_zero_frame(b,cpu->sp,off,0xf4,0x78) ||
              stage_zero_frame(b,cpu->sp,off,0xf2,0x78))) return false;
        off+=2;
        if (!stage_zero_frame(b,cpu->sp,off,0x2a,0x43) ||
            !theron_v1_native_stage_root_frame(b,cpu->sp,off+4u)) return false;
    }
    const uint8_t *code=adv ? advance : scan;
    uint16_t start=adv ? 0x3965 : 0x3a2e;
    size_t size=adv ? sizeof advance : sizeof scan;
    unsigned i=cpu->pc-start;
    if (i>=size) return false;
    uint8_t op=code[i],arg=i+1u<size ? code[i+1u] : 0,v;
    uint16_t addr=(uint16_t)(arg|((uint16_t)(i+2u<size ? code[i+2u] : 0)<<8));
    unsigned len=op==0x9c || op==0xee || op==0xcd || op==0x20 ||
        op==0xad || op==0x8d ? 3u :
        op==0x44 || op==0xb0 || op==0xb2 || op==0xf0 || op==0xa5 ||
        op==0x69 || op==0x85 || op==0x90 || op==0xe6 ||
        op==0xa0 || op==0xb1 ? 2u : 1u;
    if (i+len>size) return false;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(cpu->pc+j),&v) || v!=code[i+j]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(op) {
    case 0x44:
        if (!boot_call(b,&c,(uint16_t)(c.pc+1u),
                (uint16_t)(c.pc+2u+(int8_t)arg))) return false;
        n=8; break;
    case 0x20: if (!boot_call(b,&c,(uint16_t)(c.pc+2u),addr)) return false;
        n=7; break;
    case 0xb0: case 0xf0: case 0x90: case 0xd0: {
        bool take=op==0xb0 ? (c.p&1u)!=0 : op==0x90 ? !(c.p&1u) :
            op==0xf0 ? (c.p&2u)!=0 : !(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x9c: case 0x8d:
        if (!wr(b,addr,op==0x9c ? 0 : c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xb2:
        if (!indirect(b,arg,0,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xb1:
        if (!indirect(b,arg,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x38: c.p|=1u; ++c.pc; n=2; break;
    case 0xa5:
        if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x69: adc(&c,arg); c.pc+=2; n=2; break;
    case 0x85:
        if (!wr(b,(uint16_t)(0x2000u|arg),c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xe6: case 0xee: {
        uint16_t a=op==0xe6 ? (uint16_t)(0x2000u|arg) : addr;
        if (!rd(b,a,&v) || !wr(b,a,++v)) return false;
        nz(&c,v); c.pc+=len; n=op==0xe6 ? 6 : 7; break;
    }
    case 0xcd:
        if (!rd(b,addr,&v)) return false;
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        nz(&c,(uint8_t)(c.a-v)); c.pc+=3; n=5; break;
    case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xa0: c.y=arg; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x60: {
        uint16_t ret=adv ? 0x3a54 : copy ? 0x3a33 :
            inner ? 0x3a2f : stage_zero_frame(b,c.sp,0,0xa2,0x37) ? 0x37a2 : stage_stream ? 0x34e9 : stream ? 0x35fe : 0x4ed6;
        if (!boot_return(b,&c,ret)) return false;
        n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4497 reads three live word pairs for the banked initializer. */
bool theron_v1_native_stage_4497_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4497: case 0x4498: case 0x449a: case 0x449c: case 0x449d:
    case 0x449f: case 0x44a1: case 0x44a2: case 0x44a4: case 0x44a6:
    case 0x44a7: case 0x44a9: case 0x44ab: case 0x44ac: case 0x44ae:
    case 0x44b0: case 0x44b1: case 0x44b3: case 0x44b5: case 0x44b7:
    case 0x44ba: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4497_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc8,0xb1,0x1c,0x85,0x11,0xc8,0xb1,0x1c,
        0x85,0x10,0xc8,0xb1,0x1c,0x85,0x13,0xc8,0xb1,0x1c,0x85,0x12,
        0xc8,0xb1,0x1c,0x85,0x15,0xc8,0xb1,0x1c,0x85,0x14,0xa9,0x01,
        0x20,0xb7,0x3a,0x4c,0x05,0x41};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4497_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0xc9,0x42) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,0)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x4497u;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0x20 || op==0x4c ? 3u :
        op==0xb1 || op==0x85 || op==0xa9 ? 2u : 1u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    unsigned n;
    switch(op) {
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xb1: if (!indirect(b,0x1c,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x85: if (!wr(b,(uint16_t)(0x2000u|arg),c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x20: if (!boot_call(b,&c,0x44b9,0x3ab7)) return false;
        n=7; break;
    case 0x4c: c.pc=0x4105; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Bank-$82 $45B1 builds the two products used by its next initializer. */
bool theron_v1_native_stage_45b1_owns(uint16_t pc)
{
    switch(pc) {
    case 0x45b1: case 0x45b3: case 0x45b4: case 0x45b6: case 0x45b8:
    case 0x45ba: case 0x45bd: case 0x45bf: case 0x45c1: case 0x45c3:
    case 0x45c5: case 0x45c7: case 0x45c9: case 0x45cb: case 0x45ce:
    case 0x45d0: case 0x45d2: case 0x45d4: case 0x45d6: case 0x45d9: case 0x45db: case 0x45dc:
    case 0x45df: case 0x45e0: case 0x45e1: case 0x45e4: case 0x45e6: case 0x45e9:
    case 0x45eb: case 0x45ed: case 0x45ef: case 0x45f1: case 0x45f3: case 0x45f6: case 0x45f8: case 0x45fa: case 0x45fc:
    case 0x45fe: case 0x4600: case 0x4603: case 0x4605: case 0x4607:
    case 0x4609: case 0x460b: case 0x460e: case 0x460f: case 0x4610:
    case 0x4611: case 0x4614: case 0x4616: case 0x4618: case 0x461a:
    case 0x461c: case 0x461e: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_45b1_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x12,0x48,0xa4,0x11,0xa9,0x08,
        0x85,0x0e,0x20,0x96,0x46,0xa5,0x0e,0x85,0x54,0xa5,0x0f,0x85,
        0x55,0x84,0x10,0xa9,0x08,0x85,0x0e,0x20,0x96,0x46,0xa5,0x0e,
        0x85,0x52,0xa5,0x0f,0x85,0x53,0x20,0x52,0x45,
        0xa5,0x13,0x0a,0x8d,0xb8,0x47,0x68,0x0a,0x8d,0xb9,0x47,
        0xc6,0x5a,0x20,0x32,0x49,0x64,0x5a,0xa5,0x14,0x85,0x0e,
        0xa5,0x15,0x85,0x0f,0x20,0x8e,0x45,
        0xa5,0x02,0x85,0x06,0xa5,0x03,0x85,0x07,0xa5,0x56,0x8d,0x6a,
        0x46,0xa5,0x57,0x85,0x16,0xa5,0x58,0x85,0x17,0xad,0xb9,0x47,
        0x4a,0xaa,0xda,0xad,0x6a,0x46,0x85,0x56,0xa5,0x16,0x85,0x57,
        0xa5,0x17,0x85,0x58,0x20,0x4b,0x42};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_45b1_owns(cpu->pc)) return false;
    unsigned off=cpu->pc>=0x4611u ||
        (cpu->pc>0x45b3u && cpu->pc<0x45e0u) ? 1u : 0u;
    if (!stage_zero_frame(b,cpu->sp,off,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,off+7u,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+9u)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x45b1u;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0x20 || op==0x8d || op==0xad ? 3u :
        op==0x48 || op==0x68 || op==0x0a || op==0x4a ||
        op==0xaa || op==0xda ? 1u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    unsigned n;
    switch(op) {
    case 0xa5: case 0xa4:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        if (op==0xa5) c.a=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0x48: if (!boot_push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x85: case 0x84:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x85 ? c.a : c.y)) return false;
        c.pc+=2; n=4; break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xda: if (!boot_push(b,&c,c.x)) return false;
        ++c.pc; n=3; break;
    case 0xad:
        if (!rd(b,(uint16_t)(arg|((uint16_t)code[i+2u]<<8)),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x68: if (!boot_pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x8d:
        if (!wr(b,(uint16_t)(arg|((uint16_t)code[i+2u]<<8)),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),0)) return false;
        c.pc+=2; n=4; break;
    case 0xc6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),--v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x20: {
        uint16_t target=c.pc==0x45d6 ? 0x4552 : c.pc==0x45e6 ? 0x4932 :
            c.pc==0x45f3 ? 0x458e : c.pc==0x461e ? 0x424b : 0x4696;
        if (!boot_call(b,&c,(uint16_t)(c.pc+2u),target)) return false;
        n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4552 derives the dimensions from the two live products. */
bool theron_v1_native_stage_4552_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4552: case 0x4554: case 0x4555: case 0x4556: case 0x4557: case 0x4558: case 0x455a: case 0x455c: case 0x455d: case 0x455e: case 0x455f: case 0x4560: case 0x4562: case 0x4563: case 0x4565: case 0x4567: case 0x456a: case 0x456c: case 0x456d: case 0x456e: case 0x4570: case 0x4571: case 0x4573: case 0x4574: case 0x4576: case 0x4579: case 0x457b: case 0x457d: case 0x457e: case 0x457f: case 0x4581: case 0x4583: case 0x4585: case 0x4586: case 0x4587: case 0x4588: case 0x4589: case 0x458b: case 0x458d: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4552_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x52,0x4a,0x4a,0x4a,0x4a,0x85,0x56,0xa5,0x54,0x4a,0x4a,0x4a,0x4a,0x85,0x57,0x62,0xa6,0x55,0xf0,0x0c,0xad,0xbe,0x47,0x85,0x0e,0x62,0x18,0x65,0x0e,0xca,0xd0,0xfa,0x18,0x65,0x53,0x8d,0xc4,0x47,0xa5,0x54,0x29,0x08,0x4a,0x4a,0x85,0x0e,0xa5,0x52,0x29,0x08,0x4a,0x4a,0x4a,0x18,0x65,0x0e,0x85,0x58,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4552_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0xd8,0x45) ||
        !stage_zero_frame(b,cpu->sp,3,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x4552u,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    uint16_t addr=(uint16_t)(arg|((uint16_t)(i+2u<sizeof code ? code[i+2u] : 0)<<8));
    unsigned len=op==0xad || op==0x8d ? 3u :
        op==0xa5 || op==0x85 || op==0xa6 || op==0xf0 ||
        op==0x65 || op==0xd0 || op==0x29 ? 2u : 1u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xa5: case 0xa6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        if (op==0xa5) c.a=v; else c.x=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x85: if (!wr(b,(uint16_t)(0x2000u|arg),c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x62: c.a=0; ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xad: if (!rd(b,addr,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x8d: if (!wr(b,addr,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x65: if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf0: case 0xd0: {
        bool take=op==0xf0 ? (c.p&2u)!=0 : !(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x60: if (!boot_return(b,&c,0x45d8)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $458E shifts the two-byte product into the next initializer's arguments. */
bool theron_v1_native_stage_458e_owns(uint16_t pc)
{
    switch(pc) {
    case 0x458e: case 0x4590: case 0x4592: case 0x4593: case 0x4595: case 0x4596: case 0x4598: case 0x459a: case 0x459c: case 0x459d: case 0x459f: case 0x45a1: case 0x45a3: case 0x45a5: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_458e_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x64,0x02,0xa5,0x0e,0x4a,0x66,0x02,0x4a,0x66,0x02,0x85,0x03,0xa5,0x0f,0x18,0x65,0x02,0x85,0x02,0x90,0x02,0xe6,0x03,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_458e_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0xf5,0x45) ||
        !stage_zero_frame(b,cpu->sp,2,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,9,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,11)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x458eu,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0x4a || op==0x18 || op==0x60 ? 1u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0x64: case 0x85:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xa5: if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x66: {
        uint16_t a=(uint16_t)(0x2000u|arg);
        if (!rd(b,a,&v)) return false;
        uint8_t out=(uint8_t)((v>>1)|((c.p&1u)<<7));
        c.p=(uint8_t)((c.p&~1u)|(v&1u));
        if (!wr(b,a,out)) return false;
        nz(&c,out); c.pc+=2; n=6; break;
    }
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x65:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x90: {
        bool take=!(c.p&1u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0xe6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),++v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x60: if (!boot_return(b,&c,0x45f5)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $424B initializes the live $4E/$4F product with the $43D6 helper. */
bool theron_v1_native_stage_424b_owns(uint16_t pc)
{
    switch(pc) {
    case 0x424b: case 0x424d: case 0x43d6: case 0x43d8: case 0x43da: case 0x43dc: case 0x43de: case 0x43e0: case 0x43e2: case 0x43e4: case 0x43e6: case 0x43e8: case 0x43ea: case 0x43ec: case 0x43ee: case 0x43ef: case 0x43f1: case 0x43f3: case 0x43f4: case 0x43f6: case 0x43f8: case 0x43fa: case 0x43fc: case 0x43ff: case 0x4401: case 0x4402: case 0x4403: case 0x4405: case 0x4407: case 0x440a: case 0x440b: case 0x440d: case 0x440f: case 0x4412: case 0x4414: case 0x4416: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_424b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x64,0x13,0x20,0xd6,0x43};
    static const uint8_t code[]={0xa5 ,0x57 ,0x85 ,0x4e ,0x64 ,0x4f ,0x6 ,0x4e ,0x26 ,0x4f ,0x6 ,0x4e ,0x26 ,0x4f ,0x6 ,0x4e ,0x26 ,0x4f ,0x6 ,0x4e ,0x26 ,0x4f ,0xa5 ,0x56 ,0x18 ,0x65 ,0x4e ,0x85 ,0x4e ,0x62 ,0x65 ,0x4f ,0x85 ,0x4f ,0x6 ,0x4e ,0x26 ,0x4f ,0xad ,0xc4 ,0x47 ,0xf0 ,0x6 ,0xa ,0x18 ,0x65 ,0x4f ,0x85 ,0x4f ,0xad ,0xcd ,0x47 ,0x18 ,0x65 ,0x4e ,0x85 ,0x4e ,0xad ,0xce ,0x47 ,0x65 ,0x4f ,0x85 ,0x4f ,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_424b_owns(cpu->pc)) return false;
    TheronV1ColdCpu c=*cpu;
    bool helper=c.pc>=0x43d6;
    bool countdown=helper && stage_zero_frame(b,c.sp,0,0xd5,0x42);
    bool row=helper && stage_zero_frame(b,c.sp,0,0x64,0x46);
    unsigned off=countdown ? 5 : helper ? 2 : 0;
    if ((row && (!stage_zero_frame(b,c.sp,3,0xd4,0x3a) ||
        !stage_zero_frame(b,c.sp,10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,c.sp,12)))) return false;
    if (!row && ((helper && !countdown && !stage_zero_frame(b,c.sp,0,0x4f,0x42)) ||
        (countdown && !stage_zero_frame(b,c.sp,3,0x7a,0x42) &&
         !stage_zero_frame(b,c.sp,3,0xa2,0x42)) ||
        !stage_zero_frame(b,c.sp,off,0x20,0x46) ||
        !stage_zero_frame(b,c.sp,off+3,0xd4,0x3a) ||
        !stage_zero_frame(b,c.sp,off+10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,c.sp,off+12))) return false;
    const uint8_t *bytes=helper ? code : caller;
    unsigned i=c.pc-(helper ? 0x43d6u : 0x424bu);
    uint8_t op=bytes[i],arg=i+1u<(helper ? sizeof code : sizeof caller) ? bytes[i+1u] : 0,v;
    unsigned len=op==0xad || op==0x20 ? 3u :
        op==0xa5 || op==0x85 || op==0x64 || op==0x06 ||
        op==0x26 || op==0x65 || op==0xf0 ? 2u : 1u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=bytes[i+j]) return false;
    unsigned n;
    switch(op) {
    case 0x64: case 0x85:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x20: if (!boot_call(b,&c,0x424f,0x43d6)) return false;
        n=7; break;
    case 0xa5:
        if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x06: case 0x26: {
        uint16_t a=(uint16_t)(0x2000u|arg);
        if (!rd(b,a,&v)) return false;
        uint8_t out=(uint8_t)((v<<1)|(op==0x26 ? c.p&1u : 0));
        c.p=(uint8_t)((c.p&~1u)|(v>>7));
        if (!wr(b,a,out)) return false;
        nz(&c,out); c.pc+=2; n=6; break;
    }
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x62: c.a=0; ++c.pc; n=2; break;
    case 0x65:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0xad: {
        uint16_t a=(uint16_t)(arg|((uint16_t)bytes[i+2u]<<8));
        if (!rd(b,a,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0xf0: {
        bool take=(c.p&2u)!=0;
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x60: if (!boot_return(b,&c,row ? 0x4664 : countdown ? 0x42d5 : 0x424f)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4250 loads a pair of source bytes and calls the $43A1 address helper. */
bool theron_v1_native_stage_4250_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4250: case 0x4253: case 0x4255: case 0x4257: case 0x4259: case 0x425a: case 0x425c: case 0x425e: case 0x425f: case 0x4261: case 0x4263: case 0x4264: case 0x43a1: case 0x43a3: case 0x43a5: case 0x43a7: case 0x43a9: case 0x43ab: case 0x43ad: case 0x43af: case 0x43b1: case 0x43b3: case 0x43b5: case 0x43b8: case 0x43b9: case 0x43bb: case 0x43bd: case 0x43c0: case 0x43c2: case 0x43c4: case 0x43c6: case 0x43c7: case 0x43c8: case 0x43ca: case 0x43cc: case 0x43ce: case 0x43cf: case 0x43d1: case 0x43d3: case 0x43d5: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4250_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0xad,0xb8,0x47,0x85,0x11,0xa9,0x2,0x85,0x10,0xc2,0xb1,0x4e,0x85,0x14,0xc8,0xb1,0x4e,0x85,0x15,0xc8,0x20,0xa1,0x43};
    static const uint8_t helper[]={0xa5,0x14,0x85,0xe,0xa5,0x15,0x85,0xf,0x6,0xe,0x26,0xf,0x6,0xe,0x26,0xf,0x6,0xe,0x26,0xf,0xad,0xcb,0x47,0x18,0x65,0xe,0x85,0xe,0xad,0xcc,0x47,0x65,0xf,0x85,0xf,0xa5,0x58,0xa,0x18,0x65,0xe,0x85,0xe,0x85,0x0,0x62,0x65,0xf,0x85,0xf,0x85,0x1,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4250_owns(cpu->pc)) return false;
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc>=0x43a1;
    bool second=sub && stage_zero_frame(b,c.sp,0,0x92,0x42);
    unsigned off=sub ? 2 : 0;
    if ((sub && !second && !stage_zero_frame(b,c.sp,0,0x66,0x42)) ||
        !stage_zero_frame(b,c.sp,off,0x20,0x46) ||
        !stage_zero_frame(b,c.sp,off+3,0xd4,0x3a) ||
        !stage_zero_frame(b,c.sp,off+10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,c.sp,off+12)) return false;
    const uint8_t *code=sub ? helper : caller;
    unsigned i=c.pc-(sub ? 0x43a1u : 0x4250u),n;
    uint8_t op=code[i],arg=i+1u<(sub ? sizeof helper : sizeof caller) ? code[i+1u] : 0,v;
    unsigned len=op==0xad || op==0x20 ? 3u :
        op==0x85 || op==0xa9 || op==0xb1 || op==0xa5 ||
        op==0x06 || op==0x26 || op==0x65 ? 2u : 1u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xad: {
        uint16_t a=(uint16_t)(arg|((uint16_t)code[i+2u]<<8));
        if (!rd(b,a,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0x85: if (!wr(b,(uint16_t)(0x2000u|arg),c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xa5: if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc2: c.y=0; ++c.pc; n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xb1: if (!indirect(b,arg,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x20: if (!boot_call(b,&c,0x4266,0x43a1)) return false;
        n=7; break;
    case 0x06: case 0x26: {
        uint16_t a=(uint16_t)(0x2000u|arg);
        if (!rd(b,a,&v)) return false;
        uint8_t out=(uint8_t)((v<<1)|(op==0x26 ? c.p&1u : 0));
        c.p=(uint8_t)((c.p&~1u)|(v>>7));
        if (!wr(b,a,out)) return false;
        nz(&c,out); c.pc+=2; n=6; break;
    }
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x65:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x62: c.a=0; ++c.pc; n=2; break;
    case 0x60: if (!boot_return(b,&c,second ? 0x4292 : 0x4266)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4267 copies the selected source words through the $42A6 BSR loop. */
bool theron_v1_native_stage_4267_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4267: case 0x4269: case 0x426b: case 0x426d: case 0x426e: case 0x426f: case 0x4271: case 0x4273: case 0x4275: case 0x4276: case 0x42a6: case 0x42a7: case 0x42a9: case 0x42ab: case 0x42ad: case 0x42b0: case 0x42b1: case 0x42b2: case 0x42b4: case 0x42b7: case 0x42b8: case 0x42b9: case 0x42bb: case 0x42bd: case 0x42be: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4267_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0xa5,0x58,0x29,0x1,0x49,0x3,0x3a,0xaa,0x64,0x12,0x44,0x33,0xc6,0x11,0xca,0xd0,0xf9};
    static const uint8_t helper[]={0xda,0xa4,0x12,0xa6,0x13,0xb1,0x0,0x9d,0xe0,0x47,0xc8,0xe8,0xb1,0x0,0x9d,0xe0,0x47,0xc8,0xe8,0x84,0x12,0x86,0x13,0xfa,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4267_owns(cpu->pc)) return false;
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc>=0x42a6;
    unsigned off=sub ? (c.pc==0x42a6 || c.pc==0x42be ? 2 : 3) : 0;
    if ((sub && !stage_zero_frame(b,c.sp,off-2,0x72,0x42) &&
         !stage_zero_frame(b,c.sp,off-2,0x98,0x42)) ||
        !stage_zero_frame(b,c.sp,off,0x20,0x46) ||
        !stage_zero_frame(b,c.sp,off+3,0xd4,0x3a) ||
        !stage_zero_frame(b,c.sp,off+10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,c.sp,off+12)) return false;
    const uint8_t *code=sub ? helper : caller;
    unsigned i=c.pc-(sub ? 0x42a6u : 0x4267u),n;
    uint8_t op=code[i],arg=i+1u<(sub ? sizeof helper : sizeof caller) ? code[i+1u] : 0,v;
    unsigned len=op==0x9d ? 3u :
        op==0xa5 || op==0x29 || op==0x49 || op==0x64 || op==0x44 ||
        op==0xc6 || op==0xd0 || op==0xa4 || op==0xa6 || op==0xb1 ||
        op==0x84 || op==0x86 ? 2u : 1u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xa5: case 0xa4: case 0xa6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        if (op==0xa5) c.a=v; else if (op==0xa4) c.y=v; else c.x=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x49: c.a^=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x64: if (!wr(b,(uint16_t)(0x2000u|arg),0)) return false;
        c.pc+=2; n=4; break;
    case 0x44: if (!boot_call(b,&c,0x4272,0x42a6)) return false;
        n=8; break;
    case 0xc6: if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),--v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xd0: {
        bool take=!(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0xda: if (!boot_push(b,&c,c.x)) return false;
        ++c.pc; n=3; break;
    case 0xb1: if (!indirect(b,arg,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x9d: {
        uint16_t a=(uint16_t)((arg|((uint16_t)code[i+2u]<<8))+c.x);
        if (!wr(b,a,c.a)) return false;
        c.pc+=3; n=5; break;
    }
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x84: case 0x86:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x84 ? c.y : c.x)) return false;
        c.pc+=2; n=4; break;
    case 0xfa: if (!boot_pop(b,&c,&c.x)) return false;
        nz(&c,c.x); ++c.pc; n=4; break;
    case 0x60: if (!boot_return(b,&c,stage_zero_frame(b,c.sp,0,0x98,0x42) ? 0x4298 : 0x4272)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4278 advances the live countdown; $42BF may call the product helper. */
bool theron_v1_native_stage_4278_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4278: case 0x42bf: case 0x42c1: case 0x42c3: case 0x42c5: case 0x42c7: case 0x42c9: case 0x42cb: case 0x42ce: case 0x42cf: case 0x42d0: case 0x42d3: case 0x42d6: case 0x42d7: case 0x42da: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4278_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xe6,0x56,0xa6,0x56,0xe0,0x10,0xd0,0x13,0x64,0x56,0x64,0x10,0xad,0xc4,0x47,0x48,0x1a,0x8d,0xc4,0x47,0x20,0xd6,0x43,0x68,0x8d,0xc4,0x47,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4278_owns(cpu->pc)) return false;
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc!=0x4278;
    unsigned off=sub && c.pc>=0x42cf && c.pc<=0x42d6 ? 3 : sub ? 2 : 0;
    if ((sub && !stage_zero_frame(b,c.sp,off-2,0x7a,0x42) &&
         !stage_zero_frame(b,c.sp,off-2,0xa2,0x42)) ||
        !stage_zero_frame(b,c.sp,off,0x20,0x46) ||
        !stage_zero_frame(b,c.sp,off+3,0xd4,0x3a) ||
        !stage_zero_frame(b,c.sp,off+10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,c.sp,off+12)) return false;
    uint8_t v;
    if (!sub) {
        for (unsigned j=0;j<3;j++)
            if (!rd(b,(uint16_t)(0x4278u+j),&v) ||
                v!=(j==0 ? 0x20 : j==1 ? 0xbf : 0x42)) return false;
        if (!boot_call(b,&c,0x427a,0x42bf)) return false;
        *cpu=c; *cycles=7; return true;
    }
    unsigned i=c.pc-0x42bfu,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0;
    unsigned len=op==0xad || op==0x8d || op==0x20 ? 3u :
        op==0xe6 || op==0xa6 || op==0xe0 || op==0xd0 || op==0x64 ? 2u : 1u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xe6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),++v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0xa6: if (!rd(b,(uint16_t)(0x2000u|arg),&c.x)) return false;
        nz(&c,c.x); c.pc+=2; n=4; break;
    case 0xe0:
        c.p=(uint8_t)((c.p&~1u)|(c.x>=arg ? 1u : 0u));
        nz(&c,(uint8_t)(c.x-arg)); c.pc+=2; n=2; break;
    case 0xd0: {
        bool take=!(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x64: if (!wr(b,(uint16_t)(0x2000u|arg),0)) return false;
        c.pc+=2; n=4; break;
    case 0xad: case 0x8d: {
        uint16_t a=(uint16_t)(arg|((uint16_t)code[i+2u]<<8));
        if (op==0xad) {
            if (!rd(b,a,&c.a)) return false;
            nz(&c,c.a);
        } else if (!wr(b,a,c.a)) return false;
        c.pc+=3; n=5; break;
    }
    case 0x48: if (!boot_push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x20: if (!boot_call(b,&c,0x42d5,0x43d6)) return false;
        n=7; break;
    case 0x68: if (!boot_pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x60: if (!boot_return(b,&c,stage_zero_frame(b,c.sp,0,0xa2,0x42) ? 0x42a2 : 0x427a)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $427B advances the live source pointer for the second address calculation. */
bool theron_v1_native_stage_427b_owns(uint16_t pc)
{
    switch(pc) {
    case 0x427b: case 0x427d: case 0x427f: case 0x4281: case 0x4283: case 0x4285: case 0x4287: case 0x4289: case 0x428b: case 0x428c: case 0x428e: case 0x4290: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_427b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x58,0x29,0x2,0x85,0x58,0xa4,0x10,0xe6,0x10,0xe6,0x10,0xb1,0x4e,0x85,0x14,0xc8,0xb1,0x4e,0x85,0x15,0x20,0xa1,0x43};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_427b_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0x20,0x46) ||
        !stage_zero_frame(b,cpu->sp,3,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x427bu,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0x20 ? 3u : op==0xc8 ? 1u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xa5: case 0xa4:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        if (op==0xa5) c.a=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x85: if (!wr(b,(uint16_t)(0x2000u|arg),c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xe6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),++v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0xb1: if (!indirect(b,arg,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x20: if (!boot_call(b,&c,0x4292,0x43a1)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4293 repeats the word-copy BSR twice per row. */
bool theron_v1_native_stage_4293_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4293: case 0x4295: case 0x4297: case 0x4299: case 0x429b: case 0x429d: case 0x429e: case 0x42a0: case 0x42a3: case 0x42a5: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4293_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa2,0x2,0x64,0x12,0x44,0xd,0xc6,0x11,0xf0,0x8,0xca,0xd0,0xf7,0x20,0xbf,0x42,0x80,0xdc,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4293_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0x20,0x46) ||
        !stage_zero_frame(b,cpu->sp,3,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x4293u,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0x20 ? 3u : op==0xca || op==0x60 ? 1u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xa2: c.x=arg; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x64: if (!wr(b,(uint16_t)(0x2000u|arg),0)) return false;
        c.pc+=2; n=4; break;
    case 0x44: if (!boot_call(b,&c,0x4298,0x42a6)) return false;
        n=8; break;
    case 0xc6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),--v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0xf0: case 0xd0: case 0x80: {
        bool take=op==0x80 || (op==0xf0 ? (c.p&2u)!=0 : !(c.p&2u));
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x20: if (!boot_call(b,&c,0x42a2,0x42bf)) return false;
        n=7; break;
    case 0x60: if (!boot_return(b,&c,0x4620)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4621 prepares the VDC transfer and calls its live hardware owner. */
bool theron_v1_native_stage_4621_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4621: case 0x4623: case 0x4625: case 0x4627: case 0x4629: case 0x462b: case 0x462d: case 0x462f: case 0x4631: case 0x4634: case 0x4636: case 0x4638: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4621_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,0xe0,0x85,0x0,0xa9,0x47,0x85,0x1,0xa5,0x6,0x85,0x2,0xa5,0x7,0x85,0x3,0xad,0xb8,0x47,0x85,0xe,0x64,0xf,0x20,0x6b,0x46};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4621_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,1,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,8,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,10)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x4621u,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0xad || op==0x20 ? 3u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xa5: if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xad: if (!rd(b,(uint16_t)(arg|((uint16_t)code[i+2u]<<8)),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x85: case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x20: if (!boot_call(b,&c,0x463a,0x466b)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $466B programs the VDC and patches the live TIA operands in CD RAM. */
bool theron_v1_native_stage_466b_owns(uint16_t pc)
{
    switch(pc) {
    case 0x466b: case 0x466d: case 0x466f: case 0x4671: case 0x4674: case 0x4676: case 0x4679: case 0x467b: case 0x467d: case 0x467f: case 0x4682: case 0x4684: case 0x4687: case 0x4689: case 0x468c: case 0x4693: case 0x4695: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_466b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc6,0x5a,0x3,0x0,0xa5,0x2,0x8d,0x2,0x0,0xa5,0x3,0x8d,0x3,0x0,0x3,0x2,0xa5,0xe,0xf0,0x14,0x8d,0x91,0x46,0xa5,0x0,0x8d,0x8d,0x46,0xa5,0x1,0x8d,0x8e,0x46,0xe3,0x0,0x0,0x2,0x0,0x0,0x0,0x64,0x5a,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_466b_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0x3a,0x46) ||
        !stage_zero_frame(b,cpu->sp,3,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,10,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x466bu,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0x8d ? 3u : op==0xe3 ? 7u : op==0x60 ? 1u : 2u;
    /* TIA's source and length are rewritten by the preceding STA instructions. */
    for (unsigned j=0;j<len;j++) {
        if (op==0xe3 && (j==1 || j==2 || j==5)) continue;
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    }
    switch(op) {
    case 0xc6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),--v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x03:
        if (!b->storage.write_other ||
            !b->storage.write_other(b->storage.other_context,0x1fe000u,arg)) return false;
        c.pc+=2; n=4; break;
    case 0xa5: if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x8d:
        if (!wr(b,(uint16_t)(arg|((uint16_t)code[i+2u]<<8)),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xf0: {
        bool take=(c.p&2u)!=0;
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0xe3: {
        uint8_t lo,hi,count;
        if (!rd(b,0x468d,&lo) || !rd(b,0x468e,&hi) ||
            !rd(b,0x4691,&count) || !count) return false;
        uint16_t src=(uint16_t)(lo|((uint16_t)hi<<8));
        for (unsigned j=0;j<count;j++) {
            if (!rd(b,(uint16_t)(src+j),&v) || !wr(b,(uint16_t)(2u+(j&1u)),v))
                return false;
        }
        c.pc+=7; n=17u+6u*count; break;
    }
    case 0x64: if (!wr(b,(uint16_t)(0x2000u|arg),0)) return false;
        c.pc+=2; n=4; break;
    case 0x60: if (!boot_return(b,&c,0x463a)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $463B advances the live row pointer and restores the saved column index. */
bool theron_v1_native_stage_463b_owns(uint16_t pc)
{
    switch(pc) {
    case 0x463b: case 0x463d: case 0x463e: case 0x4640: case 0x4642: case 0x4644: case 0x4646: case 0x4648: case 0x464a: case 0x464c: case 0x464e: case 0x4650: case 0x4652: case 0x4654: case 0x4656: case 0x4658: case 0x465b: case 0x465c: case 0x465f: case 0x4662: case 0x4665: case 0x4666: case 0x4667: case 0x4669: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_463b_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,0x40,0x18,0x65,0x6,0x85,0x6,0x90,0x2,0xe6,0x7,0xa5,0x17,0x49,0x2,0x85,0x17,0xd0,0x17,0xe6,0x16,0xa5,0x16,0xc9,0x10,0xd0,0xf,0x64,0x16,0xad,0xbe,0x47,0x18,0x6d,0xc4,0x47,0x8d,0xc4,0x47,0x20,0xd6,0x43,0xfa,0xca,0xd0,0xa7,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_463b_owns(cpu->pc)) return false;
    unsigned off=cpu->pc<=0x4665 ? 1 : 0;
    if (!stage_zero_frame(b,cpu->sp,off,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,off+7,0xb9,0x44) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+9)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x463bu,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0xad || op==0x6d || op==0x8d || op==0x20 ? 3u :
        op==0x18 || op==0xfa || op==0xca || op==0x60 ? 1u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xa5: if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x85: case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x65: case 0x6d: {
        uint16_t a=op==0x65 ? (uint16_t)(0x2000u|arg) :
            (uint16_t)(arg|((uint16_t)code[i+2u]<<8));
        if (!rd(b,a,&v)) return false;
        adc(&c,v); c.pc+=len; n=op==0x65 ? 4 : 5; break;
    }
    case 0xad: case 0x8d: {
        uint16_t a=(uint16_t)(arg|((uint16_t)code[i+2u]<<8));
        if (op==0xad) {
            if (!rd(b,a,&c.a)) return false;
            nz(&c,c.a);
        } else if (!wr(b,a,c.a)) return false;
        c.pc+=3; n=5; break;
    }
    case 0xe6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),++v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x49: c.a^=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc9:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=arg ? 1u : 0u));
        nz(&c,(uint8_t)(c.a-arg)); c.pc+=2; n=2; break;
    case 0x90: case 0xd0: {
        bool take=op==0x90 ? !(c.p&1u) : !(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x20: if (!boot_call(b,&c,0x4664,0x43d6)) return false;
        n=7; break;
    case 0xfa: if (!boot_pop(b,&c,&c.x)) return false;
        nz(&c,c.x); ++c.pc; n=4; break;
    case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x60: if (!boot_return(b,&c,0x3ad4)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Stage-two dispatch entries $461D..$4635 share the $463B stream-byte
 * helper and $4641 far call in both authenticated regional images. */
static bool stage_461d_owns(uint16_t pc)
{
    switch(pc) {
    case 0x461d: case 0x461f: case 0x4621: case 0x4623: case 0x4625:
    case 0x4627: case 0x4629: case 0x462b: case 0x462d: case 0x462f:
    case 0x4631: case 0x4633: case 0x4635: case 0x4637: case 0x4639:
    case 0x463b: case 0x463c: case 0x463e: case 0x4640:
    case 0x4641: case 0x4644: return true;
    default: return false;
    }
}
static bool stage_461d_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles)
{
    static const uint8_t code[]={
        0x44,0x1c,0xa9,0x09,0x80,0x1e, 0x44,0x16,0xa9,0x0b,0x80,0x18,
        0x44,0x10,0xa9,0x0c,0x80,0x12, 0x44,0x0a,0xa9,0x0d,0x80,0x0c,
        0x44,0x04,0xa9,0x0e,0x80,0x06, 0xc8,0xb1,0x1c,0x85,0x0e,0x60,
        0x20,0xb7,0x3a,0x4c,0xf5,0x40};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 || !stage_461d_owns(cpu->pc))
        return false;
    bool sub=cpu->pc>=0x463bu && cpu->pc<=0x4640u;
    static const uint8_t returns[]={0x1e,0x24,0x2a,0x30,0x36};
    if (sub) {
        bool frame=false;
        for (unsigned j=0;j<sizeof returns;j++)
            if (stage_zero_frame(b,cpu->sp,0,returns[j],0x46)) frame=true;
        if (!frame) return false;
    }
    if (!theron_v1_native_stage_root_frame(b,cpu->sp,sub?2u:0u)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x461du+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x461d: case 0x4623: case 0x4629: case 0x462f: case 0x4635: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!boot_call(b,&c,ret,0x463b)) return false;
        n=8; break;
    }
    case 0x461f: case 0x4625: case 0x462b: case 0x4631: case 0x4637:
        c.a=c.pc==0x461f?9:c.pc==0x4625?11:c.pc==0x462b?12:
            c.pc==0x4631?13:14;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4621: case 0x4627: case 0x462d: case 0x4633: case 0x4639:
        c.pc=0x4641; n=4; break;
    case 0x463b: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x463c: if (!indirect(b,0x1c,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x463e: if (!wr(b,0x200e,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x4640: {
        uint16_t ret=0;
        for (unsigned j=0;j<sizeof returns;j++)
            if (stage_zero_frame(b,c.sp,0,returns[j],0x46)) ret=0x4600u|returns[j];
        if (!ret || !boot_return(b,&c,ret)) return false;
        n=7; break;
    }
    case 0x4641: if (!boot_call(b,&c,0x4643,0x3ab7)) return false;
        n=7; break;
    case 0x4644: c.pc=0x40f5; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Bank-$80 $45F8 reads a stream word for the next far call. */
bool theron_v1_native_stage_45f8_bank80_owns(uint16_t pc)
{
    if (stage_461d_owns(pc)) return true;

    switch(pc) {
    case 0x45f8: case 0x45fa: case 0x45fc: case 0x45fe: case 0x4600: case 0x4602: case 0x4604: case 0x4605:
    case 0x4607: case 0x4609: case 0x460a: case 0x460c: case 0x460e: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_45f8_bank80_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (cpu && stage_461d_owns(cpu->pc)) return stage_461d_step(b,cpu,cycles);

    static const uint8_t caller[]={0x44,0x0a,0xa9,0x08,0x80,0x11};
    static const uint8_t second[]={0x44,0x04,0xa9,0x0a,0x80,0x0b};
    static const uint8_t helper[]={0xc8,0xb1,0x1c,0x85,0x0e,0xc8,0xb1,0x1c,0x85,0x10,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_45f8_bank80_owns(cpu->pc)) return false;
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc>=0x4604;
    if ((sub && !stage_zero_frame(b,c.sp,0,0xf9,0x45) &&
         !stage_zero_frame(b,c.sp,0,0xff,0x45)) ||
        !theron_v1_native_stage_root_frame(b,c.sp,sub ? 2 : 0)) return false;
    bool other=!sub && c.pc>=0x45feu;
    const uint8_t *code=sub ? helper : other ? second : caller;
    unsigned i=c.pc-(sub ? 0x4604u : other ? 0x45feu : 0x45f8u),n;
    uint8_t op=code[i],arg=i+1u<(sub ? sizeof helper : other ? sizeof second : sizeof caller) ? code[i+1u] : 0,v;
    unsigned len=op==0x44 || op==0xa9 || op==0x80 || op==0xb1 || op==0x85 ? 2u : 1u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0x44: if (!boot_call(b,&c,other ? 0x45ff : 0x45f9,0x4604)) return false;
        n=8; break;
    case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x80: c.pc=(uint16_t)(c.pc+2u+(int8_t)arg); n=4; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xb1: if (!indirect(b,arg,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x85: if (!wr(b,(uint16_t)(0x2000u|arg),c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x60: if (!boot_return(b,&c,stage_zero_frame(b,c.sp,0,0xff,0x45) ? 0x45ff : 0x45f9)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4CFE updates the live object record indexed by $10. */
bool theron_v1_native_stage_4cfe_owns(uint16_t pc)
{
    switch(pc) {
     case 0x4d3f: case 0x4d41: case 0x4d43: case 0x4d45: case 0x4d47:
     case 0x4d49: case 0x4d4c: case 0x4d4e: case 0x4d50: case 0x4d52: case 0x4d54:
     case 0x4d55: case 0x4d57: case 0x4d59: case 0x4d5b: case 0x4d5c: case 0x4d5d: case 0x4d60: case 0x4d62: case 0x4d63: case 0x4d66: case 0x4d68: case 0x4d6a: case 0x4d6c: case 0x4d6e: case 0x4d70: case 0x4d72: case 0x4d75: case 0x4d76: case 0x4d78: case 0x4d7a: case 0x4d7d: case 0x4d7f: case 0x4d81: case 0x4d83: case 0x4d85: case 0x4d87: case 0x4d88: case 0x4d8a: case 0x4d8c: case 0x4d8e: case 0x4d90: case 0x4d92: case 0x4d94: case 0x4cfe: case 0x4d00: case 0x4d03: case 0x4d05: case 0x4d06: case 0x4d07: case 0x4d0a: case 0x4d0c: case 0x4d0d: case 0x4d10: case 0x4d12: case 0x4d14: case 0x4d16: case 0x4d18: case 0x4d1a: case 0x4d1c: case 0x4d1f: case 0x4d20: case 0x4d22: case 0x4d24: case 0x4d27: case 0x4d29: case 0x4d2b: case 0x4d2d: case 0x4d2f: case 0x4d31: case 0x4d32: case 0x4d34: case 0x4d36: case 0x4d38: case 0x4d3a: case 0x4d3c: case 0x4d3e: case 0x4da2: case 0x4da4: case 0x4da6: case 0x4da8: case 0x4daa: case 0x4dac: case 0x4dad: case 0x4dae: case 0x4daf: case 0x4db0: case 0x4db1: case 0x4db2: case 0x4db4: case 0x4db6: case 0x4db8: case 0x4dba: return true;
    default: return false;
    }
}
static bool stage_4cfe_write_indirect(TheronV1SceneColdMappedBus *b,
    uint8_t zp,uint8_t y,uint8_t v)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2000u|zp),&lo) &&
        rd(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)),&hi) &&
        wr(b,(uint16_t)((lo|((uint16_t)hi<<8))+y),v);
}
/* Track 02 $4D3F sets the object pointer and conditionally updates
 * its flags. The far trampoline saves five registers above the $4643
 * caller. BBR7 preserves the CPU flags. */
static bool stage_4d3f_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x0e,0x85,0x10,0xc6,0x5a,0x44,0x5b,
        0xb2,0x00,0x7f,0x10,0x02,0x29,0x7f,0x29,0xfd,0x92,0x00,0x64,0x5a,0x60};
    if (!stage_zero_frame(b,cpu->sp,0,0xd4,0x3a) ||
        !stage_zero_frame(b,cpu->sp,7,0x43,0x46) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,9)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4d3fu+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x4d3f:
        if (!rd(b,0x200e,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4d41:
        if (!wr(b,0x2010,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x4d43:
        if (!rd(b,0x205a,&v) || !wr(b,0x205a,--v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x4d45:
        if (!boot_call(b,&c,0x4d46,0x4da2)) return false;
        n=8; break;
    case 0x4d47:
        if (!indirect(b,0,0,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4d49:
        if (!rd(b,0x2010,&v)) return false;
        if (!(v&0x80u)) { c.pc=0x4d4e; n=8; }
        else { c.pc=0x4d4c; n=6; }
        break;
    case 0x4d4c: case 0x4d4e:
        c.a&=c.pc==0x4d4c ? 0x7fu : 0xfdu;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4d50:
        if (!stage_4cfe_write_indirect(b,0,0,c.a)) return false;
        c.pc+=2; n=7; break;
    case 0x4d52:
        if (!wr(b,0x205a,0)) return false;
        c.pc+=2; n=4; break;
    case 0x4d54:
        if (!boot_return(b,&c,0x3ad4)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
bool theron_v1_native_stage_4cfe_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 &&
        b->mpr[7]==0 && cpu->pc>=0x4d3fu && cpu->pc<=0x4d54u)
        return stage_4d3f_step(b,cpu,cycles);
    static const uint8_t code[]={0xc6,0x5a,0x20,0xa2,0x4d,0xa5,0x10,0xa,0x18,0x6d,0xe5,0x4d,0x85,0x2,0x62,0x6d,0xe6,0x4d,0x85,0x3,0xa0,0x1,0xb2,0x2,0x85,0xe,0xb1,0x2,0x85,0xf,0xad,0xe3,0x4d,0x18,0x65,0xe,0x85,0xe,0xad,0xe4,0x4d,0x65,0xf,0x85,0xf,0xa0,0xc,0xa5,0xe,0x91,0x0,0xc8,0xa5,0xf,0x91,0x0,0xb2,0x0,0x9,0x2,0x92,0x0,0x64,0x5a,0x60};
    static const uint8_t second[]={0xc6,0x5a,0x44,0x49,0xa5,0x10,0xa,0x18,0x6d,0xe7,0x4d,0x85,0x2,0x62,0x6d,0xe8,0x4d,0x85,0x3,0xa0,0x1,0xb2,0x2,0x85,0xe,0xb1,0x2,0x85,0xf,0xad,0xe3,0x4d,0x18,0x65,0xe,0x85,0xe,0xad,0xe4,0x4d,0x65,0xf,0x85,0xf,0xa0,0x14,0xa5,0xe,0x91,0x0,0xc8,0xa5,0xf,0x91,0x0,0xb2,0x0,0x9,0x1,0x92,0x0,0x64,0x5a,0x60};
    static const uint8_t helper[]={0xa9,0xef,0x85,0x0,0xa9,0x4d,0x85,0x1,0xa5,0xe,0xa,0xa,0xa,0xa,0xa,0x18,0x65,0x0,0x85,0x0,0x90,0x2,0xe6,0x1,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4cfe_owns(cpu->pc)) return false;
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc>=0x4da2;
    unsigned off=sub ? 2 : 0;
    if ((sub && !stage_zero_frame(b,c.sp,0,0x02,0x4d) &&
         !stage_zero_frame(b,c.sp,0,0x58,0x4d) &&
         !stage_zero_frame(b,c.sp,0,0x46,0x4d)) ||
        !stage_zero_frame(b,c.sp,off,0xd4,0x3a) ||
        !(sub && stage_zero_frame(b,c.sp,0,0x46,0x4d) ?
          stage_zero_frame(b,c.sp,off+7,0x43,0x46) :
          stage_zero_frame(b,c.sp,off+7,0x11,0x46)) ||
        !theron_v1_native_stage_root_frame(b,c.sp,off+9)) return false;
    bool other=!sub && c.pc>=0x4d55u;
    const uint8_t *bytes=sub ? helper : other ? second : code;
    unsigned i=c.pc-(sub ? 0x4da2u : other ? 0x4d55u : 0x4cfeu),n;
    uint8_t op=bytes[i],arg=i+1u<(sub ? sizeof helper : other ? sizeof second : sizeof code) ? bytes[i+1u] : 0,v;
    unsigned len=op==0x20 || op==0x6d || op==0xad ? 3u :
        op==0x0a || op==0x18 || op==0x62 || op==0xc8 || op==0x60 ? 1u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=bytes[i+j]) return false;
    switch(op) {
    case 0xc6: case 0xe6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        v=(uint8_t)(v+(op==0xc6 ? -1 : 1));
        if (!wr(b,(uint16_t)(0x2000u|arg),v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x44: if (!boot_call(b,&c,0x4d58,0x4da2)) return false;
        n=8; break;
    case 0x20: if (!boot_call(b,&c,0x4d02,0x4da2)) return false;
        n=7; break;
    case 0xa9: case 0xa0:
        if (op==0xa9) c.a=arg; else c.y=arg;
        nz(&c,arg); c.pc+=2; n=2; break;
    case 0xa5: if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x85: case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),op==0x64 ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x62: c.a=0; ++c.pc; n=2; break;
    case 0x6d: case 0xad: {
        uint16_t a=(uint16_t)(arg|((uint16_t)bytes[i+2u]<<8));
        if (!rd(b,a,&v)) return false;
        if (op==0x6d) adc(&c,v); else { c.a=v; nz(&c,v); }
        c.pc+=3; n=5; break;
    }
    case 0x65: if (!rd(b,(uint16_t)(0x2000u|arg),&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0xb1: case 0xb2:
        if (!indirect(b,arg,op==0xb1 ? c.y : 0,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=op==0xb1 ? 7 : 7; break;
    case 0x91: case 0x92:
        if (!stage_4cfe_write_indirect(b,arg,op==0x91 ? c.y : 0,c.a)) return false;
        c.pc+=2; n=7; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x09: c.a|=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x90: {
        bool take=!(c.p&1u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
        n=take ? 4 : 2; break;
    }
    case 0x60: if (!boot_return(b,&c,sub ?
            (stage_zero_frame(b,c.sp,0,0x58,0x4d) ? 0x4d58 :
             stage_zero_frame(b,c.sp,0,0x46,0x4d) ? 0x4d46 : 0x4d02) : 0x3ad4)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4CBF writes the live VDC control state through the hardware ports. */
bool theron_v1_native_stage_4cbf_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4cbf: case 0x4cc1: case 0x4cc4: case 0x4cc7: case 0x4cc9: case 0x4ccb: case 0x4cce: case 0x4cd1: case 0x4cd4: case 0x4cd7: case 0x4cd9: case 0x4cdb: case 0x4cdd: case 0x4ce0: case 0x4ce2: return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4cbf_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,0x40,0x8d,0xd9,0x27,0x8d,0xda,0x4d,0xc6,0x5a,0x3,0x13,0xad,0xda,0x27,0x8d,0x2,0x0,0xad,0xdb,0x27,0x8d,0x3,0x0,0x3,0x5,0xe7,0xf3,0xa5,0xf3,0x8d,0x2,0x0,0x64,0x5a,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4cbf_owns(cpu->pc) ||
        !stage_zero_frame(b,cpu->sp,0,0xd4,0x3a) ||
        (!stage_zero_frame(b,cpu->sp,7,0xf4,0x45) &&
         !stage_zero_frame(b,cpu->sp,7,0x43,0x46)) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,9)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned i=c.pc-0x4cbfu,n;
    uint8_t op=code[i],arg=i+1u<sizeof code ? code[i+1u] : 0,v;
    unsigned len=op==0x8d || op==0xad ? 3u : op==0x60 ? 1u : 2u;
    for (unsigned j=0;j<len;j++)
        if (!rd(b,(uint16_t)(c.pc+j),&v) || v!=code[i+j]) return false;
    switch(op) {
    case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xa5: if (!rd(b,(uint16_t)(0x2000u|arg),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xad: if (!rd(b,(uint16_t)(arg|((uint16_t)code[i+2u]<<8)),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x8d:
        if (!wr(b,(uint16_t)(arg|((uint16_t)code[i+2u]<<8)),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xc6:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),--v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x03:
        if (!b->storage.write_other ||
            !b->storage.write_other(b->storage.other_context,0x1fe000u,arg)) return false;
        c.pc+=2; n=4; break;
    case 0xe7:
        if (!rd(b,(uint16_t)(0x2000u|arg),&v) ||
            !wr(b,(uint16_t)(0x2000u|arg),(uint8_t)(v|0x40u))) return false;
        c.pc+=2; n=7; break;
    case 0x64:
        if (!wr(b,(uint16_t)(0x2000u|arg),0)) return false;
        c.pc+=2; n=4; break;
    case 0x60: if (!boot_return(b,&c,0x3ad4)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The $4409 path sets the CDDA fade, derives the live track selector,
 * then calls System Card CD_PLAY. The helper uses decimal ADC. */
bool theron_v1_native_stage_4409_owns(uint16_t pc)
{
    switch(pc) {
    case 0x4409: case 0x440a: case 0x440d: case 0x440f: case 0x4412:
    case 0x4415: case 0x4417: case 0x4419: case 0x441a: case 0x441d:
    case 0x441f: case 0x4420: case 0x4421: case 0x4423: case 0x4425:
    case 0x4426: case 0x4428: case 0x442a: case 0x442c: case 0x442e:
        return true;
    default: return false;
    }
}
bool theron_v1_native_stage_4409_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0x62,0x20,0x2d,0xe0,0x44,0x06,0x20,0x12,0xe0,0x4c,0xf5,0x40,
        0xa0,0x01,0xb1,0x1c,0xaa,0xbd,0x3c,0x4b,0x85,0xf8,0x18,0xf8,
        0x69,0x01,0x85,0xfc,0xd8,0xa9,0x80,0x85,0xfb,0xa9,0x83,0x85,
        0xff,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x20u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !theron_v1_native_stage_4409_owns(cpu->pc)) return false;
    bool decimal=cpu->pc==0x4421 || cpu->pc==0x4423 || cpu->pc==0x4425;
    if (((cpu->p&8u)!=0)!=decimal) return false;
    bool sub=cpu->pc>=0x4415;
    unsigned off=sub ? 2u : 0u;
    if ((sub && !stage_zero_frame(b,cpu->sp,0,0x0e,0x44)) ||
        !stage_zero_frame(b,cpu->sp,off,0xbc,0x42) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off)) return false;
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++)
        if (!rd(b,(uint16_t)(0x4409u+j),&v) || v!=code[j]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x4409: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x440a: if (!boot_call(b,&c,0x440c,0xe02d)) return false;
        n=7; break;
    case 0x440d: if (!boot_call(b,&c,0x440e,0x4415)) return false;
        n=8; break;
    case 0x440f: if (!boot_call(b,&c,0x4411,0xe012)) return false;
        n=7; break;
    case 0x4412: c.pc=0x40f5; n=4; break;
    case 0x4415: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x4417:
        if (!indirect(b,0x1c,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4419: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x441a:
        if (!rd(b,(uint16_t)(0x4b3cu+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x441d: case 0x4423: case 0x4428: case 0x442c: {
        uint16_t a=c.pc==0x441d ? 0x20f8 : c.pc==0x4423 ? 0x20fc :
            c.pc==0x4428 ? 0x20fb : 0x20ff;
        if (!wr(b,a,c.a)) return false;
        c.pc+=2; n=4; break;
    }
    case 0x441f: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x4420: c.p|=8u; ++c.pc; n=2; break;
    case 0x4421: {
        /* HuC6280 decimal ADC #$01. Overflow is preserved in decimal mode. */
        unsigned t=(c.a&15u)+1u+(c.p&1u);
        if (t>=10u) t+=6u;
        t+=(c.a&0xf0u);
        if (t>=0xa0u) t+=0x60u;
        c.p=(uint8_t)((c.p&~1u)|(t>255u ? 1u : 0u));
        c.a=(uint8_t)t; nz(&c,c.a); c.pc+=2; n=3; break;
    }
    case 0x4425: c.p&=(uint8_t)~8u; ++c.pc; n=2; break;
    case 0x4426: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x442a: c.a=0x83; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x442e: if (!boot_return(b,&c,0x440e)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
