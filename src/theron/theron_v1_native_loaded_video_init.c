#include "theron_v1_native_loaded_video_init.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        lo==(uint8_t)ret && hi==(uint8_t)(ret>>8);
}
TheronV1LoadedEntryResult theron_v1_native_loaded_video_init_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[2]!=0x82 || b->mpr[3]!=0x81 ||
        b->mpr[4]!=0x84 || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
#define REQ(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint16_t pc=c.pc,a=0;
    uint8_t op=0,l=0,h=0,v=0;
    unsigned n=0;
    REQ(pc>=0x8066 && pc<=0x80ea && rd(b,pc,&op));
    bool nested=pc>=0x8084;
    REQ(frame(b,c.sp,0,nested ? 0x8081 : 0x805d));
    if (nested) REQ(frame(b,c.sp,2,0x805d));
    REQ(frame(b,c.sp,nested ? 4u : 2u,0x8017));
    ++c.pc;
#define IMM(x) do { REQ(rd(b,c.pc,&l) && l==(uint8_t)(x)); ++c.pc; } while (0)
#define ABS(x) do { REQ(rd(b,c.pc,&l) && rd(b,(uint16_t)(c.pc+1u),&h)); \
    a=(uint16_t)(l|((unsigned)h<<8)); REQ(a==(x)); c.pc+=2; } while (0)
#define BR(x) do { REQ(rd(b,c.pc,&l)); ++c.pc; \
    REQ((uint16_t)(c.pc+(int8_t)l)==(x)); } while (0)
    switch (pc) {
    case 0x8066: REQ(op==0x78); c.p|=4u; n=2; break;
    case 0x8067: case 0x8074: case 0x8077: case 0x807a: case 0x807d:
    case 0x80c8: case 0x80cb: {
        static const uint16_t dst[]={0x27d9,0x220c,0x220d,0x2210,0x2211,0x0402,0x0403};
        unsigned k=pc==0x8067 ? 0u : pc==0x8074 ? 1u : pc==0x8077 ? 2u :
            pc==0x807a ? 3u : pc==0x807d ? 4u : pc==0x80c8 ? 5u : 6u;
        REQ(op==0x9c); ABS(dst[k]); REQ(wr(b,a,0)); n=5; break;
    }
    case 0x806a: case 0x806f: case 0x80dc: case 0x80e3:
        REQ(op==0xa9); IMM(pc==0x806a ? 0 : pc==0x806f ? 8 : pc==0x80dc ? 0x88 : 0);
        c.a=l; nz(&c,c.a); n=2; break;
    case 0x806c: case 0x8071: case 0x80a2: case 0x80a8: case 0x80e0: case 0x80e7:
        REQ(op==0x8d);
        ABS(pc==0x806c ? 0x27da : pc==0x8071 ? 0x27db :
            pc==0x80a2 || pc==0x80e0 ? 2 : 3);
        REQ(wr(b,a,c.a)); n=5; break;
    case 0x8080:
        REQ(op==0x44); BR(0x8084);
        REQ(push(b,&c,0x80) && push(b,&c,0x81)); c.pc=0x8084; n=8; break;
    case 0x8082: REQ(op==0x58); c.p&=(uint8_t)~4u; n=2; break;
    case 0x8083: case 0x80ea:
        REQ(op==0x60 && pop(b,&c,&l) && pop(b,&c,&h));
        c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    case 0x8084: case 0x8086: case 0x8088: case 0x808a:
    case 0x808f: case 0x8091: case 0x8093: case 0x8095:
    case 0x809d: case 0x80ab: case 0x80ae: case 0x80b0:
    case 0x80b2: case 0x80b4: case 0x80b9: case 0x80bb:
    case 0x80bd: case 0x80bf: case 0x80da: {
        bool st0=pc==0x8084 || pc==0x808a || pc==0x809d || pc==0x80ab ||
            pc==0x80b9 || pc==0x80bf || pc==0x80da;
        bool st2=pc==0x8088 || pc==0x8091 || pc==0x8095 || pc==0x80b0 ||
            pc==0x80b4 || pc==0x80bd;
        v=pc==0x808a || pc==0x80ab || pc==0x80bf ? 2u :
            pc==0x8091 || pc==0x8095 ? 1u : pc==0x80bd ? 0x10u :
            pc==0x80da ? 5u : 0u;
        REQ(op==(st0 ? 3u : st2 ? 0x23u : 0x13u)); IMM(v);
        REQ(b->storage.write_other && b->storage.write_other(b->storage.other_context,
            0x1fe000u+(st0 ? 0u : st2 ? 3u : 2u),v)); n=4; break;
    }
    case 0x808c: case 0x80ce:
        REQ(op==0xa2); IMM(pc==0x808c ? 4 : 32); c.x=l; nz(&c,c.x); n=2; break;
    case 0x808e: REQ(op==0xc2); c.y=0; n=2; break; /* CLY */
    case 0x80ad: REQ(op==0x82); c.x=0; n=2; break; /* CLX */
    case 0x8097: REQ(op==0x88); --c.y; nz(&c,c.y); n=2; break;
    case 0x809a: case 0x80b6: case 0x80d7:
        REQ(op==0xca); --c.x; nz(&c,c.x); n=2; break;
    case 0x8098: case 0x809b: case 0x80b7: case 0x80d8:
        REQ(op==0xd0); BR(pc==0x8098 ? 0x808f : pc==0x809b ? 0x808e :
            pc==0x80b7 ? 0x80ae : 0x80d0);
        if (!(c.p&2u)) { c.pc=(uint16_t)(c.pc+(int8_t)l); n=4; } else n=2;
        break;
    case 0x809f: case 0x80a5:
        REQ(op==0xad); ABS(pc==0x809f ? 0x27da : 0x27db);
        REQ(rd(b,a,&c.a)); nz(&c,c.a); n=5; break;
    case 0x80c1: case 0x80d0: {
        REQ(op==0xe3); ABS(0x80eb);
        REQ(rd(b,c.pc,&l) && rd(b,(uint16_t)(c.pc+1u),&h));
        a=(uint16_t)(l|((unsigned)h<<8)); c.pc+=2;
        REQ(a==(pc==0x80c1 ? 2u : 0x0404u));
        REQ(rd(b,c.pc,&l) && rd(b,(uint16_t)(c.pc+1u),&h) && l==32 && !h);
        c.pc+=2;
        REQ(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<32;++i) REQ(rd(b,(uint16_t)(0x80ebu+i),&v) &&
            wr(b,(uint16_t)(a+(i&1u)),v));
        REQ(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        n=209; break;
    }
    case 0x80de: case 0x80e5:
        REQ(op==0x85); IMM(pc==0x80de ? 0xf3 : 0xf4);
        REQ(wr(b,(uint16_t)(0x2000u|l),c.a)); n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef BR
#undef ABS
#undef IMM
#undef REQ
    if (!n) return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
