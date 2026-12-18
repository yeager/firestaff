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
    /* The main-loop initializer calls a different bank-$68 routine from
     * the similarly addressed cold loader. Authenticate both spans. */
    unsigned prefix=jp ? 0x4210u : 0x4213u;
    unsigned refresh=jp ? 0x5d7bu : 0x5d7du;
    unsigned wrapper=jp ? 0x45ddu : 0x45e3u;
    const uint8_t prefix_code[]={0x73,0x40,0x20,0x45,0x20,0x02,0x00,
        0xa2,0xff,0xc2,0x4c,(uint8_t)refresh,(uint8_t)(refresh>>8)};
    const uint8_t refresh_code[]={0xa9,0xff,0x8d,0x36,0x20,0xa9,0xff,0x8d,0x37,0x20,
        0x20,(uint8_t)wrapper,(uint8_t)(wrapper>>8),0x41,0xc1,0x60};
    uint8_t actual[sizeof refresh_code];
    if (!scene_media_copy_user(track,size,md5,base+(prefix&8191u),actual,sizeof prefix_code) ||
        memcmp(actual,prefix_code,sizeof prefix_code) ||
        !scene_media_copy_user(track,size,md5,base+(refresh&8191u),actual,sizeof refresh_code) ||
        memcmp(actual,refresh_code,sizeof refresh_code)) return false;
    unsigned present=jp ? 0x4dbdu : 0x4dbcu;
    if (!scene_media_copy_user(track,size,md5,base+(present&8191u),
                               s.present,sizeof s.present)) return false;
    if (s.present[0]!=0xad || s.present[1]!=(jp ? 8u : 9u) ||
        s.present[2]!=0x2e || s.present[3]!=0xf0 || s.present[4]!=0x16 ||
        s.present[5]!=0x9c || s.present[8]!=0xa9 ||
        s.present[10]!=0x20 || s.present[11]!=(uint8_t)s.mapper_pc ||
        s.present[12]!=(uint8_t)(s.mapper_pc>>8) ||
        s.present[19]!=0x20 || s.present[20]!=(jp ? 0x4au : 0xcdu) ||
        s.present[21]!=0xba || s.present[26]!=0xff || s.present[27]!=0x60)
        return false;
    if (!scene_media_copy_user(track,size,md5,base+0x7au,s.present_next,
                               sizeof s.present_next)) return false;
    const uint8_t next[]={0x20,(uint8_t)(jp?0x45dd:0x45e3),0x45,0xc7,0xd5,
        0xad,(uint8_t)(jp?0xfc:0xfd),0x2d,0xf0,0x05,0x20,
        (uint8_t)(jp?0x45dd:0x45e3),0x45,(uint8_t)(jp?0x60:0x12),(uint8_t)(jp?0xbc:0xbe)};
    if (memcmp(s.present_next,next,sizeof next)) return false;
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
    unsigned prefix=s->display_pc==0x4222u ? 0x4210u : 0x4213u;
    unsigned refresh=s->display_pc==0x4222u ? 0x5d7bu : 0x5d7du;
    if (pc==prefix || pc==prefix+7u || pc==prefix+9u || pc==prefix+10u ||
        pc==refresh || pc==refresh+2u || pc==refresh+5u ||
        pc==refresh+7u || pc==refresh+10u || pc==refresh+15u) return true;
    unsigned present=s->display_pc==0x4222u ? 0x4dbdu : 0x4dbcu;
    if (pc>=present && pc<=present+27u) {
        unsigned off=pc-present;
        return off==0 || off==3 || off==5 || off==8 || off==10 ||
            off==13 || off==15 || off==17 || off==19 || off==27;
    }
    switch (pc) {
    case 0x4050: case 0x4053: case 0x4056: case 0x4058: case 0x405a:
    case 0x405d: case 0x4060: case 0x4062: case 0x4064: case 0x4067:
    case 0x4069: case 0x406b: case 0x406d: case 0x406f: case 0x4072:
    case 0x4074: case 0x4077: case 0x407a: case 0x407f:
    case 0x4082: case 0x4084: return true;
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
    unsigned prefix=s->display_pc==0x4222u ? 0x4210u : 0x4213u;
    unsigned refresh=s->display_pc==0x4222u ? 0x5d7bu : 0x5d7du;
    if (c.pc>=prefix && c.pc<=prefix+10u) {
        const uint8_t code[]={0x73,0x40,0x20,0x45,0x20,0x02,0x00,
            0xa2,0xff,0xc2,0x4c,(uint8_t)refresh,(uint8_t)(refresh>>8)};
        NEED(matches(b,(uint16_t)prefix,code,sizeof code));
        switch (c.pc-prefix) {
        case 0: {
            /* TII preserves registers through the hardware stack. */
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for (unsigned j=0;j<2u;j++) {
                NEED(rd(b,(uint16_t)(0x2040u+j),&v));
                NEED(wr(b,(uint16_t)(0x2045u+j),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 7: c.x=0xff; nz(&c,c.x); c.pc+=2; n=2; break;
        case 9: c.y=0; ++c.pc; n=2; break; /* CLY does not affect P */
        case 10: c.pc=(uint16_t)refresh; n=4; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=refresh && c.pc<=refresh+15u) {
        unsigned wrapper=s->display_pc==0x4222u ? 0x45ddu : 0x45e3u;
        const uint8_t code[]={0xa9,0xff,0x8d,0x36,0x20,0xa9,0xff,0x8d,0x37,0x20,
            0x20,(uint8_t)wrapper,(uint8_t)(wrapper>>8),0x41,0xc1,0x60};
        NEED(matches(b,(uint16_t)refresh,code,sizeof code));
        switch (c.pc-refresh) {
        case 0: case 5: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 2: case 7:
            NEED(wr(b,c.pc-refresh==2u ? 0x2036 : 0x2037,c.a));
            c.pc+=3; n=5; break;
        case 10: NEED(call(b,&c,(uint16_t)wrapper)); n=7;
            result=THERON_NATIVE_MAIN_CALL; break;
        case 15: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=s->wait_pc && c.pc<=s->wait_pc+11u) {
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
    } else if (c.pc>=(s->display_pc==0x4222u ? 0x4dbdu : 0x4dbcu) &&
               c.pc<=(s->display_pc==0x4222u ? 0x4df4u : 0x4df3u)) {
        uint16_t base=s->display_pc==0x4222u ? 0x4dbd : 0x4dbc;
        NEED(matches(b,base,s->present,sizeof s->present));
        /* This owner is entered only by the live $4077 JSR. */
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
             lo==0x79u && hi==0x40u);
        switch (c.pc-base) {
        case 0: NEED(rd(b,(uint16_t)(0x2e00u|s->present[1]),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 3: c.pc=(uint16_t)(base+((c.p&2u) ? 27u : 5u));
            n=(c.p&2u) ? 4 : 2; break;
        case 5: NEED(wr(b,(uint16_t)(0x2e00u|s->present[6]),0));
            c.pc+=3; n=5; break;
        case 8: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
        case 10: NEED(call(b,&c,s->mapper_pc)); n=7; break;
        case 13: c.a=10; nz(&c,c.a); c.pc+=2; n=2; break;
        case 15: NEED(wr(b,0x2007,c.a)); c.pc+=2; n=4; break;
        case 17: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
        case 19: NEED(call(b,&c,(uint16_t)(s->present[20]|0xba00u)));
            n=7; result=THERON_NATIVE_MAIN_CALL; break;
        case 27: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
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
    } else if (c.pc>=0x407au && c.pc<=0x4084u) {
        NEED(matches(b,0x407a,s->present_next,sizeof s->present_next));
        switch (c.pc) {
        case 0x407a: case 0x4084:
            NEED(call(b,&c,s->display_pc==0x4222u ? 0x45dd : 0x45e3));
            n=7; result=THERON_NATIVE_MAIN_CALL; break;
        case 0x407f:
            NEED(rd(b,(uint16_t)(0x2d00u|s->present_next[6]),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4082:
            c.pc=(c.p&2u) ? 0x4089 : 0x4084;
            n=(c.p&2u) ? 4 : 2; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else switch (c.pc) {
    case 0x4050: NEED(call(b,&c,s->wait_pc)); n=7; break;
    case 0x4053: NEED(wr(b,0x28b7,0)); c.pc+=3; n=5; break;
    case 0x4056: NEED(rd(b,0x2044,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x4058: c.pc=(c.p&0x80u) ? 0x4064 : 0x405a; n=(c.p&0x80u) ? 4 : 2; break;
    case 0x405a: NEED(call(b,&c,main_target(s,0x405a))); n=7; result=THERON_NATIVE_MAIN_CALL; break;
    case 0x405d: NEED(main_target(s,0x405d)==prefix);
        NEED(call(b,&c,(uint16_t)prefix)); n=7; break;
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
    case 0x4077: {
        uint16_t target=main_target(s,0x4077);
        NEED(target==(s->display_pc==0x4222u ? 0x4dbdu : 0x4dbcu));
        NEED(call(b,&c,target)); n=7; break;
    }
    default: return THERON_NATIVE_MAIN_INVALID;
    }
#undef NEED
    *cpu=c; *cycles=n; return result;
}
