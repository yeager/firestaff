#include "theron_v1_native_scene_subbody.h"
#include "theron_v1_scene_media_internal.h"
#define TAG UINT32_C(0x53424431)
bool theron_v1_native_scene_subbody_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneSubbodySource *out)
{
    TheronV1NativeSceneSubentrySource entry;
    if (!out || !theron_v1_native_scene_subentry_read(track,n,md5,&entry)) return false;
    bool jp=scene_media_jp(md5);
    size_t base=(jp ? 0x81800u : 0x82000u)+8u*8192u;
    TheronV1NativeSceneSubbodySource s={.wrapper_pc=entry.wrapper_pc,.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+0x1bu,s.code,sizeof s.code) ||
        !scene_media_copy_user(track,n,md5,base+0x52u,&s.early_rts,1) ||
        s.early_rts!=0x60) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool fetch(const TheronV1NativeSceneSubbodySource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t expected;
    if (c->pc>=0xa01bu && c->pc<0xa01bu+sizeof s->code) expected=s->code[c->pc-0xa01bu];
    else if (c->pc==0xa052u) expected=s->early_rts;
    else return false;
    if (!rd(b,c->pc,v) || *v!=expected) return false;
    ++c->pc; return true;
}
TheronV1NativeSceneSubbodyResult theron_v1_native_scene_subbody_step(
    const TheronV1NativeSceneSubbodySource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[5]!=0x70 || b->mpr[6]!=0x69)
        return THERON_NATIVE_SUBBODY_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_SUBBODY_INVALID; } while (0)
#define F(v) REQ(fetch(s,b,&c,&(v)))
    TheronV1ColdCpu c=*cpu; uint8_t op,lo,hi,v; unsigned n=0;
    F(op);
    switch (op) {
    case 0xad:
        F(lo); F(hi); REQ(rd(b,(uint16_t)(lo|((unsigned)hi<<8)),&v));
        c.a=v; c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); n=5; break;
    case 0xf0:
        F(lo); n=(c.p&2u) ? 4u : 2u;
        if (c.p&2u) c.pc=(uint16_t)(c.pc+(int8_t)lo);
        break;
    case 0x60:
        REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
        REQ((uint16_t)(lo|((unsigned)hi<<8))==s->wrapper_pc+11u);
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(s->wrapper_pc+12u);
        *cpu=c; *cycles=7; return THERON_NATIVE_SUBBODY_RETURN;
    default: return THERON_NATIVE_SUBBODY_INVALID;
    }
#undef F
#undef REQ
    *cpu=c; *cycles=n; return THERON_NATIVE_SUBBODY_STEP;
}
