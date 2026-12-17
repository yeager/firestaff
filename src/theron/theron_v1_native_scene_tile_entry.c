#include "theron_v1_native_scene_tile_entry.h"
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x54454e31)
bool theron_v1_native_scene_tile_entry_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneTileEntrySource *out)
{
    TheronV1SceneBitmapSource verified;
    if (!out || !theron_v1_scene_bitmap_source_read(track,n,md5,&verified)) return false;
    size_t base=(verified.jp ? 0x81800u : 0x82000u)+8192u;
    TheronV1NativeSceneTileEntrySource s={.mapper_pc=verified.jp ? 0x44e7u : 0x44edu,.tag=TAG};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60};
    if (!scene_media_copy_user(track,n,md5,base+0x522u,s.call,sizeof s.call) ||
        !scene_media_copy_user(track,n,md5,base+0x618u,s.tile,sizeof s.tile) ||
        !scene_media_copy_user(track,n,md5,(verified.jp ? 0x81800u : 0x82000u)+
            (s.mapper_pc&0x1fffu),s.mapper,sizeof s.mapper) ||
        memcmp(s.mapper,mapper,sizeof mapper) ||
        s.call[0]!=0x20 || s.call[1]!=0x18 || s.call[2]!=0xc6) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;++i) {
        uint8_t v; if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
TheronV1NativeTileEntryResult theron_v1_native_scene_tile_entry_step(
    const TheronV1NativeSceneTileEntrySource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
        !matches(b,0xc522,s->call,sizeof s->call) ||
        !matches(b,0xc618,s->tile,sizeof s->tile) ||
        !matches(b,s->mapper_pc,s->mapper,sizeof s->mapper))
        return THERON_NATIVE_TILE_ENTRY_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_TILE_ENTRY_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi; unsigned n=0;
    switch (c.pc) {
    case 0xc522: case 0xc642: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==0xc522 ? 0xc618 : s->mapper_pc; n=7; break;
    }
    case 0xc618: REQ(wr(b,0x209b,0)); c.pc+=2; n=4; break;
    case 0xc61a: REQ(rd(b,0x2020,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0xc61c:
        REQ(rd(b,0x20a0,&lo) && rd(b,0x20a1,&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc61e: c.pc=(c.p&2u)?0xc612:0xc620; n=(c.p&2u)?4:2; break;
    case 0xc620: REQ(wr(b,0x209e,c.a)); c.pc+=2; n=4; break;
    case 0xc622: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xc623: c.a=0; ++c.pc; n=2; break;
    case 0xc624:
        REQ(rd(b,0x209e,&v)); c.pc=(v&0x20u)?0xc627:0xc64d; n=(v&0x20u)?6:8; break;
    case 0xc627: REQ(rd(b,0x209e,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc629: c.a&=31u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc62b: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xc62c: case 0xc646:
        REQ(rd(b,0x20a0,&lo) && rd(b,0x20a1,&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xc62e: case 0xc64a: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xc62f: case 0xc632: case 0xc635: REQ(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 0xc630: case 0xc633:
        REQ(rd(b,c.pc==0xc630 ? 0x20a0 : 0x20a1,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0xc636: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xc637: adc(&c,0); c.pc+=2; n=2; break;
    case 0xc639: REQ(wr(b,0x20a0,c.a)); c.pc+=2; n=4; break;
    case 0xc63b: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc63c: adc(&c,0x63); c.pc+=2; n=2; break;
    case 0xc63e: REQ(wr(b,0x20a1,c.a)); c.pc+=2; n=4; break;
    case 0xc640: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc645: c.y=0; ++c.pc; n=2; break;
    case 0xc648: REQ(wr(b,0x209e,c.a)); c.pc+=2; n=4; break;
    case 0xc64b: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    default: {
        unsigned off=(unsigned)c.pc-(unsigned)s->mapper_pc;
        if (off>=sizeof s->mapper) return THERON_NATIVE_TILE_ENTRY_INVALID;
        switch (off) {
        case 0: REQ(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: REQ(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: REQ(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 5: REQ(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
        case 7: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: REQ(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: REQ(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return THERON_NATIVE_TILE_ENTRY_INVALID;
        }
    }
    }
#undef REQ
    *cpu=c; *cycles=n;
    return c.pc==0xc612 ? THERON_NATIVE_TILE_ENTRY_EMPTY :
        c.pc==0xc64d ? THERON_NATIVE_TILE_ENTRY_PLANES : THERON_NATIVE_TILE_ENTRY_STEP;
}
