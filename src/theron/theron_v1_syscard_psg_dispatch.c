#include "theron_v1_native_save_boot.h"
#include "theron_v1_syscard_psg_dispatch.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),v)) return false; ++c->sp; return true; }
static bool at(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t *v)
{ return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{ uint8_t x,y; return at(b,sp,off,&x) && at(b,sp,off+1,&y) && (x|((unsigned)y<<8))==raw; }
static bool root(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    uint8_t v;
    bool ten=frame(b,sp,off,0x403c),one=frame(b,sp,off,0x4043);
    bool post=(frame(b,sp,off,0x4014u) &&
               theron_v1_native_save_boot_psg_caller(b,0x4014u)) ||
              (frame(b,sp,off,0x4018u) &&
               theron_v1_native_save_boot_psg_caller(b,0x4018u));
    return (ten || one || post) && rd(b,0x20ff,&v) && v==(ten ? 0x10 : 1);
}
static bool saved(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    uint8_t v;
    return at(b,sp,off,&v) &&
        ((v==0x6b && (frame(b,sp,off+3,0x403c) || frame(b,sp,off+3,0x4043))) ||
         (v==0x6d && (frame(b,sp,off+3,0x4014) || frame(b,sp,off+3,0x4018))));
}
static bool dispatch(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{ return frame(b,sp,off,0xfe21) && saved(b,sp,off+2) && root(b,sp,off+5); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(a>=v)); nz(c,(uint8_t)(a-v)); }
TheronV1PsgDispatchResult theron_v1_syscard_psg_dispatch_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a || b->mpr[7]!=0)
        return THERON_PSG_DISPATCH_INVALID;
    /* The post-save caller has a dynamically mapped CD page. Require its
     * exact source and return frame before accepting that mapping. */
    bool cold=b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        b->mpr[4]==0x69 && b->mpr[5]==0x6a;
    bool post=b->mpr[2]>=0x68 && b->mpr[2]<=0x87;
    bool post_frame=false;
    for(unsigned off=0;post && off<=7;off++)
        if(root(b,cpu->sp,off) &&
           (frame(b,cpu->sp,off,0x4014) || frame(b,cpu->sp,off,0x4018)))
            post_frame=true;
    if(!cold && !post_frame) return THERON_PSG_DISPATCH_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t selector;
    if (!rd(b,0x20ff,&selector) || (selector!=0x10 && selector!=1) ||
        (c.pc==0xe0d8 && c.a!=selector) ||
        (c.pc==0xfe2a && c.x!=(uint8_t)(selector*2u)) ||
        (c.pc>=0xc019 && c.pc<=0xc029 && selector!=1) ||
        (c.pc>=0xc221 && c.pc<=0xc249 &&
         selector!=(frame(b,c.sp,0,0xc01f) ? 1 : 0x10)))
        return THERON_PSG_DISPATCH_INVALID;
    unsigned off=0, bank=post_frame ? 0x6d : 0x6b,n=0;
    if (c.pc==0xe0d8 || c.pc==0xfe0c) off=0;
    else if (c.pc==0xfe0d) off=1;
    else if (c.pc==0xfe0e || c.pc==0xfe10) off=2;
    else if (c.pc>=0xfe11 && c.pc<=0xfe1f) { off=3; bank=c.pc<=0xfe13 ? (post_frame ? 0x6d : 0x6b) : 2; }
    else if (c.pc==0xfe2a || (c.pc>=0xc019 && c.pc<=0xc029) ||
             (c.pc>=0xc221 && c.pc<=0xc249)) {
        bank=2;
        if (c.pc>=0xc221 && frame(b,c.sp,0,0xc01f)) off=2;
        if (!dispatch(b,c.sp,off)) return THERON_PSG_DISPATCH_INVALID;
        goto execute;
    } else if (c.pc==0xfe22 || c.pc==0xfe23) { off=3; bank=2; }
    else if (c.pc==0xfe24) { off=2; bank=2; }
    else if (c.pc==0xfe26 || c.pc==0xfe27) off=2;
    else if (c.pc==0xfe28) off=1;
    else if (c.pc==0xfe29) off=0;
    else return THERON_PSG_DISPATCH_INVALID;
    if (!root(b,c.sp,off)) return THERON_PSG_DISPATCH_INVALID;
    if (off==3 && !saved(b,c.sp,0)) return THERON_PSG_DISPATCH_INVALID;
execute:
    if (b->mpr[6]!=bank) return THERON_PSG_DISPATCH_INVALID;
    switch(c.pc) {
    case 0xe0d8: c.pc=0xfe0c; n=4; break;
    case 0xfe0c: if (!push(b,&c,c.x)) goto invalid; c.pc=0xfe0d; n=3; break;
    case 0xfe0d: if (!push(b,&c,c.y)) goto invalid; c.pc=0xfe0e; n=3; break;
    case 0xfe0e: c.a=b->mpr[6]; c.pc=0xfe10; n=4; break;
    case 0xfe10: if (!push(b,&c,c.a)) goto invalid; c.pc=0xfe11; n=3; break;
    case 0xfe11: c.a=2; nz(&c,c.a); c.pc=0xfe13; n=2; break;
    case 0xfe13: if (c.a!=2 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) goto invalid;
        c.pc=0xfe15; n=5; break;
    case 0xfe15: if (!rd(b,0x20ff,&c.a)) goto invalid; nz(&c,c.a); c.pc=0xfe17; n=4; break;
    case 0xfe17: cmp(&c,c.a,0x15); c.pc=0xfe19; n=2; break;
    case 0xfe19: if (c.p&1u) goto invalid; c.pc=0xfe1b; n=2; break;
    case 0xfe1b: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); c.pc=0xfe1c; n=2; break;
    case 0xfe1c: c.x=c.a; nz(&c,c.x); c.pc=0xfe1d; n=2; break;
    case 0xfe1d: if (!rd(b,0x20f8,&c.a)) goto invalid; nz(&c,c.a); c.pc=0xfe1f; n=4; break;
    case 0xfe1f: if (!push(b,&c,0xfe) || !push(b,&c,0x21)) goto invalid;
        c.pc=0xfe2a; n=7; break;
    case 0xfe2a: if (c.x==0x20) c.pc=0xc221; else if (c.x==2) c.pc=0xc019; else goto invalid;
        n=7; break;
    case 0xc019: if (!rd(b,0x20e7,&c.a)) goto invalid; nz(&c,c.a); c.pc=0xc01b; n=4; break;
    case 0xc01b: c.pc=(c.p&0x80u) ? 0xc020 : 0xc01d; n=(c.p&0x80u) ? 4 : 2; break;
    case 0xc01d: if (!push(b,&c,0xc0) || !push(b,&c,0x1f)) goto invalid; c.pc=0xc221; n=7; break;
    case 0xc020: if (!rd(b,0x20e7,&c.a)) goto invalid; nz(&c,c.a); c.pc=0xc022; n=4; break;
    case 0xc022: c.a&=1; nz(&c,c.a); c.pc=0xc024; n=2; break;
    case 0xc024: c.pc=(c.p&2u) ? 0xc026 : 0xc029; n=(c.p&2u) ? 2 : 4; break;
    case 0xc026: if (!wr(b,0x0c01,0)) goto invalid; c.pc=0xc029; n=5; break;
    case 0xc221: if (!rd(b,0x20e7,&c.a)) goto invalid; nz(&c,c.a); c.pc=0xc223; n=4; break;
    case 0xc223: c.a|=0x80; nz(&c,c.a); c.pc=0xc225; n=2; break;
    case 0xc225: if (!wr(b,0x20e7,c.a)) goto invalid; c.pc=0xc227; n=4; break;
    case 0xc227: c.a=0xc0; nz(&c,c.a); c.pc=0xc229; n=2; break;
    case 0xc229: if (!wr(b,0x22de,c.a)) goto invalid; c.pc=0xc22c; n=5; break;
    case 0xc22c: if (!rd(b,0x22df,&c.y)) goto invalid; nz(&c,c.y); c.pc=0xc22f; n=5; break;
    case 0xc22f: c.x=5; nz(&c,c.x); c.pc=0xc231; n=2; break;
    case 0xc231: cmp(&c,c.y,1); c.pc=0xc233; n=2; break;
    case 0xc233: c.pc=(c.p&2u) ? 0xc23a : 0xc235; n=(c.p&2u) ? 4 : 2; break;
    case 0xc235: if (!wr(b,(uint16_t)(0x247c+c.x),0)) goto invalid; c.pc=0xc238; n=5; break;
    case 0xc238: c.pc=(c.p&1u) ? 0xc23a : 0xc23d; n=(c.p&1u) ? 2 : 4; break;
    case 0xc23a: if (!wr(b,(uint16_t)(0x2607+c.x),0)) goto invalid; c.pc=0xc23d; n=5; break;
    case 0xc23d: if (!wr(b,0x22ed,c.x)) goto invalid; c.pc=0xc240; n=5; break;
    case 0xc240: if (!wr(b,0x0800,c.x)) goto invalid; c.pc=0xc243; n=5; break;
    case 0xc243: if (!wr(b,0x0804,0)) goto invalid; c.pc=0xc246; n=5; break;
    case 0xc246: --c.x; nz(&c,c.x); c.pc=0xc247; n=2; break;
    case 0xc247: c.pc=(c.p&0x80u) ? 0xc249 : 0xc231; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xc01f: goto invalid;
    case 0xc029: case 0xc249: case 0xfe29: {
        uint8_t lo,hi;
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) goto invalid;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        if (c.pc==0x403d || c.pc==0x4044 || c.pc==0x4015 || c.pc==0x4019) {
            *cpu=c; *cycles=n; return THERON_PSG_DISPATCH_RETURN;
        }
        break;
    }
    case 0xfe22: c.y=c.a; nz(&c,c.y); c.pc=0xfe23; n=2; break;
    case 0xfe23: if (!pop(b,&c,&c.a)) goto invalid; nz(&c,c.a); c.pc=0xfe24; n=4; break;
    case 0xfe24: if (!((c.a==0x6b && (frame(b,c.sp,2,0x403c) || frame(b,c.sp,2,0x4043))) ||
                         (c.a==0x6d && (frame(b,c.sp,2,0x4014) || frame(b,c.sp,2,0x4018)))) ||
                         !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) goto invalid;
        c.pc=0xfe26; n=5; break;
    case 0xfe26: c.a=c.y; nz(&c,c.a); c.pc=0xfe27; n=2; break;
    case 0xfe27: if (!pop(b,&c,&c.y)) goto invalid; nz(&c,c.y); c.pc=0xfe28; n=4; break;
    case 0xfe28: if (!pop(b,&c,&c.x)) goto invalid; nz(&c,c.x); c.pc=0xfe29; n=4; break;
    default: goto invalid;
    }
    *cpu=c; *cycles=n; return THERON_PSG_DISPATCH_STEP;
invalid:
    return THERON_PSG_DISPATCH_INVALID;
}
