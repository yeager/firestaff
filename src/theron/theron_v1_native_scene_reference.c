#include "theron_v1_native_scene_reference.h"
#include "theron_v1_scene_media_internal.h"
#define TAG UINT32_C(0x52454631)
bool theron_v1_native_scene_reference_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneReferenceSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneReferenceSource s={.entry_pc=jp?0x5034u:0x5039u,
        .square_pc=jp?0x4fc2u:0x4fc7u,.bounds_pc=jp?0x4fb2u:0x4fb7u,
        .trampoline_pc=jp?0x453au:0x4540u,.mapper_pc=jp?0x44e7u:0x44edu,
        .lookup_pc=jp?0x50c7u:0x50ccu,.bank_query_pc=jp?0x450fu:0x4515u,.tag=TAG};
#define COPY(pc,dst) scene_media_copy_user(track,n,md5,base+((pc)&8191u),(dst),sizeof(dst))
    if (!COPY(s.entry_pc,s.entry) || !COPY(s.entry_pc+7u,s.body) ||
        !COPY(s.square_pc,s.square) || !COPY(s.bounds_pc,s.bounds) ||
        !COPY(s.bank_query_pc,s.bank_query)) return false;
#undef COPY
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool fetch(const TheronV1NativeSceneReferenceSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint16_t pc=c->pc; uint8_t expected;
    if (pc>=s->entry_pc && pc<s->entry_pc+sizeof s->entry) expected=s->entry[pc-s->entry_pc];
    else if (pc>=s->entry_pc+7u && pc<s->entry_pc+7u+sizeof s->body) expected=s->body[pc-s->entry_pc-7u];
    else if (pc>=s->square_pc && pc<s->square_pc+sizeof s->square) expected=s->square[pc-s->square_pc];
    else if (pc>=s->bounds_pc && pc<s->bounds_pc+sizeof s->bounds) expected=s->bounds[pc-s->bounds_pc];
    else if (pc>=s->bank_query_pc && pc<s->bank_query_pc+sizeof s->bank_query) expected=s->bank_query[pc-s->bank_query_pc];
    else return false;
    if (!rd(b,pc,v) || *v!=expected) return false;
    ++c->pc; return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(a>=v)); nz(c,(uint8_t)(a-v)); }
TheronV1NativeSceneReferenceResult theron_v1_native_scene_reference_step(
    const TheronV1NativeSceneReferenceSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68) return THERON_NATIVE_REFERENCE_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_REFERENCE_INVALID; } while (0)
#define F(v) REQ(fetch(s,b,&c,&(v)))
    TheronV1ColdCpu c=*cpu; uint8_t op,l=0,h=0,v=0; unsigned n=0;
    uint16_t at=c.pc;
    TheronV1NativeSceneReferenceResult r=THERON_NATIVE_REFERENCE_STEP;
    F(op);
    switch (op) {
    case 0x44: case 0x20: {
        uint16_t target;
        if (op==0x44) { F(l); target=(uint16_t)(c.pc+(int8_t)l); n=8; }
        else { F(l); F(h); target=(uint16_t)(l|((unsigned)h<<8)); n=7; }
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=target;
        if (target==s->trampoline_pc) r=THERON_NATIVE_REFERENCE_TRAMPOLINE;
        else if (target==s->mapper_pc) r=THERON_NATIVE_REFERENCE_MAPPER;
        else if (target==s->lookup_pc) r=THERON_NATIVE_REFERENCE_LOOKUP;

        break;
    }
    case 0x60: REQ(pop(b,&c,&l) && pop(b,&c,&h));
        c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7;
        if (at==s->entry_pc+6u) r=THERON_NATIVE_REFERENCE_RETURN;
        break;
    case 0x86: case 0x84: case 0x64:
        F(l); REQ(wr(b,(uint16_t)(0x2000u|l),op==0x86 ? c.x : op==0x84 ? c.y : 0u));
        n=4; break;
    case 0xe0: case 0xc0:
        F(l); cmp(&c,op==0xe0 ? c.x : c.y,l); n=2; break;
    case 0xe4: case 0xc4:
        F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v)); cmp(&c,op==0xe4 ? c.x : c.y,v);
        n=4; break;
    case 0x10: case 0x80: case 0xf0: case 0x30: case 0xb0: case 0xd0: {
        F(l); bool take=op==0x10 ? !(c.p&0x80u) : op==0x80 ? true : op==0xf0 ? !!(c.p&2u) :
            op==0x30 ? !!(c.p&0x80u) : op==0xb0 ? !!(c.p&1u) : !(c.p&2u);
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)l);
        n=take?4:2; break;
    }
    case 0x08: REQ(push(b,&c,(uint8_t)(c.p|0x10u))); n=3; break;
    case 0x28: REQ(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; n=4; break;
    case 0x43: F(l); REQ(l==8u); c.a=b->mpr[3]; n=4; break;
    case 0xe5: {
        F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v)); uint8_t rhs=(uint8_t)~v;
        unsigned sum=c.a+rhs+(c.p&1u); uint8_t out=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
            ((~(c.a^rhs)&(c.a^out)&0x80u)?0x40u:0u));
        c.a=out; nz(&c,c.a); n=4; break;
    }
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x38: c.p|=1u; n=2; break;
    case 0xc2: c.y=0; n=2; break; /* CLY preserves flags */
    case 0x8a: c.a=c.x; nz(&c,c.a); n=2; break;
    case 0x98: c.a=c.y; nz(&c,c.a); n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); n=2; break;
    case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); n=2; break;
    case 0x2a: {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); n=2; break;
    }
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0x1a: ++c.a; nz(&c,c.a); n=2; break;
    case 0x29: F(l); c.a&=l; nz(&c,c.a); n=2; break;
    case 0x69: case 0xe9: {
        F(l); uint8_t rhs=op==0xe9 ? (uint8_t)~l : l;
        unsigned sum=c.a+rhs+(c.p&1u); uint8_t out=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
            ((~(c.a^rhs)&(c.a^out)&0x80u)?0x40u:0u));
        c.a=out; nz(&c,c.a); n=2; break;
    }
    case 0xa5: case 0xa4: case 0xa6:
        F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v));
        if (op==0xa5) c.a=v; else if (op==0xa4) c.y=v; else c.x=v;
        nz(&c,v); n=4; break;
    case 0x85: F(l); REQ(wr(b,(uint16_t)(0x2000u|l),c.a)); n=4; break;
    case 0xe6: case 0xc6: {
        F(l); uint16_t a=(uint16_t)(0x2000u|l); REQ(rd(b,a,&v));
        v=(uint8_t)(v+(op==0xe6 ? 1u : 255u)); REQ(wr(b,a,v)); nz(&c,v); n=6; break;
    }
    case 0xb1: {
        F(l); uint8_t lo,hi;
        REQ(rd(b,(uint16_t)(0x2000u|l),&lo) &&
            rd(b,(uint16_t)(0x2000u|(uint8_t)(l+1u)),&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); n=7; break;
    }
    case 0xa2: case 0xa0: case 0xa9:
        F(l); if (op==0xa2) c.x=l; else if (op==0xa0) c.y=l; else c.a=l;
        nz(&c,l); n=2; break;
    default: return THERON_NATIVE_REFERENCE_INVALID;
    }
#undef F
#undef REQ
    *cpu=c; *cycles=n; return r;
}
