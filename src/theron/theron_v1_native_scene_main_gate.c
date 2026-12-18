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
    unsigned outline=jp ? 0xba4au : 0xbacdu;
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(outline&8191u),
                               s.outline_prefix,sizeof s.outline_prefix)) return false;
    const uint8_t prefix_bytes[]={0x73,0xa7,0x20,(uint8_t)(jp?0x2c:0x09),
        0x2f,0x15,0x00,0x85,0xb7,0x20,(uint8_t)(jp?0x81:0x83),0x59};
    if (memcmp(s.outline_prefix,prefix_bytes,sizeof prefix_bytes)) return false;
    unsigned helper=jp ? 0x5981u : 0x5983u;
    static const uint8_t helper_code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
        0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
        0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
    if (sizeof helper_code!=sizeof s.outline_helper ||
        !scene_media_copy_user(track,size,md5,base+(helper&8191u),
                               s.outline_helper,sizeof s.outline_helper) ||
        memcmp(s.outline_helper,helper_code,sizeof helper_code)) return false;
    unsigned reader=jp ? 0xba56u : 0xbad9u;
    const uint8_t reader_code[]={0xa0,0x01,0xb1,0x01,0xc8,0xc9,0xff,0xf0,0x55,
        0x85,0xb1,0xb1,0x01,0xc8,0x85,0xaf,0xb1,0x01,0xc8,0x85,0xb0,
        0xb1,0x01,0xc8,0x85,0xae,0x5a,0x20,(uint8_t)(jp?0xc3:0x46),
        (uint8_t)(jp?0xb8:0xb9)};
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(reader&8191u),
                               s.outline_reader,sizeof s.outline_reader) ||
        memcmp(s.outline_reader,reader_code,sizeof reader_code)) return false;
    const uint8_t end_code[]={0x73,(uint8_t)(jp?0x2c:0x09),0x2f,0xa7,0x20,
        0x15,0x00,0x98,0x4c,(uint8_t)(jp?0xa3:0xa5),0x59};
    unsigned end=jp ? 0xbab4u : 0xbb37u;
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(end&8191u),
                               s.outline_end,sizeof s.outline_end) ||
        memcmp(s.outline_end,end_code,sizeof end_code)) return false;
    unsigned surface=jp ? 0xb8c3u : 0xb946u;
    const uint8_t surface_code[]={0xa5,0x07,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,
        0xbd,(uint8_t)(jp?0x42:0x48),0x48,0x64,0xb3,0x0a,0x26,0xb3,
        0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x85,0xb2,0x60};
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(surface&8191u),
                               s.surface_helper,sizeof s.surface_helper) ||
        memcmp(s.surface_helper,surface_code,sizeof surface_code)) return false;
    unsigned dispatch=jp ? 0x59a3u : 0x59a5u;
    static const uint8_t dispatch_code[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,
        0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
    if (!scene_media_copy_user(track,size,md5,base+(dispatch&8191u),
                               s.outline_dispatch,sizeof s.outline_dispatch) ||
        memcmp(s.outline_dispatch,dispatch_code,sizeof dispatch_code)) return false;
    unsigned record=jp ? 0xba74u : 0xbaf7u;
    const uint8_t record_code[]={0xa5,0xaf,0xc5,0xb1,0xf0,0x1a,0x38,0xe5,0xb1,
        0x1a,0x85,0xad,0xa6,0xb1,0xa4,0xb0,0x44,0x39,0xa5,0xae,0xc5,0xb0,
        0xf0,0x25,0xa5,0xad,0xa6,0xb1,0xa4,0xae,0x44,0x2b,0xa5,0xae,0x38,
        0xe5,0xb0,0x85,0xac,0xa6,0xb1,0xa4,0xb0,0x20,
        (uint8_t)(jp?0x5d:0xe0),(uint8_t)(jp?0xbb:0xbb)};
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(record&8191u),
                               s.outline_record,sizeof s.outline_record) ||
        memcmp(s.outline_record,record_code,sizeof record_code)) return false;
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
    unsigned outline=s->display_pc==0x4222u ? 0xba4au : 0xbacdu;
    if (pc==outline || pc==outline+7u || pc==outline+9u) return true;
    unsigned end=s->display_pc==0x4222u ? 0xbab4u : 0xbb37u;
    if (pc==end || pc==end+7u || pc==end+8u) return true;
    unsigned record=s->display_pc==0x4222u ? 0xba74u : 0xbaf7u;
    if (pc>=record && pc<record+46u) {
        switch (pc-record) {
        case 0: case 2: case 4: case 6: case 7: case 9: case 10: case 12:
        case 14: case 16: case 18: case 20: case 22: case 24: case 26:
        case 28: case 30: case 32: case 34: case 35: case 37: case 39:
        case 41: case 43: return true;
        default: return false;
        }
    }
    unsigned dispatch=s->display_pc==0x4222u ? 0x59a3u : 0x59a5u;
    if (pc>=dispatch && pc<dispatch+22u) {
        switch (pc-dispatch) {
        case 0: case 1: case 3: case 5: case 7: case 9: case 11:
        case 13: case 14: case 16: case 17: case 19: return true;
        default: return false;
        }
    }
    unsigned surface=s->display_pc==0x4222u ? 0xb8c3u : 0xb946u;
    if (pc>=surface && pc<surface+28u) {
        switch (pc-surface) {
        case 0: case 2: case 3: case 4: case 5: case 7: case 8: case 11:
        case 13: case 14: case 16: case 17: case 19: case 20: case 22:
        case 23: case 25: case 27: return true;
        default: return false;
        }
    }
    unsigned reader=s->display_pc==0x4222u ? 0xba56u : 0xbad9u;
    if (pc>=reader && pc<reader+30u) {
        switch (pc-reader) {
        case 0: case 2: case 4: case 5: case 7: case 9: case 11:
        case 13: case 14: case 16: case 18: case 19: case 21:
        case 23: case 24: case 26: case 27: return true;
        default: return false;
        }
    }
    unsigned helper=s->display_pc==0x4222u ? 0x5981u : 0x5983u;
    if (pc>=helper && pc<helper+34u) {
        unsigned off=pc-helper;
        switch (off) {
        case 0: case 1: case 2: case 3: case 5: case 6: case 8:
        case 10: case 12: case 14: case 15: case 17: case 18: case 20:
        case 21: case 22: case 24: case 26: case 27: case 28: case 30: case 31:
            return true;
        default: return false;
        }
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
            n=7; break;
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
    } else if (c.pc==(s->display_pc==0x4222u ? 0xba4au : 0xbacdu) ||
               c.pc==(s->display_pc==0x4222u ? 0xba51u : 0xbad4u) ||
               c.pc==(s->display_pc==0x4222u ? 0xba53u : 0xbad6u)) {
        uint16_t base=s->display_pc==0x4222u ? 0xba4a : 0xbacd;
        uint16_t ret=(uint16_t)(s->display_pc==0x4222u ? 0x4dd2 : 0x4dd1);
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_prefix,sizeof s->outline_prefix));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
             lo==(uint8_t)ret && hi==(uint8_t)(ret>>8));
        if (c.pc==base) {
            /* TII $20A7,$2F2C/$2F09,$0015 preserves A/X/Y. */
            uint8_t bytes[21];
            for (unsigned j=0;j<21;j++) NEED(rd(b,(uint16_t)(0x20a7u+j),&bytes[j]));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            uint16_t dst=(uint16_t)(0x2f00u|s->outline_prefix[3]);
            for (unsigned j=0;j<21;j++) NEED(wr(b,(uint16_t)(dst+j),bytes[j]));
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=143;
        } else if (c.pc==base+7u) {
            NEED(wr(b,0x20b7,c.a)); c.pc+=2; n=4;
        } else {
            NEED(call(b,&c,(uint16_t)(0x5900u|s->outline_prefix[10])));
            n=7;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0x5981u : 0x5983u) &&
               c.pc< (s->display_pc==0x4222u ? 0x59a3u : 0x59a5u)) {
        uint16_t base=s->display_pc==0x4222u ? 0x5981u : 0x5983u;
        uint16_t resume=s->display_pc==0x4222u ? 0xba56u : 0xbad9u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_helper,sizeof s->outline_helper));
        unsigned off=c.pc-base;
        if (off==0) {
            uint8_t a,d,e,f;
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&a) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&d) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&e) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&f));
            NEED((uint16_t)(a|((unsigned)d<<8))==(uint16_t)(resume-1u) &&
                 (uint16_t)(e|((unsigned)f<<8))==(s->display_pc==0x4222u ? 0x4dd2u : 0x4dd1u));
        }
        switch (off) {
        case 0: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 1: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
        case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 6: NEED(wr(b,0x2003,c.x)); c.pc+=2; n=4; break;
        case 8: NEED(wr(b,0x2004,c.y)); c.pc+=2; n=4; break;
        case 10: NEED(rd(b,0x2001,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 12: NEED(rd(b,0x2002,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 14: case 17: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 15: NEED(wr(b,0x2001,c.a)); c.pc+=2; n=4; break;
        case 18: NEED(wr(b,0x2002,c.a)); c.pc+=2; n=4; break;
        case 20: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 21: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 24: case 28:
            NEED(rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
                 rd(b,(uint16_t)(((unsigned)hi<<8|lo)+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 31: NEED(rd(b,0x2003,&lo) && rd(b,0x2004,&hi));
            c.pc=(uint16_t)((unsigned)hi<<8|lo); NEED(c.pc==resume); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc== (s->display_pc==0x4222u ? 0xbab4u : 0xbb37u) ||
               c.pc== (s->display_pc==0x4222u ? 0xbabbu : 0xbb3eu) ||
               c.pc== (s->display_pc==0x4222u ? 0xbabcu : 0xbb3fu)) {
        uint16_t base=s->display_pc==0x4222u ? 0xbab4u : 0xbb37u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_end,sizeof s->outline_end));
        if (c.pc==base) {
            uint8_t bytes[21];
            uint16_t src=(uint16_t)(0x2f00u|s->outline_end[1]);
            for (unsigned j=0;j<21;j++) NEED(rd(b,(uint16_t)(src+j),&bytes[j]));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for (unsigned j=0;j<21;j++) NEED(wr(b,(uint16_t)(0x20a7u+j),bytes[j]));
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=143;
        } else if (c.pc==base+7u) {
            c.a=c.y; nz(&c,c.a); ++c.pc; n=2;
        } else {
            c.pc=(uint16_t)(s->outline_end[9]|((unsigned)s->outline_end[10]<<8)); n=4;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0xba74u : 0xbaf7u) &&
               c.pc< (s->display_pc==0x4222u ? 0xbaa2u : 0xbb25u)) {
        uint16_t base=s->display_pc==0x4222u ? 0xba74u : 0xbaf7u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_record,sizeof s->outline_record));
        unsigned off=c.pc-base;
        switch (off) {
        case 0: case 18: case 24: case 32: NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: case 20: {
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&v));
            uint8_t diff=(uint8_t)(c.a-v);
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u)); nz(&c,diff);
            c.pc+=2; n=4; break;
        }
        case 4: case 22: {
            bool take=!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)s->outline_record[off+1]:0));
            n=take?4:2; break;
        }
        case 6: case 34: c.p|=1u; ++c.pc; n=2; break;
        case 7: case 35: {
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&v));
            unsigned sum=(unsigned)c.a+(uint8_t)~v+(c.p&1u);
            uint8_t r=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
                (((c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
            c.a=r; nz(&c,r); c.pc+=2; n=4; break;
        }
        case 9: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 10: case 37: NEED(wr(b,(uint16_t)(0x2000u|s->outline_record[off+1]),c.a));
            c.pc+=2; n=4; break;
        case 12: case 26: case 39:
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&c.x));
            nz(&c,c.x); c.pc+=2; n=4; break;
        case 14: case 28: case 41:
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&c.y));
            nz(&c,c.y); c.pc+=2; n=4; break;
        case 16: case 30: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            uint16_t dest=(uint16_t)(c.pc+2u+(int8_t)s->outline_record[off+1]);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=dest; n=8; result=THERON_NATIVE_MAIN_CALL; break;
        }
        case 43: NEED(call(b,&c,(uint16_t)(s->outline_record[44]|
                    ((unsigned)s->outline_record[45]<<8))));
            n=7; result=THERON_NATIVE_MAIN_CALL; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0x59a3u : 0x59a5u) &&
               c.pc< (s->display_pc==0x4222u ? 0x59b9u : 0x59bbu)) {
        uint16_t base=s->display_pc==0x4222u ? 0x59a3u : 0x59a5u;
        NEED(b->mpr[2]==0x68 && b->mpr[5]==0x70 &&
             matches(b,base,s->outline_dispatch,sizeof s->outline_dispatch));
        switch (c.pc-base) {
        case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 1: {
            NEED(rd(b,0x2001,&v));
            unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
                ((~(c.a^v)&(c.a^r)&0x80u) ? 0x40u : 0u));
            c.a=r; nz(&c,r); c.pc+=2; n=4; break;
        }
        case 3: NEED(wr(b,0x2003,c.a)); c.pc+=2; n=4; break;
        case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2:4; break;
        case 7: NEED(rd(b,0x2002,&v)); ++v; NEED(wr(b,0x2002,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 9: NEED(rd(b,0x2002,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 11: NEED(wr(b,0x2004,c.a)); c.pc+=2; n=4; break;
        case 13: case 16: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 14: NEED(wr(b,0x2001,c.a)); c.pc+=2; n=4; break;
        case 17: NEED(wr(b,0x2002,c.a)); c.pc+=2; n=4; break;
        case 19: NEED(rd(b,0x2003,&lo) && rd(b,0x2004,&hi));
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0xb8c3u : 0xb946u) &&
               c.pc< (s->display_pc==0x4222u ? 0xb8dfu : 0xb962u)) {
        uint16_t base=s->display_pc==0x4222u ? 0xb8c3u : 0xb946u;
        uint16_t ret=s->display_pc==0x4222u ? 0xba73u : 0xbaf6u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->surface_helper,sizeof s->surface_helper));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==ret);
        switch (c.pc-base) {
        case 0: NEED(rd(b,0x2007,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: case 3: case 4:
        case 13: case 16: case 19: case 22:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 5: NEED(wr(b,0x20b6,c.a)); c.pc+=2; n=4; break;
        case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 8:
            NEED(rd(b,(uint16_t)(((s->surface_helper[10]<<8)|
                 s->surface_helper[9])+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 11: NEED(wr(b,0x20b3,0)); c.pc+=2; n=4; break;
        case 14: case 17: case 20: case 23: {
            NEED(rd(b,0x20b3,&v));
            uint8_t next=(uint8_t)((v<<1)|(c.p&1u));
            c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,next);
            NEED(wr(b,0x20b3,next)); c.pc+=2; n=6; break;
        }
        case 25: NEED(wr(b,0x20b2,c.a)); c.pc+=2; n=4; break;
        case 27: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0xba56u : 0xbad9u) &&
               c.pc< (s->display_pc==0x4222u ? 0xba74u : 0xbaf7u)) {
        uint16_t base=s->display_pc==0x4222u ? 0xba56u : 0xbad9u;
        uint16_t outer=s->display_pc==0x4222u ? 0x4dd2u : 0x4dd1u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_reader,sizeof s->outline_reader));
        NEED(rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==outer);
        unsigned off=c.pc-base;
        switch(off) {
        case 0: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 2: case 11: case 16: case 21:
            NEED(rd(b,(uint16_t)(outer+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 4: case 13: case 18: case 23: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 5: {
            uint8_t d=(uint8_t)(c.a-0xffu);
            c.p=(uint8_t)((c.p&~1u)|(c.a==0xffu ? 1u : 0u));
            nz(&c,d); c.pc+=2; n=2; break;
        }
        case 7: c.pc=(uint16_t)(base+9u+((c.p&2u)?0x55u:0u));
            n=(c.p&2u)?4:2; break;
        case 9: case 14: case 19: case 24: {
            static const uint8_t dst[]={0xb1,0xaf,0xb0,0xae};
            unsigned j=off==9?0u:off==14?1u:off==19?2u:3u;
            NEED(wr(b,(uint16_t)(0x2000u|dst[j]),c.a)); c.pc+=2; n=4; break;
        }
        case 26: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 27: NEED(call(b,&c,(uint16_t)(s->outline_reader[28]|
                    ((unsigned)s->outline_reader[29]<<8))));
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
