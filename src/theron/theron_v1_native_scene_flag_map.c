#include "theron_v1_native_scene_flag_map.h"
#include "theron_v1_scene_media_internal.h"

#define TAG UINT32_C(0x464d4150)
/* Track 02 JP $43AB..$43C4, US $43AE..$43C7. BBR0 timing follows
 * Mednafen 1.32.1 src/pce/huc6280_ops.inc LD_ZP and huc6280.cpp BBRi/JR.
 * See docs/source-lock/theron-disassembly/theron-jp-43ab-zero-page-flag-helper-20261026.md. */
static const uint8_t code[]={
    0xa9,0x00,0x0f,0x06,0x02,0xa9,0x02,0x85,0x07,0x60,
    0xa9,0x02,0x0f,0x06,0x02,0xa9,0x00,0x85,0x07,0x60,
    0xad,0xa1,0x27,0x85,0x07,0x60
};
_Static_assert(sizeof code==26,"flag map source length");
bool theron_v1_native_scene_flag_map_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneFlagMapSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    TheronV1NativeSceneFlagMapSource s={.pc=jp ? 0x43abu : 0x43aeu};
    const size_t base=jp ? 0x81800u : 0x82000u;
    static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
    s.map_pc=jp ? 0x4505u : 0x450bu;
    uint8_t setup[]={0x20,0,0,0x9c,0x1f,0x27,0x9c,0x1d,0x27,
        0xa9,0xdf,0x8d,0x1e,0x27,0xa9,0x01,0x20,0,0};
    setup[1]=(uint8_t)s.pc; setup[2]=(uint8_t)(s.pc>>8);
    setup[17]=(uint8_t)s.map_pc; setup[18]=(uint8_t)(s.map_pc>>8);
    if (!scene_media_copy_user(track,n,md5,base+(s.pc&0x1fffu),s.code,sizeof s.code) ||
        !scene_media_copy_user(track,n,md5,base+8u*8192u+0x1beu,s.setup,sizeof s.setup) ||
        !scene_media_copy_user(track,n,md5,base+(s.map_pc&0x1fffu),s.map,sizeof s.map) ||
        memcmp(s.code,code,sizeof code) || memcmp(s.setup,setup,sizeof setup) ||
        memcmp(s.map,map,sizeof map)) return false;
    s.tag=TAG; *out=s; return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
TheronV1NativeSceneFlagMapResult theron_v1_native_scene_flag_map_step(
    const TheronV1NativeSceneFlagMapSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u) return THERON_NATIVE_FLAG_MAP_INVALID;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(s->pc+i),&v) || v!=code[i])
            return THERON_NATIVE_FLAG_MAP_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    bool returned=false;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_FLAG_MAP_INVALID; } while (0)
    switch ((uint16_t)(c.pc-s->pc)) {
    case 0: case 5: case 10: case 15:
        c.a=(uint8_t)(((c.pc-s->pc)==5 || (c.pc-s->pc)==10) ? 2 : 0);
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 2: case 12:
        REQ(rd(b,0x2006,&v));
        c.pc+=(v&1u) ? 3u : 5u; n=(v&1u) ? 6u : 8u; break;
    case 7: case 17: case 23:
        REQ(theron_v1_scene_cold_bus_write(b,0x2007,c.a)); c.pc+=2; n=4; break;
    case 20:
        REQ(rd(b,0x27a1,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 9: case 19: case 25:
        ++c.sp; REQ(rd(b,(uint16_t)(0x2100u|c.sp),&lo));
        ++c.sp; REQ(rd(b,(uint16_t)(0x2100u|c.sp),&hi));
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; returned=true; break;
    default: return THERON_NATIVE_FLAG_MAP_INVALID;
    }
#undef REQ
    *cpu=c; *cycles=n;
    return returned ? THERON_NATIVE_FLAG_MAP_RETURN : THERON_NATIVE_FLAG_MAP_STEP;
}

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
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
TheronV1NativeSceneSetupResult theron_v1_native_scene_setup_step(
    const TheronV1NativeSceneFlagMapSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[5]!=0x70u ||
        !matches(b,0xa1be,s->setup,sizeof s->setup) ||
        !matches(b,s->map_pc,s->map,sizeof s->map)) return THERON_NATIVE_SCENE_SETUP_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n=0;
    TheronV1NativeSceneSetupResult result=THERON_NATIVE_SCENE_SETUP_STEP;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_SCENE_SETUP_INVALID; } while (0)
    if (c.pc>=s->map_pc && c.pc<s->map_pc+sizeof s->map) {
        switch (c.pc-s->map_pc) {
        case 0: REQ(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: REQ(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: {
            REQ(rd(b,0x2000,&v));
            unsigned sum=c.a+v+(c.p&1u);
            uint8_t a=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
                ((~(c.a^v)&(c.a^a)&0x80u) ? 0x40u : 0u));
            c.a=a; nz(&c,a); c.pc+=2; n=4; break;
        }
        case 5: REQ(theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc+=2; n=5; break;
        case 7: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: REQ(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9:
            REQ(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return THERON_NATIVE_SCENE_SETUP_INVALID;
        }
    } else switch (c.pc) {
    case 0xa1be:
        REQ(push(b,&c,0xa1) && push(b,&c,0xc0));
        c.pc=s->pc; n=7; result=THERON_NATIVE_SCENE_SETUP_FLAG_CALL; break;
    case 0xa1c1: case 0xa1c4:
        REQ(theron_v1_scene_cold_bus_write(b,c.pc==0xa1c1 ? 0x271f : 0x271d,0));
        c.pc+=3; n=5; break;
    case 0xa1c7: c.a=0xdf; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xa1c9:
        REQ(theron_v1_scene_cold_bus_write(b,0x271e,c.a)); c.pc+=3; n=5; break;
    case 0xa1cc: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xa1ce:
        REQ(push(b,&c,0xa1) && push(b,&c,0xd0)); c.pc=s->map_pc; n=7; break;
    case 0xa1d1:
        *cycles=0; return THERON_NATIVE_SCENE_SETUP_BOUNDARY;
    default: return THERON_NATIVE_SCENE_SETUP_INVALID;
    }
#undef REQ
    *cpu=c; *cycles=n; return result;
}
