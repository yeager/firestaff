#include "theron_v1_native_scene_far_call.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x46415231)
static const uint8_t dispatch[]={
    0x20,0x81,0x59,0x20,0x9e,0xc3,0xf0,0x10,
    0x73,0x90,0x20,0x97,0x28,0x04,0x00,0x43,0x20,0x48,
    0x20,0x15,0xc5,0x68,0x53,0x20,0x20,0x17,0x59,
    0xad,0x2b,0x27,0x4c,0xa3,0x59
};
static const uint8_t enter[]={
    0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,0xa6,
    0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,
    0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20
};
static const uint8_t clear[]={0x9c,0x27,0x27,0x9c,0x20,0x27,0x9c,0x21,0x27,
    0xa9,0xff,0x8d,0x1b,0x27,0x60};
static const uint8_t resume[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,
    0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};

bool theron_v1_native_scene_far_call_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneFarCallSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneFarCallSource s={.enter_pc=jp ? 0x5981u : 0x5983u,
        .clear_pc=jp ? 0x5917u : 0x5919u,.resume_pc=jp ? 0x59a3u : 0x59a5u};
    uint8_t expected[sizeof dispatch];
    memcpy(expected,dispatch,sizeof expected);
    expected[1]=(uint8_t)s.enter_pc; expected[2]=(uint8_t)(s.enter_pc>>8);
    expected[25]=(uint8_t)s.clear_pc; expected[26]=(uint8_t)(s.clear_pc>>8);
    expected[31]=(uint8_t)s.resume_pc; expected[32]=(uint8_t)(s.resume_pc>>8);
    const uint8_t caller_jp[]={0x20,0xdf,0xc1,0x24,0x63,0x10,0x81};
    const uint8_t caller_us[]={0x20,0xdf,0xc1,0xe3,0x66,0x10,0x80};
    const uint8_t startup_jp[]={0x20,0xdf,0xc1,0xec,0x7d,0x01,0x82};
    const uint8_t startup_us[]={0x20,0xdf,0xc1,0xde,0x7c,0x01,0x82};
    if (!scene_media_copy_user(track,n,md5,base+0x167u,s.startup_caller,
            sizeof s.startup_caller) ||
        memcmp(s.startup_caller,jp?startup_jp:startup_us,sizeof s.startup_caller) ||
        !scene_media_copy_user(track,n,md5,base+8u*8192u+0x1d1u,s.caller,sizeof s.caller) ||
        !scene_media_copy_user(track,n,md5,base+8192u+0x1dfu,s.dispatch,sizeof s.dispatch) ||
        !scene_media_copy_user(track,n,md5,base+(s.enter_pc&8191u),s.enter,sizeof s.enter) ||
        !scene_media_copy_user(track,n,md5,base+(s.clear_pc&8191u),s.clear,sizeof s.clear) ||
        !scene_media_copy_user(track,n,md5,base+(s.resume_pc&8191u),s.resume,sizeof s.resume) ||
        memcmp(s.caller,jp ? caller_jp : caller_us,sizeof s.caller) ||
        memcmp(s.dispatch,expected,sizeof expected) || memcmp(s.enter,enter,sizeof enter) ||
        memcmp(s.clear,clear,sizeof clear) || memcmp(s.resume,resume,sizeof resume)) return false;
    s.following_count=jp ? 1u : 3u;
    if (!scene_media_copy_user(track,n,md5,base+8u*8192u+0x1d8u,
        s.following,(size_t)s.following_count*7u)) return false;
    for (unsigned i=0;i<s.following_count;i++)
        if (s.following[7u*i]!=0x20 || s.following[7u*i+1u]!=0xdf ||
            s.following[7u*i+2u]!=0xc1) return false;
    s.tag=TAG; *out=s; return true;
}
bool theron_v1_native_scene_far_call_is_caller(const TheronV1NativeSceneFarCallSource *s,
    uint16_t pc)
{
    if (!s || s->tag!=TAG || (s->following_count!=1u && s->following_count!=3u)) return false;
    return pc>=0xa1d1u && (unsigned)(pc-0xa1d1u)%7u==0u &&
        (unsigned)(pc-0xa1d1u)/7u<=s->following_count;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
TheronV1NativeSceneFarCallResult theron_v1_native_scene_far_call_step(
    const TheronV1NativeSceneFarCallSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[6]!=0x69u ||
        !matches(b,0xc1df,s->dispatch,sizeof s->dispatch) ||
        !matches(b,s->enter_pc,s->enter,sizeof s->enter) ||
        !matches(b,s->clear_pc,s->clear,sizeof s->clear) ||
        !matches(b,s->resume_pc,s->resume,sizeof s->resume))
        return THERON_NATIVE_FAR_INVALID;
    TheronV1ColdCpu c=*cpu;
    TheronV1NativeSceneFarCallResult result=THERON_NATIVE_FAR_STEP;
    uint8_t lo,hi,v;
    unsigned n=0;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_FAR_INVALID; } while (0)
    if (c.pc>=s->enter_pc && c.pc<s->enter_pc+sizeof s->enter) {
        switch (c.pc-s->enter_pc) {
        case 0: REQ(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 1: REQ(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 3: c.pc+=(c.p&2u) ? 2u : 3u; n=(c.p&2u) ? 2u : 4u; break;
        case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 6: REQ(wr(b,0x2003,c.x)); c.pc+=2; n=4; break;
        case 8: REQ(wr(b,0x2004,c.y)); c.pc+=2; n=4; break;
        case 10: REQ(rd(b,0x2001,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 12: REQ(rd(b,0x2002,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 14: case 17: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 15: REQ(wr(b,0x2001,c.a)); c.pc+=2; n=4; break;
        case 18: REQ(wr(b,0x2002,c.a)); c.pc+=2; n=4; break;
        case 20: REQ(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 21: REQ(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 24: case 28:
            REQ(rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
                rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 31:
            REQ(rd(b,0x2003,&lo) && rd(b,0x2004,&hi));
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
        default: break;
        }
    } else goto other;
    if (!n) return THERON_NATIVE_FAR_INVALID;
    goto done;
other:
    if (c.pc>=s->resume_pc && c.pc<s->resume_pc+sizeof s->resume) {
        switch (c.pc-s->resume_pc) {
        case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 1: REQ(rd(b,0x2001,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 3: REQ(wr(b,0x2003,c.a)); c.pc+=2; n=4; break;
        case 5: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2u : 4u; break;
        case 7: REQ(rd(b,0x2002,&v)); ++v; REQ(wr(b,0x2002,v)); nz(&c,v); c.pc+=2; n=6; break;
        case 9: REQ(rd(b,0x2002,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 11: REQ(wr(b,0x2004,c.a)); c.pc+=2; n=4; break;
        case 13: case 16: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 14: REQ(wr(b,0x2001,c.a)); c.pc+=2; n=4; break;
        case 17: REQ(wr(b,0x2002,c.a)); c.pc+=2; n=4; break;
        case 19:
            REQ(rd(b,0x2003,&lo) && rd(b,0x2004,&hi));
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; result=THERON_NATIVE_FAR_RETURN; break;
        default: return THERON_NATIVE_FAR_INVALID;
        }
    } else if (c.pc>=s->clear_pc && c.pc<s->clear_pc+sizeof s->clear) {
        switch (c.pc-s->clear_pc) {
        case 0: case 3: case 6:
            REQ(wr(b,c.pc-s->clear_pc==0 ? 0x2727u :
                c.pc-s->clear_pc==3 ? 0x2720u : 0x2721u,0)); c.pc+=3; n=5; break;
        case 9: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 11: REQ(wr(b,0x271b,c.a)); c.pc+=3; n=5; break;
        case 14:
            REQ(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return THERON_NATIVE_FAR_INVALID;
        }
    } else switch (c.pc) {
    case 0x4167: {
        /* Startup uses the same far dispatcher with a different inline
         * descriptor and without the scene caller's MPR5 constraint. */
        REQ(matches(b,c.pc,s->startup_caller,sizeof s->startup_caller));
        uint16_t ret=(uint16_t)(c.pc+2u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=0xc1df; n=7; break; }
    case 0xa1d1: case 0xa1d8: case 0xa1df: case 0xa1e6: {
        REQ(theron_v1_native_scene_far_call_is_caller(s,c.pc) && b->mpr[5]==0x70u);
        unsigned index=(unsigned)(c.pc-0xa1d1u)/7u;
        const uint8_t *caller=index ? s->following+7u*(index-1u) : s->caller;
        REQ(matches(b,c.pc,caller,7));
        uint16_t ret=(uint16_t)(c.pc+2u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=0xc1df; n=7; break; }
    case 0xc1df:
        REQ(push(b,&c,0xc1) && push(b,&c,0xe1));
        c.pc=s->enter_pc; n=7; break;
    case 0xc1e2:
        REQ(push(b,&c,0xc1) && push(b,&c,0xe4));
        c.pc=0xc39e; n=7; result=THERON_NATIVE_FAR_DESCRIPTOR; break;
    case 0xc1e5:
        if (c.p&2u) { c.pc=0xc1f7; n=4; } else { c.pc=0xc1e7; n=2; }
        break;
    case 0xc1e7:
        /* HuC6280 TII preserves Y/A/X via the live hardware stack. */
        REQ(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<4;i++) { REQ(rd(b,(uint16_t)(0x2090u+i),&v)); REQ(wr(b,(uint16_t)(0x2897u+i),v)); }
        REQ(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        c.pc+=7; n=41; break;
    case 0xc1ee: c.a=b->mpr[5]; c.pc+=2; n=4; break;
    case 0xc1f0: REQ(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0xc1f1:
        REQ(push(b,&c,0xc1) && push(b,&c,0xf3)); c.pc=0xc515;
        n=7; result=THERON_NATIVE_FAR_DRAW; break;
    case 0xc1f4: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0xc1f5: REQ(theron_v1_scene_cold_bus_set_mpr(b,5,c.a)); c.pc+=2; n=5; break;
    case 0xc1f7:
        REQ(push(b,&c,0xc1) && push(b,&c,0xf9)); c.pc=s->clear_pc; n=7; break;
    case 0xc1fa: REQ(rd(b,0x272b,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xc1fd: c.pc=s->resume_pc; n=4; break;
    default: return THERON_NATIVE_FAR_INVALID;
    }

done:
#undef REQ
    *cpu=c; *cycles=n; return result;
}
