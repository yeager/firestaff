#include "theron_v1_native_scene_subentry.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x53554231)
/* Original $422D/$4230 merge and $4398/$439B deferred display service. */
static const uint8_t merge_jp[]={0xad,0xa0,0x27,0x0d,0x26,0x29,0x8d,0x26,0x29,
    0x9c,0xa0,0x27,0xad,0xfe,0x2d,0xf0,0x06,0x20,0x98,0x43,0x9c,0xfe,0x2d,0x60};
static const uint8_t merge_us[]={0xad,0xa0,0x27,0x0d,0x26,0x29,0x8d,0x26,0x29,
    0x9c,0xa0,0x27,0xad,0xff,0x2d,0xf0,0x06,0x20,0x9b,0x43,0x9c,0xff,0x2d,0x60};
static const uint8_t display_service[]={0x64,0xd3,0xa9,0x28,0x85,0xd0,0xa9,0xbc,
    0x85,0xcf,0x64,0xd1,0x64,0xd2,0xa9,0x10,0x85,0xd3,0x60};
static const uint8_t display_irq[]={0x78,0xe6,0x05,0xe6,0x06,0x58,0x60};
static const uint8_t display_call_jp[]={0x20,0xc5,0x43};
static const uint8_t display_call_us[]={0x20,0xc8,0x43};
static const uint8_t cleanup[]={0x9c,0x1f,0x27,0x9c,0x1d,0x27,0xa9,0xdf,
    0x8d,0x1e,0x27,0xa9,0xff,0x8d,0x9d,0x27,0x8d,0x9e,0x27,0x60};
static const uint16_t targets[14]={0xa01b,0xa053,0xa02c,0xa064,0xa08b,0xa03b,
    0xa073,0xa090,0xa04a,0xa082,0xa094,0xa094,0xa094,0xa094};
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
    for (unsigned i=0;i<14;i++) {
        uint16_t pc=(uint16_t)(s.caller_pc+9u*i);
        const uint8_t expected[]={0x20,(uint8_t)s.wrapper_pc,(uint8_t)(s.wrapper_pc>>8),
            (uint8_t)targets[i],(uint8_t)(targets[i]>>8)};
        uint8_t actual[5];
        if (!scene_media_copy_user(track,n,md5,base+8u*8192u+(pc&8191u),
                actual,sizeof actual) || memcmp(actual,expected,sizeof expected)) return false;
    }
    uint8_t actual_cleanup[sizeof cleanup], actual_caller[3];
    static const uint8_t caller[]={0x20,0x97,0xa0};
    uint16_t end=(uint16_t)(s.caller_pc+14u*9u);
    if (!scene_media_copy_user(track,n,md5,base+8u*8192u+(end&8191u),
            actual_cleanup,sizeof actual_cleanup) ||
        !scene_media_copy_user(track,n,md5,base+(jp ? 0x227u : 0x22au),
            actual_caller,sizeof actual_caller) ||
        memcmp(actual_cleanup,cleanup,sizeof cleanup) ||
        memcmp(actual_caller,caller,sizeof caller)) return false;
    uint8_t actual_irq[sizeof display_irq],actual_call[3];
    if (!scene_media_copy_user(track,n,md5,base+(jp ? 0x3c5u : 0x3c8u),
            actual_irq,sizeof actual_irq) ||
        !scene_media_copy_user(track,n,md5,base+(jp ? 0x22au : 0x22du),
            actual_call,sizeof actual_call) ||
        memcmp(actual_irq,display_irq,sizeof display_irq) ||
        memcmp(actual_call,jp ? display_call_jp : display_call_us,sizeof actual_call)) return false;
    uint8_t actual_merge[sizeof merge_jp], actual_service[sizeof display_service], outer[3];
    static const uint8_t outer_call[]={0x20,0,0};
    (void)outer_call;
    const uint8_t expected_outer[]={0x20,jp?0x22:0x25,0x42};
    if (!scene_media_copy_user(track,n,md5,base+(jp?0x22du:0x230u),actual_merge,sizeof actual_merge) ||
        !scene_media_copy_user(track,n,md5,base+(jp?0x398u:0x39bu),actual_service,sizeof actual_service) ||
        !scene_media_copy_user(track,n,md5,base+0x74u,outer,sizeof outer) ||
        memcmp(actual_merge,jp?merge_jp:merge_us,sizeof actual_merge) ||
        memcmp(actual_service,display_service,sizeof actual_service) ||
        memcmp(outer,expected_outer,sizeof outer)) return false;
    *out=s; return true;
}
bool theron_v1_native_scene_subentry_is_caller(
    const TheronV1NativeSceneSubentrySource *s,uint16_t pc)
{
    if (!s || s->tag!=TAG || pc<s->caller_pc) return false;
    unsigned d=(unsigned)(pc-s->caller_pc);
    return d%9u==0 && d/9u<14u;
}
bool theron_v1_native_scene_subentry_is_cleanup(
    const TheronV1NativeSceneSubentrySource *s,uint16_t pc)
{
    if (!s || s->tag!=TAG) return false;
    unsigned off=(uint16_t)(pc-(s->caller_pc+14u*9u));
    return off==0 || off==3 || off==6 || off==8 || off==11 ||
        off==13 || off==16 || off==19;
}
bool theron_v1_native_scene_subentry_is_target(
    const TheronV1NativeSceneSubentrySource *s,uint16_t target)
{
    if (!s || s->tag!=TAG) return false;
    for (unsigned i=0;i<14;i++) if (targets[i]==target) return true;
    return false;
}
static bool record_matches(const TheronV1NativeSceneSubentrySource *s,
    TheronV1SceneColdMappedBus *b,uint16_t pc);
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
static bool record_matches(const TheronV1NativeSceneSubentrySource *s,
    TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    if (!theron_v1_native_scene_subentry_is_caller(s,pc)) return false;
    uint16_t target=targets[(pc-s->caller_pc)/9u];
    const uint8_t expected[]={0x20,(uint8_t)s->wrapper_pc,(uint8_t)(s->wrapper_pc>>8),
        (uint8_t)target,(uint8_t)(target>>8)};
    return matches(b,pc,expected,sizeof expected);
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
    uint16_t display_call=s->wrapper_pc==0xafe8u ? 0x422au : 0x422du;
    uint16_t irq_pc=s->wrapper_pc==0xafe8u ? 0x43c5u : 0x43c8u;
    bool jp=s->wrapper_pc==0xafe8u;
    uint16_t merge=jp?0x422du:0x4230u, service=jp?0x4398u:0x439bu;
    const uint8_t *merge_code=jp?merge_jp:merge_us;
    /* Require the actual outer JSR frame, including while inside the service. */
    unsigned off=(uint16_t)(c.pc-merge), sub=(uint16_t)(c.pc-service);
    bool merge_pc=off==0 || off==3 || off==6 || off==9 || off==12 || off==15 ||
        off==17 || off==20 || off==23;
    bool service_pc=sub==0 || sub==2 || sub==4 || sub==6 || sub==8 ||
        sub==10 || sub==12 || sub==14 || sub==16 || sub==18;
    if (merge_pc || service_pc) {
        const uint8_t outer[]={0x20,jp?0x22:0x25,0x42};
        uint8_t lo,hi;
        unsigned depth=service_pc?2u:0u;
        REQ(b->mpr[1]==0xf8u && matches(b,0x4074,outer,sizeof outer) &&
            matches(b,merge,merge_code,sizeof merge_jp) &&
            matches(b,service,display_service,sizeof display_service) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u)),&hi) &&
            (uint16_t)(lo|((unsigned)hi<<8))==0x4076u);
        if (service_pc) {
            uint8_t rl,rh;
            REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&rl) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&rh) &&
                (uint16_t)(rl|((unsigned)rh<<8))==merge+19u);
            switch (sub) {
            case 0: case 10: case 12:
                REQ(wr(b,(uint16_t)(0x2000u|display_service[sub+1u]),0)); c.pc+=2; n=4; break;
            case 2: case 6: case 14:
                c.a=display_service[sub+1u];
                c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
                c.pc+=2; n=2; break;
            case 4: case 8: case 16:
                REQ(wr(b,(uint16_t)(0x2000u|display_service[sub+1u]),c.a)); c.pc+=2; n=4; break;
            case 18: c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(merge+20u); n=7; break;
            default: return THERON_NATIVE_SUBENTRY_INVALID;
            }
        } else {
            switch (off) {
            case 0: case 3: case 12: {
                uint16_t addr=(uint16_t)(merge_code[off+1u]|((unsigned)merge_code[off+2u]<<8));
                uint8_t v; REQ(rd(b,addr,&v));
                c.a=off==3 ? (uint8_t)(c.a|v) : v;
                c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
                c.pc+=3; n=5; break;
            }
            case 6: case 9: case 20: {
                uint16_t addr=(uint16_t)(merge_code[off+1u]|((unsigned)merge_code[off+2u]<<8));
                REQ(wr(b,addr,off==6 ? c.a : 0)); c.pc+=3; n=5; break;
            }
            case 15: c.pc=(uint16_t)(c.pc+((c.p&2u)?8u:2u)); n=(c.p&2u)?4u:2u; break;
            case 17: {
                uint16_t raw=(uint16_t)(merge+19u);
                REQ(push(b,&c,(uint8_t)(raw>>8)) && push(b,&c,(uint8_t)raw));
                c.pc=service; n=7; break;
            }
            case 23:
                c.sp=(uint8_t)(c.sp+2u); c.pc=0x4077u;
                *cpu=c; *cycles=7; return THERON_NATIVE_SUBENTRY_DISPLAY_RETURN;
            default: return THERON_NATIVE_SUBENTRY_INVALID;
            }
        }
    } else if (c.pc==display_call || (c.pc>=irq_pc && c.pc<=irq_pc+6u)) {
        const uint8_t *call=s->wrapper_pc==0xafe8u ? display_call_jp : display_call_us;
        REQ(b->mpr[1]==0xf8u && matches(b,display_call,call,3) &&
            matches(b,irq_pc,display_irq,sizeof display_irq));
        if (c.pc==display_call) {
            uint16_t raw=(uint16_t)(display_call+2u);
            REQ(push(b,&c,(uint8_t)(raw>>8)) && push(b,&c,(uint8_t)raw));
            c.pc=irq_pc; n=7;
        } else {
            uint8_t lo,hi;
            REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
                (uint16_t)(lo|((unsigned)hi<<8))==display_call+2u);
            switch ((uint16_t)(c.pc-irq_pc)) {
            case 0: c.p|=4u; ++c.pc; n=2; break;
            case 1: case 3: {
                uint16_t addr=(uint16_t)(0x2005u+(c.pc-irq_pc==3u));
                uint8_t v; REQ(rd(b,addr,&v)); ++v; REQ(wr(b,addr,v));
                c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
                c.pc+=2; n=6; break;
            }
            case 5: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
            case 6:
                c.sp=(uint8_t)(c.sp+2u);
                c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
                *cpu=c; *cycles=7; return THERON_NATIVE_SUBENTRY_IRQ_RETURN;
            default: return THERON_NATIVE_SUBENTRY_INVALID;
            }
        }
    } else if (theron_v1_native_scene_subentry_is_cleanup(s,c.pc)) {
        uint16_t end=(uint16_t)(s->caller_pc+14u*9u);
        uint16_t caller=s->wrapper_pc==0xafe8u ? 0x4227u : 0x422au;
        const uint8_t caller_code[]={0x20,0x97,0xa0};
        uint8_t lo,hi;
        REQ(b->mpr[1]==0xf8u && matches(b,end,cleanup,sizeof cleanup) &&
            matches(b,caller,caller_code,sizeof caller_code) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
            (uint16_t)(lo|((unsigned)hi<<8))==caller+2u);
        switch ((uint16_t)(c.pc-end)) {
        case 0: case 3: case 8: case 13: case 16: {
            unsigned off=(unsigned)(c.pc-end);
            uint16_t addr=(uint16_t)(cleanup[off+1u]|((unsigned)cleanup[off+2u]<<8));
            REQ(wr(b,addr,off<6u ? 0u : c.a)); c.pc+=3; n=5; break;
        }
        case 6: case 11:
            c.a=cleanup[c.pc-end+1u];
            c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
            c.pc+=2; n=2; break;
        case 19:
            c.sp=(uint8_t)(c.sp+2u);
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
            *cpu=c; *cycles=7; return THERON_NATIVE_SUBENTRY_RETURN;
        default: return THERON_NATIVE_SUBENTRY_INVALID;
        }
    } else if (theron_v1_native_scene_subentry_is_caller(s,c.pc)) {
        REQ(record_matches(s,b,c.pc));
        uint16_t ret=(uint16_t)(c.pc+2u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=s->wrapper_pc; n=7;
    } else if (c.pc>=far->enter_pc && c.pc<far->enter_pc+sizeof far->enter) {
        TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(far,b,&c,&n);
        REQ(r==THERON_NATIVE_FAR_STEP);
    } else {
        REQ(matches(b,s->wrapper_pc,s->wrapper,10));
        unsigned off=(uint16_t)(c.pc-s->wrapper_pc);
        uint16_t patch=(uint16_t)(s->wrapper_pc+10u);
        if (off==0) {
            uint8_t lo,hi;
            REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
                theron_v1_native_scene_subentry_is_caller(s,
                    (uint16_t)((lo|((unsigned)hi<<8))-2u)));
            uint16_t caller=(uint16_t)((lo|((unsigned)hi<<8))-2u);
            REQ(record_matches(s,b,caller));
            uint16_t ret=(uint16_t)(c.pc+2u);
            REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=far->enter_pc; n=7;
        } else if (off==3 || off==6) {
            REQ(wr(b,(uint16_t)(patch+(off==6)),off==3 ? c.x : c.y));
            c.pc+=3; n=5;
        } else if (off==9) {
            uint8_t lo,hi; REQ(rd(b,patch,&lo) && rd(b,(uint16_t)(patch+1u),&hi));
            REQ(theron_v1_native_scene_subentry_is_target(s,(uint16_t)(lo|((unsigned)hi<<8))));
            uint8_t pl,ph;
            REQ(rd(b,0x2001,&pl) && rd(b,0x2002,&ph));
            uint16_t caller=(uint16_t)((pl|((unsigned)ph<<8))-2u);
            REQ(theron_v1_native_scene_subentry_is_caller(s,caller));
            REQ(record_matches(s,b,caller));
            REQ(targets[(caller-s->caller_pc)/9u]==(uint16_t)(lo|((unsigned)hi<<8)));
            uint16_t ret=(uint16_t)(c.pc+2u);
            REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7;
            *cpu=c; *cycles=n; return THERON_NATIVE_SUBENTRY_CALL;
        } else return THERON_NATIVE_SUBENTRY_INVALID;
    }
#undef REQ
    *cpu=c; *cycles=n; return THERON_NATIVE_SUBENTRY_STEP;
}
