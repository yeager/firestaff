#include "theron_v1_native_scene_main_gate.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define TAG UINT32_C(0x4d474131)

bool theron_v1_native_scene_main_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1NativeSceneMainSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,size,md5))
        return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneMainSource s={0};
    s.wait_pc=jp ? 0x4526 : 0x452c;
    s.display_pc=jp ? 0x4222 : 0x4225;
    s.mapper_pc=jp ? 0x44fb : 0x4501;
    if (!scene_media_copy_user(track,size,md5,base+0x50,s.main,sizeof s.main) ||
        !scene_media_copy_user(track,size,md5,base+(s.wait_pc&8191u),s.wait,sizeof s.wait) ||
        !scene_media_copy_user(track,size,md5,base+(s.display_pc&8191u),s.display,sizeof s.display) ||
        !scene_media_copy_user(track,size,md5,base+(s.mapper_pc&8191u),s.mapper,sizeof s.mapper))
        return false;
    static const uint8_t wait[]={0x08,0x58,0xad,0xb7,0x28,0xcd,0xb7,0x28,0xf0,0xfb,0x28};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
    if (s.main[0]!=0x20 || s.main[1]!=(uint8_t)s.wait_pc ||
        s.main[2]!=0x45 || memcmp(s.wait,wait,sizeof wait) || s.wait[10]!=0x28 || s.wait[11]!=0x60 ||
        memcmp(s.mapper,mapper,sizeof mapper) || s.display[0]!=0xa9 ||
        s.display[1]!=8 || s.display[2]!=0x20 || s.display[3]!=(uint8_t)s.mapper_pc ||
        s.display[4]!=(uint8_t)(s.mapper_pc>>8) || s.display[5]!=0x20 ||
        s.display[6]!=0x97 || s.display[7]!=0xa0) return false;
    s.tag=TAG; *out=s; return true;
}

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t pc,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;++i) {
        uint8_t v;
        if (!rd(b,(uint16_t)(pc+i),&v) || v!=p[i]) return false;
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
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
static uint16_t main_target(const TheronV1NativeSceneMainSource *s,uint16_t pc)
{
    size_t i=(size_t)(pc-0x4050u)+1u;
    return (uint16_t)(s->main[i]|(unsigned)s->main[i+1u]<<8);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(!v ? 2u : 0u)); }

bool theron_v1_native_scene_main_owns(const TheronV1NativeSceneMainSource *s,
    const TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    if (!s || s->tag!=TAG || !b || !b->bound || b->mpr[2]!=0x68u ||
        b->mpr[0]!=0xffu || b->mpr[1]!=0xf8u || b->mpr[7]!=0) return false;
    switch (pc) {
    case 0x4050: case 0x4053: case 0x4056: case 0x4058: case 0x405a:
    case 0x405d: case 0x4060: case 0x4062: case 0x4064: case 0x4067:
    case 0x4069: case 0x406b: case 0x406d: case 0x406f: case 0x4072:
    case 0x4074: case 0x4077: return true;
    default:
        if (pc>=s->wait_pc && pc<=s->wait_pc+11u) {
            unsigned off=pc-s->wait_pc;
            return off==0 || off==1 || off==2 || off==5 || off==8 || off==10 || off==11;
        }
        if (pc>=s->display_pc && pc<=s->display_pc+5u)
            return pc==s->display_pc || pc==s->display_pc+2u || pc==s->display_pc+5u;
        if (pc>=s->mapper_pc && pc<s->mapper_pc+10u) {
            unsigned off=pc-s->mapper_pc;
            return off==0 || off==1 || off==2 || off==3 || off==5 ||
                off==7 || off==8 || off==9;
        }
        return false;
    }
}

TheronV1NativeSceneMainResult theron_v1_native_scene_main_step(
    const TheronV1NativeSceneMainSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_native_scene_main_owns(s,b,cpu->pc) ||
        !matches(b,0x4050,s->main,sizeof s->main))
        return THERON_NATIVE_MAIN_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t v,lo,hi;
    TheronV1NativeSceneMainResult result=THERON_NATIVE_MAIN_STEP;
#define NEED(x) do { if (!(x)) return THERON_NATIVE_MAIN_INVALID; } while (0)
    if (c.pc>=s->wait_pc && c.pc<=s->wait_pc+11u) {
        NEED(matches(b,s->wait_pc,s->wait,sizeof s->wait));
        switch (c.pc-s->wait_pc) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
        case 2: NEED(rd(b,0x28b7,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 5: {
            NEED(rd(b,0x28b7,&v));
            uint8_t d=(uint8_t)(c.a-v);
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u)); nz(&c,d);
            c.pc+=3; n=5; break;
        }
        case 8: c.pc=(uint16_t)(s->wait_pc+((c.p&2u) ? 5u : 10u));
            n=(c.p&2u) ? 4 : 2; break;
        case 10: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 11: NEED(pop(b,&c,&lo) && pop(b,&c,&hi)); c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
            n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=s->display_pc && c.pc<=s->display_pc+5u) {
        NEED(matches(b,s->display_pc,s->display,sizeof s->display));
        if (c.pc==s->display_pc) { c.a=8; nz(&c,c.a); c.pc+=2; n=2; }
        else if (c.pc==s->display_pc+2u) { NEED(call(b,&c,s->mapper_pc)); n=7; }
        else { NEED(call(b,&c,0xa097)); n=7; result=THERON_NATIVE_MAIN_CALL_A097; }
    } else if (c.pc>=s->mapper_pc && c.pc<s->mapper_pc+10u) {
        NEED(matches(b,s->mapper_pc,s->mapper,sizeof s->mapper));
        switch (c.pc-s->mapper_pc) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: {
            NEED(rd(b,0x2000,&v));
            unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
                ((~(c.a^v)&(c.a^r)&0x80u) ? 0x40u : 0u));
            c.a=r; nz(&c,r); c.pc+=2; n=4; break;
        }
        case 5: NEED(theron_v1_scene_cold_bus_set_mpr(b,5,c.a)); c.pc+=2; n=5; break;
        case 7: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: NEED(pop(b,&c,&lo) && pop(b,&c,&hi)); c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
            n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else switch (c.pc) {
    case 0x4050: NEED(call(b,&c,s->wait_pc)); n=7; break;
    case 0x4053: NEED(wr(b,0x28b7,0)); c.pc+=3; n=5; break;
    case 0x4056: NEED(rd(b,0x2044,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x4058: c.pc=(c.p&0x80u) ? 0x4064 : 0x405a; n=(c.p&0x80u) ? 4 : 2; break;
    case 0x405a: NEED(call(b,&c,main_target(s,0x405a))); n=7; result=THERON_NATIVE_MAIN_CALL; break;
    case 0x405d: NEED(call(b,&c,main_target(s,0x405d))); n=7; result=THERON_NATIVE_MAIN_CALL; break;
    case 0x4060: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4062: NEED(wr(b,0x2044,c.a)); c.pc+=2; n=4; break;
    case 0x4064: NEED(call(b,&c,main_target(s,0x4064))); n=7; result=THERON_NATIVE_MAIN_CALL; break;
    case 0x4067: NEED(rd(b,0x2044,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x4069: c.pc=(c.p&0x80u) ? 0x406b : 0x405a; n=(c.p&0x80u) ? 2 : 4; break;
    case 0x406b: NEED(rd(b,0x20db,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x406d: c.pc=(c.p&2u) ? 0x406f : 0x4077; n=(c.p&2u) ? 2 : 4; break;
    case 0x406f: NEED(rd(b,(uint16_t)(s->main[32]|((unsigned)s->main[33]<<8)),&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4072: c.pc=(c.p&2u) ? 0x4074 : 0x4077; n=(c.p&2u) ? 2 : 4; break;
    case 0x4074: NEED(call(b,&c,s->display_pc)); n=7; break;
    case 0x4077: NEED(call(b,&c,main_target(s,0x4077))); n=7; result=THERON_NATIVE_MAIN_CALL; break;
    default: return THERON_NATIVE_MAIN_INVALID;
    }
#undef NEED
    *cpu=c; *cycles=n; return result;
}
