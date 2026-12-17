#include "theron_v1_native_scene_subentry.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x53554231)
bool theron_v1_native_scene_subentry_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneSubentrySource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneSubentrySource s={.caller_pc=jp?0xa1dfu:0xa1edu,
        .wrapper_pc=jp?0xafe8u:0xb06bu,.tag=TAG};
    const uint8_t expected_caller[]={0x20,(uint8_t)s.wrapper_pc,
        (uint8_t)(s.wrapper_pc>>8),0x1b,0xa0};
    uint16_t patch=(uint16_t)(s.wrapper_pc+10u);
    const uint8_t expected_wrapper[]={0x20,jp?0x81:0x83,0x59,0x8e,
        (uint8_t)patch,(uint8_t)(patch>>8),0x8c,(uint8_t)(patch+1u),
        (uint8_t)((patch+1u)>>8),0x20,0,0};
    if (!scene_media_copy_user(track,n,md5,base+8u*8192u+(s.caller_pc&8191u),
            s.caller,sizeof s.caller) ||
        !scene_media_copy_user(track,n,md5,base+8u*8192u+(s.wrapper_pc&8191u),
            s.wrapper,sizeof s.wrapper) ||
        memcmp(s.caller,expected_caller,sizeof s.caller) ||
        memcmp(s.wrapper,expected_wrapper,sizeof s.wrapper)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;++i) {
        uint8_t v; if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
TheronV1NativeSceneSubentryResult theron_v1_native_scene_subentry_step(
    const TheronV1NativeSceneSubentrySource *s,const TheronV1NativeSceneFarCallSource *far,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !far || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69)
        return THERON_NATIVE_SUBENTRY_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_SUBENTRY_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu; unsigned n=0;
    if (c.pc==s->caller_pc) {
        REQ(matches(b,s->caller_pc,s->caller,sizeof s->caller));
        uint16_t ret=(uint16_t)(c.pc+2u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=s->wrapper_pc; n=7;
    } else if (c.pc>=far->enter_pc && c.pc<far->enter_pc+sizeof far->enter) {
        TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(far,b,&c,&n);
        REQ(r==THERON_NATIVE_FAR_STEP);
    } else {
        REQ(matches(b,s->caller_pc,s->caller,sizeof s->caller));
        REQ(matches(b,s->wrapper_pc,s->wrapper,10));
        unsigned off=(uint16_t)(c.pc-s->wrapper_pc);
        uint16_t patch=(uint16_t)(s->wrapper_pc+10u);
        if (off==0) {
            uint8_t lo,hi;
            REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
                (uint16_t)(lo|((unsigned)hi<<8))==s->caller_pc+2u);
            uint16_t ret=(uint16_t)(c.pc+2u);
            REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=far->enter_pc; n=7;
        } else if (off==3 || off==6) {
            REQ(wr(b,(uint16_t)(patch+(off==6)),off==3 ? c.x : c.y));
            c.pc+=3; n=5;
        } else if (off==9) {
            uint8_t lo,hi; REQ(rd(b,patch,&lo) && rd(b,(uint16_t)(patch+1u),&hi));
            REQ(lo==0x1b && hi==0xa0);
            uint16_t ret=(uint16_t)(c.pc+2u);
            REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7;
            *cpu=c; *cycles=n; return THERON_NATIVE_SUBENTRY_CALL;
        } else return THERON_NATIVE_SUBENTRY_INVALID;
    }
#undef REQ
    *cpu=c; *cycles=n; return THERON_NATIVE_SUBENTRY_STEP;
}
