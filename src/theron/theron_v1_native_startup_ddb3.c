#include "theron_v1_native_startup_ddb3.h"
#include "theron_v1_startup_ground_frame.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    return byte(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),(uint8_t)raw) &&
        byte(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),(uint8_t)(raw>>8));
}
/* $5D97/$5D99 from the selected pose bitmap. The $6A pose
 * target and its far gateway retain their frames below the $6E child.
 * The original JSRs, not an arbitrary matching PC, establish this frame. */
static bool pose_outer(TheronV1SceneColdMappedBus *b,uint8_t sp,bool jp)
{
    return frame(b,sp,0,jp?0x4621:0x4627) && byte(b,(uint16_t)(0x2100u|(uint8_t)(sp+3u)),0x6a) &&
        frame(b,sp,3,jp?0x5d9b:0x5d9d) && frame(b,sp,5,jp?0x5c82:0x5c84) &&
        frame(b,sp,7,jp?0xdc2a:0xdc3d) && frame(b,sp,9,jp?0x4577:0x457d) &&
        frame(b,sp,11,jp?0xd91du:0xd930u) &&
        frame(b,sp,13,jp?0x4621:0x4627) &&
        byte(b,(uint16_t)(0x2100u|(uint8_t)(sp+16u)),0x6e) &&
        frame(b,sp,16,0xc2d9);
}
static bool outer(TheronV1SceneColdMappedBus *b,bool jp)
{
    /* The selected slot keeps the $6A bank and its caller below
     * the far wrapper. This is distinct from the ground-band frame. */
    if (frame(b,0xeb,0,jp?0x4621:0x4627) &&
        byte(b,0x21ee,0x6a) &&
        frame(b,0xeb,3,jp?0x5d9b:0x5d9d) &&
        frame(b,0xeb,5,jp?0xce3b:0xce4e) &&
        frame(b,0xf2,0,jp?0x4577:0x457d) &&
        frame(b,0xf2,2,jp?0xcca9:0xccbc) &&
        frame(b,0xf2,4,jp?0x4577:0x457d) &&
        frame(b,0xf2,6,jp?0x4621:0x4627) && byte(b,0x21fb,0x69) &&
        frame(b,0xf2,9,jp?0x4204:0x4207) && frame(b,0xf2,11,0x403f))
        return true;
    if (jp && frame(b,0xe7,0,0x4621) && byte(b,0x21ea,0x6a) &&
        frame(b,0xe7,3,0x5d9b) && theron_v1_startup_low_jp_frame(b,0xe7,5u))
        return true;
    if (!jp && frame(b,0xe7,0,0x4627) && byte(b,0x21ea,0x6a) &&
        frame(b,0xe7,3,0x5d9d) && theron_v1_startup_low_us_frame(b,0xe7,5u))
        return true;
    /* The ground band's caller keeps $6B rather than the selected
     * slot's $6C bank below the far return. */
    if (frame(b,0xe0,0,jp?0x4621:0x4627) && byte(b,0x21e3,0x6b))
        return frame(b,0xe0,3,jp?0x5d9b:0x5d9d) &&
            theron_v1_startup_ground_frame(b,0xe0,5u,jp);
    uint8_t base=frame(b,0xe8,0,jp?0x4621:0x4627)?0xe8u:0xeau;
    unsigned shift=0xeau-base;
    return frame(b,base,0,jp?0x4621:0x4627) && byte(b,(uint16_t)(0x21edu-shift),0x6c) &&
        frame(b,base,3,jp?0x5d9b:0x5d9d) && frame(b,base,5,0xd569) &&
        frame(b,base,7,jp?0x4577:0x457d) &&
        frame(b,base,9,jp?0x4621:0x4627) && byte(b,(uint16_t)(0x21f6u-shift),0x6a) &&
        frame(b,base,12,jp?(shift?0xcbf1:0xcbef):0xcc04) &&
        frame(b,base,14,jp?0x4577:0x457d) &&
        frame(b,base,16,jp?0x4621:0x4627) && byte(b,(uint16_t)(0x21fdu-shift),0x69) &&
        frame(b,base,19,jp?0x4204:0x4207) && frame(b,base,21,0x403f);
}
static bool code(TheronV1SceneColdMappedBus *b)
{
    uint32_t h=UINT32_C(2166136261); uint8_t v;
    for (unsigned i=0;i<62;i++) {
        if (!rd(b,(uint16_t)(0xddb3u+i),&v)) return false;
        h=(h^v)*UINT32_C(16777619);
    }
    return h==UINT32_C(0x8f5e8229);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void asl(TheronV1ColdCpu *c)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a>>7)); c->a<<=1; nz(c,c->a);
}
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned n=c->a+v+(c->p&1u); uint8_t r=(uint8_t)n;
    c->p=(uint8_t)((c->p&~0x41u)|(n>255u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
TheronV1StartupDdb3Result theron_v1_startup_ddb3_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint8_t region,v,lo,hi; unsigned n;
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) || (!pose_outer(b,cpu->sp,jp) && cpu->sp!=0xe7u && cpu->sp!=0xeau && cpu->sp!=0xe8u && cpu->sp!=0xe0u && cpu->sp!=0xe9u && cpu->sp!=0xebu) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[6]!=0x6e || b->mpr[7]!=0 ||
        !rd(b,0x4036,&region) || region!=(jp?0x4a:0x50) ||
        !pose_outer(b,cpu->sp,jp) && (!outer(b,jp) || (cpu->sp==0xe7u ?
            !(frame(b,0xe7,0,jp?0x4621:0x4627) && byte(b,0x21ea,0x6a) &&
              frame(b,0xe7,3,jp?0x5d9b:0x5d9d) &&
              (jp?theron_v1_startup_low_jp_frame(b,0xe7,5u):
                  theron_v1_startup_low_us_frame(b,0xe7,5u))) :
            cpu->sp==0xebu ?
            !frame(b,0xeb,0,jp?0x4621:0x4627) : cpu->sp==0xe9u ?
            !frame(b,0xe9,0,jp?0x4621:0x4627) : cpu->sp==0xe0u ?
            !frame(b,0xe0,0,jp?0x4621:0x4627) :
            cpu->sp!=(frame(b,0xe8,0,jp?0x4621:0x4627)?0xe8u:0xeau))) || !code(b)) return THERON_DDB3_INVALID;
    TheronV1ColdCpu c=*cpu;
#define G(x) do { if (!(x)) return THERON_DDB3_INVALID; } while (0)
#define Z(a,v) rd(b,(uint16_t)(0x2000u|(a)),(v))
#define S(a,v) wr(b,(uint16_t)(0x2000u|(a)),(v))
    switch(c.pc) {
    case 0xddb3: case 0xddd4: case 0xddd7: case 0xdde7: case 0xddea:
        asl(&c); ++c.pc; n=2; break;
    case 0xddb4: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xddb5: case 0xddba: case 0xddbf: case 0xddc4: {
        uint16_t base=c.pc==0xddb5?0xddf1u:c.pc==0xddba?0xddf2u:
                      c.pc==0xddbf?0xddf9u:0xddfau;
        G(rd(b,(uint16_t)(base+c.y),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0xddb8: case 0xddbd: case 0xddc2: case 0xddc7:
    case 0xddd1: case 0xddd5: case 0xddda: case 0xdde4: case 0xdde8: case 0xdded: {
        uint8_t z;
        switch(c.pc) {
        case 0xddb8: z=0x8a; v=c.a; break;
        case 0xddbd: z=0x8b; v=c.a; break;
        case 0xddc2: z=0x8c; v=c.a; break;
        case 0xddc7: z=0x8d; v=c.a; break;
        case 0xddd1: z=0xa0; v=c.y; break;
        case 0xddd5: case 0xddda: z=0xa1; v=c.a; break;
        case 0xdde4: z=0xa2; v=c.y; break;
        default: z=0xa3; v=c.a; break;
        }
        G(S(z,v)); c.pc+=2; n=4; break;
    }
    case 0xddc9: case 0xdddc: case 0xddef:
        c.y=0; ++c.pc; n=2; break; /* CLY does not change P. */
    case 0xddca: case 0xdddd: {
        uint8_t z=c.pc==0xddca?0x8a:0x8c;
        G(Z(z,&lo) && Z((uint8_t)(z+1u),&hi) &&
          rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0xddcc: case 0xdddf:
        if (c.p&2u) { c.pc+=5; n=4; } else { c.pc+=2; n=2; } break;
    case 0xddce: case 0xdde1: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xddcf: case 0xdde2:
        if (c.p&2u) { c.pc+=2; n=2; } else { c.pc-=5; n=4; } break;
    case 0xddd3: case 0xdde6: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xddd8: case 0xddeb:
        G(Z(c.pc==0xddd8?0xa1:0xa3,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0xddf0: {
        G(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
          rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
        c.sp+=2; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        *cpu=c; *cycles=7; return THERON_DDB3_RETURN;
    }
    default: return THERON_DDB3_INVALID;
    }
    *cpu=c; *cycles=n;
#undef S
#undef Z
#undef G
    return THERON_DDB3_STEP;
}
