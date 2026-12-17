#include "theron_v1_native_scene_tile_gate.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x54494c47)
static const uint8_t bounds[]={
    0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60,0x38,0x60,
    0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60
};
bool theron_v1_native_scene_tile_gate_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneTileGateSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneTileGateSource s={.gate_pc=jp ? 0x50f1u : 0x50f6u};
    unsigned delta=jp ? 0u : 5u;
    uint16_t x=(uint16_t)(0x4fb2u+delta),y=(uint16_t)(0x4fbbu+delta);
    uint8_t gate[]={0x20,0,0,0xb0,0x0b,0x20,0,0,0xb0,0x06,
        0x44,0xca,0xc2,0xb1,0x14,0x60,0xa9,0x00,0x60};
    gate[1]=(uint8_t)x; gate[2]=(uint8_t)(x>>8);
    gate[6]=(uint8_t)y; gate[7]=(uint8_t)(y>>8);
    if (!scene_media_copy_user(track,n,md5,base+(s.gate_pc&0x1fffu),
            s.gate,sizeof s.gate) ||
        !scene_media_copy_user(track,n,md5,base+(x&0x1fffu),
            s.bounds,sizeof s.bounds) ||
        memcmp(s.gate,gate,sizeof gate) || memcmp(s.bounds,bounds,sizeof bounds))
        return false;
    s.tag=TAG; *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint16_t target,unsigned length)
{
    uint16_t ret=(uint16_t)(c->pc+length-1u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void compare(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(a>=v ? 1u : 0u));
    nz(c,(uint8_t)(a-v));
}
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
TheronV1NativeSceneTileGateResult theron_v1_native_scene_tile_gate_step(
    const TheronV1NativeSceneTileGateSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u ||
        !matches(b,s->gate_pc,s->gate,sizeof s->gate) ||
        !matches(b,(uint16_t)(0x4fb2u+s->gate_pc-0x50f1u),
            s->bounds,sizeof s->bounds)) return THERON_NATIVE_TILE_GATE_INVALID;
    TheronV1ColdCpu c=*cpu;
    int offset=(int)s->gate_pc-0x50f1;
    int pc=(int)c.pc-offset;
    uint8_t v;
    unsigned n=0;
    TheronV1NativeSceneTileGateResult result=THERON_NATIVE_TILE_GATE_STEP;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_TILE_GATE_INVALID; } while (0)
    switch (pc) {
    case 0x50f1: REQ(call(b,&c,(uint16_t)(0x4fb2+offset),3)); n=7; break;
    case 0x50f4: case 0x50f9:
        c.pc=(uint16_t)((c.p&1u) ? (unsigned)(0x5101+offset) : c.pc+2u);
        n=(c.p&1u) ? 4u : 2u; break;
    case 0x50f6: REQ(call(b,&c,(uint16_t)(0x4fbb+offset),3)); n=7; break;
    case 0x50fb:
        REQ(call(b,&c,(uint16_t)(0x50c7+offset),2)); n=8;
        result=THERON_NATIVE_TILE_GATE_LOOKUP; break;
    case 0x50fd: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags */
    case 0x50fe: {
        uint8_t lo,hi;
        REQ(rd(b,0x2014,&lo) && rd(b,0x2015,&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0x5101: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5100: case 0x5103:
        REQ(ret(b,&c)); n=7; result=THERON_NATIVE_TILE_GATE_RETURN; break;
    case 0x4fb2: compare(&c,c.x,0); c.pc+=2; n=2; break;
    case 0x4fb4: case 0x4fbd:
        c.pc=(uint16_t)((c.p&0x80u) ? (unsigned)(0x4fb9+offset) : c.pc+2u);
        n=(c.p&0x80u) ? 4u : 2u; break;
    case 0x4fb6: case 0x4fbf:
        REQ(rd(b,pc==0x4fb6 ? 0x202d : 0x202e,&v));
        compare(&c,pc==0x4fb6 ? c.x : c.y,v); c.pc+=2; n=4; break;
    case 0x4fb8: case 0x4fba: case 0x4fc1:
        REQ(ret(b,&c)); n=7; break;
    case 0x4fb9: c.p|=1u; ++c.pc; n=2; break;
    case 0x4fbb: compare(&c,c.y,0); c.pc+=2; n=2; break;
    default: return THERON_NATIVE_TILE_GATE_INVALID;
    }
#undef REQ
    *cpu=c; *cycles=n; return result;
}
