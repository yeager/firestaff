#include "theron_v1_native_stage_display_setup.h"
#include "theron_v1_scene_media_internal.h"

#define TAG UINT32_C(0x44535053)
static const uint8_t main_code[]={0x44,0xf0,0xad,0x8d,0x4f,0x48,0xad,
    0x8e,0x4f,0x48,0x44,0xce,0x44,0xd7};
static const uint8_t setup_code[]={0xad,0x8b,0x4f,0x3a,0x8d,0,0x5c,
    0xad,0x8c,0x4f,0x8d,0,0x5c,0x60};
static const uint8_t constants_code[]={0xa9,1,0x8d,0,0x5c,0xa9,0,
    0x8d,0,0x5c,0x60};
typedef struct { uint16_t main,setup,constants,next,setup_dst,constant_dst,
    caller,outer; } Layout;
static Layout layout(bool jp)
{
    return jp ? (Layout){0x51ce,0x51c0,0x51a8,0x51b3,0x5ca2,0x5ca4,0x50c5,0x5027}
              : (Layout){0x5198,0x518a,0x5172,0x517d,0x5c20,0x5c22,0x509f,0x5020};
}
static void expected(Layout l,uint8_t setup[sizeof setup_code],
    uint8_t constants[sizeof constants_code])
{
    memcpy(setup,setup_code,sizeof setup_code);
    memcpy(constants,constants_code,sizeof constants_code);
    setup[5]=(uint8_t)l.setup_dst; setup[11]=(uint8_t)(l.setup_dst+1u);
    constants[3]=(uint8_t)l.constant_dst; constants[6]=l.main==0x51ceu ? 2 : 1;
    constants[8]=(uint8_t)(l.constant_dst+1u);
}
static bool media_matches(const uint8_t *track,size_t n,const char *md5,
    size_t base,uint16_t pc,const uint8_t *code,size_t len)
{
    uint8_t buf[32];
    return len<=sizeof buf && scene_media_copy_user(track,n,md5,base+pc,buf,len)
        && !memcmp(buf,code,len);
}
bool theron_v1_native_stage_display_setup_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeStageDisplaySetupSource *out)
{
    if (!track || !md5 || !out || !theron_v1_track02_raw_bytes_match_md5(track,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    Layout l=layout(jp); size_t base=jp ? 0x25f800u : 0x260000u;
    uint8_t setup[sizeof setup_code], constants[sizeof constants_code];
    expected(l,setup,constants);
    if (!media_matches(track,n,md5,base,l.main,main_code,sizeof main_code) ||
        !media_matches(track,n,md5,base,l.setup,setup,sizeof setup) ||
        !media_matches(track,n,md5,base,l.constants,constants,sizeof constants))
        return false;
    *out=(TheronV1NativeStageDisplaySetupSource){jp,TAG}; return true;
}
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        lo==(uint8_t)ret && hi==(uint8_t)(ret>>8);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),v);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+1u); /* BSR saves its final operand address */
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
bool theron_v1_native_stage_display_setup_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
    if (!b || !b->bound || b->mpr[2]!=0x80u || !c) return false;
    Layout l=layout(jp);
    unsigned depth;
    if (c->pc>=l.main && c->pc<l.main+sizeof main_code) {
        unsigned off=c->pc-l.main;
        depth=off<=5u ? 0u : off<=9u ? 1u : 2u;
    } else if (c->pc>=l.setup && c->pc<l.setup+sizeof setup_code) {
        if (!frame(b,c->sp,0,(uint16_t)(l.main+1u))) return false;
        depth=2;
    } else if (c->pc>=l.constants && c->pc<l.constants+sizeof constants_code) {
        if (!frame(b,c->sp,0,(uint16_t)(l.main+11u))) return false;
        depth=4;
    } else return false;
    return frame(b,c->sp,depth,l.caller) && frame(b,c->sp,depth+2u,l.outer);
}
TheronV1NativeStageDisplaySetupResult theron_v1_native_stage_display_setup_mapped_step(
    bool jp,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!theron_v1_native_stage_display_setup_owns(b,cpu,jp) ||
        !cpu || !cycles || (cpu->p&0x28u)) return THERON_STAGE_DISPLAY_SETUP_INVALID;
    Layout l=layout(jp);
    uint8_t setup[sizeof setup_code],constants[sizeof constants_code];
    expected(l,setup,constants);
    if (!matches(b,l.main,main_code,sizeof main_code) ||
        !matches(b,l.setup,setup,sizeof setup) ||
        !matches(b,l.constants,constants,sizeof constants))
        return THERON_STAGE_DISPLAY_SETUP_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off,depth,n=0; uint8_t v;
    bool main=c.pc>=l.main && c.pc<l.main+sizeof main_code;
    bool helper=c.pc>=l.setup && c.pc<l.setup+sizeof setup_code;
    bool constant=c.pc>=l.constants && c.pc<l.constants+sizeof constants_code;
    if (main) {
        off=c.pc-l.main;
        depth=off<=5u ? 0u : off<=9u ? 1u : 2u;
        if (!frame(b,c.sp,depth,l.caller) || !frame(b,c.sp,depth+2u,l.outer))
            return THERON_STAGE_DISPLAY_SETUP_INVALID;
    } else if (helper || constant) {
        off=c.pc-(helper ? l.setup : l.constants);
        depth=helper ? 2u : 4u;
        uint16_t ret=helper ? (uint16_t)(l.main+1u) : (uint16_t)(l.main+11u);
        if (!frame(b,c.sp,0,ret) || !frame(b,c.sp,depth,l.caller) ||
            !frame(b,c.sp,depth+2u,l.outer)) return THERON_STAGE_DISPLAY_SETUP_INVALID;
    } else return THERON_STAGE_DISPLAY_SETUP_INVALID;
#define REQUIRE(x) do { if (!(x)) return THERON_STAGE_DISPLAY_SETUP_INVALID; } while (0)
#define READ(addr) do { REQUIRE(theron_v1_scene_cold_bus_read(b,(addr),&c.a)); nz(&c,c.a); } while (0)
#define WRITE(a,v) REQUIRE(theron_v1_scene_cold_bus_write(b,(a),(v)))
    TheronV1NativeStageDisplaySetupResult result=THERON_STAGE_DISPLAY_SETUP_STEP;
    if (main) switch (off) {
    case 0: REQUIRE(call(b,&c,l.setup)); n=8; break;
    case 2: READ(0x4f8d); c.pc+=3; n=5; break;
    case 5: REQUIRE(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 6: READ(0x4f8e); c.pc+=3; n=5; break;
    case 9: REQUIRE(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 10: REQUIRE(call(b,&c,l.constants)); n=8; break;
    case 12: REQUIRE(call(b,&c,l.next)); n=8; result=THERON_STAGE_DISPLAY_SETUP_CALL; break;
    default: return THERON_STAGE_DISPLAY_SETUP_INVALID;
    } else if (helper) switch (off) {
    case 0: READ(0x4f8b); c.pc+=3; n=5; break;
    case 3: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 4: WRITE(l.setup_dst,c.a); c.pc+=3; n=5; break;
    case 7: READ(0x4f8c); c.pc+=3; n=5; break;
    case 10: WRITE((uint16_t)(l.setup_dst+1u),c.a); c.pc+=3; n=5; break;
    case 13: REQUIRE(rts(b,&c)); n=7; break;
    default: return THERON_STAGE_DISPLAY_SETUP_INVALID;
    } else switch (off) {
    case 0: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 2: WRITE(l.constant_dst,c.a); c.pc+=3; n=5; break;
    case 5: c.a=constants[6]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 7: WRITE((uint16_t)(l.constant_dst+1u),c.a); c.pc+=3; n=5; break;
    case 10: REQUIRE(rts(b,&c)); n=7; break;
    default: return THERON_STAGE_DISPLAY_SETUP_INVALID;
    }
#undef WRITE
#undef READ
#undef REQUIRE
    (void)v;
    *cpu=c; *cycles=n; return result;
}
TheronV1NativeStageDisplaySetupResult theron_v1_native_stage_display_setup_step(
    const TheronV1NativeStageDisplaySetupSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG) return THERON_STAGE_DISPLAY_SETUP_INVALID;
    return theron_v1_native_stage_display_setup_mapped_step(s->jp,b,cpu,cycles);
}
